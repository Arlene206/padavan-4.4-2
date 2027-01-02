#!/bin/sh
set -eu

fail()
{
	printf '%s\n' "$*" >&2
	exit 1
}

TEST_DIR=$(CDPATH= cd -- "$(dirname "$0")" && pwd)
SOURCE="$TEST_DIR/../files/usr/bin/autostart.sh"
TMP_DIR=$(mktemp -d "${TMPDIR:-/tmp}/autostart-status.XXXXXX")
trap 'rm -rf "$TMP_DIR"' EXIT HUP INT TERM

mkdir -p "$TMP_DIR/bin" "$TMP_DIR/storage" "$TMP_DIR/ssl/certs"
sed \
	-e "s|/etc/storage|$TMP_DIR/storage|g" \
	-e "s|/usr/bin|$TMP_DIR/bin|g" \
	-e "s|/sbin/notify_protected_listener|$TMP_DIR/bin/notify_protected_listener|g" \
	-e "s|/sbin/notify_frp|$TMP_DIR/bin/notify_frp|g" \
	-e "s|/etc/ssl|$TMP_DIR/ssl|g" \
	-e "s|/tmp/dnsmasq.dom|$TMP_DIR/dnsmasq.dom|g" \
	"$SOURCE" > "$TMP_DIR/autostart.sh"

cat > "$TMP_DIR/bin/nvram" <<'STUB'
#!/bin/sh
case "${1:-}" in
	get_checked)
		[ "$#" -eq 2 ] || exit 1
		if [ "${NVRAM_FAIL_KEY:-}" = "$2" ]; then
			exit "${NVRAM_FAIL_STATUS:-9}"
		fi
		case "$2" in
			adg_enable) echo "${ENABLE_ADG:-1}" ;;
			ss_enable) echo "${ENABLE_SS:-0}" ;;
			ddnsto_enable) echo "${ENABLE_DDNSTO:-1}" ;;
			sdns_enable) echo "${ENABLE_SMARTDNS:-0}" ;;
			sdns_port) echo "${SMARTDNS_PORT:-6053}" ;;
			frpc_enable) echo "${ENABLE_FRPC:-1}" ;;
			aliddns_enable) echo "${ENABLE_ALIDDNS:-0}" ;;
			frps_enable) echo "${ENABLE_FRPS:-0}" ;;
			*) echo 0 ;;
		esac
		;;
	get_snapshot_checked)
		[ "$#" -eq 4 ] &&
		[ "$2" = "--" ] &&
		[ "$3" = frpc_enable ] &&
		[ "$4" = frps_enable ] || exit 1
		if [ "${NVRAM_FAIL_KEY:-}" = "$3" ] ||
		   [ "${NVRAM_FAIL_KEY:-}" = "$4" ]; then
			exit "${NVRAM_FAIL_STATUS:-9}"
		fi
		case "${ENABLE_FRPC:-1}:${ENABLE_FRPS:-0}" in
			1:1) echo 'MQ==:MQ==' ;;
			1:0) echo 'MQ==:MA==' ;;
			0:1) echo 'MA==:MQ==' ;;
			0:0) echo 'MA==:MA==' ;;
			*) exit 1 ;;
		esac
		;;
	*) exit 1 ;;
esac
STUB
cat > "$TMP_DIR/bin/ping" <<'STUB'
#!/bin/sh
exit 0
STUB
cat > "$TMP_DIR/bin/logger" <<'STUB'
#!/bin/sh
printf '%s\n' "$*" >> "$AUTOSTART_LOG"
STUB
cat > "$TMP_DIR/bin/ap_script.sh" <<'STUB'
#!/bin/sh
exit 0
STUB
cat > "$TMP_DIR/bin/sh_ezscript.sh" <<'STUB'
#!/bin/sh
exit 0
STUB
cat > "$TMP_DIR/bin/adguardhome.sh" <<'STUB'
#!/bin/sh
printf 'adguardhome:%s\n' "$*" >> "$AUTOSTART_CALLS"
exit "${ADGUARD_STATUS:-0}"
STUB
cat > "$TMP_DIR/bin/ddnsto.sh" <<'STUB'
#!/bin/sh
printf 'ddnsto:%s\n' "$*" >> "$AUTOSTART_CALLS"
exit "${DDNSTO_STATUS:-0}"
STUB
cat > "$TMP_DIR/bin/frp.sh" <<'STUB'
#!/bin/sh
printf 'frp:%s\n' "$*" >> "$AUTOSTART_CALLS"
exit "${FRP_STATUS:-0}"
STUB
cat > "$TMP_DIR/bin/notify_frp" <<'STUB'
#!/bin/sh
printf 'frp-notify\n' >> "$AUTOSTART_CALLS"
exit "${FRP_STATUS:-0}"
STUB
cat > "$TMP_DIR/bin/notify_protected_listener" <<'STUB'
#!/bin/sh
[ "$#" -eq 1 ] || exit 22
case "$1" in
	adbyby) status=${ADBYBY_NOTIFY_STATUS:-0} ;;
	adguardhome) status=${ADGUARD_NOTIFY_STATUS:-0} ;;
	shadowsocks) status=${SHADOWSOCKS_NOTIFY_STATUS:-0} ;;
	smartdns) status=${SMARTDNS_NOTIFY_STATUS:-0} ;;
	aldriver) status=${ALDRIVER_NOTIFY_STATUS:-0} ;;
	wireguard) status=${WIREGUARD_NOTIFY_STATUS:-0} ;;
	*) exit 22 ;;
