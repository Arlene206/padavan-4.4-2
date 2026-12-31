#!/usr/bin/env python3
"""Ensure WSD responses do not reflect raw request MessageID markup."""

from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
SOURCE = (ROOT / "trunk/user/wsdd2/src/wsd.c").read_text()
BOOT_INFO_POLICY = (ROOT / "trunk/user/wsdd2/src/wsd_boot_info_policy.h").read_text()
BOOT_INFO_TEST = (ROOT / "trunk/user/wsdd2/src/tests/wsd_boot_info_policy_test.c").read_text()
CLI_SOURCE = (ROOT / "trunk/user/wsdd2/src/wsdd2.c").read_text()
POLICY = (ROOT / "trunk/user/wsdd2/src/wsd_xml_text_policy.h").read_text()
REQUEST_POLICY = (ROOT / "trunk/user/wsdd2/src/wsd_xml_request_policy.h").read_text()
REQUEST_TEST = (ROOT / "trunk/user/wsdd2/src/tests/wsd_xml_request_policy_test.c").read_text()
WORKFLOW = (ROOT / ".github/workflows/wsdd2-xml-reflection-regression.yml").read_text()
DATAGRAM_POLICY = (ROOT / "trunk/user/wsdd2/src/wsd_datagram_receive_policy.h").read_text()
DATAGRAM_TEST = (ROOT / "trunk/user/wsdd2/src/tests/wsd_datagram_receive_policy_test.c").read_text()
RUNNER = (ROOT / "scripts/test_wsdd2_xml_reflection.sh").read_text()
XY_WORKFLOW = (ROOT / ".github/workflows/xy-c1-firmware-validation.yml").read_text()

assert '#include "wsd_xml_text_policy.h"' in SOURCE
assert '#include "wsd_boot_info_policy.h"' in SOURCE
assert '#include "wsd_xml_request_policy.h"' in SOURCE
assert '#include "wsd_datagram_receive_policy.h"' in SOURCE
assert "len = recvmsg(fd, &message, 0);" in SOURCE
assert "message.msg_flags" in SOURCE
assert "wsd_datagram_receive_is_truncated" in SOURCE
wsd_recv_source = SOURCE[SOURCE.index("int wsd_recv(struct endpoint *ep)"):]
assert "message.msg_name = &sa;" in wsd_recv_source
assert "message.msg_iov = &iov;" in wsd_recv_source
assert 'ep->errstr = "wsd_recv: oversized WSD datagram";' in wsd_recv_source
assert wsd_recv_source.index("wsd_datagram_receive_is_truncated") < wsd_recv_source.index("buf[len] = '\\0';")
assert "wsd_tag_find(xml, length, action_tag, &action_len)" in SOURCE
assert "wsd_tag_find(xml, length, msgid_tag, &msgid_len)" in SOURCE
assert "strstr(xml, tag[i][0])" not in SOURCE
assert "wsd_xml_find_simple_text(xml, length, tag, tag_count, len)" in SOURCE
assert "Embedded NUL in XML body" in SOURCE
assert "len = (ssize_t)strlen(buf);" in SOURCE
assert "wsd_xml_find_sequence" in REQUEST_POLICY
assert '"<!--"' in REQUEST_POLICY
assert '"<![CDATA["' in REQUEST_POLICY
assert '"?>"' in REQUEST_POLICY
assert "memchr(xml," in REQUEST_POLICY
boot_info_start = SOURCE.index("int set_getresp(")
boot_info_end = SOURCE.index("static const char *get_getresp(", boot_info_start)
boot_info_parser = SOURCE[boot_info_start:boot_info_end]
assert boot_info_parser.count("wsd_boot_info_is_space((unsigned char)*str)") == 1
assert boot_info_parser.count("wsd_boot_info_is_space((unsigned char)*p)") == 3
assert "isspace(" not in boot_info_parser
assert "const char *p, *val, *next_value;" in boot_info_parser
assert "next_value = *p ? p + 1 : NULL;" in boot_info_parser
assert "*next = next_value;" in boot_info_parser
assert "*next = str;" in boot_info_parser
assert "if (!bootinfo[i].key)" in boot_info_parser
assert "if (!bootinfo[i].value)" in boot_info_parser
assert '#include "wsd_boot_info_policy.h"' in CLI_SOURCE
assert "while (wsd_boot_info_has_input(current))" in CLI_SOURCE
assert "set_getresp(current, &next)" in CLI_SOURCE
assert "bad key:val '%s'" in CLI_SOURCE
assert "while (optarg)" not in CLI_SOURCE
assert "test_boot_info_input_iteration_stops_at_end" in BOOT_INFO_TEST
assert "wsd_boot_info_is_space" in BOOT_INFO_POLICY
assert "wsd_boot_info_empty_line_result" in BOOT_INFO_POLICY
assert "wsd_boot_info_duplicate_value" in BOOT_INFO_POLICY
seed_start = SOURCE.index("static void set_seed(void)")
seed_end = SOURCE.index("static void uuid_random(", seed_start)
seed_initializer = SOURCE[seed_start:seed_end]
assert "time_t now = time(NULL);" in seed_initializer
assert "unsigned long seed = (unsigned long)now;" in seed_initializer
assert "time((time_t *)&seed)" not in seed_initializer
assert "wsd_boot_info_key_matches" in BOOT_INFO_POLICY
assert "wsd_boot_info_key_matches(bootinfo[i].key, str, keylen)" in boot_info_parser
assert "test_boot_info_key_matching_requires_exact_length" in BOOT_INFO_TEST
assert "wsd_boot_info_value_end" in BOOT_INFO_POLICY
assert "wsd_boot_info_value_end(val)" in boot_info_parser
assert "if (!p || p == val)" in boot_info_parser
assert "test_value_end_reports_empty_comma_value" in BOOT_INFO_TEST
assert "while (*p && *p != ':' && *p != ',')" not in boot_info_parser
assert "test_value_end_preserves_colons_until_comma" in BOOT_INFO_TEST
assert "test_value_end_uses_nul_when_no_comma" in BOOT_INFO_TEST
assert "wsd_boot_info_duplicate_value(val, vallen)" in boot_info_parser
assert "strndup(val, vallen + 1)" not in boot_info_parser
assert "test_duplicate_value_excludes_comma_delimiter" in BOOT_INFO_TEST
assert "test_duplicate_value_preserves_terminal_value" in BOOT_INFO_TEST
assert "test_duplicate_value_rejects_null" in BOOT_INFO_TEST
assert "return wsd_boot_info_empty_line_result(str, next)" in boot_info_parser
assert "test_empty_input_accepts_optional_next_pointer" in BOOT_INFO_TEST
assert "#include <stddef.h>" in BOOT_INFO_TEST
assert "set_getresp(buf, NULL);" in SOURCE
assert "test_all_ascii_whitespace_is_recognized" in BOOT_INFO_TEST
assert "test_high_bit_bytes_are_not_whitespace" in BOOT_INFO_TEST
for token in ("0x80U", "0x85U", "0xa0U", "0xe9U", "0xffU"):
    assert token in BOOT_INFO_TEST

