#!/bin/sh
set -eu
HERE=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
SCRIPT="$HERE/../scripts/shadowsocks.sh"
TMP_DIR=$(mktemp -d)
CALL_LOG="$TMP_DIR/calls.log"
LOG_FILE="$TMP_DIR/ss.log"
trap 'rm -rf "$TMP_DIR"' EXIT HUP INT TERM

DNSMASQ_HELPER="$HERE/../scripts/dnsmasq_config_lifecycle.sh"
. "$DNSMASQ_HELPER"
export DNSMASQ_HELPER

sed -n \
	-e '/^ss_cgroup_mkdir() {/,/^}/p' \
	-e '/^ss_cgroup_write_value() {/,/^}/p' \
	-e '/^ss_cgroup_read_value() {/,/^}/p' \
	-e '/^ss_cgroup_cleanup_move_tasks() {/,/^}/p' \
	-e '/^ss_cgroup_cleanup_remove_dir() {/,/^}/p' \
	-e '/^cgroups_cleanup() {/,/^}/p' \
	-e '/^cgroups_init() {/,/^}/p' \
	-e '/^rules() {/,/^}/p' \
	-e '/^ssp_record_start_failure() {/,/^}/p' \
	-e '/^ssp_run_pppoe_detect() {/,/^}/p' \
	-e '/^ssp_start() {/,/^}/p' \
	-e '/^ssp_start_for_firmware_restore() {/,/^}/p' \
	-e '/^ss_read_backup_server() {/,/^}/p' \
	-e '/^ressp() {/,/^}/p' \
	-e '/^ss_find_executable() {/,/^}/p' \
	-e '/^ss_dns_proxy_config_read() {/,/^}/p' \
	-e '/^start_dns_proxy() {/,/^}/p' \
	-e '/^ss_restart_dns_proxy() {/,/^}/p' \
	-e '/^ss_publish_and_restart_dnsmasq() {/,/^}/p' \
	-e '/^ss_restart_dhcpd() {/,/^}/p' \
	-e '/^ss_run_detect() {/,/^}/p' \
	-e '/^ssp_close() {/,/^}/p' \
	-e '/^clear_iptable() {/,/^}/p' \
	-e '/^ss_remove_socks5_input_rules() {/,/^}/p' \
	-e '/^kill_process() {/,/^}/p' \
	"$SCRIPT" > "$TMP_DIR/start-functions.sh"
. "$TMP_DIR/start-functions.sh"

MOCK_BIN="$TMP_DIR/mock-bin"
mkdir -p "$MOCK_BIN"
for mock_dns_binary in dnsproxy dns2tcp; do
	printf '#!/bin/sh\nexit 0\n' > "$MOCK_BIN/$mock_dns_binary"
	chmod 755 "$MOCK_BIN/$mock_dns_binary"
done
PATH="$MOCK_BIN:$PATH"
export PATH

fail() { echo "Shadowsocks startup status regression: FAIL: $*" >&2; exit 1; }

# ADByBy rule insertion must preserve all digits in the iptables line number
# and must not treat a failed firewall listing as "no matching rule".
ADBYBY_POSITION_FIXTURE="$TMP_DIR/adbyby-position.sh"
{
	cat <<'EOF_ADBYBY_HEADER'
#!/bin/sh
iptables() {
	if [ "${MOCK_IPTABLES_FAIL_STATUS:-0}" -ne 0 ]; then
		return "$MOCK_IPTABLES_FAIL_STATUS"
	fi
	printf '%s\n' "$MOCK_IPTABLES_OUTPUT"
}
EOF_ADBYBY_HEADER
	sed -n '/^ss_get_adbyby_insert_position() {/,/^}/p' "$HERE/../scripts/ss-rules"
	cat <<'EOF_ADBYBY_FOOTER'
ss_get_adbyby_insert_position
EOF_ADBYBY_FOOTER
} > "$ADBYBY_POSITION_FIXTURE"

ADBYBY_RULES=$(printf '%s\n' \
	'Chain PREROUTING (policy ACCEPT)' \
	'num  target     prot opt source               destination' \
	'1    ACCEPT     all  --  anywhere             anywhere' \
	'12   RETURN     all  --  anywhere             anywhere /* ADBYBY */')
if adbyby_position=$(MOCK_IPTABLES_OUTPUT="$ADBYBY_RULES" sh "$ADBYBY_POSITION_FIXTURE"); then
	:
else
	fail "ADByBy insertion-position fixture failed for a multi-digit rule"
fi
[ "$adbyby_position" = 13 ] ||
	fail "ADByBy insertion position truncated a multi-digit rule number (got $adbyby_position)"

if adbyby_position=$(MOCK_IPTABLES_OUTPUT='Chain PREROUTING (policy ACCEPT)' sh "$ADBYBY_POSITION_FIXTURE"); then
	:
else
	fail "ADByBy insertion-position fixture failed when no matching rule exists"
fi
[ "$adbyby_position" = 1 ] ||
	fail "ADByBy insertion position should default to one when no matching rule exists"

if adbyby_position=$(MOCK_IPTABLES_FAIL_STATUS=57 sh "$ADBYBY_POSITION_FIXTURE"); then
	adbyby_status=0
else
	adbyby_status=$?
fi
[ "$adbyby_status" -eq 57 ] ||
	fail "ADByBy insertion-position lookup masked iptables failure (got $adbyby_status)"
echo "Shadowsocks ADByBy insertion position and backend status regression: PASS"

# Model cgroup v1 tasks as a one-PID-per-write control file. Ordinary files
# accept arbitrary multi-line writes, so this adapter records and applies each
# individual PID write made by the production cleanup helper.
ss_cgroup_write_value() {
	[ "$#" -eq 2 ] || return 2
	case "$1" in ''|*[!0-9]*|0*) return 2 ;; esac
	printf 'cgroup_task_write:%s\n' "$1" >> "$CALL_LOG"
	if [ "$1" = "${FAIL_CGROUP_TASK_MOVE_PID:-}" ]; then
		return "${FAIL_CGROUP_TASK_MOVE_STATUS:-75}"
	fi
	printf '%s\n' "$1" >> "$2"
}

# Exercise the production helpers against an unprivileged temporary hierarchy.
CGROUP_HELPER_TEST="$TMP_DIR/cgroup-helper-test"
mkdir -p "$CGROUP_HELPER_TEST/group" "$CGROUP_HELPER_TEST/parent"
: > "$CALL_LOG"
printf '123\n456\n' > "$CGROUP_HELPER_TEST/group/tasks"
: > "$CGROUP_HELPER_TEST/parent/tasks"
if ss_cgroup_cleanup_move_tasks "$CGROUP_HELPER_TEST/group" "$CGROUP_HELPER_TEST/parent/tasks"; then
	:
else
	fail "cgroup task migration helper rejected a valid temporary hierarchy"
fi
cmp -s "$CGROUP_HELPER_TEST/group/tasks" "$CGROUP_HELPER_TEST/parent/tasks" ||
	fail "cgroup task migration helper did not preserve the task list"
grep -Fqx 'cgroup_task_write:123' "$CALL_LOG" ||
	fail "cgroup cleanup did not issue an individual write for task 123"
grep -Fqx 'cgroup_task_write:456' "$CALL_LOG" ||
	fail "cgroup cleanup did not issue an individual write for task 456"
echo "cgroup task migration uses one PID per write: PASS"

# One failed task migration must not prevent attempts to move later tasks.
: > "$CALL_LOG"
printf '123\n456\n789\n' > "$CGROUP_HELPER_TEST/group/tasks"
: > "$CGROUP_HELPER_TEST/parent/tasks"
FAIL_CGROUP_TASK_MOVE_PID=456
FAIL_CGROUP_TASK_MOVE_STATUS=75
if ss_cgroup_cleanup_move_tasks "$CGROUP_HELPER_TEST/group" "$CGROUP_HELPER_TEST/parent/tasks"; then
	actual=0
else
	actual=$?
fi
[ "$actual" -eq 75 ] || fail "cgroup cleanup did not preserve the first task-migration error"
for task_pid in 123 456 789; do
	grep -Fqx "cgroup_task_write:$task_pid" "$CALL_LOG" ||
		fail "cgroup cleanup skipped remaining task $task_pid after a write failure"
done
printf '123\n789\n' > "$CGROUP_HELPER_TEST/expected-tasks"
cmp -s "$CGROUP_HELPER_TEST/expected-tasks" "$CGROUP_HELPER_TEST/parent/tasks" ||
	fail "cgroup cleanup did not continue moving tasks after the failed PID"
unset FAIL_CGROUP_TASK_MOVE_PID FAIL_CGROUP_TASK_MOVE_STATUS
echo "cgroup task migration preserves first error and continues: PASS"

rm -f "$CGROUP_HELPER_TEST/group/tasks"
if ss_cgroup_cleanup_remove_dir "$CGROUP_HELPER_TEST/group"; then
	:
else
	fail "cgroup directory removal helper rejected an empty directory"
fi
[ ! -d "$CGROUP_HELPER_TEST/group" ] ||
	fail "cgroup directory removal helper left the directory behind"
if ss_cgroup_cleanup_move_tasks "$CGROUP_HELPER_TEST/missing" "$CGROUP_HELPER_TEST/parent/tasks" &&
   ss_cgroup_cleanup_remove_dir "$CGROUP_HELPER_TEST/missing"; then
	:
else
	fail "absent cgroup directories were not treated as an already-clean state"
fi
record() { printf '%s\n' "$*" >> "$CALL_LOG"; }
log() { record "log:$*"; printf '%s\n' "$*" >> "$LOG_FILE"; }

nvram() {
	case "$1:$2" in
		get:ss_enable) echo 1 ;;
		get:ss_cgroups)
			record cgroups_enabled_probe
			[ "${FAIL_CGROUPS_READ:-0}" -eq 0 ] || return "$FAIL_CGROUPS_READ"
			echo "${MOCK_SS_CGROUPS:-0}"
			;;
		get:ss_cgoups_cpu_s) echo "${MOCK_CPU_LIMIT:-128}" ;;
		get:ss_cgoups_mem_s) echo "${MOCK_MEM_LIMIT:-1048576}" ;;
		get:global_server) echo "${MOCK_CONFIGURED_GLOBAL_SERVER:-$GLOBAL_SERVER}" ;;
		get:socks5_enable) echo "$SOCKS5_ENABLE" ;;
		get:socks5_port)
			record get:socks5_port
			[ "${FAIL_SOCKS5_PORT_READ:-0}" -eq 0 ] || return "$FAIL_SOCKS5_PORT_READ"
			echo "${MOCK_SOCKS5_PORT:-1080}"
			;;
		get:pdnsd_enable)
			record get:pdnsd_enable
			[ "${FAIL_PDNSD_READ:-0}" -eq 0 ] || return "$FAIL_PDNSD_READ"
			echo "${MOCK_PDNSD_ENABLE:-0}"
			;;
		get:tunnel_forward)
			record get:tunnel_forward
			[ "${FAIL_TUNNEL_READ:-0}" -eq 0 ] || return "$FAIL_TUNNEL_READ"
			echo "${MOCK_TUNNEL_FORWARD:-8.8.8.8#53}"
			;;
		get_checked:backup_server)
			record get_checked:backup_server
			[ "${FAIL_BACKUP_READ:-0}" -eq 0 ] || return "$FAIL_BACKUP_READ"
			echo "${MOCK_BACKUP_SERVER:-backup-node}"
			;;
		get:udp_relay_server) echo "${MOCK_UDP_RELAY_SERVER:-nil}" ;;
		set:check_mode=0) record "nvram:set:$2"; return "${FAIL_NVRAM_SET:-0}" ;;
		*) return 90 ;;
	esac
}
ss_test_iptables() {
	local ss_family="$1"
	shift
	local ss_action="$3"
	local ss_port="$8"

	record "iptables:$ss_family:$ss_action:$ss_port"
	case "$ss_family:$ss_action" in
		ipv4:-C)
			[ "${FAIL_IPV4_CHECK:-0}" -eq 0 ] || return "$FAIL_IPV4_CHECK"
			[ "$MOCK_IPV4_RULES" -gt 0 ]
			;;
		ipv4:-D)
			[ "${FAIL_IPV4_DELETE:-0}" -eq 0 ] || return "$FAIL_IPV4_DELETE"
			[ "$MOCK_IPV4_RULES" -gt 0 ] || return 1
			MOCK_IPV4_RULES=$((MOCK_IPV4_RULES - 1))
			;;
		ipv6:-C)
			[ "${FAIL_IPV6_CHECK:-0}" -eq 0 ] || return "$FAIL_IPV6_CHECK"
			[ "$MOCK_IPV6_RULES" -gt 0 ]
			;;
		ipv6:-D)
			[ "${FAIL_IPV6_DELETE:-0}" -eq 0 ] || return "$FAIL_IPV6_DELETE"
			[ "$MOCK_IPV6_RULES" -gt 0 ] || return 1
			MOCK_IPV6_RULES=$((MOCK_IPV6_RULES - 1))
			;;
		*) return 90 ;;
	esac
}
iptables() { ss_test_iptables ipv4 "$@"; }
ip6tables() { ss_test_iptables ipv6 "$@"; }

ss_cgroup_mkdir() {
	record "cgroup_mkdir:$1"
	return "${FAIL_CGROUP_MKDIR:-0}"
}
ss_cgroup_write_value() {
	record "cgroup_write:$2"
	case "$2" in
		*/cpu.shares) return "${FAIL_CGROUP_CPU_WRITE:-0}" ;;
		*/memory.limit_in_bytes) return "${FAIL_CGROUP_MEM_WRITE:-0}" ;;
	esac
	return 0
}
ss_cgroup_read_value() {
	record cgroup_read
	[ "${FAIL_CGROUP_READ:-0}" -eq 0 ] || return "${FAIL_CGROUP_READ}"
	printf '%s' "${MOCK_MEM_LIMIT_BYTES:-1048576}"
}
start_rules() { record rules; record "rules_for:$GLOBAL_SERVER:$UDP_RELAY_SERVER"; return "${FAIL_RULES:-0}"; }
start_redir_tcp() { record start_redir_tcp; record "tcp_server:$GLOBAL_SERVER"; return "${FAIL_TCP:-0}"; }
start_redir_udp() { record start_redir_udp; record "udp_server:$GLOBAL_SERVER:$UDP_RELAY_SERVER"; return "${FAIL_UDP:-0}"; }
start_dns() { record start_dns; return "${FAIL_DNS:-0}"; }
start_local() { record start_local; record "local_global_server:$GLOBAL_SERVER"; return "${FAIL_LOCAL:-0}"; }
start_watchcat() { record start_watchcat; return "${FAIL_WATCHCAT:-0}"; }
stop_dns_proxy() { record stop_dns_proxy; return "${FAIL_DNS_PROXY_STOP:-0}"; }
run_bin() { record "run_bin:$*"; return "${FAIL_DNS_PROXY_START:-0}"; }
ipset() { record "ipset:$*"; return 0; }
auto_update() { record auto_update; return "${FAIL_AUTO_UPDATE:-0}"; }
ssp_run_pppoe_detect() { record pppoe_detect; return "${FAIL_DETECT:-0}"; }

reset() {
	: > "$CALL_LOG"
	: > "$LOG_FILE"
	GLOBAL_SERVER=node1
	NAME=shadowsocksr
	MOCK_SS_CGROUPS=0
	lancons="test LAN policy"
	SOCKS5_ENABLE=local-node
	pppoemwan=1
	SS_START_STATUS=0
	SS_DNS_PROXY_PROCESS=""
	SS_DNS_PROXY_SERVER=""
	MOCK_SOCKS5_PORT=1080
	MOCK_IPV4_RULES=0
	MOCK_IPV6_RULES=0
	dnsserver=""
	pdnsd_enable_flag=""
	unset FAIL_RULES FAIL_CGROUPS FAIL_TCP FAIL_UDP FAIL_DNS FAIL_LOCAL
	unset FAIL_WATCHCAT FAIL_AUTO_UPDATE FAIL_NVRAM_SET FAIL_DETECT
	unset FAIL_CGROUP_MKDIR FAIL_CGROUP_CPU_WRITE FAIL_CGROUP_MEM_WRITE FAIL_CGROUP_READ
	unset FAIL_CGROUPS_READ
	unset MOCK_BACKUP_SERVER MOCK_UDP_RELAY_SERVER MOCK_CONFIGURED_GLOBAL_SERVER FAIL_BACKUP_READ
	unset FAIL_PDNSD_READ FAIL_TUNNEL_READ FAIL_DNS_PROXY_STOP FAIL_DNS_PROXY_START
	unset MOCK_PDNSD_ENABLE MOCK_TUNNEL_FORWARD
	unset FAIL_SOCKS5_PORT_READ FAIL_IPV4_CHECK FAIL_IPV4_DELETE
	unset FAIL_IPV6_CHECK FAIL_IPV6_DELETE FAIL_CLEAR_IPTABLE
	unset FAIL_CDN_REMOVE FAIL_RULES_CLEANUP FAIL_CGROUPS_CLEANUP
	unset FAIL_DNSMASQ_CLEANUP FAIL_DHCP_RESTART
}
expect_ressp_status() {
	expected=$1
	label=$2
	if ressp; then actual=0; else actual=$?; fi
	[ "$actual" -eq "$expected" ] || fail "$label returned $actual, expected $expected"
}
expect_firmware_restore_start_status() {
	expected=$1
	label=$2
	if ssp_start_for_firmware_restore; then actual=0; else actual=$?; fi
	[ "$actual" -eq "$expected" ] || fail "$label returned $actual, expected $expected"
}

expect_clear_iptable_status() {
	expected=$1
	label=$2
	if clear_iptable; then actual=0; else actual=$?; fi
	[ "$actual" -eq "$expected" ] || fail "$label returned $actual, expected $expected"
}
expect_ssp_close_status() {
	expected=$1
	label=$2
	if ssp_close; then actual=0; else actual=$?; fi
	[ "$actual" -eq "$expected" ] || fail "$label returned $actual, expected $expected"
}