esac
printf 'protected-listener:%s\n' "$1" >> "$AUTOSTART_CALLS"
exit "$status"
STUB
cat > "$TMP_DIR/bin/shadowsocks.sh" <<'STUB'
#!/bin/sh
case "$1" in
	status)
		printf 'shadowsocks:status\n' >> "$AUTOSTART_CALLS"
		exit "${SHADOWSOCKS_STATUS:-3}"
		;;
	start)
		printf 'shadowsocks:start\n' >> "$AUTOSTART_CALLS"
		exit "${SHADOWSOCKS_START_STATUS:-0}"
		;;
	*)
		exit 2
		;;
esac
STUB
cat > "$TMP_DIR/bin/smartdns.sh" <<'STUB'
#!/bin/sh
printf 'smartdns:%s\n' "$*" >> "$AUTOSTART_CALLS"
printf 'smartdns-port:%s\n' "${SMARTDNS_PORT:-}" >> "$AUTOSTART_CALLS"
exit "${SMARTDNS_STATUS:-0}"
STUB
cat > "$TMP_DIR/bin/aliddns.sh" <<'STUB'
#!/bin/sh
printf 'aliddns:%s\n' "$*" >> "$AUTOSTART_CALLS"
exit "${ALIDDNS_STATUS:-0}"
STUB
chmod 755 "$TMP_DIR/bin/"*

AUTOSTART_LOG="$TMP_DIR/logger.log"
AUTOSTART_CALLS="$TMP_DIR/calls.log"
export AUTOSTART_LOG AUTOSTART_CALLS
PATH="$TMP_DIR/bin:$PATH"
export PATH
# The firmware disables BusyBox CONFIG_MKTEMP; fail loudly if the script
# regresses to an unavailable applet instead of silently using the host binary.
cat > "$TMP_DIR/bin/mktemp" <<'STUB'
#!/bin/sh
exit 127
STUB
chmod 755 "$TMP_DIR/bin/mktemp"
ADGUARD_STATUS=41
ADGUARD_NOTIFY_STATUS=41
DDNSTO_STATUS=42
FRP_STATUS=43
export ADGUARD_STATUS ADGUARD_NOTIFY_STATUS DDNSTO_STATUS FRP_STATUS
ENABLE_ALIDDNS=0
ALIDDNS_STATUS=0
export ENABLE_ALIDDNS ALIDDNS_STATUS

sh -n "$TMP_DIR/autostart.sh"
sh "$TMP_DIR/autostart.sh" >/dev/null 2>&1 || {
	echo "autostart aborted after an optional add-on failure" >&2
	exit 1
}
[ -x "$TMP_DIR/storage/sh_ezscript.sh" ] || fail "packaged sh_ezscript default was not seeded without mktemp"
[ -x "$TMP_DIR/storage/ap_script.sh" ] || fail "packaged ap_script default was not seeded without mktemp"

# The seed helper only accepts a single leaf directly below /etc/storage.
sed -n '/^autostart_seed_storage_script()/,/^}/p' "$TMP_DIR/autostart.sh" > "$TMP_DIR/seed-function.sh"
[ -s "$TMP_DIR/seed-function.sh" ] || fail "could not extract autostart seed helper"
. "$TMP_DIR/seed-function.sh"
mkdir -p "$TMP_DIR/external"
if autostart_seed_storage_script "$TMP_DIR/bin/sh_ezscript.sh" "$TMP_DIR/storage/../external/escaped.sh"; then
	fail "autostart seed helper accepted a path escaping /etc/storage"
fi
[ ! -e "$TMP_DIR/external/escaped.sh" ] || fail "path traversal created a file outside storage"
if autostart_seed_storage_script "$TMP_DIR/bin/sh_ezscript.sh" "$TMP_DIR/storage/nested/../escaped.sh"; then
	fail "autostart seed helper accepted a nested dot-segment destination"
