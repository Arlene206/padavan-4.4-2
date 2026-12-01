#!/bin/sh
set -eu
HERE=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
HELPER="$HERE/../scripts/dnsmasq_config_lifecycle.sh"
TMP_DIR=$(mktemp -d "${TMPDIR:-/tmp}/dnsmasq-cleanup.XXXXXX")
mktemp() { echo "disabled BusyBox mktemp applet must not be called" >&2; return 127; }
trap 'rm -rf "$TMP_DIR"' EXIT HUP INT TERM
. "$HELPER"
fail() { echo "DNSMasq exact directive cleanup regression: FAIL: $*" >&2; exit 1; }
CONFIG="$TMP_DIR/dnsmasq.conf"
cat > "$CONFIG" <<'EOF_CONFIG'
# retain this comment: conf-dir=/tmp/dnsmasq.dom/
  conf-dir=/tmp/dnsmasq.dom/  
conf-dir=/tmp/dnsmasq.dom
conf-file=/tmp/dnsmasq.dom/keep.conf
conf-file=/tmp/dnsmasq.dom/gfwlist_list.conf
conf-dir=/tmp/dnsmasq.dom-extra/
conf-dir=/etc/storage/dnsmasq-ss.d
conf-dir=/etc/storage/dnsmasq-ss.d-extra
conf-dir=/etc/storage/dnsmasq.oversea
conf-dir=/etc/storage/dnsmasq.oversea-custom
conf-dir=/tmp/cdn
conf-dir=/tmp/cdn-cache
no-resolv
no-resolv-extra
server=127.0.0.1
server=127.0.0.1#5353
server=127.0.0.1#65353
server=127.0.0.1#65354
server=/gfwlist.example/127.0.0.1#5353
ipset=/gfwlist.example/gfwlist
address=/cdn.example.com/0.0.0.0
EOF_CONFIG
for directive in \
 'conf-dir=/tmp/dnsmasq.dom/' \
 'conf-dir=/tmp/dnsmasq.dom' \
 'conf-file=/tmp/dnsmasq.dom/gfwlist_list.conf' \
 'conf-dir=/etc/storage/dnsmasq-ss.d' \
 'conf-dir=/etc/storage/dnsmasq.oversea' \
 'conf-dir=/tmp/cdn' \
 'no-resolv' \
 'server=127.0.0.1' \
 'server=127.0.0.1#65353'; do
 ss_dnsmasq_remove_exact_directive "$CONFIG" "$directive" || fail "could not remove $directive"
done
for directive in \
 'conf-dir=/tmp/dnsmasq.dom/' \
 'conf-dir=/tmp/dnsmasq.dom' \
 'conf-file=/tmp/dnsmasq.dom/gfwlist_list.conf' \
 'conf-dir=/etc/storage/dnsmasq-ss.d' \
 'conf-dir=/etc/storage/dnsmasq.oversea' \
 'conf-dir=/tmp/cdn' \
 'no-resolv' \
 'server=127.0.0.1' \
 'server=127.0.0.1#65353'; do
 if grep -Fqx "$directive" "$CONFIG"; then fail "owned directive remained: $directive"; fi
done
for preserved in \
 '# retain this comment: conf-dir=/tmp/dnsmasq.dom/' \
 'conf-file=/tmp/dnsmasq.dom/keep.conf' \
 'conf-dir=/tmp/dnsmasq.dom-extra/' \
 'conf-dir=/etc/storage/dnsmasq-ss.d-extra' \
 'conf-dir=/etc/storage/dnsmasq.oversea-custom' \
 'conf-dir=/tmp/cdn-cache' \
 'no-resolv-extra' \
 'server=127.0.0.1#5353' \
 'server=127.0.0.1#65354' \
 'server=/gfwlist.example/127.0.0.1#5353' \
 'ipset=/gfwlist.example/gfwlist' \
 'address=/cdn.example.com/0.0.0.0'; do
 grep -Fqx "$preserved" "$CONFIG" || fail "unrelated directive/comment was removed: $preserved"
done
cp "$CONFIG" "$TMP_DIR/expected-idempotent.conf"
ss_dnsmasq_remove_exact_directive "$CONFIG" 'conf-dir=/tmp/dnsmasq.dom/' || fail "idempotent cleanup returned failure"
cmp -s "$CONFIG" "$TMP_DIR/expected-idempotent.conf" || fail "idempotent cleanup changed an already-clean file"
ss_dnsmasq_remove_exact_directive "$TMP_DIR/missing.conf" 'no-resolv' || fail "missing config should be a no-op"
if ss_dnsmasq_remove_exact_directive "$CONFIG"; then fail "invalid argument count was accepted"; else
 [ "$?" -eq 2 ] || fail "invalid argument count status was not 2"