# Remove all exact-match duplicates in both families; absence is success.
reset
MOCK_IPV4_RULES=3
MOCK_IPV6_RULES=2
expect_clear_iptable_status 0 "duplicate SOCKS5 INPUT rule cleanup"
[ "$MOCK_IPV4_RULES" -eq 0 ] || fail "IPv4 SOCKS5 INPUT duplicates remain"
[ "$MOCK_IPV6_RULES" -eq 0 ] || fail "IPv6 SOCKS5 INPUT duplicates remain"

reset
expect_clear_iptable_status 0 "already-absent SOCKS5 INPUT rules"

reset
MOCK_SOCKS5_PORT=00080
MOCK_IPV4_RULES=1
expect_clear_iptable_status 0 "leading-zero SOCKS5 port normalization"
grep -Fqx 'iptables:ipv4:-D:80' "$CALL_LOG" || fail "normalized SOCKS5 port was not used"

reset
FAIL_SOCKS5_PORT_READ=72
expect_clear_iptable_status 72 "SOCKS5 port NVRAM read failure"
if grep -q '^iptables:' "$CALL_LOG"; then fail "firewall commands ran after a port read failure"; fi

reset
MOCK_SOCKS5_PORT='1080 -j DROP'
expect_clear_iptable_status 1 "argument-injected SOCKS5 port rejection"
if grep -q '^iptables:' "$CALL_LOG"; then fail "invalid SOCKS5 port reached iptables"; fi

reset
MOCK_SOCKS5_PORT=65536
expect_clear_iptable_status 1 "out-of-range SOCKS5 port rejection"
if grep -q '^iptables:' "$CALL_LOG"; then fail "out-of-range port reached iptables"; fi

reset
MOCK_IPV4_RULES=1
MOCK_IPV6_RULES=1
FAIL_IPV4_CHECK=73
expect_clear_iptable_status 73 "IPv4 iptables check failure"
[ "$MOCK_IPV4_RULES" -eq 1 ] || fail "IPv4 rule changed after failed check"
[ "$MOCK_IPV6_RULES" -eq 0 ] || fail "IPv6 cleanup was skipped after IPv4 failure"

reset
MOCK_IPV4_RULES=1
MOCK_IPV6_RULES=1
FAIL_IPV6_DELETE=74
expect_clear_iptable_status 74 "IPv6 iptables delete failure"
[ "$MOCK_IPV4_RULES" -eq 0 ] || fail "IPv4 rule was not removed before IPv6 failure"
[ "$MOCK_IPV6_RULES" -eq 1 ] || fail "IPv6 delete failure was hidden"

reset
MOCK_IPV4_RULES=33
expect_clear_iptable_status 1 "bounded duplicate cleanup"
[ "$MOCK_IPV4_RULES" -eq 1 ] || fail "duplicate cleanup exceeded its 32-attempt bound"

echo "Shadowsocks INPUT rule cleanup regression: PASS"

# Failed temporary CDN cleanup must remain visible while independent shutdown
# stages still run; later errors must not replace the first cleanup failure.
record() { printf '%s\n' "$*" >> "$CALL_LOG"; }
ss_stop_process_pattern() { record stop_monitor; return 0; }
ss_stop_named_processes() { record "stop_named:$*"; return 0; }
ss_cgroup_cleanup_move_tasks() { record "cgroup_move:$1"; return 0; }
ss_cgroup_cleanup_remove_dir() { record "cgroup_remove:$1"; return 0; }
rm() {
	if [ "$#" -eq 2 ] && [ "$1" = "-rf" ] && [ "$2" = "/tmp/cdn" ]; then
		record rm_cdn
		return "${FAIL_CDN_REMOVE:-0}"
	fi
	command rm "$@"
}
called() { grep -Fqx "$1" "$CALL_LOG" || fail "missing stage: $1"; }
ss_test_rules() {
	record "ss_rules:$*"
	return "${FAIL_RULES_CLEANUP:-0}"
}
ss_dnsmasq_remove_exact_directive() {
	record "dnsmasq_remove:$2"
	return "${FAIL_DNSMASQ_CLEANUP:-0}"
}
ss_restart_dhcpd() {
	record restart_dhcpd
	return "${FAIL_DHCP_RESTART:-0}"
}

reset
SS_RULES=ss_test_rules
FAIL_CDN_REMOVE=75
FAIL_RULES_CLEANUP=76
FAIL_CGROUPS_CLEANUP=77
FAIL_DNSMASQ_CLEANUP=78
FAIL_IPV4_CHECK=79
FAIL_DHCP_RESTART=80
MOCK_IPV4_RULES=1
expect_ssp_close_status 75 "temporary CDN cleanup failure remains first"
called stop_monitor
called 'stop_named:v2ray xray ss-redir ssr-redir ss-local trojan ipt2socks srelay ssr-server chinadns-ng dns2tcp dnsproxy microsocks'
called rm_cdn
called ss_rules:-f
called cgroup_move:/sys/fs/cgroup/cpu/shadowsocksr
called cgroup_remove:/sys/fs/cgroup/cpu/shadowsocksr
called "dnsmasq_remove:no-resolv"
called "iptables:ipv4:-C:1080"
called restart_dhcpd
grep -Fq 'Temporary CDN directory cleanup failed (status=75)' "$LOG_FILE" ||
	fail "temporary CDN cleanup failure was not logged"
echo "Shadowsocks shutdown preserves temporary CDN cleanup errors: PASS"


expect_dns_proxy_restart_status() {
	expected=$1
	label=$2
	if ss_restart_dns_proxy; then actual=0; else actual=$?; fi
	[ "$actual" -eq "$expected" ] || fail "$label returned $actual, expected $expected"
}
expect_status() {
	expected=$1
	label=$2
	if ssp_start; then actual=0; else actual=$?; fi
	[ "$actual" -eq "$expected" ] || fail "$label returned $actual, expected $expected"
}
called() { grep -Fqx "$1" "$CALL_LOG" || fail "missing stage: $1"; }
not_called() { if grep -Fqx "$1" "$CALL_LOG"; then fail "unexpected stage: $1"; fi; }

# Keep the first required-stage failure while allowing independent stages to run.
reset
FAIL_TCP=31
FAIL_LOCAL=32
FAIL_WATCHCAT=33
FAIL_AUTO_UPDATE=55
FAIL_DETECT=34
pppoemwan=0
expect_status 31 "TCP proxy failure remains first"
called rules
called cgroups_enabled_probe
called start_redir_tcp
not_called start_redir_udp
not_called start_dns
called start_local
called start_watchcat
called auto_update
called pppoe_detect
called "nvram:set:check_mode=0"
if grep -Fq '已启动科学上网' "$LOG_FILE"; then fail "reported success after required startup failure"; fi

# UDP failure must not stop independent DNS startup.
reset
FAIL_UDP=32
FAIL_DNS=33
SOCKS5_ENABLE=nil
expect_status 32 "UDP relay failure remains first"
called start_redir_udp
called start_dns
not_called start_local
if grep -Fq '已启动科学上网' "$LOG_FILE"; then fail "reported success after DNS failure"; fi

# Configured global-node policy failure is visible; local proxy still runs.
reset
FAIL_RULES=12
expect_status 12 "firewall policy failure propagates"
called start_local
called start_watchcat
called cgroups_enabled_probe
not_called start_redir_tcp
if grep -Fq '已启动科学上网' "$LOG_FILE"; then fail "reported success after firewall failure"; fi

# Disabled global and local services retain their legacy no-global status.
reset
GLOBAL_SERVER=nil
SOCKS5_ENABLE=nil
FAIL_RULES=1
expect_status 1 "disabled global service status"
not_called start_local
not_called cgroups_enabled_probe
not_called start_redir_tcp
not_called pppoe_detect

# Firmware rollback maps the legacy no-global result only when all required
# startup stages succeeded; a real local-only failure remains visible.
reset
GLOBAL_SERVER=nil
FAIL_RULES=1
SOCKS5_ENABLE=local-node
expect_firmware_restore_start_status 0 "healthy local-only rollback start"
called cgroups_enabled_probe
called start_local
called start_watchcat
[ "$SS_START_STATUS" -eq 0 ] || fail "healthy local-only start recorded a required-stage failure"

reset
GLOBAL_SERVER=nil
FAIL_RULES=1
FAIL_WATCHCAT=1
SOCKS5_ENABLE=local-node
expect_firmware_restore_start_status 1 "local-only rollback preserves required-stage failure"
called cgroups_enabled_probe
[ "$SS_START_STATUS" -eq 1 ] || fail "failed local-only start lost its required-stage status"

# An unreadable enable selector must not be mistaken for the "disabled" setting.
reset
MOCK_SS_CGROUPS=1
FAIL_CGROUPS_READ=47
expect_status 47 "resource-limit enable selector read failure"
called cgroups_enabled_probe
not_called cgroup_mkdir:/sys/fs/cgroup/cpu/shadowsocksr
called start_redir_tcp
[ "$SS_START_STATUS" -eq 47 ] || fail "cgroup selector failure was not retained as the required-stage error"

# Resource-limit setup failure must not be silently reported as success.
reset
MOCK_SS_CGROUPS=1
FAIL_CGROUP_MKDIR=30
export MOCK_SS_CGROUPS FAIL_CGROUP_MKDIR
expect_status 30 "resource-limit directory creation failure"
called cgroup_mkdir:/sys/fs/cgroup/cpu/shadowsocksr
not_called cgroup_write:/sys/fs/cgroup/cpu/shadowsocksr/cpu.shares
called start_redir_tcp
called start_dns
if grep -Fq '已启动科学上网' "$LOG_FILE"; then fail "reported success after resource-limit failure"; fi

# A failed cgroup setting write must preserve its exact result.
reset
MOCK_SS_CGROUPS=1
FAIL_CGROUP_CPU_WRITE=38
export MOCK_SS_CGROUPS FAIL_CGROUP_CPU_WRITE
expect_status 38 "CPU shares write failure"
called cgroup_write:/sys/fs/cgroup/cpu/shadowsocksr/cpu.shares
not_called cgroup_write:/sys/fs/cgroup/memory/shadowsocksr/memory.limit_in_bytes
called start_redir_tcp

# Memory limit writes and reads are also required when cgroups are enabled.
reset
MOCK_SS_CGROUPS=1
FAIL_CGROUP_MEM_WRITE=39
export MOCK_SS_CGROUPS FAIL_CGROUP_MEM_WRITE
expect_status 39 "memory limit write failure"
called cgroup_write:/sys/fs/cgroup/cpu/shadowsocksr/cpu.shares
called cgroup_write:/sys/fs/cgroup/memory/shadowsocksr/memory.limit_in_bytes
not_called cgroup_read
called start_redir_tcp

reset
MOCK_SS_CGROUPS=1
FAIL_CGROUP_READ=40
export MOCK_SS_CGROUPS FAIL_CGROUP_READ
expect_status 40 "memory limit readback failure"
called cgroup_read
called start_redir_tcp

# A DNS-only failure is visible even when the UDP relay is healthy.
reset
FAIL_DNS=35
SOCKS5_ENABLE=nil
expect_status 35 "DNS proxy failure"
called start_redir_udp
called start_dns
if grep -Fq '已启动科学上网' "$LOG_FILE"; then fail "reported success after DNS-only failure"; fi

# A local-proxy failure is required only when SOCKS5 is configured.
reset
FAIL_LOCAL=36
expect_status 36 "configured local SOCKS5 failure"
called start_local
if grep -Fq '已启动科学上网' "$LOG_FILE"; then fail "reported success after local proxy failure"; fi

# A requested watchcat failure also reaches the caller.
reset
FAIL_WATCHCAT=37
expect_status 37 "watchcat failure"
called start_watchcat
if grep -Fq '已启动科学上网' "$LOG_FILE"; then fail "reported success after watchcat failure"; fi

# Required state-write and WAN reconciliation errors must reach callers.
reset
FAIL_NVRAM_SET=41
expect_status 41 "check-mode write error"
reset
pppoemwan=0
FAIL_DETECT=42
expect_status 42 "PPPoE-MWAN reconciliation error"

# Optional cron maintenance does not turn a healthy proxy start into failure.
reset
FAIL_AUTO_UPDATE=55
expect_status 0 "optional cron failure remains non-fatal"
called auto_update
called "log:Optional Shadowsocks update scheduling failed (status=55)"
called start_local
called "log:已启动科学上网..."

# Backup-server recovery must use the selected backup node for firewall, proxy and local config.
reset
MOCK_BACKUP_SERVER=backup-node
MOCK_CONFIGURED_GLOBAL_SERVER=primary-node
MOCK_UDP_RELAY_SERVER=same
SOCKS5_ENABLE=same
expect_ressp_status 0 "healthy backup start"
called rules
called rules_for:backup-node:backup-node
called cgroups_enabled_probe
called start_redir_tcp
called tcp_server:backup-node
called start_redir_udp
called udp_server:backup-node:backup-node
called start_dns
called start_local
called local_global_server:backup-node
called start_watchcat
called auto_update
[ "$ENABLE_SERVER" = "primary-node" ] || fail "backup start overwrote configured primary selector"
[ "$GLOBAL_SERVER" = "backup-node" ] || fail "backup selector was not applied to service generation"
grep -Fq '备用服务器启动成功！' "$LOG_FILE" || fail "healthy backup start did not report success"

# Reject missing or unreadable backup selectors before firewall/proxy mutation.
reset
MOCK_BACKUP_SERVER=nil
SOCKS5_ENABLE=nil
expect_ressp_status 1 "missing backup server"
not_called rules
not_called start_redir_tcp
if grep -Fq '备用服务器启动成功！' "$LOG_FILE"; then fail "missing backup was reported as started"; fi

reset
FAIL_BACKUP_READ=74
SOCKS5_ENABLE=nil
expect_ressp_status 74 "backup NVRAM read failure"
not_called rules
not_called start_redir_tcp

# A failed TCP readiness check prevents dependent UDP/DNS startup and false success.
reset
FAIL_TCP=31
SOCKS5_ENABLE=nil
expect_ressp_status 31 "backup TCP start failure"
called rules_for:backup-node:nil
called start_redir_tcp
not_called start_redir_udp
not_called start_dns
if grep -Fq '备用服务器启动成功！' "$LOG_FILE"; then fail "backup TCP failure was reported as success"; fi

# UDP failure is returned while DNS and independent monitor/cron stages still run.
reset
FAIL_UDP=32
SOCKS5_ENABLE=nil
expect_ressp_status 32 "backup UDP start failure"
called start_dns
called start_watchcat
called auto_update
if grep -Fq '备用服务器启动成功！' "$LOG_FILE"; then fail "backup UDP failure was reported as success"; fi

# Optional cron maintenance remains best-effort on healthy backup startup.
reset
FAIL_AUTO_UPDATE=55
SOCKS5_ENABLE=nil
expect_ressp_status 0 "optional backup cron failure"
called start_redir_tcp
called start_dns
called "log:Optional backup Shadowsocks update scheduling failed (status=55)"
grep -Fq '备用服务器启动成功！' "$LOG_FILE" || fail "optional cron failure hid healthy backup startup"

# A failed global firewall stage must not skip resource-limit preparation for
# an independent local SOCKS worker in backup mode.
reset
FAIL_RULES=12
MOCK_SS_CGROUPS=1
SOCKS5_ENABLE=same
expect_ressp_status 12 "backup global failure still prepares local cgroups"
called cgroups_enabled_probe
called cgroup_mkdir:/sys/fs/cgroup/cpu/shadowsocksr
called cgroup_mkdir:/sys/fs/cgroup/memory/shadowsocksr
called cgroup_write:/sys/fs/cgroup/cpu/shadowsocksr/cpu.shares
called cgroup_write:/sys/fs/cgroup/memory/shadowsocksr/memory.limit_in_bytes
called start_local
backup_cgroup_line=$(grep -n -F -x cgroups_enabled_probe "$CALL_LOG" | head -n 1 | cut -d: -f1)
backup_local_line=$(grep -n -F -x start_local "$CALL_LOG" | head -n 1 | cut -d: -f1)
[ "$backup_cgroup_line" -lt "$backup_local_line" ] ||
	fail "backup local worker was launched before its cgroup setup"
# Exercise the shutdown contract with injected service and cleanup failures.
SS_RULES=mock_ss_rules
mock_ss_rules() { record "ss_rules:$1"; return "${FAIL_SS_RULES:-0}"; }
ss_stop_process_pattern() {
	record stop_monitor
	return "${FAIL_MONITOR_STOP:-0}"
}
ss_stop_named_processes() {
	record "stop_named:$*"
	return "${FAIL_NAMED_STOP:-0}"
}
ss_cgroup_cleanup_move_tasks() {
	record "cgroup_move:$1"
	case "$1" in
		/sys/fs/cgroup/cpu/shadowsocksr) return "${FAIL_CGROUP_CPU_MOVE:-0}" ;;
		/sys/fs/cgroup/memory/shadowsocksr) return "${FAIL_CGROUP_MEMORY_MOVE:-0}" ;;
		*) return 90 ;;
	esac
}
ss_cgroup_cleanup_remove_dir() {
	record "cgroup_remove:$1"
	case "$1" in
		/sys/fs/cgroup/cpu/shadowsocksr) return "${FAIL_CGROUP_CPU_REMOVE:-0}" ;;
		/sys/fs/cgroup/memory/shadowsocksr) return "${FAIL_CGROUP_MEMORY_REMOVE:-0}" ;;
		*) return 90 ;;
	esac
}
clear_iptable() { record clear_iptable; return "${FAIL_CLEAR_IPTABLE:-0}"; }
ss_restart_dhcpd() { record restart_dhcpd; return "${FAIL_RESTART_DHCPD:-0}"; }
ss_run_detect() { record detect; return "${FAIL_DETECT_SCRIPT:-0}"; }
ss_dnsmasq_remove_exact_directive() {
	record "dnsmasq_remove:$2"
	return "${FAIL_DNSMASQ_CLEANUP:-0}"
}
rm() {
	if [ "$1" = "-rf" ] && [ "$2" = "/tmp/cdn" ]; then
		record rm_cdn
		return 0
	fi
	command rm "$@"
}
close_reset() {
	: > "$CALL_LOG"
	: > "$LOG_FILE"
	pppoemwan=0
	unset FAIL_SS_RULES FAIL_MONITOR_STOP FAIL_NAMED_STOP
	unset FAIL_RESTART_DHCPD FAIL_DETECT_SCRIPT FAIL_DNSMASQ_CLEANUP
	unset FAIL_CLEAR_IPTABLE FAIL_CGROUP_CPU_MOVE FAIL_CGROUP_CPU_REMOVE
	unset FAIL_CGROUP_MEMORY_MOVE FAIL_CGROUP_MEMORY_REMOVE
}
close_expect_status() {
	expected=$1
	label=$2
	if ssp_close; then actual=0; else actual=$?; fi
	[ "$actual" -eq "$expected" ] || fail "$label returned $actual, expected $expected"
}
close_called() { grep -Fqx "$1" "$CALL_LOG" || fail "shutdown missed stage: $1"; }
close_not_called() { if grep -Fqx "$1" "$CALL_LOG"; then fail "shutdown unexpectedly ran stage: $1"; fi; }