fi
[ ! -e "$TMP_DIR/storage/escaped.sh" ] || fail "nested path validation created an unexpected file"
grep -Fxq 'protected-listener:adguardhome' "$AUTOSTART_CALLS" || {
	echo "AdGuardHome PID 1 start request was not attempted" >&2
	exit 1
}
if grep -Fxq 'adguardhome:start' "$AUTOSTART_CALLS"; then
	fail "AdGuardHome bypassed PID 1 and launched directly"
fi
grep -Fxq 'ddnsto:start' "$AUTOSTART_CALLS" || {
	echo "DDNSTO start was not attempted after an earlier add-on failure" >&2
	exit 1
}
grep -Fxq 'frp-notify' "$AUTOSTART_CALLS" || {
	echo "FRP PID1 notification was not attempted after earlier add-on failures" >&2
	exit 1
}
grep -Fq 'AdGuardHome start request rejected (status=41)' "$AUTOSTART_LOG" || {
	echo "AdGuardHome PID 1 request failure status was not logged" >&2
	exit 1
}
grep -Fq 'DDNSTO autostart failed (status=42)' "$AUTOSTART_LOG" || {
	echo "DDNSTO launcher failure status was not logged" >&2
	exit 1
}
grep -Fq 'FRP autostart failed (status=43)' "$AUTOSTART_LOG" || {
	echo "FRP launcher failure status was not logged" >&2
	exit 1
}

: > "$AUTOSTART_LOG"
: > "$AUTOSTART_CALLS"
ADGUARD_NOTIFY_STATUS=0
DDNSTO_STATUS=0
FRP_STATUS=0
export ADGUARD_STATUS ADGUARD_NOTIFY_STATUS DDNSTO_STATUS FRP_STATUS
sh "$TMP_DIR/autostart.sh" >/dev/null 2>&1 || {
	echo "autostart failed when optional launchers succeeded" >&2
	exit 1
}
if grep -Eq 'AdGuardHome start request rejected|DDNSTO autostart failed|FRP autostart failed' "$AUTOSTART_LOG"; then
	echo "successful launcher emitted a false failure diagnostic" >&2
	exit 1
fi

# RC starts Shadowsocks before the network-ready autostart pass. RUNNING must
# not start another full proxy worker set.
: > "$AUTOSTART_LOG"
: > "$AUTOSTART_CALLS"
ENABLE_SS=1
SHADOWSOCKS_STATUS=0
export ENABLE_SS SHADOWSOCKS_STATUS
sh "$TMP_DIR/autostart.sh" >/dev/null 2>&1 || fail "autostart aborted while Shadowsocks was already running"
grep -Fxq 'shadowsocks:status' "$AUTOSTART_CALLS" || fail "autostart did not inspect Shadowsocks before starting"
if grep -Fxq 'shadowsocks:start' "$AUTOSTART_CALLS"; then
	fail "autostart duplicated the Shadowsocks workers already launched by RC"
fi
grep -Fq 'Shadowsocks 已由路由启动阶段启动，跳过重复启动' "$AUTOSTART_LOG" || fail "duplicate Shadowsocks startup was not reported"

# A confirmed ABSENT service may still be started by the network-ready pass.
: > "$AUTOSTART_LOG"
: > "$AUTOSTART_CALLS"
SHADOWSOCKS_STATUS=3
export SHADOWSOCKS_STATUS
sh "$TMP_DIR/autostart.sh" >/dev/null 2>&1 || fail "autostart aborted while Shadowsocks was confirmed absent"
grep -Fxq 'shadowsocks:status' "$AUTOSTART_CALLS" || fail "absent Shadowsocks was not inspected"
grep -Fxq 'protected-listener:shadowsocks' "$AUTOSTART_CALLS" || fail "confirmed-absent Shadowsocks was not queued through PID 1"
if grep -Fxq 'shadowsocks:start' "$AUTOSTART_CALLS"; then
	fail "autostart bypassed PID 1 for Shadowsocks"
fi

# UNKNOWN is not ABSENT: an incomplete process inventory must never authorize
# a second set of proxy workers.
: > "$AUTOSTART_LOG"
: > "$AUTOSTART_CALLS"
SHADOWSOCKS_STATUS=4
export SHADOWSOCKS_STATUS
sh "$TMP_DIR/autostart.sh" >/dev/null 2>&1 || fail "autostart aborted while Shadowsocks state was unknown"
grep -Fxq 'shadowsocks:status' "$AUTOSTART_CALLS" || fail "unknown Shadowsocks state was not inspected"
if grep -Fxq 'shadowsocks:start' "$AUTOSTART_CALLS"; then
	fail "autostart started Shadowsocks after an UNKNOWN process inventory"
fi
grep -Fq 'Shadowsocks 进程状态未知 (status=4)，拒绝重复启动' "$AUTOSTART_LOG" || fail "UNKNOWN Shadowsocks state was not logged fail-closed"
ENABLE_SS=0
unset SHADOWSOCKS_STATUS
export ENABLE_SS