fi
cp "$CONFIG" "$TMP_DIR/symlink-target"
ln -s "$TMP_DIR/symlink-target" "$TMP_DIR/symlink.conf"
if ss_dnsmasq_remove_exact_directive "$TMP_DIR/symlink.conf" 'no-resolv'; then fail "symlink config was modified"; else
 [ "$?" -eq 1 ] || fail "symlink rejection status was not 1"
fi
cmp -s "$CONFIG" "$TMP_DIR/symlink-target" || fail "symlink target changed"

# The scanner's END block must not replace an AWK input/read error with a
# successful no-match result. Verify the error propagates before any rewrite.
mkdir "$TMP_DIR/failing-bin"
cat > "$TMP_DIR/failing-bin/awk" <<'EOF_AWK'
#!/bin/sh
exit 37
EOF_AWK
chmod 755 "$TMP_DIR/failing-bin/awk"
cp "$CONFIG" "$TMP_DIR/awk-failure.expected"
saved_path=$PATH
PATH="$TMP_DIR/failing-bin:$PATH"
export PATH
if ss_dnsmasq_remove_exact_directive "$CONFIG" 'no-resolv'; then
	awk_status=0
else
	awk_status=$?
fi
PATH=$saved_path
export PATH
[ "$awk_status" -eq 37 ] || fail "awk read failure status was not preserved: $awk_status"
cmp -s "$CONFIG" "$TMP_DIR/awk-failure.expected" || fail "awk scan failure changed the live DNSMasq config"
# Exercise private staging allocation, collision handling, mode, umask and bounds.
IFS=' ' read -r TEST_STAGE_PID TEST_STAGE_REST < /proc/self/stat
SAVED_TEST_UMASK=$(umask)
umask 0022
mkdir "$TMP_DIR/stage-victim"
printf 'stage-sentinel\n' > "$TMP_DIR/stage-victim/sentinel"
ln -s "$TMP_DIR/stage-victim" "$TMP_DIR/.ss-stage-probe.$TEST_STAGE_PID.0"
ss_create_private_stage_dir "$TMP_DIR" ss-stage-probe || fail "private stage allocator did not skip a symlink collision"
STAGE_DIR="$SS_PRIVATE_STAGE_DIR"
[ "$STAGE_DIR" = "$TMP_DIR/.ss-stage-probe.$TEST_STAGE_PID.1" ] || fail "private stage allocator did not choose the next candidate"
[ "$(stat -c '%a' "$STAGE_DIR")" = 700 ] || fail "private stage directory mode was not 0700"
[ "$(umask)" = 0022 ] || fail "private stage allocator did not restore caller umask"
ss_cleanup_private_stage_dir "$STAGE_DIR" || fail "empty private stage cleanup failed"
[ -L "$TMP_DIR/.ss-stage-probe.$TEST_STAGE_PID.0" ] || fail "allocator collision symlink was modified"
[ "$(cat "$TMP_DIR/stage-victim/sentinel")" = stage-sentinel ] || fail "allocator touched collision target"
ln -s "$TMP_DIR" "$TMP_DIR/stage-parent-link"
if ss_create_private_stage_dir "$TMP_DIR/stage-parent-link" ss-stage-parent; then fail "allocator accepted symlink parent"; fi
attempt=0
while [ "$attempt" -lt 32 ]; do
	mkdir "$TMP_DIR/.ss-stage-exhaust.$TEST_STAGE_PID.$attempt"
	attempt=$((attempt + 1))
done
if ss_create_private_stage_dir "$TMP_DIR" ss-stage-exhaust; then fail "allocator exceeded 32-candidate bound"; fi
[ -z "$SS_PRIVATE_STAGE_DIR" ] || fail "failed allocator returned a path"
[ "$(umask)" = 0022 ] || fail "allocator exhaustion changed umask"
attempt=0
while [ "$attempt" -lt 32 ]; do
	rmdir "$TMP_DIR/.ss-stage-exhaust.$TEST_STAGE_PID.$attempt"
	attempt=$((attempt + 1))
done
rm -f "$TMP_DIR/stage-victim/sentinel"
rmdir "$TMP_DIR/stage-victim"
rm -f "$TMP_DIR/.ss-stage-probe.$TEST_STAGE_PID.0" "$TMP_DIR/stage-parent-link"
umask "$SAVED_TEST_UMASK"