# kill_process must retain the first helper failure, including UNKNOWN (2),
# while still attempting the second process group.
close_reset
FAIL_MONITOR_STOP=2
FAIL_NAMED_STOP=73
if kill_process; then actual=0; else actual=$?; fi
[ "$actual" -eq 2 ] || fail "kill_process flattened or replaced first UNKNOWN status (got $actual)"
close_called stop_monitor
close_called 'stop_named:v2ray xray ss-redir ssr-redir ss-local trojan ipt2socks srelay ssr-server chinadns-ng dns2tcp dnsproxy microsocks'

close_reset
FAIL_NAMED_STOP=74
if kill_process; then actual=0; else actual=$?; fi
[ "$actual" -eq 74 ] || fail "kill_process lost daemon stop status when monitor stop succeeded"
close_called stop_monitor
close_called 'stop_named:v2ray xray ss-redir ssr-redir ss-local trojan ipt2socks srelay ssr-server chinadns-ng dns2tcp dnsproxy microsocks'

close_reset
close_expect_status 0 "healthy shutdown"
close_called stop_monitor
close_called 'stop_named:v2ray xray ss-redir ssr-redir ss-local trojan ipt2socks srelay ssr-server chinadns-ng dns2tcp dnsproxy microsocks'
close_called 'ss_rules:-f'
close_called 'cgroup_move:/sys/fs/cgroup/cpu/shadowsocksr'
close_called 'cgroup_remove:/sys/fs/cgroup/cpu/shadowsocksr'
close_called 'cgroup_move:/sys/fs/cgroup/memory/shadowsocksr'
close_called 'cgroup_remove:/sys/fs/cgroup/memory/shadowsocksr'
close_called clear_iptable
close_called 'dnsmasq_remove:no-resolv'
close_called 'dnsmasq_remove:conf-dir=/tmp/dnsmasq.dom/'
close_called restart_dhcpd
close_called detect

close_reset
FAIL_CGROUP_CPU_MOVE=77
close_expect_status 77 "CPU cgroup task migration failure propagation"
close_called 'cgroup_move:/sys/fs/cgroup/cpu/shadowsocksr'
close_called 'cgroup_remove:/sys/fs/cgroup/cpu/shadowsocksr'
close_called 'cgroup_move:/sys/fs/cgroup/memory/shadowsocksr'
close_called 'cgroup_remove:/sys/fs/cgroup/memory/shadowsocksr'
grep -Fq 'Shadowsocks cgroup cleanup failed (status=77)' "$LOG_FILE" ||
	fail "CPU cgroup cleanup failure was not logged"

close_reset
FAIL_CGROUP_MEMORY_REMOVE=78
close_expect_status 78 "memory cgroup directory removal failure propagation"
close_called 'cgroup_move:/sys/fs/cgroup/cpu/shadowsocksr'
close_called 'cgroup_remove:/sys/fs/cgroup/cpu/shadowsocksr'
close_called 'cgroup_move:/sys/fs/cgroup/memory/shadowsocksr'
close_called 'cgroup_remove:/sys/fs/cgroup/memory/shadowsocksr'
grep -Fq 'Shadowsocks cgroup cleanup failed (status=78)' "$LOG_FILE" ||
	fail "memory cgroup removal failure was not logged"

close_reset
FAIL_RESTART_DHCPD=73
close_expect_status 73 "DNSMasq restart failure propagation"
close_called restart_dhcpd
close_called detect
grep -Fq 'DNSMasq service restart after Shadowsocks shutdown failed (status=73)' "$LOG_FILE" || fail "DNSMasq restart failure was not logged"

close_reset
FAIL_CLEAR_IPTABLE=73
close_expect_status 73 "SOCKS5 INPUT firewall cleanup failure propagation"
close_called clear_iptable
close_called restart_dhcpd
close_called detect
grep -Fq 'Shadowsocks INPUT firewall cleanup failed (status=73)' "$LOG_FILE" || fail "INPUT cleanup failure was not logged"

close_reset
FAIL_DNSMASQ_CLEANUP=74
FAIL_CLEAR_IPTABLE=75
FAIL_RESTART_DHCPD=76
close_expect_status 74 "first shutdown error preservation"
close_called clear_iptable
close_called restart_dhcpd
close_called detect

close_reset
FAIL_MONITOR_STOP=2
FAIL_NAMED_STOP=73
close_expect_status 2 "proxy UNKNOWN state is preserved through shutdown"
close_not_called rm_cdn
close_not_called restart_dhcpd
close_not_called detect
grep -Fq 'Proxy process stop incomplete (status=2)' "$LOG_FILE" || fail "proxy stop status was not logged"

echo "Shadowsocks startup/shutdown status regression: PASS"
 
# Profile 2 (oversea mode) must atomically replace legacy include directives,
# validate the staged file, preserve unrelated options and restart DNSMasq once.
. "$DNSMASQ_HELPER"
DNSMASQ_BIN="$TMP_DIR/dnsmasq-test"
DNSMASQ_CHECK_LOG="$TMP_DIR/dnsmasq-check.log"
export DNSMASQ_CHECK_LOG
cat > "$DNSMASQ_BIN" <<'DNSMASQ_STUB'
#!/bin/sh
[ "$1" = "--test" ] && [ "$2" = "-C" ] || exit 90
printf '%s\n' "$3" >> "$DNSMASQ_CHECK_LOG"
[ "${FAIL_DNSMASQ_TEST:-0}" -eq 0 ] || exit "$FAIL_DNSMASQ_TEST"
[ "$(grep -Fxc 'conf-dir=/etc/storage/dnsmasq.oversea' "$3")" -eq 1 ] || exit 91
exit 0
DNSMASQ_STUB
chmod 755 "$DNSMASQ_BIN"

PROFILE_CONFIG="$TMP_DIR/dnsmasq-oversea.conf"
PROFILE_ORIGINAL="$TMP_DIR/dnsmasq-oversea.original"
write_oversea_config() {
	cat > "$1" <<'DNSMASQ_CONFIG'
interface=br0
conf-dir=/etc/storage/dnsmasq-ss.d
conf-dir=/etc/storage/dnsmasq-ss.d/
conf-dir=/etc/storage/dnsmasq.oversea
conf-dir=/etc/storage/dnsmasq.oversea/
conf-dir=/etc/storage/dnsmasq.oversea-custom
min-cache-ttl=73
dns-forward-max=41
DNSMASQ_CONFIG
}
profile_expect_status() {
	expected=$1
	if ss_publish_and_restart_dnsmasq "$PROFILE_CONFIG" "$DNSMASQ_BIN" 2; then
		actual=0
	else
		actual=$?
	fi
	[ "$actual" -eq "$expected" ] || fail "oversea DNSMasq profile returned $actual, expected $expected"
}

# Successful publication removes all old exact directives but preserves
# similarly named includes and existing cache values.
: > "$CALL_LOG"
: > "$DNSMASQ_CHECK_LOG"
write_oversea_config "$PROFILE_CONFIG"
cp -p "$PROFILE_CONFIG" "$PROFILE_ORIGINAL"
unset FAIL_DNSMASQ_TEST FAIL_RESTART_DHCPD
profile_expect_status 0
[ "$(grep -Fxc 'conf-dir=/etc/storage/dnsmasq.oversea' "$PROFILE_CONFIG")" -eq 1 ] || fail "oversea include was not published exactly once"
[ "$(grep -Fxc 'conf-dir=/etc/storage/dnsmasq-ss.d' "$PROFILE_CONFIG" || true)" -eq 0 ] || fail "legacy Shadowsocks include remained"
[ "$(grep -Fxc 'conf-dir=/etc/storage/dnsmasq-ss.d/' "$PROFILE_CONFIG" || true)" -eq 0 ] || fail "legacy trailing-slash Shadowsocks include remained"
[ "$(grep -Fxc 'conf-dir=/etc/storage/dnsmasq.oversea/' "$PROFILE_CONFIG" || true)" -eq 0 ] || fail "legacy trailing-slash oversea include remained"
grep -Fqx 'conf-dir=/etc/storage/dnsmasq.oversea-custom' "$PROFILE_CONFIG" || fail "near-match include was modified"
grep -Fqx 'min-cache-ttl=73' "$PROFILE_CONFIG" || fail "oversea profile changed min-cache-ttl"
grep -Fqx 'dns-forward-max=41' "$PROFILE_CONFIG" || fail "oversea profile changed dns-forward-max"
[ "$(grep -Fxc restart_dhcpd "$CALL_LOG")" -eq 1 ] || fail "oversea publication restarted DNSMasq more than once"
[ "$(wc -l < "$DNSMASQ_CHECK_LOG" | tr -d ' ')" -eq 1 ] || fail "oversea staged config was not validated exactly once"

# A failed staged validation must leave the live config untouched and skip restart.
: > "$CALL_LOG"
: > "$DNSMASQ_CHECK_LOG"
write_oversea_config "$PROFILE_CONFIG"
cp -p "$PROFILE_CONFIG" "$PROFILE_ORIGINAL"
FAIL_DNSMASQ_TEST=27
export FAIL_DNSMASQ_TEST
profile_expect_status 1
cmp -s "$PROFILE_CONFIG" "$PROFILE_ORIGINAL" || fail "oversea validation failure changed live config"
[ "$(grep -Fc restart_dhcpd "$CALL_LOG" || true)" -eq 0 ] || fail "oversea validation failure restarted DNSMasq"
unset FAIL_DNSMASQ_TEST

# A restart failure restores the complete previous file, attempts rollback
# restart and preserves the original service-restart error.
: > "$CALL_LOG"
: > "$DNSMASQ_CHECK_LOG"
write_oversea_config "$PROFILE_CONFIG"
cp -p "$PROFILE_CONFIG" "$PROFILE_ORIGINAL"
FAIL_RESTART_DHCPD=43
profile_expect_status 43
cmp -s "$PROFILE_CONFIG" "$PROFILE_ORIGINAL" || fail "oversea restart failure did not restore original config"
[ "$(grep -Fxc restart_dhcpd "$CALL_LOG")" -eq 2 ] || fail "oversea rollback did not attempt exactly one recovery restart"
unset FAIL_RESTART_DHCPD

echo "Shadowsocks DNSMasq profile-2 atomic publication regression: PASS"
# Invalid configuration must never stop the currently working DNS proxy.
reset
FAIL_PDNSD_READ=73
expect_dns_proxy_restart_status 73 "DNS proxy selector read failure"
not_called stop_dns_proxy
not_called start_dns_proxy

reset
FAIL_TUNNEL_READ=74
expect_dns_proxy_restart_status 74 "DNS upstream read failure"
not_called stop_dns_proxy
not_called start_dns_proxy

reset
MOCK_TUNNEL_FORWARD=nil
expect_dns_proxy_restart_status 1 "empty DNS upstream"
not_called stop_dns_proxy
not_called start_dns_proxy

reset
MOCK_PDNSD_ENABLE=2
expect_dns_proxy_restart_status 1 "unsupported DNS proxy selector"
not_called stop_dns_proxy
not_called start_dns_proxy

reset
MOCK_TUNNEL_FORWARD='   #53'
expect_dns_proxy_restart_status 1 "whitespace-only DNS upstream"
not_called stop_dns_proxy
not_called start_dns_proxy

reset
MOCK_TUNNEL_FORWARD='8.8.8.8 extra#53'
expect_dns_proxy_restart_status 1 "whitespace within DNS upstream"
not_called stop_dns_proxy
not_called start_dns_proxy

reset
MOCK_PDNSD_ENABLE=1
MOCK_TUNNEL_FORWARD=9.9.9.9#53
expect_dns_proxy_restart_status 0 "valid dns2tcp restart"
called get:pdnsd_enable
called get:tunnel_forward
called stop_dns_proxy
called "ipset:add gfwlist 9.9.9.9"
called "run_bin:$MOCK_BIN/dns2tcp -L127.0.0.1#5353 -R9.9.9.9"
selector_line=$(grep -n "^get:pdnsd_enable$" "$CALL_LOG" | head -n 1 | cut -d: -f1)
upstream_line=$(grep -n "^get:tunnel_forward$" "$CALL_LOG" | head -n 1 | cut -d: -f1)
stop_line=$(grep -n "^stop_dns_proxy$" "$CALL_LOG" | head -n 1 | cut -d: -f1)
[ "$selector_line" -lt "$stop_line" ] || fail "DNS selector read happened after proxy shutdown"
[ "$upstream_line" -lt "$stop_line" ] || fail "DNS upstream read happened after proxy shutdown"

reset
FAIL_DNS_PROXY_STOP=26
expect_dns_proxy_restart_status 26 "DNS proxy stop failure"
not_called start_dns_proxy

reset
FAIL_DNS_PROXY_START=31
expect_dns_proxy_restart_status 31 "DNS proxy start failure"
called stop_dns_proxy
called "ipset:add gfwlist 8.8.8.8"
called "run_bin:$MOCK_BIN/dnsproxy -d -p 5353 -R 8.8.8.8"
called 'stop_named:dnsproxy'

# A missing selected executable must be detected before touching the live daemon.
reset
mkdir -p "$TMP_DIR/no-dns-bin"
saved_path=$PATH
PATH="$TMP_DIR/no-dns-bin"
export PATH
expect_dns_proxy_restart_status 127 "DNS proxy executable missing"
PATH=$saved_path
export PATH
not_called stop_dns_proxy
not_called start_dns_proxy

echo "Shadowsocks DNS proxy preflight regression: PASS"

# Execute the actual CLI case statement with controlled service stubs. Replace
# only the privileged cache-drop redirection so the stop gate is testable on a
# host runner without touching /proc.
case_line=$(grep -n -F 'case $1 in' "$SCRIPT" | cut -d: -f1)
[ -n "$case_line" ] || fail "cannot locate Shadowsocks CLI case statement"
CLI_ACTIONS="$TMP_DIR/shadowsocks-cli-actions.sh"
cat > "$CLI_ACTIONS" <<'EOF_CLI'
#!/bin/sh
: "${CALL_LOG:?}"
ssp_close() {
	printf '%s\n' ssp_close >> "$CALL_LOG"
	return "$MOCK_CLOSE_STATUS"
}
ssp_start() {
	printf '%s\n' ssp_start >> "$CALL_LOG"
	return 0
}
ressp() {
	printf '%s\n' ressp >> "$CALL_LOG"
	return 0
}
# The CLI's regression stub stands in for the lock runner, but preserves the
# same close-before-start gate exercised by the real locked action helper.
ss_lifecycle_lock_run() {
	case "$1" in
		stop) ssp_close ;;
		restart)
			ssp_close || return $?
			ssp_start || return $?
			;;
		reserver)
			ssp_close || return $?
			ressp || return $?
			;;
		*) return 2 ;;
	esac
}
EOF_CLI
sed -n "${case_line},/^esac$/p" "$SCRIPT" |
	sed 's#echo 3 > /proc/sys/vm/drop_caches#echo drop_caches >> "$CALL_LOG"#g' >> "$CLI_ACTIONS"

expect_cli_shutdown_status() {
	action=$1
	expected=$2
	: > "$CALL_LOG"
	if MOCK_CLOSE_STATUS="$expected" CALL_LOG="$CALL_LOG" \
		sh "$CLI_ACTIONS" "$action" >/dev/null 2>&1; then
		actual=0
	else
		actual=$?
	fi
	[ "$actual" -eq "$expected" ] ||
		fail "$action CLI returned $actual, expected exact shutdown status $expected"
	[ "$(wc -l < "$CALL_LOG" | tr -d ' ')" -eq 1 ] ||
		fail "$action CLI performed follow-up work after shutdown failure"
	called ssp_close
	not_called ssp_start
	not_called ressp
	not_called drop_caches
}

expect_cli_shutdown_status stop 61
expect_cli_shutdown_status restart 62
expect_cli_shutdown_status reserver 63

echo "Shadowsocks CLI shutdown status regression: PASS"


# Verify the real ss-rules cleanup entrypoint and startup pipeline preserve
# their first failing operation status even when logging succeeds.
RULES_SCRIPT="$HERE/../scripts/ss-rules"
FLUSH_CASE_SCRIPT="$TMP_DIR/ss-rules-flush-case.sh"
{
	cat <<'EOF_FLUSH_HEADER'
#!/bin/sh
loger() { printf 'log:%s\n' "$*" >> "$CALL_LOG"; return 0; }
flush_r() { return "${MOCK_FLUSH_STATUS:-0}"; }
case "$1" in
EOF_FLUSH_HEADER
	sed -n '/^[[:space:]]*f)/,/^[[:space:]]*;;/p' "$RULES_SCRIPT"
	cat <<'EOF_FLUSH_FOOTER'
		*) exit 2 ;;
esac
EOF_FLUSH_FOOTER
} > "$FLUSH_CASE_SCRIPT"

if CALL_LOG="$CALL_LOG" MOCK_FLUSH_STATUS=0 sh "$FLUSH_CASE_SCRIPT" f; then
	flush_actual=0
else
	flush_actual=$?
fi
[ "$flush_actual" -eq 0 ] || fail "ss-rules -f rejected successful cleanup"
: > "$CALL_LOG"
if CALL_LOG="$CALL_LOG" MOCK_FLUSH_STATUS=61 sh "$FLUSH_CASE_SCRIPT" f; then
	flush_actual=0