: > "$AUTOSTART_LOG"
: > "$AUTOSTART_CALLS"
mkdir -p "$TMP_DIR/storage/dnsmasq"
printf '去广告规则\nadbyby\ncustom-rule\n' > "$TMP_DIR/storage/smartdns_custom.conf"
printf 'no-resolv\nserver=127.0.0.1#6053\nserver=127.0.0.1#53\nserver=/example.com/127.0.0.1#6053\nport=0\nserver=8.8.8.8#53\n' > "$TMP_DIR/storage/dnsmasq/dnsmasq.conf"
printf 'stale-state\n' > "$TMP_DIR/storage/smartdns_conf.ini"
cp "$TMP_DIR/storage/dnsmasq/dnsmasq.conf" "$TMP_DIR/dnsmasq.before"
cp "$TMP_DIR/storage/smartdns_conf.ini" "$TMP_DIR/smartdns-state.before"
ENABLE_SMARTDNS=1
SMARTDNS_PORT=6053
# A malformed persisted-state fixture must remain untouched by the delayed
# launch path. PID 1 dispatches SmartDNS asynchronously, so autostart must not
# bypass its resolver transaction or rewrite daemon-owned state.
SMARTDNS_STATUS=45
SMARTDNS_NOTIFY_STATUS=45
export ENABLE_SMARTDNS SMARTDNS_PORT SMARTDNS_STATUS SMARTDNS_NOTIFY_STATUS
sh "$TMP_DIR/autostart.sh" >/dev/null 2>&1 || {
	echo "autostart failed while dispatching the SmartDNS launcher" >&2
	exit 1
}
cmp -s "$TMP_DIR/dnsmasq.before" "$TMP_DIR/storage/dnsmasq/dnsmasq.conf" || {
	echo "autostart modified DNSMasq configuration outside SmartDNS lifecycle" >&2
	exit 1
}
cmp -s "$TMP_DIR/smartdns-state.before" "$TMP_DIR/storage/smartdns_conf.ini" || {
	echo "autostart consumed malformed SmartDNS saved state" >&2
	exit 1
}
grep -Fxq 'protected-listener:smartdns' "$AUTOSTART_CALLS" || {
	echo "SmartDNS PID 1 start request was not attempted" >&2
	exit 1
}
if grep -Fxq 'smartdns:start' "$AUTOSTART_CALLS"; then
	echo "SmartDNS was launched directly instead of through PID 1" >&2
	exit 1
fi
grep -Fq 'SmartDNS start request rejected (status=45)' "$AUTOSTART_LOG" || {
	echo "SmartDNS PID 1 request failure was not reported" >&2
	exit 1
}
grep -Fxq 'ddnsto:start' "$AUTOSTART_CALLS" || {
	echo "SmartDNS failure blocked independent DDNSTO startup" >&2
	exit 1
}
grep -Fxq 'frp-notify' "$AUTOSTART_CALLS" || {
	echo "SmartDNS failure blocked independent FRP startup" >&2
	exit 1
}
grep -Fxq 'custom-rule' "$TMP_DIR/storage/smartdns_custom.conf" || {
	echo "autostart removed a user-owned SmartDNS custom rule" >&2
	exit 1
}
if grep -Eq '去广告|adbyby' "$TMP_DIR/storage/smartdns_custom.conf"; then
	echo "autostart did not remove obsolete ad-blocking custom lines" >&2
	exit 1
fi
SMARTDNS_STATUS=0
export SMARTDNS_STATUS

: > "$AUTOSTART_LOG"
: > "$AUTOSTART_CALLS"
printf 'server=127.0.0.1#6053\nserver=127.0.0.1#53\n' > "$TMP_DIR/storage/dnsmasq/dnsmasq.conf"
cp "$TMP_DIR/storage/dnsmasq/dnsmasq.conf" "$TMP_DIR/dnsmasq.invalid-port.before"
SMARTDNS_PORT='6053/d'
export SMARTDNS_PORT
sh "$TMP_DIR/autostart.sh" >/dev/null 2>&1 || {
	echo "autostart failed while dispatching SmartDNS with an invalid port" >&2
	exit 1
}
grep -Fxq 'protected-listener:smartdns' "$AUTOSTART_CALLS" || {
	echo "autostart did not queue SmartDNS through PID 1" >&2
	exit 1
}
if grep -Fxq 'smartdns:start' "$AUTOSTART_CALLS"; then
	echo "autostart bypassed PID 1 while dispatching SmartDNS" >&2
	exit 1
fi
cmp -s "$TMP_DIR/dnsmasq.invalid-port.before" "$TMP_DIR/storage/dnsmasq/dnsmasq.conf" || {
	echo "autostart modified DNSMasq upstreams before SmartDNS validated the port" >&2
	exit 1
}


