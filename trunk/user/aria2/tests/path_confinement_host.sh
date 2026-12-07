#!/bin/sh
set -eu

ARIA2C=${1:?usage: path_confinement_host.sh /path/to/aria2c}
[ -x "$ARIA2C" ] || {
    echo "Aria2 path confinement regression: FAIL: aria2c is not executable" >&2
    exit 1
}

TMP_DIR=$(mktemp -d "${TMPDIR:-/tmp}/aria2-path-confinement.XXXXXX")
SERVER_PID=
cleanup()
{
    if [ -n "$SERVER_PID" ]; then
        kill "$SERVER_PID" >/dev/null 2>&1 || true
        wait "$SERVER_PID" 2>/dev/null || true
    fi
    rm -rf "$TMP_DIR"
}
trap cleanup 0
trap 'exit 1' HUP INT TERM

fail()
{
    echo "Aria2 path confinement regression: FAIL: $*" >&2
    exit 1
}

mkdir -p "$TMP_DIR/configured-root" "$TMP_DIR/output"
exec 9<"$TMP_DIR/output"
PINNED_DIR=/proc/self/fd/9/.
printf '%s\n' 'descriptor-pinned output regression' > "$TMP_DIR/source.bin"
printf 'dir=%s\n' "$TMP_DIR/configured-root" > "$TMP_DIR/aria2.conf"

# Avoid relying on Aria2 builds that disable the optional file:// protocol.
python3 -u - "$TMP_DIR" "$TMP_DIR/server.port" >"$TMP_DIR/server.log" 2>&1 <<'PY' &
import http.server
import os
import sys

root, port_file = sys.argv[1:]
os.chdir(root)

class QuietHandler(http.server.SimpleHTTPRequestHandler):
    def log_message(self, fmt, *args):
        pass

server = http.server.HTTPServer(("127.0.0.1", 0), QuietHandler)
with open(port_file, "w", encoding="ascii") as output:
    output.write(str(server.server_address[1]))
server.serve_forever()
PY
SERVER_PID=$!
attempt=0
while [ ! -s "$TMP_DIR/server.port" ]; do
    if ! kill -0 "$SERVER_PID" 2>/dev/null; then
        cat "$TMP_DIR/server.log" >&2
        fail "local HTTP fixture exited before becoming ready"
    fi
    attempt=$((attempt + 1))
    [ "$attempt" -lt 50 ] || fail "local HTTP fixture did not become ready"
    sleep 0.1
done
PORT=$(cat "$TMP_DIR/server.port")
case "$PORT" in ''|*[!0-9]*) fail "local HTTP fixture returned an invalid port" ;; esac
SOURCE_URI="http://127.0.0.1:$PORT/source.bin"

# The CLI --dir must override the config-file directory and retain valid
# nested relative output names under the pinned service download root.
if ! "$ARIA2C" --conf-path="$TMP_DIR/aria2.conf" --dir="$PINNED_DIR" \
    --out=nested/result.bin --allow-overwrite=true \
    "$SOURCE_URI" >"$TMP_DIR/safe.log" 2>&1; then
    cat "$TMP_DIR/safe.log" >&2
    fail "aria2 rejected a safe nested --out path"
fi
cmp "$TMP_DIR/source.bin" "$TMP_DIR/output/nested/result.bin" ||
    fail "safe nested --out did not write beneath the CLI --dir"

expect_rejected()
{
    option=$1
    expected=$2
    if "$ARIA2C" --conf-path="$TMP_DIR/aria2.conf" --dir="$PINNED_DIR" \
        "$option" "$SOURCE_URI" >"$TMP_DIR/rejected.log" 2>&1; then
        fail "aria2 accepted unsafe path option: $option"
    fi
    grep -F -- "$expected" "$TMP_DIR/rejected.log" >/dev/null || {
        cat "$TMP_DIR/rejected.log" >&2
        fail "aria2 rejected $option for an unexpected reason"
    }
}

expect_rejected '--out=../escape.bin' \
    'The path for --out must stay inside --dir.'
expect_rejected '--out=/tmp/escape.bin' \
    'The path for --out must stay inside --dir.'
expect_rejected '--index-out=1=../escape.bin' \
    'The path for --index-out must stay inside --dir.'

# A pre-existing output leaf symlink must not redirect overwrite-mode writes.
printf '%s\n' 'outside sentinel' > "$TMP_DIR/sentinel.bin"
ln -s "$TMP_DIR/sentinel.bin" "$TMP_DIR/output/nested/linked.bin"
if "$ARIA2C" --conf-path="$TMP_DIR/aria2.conf" --dir="$PINNED_DIR" \
    --out=nested/linked.bin --allow-overwrite=true \
    "$SOURCE_URI" >"$TMP_DIR/symlink.log" 2>&1; then
    fail "aria2 followed a symlink at the output leaf"
fi
[ "$(cat "$TMP_DIR/sentinel.bin")" = "outside sentinel" ] ||
    fail "output symlink modified its external target"
[ -L "$TMP_DIR/output/nested/linked.bin" ] ||
    fail "aria2 replaced the rejected output symlink"

# Reject an intermediate symlink pointing outside the pinned Downloads root.
mkdir -p "$TMP_DIR/external"
ln -s "$TMP_DIR/external" "$TMP_DIR/output/nested/escape"
if "$ARIA2C" --conf-path="$TMP_DIR/aria2.conf" --dir="$PINNED_DIR" \
    --out=nested/escape/escaped.bin --allow-overwrite=true \
    "$SOURCE_URI" >"$TMP_DIR/parent-symlink.log" 2>&1; then
    fail "aria2 followed a symlink in an output parent directory"
fi
[ ! -e "$TMP_DIR/external/escaped.bin" ] ||
    fail "parent-directory symlink redirected output outside the pinned root"
[ -L "$TMP_DIR/output/nested/escape" ] ||
    fail "aria2 replaced the rejected parent-directory symlink"

echo "Aria2 path confinement, parent traversal and no-follow: PASS"
