#!/bin/sh
set -eu
TEST_DIR=$(CDPATH= cd -- "$(dirname "$0")" && pwd)
MODULE="$TEST_DIR/../ss/dlink_download.lua"
DLINK="$TEST_DIR/../ss/dlink.lua"
MAKEFILE="$TEST_DIR/../Makefile"
UPDATER="$TEST_DIR/../scripts/update_dlink.sh"
TMP_DIR=$(mktemp -d "${TMPDIR:-/tmp}/dlink-download.XXXXXX")
DLINK_LF="$TMP_DIR/dlink.lua"
tr -d '\r' < "$DLINK" > "$DLINK_LF"
trap 'rm -rf "$TMP_DIR"' EXIT HUP INT TERM
MOCK_BIN="$TMP_DIR/bin"
mkdir -p "$MOCK_BIN"
export DLINK_CURL_ARGS="$TMP_DIR/curl.args"
export DLINK_MARKER="$TMP_DIR/command-injection"
: > "$DLINK_CURL_ARGS"
cat > "$MOCK_BIN/curl" <<'CURL_STUB'
#!/bin/sh
printf '%s\n' "$@" > "$DLINK_CURL_ARGS"
if [ "${DLINK_CURL_FAIL:-0}" -ne 0 ]; then exit "$DLINK_CURL_FAIL"; fi
printf 'subscription fixture\n'
CURL_STUB
chmod 755 "$MOCK_BIN/curl"
PATH="$MOCK_BIN:$PATH"
export PATH
fail() { echo "DLink download regression: FAIL: $*" >&2; exit 1; }
grep -Fqx 'local dlink_download = dofile("/etc_ro/ss/dlink_download.lua")' "$DLINK_LF" || fail "helper not loaded"
grep -Fq 'local raw, fetch_ok = dlink_download.fetch(url)' "$DLINK_LF" || fail "parser bypasses helper"
grep -Fq 'fetch_failed = true' "$DLINK_LF" || fail "fetch failure is not tracked"
grep -Fq 'dlink_download.shell_quote(message)' "$DLINK_LF" || fail "logger value is not quoted"
grep -Fq 'dlink_download.shell_quote("ssconf_basic_json_" .. ssrindex .. "=" .. cjson.encode(vv))' "$DLINK_LF" || fail "DBus set is not quoted"
grep -Fq 'dlink_download.shell_quote("ssconf_basic_json_" .. line)' "$DLINK_LF" || fail "DBus key is not quoted"
grep -Fq 'io.popen("dbus remove " .. dlink_download.shell_quote("ssconf_basic_json_" .. line))' "$DLINK_LF" || fail "DBus removal key is incorrect"
if grep -Fq 'curl -s --connect-timeout 15 --retry 5' "$DLINK_LF"; then fail "unsafe curl interpolation remains"; fi
grep -Fq '$(ROMFSINST) $(THISDIR)/ss/ /etc_ro/ss/' "$MAKEFILE" || fail "new Lua module is not installed"
grep -Fq 'lua /etc_ro/ss/dlink.lua' "$UPDATER" || fail "updater no longer launches parser"
failure_gate=$(grep -n '^[[:space:]]*if fetch_failed then$' "$DLINK_LF" | head -n 1 | cut -d: -f1)
diff_start=$(grep -n '^[[:space:]]*-- diff$' "$DLINK_LF" | head -n 1 | cut -d: -f1)
[ -n "$failure_gate" ] && [ -n "$diff_start" ] || fail "failure gate/diff boundary missing"
[ "$failure_gate" -lt "$diff_start" ] || fail "failed fetch can enter destructive diff"
LUA_BIN=${LUA_BIN:-lua5.1}
command -v "$LUA_BIN" >/dev/null 2>&1 || fail "Lua 5.1 required"
sh -n "$0"
"$LUA_BIN" "$TEST_DIR/dlink_download.lua" "$MODULE" success
[ ! -e "$DLINK_MARKER" ] || fail "URL executed a command"
: > "$DLINK_CURL_ARGS"
DLINK_CURL_FAIL=22 "$LUA_BIN" "$TEST_DIR/dlink_download.lua" "$MODULE" failure
[ ! -e "$DLINK_MARKER" ] || fail "failure path executed a command"
echo "DLink subscription transport and argument regression: PASS"