# AliDDNS depends on the firmware CA bundle. Its failure to prepare must skip
# only AliDDNS, not the other independent autostart services.
: > "$AUTOSTART_LOG"
: > "$AUTOSTART_CALLS"
ENABLE_ALIDDNS=1
ALIDDNS_STATUS=44
ENABLE_SMARTDNS=0
export ENABLE_ALIDDNS ALIDDNS_STATUS ENABLE_SMARTDNS
rm -f "$TMP_DIR/ssl/certs/ca-certificates.crt"
sh "$TMP_DIR/autostart.sh" >/dev/null 2>&1 || {
	echo "autostart failed when AliDDNS CA bundle was missing" >&2
	exit 1
}
if grep -Fxq 'aliddns:start' "$AUTOSTART_CALLS"; then
	echo "AliDDNS launched without its required CA trust bundle" >&2
	exit 1
fi
grep -Fq 'AliDDNS autostart skipped: CA trust bundle is not readable' "$AUTOSTART_LOG" || {
	echo "missing AliDDNS CA dependency was not logged" >&2
	exit 1
}
grep -Fxq 'ddnsto:start' "$AUTOSTART_CALLS" || {
	echo "missing AliDDNS CA bundle incorrectly blocked DDNSTO" >&2
	exit 1
}
grep -Fxq 'frp-notify' "$AUTOSTART_CALLS" || {
	echo "missing AliDDNS CA bundle incorrectly blocked FRP" >&2
	exit 1
}

: > "$AUTOSTART_LOG"
: > "$AUTOSTART_CALLS"
printf 'symlink target CA bundle\n' > "$TMP_DIR/ca-bundle-target"
ln -s "$TMP_DIR/ca-bundle-target" "$TMP_DIR/ssl/certs/ca-certificates.crt"
sh "$TMP_DIR/autostart.sh" >/dev/null 2>&1 || {
	echo "autostart failed while rejecting a symlinked AliDDNS CA bundle" >&2
	exit 1
}
if grep -Fxq 'aliddns:start' "$AUTOSTART_CALLS"; then
	echo "AliDDNS started with a symlinked CA trust bundle" >&2
	exit 1
fi
grep -Fq 'AliDDNS autostart skipped: CA trust bundle is not readable' "$AUTOSTART_LOG" || {
	echo "symlinked AliDDNS CA dependency was not logged" >&2
	exit 1
}
grep -Fxq 'ddnsto:start' "$AUTOSTART_CALLS" || {
	echo "symlinked AliDDNS CA bundle incorrectly blocked DDNSTO" >&2
	exit 1
}
grep -Fxq 'frp-notify' "$AUTOSTART_CALLS" || {
	echo "symlinked AliDDNS CA bundle incorrectly blocked FRP" >&2
	exit 1
}
rm -f "$TMP_DIR/ssl/certs/ca-certificates.crt"

# A readable leaf does not make an untrusted CA path safe. Reject symlinked
# directory components, writable parent directories, writable bundles and
# hard-linked bundles before invoking the AliDDNS daemon.
expect_ca_path_rejected()
{
	_ca_rejection_reason=$1
	: > "$AUTOSTART_LOG"
	: > "$AUTOSTART_CALLS"
	sh "$TMP_DIR/autostart.sh" >/dev/null 2>&1 ||
		fail "autostart failed while rejecting $_ca_rejection_reason"
	if grep -Fxq 'aliddns:start' "$AUTOSTART_CALLS"; then
		fail "AliDDNS started with $_ca_rejection_reason"
	fi
	grep -Fq 'AliDDNS autostart skipped: CA trust bundle is not readable or not trusted' "$AUTOSTART_LOG" ||
		fail "AliDDNS did not log $_ca_rejection_reason"
}

mkdir -p "$TMP_DIR/ssl-external/certs"
printf 'external CA bundle\n' > "$TMP_DIR/ssl-external/certs/ca-certificates.crt"
mv "$TMP_DIR/ssl" "$TMP_DIR/ssl-real"
ln -s "$TMP_DIR/ssl-external" "$TMP_DIR/ssl"
expect_ca_path_rejected "a symlinked CA root directory"
rm "$TMP_DIR/ssl"
mv "$TMP_DIR/ssl-real" "$TMP_DIR/ssl"

mv "$TMP_DIR/ssl/certs" "$TMP_DIR/ssl/certs-real"
ln -s "$TMP_DIR/ssl-external/certs" "$TMP_DIR/ssl/certs"
expect_ca_path_rejected "a symlinked CA certs directory"
rm "$TMP_DIR/ssl/certs"
mv "$TMP_DIR/ssl/certs-real" "$TMP_DIR/ssl/certs"

