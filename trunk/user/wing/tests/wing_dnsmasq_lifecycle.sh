#!/bin/sh
set -eu
SCRIPT_DIR=$(CDPATH= cd "$(dirname "$0")" && pwd)
ROOT=$(CDPATH= cd "$SCRIPT_DIR/../../../../" && pwd)
SOURCE="$ROOT/trunk/user/wing/wing"
TEST_DIR=$(mktemp -d "${TMPDIR:-/tmp}/wing-dnsmasq-lifecycle.XXXXXX")
trap 'rm -rf "$TEST_DIR"' 0 1 2 15
sed -n '/^wing_restart_dnsmasq_config()$/,/^}/p' "$SOURCE" > "$TEST_DIR/restart-function.sh"
[ -s "$TEST_DIR/restart-function.sh" ] || {
	echo "could not extract Wing DNSMasq restart wrapper" >&2
	exit 1
}
cat > "$TEST_DIR/restart_dhcpd" <<'EOF'
#!/bin/sh
printf '%s\n' called >> "$WING_TEST_LOG"
exit "${WING_TEST_STATUS:-0}"
EOF
chmod 700 "$TEST_DIR/restart_dhcpd"
WING_TEST_LOG="$TEST_DIR/calls.log"
_WING_RESTART_DHCPD="$TEST_DIR/restart_dhcpd"
WING_TEST_STATUS=0
export WING_TEST_LOG WING_TEST_STATUS
. "$TEST_DIR/restart-function.sh"
wing_restart_dnsmasq_config
[ "$(wc -l < "$WING_TEST_LOG")" -eq 1 ] || {
	echo "successful DNSMasq restart request was not delivered exactly once" >&2
	exit 1
}
WING_TEST_STATUS=37
export WING_TEST_STATUS
if wing_restart_dnsmasq_config; then status=0; else status=$?; fi
[ "$status" -eq 37 ] || {
	echo "DNSMasq restart failure status was not propagated (got $status)" >&2
	exit 1
}
[ "$(wc -l < "$WING_TEST_LOG")" -eq 2 ] || {
	echo "failed DNSMasq restart request was not delivered exactly once" >&2
	exit 1
}
printf '%s\n' "Wing managed DNSMasq restart status propagation: PASS"
