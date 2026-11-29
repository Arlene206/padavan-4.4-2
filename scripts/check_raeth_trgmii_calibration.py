#!/usr/bin/env python3
"""Guard both MTK TRGMII training loops against non-converging hardware."""

from pathlib import Path

ROOT = Path("trunk/linux-4.4.x/drivers/net/ethernet/raeth")
source = (ROOT / "ra_switch.c").read_text(encoding="utf-8")
policy = (ROOT / "raeth_trgmii_calibration_policy.h").read_text(encoding="utf-8")
test = (ROOT / "tests/raeth_trgmii_calibration_policy.c").read_text(encoding="utf-8")
workflow = Path(".github/workflows/raeth-trgmii-calibration.yml").read_text(
    encoding="utf-8"
)


def function_body(text, signature):
    start = text.index(signature)
    brace = text.index("{", start)
    depth = 0
    for pos in range(brace, len(text)):
        if text[pos] == "{":
            depth += 1
        elif text[pos] == "}":
            depth -= 1
            if depth == 0:
                return text[brace + 1:pos]
    raise AssertionError("unterminated function: " + signature)


def loop_body(text, condition):
    start = text.index(condition)
    brace = text.index("{", start)
    depth = 0
    for pos in range(brace, len(text)):
        if text[pos] == "{":
            depth += 1
        elif text[pos] == "}":
            depth -= 1
            if depth == 0:
                return text[brace + 1:pos]
    raise AssertionError("unterminated loop: " + condition)


for signature, condition, first_io in (
    (
        "static int trgmii_calibration_7623(void)",
        "while (err_total_flag == 0 && read_data != 0x68)",
        "reg_bit_zero(TRGMII_7623_RD_0",
    ),
    (
        "static int trgmii_calibration_7530(void)",
        "while (err_total_flag == 0 && (read_data != 0x68))",
        "ra_switch_mdio_read(NULL, 0x1F, TRGMII_7530_RD_0",
    ),
):
    body = function_body(source, signature)
    assert "unsigned int calibration_attempts = 0;" in body
    assert body.index("unsigned int calibration_attempts = 0;") < body.index(condition)
    outer = loop_body(body, condition)
    guard = outer.index("raeth_trgmii_calibration_attempt_begin(&calibration_attempts)")
    timeout = outer.index("status = -ETIMEDOUT;", guard)
    error_exit = outer.index("goto mdio_error;", timeout)
    operation = outer.index(first_io)
    assert guard < timeout < error_exit < operation
    assert "TRGMII calibration did not converge after %u attempts" in body
    assert "if (status == -ETIMEDOUT)" in body

assert '#include "raeth_trgmii_calibration_policy.h"' in source
assert "RAETH_TRGMII_CALIBRATION_MAX_ATTEMPTS 32U" in policy
assert "*attempts >= RAETH_TRGMII_CALIBRATION_MAX_ATTEMPTS" in policy
assert "++*attempts;" in policy
for token in (
    "test_full_calibration_budget();",
    "test_exhaustion_is_stable();",
    "test_null_counter_fails_closed();",
    "test_one_attempt_from_partial_budget();",
    "RAETH TRGMII bounded calibration policy: PASS",
):
    assert token in test, token

for path in (
    "trunk/linux-4.4.x/drivers/net/ethernet/raeth/ra_switch.c",
    "trunk/linux-4.4.x/drivers/net/ethernet/raeth/raeth_trgmii_calibration_policy.h",
    "trunk/linux-4.4.x/drivers/net/ethernet/raeth/tests/raeth_trgmii_calibration_policy.c",
    "scripts/check_raeth_trgmii_calibration.py",
    ".github/workflows/raeth-trgmii-calibration.yml",
):
    assert workflow.count('"' + path + '"') >= 2, ("missing push/PR path", path)

print("RAETH TRGMII bounded calibration source contract: PASS")
