#!/bin/sh
set -eu
HERE=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
SCRIPT="$HERE/../smartdns.sh"
T=$(mktemp -d "${TMPDIR:-/tmp}/smartdns-launch-argv.XXXXXX")
trap 'rm -rf "$T"' 0
trap 'exit 1' HUP INT TERM
fail() { echo "SmartDNS launch argv regression: FAIL: $*" >&2; exit 1; }
pass() { echo "SmartDNS launch argv regression: PASS: $*"; }
sed -n '/^smartdns_launch_process () {$/,/^}/p' "$SCRIPT" > "$T/launch.sh"
[ -s "$T/launch.sh" ] || fail "launch helper extraction failed"
. "$T/launch.sh"
smartdns_Bin="$T/mock-smartdns"
smartdns_Conf="$T/smartdns.conf"
: > "$smartdns_Conf"
cat > "$smartdns_Bin" <<'MOCK'
#!/bin/sh
: > "$SMARTDNS_ARGS_LOG"
for arg do
    printf '<%s>\n' "$arg" >> "$SMARTDNS_ARGS_LOG"
done
MOCK
chmod 0755 "$smartdns_Bin"
run_case()
{
    sdns_coredump=$1
    expected=$2
    label=$3
    SMARTDNS_ARGS_LOG="$T/$label.args"
    export SMARTDNS_ARGS_LOG
    rm -f "$SMARTDNS_ARGS_LOG"
    smartdns_launch_process || fail "$label launch helper returned $?"
    attempts=0
    while [ ! -f "$SMARTDNS_ARGS_LOG" ] && [ "$attempts" -lt 100 ]; do
        sleep 0.01
        attempts=$((attempts + 1))
    done
    [ -f "$SMARTDNS_ARGS_LOG" ] || fail "$label mock was not launched"
    printf '%s\n' "$expected" > "$T/$label.expected"
    cmp -s "$T/$label.expected" "$SMARTDNS_ARGS_LOG" ||
        fail "$label argv did not match the exact expected token vector"
    pass "$label passes only discrete expected argv tokens"
}
run_case 0 "$(printf '<-f>\n<-c>\n<%s>' "$smartdns_Conf")" disabled
run_case 1 "$(printf '<-f>\n<-c>\n<%s>\n<-S>' "$smartdns_Conf")" coredump-enabled
run_case '' "$(printf '<-f>\n<-c>\n<%s>' "$smartdns_Conf")" empty-selector-default
sdns_coredump=2
SMARTDNS_ARGS_LOG="$T/invalid.args"
export SMARTDNS_ARGS_LOG
if smartdns_launch_process; then
    fail "invalid coredump selector was accepted"
else
    status=$?
fi
[ "$status" -eq 22 ] || fail "invalid selector returned $status instead of 22"
[ ! -e "$SMARTDNS_ARGS_LOG" ] || fail "invalid selector launched the daemon"
pass "invalid coredump selector fails closed before launch"
echo "SmartDNS launch argv regression: PASS"