else
	flush_actual=$?
fi
[ "$flush_actual" -eq 61 ] || fail "ss-rules -f masked cleanup failure (got $flush_actual)"
grep -Fq 'Flush failed!' "$CALL_LOG" || fail "ss-rules -f did not log cleanup failure"

PIPELINE_SCRIPT="$TMP_DIR/ss-rules-start-pipeline.sh"
{
	cat <<'EOF_PIPELINE_HEADER'
#!/bin/sh
loger() { printf 'log:%s\n' "$*" >> "$CALL_LOG"; return 0; }
run_stage() {
	printf '%s\n' "$1" >> "$CALL_LOG"
	[ "$1" != "$MOCK_FAIL_STAGE" ] || return "$MOCK_FAIL_STATUS"
	return 0
}
flush_r() { run_stage flush_r; }
fw_rule() { run_stage fw_rule; }
ipset_r() { run_stage ipset_r; }
ac_rule() { run_stage ac_rule; }
tp_rule() { run_stage tp_rule; }
gen_include() { run_stage gen_include; }
EOF_PIPELINE_HEADER
	sed -n '/^if flush_r && fw_rule && ipset_r && ac_rule && tp_rule && gen_include; then$/,/^fi$/p' "$RULES_SCRIPT"
} > "$PIPELINE_SCRIPT"

: > "$CALL_LOG"
if CALL_LOG="$CALL_LOG" MOCK_FAIL_STAGE=none MOCK_FAIL_STATUS=42 sh "$PIPELINE_SCRIPT"; then
	pipeline_actual=0
else
	pipeline_actual=$?
fi
[ "$pipeline_actual" -eq 0 ] || fail "ss-rules accepted a healthy firewall pipeline as failure"
for stage in flush_r fw_rule ipset_r ac_rule tp_rule gen_include; do
	grep -Fqx "$stage" "$CALL_LOG" || fail "ss-rules skipped healthy stage $stage"
done

for failed_stage in flush_r fw_rule ipset_r ac_rule tp_rule gen_include; do
	: > "$CALL_LOG"
	if CALL_LOG="$CALL_LOG" MOCK_FAIL_STAGE="$failed_stage" MOCK_FAIL_STATUS=42 sh "$PIPELINE_SCRIPT"; then
		pipeline_actual=0
	else
		pipeline_actual=$?
	fi
	[ "$pipeline_actual" -eq 42 ] ||
		fail "ss-rules masked $failed_stage failure (got $pipeline_actual)"
	grep -Fq 'Start failed!' "$CALL_LOG" ||
		fail "ss-rules did not log $failed_stage failure"
	awk -v failed="$failed_stage" '
		$0 == failed { found=1; next }
		found && ($0 == "fw_rule" || $0 == "ipset_r" || $0 == "ac_rule" ||
		          $0 == "tp_rule" || $0 == "gen_include") { exit 1 }
		END { if (!found) exit 2 }
	' "$CALL_LOG" || fail "ss-rules continued after $failed_stage failed"
done

echo "Shadowsocks firewall and cleanup status propagation regression: PASS"

# gen_include must not publish partial snapshots when iptables-save/filtering,
# extraction, or the final same-directory rename fails.
RULES_SCRIPT="$HERE/../scripts/ss-rules"
INCLUDE_FIXTURE="$TMP_DIR/ss-rules-gen-include.sh"
INCLUDE_DIR="$TMP_DIR/ss-rules-include"
INCLUDE_FWI="$INCLUDE_DIR/shadowsocks_iptables.save"
INCLUDE_CALL_LOG="$TMP_DIR/ss-rules-gen-include.calls"
INCLUDE_MOCK_BIN="$TMP_DIR/ss-rules-gen-include-bin"
mkdir -p "$INCLUDE_DIR" "$INCLUDE_MOCK_BIN"
cat > "$INCLUDE_MOCK_BIN/iptables-save" <<'EOF_INCLUDE_SAVE_MOCK'
#!/bin/sh
save_call=$(wc -l < "$MOCK_CALL_LOG")
save_call=$((save_call + 1))
printf 'save:%s\n' "$*" >> "$MOCK_CALL_LOG"
if [ "$save_call" -eq "$MOCK_FAIL_SAVE_CALL" ]; then
	exit "$MOCK_FAIL_SAVE_STATUS"
fi
case "$*" in
	"") cat "$MOCK_ALL_SAVE" ;;
	"-t nat") cat "$MOCK_NAT_SAVE" ;;
	"-t mangle") cat "$MOCK_MANGLE_SAVE" ;;
	*) exit 64 ;;
esac
EOF_INCLUDE_SAVE_MOCK
chmod 755 "$INCLUDE_MOCK_BIN/iptables-save"
{
	cat <<'EOF_INCLUDE_HEADER'
#!/bin/sh
. "$DNSMASQ_HELPER"
MOCK_AWK_CALL=0
MOCK_GREP_CALL=0
MOCK_SED_CALL=0
awk() {
	MOCK_AWK_CALL=$((MOCK_AWK_CALL + 1))
	if [ "$MOCK_AWK_CALL" -eq "${MOCK_FAIL_AWK_CALL}" ]; then
		return "${MOCK_FAIL_AWK_STATUS}"
	fi
	command awk "$@"
}
grep() {
	MOCK_GREP_CALL=$((MOCK_GREP_CALL + 1))
	if [ "$MOCK_GREP_CALL" -eq "${MOCK_FAIL_GREP_CALL}" ]; then
		return "${MOCK_FAIL_GREP_STATUS}"
	fi
	command grep "$@"
}
sed() {
	MOCK_SED_CALL=$((MOCK_SED_CALL + 1))
	if [ "$MOCK_SED_CALL" -eq "${MOCK_FAIL_SED_CALL}" ]; then
		return "${MOCK_FAIL_SED_STATUS}"
	fi
	command sed "$@"
}
mv() {
	if [ "${MOCK_FAIL_MV_STATUS}" -ne 0 ]; then
		return "$MOCK_FAIL_MV_STATUS"
	fi
	command mv "$@"
}
EOF_INCLUDE_HEADER
	sed -n '/^ss_gen_include_cleanup() {/,/^}/p' "$RULES_SCRIPT"
	sed -n '/^gen_include() {/,/^}/p' "$RULES_SCRIPT"
	cat <<'EOF_INCLUDE_FOOTER'
gen_include
EOF_INCLUDE_FOOTER
} > "$INCLUDE_FIXTURE"
cat > "$INCLUDE_DIR/all.save" <<'EOF_ALL_SAVE'
*filter
:INPUT ACCEPT [0:0]
-A INPUT -m comment --comment SS_SPEC_FILTER -j ACCEPT
COMMIT
*nat
:PREROUTING ACCEPT [0:0]
-A PREROUTING -m comment --comment SS_SPEC_NAT_FULL_ONLY -j ACCEPT
COMMIT
*mangle
:OUTPUT ACCEPT [0:0]
-A OUTPUT -m comment --comment SS_SPEC_MANGLE_FULL_ONLY -j ACCEPT
COMMIT
EOF_ALL_SAVE
cat > "$INCLUDE_DIR/nat.save" <<'EOF_NAT_SAVE'
*nat
:PREROUTING ACCEPT [0:0]
-A PREROUTING -m comment --comment SS_SPEC_NAT_TABLE_ONLY -j SS_SPEC_WAN_AC
-A PREROUTING -m comment --comment SS_SPEC_NAT_SECOND_TABLE_ONLY -j SS_SPEC_WAN_DG
-A INPUT -m comment --comment SS_SPEC_NAT_INPUT -j ACCEPT
COMMIT
EOF_NAT_SAVE
cat > "$INCLUDE_DIR/mangle.save" <<'EOF_MANGLE_SAVE'
*mangle
:OUTPUT ACCEPT [0:0]
-A OUTPUT -m comment --comment SS_SPEC_MANGLE_TABLE_ONLY -j RETURN
COMMIT
EOF_MANGLE_SAVE

run_gen_include() {
	save_fail_call=$1
	save_fail_status=$2
	awk_fail_call=$3
	awk_fail_status=$4
	grep_fail_call=$5
	grep_fail_status=$6
	sed_fail_call=$7
	sed_fail_status=$8
	mv_fail_status=$9
	: > "$INCLUDE_CALL_LOG"
	PATH="$INCLUDE_MOCK_BIN:$PATH" DNSMASQ_HELPER="$DNSMASQ_HELPER" FWI="$INCLUDE_FWI" \
		MOCK_CALL_LOG="$INCLUDE_CALL_LOG" \
		MOCK_ALL_SAVE="$INCLUDE_DIR/all.save" \
		MOCK_NAT_SAVE="$INCLUDE_DIR/nat.save" \
		MOCK_MANGLE_SAVE="$INCLUDE_DIR/mangle.save" \
		MOCK_FAIL_SAVE_CALL="$save_fail_call" \
		MOCK_FAIL_SAVE_STATUS="$save_fail_status" \
		MOCK_FAIL_AWK_CALL="$awk_fail_call" \
		MOCK_FAIL_AWK_STATUS="$awk_fail_status" \
		MOCK_FAIL_GREP_CALL="$grep_fail_call" \
		MOCK_FAIL_GREP_STATUS="$grep_fail_status" \
		MOCK_FAIL_SED_CALL="$sed_fail_call" \
		MOCK_FAIL_SED_STATUS="$sed_fail_status" \
		MOCK_FAIL_MV_STATUS="$mv_fail_status" \
		sh "$INCLUDE_FIXTURE"
}

assert_no_include_stage_left() {
	stage_count=$(find "$INCLUDE_DIR" -mindepth 1 -maxdepth 1 -type d \
		-name '.shadowsocks-iptables-save.*' | wc -l | tr -d ' ')
	[ "$stage_count" -eq 0 ] || fail "gen_include left $stage_count private staging directories"
}

printf 'stale-good-generation\n' > "$INCLUDE_FWI"
: > "$INCLUDE_CALL_LOG"
if run_gen_include 0 1 0 55 0 2 0 3 0; then include_actual=0; else include_actual=$?; fi
[ "$include_actual" -eq 0 ] || fail "gen_include rejected healthy iptables snapshots"
grep -Fqx '*filter' "$INCLUDE_FWI" || fail "gen_include omitted the full-save filter table boundary"
[ "$(grep -Fxc '*nat' "$INCLUDE_FWI")" -eq 1 ] ||
	fail "gen_include emitted duplicate nat table sections"
[ "$(grep -Fxc '*mangle' "$INCLUDE_FWI")" -eq 1 ] ||
	fail "gen_include emitted duplicate mangle table sections"
if grep -Fq 'SS_SPEC_NAT_FULL_ONLY' "$INCLUDE_FWI"; then
	fail "gen_include replayed nat rules from the full-table snapshot"
fi
if grep -Fq 'SS_SPEC_MANGLE_FULL_ONLY' "$INCLUDE_FWI"; then
	fail "gen_include replayed mangle rules from the full-table snapshot"
fi
[ "$(grep -Fc 'SS_SPEC_NAT_TABLE_ONLY' "$INCLUDE_FWI")" -eq 1 ] ||
	fail "gen_include did not emit the nat-specific snapshot exactly once"
[ "$(grep -Fc 'SS_SPEC_MANGLE_TABLE_ONLY' "$INCLUDE_FWI")" -eq 1 ] ||
	fail "gen_include did not emit the mangle-specific snapshot exactly once"
grep -Fq 'if iptables-save -c > "$ss_restore_stage_dir/all.save"; then :; else' "$INCLUDE_FWI" ||
	fail "gen_include omitted the checked iptables-save snapshot"
grep -Fq 'if grep -v "SS_SPEC" "$ss_restore_stage_dir/all.save" > "$ss_restore_stage_dir/non-shadowsocks.save"; then' "$INCLUDE_FWI" ||
	fail "gen_include omitted the checked non-Shadowsocks rule filtering step"
grep -Fq 'if iptables-restore -c < "$ss_restore_stage_dir/non-shadowsocks.save"; then' "$INCLUDE_FWI" ||
	fail "gen_include omitted the checked non-Shadowsocks restore command"
grep -Fqx 'iptables-restore -n <<-EOT' "$INCLUDE_FWI" ||
	fail "gen_include omitted the private rule restore command"
grep -Fqx 'EOT' "$INCLUDE_FWI" || fail "gen_include did not terminate the restore heredoc"
grep -Fq 'ss_nat_prerouting_insert_position = ss_nat_prerouting_insert_position + 1' "$INCLUDE_FWI" ||
	fail "gen_include did not defer NAT PREROUTING positions until after non-Shadowsocks restore"
[ "$(grep -c '^save:' "$INCLUDE_CALL_LOG")" -eq 3 ] ||
	fail "gen_include did not capture the complete, nat and mangle snapshots exactly once"
assert_no_include_stage_left

# The published include must not mask failures from its runtime save/filter/restore
# path, and must not continue to the Shadowsocks restore after a prerequisite fails.
INCLUDE_RUNTIME_BIN="$TMP_DIR/ss-rules-runtime-bin"
INCLUDE_RUNTIME_CALLS="$INCLUDE_DIR/runtime.calls"
INCLUDE_RUNTIME_SAVE="$INCLUDE_DIR/runtime-all.save"
INCLUDE_RUNTIME_NAT_PREROUTING="$INCLUDE_DIR/runtime-nat-prerouting.list"
INCLUDE_RUNTIME_NON_SS="$INCLUDE_DIR/runtime-non-ss.save"
INCLUDE_RUNTIME_SS="$INCLUDE_DIR/runtime-ss.save"
INCLUDE_RUNTIME_RUN="$INCLUDE_DIR/runtime-include.sh"
SYSTEM_GREP=$(command -v grep)
mkdir -p "$INCLUDE_RUNTIME_BIN"
sed "s|/tmp/.shadowsocks-iptables-restore\.|$INCLUDE_DIR/.shadowsocks-iptables-restore.|g" \
	"$INCLUDE_FWI" > "$INCLUDE_RUNTIME_RUN" ||
	fail "could not relocate the private restore fixture directory"
cat > "$INCLUDE_RUNTIME_BIN/iptables-save" <<'EOF_RUNTIME_SAVE'
#!/bin/sh
printf 'save:%s\n' "$*" >> "$MOCK_RUNTIME_CALLS"
if [ "${MOCK_RUNTIME_SAVE_STATUS:-0}" -ne 0 ]; then
	printf 'partial-save-must-not-be-restored\n'
	exit "$MOCK_RUNTIME_SAVE_STATUS"
fi
cat "$MOCK_RUNTIME_SAVE"
EOF_RUNTIME_SAVE
cat > "$INCLUDE_RUNTIME_BIN/iptables-restore" <<'EOF_RUNTIME_RESTORE'
#!/bin/sh
printf 'restore:%s\n' "$*" >> "$MOCK_RUNTIME_CALLS"
case "$*" in
	-c)
		cat > "$MOCK_RUNTIME_NON_SS" || exit $?
		exit "${MOCK_RUNTIME_RESTORE_C_STATUS:-0}"
		;;
	-n)
		cat > "$MOCK_RUNTIME_SS" || exit $?
		exit "${MOCK_RUNTIME_RESTORE_N_STATUS:-0}"
		;;
	*) exit 64 ;;
esac
EOF_RUNTIME_RESTORE
cat > "$INCLUDE_RUNTIME_BIN/iptables" <<'EOF_RUNTIME_IPTABLES'
#!/bin/sh
printf 'iptables:%s\n' "$*" >> "$MOCK_RUNTIME_CALLS"
if [ "${MOCK_RUNTIME_IPTABLES_STATUS:-0}" -ne 0 ]; then
	exit "$MOCK_RUNTIME_IPTABLES_STATUS"
fi
case "$*" in
	"-t nat -L PREROUTING -n --line-number")
		cat "$MOCK_RUNTIME_NAT_PREROUTING"
		;;
	*) exit 64 ;;
esac
EOF_RUNTIME_IPTABLES
cat > "$INCLUDE_RUNTIME_BIN/grep" <<'EOF_RUNTIME_GREP'
#!/bin/sh
if [ "${MOCK_RUNTIME_GREP_STATUS:-0}" -ne 0 ]; then
	exit "$MOCK_RUNTIME_GREP_STATUS"
fi
exec "$MOCK_RUNTIME_GREP_BINARY" "$@"
EOF_RUNTIME_GREP
chmod 755 "$INCLUDE_RUNTIME_BIN/iptables-save" "$INCLUDE_RUNTIME_BIN/iptables-restore" \
	"$INCLUDE_RUNTIME_BIN/iptables" "$INCLUDE_RUNTIME_BIN/grep" || fail "could not create runtime restore mocks"
cat > "$INCLUDE_RUNTIME_SAVE" <<'EOF_RUNTIME_ALL'
*filter
:INPUT ACCEPT [0:0]
-A INPUT -m comment --comment USER_RULE -j ACCEPT
-A INPUT -m comment --comment SS_SPEC_OLD -j DROP
COMMIT
EOF_RUNTIME_ALL
cat > "$INCLUDE_DIR/runtime-expected-non-ss.save" <<'EOF_RUNTIME_EXPECTED'
*filter
:INPUT ACCEPT [0:0]
-A INPUT -m comment --comment USER_RULE -j ACCEPT
COMMIT
EOF_RUNTIME_EXPECTED
cat > "$INCLUDE_RUNTIME_NAT_PREROUTING" <<'EOF_RUNTIME_NAT_PREROUTING'
Chain PREROUTING (policy ACCEPT)
num  pkts bytes target     prot opt in     out     source               destination
12   0    0     RETURN     all  --  *      *       0.0.0.0/0            0.0.0.0/0 /* ADBYBY */
EOF_RUNTIME_NAT_PREROUTING
cat > "$INCLUDE_DIR/runtime-expected-calls" <<'EOF_RUNTIME_CALLS'
save:-c
restore:-c
iptables:-t nat -L PREROUTING -n --line-number
restore:-n
EOF_RUNTIME_CALLS
run_generated_include() {
	PATH="$INCLUDE_RUNTIME_BIN:$PATH" MOCK_RUNTIME_CALLS="$INCLUDE_RUNTIME_CALLS" \
		MOCK_RUNTIME_GREP_BINARY="$SYSTEM_GREP" \
		MOCK_RUNTIME_SAVE="$INCLUDE_RUNTIME_SAVE" \
		MOCK_RUNTIME_NON_SS="$INCLUDE_RUNTIME_NON_SS" \
		MOCK_RUNTIME_SS="$INCLUDE_RUNTIME_SS" \
		MOCK_RUNTIME_SAVE_STATUS="$1" MOCK_RUNTIME_GREP_STATUS="$2" \
		MOCK_RUNTIME_RESTORE_C_STATUS="$3" MOCK_RUNTIME_RESTORE_N_STATUS="$4" \
		MOCK_RUNTIME_IPTABLES_STATUS="${5:-0}" \
		MOCK_RUNTIME_NAT_PREROUTING="$INCLUDE_RUNTIME_NAT_PREROUTING" \
		sh "$INCLUDE_RUNTIME_RUN"
}
assert_no_runtime_restore_stage_left() {
	runtime_stage_count=$(find "$INCLUDE_DIR" -mindepth 1 -maxdepth 1 -type d \
		-name '.shadowsocks-iptables-restore.*' | wc -l | tr -d ' ')
	[ "$runtime_stage_count" -eq 0 ] ||
		fail "generated include left $runtime_stage_count private runtime restore stages"
}

