#!/usr/bin/env python3
"""Check generated QMI response parsing cannot overrun its fixed arena."""
from pathlib import Path
import re

root = Path("trunk/user/uqmi")
message_c = (root / "qmi-message.c").read_text()
message_h = (root / "qmi-message.h").read_text()
generator = (root / "data/gen-code.pl").read_text()
policy = (root / "uqmi-response-arena-policy.h").read_text()
test = (root / "tests/qmi_response_arena_policy.c").read_text()
dev = (root / "dev.c").read_text()
command_files = (
    root / "commands.c", root / "commands-dms.c", root / "commands-nas.c",
    root / "commands-wds.c", root / "commands-wms.c",
)
commands = [path.read_text() for path in command_files]
workflow = Path(".github/workflows/usb-modem-identity-stability.yml").read_text()

def require(condition, message):
    if not condition:
        raise AssertionError(message)

require('#include "uqmi-response-arena-policy.h"' in message_c,
        "QMI arena allocator must include its checked policy")
require("uqmi_qmi_response_arena_reserve(sizeof(buf), buf_ofs, len" in message_c,
        "single arena allocations must use subtraction-based bounds")
require("uqmi_qmi_response_arena_reserve_array(sizeof(buf), buf_ofs" in message_c,
        "array allocations must check count multiplication")
require("void *__qmi_alloc_response(size_t len)" in message_c and
        "void *__qmi_alloc_array_response(size_t count, size_t element_size)" in message_c,
        "checked response allocation functions are missing")
require("__qmi_alloc_response((size_t)len + 1)" in message_c and
        "if (len == (unsigned int)-1)" in message_c,
        "response string copies must reserve the trailing NUL safely")
require("void *__qmi_alloc_response(size_t len);" in message_h and
        "void *__qmi_alloc_array_response(size_t count, size_t element_size);" in message_h,
        "checked response allocation declarations are missing")

parse_generator = generator.split("my %tlv_set", 1)[0]
require("__qmi_alloc_array_response($iterator, sizeof($var\\[0]))" in parse_generator,
        "generated variable arrays must use checked allocation")
require("if (!$var)" in parse_generator and "goto error_alloc;" in parse_generator,
        "generated allocations must fail closed")
require("__qmi_copy_string(get_next($iterator), $iterator)" in parse_generator,
        "generated strings must use the checked response copier")
require("while (tlv_len) {" in parse_generator and
        "if (!tlv)\n\t\t\tgoto error_len;" in parse_generator,
        "generated parsers must reject incomplete trailing TLV headers")
require(parse_generator.count("unsigned int ofs = 0;") == 1 and
        "unsigned int cur_tlv_len;\n\t\tunsigned int ofs = 0;" in parse_generator,
        "generated TLV iterator must declare its offsets exactly once before parsing")
require("error_alloc:" in parse_generator and "if (tlv)" in parse_generator and
        "Invalid or incomplete TLV header in message" in parse_generator,
        "generated parser error handling must cover allocation and truncated headers")

status_start = message_c.index("int qmi_check_message_status(")
status_end = message_c.index("\nvoid *qmi_msg_get_tlv_buf", status_start)
status_parser = message_c[status_start:status_end]
require("while (len != 0)" in status_parser and "if (!tlv)" in status_parser and
        "have_status" in status_parser,
        "QMI result scanner must validate the complete TLV stream")

parse_call = re.compile(r"qmi_parse_[A-Za-z0-9_]+\s*\(\s*msg\s*,\s*&res\s*\)")
parse_guard = re.compile(
    r"if\s*\(\s*qmi_parse_[A-Za-z0-9_]+\s*\(\s*msg\s*,\s*&res\s*\)\s*!=\s*0\s*\)"
    r"\s*\{\s*req->ret\s*=\s*QMI_ERROR_INVALID_DATA;\s*return;\s*\}",
    re.S,
)
calls = sum(len(parse_call.findall(text)) for text in commands)
guards = sum(len(parse_guard.findall(text)) for text in commands)
require(calls == 10 and guards == calls,
        f"all ten CLI parser calls must check return values (calls={calls}, guards={guards})")
require(re.search(
    r"if\s*\(\s*qmi_parse_ctl_allocate_cid_response\(msg,\s*&res\)\s*!=\s*0\s*\)"
    r"\s*\{\s*req->ret\s*=\s*QMI_ERROR_INVALID_DATA;\s*creq->cid\s*=\s*-1;\s*return;\s*\}",
    dev, re.S),
    "CTL client-ID response parser must fail closed")

for case in (
    "test_exact_capacity_and_zero_length_reservations",
    "test_byte_reservation_rejects_overflow_and_bad_state",
    "test_string_reservation_includes_terminating_nul",
    "test_array_reservation_checks_multiplication_before_advancing",
):
    require(case in test, f"missing response-arena regression: {case}")
require("uqmi_qmi_response_arena_reserve_array" in policy,
        "array reservation helper missing")

for path in (
    "trunk/user/uqmi/qmi-message.c", "trunk/user/uqmi/qmi-message.h",
    "trunk/user/uqmi/data/gen-code.pl", "trunk/user/uqmi/commands-dms.c",
    "trunk/user/uqmi/uqmi-response-arena-policy.h",
    "trunk/user/uqmi/tests/qmi_response_arena_policy.c",
    "scripts/check_uqmi_response_parser_bounds.py",
):
    require(f'"{path}"' in workflow, f"workflow path filter missing {path}")
require("check_uqmi_response_parser_bounds.py" in workflow,
        "response parser checker is not called by CI")
print("uqmi generated-response arena and callback bounds contract: PASS")
