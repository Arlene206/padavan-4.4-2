#!/usr/bin/env python3
"""Guard the XUPnP two-file config transaction against partial publication."""

import re
from pathlib import Path


def function_body(source: str, signature: str) -> str:
    start = source.index(signature)
    opening = source.index("{", start)
    depth = 0
    state = "code"
    quote = ""
    index = opening
    while index < len(source):
        char = source[index]
        next_char = source[index + 1] if index + 1 < len(source) else ""
        if state == "line-comment":
            if char == "\n":
                state = "code"
        elif state == "block-comment":
            if char == "*" and next_char == "/":
                state = "code"
                index += 1
        elif state == "quoted":
            if char == "\\":
                index += 1
            elif char == quote:
                state = "code"
        else:
            if char == "/" and next_char == "/":
                state = "line-comment"
                index += 1
            elif char == "/" and next_char == "*":
                state = "block-comment"
                index += 1
            elif char in ('"', "'"):
                quote = char
                state = "quoted"
            elif char == "{":
                depth += 1
            elif char == "}":
                depth -= 1
                if depth == 0:
                    return source[opening + 1:index]
        index += 1
    raise AssertionError(f"unterminated function: {signature}")


net = Path("trunk/user/rc/src/net.c").read_text()
helper = Path("trunk/user/rc/src/dnsmasq_file.h").read_text()
test = Path("trunk/user/rc/src/tests/dnsmasq_file.c").read_text()
settings_policy = Path("trunk/user/rc/src/xupnpd_nvram_settings_policy.h").read_text()
body = function_body(net, "start_xupnpd_locked(char *wan_ifname)")
compact = " ".join(body.split())

common_open = compact.index(
    "xupnpd_config_tempfile_open(common_path, common_stage, sizeof(common_stage))"
)
runtime_open = compact.index(
    "xupnpd_config_tempfile_open(runtime_path, runtime_stage, sizeof(runtime_stage))"
)
publish = compact.index("dnsmasq_file_publish_pair_with_cleanup_status(")
initial_snapshot = compact.index(
    "net_xupnpd_nvram_settings_snapshot_read(&nvram_settings, 0)"
)
full_snapshot = compact.index(
    "net_xupnpd_nvram_settings_snapshot_read(&nvram_settings, 1)"
)
process_scan = compact.index("xupnpd_process_presence(NULL, &scan_error)")
binary_preflight = compact.index("xupnpd_binary_support_status(&binary_supported)")
settings_reader = function_body(
    settings_policy, "xupnpd_nvram_settings_snapshot_read("
)
for marker in (
    '"xupnpd_enable_x"', '"lan_ipaddr_t"',
    '"udpxy_enable_x"', '"xupnpd_udpxy"',
    "iptv_proxy_enabled_ports_distinct_status",
    "xupnpd_config_valid_ipv4", "xupnpd_config_boolean_status",
):
    assert marker in settings_reader, marker
assert (
    initial_snapshot < process_scan < binary_preflight < full_snapshot
    < common_open < runtime_open < publish
)
assert not re.search(r"\brename\s*\(", body)
assert "xupnpd_config_source_open(common_path)" in compact
assert "xupnpd_config_source_open(runtime_path)" in compact
assert compact.index("fsync(fileno(fp1))") < runtime_open
assert compact.index("fsync(fileno(fp3))") < publish
assert '"udpxy_enable_x"' not in body
assert '"xupnpd_udpxy"' not in body
assert "DNSMASQ_FILE_PRESERVE_MODE" in compact
assert "goto xupnpd_config_prepare_failed" in body
assert "dnsmasq_file_discard(common_stage)" in body
assert "dnsmasq_file_discard(runtime_stage)" in body
assert '#include "dnsmasq_file.h"' in net

assert "#define DNSMASQ_FILE_PRESERVE_MODE ((mode_t)-1)" in helper
publisher = function_body(helper, "dnsmasq_file_publish_internal(FILE *fp,")
assert "mode != DNSMASQ_FILE_PRESERVE_MODE" in publisher
pair_publisher = function_body(helper, "dnsmasq_file_publish_pair(FILE *first_fp,")
pair_transaction = function_body(
    helper, "dnsmasq_file_publish_pair_with_cleanup_status_ops("
)
legacy_pair_wrapper = function_body(
    helper, "dnsmasq_file_publish_pair_with_ops("
)
set_section = helper[helper.index(
    "/* Publish up to three related outputs as one rollback-capable transaction."):]
