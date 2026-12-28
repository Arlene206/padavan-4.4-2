#!/usr/bin/env python3
"""Verify both wireless restart callers preserve preflight generator errors."""

from pathlib import Path
import re

SOURCE = (Path(__file__).resolve().parents[1] /
          "trunk/user/rc/src/net_wifi.c").read_text()


def function_body(signature):
    start = SOURCE.index(signature)
    opening = SOURCE.index("{", start)
    depth = 0
    quote = None
    escaped = False
    line_comment = False
    block_comment = False
    index = opening
    while index < len(SOURCE):
        char = SOURCE[index]
        next_char = SOURCE[index + 1] if index + 1 < len(SOURCE) else ""
        if line_comment:
            if char == "\n":
                line_comment = False
        elif block_comment:
            if char == "*" and next_char == "/":
                block_comment = False
                index += 1
        elif quote:
            if escaped:
                escaped = False
            elif char == "\\":
                escaped = True
            elif char == quote:
                quote = None
        elif char == "/" and next_char == "/":
            line_comment = True
            index += 1
        elif char == "/" and next_char == "*":
            block_comment = True
            index += 1
        elif char in ('"', "'"):
            quote = char
        elif char == "{":
            depth += 1
        elif char == "}":
            depth -= 1
            if depth == 0:
                return SOURCE[opening + 1:index]
        index += 1
    raise AssertionError(f"unterminated function: {signature}")


def compound_body_after(source, token):
    start = source.index(token)
    opening = source.index("{", start)
    depth = 0
    for index in range(opening, len(source)):
        if source[index] == "{":
            depth += 1
        elif source[index] == "}":
            depth -= 1
            if depth == 0:
                return source[opening + 1:index]
    raise AssertionError(f"unterminated compound statement: {token}")


for signature, generator, band, first_stop in (
    (
        "restart_wifi_wl(int radio_on, int need_reload_conf)",
        "gen_ralink_config_5g",
        "5GHz",
        "stop_wifi_all_wl()",
    ),
    (
        "restart_wifi_rt(int radio_on, int need_reload_conf)",
        "gen_ralink_config_2g",
        "2.4GHz",
        "stop_wifi_all_rt()",
    ),
):
    function = function_body(signature)
    compact = re.sub(r"\s+", "", function)
    call = (
        "preflight_status=wireless_restart_preflight("
        f"need_reload_conf,{generator})"
    )
    gate = "if(preflight_status<0)"
    assert compact.count(call) == 1, signature
    assert compact.count(gate) == 1, signature

    call_pos = compact.index(call)
    gate_pos = compact.index(gate, call_pos)
    failure = compound_body_after(compact, gate)
    assert "returnpreflight_status;" in failure, signature
    assert "return-1;" not in failure, signature
    assert f"failedtogenerate{band}configuration(status=%d)" in compact, signature

    return_pos = compact.index("returnpreflight_status;", gate_pos)
    stop_pos = compact.index(first_stop, return_pos)
    marker_pos = compact.index("wireless_restart_publish_marker(", stop_pos)
    assert call_pos < gate_pos < return_pos < stop_pos < marker_pos, signature

print("Wireless restart preflight preserves the generator's first error: PASS")