chmod 777 "$TMP_DIR"
expect_ca_path_rejected "a group/world-writable CA parent directory"
chmod 1777 "$TMP_DIR"
expect_ca_path_rejected "a sticky world-writable CA parent directory"
chmod 700 "$TMP_DIR"
chmod 777 "$TMP_DIR/ssl"
expect_ca_path_rejected "a group/world-writable CA root directory"
chmod 755 "$TMP_DIR/ssl"
chmod 777 "$TMP_DIR/ssl/certs"
expect_ca_path_rejected "a group/world-writable CA certs directory"
chmod 755 "$TMP_DIR/ssl/certs"

printf 'unsafe writable CA bundle\n' > "$TMP_DIR/ssl/certs/ca-certificates.crt"
chmod 666 "$TMP_DIR/ssl/certs/ca-certificates.crt"
expect_ca_path_rejected "a group/world-writable CA bundle"
chmod 644 "$TMP_DIR/ssl/certs/ca-certificates.crt"
ln "$TMP_DIR/ssl/certs/ca-certificates.crt" "$TMP_DIR/ca-bundle-hardlink"
expect_ca_path_rejected "a hard-linked CA bundle"
rm "$TMP_DIR/ca-bundle-hardlink"
rm -f "$TMP_DIR/ssl/certs/ca-certificates.crt"

: > "$AUTOSTART_LOG"
: > "$AUTOSTART_CALLS"
printf 'test CA bundle\n' > "$TMP_DIR/ssl/certs/ca-certificates.crt"
sh "$TMP_DIR/autostart.sh" >/dev/null 2>&1 || {
	echo "autostart failed when AliDDNS CA bundle was present" >&2
	exit 1
}
grep -Fxq 'aliddns:start' "$AUTOSTART_CALLS" || {
	echo "AliDDNS did not start after its CA trust bundle became readable" >&2
	exit 1
}
grep -Fq 'AliDDNS autostart failed (status=44)' "$AUTOSTART_LOG" || {
	echo "AliDDNS launcher failure status was not logged after CA readiness" >&2
	exit 1
}

# A failed NVRAM read skips only that dependent feature, logs its key/status,
# and does not prevent unrelated add-ons from starting.
: > "$AUTOSTART_LOG"
: > "$AUTOSTART_CALLS"
ADGUARD_STATUS=0
DDNSTO_STATUS=0
FRP_STATUS=0
ENABLE_ADG=1
ENABLE_DDNSTO=1
ENABLE_FRPC=1
ENABLE_ALIDDNS=0
ENABLE_SMARTDNS=0
export ADGUARD_STATUS DDNSTO_STATUS FRP_STATUS ENABLE_ADG ENABLE_DDNSTO
export ENABLE_FRPC ENABLE_ALIDDNS ENABLE_SMARTDNS
NVRAM_FAIL_STATUS=9
export NVRAM_FAIL_STATUS

NVRAM_FAIL_KEY=adg_enable
export NVRAM_FAIL_KEY
sh "$TMP_DIR/autostart.sh" >/dev/null 2>&1 || fail "autostart aborted on adg_enable read failure"
if grep -Fxq 'protected-listener:adguardhome' "$AUTOSTART_CALLS"; then fail "AdGuardHome was queued after NVRAM read failure"; fi
if grep -Fxq 'adguardhome:start' "$AUTOSTART_CALLS"; then fail "AdGuardHome launched directly after NVRAM read failure"; fi
grep -Fxq 'ddnsto:start' "$AUTOSTART_CALLS" || fail "AdGuardHome read failure blocked DDNSTO"
grep -Fxq 'frp-notify' "$AUTOSTART_CALLS" || fail "AdGuardHome read failure blocked FRP"
grep -Fq 'NVRAM read failed for adg_enable (status=9)' "$AUTOSTART_LOG" || fail "AdGuardHome NVRAM failure was not logged"

: > "$AUTOSTART_LOG"
: > "$AUTOSTART_CALLS"
NVRAM_FAIL_KEY=ddnsto_enable
export NVRAM_FAIL_KEY
sh "$TMP_DIR/autostart.sh" >/dev/null 2>&1 || fail "autostart aborted on ddnsto_enable read failure"
if grep -Fxq 'ddnsto:start' "$AUTOSTART_CALLS"; then fail "DDNSTO launched after NVRAM read failure"; fi
grep -Fxq 'protected-listener:adguardhome' "$AUTOSTART_CALLS" || fail "DDNSTO read failure blocked AdGuardHome PID 1 dispatch"
if grep -Fxq 'adguardhome:start' "$AUTOSTART_CALLS"; then fail "AdGuardHome bypassed PID 1 after DDNSTO read failure"; fi
grep -Fxq 'frp-notify' "$AUTOSTART_CALLS" || fail "DDNSTO read failure blocked FRP"
grep -Fq 'NVRAM read failed for ddnsto_enable (status=9)' "$AUTOSTART_LOG" || fail "DDNSTO NVRAM failure was not logged"

