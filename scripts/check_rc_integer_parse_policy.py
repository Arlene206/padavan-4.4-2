#!/usr/bin/env python3
from pathlib import Path
import re

SOURCE = Path("trunk/user/rc/src/rc.c").read_text()
POLICY = Path("trunk/user/rc/src/rc_integer_parse_policy.h").read_text()
TEST = Path("trunk/user/rc/src/tests/rc_integer_parse_policy.c").read_text()
WORKFLOW = Path(".github/workflows/nvram-transaction-boundary.yml").read_text()


def body(source, signature):
    start = source.index(signature)
    opening = source.index("{", start)
    depth = 0
    for position in range(opening, len(source)):
        if source[position] == "{":
            depth += 1
        elif source[position] == "}":
            depth -= 1
            if depth == 0:
                return source[opening + 1:position]
    raise AssertionError("unterminated function: " + signature)


assert '#include "rc_integer_parse_policy.h"' in SOURCE
assert not re.search(r"\batoi\s*\(", SOURCE), "unchecked atoi remains in rc.c"

migration = body(SOURCE, "nvram_migrate_legacy_setting(")
migration_compact = re.sub(r"\s+", "", migration)
assert "rc_atoi_checked(source_value,&parsed_source)" in migration_compact
assert migration_compact.index("rc_atoi_checked(") < migration_compact.index(
    "rc_nvram_legacy_publish_and_unset("
), "range validation must precede deletion of the original NVRAM key"

front_leds = body(SOURCE, "nvram_migrate_legacy_front_leds(")
front_compact = re.sub(r"\s+", "", front_leds)
assert "rc_atoi_checked(source_value,&front_leds)" in front_compact
assert front_compact.index("rc_atoi_checked(") < front_compact.index(
    "rc_nvram_legacy_publish_and_unset("
), "front_leds overflow must preserve the original NVRAM key"

assert SOURCE.count("rc_atoi_checked(argv[1], &power_on)") == 2
for marker in (
    "parsed = strtol(text, NULL, 10)",
    "errno == ERANGE",
    "parsed < INT_MIN",
    "parsed > INT_MAX",
    "*value = (int)parsed",
):
    assert marker in POLICY, marker

for marker in (
    "test_atoi_compatible_prefixes",
    "test_int_boundaries",
    "test_out_of_range_values_fail_without_mutation",
    "test_invalid_arguments",
    "2147483648",
    "-2147483649",
):
    assert marker in TEST, marker

assert "Compile RC checked integer parsing regression" in WORKFLOW
assert "scripts/check_rc_integer_parse_policy.py" in WORKFLOW
print("RC NVRAM and CLI checked integer source contract: PASS")