set_implementation_start = set_section.rindex(
    "static inline int\ndnsmasq_file_publish_set_with_cleanup_status_ops("
)
set_implementation = set_section[set_implementation_start:]
set_publisher = function_body(
    set_implementation, "dnsmasq_file_publish_set_with_cleanup_status_ops("
)
legacy_set_start = set_section.rindex(
    "static inline int\ndnsmasq_file_publish_set_with_ops("
)
legacy_set_wrapper = function_body(
    set_section[legacy_set_start:], "dnsmasq_file_publish_set_with_ops("
)
pair_compact = " ".join(pair_publisher.split())
pair_transaction_compact = " ".join(pair_transaction.split())
set_compact = " ".join(set_publisher.split())
assert "dnsmasq_file_publish_pair_with_ops(" in pair_publisher
assert "dnsmasq_file_publish_internal" in pair_publisher
assert "destinations[0] = first_destination" in pair_transaction
assert "destinations[1] = second_destination" in pair_transaction
assert "backup_paths[0] = first_backup_path" in pair_transaction
assert "backup_paths[1] = second_backup_path" in pair_transaction
assert "staged_files, staged_paths, destinations, backup_paths, 2, mode" in pair_transaction_compact
assert "dnsmasq_file_publish_set_with_cleanup_status_ops(" in pair_transaction_compact
assert "publish_fn, cleanup_status" in pair_transaction_compact
assert "DNSMASQ_FILE_SNAPSHOT_SET_DISCARD_RETRY(" in set_publisher
assert "if (cleanup_status) *cleanup_status = cleanup_errno;" in set_compact
assert "test_xupnpd_pair_reports_post_commit_backup_cleanup_failure" in test
assert "dnsmasq_file_publish_pair_with_cleanup_status_ops(" in legacy_pair_wrapper
assert "publish_fn, NULL" in " ".join(legacy_pair_wrapper.split())
assert "publish_cleanup_status" in compact
assert "xupnpd could not close unprocessed staged config stream after pair publication failure" in body
assert "test_publish_pair_reports_unprocessed_stream_close_failure" in test
committed_cleanup = body.index(
    "xupnpd config pair committed but rollback snapshot cleanup failed"
)
common_backup_log = body.index(
    "xupnpd obsolete common.lua rollback link retained at %s"
)
runtime_backup_log = body.index(
    "xupnpd obsolete xupnpd.lua rollback link retained at %s"
)
post_publish_process_check = body.index(
    "xupnpd_process_presence(NULL, &scan_error)", publish
)
assert publish < committed_cleanup < post_publish_process_check
assert committed_cleanup < common_backup_log < runtime_backup_log

assert "dnsmasq_file_backup_create(destinations[i], backup_paths[i])" in set_publisher
assert "publish_fn(staged_fp, staged_paths[i], destinations[i], mode," in set_publisher
state_init = set_compact.index("restore_states[i] = backup_paths[i][0] ?")
failed_publish = set_compact.index("if (publish_fn(")
failed_rename_accounting = set_compact.index("if (rename_completed) published++;", failed_publish)
failed_rollback = set_compact.index("goto rollback;", failed_rename_accounting)
rollback_restore = set_compact.index(
    "dnsmasq_file_snapshot_set_restore_retry(",
    failed_rollback,
)
rollback_failure_record = set_compact.index("rollback_failed = 1;", rollback_restore)
preserve_snapshot = set_compact.index(
    "if (!rollback_failed || i >= restore_count)", rollback_failure_record
)
assert state_init < failed_publish < failed_rename_accounting < failed_rollback
assert failed_rollback < rollback_restore < rollback_failure_record < preserve_snapshot
assert "restore_count = published;" in set_compact
assert "DNSMASQ_FILE_SNAPSHOT_SET_RESTORE_ATTEMPTS 2" in helper
assert "test_publish_set_second_rename_failure_restores_all_published_paths" in test
assert "fsync_fail_call = fsync_call_count + 1;" in test
assert "fsync_calls_before + 18" in test
assert "dnsmasq_file_publish_set_with_ops(" in helper
assert "dnsmasq_file_publish_set_with_cleanup_status_ops(" in legacy_set_wrapper
assert "publish_fn, NULL" in " ".join(legacy_set_wrapper.split())
assert "DNSMASQ_FILE_ABORT_CLOSE(staged_files[i])" in set_publisher
assert "if (close_errno && cleanup_errno == 0)" in set_publisher
assert "*cleanup_status = cleanup_errno;" in set_publisher
assert "test_publish_set_reports_unprocessed_stream_close_failure" in test



assert "test_xupnpd_pair_preserves_modes_and_rolls_back" in test
assert "unlink(second_stage)" in test
assert "DNSMASQ_FILE_PRESERVE_MODE" in test
assert "not-committed-common\\n" in test and "rollback-common\\n" in test
assert "not-committed-runtime\\n" in test and "rollback-runtime\\n" in test
assert "(st.st_mode & 0777) == 0600" in test
assert "(st.st_mode & 0777) == 0640" in test
print("XUPnP generated configuration pair transaction contract: PASS")