: > "$AUTOSTART_LOG"
: > "$AUTOSTART_CALLS"
NVRAM_FAIL_KEY=frpc_enable
export NVRAM_FAIL_KEY
sh "$TMP_DIR/autostart.sh" >/dev/null 2>&1 || fail "autostart aborted on frpc_enable read failure"
if grep -Fxq 'frp-notify' "$AUTOSTART_CALLS"; then fail "FRP launched after NVRAM read failure"; fi
grep -Fxq 'ddnsto:start' "$AUTOSTART_CALLS" || fail "FRP read failure blocked DDNSTO"
grep -Fq 'FRP enable snapshot read failed (status=9)' "$AUTOSTART_LOG" || fail "FRP NVRAM snapshot failure was not logged"
grep -Fq 'FRP autostart failed (status=9)' "$AUTOSTART_LOG" || fail "FRP did not preserve NVRAM failure status"

# The two FRP selectors are an atomic snapshot: failure reading either one
# must prevent dispatch, even when the other selector alone enables a client.
: > "$AUTOSTART_LOG"
: > "$AUTOSTART_CALLS"
NVRAM_FAIL_KEY=frps_enable
export NVRAM_FAIL_KEY
sh "$TMP_DIR/autostart.sh" >/dev/null 2>&1 || fail "autostart aborted on frps_enable snapshot failure"
if grep -Fxq 'frp-notify' "$AUTOSTART_CALLS"; then fail "FRP launched with an incomplete enable snapshot"; fi
grep -Fxq 'ddnsto:start' "$AUTOSTART_CALLS" || fail "FRPS snapshot read failure blocked DDNSTO"
grep -Fq 'FRP autostart failed (status=9)' "$AUTOSTART_LOG" || fail "FRPS snapshot failure was not preserved"
unset NVRAM_FAIL_KEY NVRAM_FAIL_STATUS

# FRPS-only configuration must still dispatch the shared FRP notifier.
: > "$AUTOSTART_LOG"
: > "$AUTOSTART_CALLS"
ENABLE_FRPC=0
ENABLE_FRPS=1
export ENABLE_FRPC ENABLE_FRPS
sh "$TMP_DIR/autostart.sh" >/dev/null 2>&1 || fail "autostart aborted with FRPS enabled and FRPC disabled"
grep -Fxq 'frp-notify' "$AUTOSTART_CALLS" || fail "FRPS-only configuration did not start FRP"
grep -Fxq 'ddnsto:start' "$AUTOSTART_CALLS" || fail "FRPS-only configuration blocked DDNSTO"

# With both selectors disabled, the snapshot must not start FRP.
: > "$AUTOSTART_LOG"
: > "$AUTOSTART_CALLS"
ENABLE_FRPC=0
ENABLE_FRPS=0
export ENABLE_FRPC ENABLE_FRPS
sh "$TMP_DIR/autostart.sh" >/dev/null 2>&1 || fail "autostart aborted with both FRP selectors disabled"
if grep -Fxq 'frp-notify' "$AUTOSTART_CALLS"; then fail "FRP started with both selectors disabled"; fi
grep -Fxq 'ddnsto:start' "$AUTOSTART_CALLS" || fail "disabled FRP incorrectly blocked DDNSTO"
unset ENABLE_FRPC ENABLE_FRPS


# Persistent script symlinks can be restored from an uploaded storage archive.
# Boot-time default seeding must neither follow a dangling destination link
# nor execute a linked custom ap_script as root.
: > "$AUTOSTART_LOG"
: > "$AUTOSTART_CALLS"
rm -f "$TMP_DIR/storage/sh_ezscript.sh" "$TMP_DIR/storage/ap_script.sh"
echo 'do-not-overwrite-this-target' > "$TMP_DIR/sh-ezscript-target"
ln -s "$TMP_DIR/sh-ezscript-target" "$TMP_DIR/storage/sh_ezscript.sh"
cat > "$TMP_DIR/ap-script-target" <<'STUB'
#!/bin/sh
echo executed >> "$AP_SCRIPT_TARGET_LOG"
STUB
chmod 755 "$TMP_DIR/ap-script-target"
ln -s "$TMP_DIR/ap-script-target" "$TMP_DIR/storage/ap_script.sh"
AP_SCRIPT_TARGET_LOG="$TMP_DIR/ap-script-executed"
export AP_SCRIPT_TARGET_LOG
sh "$TMP_DIR/autostart.sh" >/dev/null 2>&1 || fail "autostart failed while rejecting persistent script symlinks"
[ -L "$TMP_DIR/storage/sh_ezscript.sh" ] || fail "sh_ezscript symlink was replaced or followed"
[ "$(cat "$TMP_DIR/sh-ezscript-target")" = "do-not-overwrite-this-target" ] || fail "sh_ezscript default copy overwrote a symlink target"
[ -L "$TMP_DIR/storage/ap_script.sh" ] || fail "ap_script symlink was replaced or followed"
[ ! -e "$AP_SCRIPT_TARGET_LOG" ] || fail "autostart executed a symlinked ap_script as root"
grep -Fq 'Refusing to follow persistent script symlink' "$AUTOSTART_LOG" || fail "sh_ezscript symlink rejection was not logged"
grep -Fq 'Skipping symlinked persistent ap_script.sh' "$AUTOSTART_LOG" || fail "ap_script symlink rejection was not logged"


