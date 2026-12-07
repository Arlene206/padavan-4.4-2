#!/bin/sh
set -eu

ARIA2C=${1:?usage: path_confinement_host.sh /path/to/aria2c}
[ -x "$ARIA2C" ] || {
    echo "Aria2 path confinement regression: FAIL: aria2c is not executable" >&2
    exit 1
}

TMP_DIR=$(mktemp -d "${TMPDIR:-/tmp}/aria2-path-confinement.XXXXXX")
trap 'rm -rf "$TMP_DIR"' 0
trap 'exit 1' HUP INT TERM

fail()
{
    echo "Aria2 path confinement regression: FAIL: $*" >&2
    exit 1
}

mkdir -p "$TMP_DIR/configured-root" "$TMP_DIR/output/nested"
printf '%s\n' 'descriptor-pinned output regression' > "$TMP_DIR/source.bin"
printf 'dir=%s\n' "$TMP_DIR/configured-root" > "$TMP_DIR/aria2.conf"

# The CLI --dir must override the config-file directory and retain valid
# nested relative output names under the pinned service download root.
if ! "$ARIA2C" --conf-path="$TMP_DIR/aria2.conf" --dir="$TMP_DIR/output" \
    --out=nested/result.bin --allow-overwrite=true \
    "file://$TMP_DIR/source.bin" >"$TMP_DIR/safe.log" 2>&1; then
    cat "$TMP_DIR/safe.log" >&2
    fail "aria2 rejected a safe nested --out path"
fi
cmp "$TMP_DIR/source.bin" "$TMP_DIR/output/nested/result.bin" ||
    fail "safe nested --out did not write beneath the CLI --dir"

expect_rejected()
{
    option=$1
    expected=$2
    if "$ARIA2C" --conf-path="$TMP_DIR/aria2.conf" --dir="$TMP_DIR/output" \
        "$option" "file://$TMP_DIR/source.bin" >"$TMP_DIR/rejected.log" 2>&1; then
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
if "$ARIA2C" --conf-path="$TMP_DIR/aria2.conf" --dir="$TMP_DIR/output" \
    --out=nested/linked.bin --allow-overwrite=true \
    "file://$TMP_DIR/source.bin" >"$TMP_DIR/symlink.log" 2>&1; then
    fail "aria2 followed a symlink at the output leaf"
fi
[ "$(cat "$TMP_DIR/sentinel.bin")" = "outside sentinel" ] ||
    fail "output symlink modified its external target"
[ -L "$TMP_DIR/output/nested/linked.bin" ] ||
    fail "aria2 replaced the rejected output symlink"

echo "Aria2 path confinement and output-leaf no-follow: PASS"