: > "$INCLUDE_RUNTIME_CALLS"
if run_generated_include 0 0 0 0; then runtime_actual=0; else runtime_actual=$?; fi
[ "$runtime_actual" -eq 0 ] || fail "generated include rejected valid non-Shadowsocks restore (got $runtime_actual)"
cmp -s "$INCLUDE_DIR/runtime-expected-non-ss.save" "$INCLUDE_RUNTIME_NON_SS" ||
	fail "generated include did not filter only SS_SPEC rules before restoring"
cmp -s "$INCLUDE_DIR/runtime-expected-calls" "$INCLUDE_RUNTIME_CALLS" ||
	fail "generated include did not query the restored NAT chain between non-SS and SS restores"
grep -Fqx -- '-I PREROUTING 13 -m comment --comment SS_SPEC_NAT_TABLE_ONLY -j SS_SPEC_WAN_AC' "$INCLUDE_RUNTIME_SS" ||
	fail "generated include did not restore the first NAT hook immediately after ADByBy"
grep -Fqx -- '-I PREROUTING 14 -m comment --comment SS_SPEC_NAT_SECOND_TABLE_ONLY -j SS_SPEC_WAN_DG' "$INCLUDE_RUNTIME_SS" ||
	fail "generated include did not preserve the second NAT hook's relative order"
[ "$(grep -Fc 'SS_SPEC_NAT_TABLE_ONLY' "$INCLUDE_RUNTIME_SS")" -eq 1 ] ||
	fail "runtime include replayed nat rules more than once"
[ "$(grep -Fc 'SS_SPEC_MANGLE_TABLE_ONLY' "$INCLUDE_RUNTIME_SS")" -eq 1 ] ||
	fail "runtime include replayed mangle rules more than once"
if grep -Fq 'SS_SPEC_NAT_FULL_ONLY' "$INCLUDE_RUNTIME_SS" ||
   grep -Fq 'SS_SPEC_MANGLE_FULL_ONLY' "$INCLUDE_RUNTIME_SS"; then
	fail "runtime include replayed nat/mangle rules from the full-table snapshot"
fi
[ "$(wc -l < "$INCLUDE_RUNTIME_CALLS" | tr -d ' ')" -eq 4 ] ||
	fail "generated include did not run save, non-SS restore, NAT lookup and SS restore exactly once"
assert_no_runtime_restore_stage_left

cat > "$INCLUDE_RUNTIME_NAT_PREROUTING" <<'EOF_RUNTIME_NO_ADBYBY'
Chain PREROUTING (policy ACCEPT)
num  pkts bytes target     prot opt in     out     source               destination
EOF_RUNTIME_NO_ADBYBY
: > "$INCLUDE_RUNTIME_CALLS"
if run_generated_include 0 0 0 0; then runtime_actual=0; else runtime_actual=$?; fi
[ "$runtime_actual" -eq 0 ] || fail "generated include rejected a NAT chain without an ADByBy rule"
grep -Fqx -- '-I PREROUTING 1 -m comment --comment SS_SPEC_NAT_TABLE_ONLY -j SS_SPEC_WAN_AC' "$INCLUDE_RUNTIME_SS" ||
	fail "generated include did not default the first NAT hook to position one"
grep -Fqx -- '-I PREROUTING 2 -m comment --comment SS_SPEC_NAT_SECOND_TABLE_ONLY -j SS_SPEC_WAN_DG' "$INCLUDE_RUNTIME_SS" ||
	fail "generated include did not preserve multiple NAT hooks when ADByBy is absent"
assert_no_runtime_restore_stage_left
echo "Shadowsocks generated nat PREROUTING order and ADByBy priority regression: PASS"

: > "$INCLUDE_RUNTIME_CALLS"
if run_generated_include 0 0 0 0 65; then runtime_actual=0; else runtime_actual=$?; fi
[ "$runtime_actual" -eq 65 ] || fail "generated include masked NAT PREROUTING listing failure (got $runtime_actual)"
[ "$(wc -l < "$INCLUDE_RUNTIME_CALLS" | tr -d ' ')" -eq 3 ] ||
	fail "generated include attempted SS rule restore after NAT PREROUTING listing failed"
if grep -Fq 'restore:-n' "$INCLUDE_RUNTIME_CALLS"; then
	fail "generated include restored Shadowsocks rules after NAT PREROUTING listing failed"
fi
assert_no_runtime_restore_stage_left
echo "Shadowsocks generated nat PREROUTING lookup failure propagation regression: PASS"

: > "$INCLUDE_RUNTIME_CALLS"
if run_generated_include 61 0 0 0; then runtime_actual=0; else runtime_actual=$?; fi
[ "$runtime_actual" -eq 61 ] || fail "generated include masked iptables-save failure (got $runtime_actual)"
[ "$(wc -l < "$INCLUDE_RUNTIME_CALLS" | tr -d ' ')" -eq 1 ] ||
	fail "generated include restored partial save output after iptables-save failed"
assert_no_runtime_restore_stage_left

: > "$INCLUDE_RUNTIME_CALLS"
if run_generated_include 0 62 0 0; then runtime_actual=0; else runtime_actual=$?; fi
[ "$runtime_actual" -eq 62 ] || fail "generated include masked grep failure (got $runtime_actual)"
[ "$(wc -l < "$INCLUDE_RUNTIME_CALLS" | tr -d ' ')" -eq 1 ] ||
	fail "generated include invoked restore after filtering failed"
assert_no_runtime_restore_stage_left

: > "$INCLUDE_RUNTIME_CALLS"
if run_generated_include 0 0 63 0; then runtime_actual=0; else runtime_actual=$?; fi
[ "$runtime_actual" -eq 63 ] || fail "generated include masked non-SS iptables-restore failure (got $runtime_actual)"
[ "$(wc -l < "$INCLUDE_RUNTIME_CALLS" | tr -d ' ')" -eq 2 ] ||
	fail "generated include continued to SS rules after non-SS restore failed"
assert_no_runtime_restore_stage_left

: > "$INCLUDE_RUNTIME_CALLS"
if run_generated_include 0 0 0 64; then runtime_actual=0; else runtime_actual=$?; fi
[ "$runtime_actual" -eq 64 ] || fail "generated include masked private iptables-restore failure (got $runtime_actual)"
assert_no_runtime_restore_stage_left

echo "Shadowsocks generated firewall include runtime pipeline status regression: PASS"
echo "Shadowsocks generated firewall include atomic publication regression: PASS"

for failed_save_call in 1 2 3; do
	printf 'last-good-save\n' > "$INCLUDE_FWI"
	if run_gen_include "$failed_save_call" 51 0 55 0 2 0 3 0; then include_actual=0; else include_actual=$?; fi
	[ "$include_actual" -eq 51 ] ||
		fail "gen_include masked iptables-save failure at call $failed_save_call (got $include_actual)"
	[ "$(cat "$INCLUDE_FWI")" = "last-good-save" ] ||
		fail "gen_include replaced the published file after iptables-save failure $failed_save_call"
	assert_no_include_stage_left
done

printf 'last-good-awk\n' > "$INCLUDE_FWI"
if run_gen_include 0 1 1 56 0 2 0 3 0; then include_actual=0; else include_actual=$?; fi
[ "$include_actual" -eq 56 ] || fail "gen_include masked AWK table-selection failure (got $include_actual)"
[ "$(cat "$INCLUDE_FWI")" = "last-good-awk" ] ||
	fail "gen_include replaced the published file after AWK table-selection failure"
assert_no_include_stage_left

for failed_grep_call in 1 2; do
	printf 'last-good-grep\n' > "$INCLUDE_FWI"
	if run_gen_include 0 1 0 55 "$failed_grep_call" 52 0 3 0; then include_actual=0; else include_actual=$?; fi
	[ "$include_actual" -eq 52 ] ||
		fail "gen_include masked grep failure at call $failed_grep_call (got $include_actual)"
	[ "$(cat "$INCLUDE_FWI")" = "last-good-grep" ] ||
		fail "gen_include published a partial file after grep failure $failed_grep_call"
	assert_no_include_stage_left
done

for failed_sed_call in 1 2 3; do
	printf 'last-good-sed\n' > "$INCLUDE_FWI"
	if run_gen_include 0 1 0 55 0 2 "$failed_sed_call" 53 0; then include_actual=0; else include_actual=$?; fi
	[ "$include_actual" -eq 53 ] ||
		fail "gen_include masked sed failure at call $failed_sed_call (got $include_actual)"
	[ "$(cat "$INCLUDE_FWI")" = "last-good-sed" ] ||
		fail "gen_include published a partial file after sed failure $failed_sed_call"
	assert_no_include_stage_left
done

printf 'last-good-rename\n' > "$INCLUDE_FWI"
if run_gen_include 0 1 0 55 0 2 0 3 54; then include_actual=0; else include_actual=$?; fi
[ "$include_actual" -eq 54 ] || fail "gen_include masked atomic rename failure (got $include_actual)"
[ "$(cat "$INCLUDE_FWI")" = "last-good-rename" ] ||
	fail "gen_include damaged the previously published file after rename failure"
assert_no_include_stage_left

# An empty nat/mangle selection is a legitimate snapshot (grep status 1).
: > "$INCLUDE_DIR/nat.save"
: > "$INCLUDE_DIR/mangle.save"
printf 'last-good-empty\n' > "$INCLUDE_FWI"
if run_gen_include 0 1 0 55 0 2 0 3 0; then include_actual=0; else include_actual=$?; fi
[ "$include_actual" -eq 0 ] || fail "gen_include treated an empty SS_SPEC table selection as a backend error"
grep -Fqx '*nat' "$INCLUDE_FWI" || fail "empty nat snapshot lost its table header"
grep -Fqx '*mangle' "$INCLUDE_FWI" || fail "empty mangle snapshot lost its table header"
assert_no_include_stage_left
echo "Shadowsocks generated firewall include failure and empty-table regressions: PASS"


# Each OUTPUT/PREROUTING access-control rule must report its own backend
# failure; a later successful iptables command must not hide an earlier one.
AC_RULE_FIXTURE="$TMP_DIR/ss-rules-ac-rule.sh"
{
	cat <<'EOF_AC_HEADER'
#!/bin/sh
ipt_n="mock_iptables -t nat"
OUTPUT=SS_SPEC_WAN_AC
TAG=SS_SPEC_
SSNU=7
mock_call=0
mock_iptables() {
	mock_call=$((mock_call + 1))
	printf '%s\n' "$*" >> "$CALL_LOG"
	if [ "$mock_call" -eq "$MOCK_FAIL_CALL" ]; then
		return "$MOCK_FAIL_STATUS"
	fi
	return 0
}
EOF_AC_HEADER
	sed -n '/^ac_rule() {/,/^}/p' "$HERE/../scripts/ss-rules"
	cat <<'EOF_AC_FOOTER'
if ac_rule; then actual=0; else actual=$?; fi
printf '%s\n' "$actual"
EOF_AC_FOOTER
} > "$AC_RULE_FIXTURE"

: > "$CALL_LOG"
if ac_rule_output=$(CALL_LOG="$CALL_LOG" MOCK_FAIL_CALL=0 MOCK_FAIL_STATUS=43 sh "$AC_RULE_FIXTURE"); then
	:
else
	fail "ac_rule rejected successful access-control rule creation"
fi
[ "$ac_rule_output" -eq 0 ] || fail "ac_rule did not return success for four successful commands"
[ "$(wc -l < "$CALL_LOG" | tr -d ' ')" -eq 4 ] ||
	fail "ac_rule did not create all four OUTPUT/PREROUTING commands"

for failed_call in 1 2 3 4; do
	: > "$CALL_LOG"
	if ac_rule_output=$(CALL_LOG="$CALL_LOG" MOCK_FAIL_CALL="$failed_call" MOCK_FAIL_STATUS=43 sh "$AC_RULE_FIXTURE"); then
		:
	else
		fail "ac_rule fixture could not execute failure case $failed_call"
	fi
	[ "$ac_rule_output" -eq 43 ] ||
		fail "ac_rule masked command $failed_call failure (got $ac_rule_output)"
	[ "$(wc -l < "$CALL_LOG" | tr -d ' ')" -eq "$failed_call" ] ||
		fail "ac_rule continued after command $failed_call failed"
done
echo "Shadowsocks access-control rule creation status propagation regression: PASS"


# The bypass and redirect rules are one atomic firewall stage: report the
# first failing iptables command instead of returning only the final command.
FW_RULE_FIXTURE="$TMP_DIR/ss-rules-fw-rule.sh"
{
	cat <<'EOF_FW_HEADER'
#!/bin/sh
ipt_n="mock_iptables -t nat"
LANCON=${MOCK_LANCON:-}
LAN_FP_IP=${MOCK_LAN_FP_IP:-}
PROXY_PORTS=--syn
local_port=1080
lanbip=
mock_call=0
mock_iptables() {
	mock_call=$((mock_call + 1))
	printf '%s\n' "$*" >> "$CALL_LOG"
	if [ "$mock_call" -eq "$MOCK_FAIL_CALL" ]; then
		return "$MOCK_FAIL_STATUS"
	fi
	return 0
}
mock_ipset_call=0
ipset() {
	if [ "$1" = "-!" ] && [ "$2" = "add" ]; then
		mock_ipset_call=$((mock_ipset_call + 1))
		printf 'ipset_add:%s:%s\n' "$3" "$4" >> "$IPSET_CALL_LOG"
		if [ "$mock_ipset_call" -eq "${MOCK_IPSET_FAIL_CALL:-0}" ]; then
			return "${MOCK_IPSET_FAIL_STATUS:-1}"
		fi
	fi
	return 0
}
loger() {
	return 0
}
EOF_FW_HEADER
	sed -n '/^fw_rule() {/,/^}/p' "$HERE/../scripts/ss-rules"
	cat <<'EOF_FW_FOOTER'
if fw_rule >/dev/null; then actual=0; else actual=$?; fi
printf '%s\n' "$actual"
EOF_FW_FOOTER
} > "$FW_RULE_FIXTURE"

: > "$CALL_LOG"
if fw_rule_output=$(CALL_LOG="$CALL_LOG" MOCK_FAIL_CALL=0 MOCK_FAIL_STATUS=47 sh "$FW_RULE_FIXTURE"); then
	:
else
	fail "fw_rule rejected a successful firewall rule sequence"
fi
[ "$fw_rule_output" -eq 0 ] || fail "fw_rule did not report success for ten successful commands"
[ "$(wc -l < "$CALL_LOG" | tr -d ' ')" -eq 10 ] ||
	fail "fw_rule did not execute all eight bypass, chain and redirect commands"

for failed_call in 1 2 3 4 5 6 7 8 9 10; do
	: > "$CALL_LOG"
	if fw_rule_output=$(CALL_LOG="$CALL_LOG" MOCK_FAIL_CALL="$failed_call" MOCK_FAIL_STATUS=47 sh "$FW_RULE_FIXTURE"); then
		:
	else
		fail "fw_rule fixture could not execute failure case $failed_call"
	fi
	[ "$fw_rule_output" -eq 47 ] ||
		fail "fw_rule masked iptables command $failed_call failure (got $fw_rule_output)"
	[ "$(wc -l < "$CALL_LOG" | tr -d ' ')" -eq "$failed_call" ] ||
		fail "fw_rule continued after iptables command $failed_call failed"
done
echo "Shadowsocks firewall bypass and redirect rule status propagation regression: PASS"


# All TPROXY route/rule operations must stop at and return the first backend
# error across every RUNMODE, including the multi-line TPROXY rules.
TPROXY_FIXTURE="$TMP_DIR/ss-rules-tp-rule.sh"
{
	cat <<'EOF_TPROXY_HEADER'
#!/bin/sh
ipt_n="mock_iptables -t nat"
ipt_m="mock_iptables -t mangle"
TPROXY=1
RUNMODE=$MOCK_RUNMODE
SERVER=198.51.100.17
LOCAL_PORT=1080
PROXY_PORTS=--syn
mock_call=0
mock_command() {
	mock_call=$((mock_call + 1))
	printf '%s\n' "$*" >> "$CALL_LOG"
	if [ "$mock_call" -eq "$MOCK_FAIL_CALL" ]; then
		return "$MOCK_FAIL_STATUS"
	fi
	return 0
}
ip() { mock_command "ip $*"; }
mock_iptables() { mock_command "iptables $*"; }
lsmod() { printf '%s\n' xt_TPROXY; }
EOF_TPROXY_HEADER
	sed -n '/^tp_rule() {/,/^}/p' "$HERE/../scripts/ss-rules"
	cat <<'EOF_TPROXY_FOOTER'
if tp_rule; then actual=0; else actual=$?; fi
printf '%s\n' "$actual"
EOF_TPROXY_FOOTER
} > "$TPROXY_FIXTURE"