for token in (
    "test_ignores_tag_lookalikes_in_comments_and_cdata",
    "test_ignores_tag_lookalikes_in_quoted_attributes_and_processing_instructions",
    "test_rejects_duplicate_empty_and_nested_elements",
    "test_bounded_input_and_malformed_markup",
):
    assert token in REQUEST_TEST
start = SOURCE.index("static int wsd_send_soap_msg(")
end = SOURCE.index("static int wsd_send_hello(", start)
sender = SOURCE[start:end]
assert "escaped_relates = wsd_xml_escape_text(relates)" in sender
assert sender.index("wsd_xml_escape_text(relates)") < sender.index("asprintf(&soap_relates")
assert "free(escaped_relates);" in sender
assert '"<wsa:RelatesTo>%s</wsa:RelatesTo>"' in sender
assert "wsd_xml_text_is_valid_xml10_utf8(" in POLICY
assert "errno = EILSEQ;" in POLICY
assert "errno = EINVAL;" in POLICY
assert "first >= 0xc2 && first <= 0xdf" in POLICY
assert "first >= 0xe0 && first <= 0xef" in POLICY
assert "first >= 0xf0 && first <= 0xf4" in POLICY
assert "codepoint < 0x800" in POLICY
assert "codepoint >= 0xd800 && codepoint <= 0xdfff" in POLICY
assert "codepoint > 0x10ffff" in POLICY
assert "codepoint >= 0xe000 && codepoint <= 0xfffd" in POLICY
assert "if (wsd_xml_text_is_valid_xml10_utf8(" in POLICY
assert POLICY.index("if (wsd_xml_text_is_valid_xml10_utf8(") < POLICY.index("escaped = malloc(capacity)")
for marker in (
    'case \'&\':',
    'case \'<\':',
    'case \'>\':',
    'case \'"\':',
    "case '\\'':",
    '"&amp;"',
    '"&lt;"',
    '"&gt;"',
    '"&quot;"',
    '"&apos;"',
):
    assert marker in POLICY, marker
assert "wsd_xml_text_policy_test.c" in WORKFLOW
assert "wsd_xml_request_policy.h" in WORKFLOW
assert "wsd_xml_request_policy_test.c" in WORKFLOW
assert "wsd_boot_info_policy_test.c" in WORKFLOW
assert "wsd_datagram_receive_policy.h" in WORKFLOW
assert "wsd_datagram_receive_policy_test.c" in WORKFLOW
assert "wsd_datagram_receive_policy_test.c" in RUNNER
assert "wsd-datagram-receive-test" in RUNNER
for token in ("test_exact_capacity_is_accepted", "test_over_capacity_length_is_rejected",
              "test_truncation_flag_is_rejected_even_when_length_fits",
              "test_receive_error_is_preserved", "test_real_datagram_truncation_is_reported_by_recvmsg"):
    assert token in DATAGRAM_TEST
assert "message_flags & MSG_TRUNC" in DATAGRAM_POLICY
assert "errno = EMSGSIZE;" in DATAGRAM_POLICY
assert 'trunk/user/wsdd2/**' in XY_WORKFLOW

get_start = SOURCE.index("static int wsd_send_get_response(")
get_end = SOURCE.index("\n/*\n * Validate HTTP POST", get_start)
get_response = SOURCE[get_start:get_end]
metadata_keys = ("vendor:", "vendorurl:", "model:", "modelurl:", "presentationurl:")
for index, key in enumerate(metadata_keys):
    assert f'raw_metadata[{index}] = get_getresp("{key}")' in get_response
assert "raw_metadata[5] = netbiosname;" in get_response
assert "raw_metadata[6] = workgroup;" in get_response
assert "escaped[i] = wsd_xml_escape_text(raw_metadata[i])" in get_response
assert get_response.index("wsd_xml_escape_text(raw_metadata[i])") < get_response.index("asprintf(&body")
assert "escaped[0]" in get_response and "escaped[6]" in get_response
assert "free(escaped[i]);" in get_response

print("wsdd2 WSD XML/reflection and datagram truncation source contract: PASS")
