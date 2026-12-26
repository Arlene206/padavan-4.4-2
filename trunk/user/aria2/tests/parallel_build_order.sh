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

echo "Aria2 download, extraction and configure prerequisites are serialized under parallel make: PASS"