for tproxy_mode in router gfw oversea all; do
	: > "$CALL_LOG"
	if tproxy_status=$(CALL_LOG="$CALL_LOG" MOCK_RUNMODE="$tproxy_mode" MOCK_FAIL_CALL=0 MOCK_FAIL_STATUS=47 sh "$TPROXY_FIXTURE"); then
		:
	else
		fail "tp_rule rejected the successful $tproxy_mode mode"
	fi
	[ "$tproxy_status" -eq 0 ] || fail "tp_rule returned failure for healthy $tproxy_mode mode"
	tproxy_calls=$(wc -l < "$CALL_LOG" | tr -d ' ')
	[ "$tproxy_calls" -gt 15 ] || fail "tp_rule did not exercise the complete $tproxy_mode rule set"
	failed_call=1
	while [ "$failed_call" -le "$tproxy_calls" ]; do
		: > "$CALL_LOG"
		if tproxy_status=$(CALL_LOG="$CALL_LOG" MOCK_RUNMODE="$tproxy_mode" MOCK_FAIL_CALL="$failed_call" MOCK_FAIL_STATUS=47 sh "$TPROXY_FIXTURE"); then
			:
		else
			fail "tp_rule fixture could not execute $tproxy_mode failure case $failed_call"
		fi
		[ "$tproxy_status" -eq 47 ] ||
			fail "tp_rule masked $tproxy_mode command $failed_call failure (got $tproxy_status)"
		[ "$(wc -l < "$CALL_LOG" | tr -d ' ')" -eq "$failed_call" ] ||
			fail "tp_rule continued after $tproxy_mode command $failed_call failed"
		failed_call=$((failed_call + 1))
	done
done
echo "Shadowsocks TPROXY route and rule status propagation regression: PASS"


