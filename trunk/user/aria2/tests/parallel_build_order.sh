#!/bin/sh
set -eu

TEST_DIR=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
MAKEFILE="$TEST_DIR/../Makefile"

fail() {
  echo "Aria2 parallel-build order regression: FAIL: $*" >&2
  exit 1
}

assert_rule() {
  rule_target=$1
  expected_prerequisites=$2
  actual_prerequisites=$(awk -v target="$rule_target" '
    $0 ~ ("^" target ":[[:space:]]*") {
      sub("^[^:]*:[[:space:]]*", "")
      print
      found = 1
      exit
    }
    END { if (!found) exit 1 }
  ' "$MAKEFILE") || fail "missing $rule_target target"
  [ "$actual_prerequisites" = "$expected_prerequisites" ] ||
    fail "$rule_target prerequisites are \"$actual_prerequisites\", expected \"$expected_prerequisites\""
}

# The firmware build exports the GNU make jobserver into recursive package
# builds. Keep download, extraction/patching and configure checks in one
# dependency chain so -j cannot race these destructive setup steps.
assert_rule all "config_test"
assert_rule extract_test "download_test"
assert_rule config_test "extract_test"

grep -Eq '^\.PHONY:.*(^|[[:space:]])all([[:space:]]|$)' "$MAKEFILE" ||
  fail "all/setup targets must be phony"
grep -Eq '^\.PHONY:.*(^|[[:space:]])download_test([[:space:]]|$)' "$MAKEFILE" ||
  fail "download_test must be phony"
grep -Eq '^\.PHONY:.*(^|[[:space:]])extract_test([[:space:]]|$)' "$MAKEFILE" ||
  fail "extract_test must be phony"
grep -Eq '^\.PHONY:.*(^|[[:space:]])config_test([[:space:]]|$)' "$MAKEFILE" ||
  fail "config_test must be phony"


# Run the real extract_test target against fake tools. A failed required
# documentation patch must not be hidden by a later successful storage patch.
# A retry after interrupted extraction must also repair an existing source
# directory instead of assuming the documentation patch was applied.
MAKE_BIN=$(command -v make) || fail "make is unavailable"
TEST_TMP=$(mktemp -d) || fail "cannot create temporary build fixture"
(
  set -eu
  trap 'rm -rf "$TEST_TMP"' 0 HUP INT TERM
  mkdir -p "$TEST_TMP/package" "$TEST_TMP/bin"
  cp "$MAKEFILE" "$TEST_TMP/package/Makefile"
  : > "$TEST_TMP/package/aria2-regression.tar.xz"
  : > "$TEST_TMP/disable-doc-test.patch"
  : > "$TEST_TMP/storage-path-confinement.patch"
  PATCH_LOG="$TEST_TMP/patch.log"
  export PATCH_LOG

  cat > "$TEST_TMP/bin/tar" <<'EOF'
#!/bin/sh
set -eu
[ "$1" = "xf" ] || exit 2
mkdir -p aria2-regression
EOF
  cat > "$TEST_TMP/bin/patch" <<'EOF'
#!/bin/sh
set -eu
printf '%s\n' "$*" >> "$PATCH_LOG"
reverse=0
for arg do
  [ "$arg" = "--reverse" ] && reverse=1
done
for arg do
  case "$arg" in
    *disable-doc-test.patch)
      if [ "$reverse" -eq 1 ]; then
        [ "$FAKE_DISABLE_PATCH" = "already" ] && exit 0
        exit 1
      fi
      case "$FAKE_DISABLE_PATCH" in
        fail) exit 23 ;;
        success) exit 0 ;;
        already) exit 1 ;;
        *) exit 2 ;;
      esac
      ;;
    *storage-path-confinement.patch) exit 0 ;;
  esac
done
exit 2
EOF
  chmod +x "$TEST_TMP/bin/tar" "$TEST_TMP/bin/patch"

  if (cd "$TEST_TMP/package" &&
      PATH="$TEST_TMP/bin:$PATH" FAKE_DISABLE_PATCH=fail \
        "$MAKE_BIN" --no-print-directory -f Makefile extract_test SRC_NAME=aria2-regression); then
    fail "extract_test masked a failed disable-doc-test.patch because the later storage patch succeeded"
  fi

  # The first run extracted the directory before the required patch failed.
  # The retry must apply the still-missing patch despite that directory existing.
  : > "$PATCH_LOG"
  (cd "$TEST_TMP/package" &&
    PATH="$TEST_TMP/bin:$PATH" FAKE_DISABLE_PATCH=success \
      "$MAKE_BIN" --no-print-directory -f Makefile extract_test SRC_NAME=aria2-regression) ||
    fail "extract_test did not repair the interrupted source tree"
  grep -F "../disable-doc-test.patch" "$PATCH_LOG" >/dev/null ||
    fail "extract_test skipped disable-doc-test.patch for an existing source tree"

  # A fully applied patch is accepted only when its reverse dry-run confirms it.
  : > "$PATCH_LOG"
  (cd "$TEST_TMP/package" &&
    PATH="$TEST_TMP/bin:$PATH" FAKE_DISABLE_PATCH=already \
      "$MAKE_BIN" --no-print-directory -f Makefile extract_test SRC_NAME=aria2-regression) ||
    fail "extract_test rejected an already-applied documentation patch"
  grep -F -- "--reverse --dry-run" "$PATCH_LOG" >/dev/null ||
    fail "extract_test did not verify an already-applied documentation patch"
)
echo "Aria2 extract_test propagates patch failures and repairs interrupted extraction: PASS"

echo "Aria2 download, extraction and configure prerequisites are serialized under parallel make: PASS"
# Regression: extraction must have an explicit dependency on the completed download.
aria2_makefile="$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)/Makefile"
awk '
  /^extract_test:/ {
    found = 1
    if ($0 !~ /(^|[[:space:]])download_test([[:space:]]|$)/)
      exit 1
  }
  END { if (!found) exit 1 }
' "$aria2_makefile"
