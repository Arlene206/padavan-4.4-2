#!/usr/bin/env python3
"""Ensure rtdot1x uses the tested ASCII-only interface suffix policy."""

from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
SOURCE = (ROOT / "trunk/user/802.1x/src/rtdot1x.c").read_text()
POLICY = (ROOT / "trunk/user/802.1x/src/auth_prefix_name_policy.h").read_text()
TEST = (ROOT / "trunk/user/802.1x/src/tests/auth_prefix_name_policy.c").read_text()

assert '#include "auth_prefix_name_policy.h"' in SOURCE
assert (
    "auth_prefix_last_byte_is_ascii_digit("
    "(unsigned char)prefix_name[c-1])"
) in SOURCE
assert "isdigit(" not in SOURCE
assert "value >= '0' && value <= '9'" in POLICY
assert "test_ascii_decimal_suffix_range" in TEST
assert "test_negative_and_non_ascii_values_are_not_digits" in TEST
assert "test_ascii_decimal_suffix_range();" in TEST
assert "test_negative_and_non_ascii_values_are_not_digits();" in TEST

print("Ralink 802.1X interface prefix digit contract: PASS")