# ipset_r must fail at the first failed iptables command rather than reach
# the later successful DNSMasq config write and return success.
IPSET_RULE_FIXTURE="$TMP_DIR/ss-rules-ipset-rule.sh"
{
	cat <<'EOF_IPSET_HEADER'
#!/bin/sh
. "$DNSMASQ_HELPER"
ipt_n="mock_iptables -t nat"
RUNMODE=${MOCK_RUNMODE:-all}
server=198.51.100.18
SSNU=4
TAG=SS_SPEC_
LAN_GM_IP=${MOCK_LAN_GM_IP:-}
WAN_BP_IP=${MOCK_WAN_BP_IP:-}
WAN_FW_IP=${MOCK_WAN_FW_IP:-}
mock_call=0
mock_iptables() {
	mock_call=$((mock_call + 1))
	printf '%s\n' "$*" >> "$CALL_LOG"
	if [ "$mock_call" -eq "$MOCK_FAIL_CALL" ]; then
		return "$MOCK_FAIL_STATUS"
	fi
	return 0
}
mock_ipset_call=0
ipset() {
	if [ "$1" = "-!" ] && [ "$2" = "-R" ]; then
		if [ -n "${MOCK_IPSET_RESTORE_INPUT:-}" ]; then
			cat > "$MOCK_IPSET_RESTORE_INPUT"
		else
			cat >/dev/null
		fi
		printf 'ipset_restore\n' >> "$CALL_LOG"
		if [ "${MOCK_IPSET_RESTORE_STATUS:-0}" -ne 0 ]; then
			return "$MOCK_IPSET_RESTORE_STATUS"
		fi
	fi
	if [ "$1" = "-!" ] && [ "$2" = "add" ]; then
		mock_ipset_call=$((mock_ipset_call + 1))
		printf 'ipset_add:%s:%s\n' "$3" "$4" >> "$CALL_LOG"
		if [ "$mock_ipset_call" -eq "${MOCK_IPSET_FAIL_CALL:-0}" ]; then
			return "${MOCK_IPSET_FAIL_STATUS:-1}"
		fi
	fi
	return 0
}
mkdir() {
	if [ "$1" = "-p" ] && [ "$2" = "$MOCK_GFW_DIR" ] &&
		[ "${MOCK_GFW_MKDIR_STATUS:-0}" -ne 0 ]; then
		return "$MOCK_GFW_MKDIR_STATUS"
	fi
	command mkdir "$@"
}
cp() {
	if [ "$2" = "${MOCK_GFW_SOURCE:-}" ] && [ -n "${MOCK_GFW_SOURCE:-}" ] &&
		[ "${MOCK_GFW_CP_STATUS:-0}" -ne 0 ]; then
			printf 'partial-gfwlist-copy\\n' > "$3" || return $?
			return "$MOCK_GFW_CP_STATUS"
	fi
	command cp "$@"
}
mv() {
	if [ "$3" = "${MOCK_DOMAIN_MV_FAIL_DEST:-}" ] &&
		[ -n "${MOCK_DOMAIN_MV_FAIL_DEST:-}" ] &&
		[ "${MOCK_DOMAIN_MV_FAIL_STATUS:-0}" -ne 0 ]; then
		return "$MOCK_DOMAIN_MV_FAIL_STATUS"
	fi
	command mv "$@"
}
lua() {
	printf 'lua:%s\n' "$*" >> "$CALL_LOG"
	if [ "${MOCK_GFW_LUA_STATUS:-0}" -ne 0 ]; then
		return "$MOCK_GFW_LUA_STATUS"
	fi
	lua_output_dir=${MOCK_GFW_OUTPUT%/*}
	mkdir -p "$lua_output_dir" || return $?
	lua_stage_pid=$$
	lua_stage_dir="$lua_output_dir/.gfwlist-stage.$lua_stage_pid.0"
	mkdir "$lua_stage_dir" || return $?
	if printf 'generated-gfw-list\n' > "$lua_stage_dir/gfwlist_list.conf"; then :; else
		lua_status=$?
		rmdir "$lua_stage_dir" 2>/dev/null || :
		return "$lua_status"
	fi
	if mv -f "$lua_stage_dir/gfwlist_list.conf" "$MOCK_GFW_OUTPUT"; then
		rmdir "$lua_stage_dir"
	else
		lua_status=$?
		rm -f "$lua_stage_dir/gfwlist_list.conf"
		rmdir "$lua_stage_dir"
		return "$lua_status"
	fi
}
sed() {
	if [ "${MOCK_SED_FAIL_STATUS:-0}" -ne 0 ]; then
		return "$MOCK_SED_FAIL_STATUS"
	fi
	command sed "$@"
}
mock_awk_call=0
awk() {
	mock_awk_call=$((mock_awk_call + 1))
	if [ "$mock_awk_call" -eq "${MOCK_AWK_FAIL_CALL:-0}" ]; then
		return "${MOCK_AWK_FAIL_STATUS:-1}"
	fi
	command awk "$@"
}
mock_dnsmasq_dom_dir_dir() { return 0; }
ss_dnsmasq_remove_exact_directive() { return 0; }
gen_iplist() {
	if [ "${MOCK_GEN_IPLIST_STATUS:-0}" -ne 0 ]; then
		return "$MOCK_GEN_IPLIST_STATUS"
	fi
	printf '0.0.0.0/8\n'
}
EOF_IPSET_HEADER
	sed -n \
		-e '/^ss_restore_router_ipset_batch() {/,/^}/p' \
		-e '/^ss_prepare_gfwlist_config() {/,/^}/p' \
		-e '/^ss_build_domain_config() {/,/^}/p' \
		-e '/^ss_publish_domain_configs() {/,/^}/p' \
		-e '/^ipset_r() {/,/^}/p' "$HERE/../scripts/ss-rules" |
		sed \
			-e 's|/sbin/dnsmasq_dom_dir.sh|mock_dnsmasq_dom_dir_dir|g' \
			-e "s|ss_create_private_stage_dir /tmp shadowsocks-ipset-restore|ss_create_private_stage_dir $TMP_DIR shadowsocks-ipset-restore|g" \
			-e "s|/tmp/dnsmasq.dom|$TMP_DIR/dnsmasq.dom|g" \
			-e "s|/etc/storage/ss_dom.sh|$TMP_DIR/ss_dom.sh|g" \
			-e "s|/etc/storage/uss_dom.sh|$TMP_DIR/uss_dom.sh|g" \
			-e "s|/etc/storage/gfwlist|$TMP_DIR/gfwlist|g" \
			-e "s|/etc_ro/gfwlist_list.conf|$TMP_DIR/gfwlist_default.conf|g" \
			-e "s|/etc_ro/ss/gfwcreate.lua|$TMP_DIR/gfwcreate.lua|g" \
			-e "s|/etc/storage/dnsmasq/dnsmasq.conf|$TMP_DIR/dnsmasq.conf|g"
	cat <<'EOF_IPSET_FOOTER'
if ipset_r; then actual=0; else actual=$?; fi
printf '%s\n' "$actual"
EOF_IPSET_FOOTER
} > "$IPSET_RULE_FIXTURE"
mkdir -p "$TMP_DIR/dnsmasq.dom"
mkdir -p "$TMP_DIR/gfwlist"
printf 'example.org\n' > "$TMP_DIR/gfwlist_default.conf"
cat > "$TMP_DIR/ss_dom.sh" <<'EOF_SS_DOM_INPUT'
example.com
!disabled.example

 spaced.example  ignored-column
EOF_SS_DOM_INPUT
cat > "$TMP_DIR/uss_dom.sh" <<'EOF_USS_DOM_INPUT'
white.example
!blocked.example

EOF_USS_DOM_INPUT
: > "$TMP_DIR/dnsmasq.conf"

: > "$CALL_LOG"
if ipset_status=$(CALL_LOG="$CALL_LOG" MOCK_FAIL_CALL=0 MOCK_FAIL_STATUS=47 sh "$IPSET_RULE_FIXTURE"); then
	:
else
	fail "ipset_r rejected successful nat rule creation"
fi
[ "$ipset_status" -eq 0 ] || fail "ipset_r returned failure for healthy RUNMODE=all"
[ "$(wc -l < "$CALL_LOG" | tr -d ' ')" -eq 6 ] ||
	fail "ipset_r did not issue all six RUNMODE=all nat commands"
grep -Fqx 'server=/example.com/127.0.0.1#5353' "$TMP_DIR/dnsmasq.dom/ss_dom.conf" ||
	fail "ipset_r changed the generated blacklist DNSMasq directive"
grep -Fqx 'ipset=/spaced.example/blacklist' "$TMP_DIR/dnsmasq.dom/ss_dom.conf" ||
	fail "ipset_r did not preserve first-token domain parsing"
[ "$(grep -c '^server=' "$TMP_DIR/dnsmasq.dom/ss_dom.conf")" -eq 2 ] ||
	fail "ipset_r included comments or empty lines in the blacklist DNSMasq config"
[ "$(cat "$TMP_DIR/dnsmasq.dom/uss_dom.conf")" = 'ipset=/white.example/whitelist' ] ||
	fail "ipset_r changed the generated whitelist DNSMasq directive"

for failed_call in 1 2 3 4 5 6; do
	: > "$CALL_LOG"
	if ipset_status=$(CALL_LOG="$CALL_LOG" MOCK_FAIL_CALL="$failed_call" MOCK_FAIL_STATUS=47 sh "$IPSET_RULE_FIXTURE"); then
		:
	else
		fail "ipset_r fixture could not execute failure case $failed_call"
	fi
	[ "$ipset_status" -eq 47 ] ||
		fail "ipset_r masked nat command $failed_call failure (got $ipset_status)"
	[ "$(wc -l < "$CALL_LOG" | tr -d ' ')" -eq "$failed_call" ] ||
		fail "ipset_r continued after nat command $failed_call failed"
done
echo "Shadowsocks ipset stage nat rule status propagation regression: PASS"

# ipset -R batch restore must propagate its actual backend status, not a
# generic 1, and must stop before adding any later RUNMODE=router rules.
: > "$CALL_LOG"
if ipset_status=$(CALL_LOG="$CALL_LOG" MOCK_FAIL_CALL=0 MOCK_FAIL_STATUS=47 \
	MOCK_RUNMODE=router MOCK_IPSET_RESTORE_STATUS=61 \
	sh "$IPSET_RULE_FIXTURE"); then
	:
else
	fail "ipset_r fixture could not execute batch restore failure case"
fi
[ "$ipset_status" -eq 61 ] ||
	fail "ipset_r masked ipset -R failure status (got $ipset_status)"
[ "$(tail -n 1 "$CALL_LOG")" = "ipset_restore" ] ||
	fail "ipset_r did not exercise the ipset -R batch restore"
[ "$(wc -l < "$CALL_LOG" | tr -d ' ')" -eq 3 ] ||
	fail "ipset_r continued with later router rules after ipset -R failed"
echo "Shadowsocks ipset restore batch status propagation regression: PASS"

# Build and validate the complete router restore batch before invoking ipset.
GFW_OUTPUT="$TMP_DIR/dnsmasq.dom/gfwlist_list.conf"
GFW_CONFIG="$TMP_DIR/gfwlist/gfwlist_list.conf"
GFW_DIR="$TMP_DIR/gfwlist"
IPSET_BATCH_INPUT="$TMP_DIR/router-ipset-batch.input"
: > "$CALL_LOG"
if ipset_status=$(CALL_LOG="$CALL_LOG" MOCK_FAIL_CALL=0 MOCK_FAIL_STATUS=47 \
	MOCK_RUNMODE=router MOCK_IPSET_RESTORE_STATUS=0 \
	MOCK_IPSET_RESTORE_INPUT="$IPSET_BATCH_INPUT" \
	MOCK_GFW_OUTPUT="$TMP_DIR/dnsmasq.dom/gfwlist_list.conf" sh "$IPSET_RULE_FIXTURE"); then
	:
else
	fail "ipset_r fixture could not execute successful staged restore case"
fi
[ "$ipset_status" -eq 0 ] || fail "ipset_r rejected a valid staged ipset batch"
[ "$(cat "$TMP_DIR/gfwlist/gfwlist_list.conf")" = 'example.org' ] ||
	fail "ipset_r did not atomically install the default persistent GFWList"
[ "$(cat "$GFW_OUTPUT")" = 'generated-gfw-list' ] ||
	fail "ipset_r did not generate the runtime GFWList after installing its default"
gfw_stage_count=$(find "$GFW_DIR" -mindepth 1 -maxdepth 1 -type d \
	-name '.shadowsocks-gfwlist-config.*' | wc -l | tr -d ' ')
[ "$gfw_stage_count" -eq 0 ] || fail "GFWList setup left $gfw_stage_count private copy stages"
grep -Fqx 'create ss_spec_wan_ac hash:net' "$IPSET_BATCH_INPUT" ||
	fail "ipset_r staged batch omitted set creation"
grep -Fqx 'add ss_spec_wan_ac 0.0.0.0/8' "$IPSET_BATCH_INPUT" ||
	fail "ipset_r staged batch omitted the generated address"
router_stage_count=$(find "$TMP_DIR" -mindepth 1 -maxdepth 1 -type d \
	-name '.shadowsocks-ipset-restore.*' | wc -l | tr -d ' ')
[ "$router_stage_count" -eq 0 ] || fail "ipset_r left $router_stage_count private restore stages"

for injected_status in 62 63; do
	: > "$CALL_LOG"
	if [ "$injected_status" -eq 62 ]; then
		if ipset_status=$(CALL_LOG="$CALL_LOG" MOCK_FAIL_CALL=0 MOCK_FAIL_STATUS=47 \
			MOCK_RUNMODE=router MOCK_GEN_IPLIST_STATUS=62 sh "$IPSET_RULE_FIXTURE"); then
			:
		else
			fail "ipset_r fixture could not execute gen_iplist failure case"
		fi
	else
		if ipset_status=$(CALL_LOG="$CALL_LOG" MOCK_FAIL_CALL=0 MOCK_FAIL_STATUS=47 \
			MOCK_RUNMODE=router MOCK_SED_FAIL_STATUS=63 sh "$IPSET_RULE_FIXTURE"); then
			:
		else
			fail "ipset_r fixture could not execute router batch sed failure case"
		fi
	fi
	[ "$ipset_status" -eq "$injected_status" ] ||
		fail "ipset_r masked router batch producer failure $injected_status (got $ipset_status)"
	! grep -q 'ipset_restore' "$CALL_LOG" ||
		fail "ipset_r invoked ipset -R with an incomplete batch after producer failure $injected_status"
	router_stage_count=$(find "$TMP_DIR" -mindepth 1 -maxdepth 1 -type d \
		-name '.shadowsocks-ipset-restore.*' | wc -l | tr -d ' ')
	[ "$router_stage_count" -eq 0 ] ||
		fail "ipset_r left $router_stage_count private restore stages after producer failure"
done
echo "Shadowsocks router ipset batch producer failure propagation regression: PASS"

# Domain-list generation must surface AWK/source failures while retaining
# both previously published DNSMasq files.
for failed_awk_call in 1 2; do
	printf 'last-good-blacklist\n' > "$TMP_DIR/dnsmasq.dom/ss_dom.conf"
	printf 'last-good-whitelist\n' > "$TMP_DIR/dnsmasq.dom/uss_dom.conf"
	: > "$CALL_LOG"
	if ipset_status=$(CALL_LOG="$CALL_LOG" MOCK_FAIL_CALL=0 MOCK_FAIL_STATUS=47 \
		MOCK_AWK_FAIL_CALL="$failed_awk_call" MOCK_AWK_FAIL_STATUS=63 \
		sh "$IPSET_RULE_FIXTURE"); then
		:
	else
		fail "ipset_r fixture could not execute domain AWK failure $failed_awk_call"
	fi
	[ "$ipset_status" -eq 63 ] ||
		fail "ipset_r masked domain AWK failure $failed_awk_call (got $ipset_status)"
	[ "$(cat "$TMP_DIR/dnsmasq.dom/ss_dom.conf")" = 'last-good-blacklist' ] ||
		fail "ipset_r replaced the last-good blacklist after AWK failure $failed_awk_call"
	[ "$(cat "$TMP_DIR/dnsmasq.dom/uss_dom.conf")" = 'last-good-whitelist' ] ||
		fail "ipset_r replaced the last-good whitelist after AWK failure $failed_awk_call"
	domain_stage_count=$(find "$TMP_DIR/dnsmasq.dom" -mindepth 1 -maxdepth 1 -type d \
		-name '.shadowsocks-domain-config.*' | wc -l | tr -d ' ')
	[ "$domain_stage_count" -eq 0 ] ||
		fail "ipset_r left $domain_stage_count private domain config stages"
done
echo "Shadowsocks DNSMasq domain config failure propagation regression: PASS"

# Router/GFW modes must stop when persistent GFWList setup or generation fails.
rm -f "$GFW_CONFIG" "$GFW_OUTPUT"
: > "$CALL_LOG"
if gfw_status=$(CALL_LOG="$CALL_LOG" MOCK_FAIL_CALL=0 MOCK_FAIL_STATUS=47 \
	MOCK_RUNMODE=router MOCK_GFW_DIR="$GFW_DIR" MOCK_GFW_CONFIG="$GFW_CONFIG" \
	MOCK_GFW_OUTPUT="$GFW_OUTPUT" MOCK_GFW_MKDIR_STATUS=64 \
	sh "$IPSET_RULE_FIXTURE"); then
	:
else
	fail "ipset_r fixture could not execute GFWList mkdir failure case"
fi
[ "$gfw_status" -eq 64 ] || fail "ipset_r masked GFWList mkdir failure (got $gfw_status)"
[ ! -e "$GFW_CONFIG" ] || fail "ipset_r copied GFWList after its directory creation failed"
! grep -q '^lua:' "$CALL_LOG" || fail "ipset_r ran GFWList generation after mkdir failed"

rm -f "$GFW_CONFIG" "$GFW_OUTPUT"
: > "$CALL_LOG"
if gfw_status=$(CALL_LOG="$CALL_LOG" MOCK_FAIL_CALL=0 MOCK_FAIL_STATUS=47 \
	MOCK_RUNMODE=router MOCK_GFW_DIR="$GFW_DIR" MOCK_GFW_CONFIG="$GFW_CONFIG" \
	MOCK_GFW_SOURCE="$TMP_DIR/gfwlist_default.conf" \
	MOCK_GFW_OUTPUT="$GFW_OUTPUT" MOCK_GFW_CP_STATUS=65 \
	sh "$IPSET_RULE_FIXTURE"); then
	:
else
	fail "ipset_r fixture could not execute GFWList copy failure case"
fi
[ "$gfw_status" -eq 65 ] || fail "ipset_r masked GFWList copy failure (got $gfw_status)"
[ ! -e "$GFW_CONFIG" ] || fail "ipset_r published a partial persistent GFWList after copy failure"
gfw_stage_count=$(find "$GFW_DIR" -mindepth 1 -maxdepth 1 -type d \
	-name '.shadowsocks-gfwlist-config.*' | wc -l | tr -d ' ')
[ "$gfw_stage_count" -eq 0 ] || fail "GFWList copy failure left $gfw_stage_count private stages"
! grep -q '^lua:' "$CALL_LOG" || fail "ipset_r ran GFWList generation after its persistent source copy failed"

rm -f "$GFW_OUTPUT"
: > "$CALL_LOG"
if gfw_status=$(CALL_LOG="$CALL_LOG" MOCK_FAIL_CALL=0 MOCK_FAIL_STATUS=47 \
	MOCK_RUNMODE=gfw MOCK_GFW_DIR="$GFW_DIR" MOCK_GFW_CONFIG="$GFW_CONFIG" \
	MOCK_GFW_OUTPUT="$GFW_OUTPUT" MOCK_GFW_LUA_STATUS=66 \
	sh "$IPSET_RULE_FIXTURE"); then
	:
else
	fail "ipset_r fixture could not execute GFWList Lua failure case"
fi
[ "$gfw_status" -eq 66 ] || fail "ipset_r masked GFWList generator failure (got $gfw_status)"
grep -q '^lua:' "$CALL_LOG" || fail "ipset_r did not exercise the GFWList generator failure"
[ ! -e "$GFW_OUTPUT" ] || fail "failed GFWList generation left a published output"
echo "Shadowsocks GFWList setup status propagation regression: PASS"

# Successful GFWList setup must atomically publish both persistent and
# runtime files, and leave no private staging directories behind.
rm -f "$GFW_CONFIG" "$GFW_OUTPUT"
: > "$CALL_LOG"
if gfw_status=$(CALL_LOG="$CALL_LOG" MOCK_FAIL_CALL=0 MOCK_FAIL_STATUS=47 \
	MOCK_RUNMODE=router MOCK_GFW_DIR="$GFW_DIR" MOCK_GFW_CONFIG="$GFW_CONFIG" \
	MOCK_GFW_OUTPUT="$GFW_OUTPUT" sh "$IPSET_RULE_FIXTURE"); then
	:
else
	fail "ipset_r fixture could not execute successful GFWList setup"
fi
[ "$gfw_status" -eq 0 ] || fail "ipset_r rejected successful GFWList setup"
[ "$(cat "$GFW_CONFIG")" = 'example.org' ] ||
	fail "ipset_r did not publish the complete persistent GFWList source"
[ "$(cat "$GFW_OUTPUT")" = 'generated-gfw-list' ] ||
	fail "ipset_r did not publish the generated runtime GFWList output"
gfw_copy_stage_count=$(find "$GFW_DIR" -mindepth 1 -maxdepth 1 -type d \
	-name '.shadowsocks-gfwlist-config.*' | wc -l | tr -d ' ')
gfw_output_stage_count=$(find "$TMP_DIR/dnsmasq.dom" -mindepth 1 -maxdepth 1 -type d \
	-name '.gfwlist-stage.*' | wc -l | tr -d ' ')
[ "$gfw_copy_stage_count" -eq 0 ] && [ "$gfw_output_stage_count" -eq 0 ] ||
	fail "ipset_r left private GFWList staging directories after successful publication"
echo "Shadowsocks GFWList successful staged publication regression: PASS"

# Persistent-copy rename failure must not publish a partial persistent list.
rm -f "$GFW_CONFIG" "$GFW_OUTPUT"
: > "$CALL_LOG"
if gfw_status=$(CALL_LOG="$CALL_LOG" MOCK_FAIL_CALL=0 MOCK_FAIL_STATUS=47 \
	MOCK_RUNMODE=router MOCK_GFW_DIR="$GFW_DIR" MOCK_GFW_CONFIG="$GFW_CONFIG" \
	MOCK_GFW_OUTPUT="$GFW_OUTPUT" MOCK_DOMAIN_MV_FAIL_DEST="$GFW_CONFIG" \
	MOCK_DOMAIN_MV_FAIL_STATUS=69 sh "$IPSET_RULE_FIXTURE"); then
	:
else
	fail "ipset_r fixture could not execute GFW persistent rename failure"
fi
[ "$gfw_status" -eq 69 ] ||
	fail "ipset_r masked GFW persistent-list rename failure (got $gfw_status)"
[ ! -e "$GFW_CONFIG" ] || fail "ipset_r published a GFW persistent list after rename failed"
[ ! -e "$GFW_OUTPUT" ] || fail "ipset_r generated runtime GFW output after persistent rename failed"
gfw_copy_stage_count=$(find "$GFW_DIR" -mindepth 1 -maxdepth 1 -type d \
	-name '.shadowsocks-gfwlist-config.*' | wc -l | tr -d ' ')
[ "$gfw_copy_stage_count" -eq 0 ] || fail "ipset_r left GFW copy stages after rename failure"

# Runtime Lua output rename failure must also leave no published partial file.
printf 'preexisting-persistent-gfw-list\n' > "$GFW_CONFIG"
rm -f "$GFW_OUTPUT"
: > "$CALL_LOG"
if gfw_status=$(CALL_LOG="$CALL_LOG" MOCK_FAIL_CALL=0 MOCK_FAIL_STATUS=47 \
	MOCK_RUNMODE=gfw MOCK_GFW_DIR="$GFW_DIR" MOCK_GFW_CONFIG="$GFW_CONFIG" \
	MOCK_GFW_OUTPUT="$GFW_OUTPUT" MOCK_DOMAIN_MV_FAIL_DEST="$GFW_OUTPUT" \
	MOCK_DOMAIN_MV_FAIL_STATUS=70 sh "$IPSET_RULE_FIXTURE"); then
	:
else
	fail "ipset_r fixture could not execute GFW runtime rename failure"
fi
[ "$gfw_status" -eq 70 ] ||
	fail "ipset_r masked GFW runtime-list rename failure (got $gfw_status)"
[ ! -e "$GFW_OUTPUT" ] || fail "ipset_r published GFW runtime output after rename failed"
[ "$(cat "$GFW_CONFIG")" = 'preexisting-persistent-gfw-list' ] ||
	fail "ipset_r changed the persistent GFWList while runtime publication failed"
gfw_output_stage_count=$(find "$TMP_DIR/dnsmasq.dom" -mindepth 1 -maxdepth 1 -type d \
	-name '.gfwlist-stage.*' | wc -l | tr -d ' ')
[ "$gfw_output_stage_count" -eq 0 ] || fail "ipset_r left GFW output stages after rename failure"
echo "Shadowsocks GFWList atomic rename failure regression: PASS"


# ipset -! tolerates duplicate members but still reports real backend failures.
# Every requested member must be added or the owning firewall stage must stop.
for failed_add in 1 2 3 4 5 6; do
	: > "$CALL_LOG"
	if ipset_status=$(CALL_LOG="$CALL_LOG" MOCK_FAIL_CALL=0 MOCK_FAIL_STATUS=47 \
		MOCK_IPSET_FAIL_CALL="$failed_add" MOCK_IPSET_FAIL_STATUS=59 \
		MOCK_LAN_GM_IP='198.51.100.10 198.51.100.11' \
		MOCK_WAN_BP_IP='203.0.113.10 203.0.113.11' \
		MOCK_WAN_FW_IP='192.0.2.10 192.0.2.11' \
		sh "$IPSET_RULE_FIXTURE"); then
		:
	else
		fail "ipset_r fixture could not execute ipset add failure $failed_add"
	fi
	[ "$ipset_status" -eq 59 ] ||
		fail "ipset_r masked ipset add failure $failed_add (got $ipset_status)"
	[ "$(grep -c '^ipset_add:' "$CALL_LOG")" -eq "$failed_add" ] ||
		fail "ipset_r continued adding addresses after ipset failure $failed_add"
done
echo "Shadowsocks ipset address insertion status propagation regression: PASS"

IPSET_CALL_LOG="$TMP_DIR/fw-ipset-calls.log"
for lancon in all bip; do
	for failed_add in 1 2; do
		: > "$CALL_LOG"
		: > "$IPSET_CALL_LOG"
		if fw_rule_output=$(CALL_LOG="$CALL_LOG" IPSET_CALL_LOG="$IPSET_CALL_LOG" \
			MOCK_FAIL_CALL=0 MOCK_FAIL_STATUS=47 MOCK_LANCON="$lancon" \
			MOCK_LAN_FP_IP='192.0.2.10 192.0.2.11' \
			MOCK_IPSET_FAIL_CALL="$failed_add" MOCK_IPSET_FAIL_STATUS=59 \
			sh "$FW_RULE_FIXTURE"); then
			:
		else
			fail "fw_rule fixture could not execute $lancon ipset add failure $failed_add"
		fi
		[ "$fw_rule_output" -eq 59 ] ||
			fail "fw_rule masked $lancon ipset add failure $failed_add (got $fw_rule_output)"
		[ "$(wc -l < "$IPSET_CALL_LOG" | tr -d ' ')" -eq "$failed_add" ] ||
			fail "fw_rule continued adding fplan addresses after $lancon failure $failed_add"
		[ "$(wc -l < "$CALL_LOG" | tr -d ' ')" -eq 9 ] ||
			fail "fw_rule continued with iptables commands after $lancon ipset failure $failed_add"
	done
done
echo "Shadowsocks fplan address insertion status propagation regression: PASS"

# LANCON=all inserts one additional fplan bypass rule. Its failure must stop
# fw_rule before the later REDIRECT and preserve the iptables exit status.
: > "$CALL_LOG"
if fw_rule_output=$(CALL_LOG="$CALL_LOG" IPSET_CALL_LOG="$IPSET_CALL_LOG" \
	MOCK_FAIL_CALL=10 MOCK_FAIL_STATUS=47 MOCK_LANCON=all \
	MOCK_LAN_FP_IP='192.0.2.10 192.0.2.11' \
	MOCK_IPSET_FAIL_CALL=0 MOCK_IPSET_FAIL_STATUS=59 sh "$FW_RULE_FIXTURE"); then
	:
else
	fail "fw_rule fixture could not execute LANCON=all fplan rule failure"
fi
[ "$fw_rule_output" -eq 47 ] ||
	fail "fw_rule masked LANCON=all fplan iptables failure (got $fw_rule_output)"
[ "$(wc -l < "$CALL_LOG" | tr -d ' ')" -eq 10 ] ||
	fail "fw_rule continued to REDIRECT after LANCON=all fplan rule insertion failed"
grep -Fq -- '-I SS_SPEC_WAN_FW -m set --match-set fplan src -j RETURN' "$CALL_LOG" ||
	fail "fw_rule did not exercise the LANCON=all fplan bypass insertion"
echo "Shadowsocks fplan firewall rule status propagation regression: PASS"


# Cleanup must preserve the first backend failure from iptables-save, rule
# deletion, chain flush/delete and the firewall include write.
cat > "$MOCK_BIN/iptables-save" <<'EOF_FLUSH_IPTABLES_SAVE'
#!/bin/sh
if [ "$1" = "-t" ]; then table=$2; else table=all; fi
printf '%s\n' "$table" >> "$SAVE_LOG"
if [ "$MOCK_SAVE_FAIL_TABLE" = "$table" ]; then
	exit "$MOCK_SAVE_FAIL_STATUS"
fi
printf '*%s\n' "$table"
printf ':SS_SPEC_TEST - [0:0]\n'
printf '%s\n' '-A PREROUTING -m comment --comment "SS_SPEC_TEST" -j SS_SPEC_TEST'
printf 'COMMIT\n'
EOF_FLUSH_IPTABLES_SAVE
chmod 755 "$MOCK_BIN/iptables-save" || fail "could not create iptables-save mock"

cat > "$MOCK_BIN/iptables" <<'EOF_FLUSH_IPTABLES'
#!/bin/sh
printf '%s\n' "$*" >> "$IPTABLES_LOG"
case " $* " in
	*" -D "*) operation=delete ;;
	*" -F "*) operation=flush ;;
	*" -X "*) operation=delete-chain ;;
	*) operation=other ;;
esac
if [ "$MOCK_IPTABLES_FAIL_OP" = "$operation" ]; then
	exit "$MOCK_IPTABLES_FAIL_STATUS"
fi
exit 0
EOF_FLUSH_IPTABLES
chmod 755 "$MOCK_BIN/iptables" || fail "could not create iptables mock"

FLUSH_STATUS_FIXTURE="$TMP_DIR/ss-rules-flush-status.sh"
{
	cat <<'EOF_FLUSH_STATUS_HEADER'
#!/bin/bash
TAG=SS_SPEC_
FWI="$MOCK_FWI"
. "$DNSMASQ_HELPER"
ss_dnsmasq_remove_exact_directive() { return 0; }
grep() {
	if [ "${MOCK_FLUSH_GREP_FAIL_STATUS:-0}" -ne 0 ]; then
		return "$MOCK_FLUSH_GREP_FAIL_STATUS"
	fi
	command grep "$@"
}
awk() {
	if [ "${MOCK_FLUSH_AWK_FAIL_STATUS:-0}" -ne 0 ]; then
		return "$MOCK_FLUSH_AWK_FAIL_STATUS"
	fi
	command awk "$@"
}
MOCK_IP_RULES_FILE=${MOCK_IP_RULES_FILE:-/dev/null}
MOCK_IP_ROUTES_FILE=${MOCK_IP_ROUTES_FILE:-/dev/null}
MOCK_IPSET_NAMES_FILE=${MOCK_IPSET_NAMES_FILE:-/dev/null}
IP_LOG=${IP_LOG:-/dev/null}
IPSET_LOG=${IPSET_LOG:-/dev/null}
ip() {
	printf '%s\n' "$*" >> "$IP_LOG"
	case "$*" in
		"rule show")
			[ "${MOCK_IP_RULE_SHOW_STATUS:-0}" -eq 0 ] || return "$MOCK_IP_RULE_SHOW_STATUS"
			cat "$MOCK_IP_RULES_FILE"
			;;
		"rule del fwmark 0x01/0x01 table 100")
			[ "${MOCK_IP_RULE_DELETE_STATUS:-0}" -eq 0 ] || return "$MOCK_IP_RULE_DELETE_STATUS"
			: > "$MOCK_IP_RULES_FILE"
			;;
		"route show table 100")
			[ "${MOCK_IP_ROUTE_SHOW_STATUS:-0}" -eq 0 ] || return "$MOCK_IP_ROUTE_SHOW_STATUS"
			cat "$MOCK_IP_ROUTES_FILE"
			;;
		"route del local 0.0.0.0/0 dev lo table 100")
			[ "${MOCK_IP_ROUTE_DELETE_STATUS:-0}" -eq 0 ] || return "$MOCK_IP_ROUTE_DELETE_STATUS"
			: > "$MOCK_IP_ROUTES_FILE"
			;;
		*) return 0 ;;
	esac
}
ipset() {
	printf '%s\n' "$*" >> "$IPSET_LOG"
	case "$*" in
		"list -name")
			[ "${MOCK_IPSET_LIST_STATUS:-0}" -eq 0 ] || return "$MOCK_IPSET_LIST_STATUS"
			cat "$MOCK_IPSET_NAMES_FILE"
			;;
		"-X "*)
			[ "${MOCK_IPSET_DELETE_STATUS:-0}" -eq 0 ] || return "$MOCK_IPSET_DELETE_STATUS"
			awk -v remove="$2" '$0 != remove' "$MOCK_IPSET_NAMES_FILE" > "$MOCK_IPSET_NAMES_FILE.tmp" || return $?
			mv "$MOCK_IPSET_NAMES_FILE.tmp" "$MOCK_IPSET_NAMES_FILE"
			;;
		*) return 0 ;;
	esac
}
mv() {
	if [ "${MOCK_FWI_MV_FAIL_STATUS:-0}" -ne 0 ]; then
		return "$MOCK_FWI_MV_FAIL_STATUS"
	fi
	command mv "$@"
}
EOF_FLUSH_STATUS_HEADER
	sed -n '/^ss_publish_empty_firewall_include() {/,/^}/p' "$HERE/../scripts/ss-rules"
	sed -n '/^ss_tproxy_rule_present() {/,/^}/p' "$HERE/../scripts/ss-rules"
	sed -n '/^ss_remove_tproxy_rule() {/,/^}/p' "$HERE/../scripts/ss-rules"
	sed -n '/^ss_tproxy_route_present() {/,/^}/p' "$HERE/../scripts/ss-rules"
	sed -n '/^ss_remove_tproxy_route() {/,/^}/p' "$HERE/../scripts/ss-rules"
	sed -n '/^ss_ipset_name_present() {/,/^}/p' "$HERE/../scripts/ss-rules"
	sed -n '/^ss_destroy_ipset() {/,/^}/p' "$HERE/../scripts/ss-rules"
	sed -n '/^flush_r() {/,/^}/p' "$HERE/../scripts/ss-rules"
	cat <<'EOF_FLUSH_STATUS_FOOTER'
if flush_r; then actual=0; else actual=$?; fi
printf '%s\n' "$actual"
EOF_FLUSH_STATUS_FOOTER
} > "$FLUSH_STATUS_FIXTURE"

SAVE_LOG="$TMP_DIR/flush-save.log"
IPTABLES_LOG="$TMP_DIR/flush-iptables.log"
: > "$SAVE_LOG"
: > "$IPTABLES_LOG"

for save_case in 'nat:61:0' 'mangle:62:3'; do
	save_table=${save_case%%:*}
	save_rest=${save_case#*:}
	save_status=${save_rest%%:*}
	expected_calls=${save_rest#*:}
	: > "$SAVE_LOG"
	: > "$IPTABLES_LOG"
	FLUSH_SENTINEL="$TMP_DIR/flush-save-failure"
	printf 'keep-last-good\n' > "$FLUSH_SENTINEL"
	if flush_status=$(PATH="$MOCK_BIN:$PATH" SAVE_LOG="$SAVE_LOG" IPTABLES_LOG="$IPTABLES_LOG" \
		MOCK_SAVE_FAIL_TABLE="$save_table" MOCK_SAVE_FAIL_STATUS="$save_status" \
		MOCK_IPTABLES_FAIL_OP=none MOCK_IPTABLES_FAIL_STATUS=63 MOCK_FWI="$FLUSH_SENTINEL" \
		bash "$FLUSH_STATUS_FIXTURE"); then
		:
	else
		fail "flush_r fixture failed during iptables-save $save_table error case"
	fi
	[ "$flush_status" -eq "$save_status" ] ||
		fail "flush_r masked iptables-save $save_table failure (got $flush_status)"
	[ "$(tail -n 1 "$SAVE_LOG")" = "$save_table" ] ||
		fail "flush_r continued beyond failed iptables-save $save_table"
	[ "$(wc -l < "$IPTABLES_LOG" | tr -d ' ')" -eq "$expected_calls" ] ||
		fail "flush_r issued iptables commands after failed iptables-save $save_table"
	[ "$(cat "$FLUSH_SENTINEL")" = 'keep-last-good' ] ||
		fail "flush_r replaced firewall state after iptables-save $save_table failed"
done

# TPROXY policy routing is part of the firewall lifecycle. A failed
# deletion must not be hidden just because later ipset/include cleanup succeeds.
IP_STATE_DIR="$TMP_DIR/tproxy-cleanup-state"
mkdir -p "$IP_STATE_DIR"
IP_RULES_STATE="$IP_STATE_DIR/rules"
IP_ROUTES_STATE="$IP_STATE_DIR/routes"
IPSET_NAMES_STATE="$IP_STATE_DIR/ipsets"
: > "$IP_RULES_STATE"
: > "$IP_ROUTES_STATE"
: > "$IPSET_NAMES_STATE"
IP_STATE_LOG="$IP_STATE_DIR/ip.log"
IPSET_STATE_LOG="$IP_STATE_DIR/ipset.log"
: > "$IP_STATE_LOG"
: > "$IPSET_STATE_LOG"
FLUSH_TPROXY_SENTINEL="$IP_STATE_DIR/last-good-include"
printf 'keep-tproxy-state-on-error\n' > "$FLUSH_TPROXY_SENTINEL"

printf '32765: from all fwmark 0x1/0x1 lookup 100\n' > "$IP_RULES_STATE"
if flush_status=$(PATH="$MOCK_BIN:$PATH" SAVE_LOG="$SAVE_LOG" IPTABLES_LOG="$IPTABLES_LOG" \
	IP_LOG="$IP_STATE_LOG" IPSET_LOG="$IPSET_STATE_LOG" \
	MOCK_IP_RULES_FILE="$IP_RULES_STATE" MOCK_IP_ROUTES_FILE="$IP_ROUTES_STATE" \
	MOCK_IPSET_NAMES_FILE="$IPSET_NAMES_STATE" MOCK_IP_RULE_DELETE_STATUS=71 \
	MOCK_SAVE_FAIL_TABLE=none MOCK_IPTABLES_FAIL_OP=none MOCK_FWI="$FLUSH_TPROXY_SENTINEL" \
	bash "$FLUSH_STATUS_FIXTURE"); then :; else
	fail "flush_r fixture failed while injecting TPROXY rule deletion error"
fi
[ "$flush_status" -eq 71 ] || fail "flush_r masked TPROXY ip rule deletion failure (got $flush_status)"
grep -Fqx 'rule del fwmark 0x01/0x01 table 100' "$IP_STATE_LOG" || fail "flush_r did not attempt TPROXY ip rule deletion"
[ "$(cat "$FLUSH_TPROXY_SENTINEL")" = 'keep-tproxy-state-on-error' ] || fail "flush_r published an empty include after TPROXY rule deletion failed"

: > "$IP_STATE_LOG"
: > "$IP_RULES_STATE"
printf 'local default dev lo scope host\n' > "$IP_ROUTES_STATE"
if flush_status=$(PATH="$MOCK_BIN:$PATH" SAVE_LOG="$SAVE_LOG" IPTABLES_LOG="$IPTABLES_LOG" \
	IP_LOG="$IP_STATE_LOG" IPSET_LOG="$IPSET_STATE_LOG" \
	MOCK_IP_RULES_FILE="$IP_RULES_STATE" MOCK_IP_ROUTES_FILE="$IP_ROUTES_STATE" \
	MOCK_IPSET_NAMES_FILE="$IPSET_NAMES_STATE" MOCK_IP_ROUTE_DELETE_STATUS=72 \
	MOCK_SAVE_FAIL_TABLE=none MOCK_IPTABLES_FAIL_OP=none MOCK_FWI="$FLUSH_TPROXY_SENTINEL" \
	bash "$FLUSH_STATUS_FIXTURE"); then :; else
	fail "flush_r fixture failed while injecting TPROXY local-route deletion error"
fi
[ "$flush_status" -eq 72 ] || fail "flush_r masked TPROXY local-route deletion failure (got $flush_status)"
grep -Fqx 'route del local 0.0.0.0/0 dev lo table 100' "$IP_STATE_LOG" || fail "flush_r did not attempt TPROXY local-route deletion"
[ "$(cat "$FLUSH_TPROXY_SENTINEL")" = 'keep-tproxy-state-on-error' ] || fail "flush_r published an empty include after TPROXY route deletion failed"

: > "$IP_STATE_LOG"
: > "$IPSET_STATE_LOG"
: > "$IP_RULES_STATE"
: > "$IP_ROUTES_STATE"
printf 'gfwlist\n' > "$IPSET_NAMES_STATE"
if flush_status=$(PATH="$MOCK_BIN:$PATH" SAVE_LOG="$SAVE_LOG" IPTABLES_LOG="$IPTABLES_LOG" \
	IP_LOG="$IP_STATE_LOG" IPSET_LOG="$IPSET_STATE_LOG" \
	MOCK_IP_RULES_FILE="$IP_RULES_STATE" MOCK_IP_ROUTES_FILE="$IP_ROUTES_STATE" \
	MOCK_IPSET_NAMES_FILE="$IPSET_NAMES_STATE" MOCK_IPSET_DELETE_STATUS=73 \
	MOCK_SAVE_FAIL_TABLE=none MOCK_IPTABLES_FAIL_OP=none MOCK_FWI="$FLUSH_TPROXY_SENTINEL" \
	bash "$FLUSH_STATUS_FIXTURE"); then :; else
	fail "flush_r fixture failed while injecting stale ipset deletion error"
fi
[ "$flush_status" -eq 73 ] || fail "flush_r masked stale ipset deletion failure (got $flush_status)"
grep -Fqx -- '-X gfwlist' "$IPSET_STATE_LOG" || fail "flush_r did not attempt stale gfwlist deletion"
[ "$(cat "$FLUSH_TPROXY_SENTINEL")" = 'keep-tproxy-state-on-error' ] || fail "flush_r published an empty include after ipset deletion failed"

: > "$IP_STATE_LOG"
: > "$IPSET_STATE_LOG"
printf '32765: from all fwmark 0x1/0x1 lookup 100\n' > "$IP_RULES_STATE"
printf 'local default dev lo scope host\n' > "$IP_ROUTES_STATE"
printf 'gfwlist\n' > "$IPSET_NAMES_STATE"
if flush_status=$(PATH="$MOCK_BIN:$PATH" SAVE_LOG="$SAVE_LOG" IPTABLES_LOG="$IPTABLES_LOG" \
	IP_LOG="$IP_STATE_LOG" IPSET_LOG="$IPSET_STATE_LOG" \
	MOCK_IP_RULES_FILE="$IP_RULES_STATE" MOCK_IP_ROUTES_FILE="$IP_ROUTES_STATE" \
	MOCK_IPSET_NAMES_FILE="$IPSET_NAMES_STATE" \
	MOCK_SAVE_FAIL_TABLE=none MOCK_IPTABLES_FAIL_OP=none MOCK_FWI="$FLUSH_TPROXY_SENTINEL" \
	bash "$FLUSH_STATUS_FIXTURE"); then :; else
	fail "flush_r rejected successful TPROXY policy routing/ipset cleanup"
fi
[ ! -s "$IP_RULES_STATE" ] || fail "flush_r left the TPROXY fwmark rule after successful cleanup"
[ ! -s "$IP_ROUTES_STATE" ] || fail "flush_r left the TPROXY local route after successful cleanup"
[ ! -s "$IPSET_NAMES_STATE" ] || fail "flush_r left the SS-owned ipset after successful cleanup"
echo "Shadowsocks TPROXY policy-route and ipset cleanup status regression: PASS"

# Parser errors must not be treated as empty rule/chain lists.
: > "$SAVE_LOG"
: > "$IPTABLES_LOG"
FLUSH_GREP_SENTINEL="$TMP_DIR/flush-grep-failure"
printf 'keep-last-good-grep\n' > "$FLUSH_GREP_SENTINEL"
if flush_status=$(PATH="$MOCK_BIN:$PATH" SAVE_LOG="$SAVE_LOG" IPTABLES_LOG="$IPTABLES_LOG" \
	MOCK_SAVE_FAIL_TABLE=none MOCK_SAVE_FAIL_STATUS=62 \
	MOCK_IPTABLES_FAIL_OP=none MOCK_IPTABLES_FAIL_STATUS=63 \
	MOCK_FLUSH_GREP_FAIL_STATUS=67 MOCK_FWI="$FLUSH_GREP_SENTINEL" bash "$FLUSH_STATUS_FIXTURE"); then
	:
else
	fail "flush_r fixture failed during injected grep error"
fi
[ "$flush_status" -eq 67 ] || fail "flush_r masked grep failure (got $flush_status)"
[ ! -s "$IPTABLES_LOG" ] || fail "flush_r changed firewall rules after grep failed"
[ "$(cat "$FLUSH_GREP_SENTINEL")" = 'keep-last-good-grep' ] ||
	fail "flush_r replaced the include after grep failed"

: > "$SAVE_LOG"
: > "$IPTABLES_LOG"
FLUSH_AWK_SENTINEL="$TMP_DIR/flush-awk-failure"
printf 'keep-last-good-awk\n' > "$FLUSH_AWK_SENTINEL"
if flush_status=$(PATH="$MOCK_BIN:$PATH" SAVE_LOG="$SAVE_LOG" IPTABLES_LOG="$IPTABLES_LOG" \
	MOCK_SAVE_FAIL_TABLE=none MOCK_SAVE_FAIL_STATUS=62 \
	MOCK_IPTABLES_FAIL_OP=none MOCK_IPTABLES_FAIL_STATUS=63 \
	MOCK_FLUSH_AWK_FAIL_STATUS=68 MOCK_FWI="$FLUSH_AWK_SENTINEL" bash "$FLUSH_STATUS_FIXTURE"); then
	:
else
	fail "flush_r fixture failed during injected awk error"
fi
[ "$flush_status" -eq 68 ] || fail "flush_r masked chain enumeration failure (got $flush_status)"
[ ! -s "$IPTABLES_LOG" ] ||
	fail "flush_r deleted rules before completing chain enumeration"
[ "$(cat "$FLUSH_AWK_SENTINEL")" = 'keep-last-good-awk' ] ||
	fail "flush_r replaced the include after chain enumeration failed"

for operation_case in 'delete:63:1' 'flush:64:2' 'delete-chain:65:3'; do
	operation=${operation_case%%:*}
	operation_rest=${operation_case#*:}
	operation_status=${operation_rest%%:*}
	expected_calls=${operation_rest#*:}
	: > "$SAVE_LOG"
	: > "$IPTABLES_LOG"
	if flush_status=$(PATH="$MOCK_BIN:$PATH" SAVE_LOG="$SAVE_LOG" IPTABLES_LOG="$IPTABLES_LOG" \
		MOCK_SAVE_FAIL_TABLE=none MOCK_SAVE_FAIL_STATUS=62 \
		MOCK_IPTABLES_FAIL_OP="$operation" MOCK_IPTABLES_FAIL_STATUS="$operation_status" \
		MOCK_FWI="$TMP_DIR/flush-$operation-failure" bash "$FLUSH_STATUS_FIXTURE"); then
		:
	else
		fail "flush_r fixture failed during iptables $operation error case"
	fi
	[ "$flush_status" -eq "$operation_status" ] ||
		fail "flush_r masked iptables $operation failure (got $flush_status)"
	[ "$(wc -l < "$IPTABLES_LOG" | tr -d ' ')" -eq "$expected_calls" ] ||
		fail "flush_r continued after iptables $operation failed"
done

: > "$SAVE_LOG"
: > "$IPTABLES_LOG"
if flush_status=$(PATH="$MOCK_BIN:$PATH" SAVE_LOG="$SAVE_LOG" IPTABLES_LOG="$IPTABLES_LOG" \
	MOCK_SAVE_FAIL_TABLE=none MOCK_SAVE_FAIL_STATUS=62 \
	MOCK_IPTABLES_FAIL_OP=none MOCK_IPTABLES_FAIL_STATUS=63 MOCK_FWI="$TMP_DIR" \
	bash "$FLUSH_STATUS_FIXTURE"); then
	:
else
	fail "flush_r fixture failed during firewall include write error case"
fi
[ "$flush_status" -ne 0 ] || fail "flush_r ignored an unwritable firewall include destination"

: > "$SAVE_LOG"
: > "$IPTABLES_LOG"
if flush_status=$(PATH="$MOCK_BIN:$PATH" SAVE_LOG="$SAVE_LOG" IPTABLES_LOG="$IPTABLES_LOG" \
	MOCK_SAVE_FAIL_TABLE=none MOCK_SAVE_FAIL_STATUS=62 \
	MOCK_IPTABLES_FAIL_OP=none MOCK_IPTABLES_FAIL_STATUS=63 MOCK_FWI="$TMP_DIR/flush-success" \
	bash "$FLUSH_STATUS_FIXTURE"); then
	:
else
	fail "flush_r fixture failed during successful cleanup case"
fi
[ "$flush_status" -eq 0 ] || fail "flush_r rejected healthy iptables cleanup"
[ "$(wc -l < "$IPTABLES_LOG" | tr -d ' ')" -eq 6 ] ||
	fail "flush_r did not remove both nat and mangle rules/chains"
[ "$(cat "$TMP_DIR/flush-success")" = '#!/bin/sh' ] ||
	fail "flush_r did not recreate an exact empty firewall include after successful cleanup"

# Failed atomic replacement must preserve the previously published include.
FLUSH_ATOMIC_SENTINEL="$TMP_DIR/flush-atomic-last-good"
printf 'keep-last-good-after-rename-failure\n' > "$FLUSH_ATOMIC_SENTINEL"
: > "$SAVE_LOG"
: > "$IPTABLES_LOG"
if flush_status=$(PATH="$MOCK_BIN:$PATH" SAVE_LOG="$SAVE_LOG" IPTABLES_LOG="$IPTABLES_LOG" \
	MOCK_SAVE_FAIL_TABLE=none MOCK_SAVE_FAIL_STATUS=62 \
	MOCK_IPTABLES_FAIL_OP=none MOCK_IPTABLES_FAIL_STATUS=63 \
	MOCK_FWI="$FLUSH_ATOMIC_SENTINEL" MOCK_FWI_MV_FAIL_STATUS=66 \
	bash "$FLUSH_STATUS_FIXTURE"); then
	:
else
	fail "flush_r fixture failed during injected include rename failure"
fi
[ "$flush_status" -eq 66 ] || fail "flush_r masked atomic include rename failure (got $flush_status)"
[ "$(cat "$FLUSH_ATOMIC_SENTINEL")" = 'keep-last-good-after-rename-failure' ] ||
	fail "flush_r truncated the last-good include before replacement was ready"
flush_stage_count=$(find "$TMP_DIR" -mindepth 1 -maxdepth 1 -type d \
	-name '.shadowsocks-iptables-clear.*' | wc -l | tr -d ' ')
[ "$flush_stage_count" -eq 0 ] || fail "flush_r left $flush_stage_count private include staging directories"
echo "Shadowsocks firewall cleanup backend error propagation and atomic include regression: PASS"