# Exercise DNSMasq profile publication, validation and rollback without mktemp.
MAIN_SCRIPT="$HERE/../scripts/shadowsocks.sh"
sed -n '/^ss_publish_and_restart_dnsmasq() {/,/^}/p' "$MAIN_SCRIPT" > "$TMP_DIR/dnsmasq-publisher.sh"
[ -s "$TMP_DIR/dnsmasq-publisher.sh" ] || fail "could not extract DNSMasq publisher"
. "$TMP_DIR/dnsmasq-publisher.sh"
log() { :; }
ss_test_restart_calls=0
SS_TEST_RESTART_FAIL_FIRST=0
ss_restart_dhcpd() {
	ss_test_restart_calls=$((ss_test_restart_calls + 1))
	if [ "$SS_TEST_RESTART_FAIL_FIRST" -eq 1 ] && [ "$ss_test_restart_calls" -eq 1 ]; then return 23; fi
	return 0
}
DNSMASQ_BIN="$TMP_DIR/dnsmasq-test"
cat > "$DNSMASQ_BIN" <<'EOF_DNSMASQ_BIN'
#!/bin/sh
exit "${DNSMASQ_TEST_STATUS:-0}"
EOF_DNSMASQ_BIN
chmod 755 "$DNSMASQ_BIN"
DNSMASQ_DIR="$TMP_DIR/dnsmasq-config"
mkdir "$DNSMASQ_DIR"
CONFIG="$DNSMASQ_DIR/dnsmasq.conf"
cat > "$CONFIG" <<'EOF_PUBLISH_CONFIG'
# preserve existing comment
no-resolv
server=127.0.0.1
min-cache-ttl=60
dns-forward-max=100
EOF_PUBLISH_CONFIG
cp "$CONFIG" "$TMP_DIR/dnsmasq-original.conf"
ss_publish_and_restart_dnsmasq "$CONFIG" "$DNSMASQ_BIN" 1 || fail "DNSMasq publisher failed without mktemp"
grep -Fqx 'server=127.0.0.1#65353' "$CONFIG" || fail "DNSMasq publisher failed to install upstream"
grep -Fqx 'no-resolv' "$CONFIG" || fail "DNSMasq publisher dropped no-resolv"
grep -Fqx '# preserve existing comment' "$CONFIG" || fail "DNSMasq publisher dropped comment"
for stage_dir in "$DNSMASQ_DIR"/.shadowsocks-dnsmasq-publish.*; do
	[ ! -e "$stage_dir" ] && [ ! -L "$stage_dir" ] || fail "successful DNSMasq publication leaked a stage"
done

cp "$TMP_DIR/dnsmasq-original.conf" "$CONFIG"
cp "$CONFIG" "$TMP_DIR/dnsmasq-rollback.expected"
SS_TEST_RESTART_FAIL_FIRST=1
ss_test_restart_calls=0
if ss_publish_and_restart_dnsmasq "$CONFIG" "$DNSMASQ_BIN" 1; then fail "publisher hid injected restart failure"; else dnsmasq_publish_status=$?; fi
[ "$dnsmasq_publish_status" -eq 23 ] || fail "publisher lost initial restart status"
cmp -s "$CONFIG" "$TMP_DIR/dnsmasq-rollback.expected" || fail "restart failure did not restore last-good config"
[ "$ss_test_restart_calls" -eq 2 ] || fail "rollback did not retry restart"
for stage_dir in "$DNSMASQ_DIR"/.shadowsocks-dnsmasq-publish.*; do
	[ ! -e "$stage_dir" ] && [ ! -L "$stage_dir" ] || fail "rollback leaked a stage"
done

SS_TEST_RESTART_FAIL_FIRST=0
DNSMASQ_TEST_STATUS=31
export DNSMASQ_TEST_STATUS
if ss_publish_and_restart_dnsmasq "$CONFIG" "$DNSMASQ_BIN" 1; then fail "publisher accepted invalid staged config"; fi
cmp -s "$CONFIG" "$TMP_DIR/dnsmasq-rollback.expected" || fail "validation failure changed live config"
for stage_dir in "$DNSMASQ_DIR"/.shadowsocks-dnsmasq-publish.* "$TMP_DIR"/.shadowsocks-dnsmasq-edit.*; do
	[ ! -e "$stage_dir" ] && [ ! -L "$stage_dir" ] || fail "DNSMasq operation leaked a private stage"
done

echo "DNSMasq exact directive cleanup regression: PASS"