# A destination created after preflight must win without being overwritten.
REAL_LN=$(command -v ln)
cat > "$TMP_DIR/bin/ln" <<'STUB'
#!/bin/sh
if [ "${AUTOSTART_SEED_RACE_DEST:-}" = "$2" ]; then
	printf '%s\n' "$AUTOSTART_SEED_RACE_CONTENT" > "$2"
fi
exec "$AUTOSTART_REAL_LN" "$@"
STUB
chmod 755 "$TMP_DIR/bin/ln"
: > "$AUTOSTART_LOG"
: > "$AUTOSTART_CALLS"
rm -f "$TMP_DIR/storage/sh_ezscript.sh" "$TMP_DIR/storage/ap_script.sh"
AUTOSTART_REAL_LN="$REAL_LN"
AUTOSTART_SEED_RACE_DEST="$TMP_DIR/storage/sh_ezscript.sh"
AUTOSTART_SEED_RACE_CONTENT="concurrent-user-script"
export AUTOSTART_REAL_LN AUTOSTART_SEED_RACE_DEST AUTOSTART_SEED_RACE_CONTENT
sh "$TMP_DIR/autostart.sh" >/dev/null 2>&1 || fail "autostart failed while another writer published a persistent script"
[ "$(cat "$TMP_DIR/storage/sh_ezscript.sh")" = "concurrent-user-script" ] || fail "default publication replaced a concurrent user script"
grep -Fq 'Persistent script appeared during publication; preserving it' "$AUTOSTART_LOG" || fail "concurrent publication was not recognized"

# Replacing a non-executable legacy leaf must not follow a directory symlink
# planted after preflight. BusyBox mv -T is required for leaf-only rename.
: > "$AUTOSTART_LOG"
: > "$AUTOSTART_CALLS"
rm -f "$TMP_DIR/storage/sh_ezscript.sh" "$TMP_DIR/storage/ap_script.sh"
printf 'legacy non-executable script\n' > "$TMP_DIR/storage/sh_ezscript.sh"
chmod 644 "$TMP_DIR/storage/sh_ezscript.sh"
mkdir "$TMP_DIR/mv-race-target"
AUTOSTART_REAL_MV=$(command -v mv)
cat > "$TMP_DIR/bin/mv" <<'STUB'
#!/bin/sh
if [ "${AUTOSTART_SEED_MV_RACE_DEST:-}" = "${3:-}" ]; then
	[ "${1:-}" = "-fT" ] || {
		echo "autostart replacement did not use mv -fT" >&2
		exit 91
	}
	rm -f "$3" || exit 92
	ln -s "$AUTOSTART_SEED_MV_RACE_TARGET" "$3" || exit 93
fi
exec "$AUTOSTART_REAL_MV" "$@"
STUB
chmod 755 "$TMP_DIR/bin/mv"
AUTOSTART_SEED_MV_RACE_DEST="$TMP_DIR/storage/sh_ezscript.sh"
AUTOSTART_SEED_MV_RACE_TARGET="$TMP_DIR/mv-race-target"
export AUTOSTART_REAL_MV AUTOSTART_SEED_MV_RACE_DEST AUTOSTART_SEED_MV_RACE_TARGET
sh "$TMP_DIR/autostart.sh" >/dev/null 2>&1 || fail "autostart failed while replacing a raced directory symlink"
[ -f "$TMP_DIR/storage/sh_ezscript.sh" ] && [ ! -L "$TMP_DIR/storage/sh_ezscript.sh" ] || fail "raced destination symlink was not replaced as a leaf"
[ -x "$TMP_DIR/storage/sh_ezscript.sh" ] || fail "replacement script was not made executable"
cmp -s "$TMP_DIR/bin/sh_ezscript.sh" "$TMP_DIR/storage/sh_ezscript.sh" || fail "packaged script contents were not published"
[ ! -e "$TMP_DIR/mv-race-target/script" ] || fail "mv followed a raced directory symlink and wrote outside storage"
unset AUTOSTART_SEED_MV_RACE_DEST AUTOSTART_SEED_MV_RACE_TARGET

echo "optional add-on and SmartDNS autostart regression: PASS"

