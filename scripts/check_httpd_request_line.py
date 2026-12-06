#!/usr/bin/env python3
"""Check HTTPD's bounded request/header-line reader integration."""

from fnmatch import fnmatchcase
from pathlib import Path

root = Path("trunk/user/httpd/src")
source = (root / "httpd.c").read_text()
policy = (root / "httpd_request_line_policy.h").read_text()
test = (root / "tests/httpd_request_line_policy.c").read_text()
body_timeout_policy = (root / "httpd_body_timeout_policy.h").read_text()
body_timeout_test = (root / "tests/httpd_body_timeout_policy.c").read_text()
workflow = Path(".github/workflows/httpd-security.yml").read_text()

start = source.index("handle_request(FILE *conn_fp")
end = source.index("\nstatic void\nreset_lang_dict", start)
request = source[start:end]

assert '#include "httpd_request_line_policy.h"' in source
assert request.count("httpd_request_line_read(") == 2
assert "httpd_request_line_read(conn_fp, line, sizeof(line))" in request
assert "httpd_request_line_read(" in request[
    request.index("while (cur < end)"):
    request.index('if (strcmp(cur, "\\n")')
]
assert "fgets(line, sizeof(line), conn_fp)" not in request
assert "fgets(cur, line + sizeof(line) - cur, conn_fp)" not in request
assert "line_status == HTTPD_REQUEST_LINE_READ_ERROR" in request
assert "Invalid or incomplete HTTP header line." in request

assert '#include "httpd_body_timeout_policy.h"' in source
assert "httpd_request_body_timeout_apply(item->fd, &body_timeout" in request
timeout_apply_pos = request.index("httpd_request_body_timeout_apply(item->fd, &body_timeout")
post_body_pos = request.index("if (handler->input)", timeout_apply_pos)
assert timeout_apply_pos < post_body_pos
assert "if (!item || item->fd < 0 ||" in request
assert 'send_error(503, "Service Unavailable"' in request[timeout_apply_pos:post_body_pos]
assert "Unable to enforce request body timeout." in request
assert "setsockopt(item->fd, SOL_SOCKET, SO_RCVTIMEO" not in request
assert "SO_RCVTIMEO" in body_timeout_policy
assert "errno = EIO;" in body_timeout_policy
assert "timeout->tv_sec == 0 && timeout->tv_usec == 0" in body_timeout_policy
assert "HTTPD_BODY_TIMEOUT_MIN_RATE_BYTES_PER_SECOND 32768U" in body_timeout_policy
assert "HTTPD_BODY_TIMEOUT_MAX_SECONDS 600U" in body_timeout_policy
assert "HTTPD_BODY_TIMEOUT_MAX_SECONDS - HTTPD_BODY_TIMEOUT_GRACE_SECONDS" in body_timeout_policy
assert "content_length > HTTPD_BODY_TIMEOUT_MAX_CONTENT_LENGTH" in body_timeout_policy
assert "errno = EFBIG;" in body_timeout_policy
assert "alarm_action.sa_flags = 0;" in source
deadline_pos = request.index("httpd_request_body_timeout_seconds((unsigned int)clen)")
alarm_pos = request.index("alarm(body_timeout_seconds)", deadline_pos)
consumer_pos = request.index("if (handler->input)", alarm_pos)
cancel_pos = request.index("alarm(0)", consumer_pos)
timeout_check_pos = request.index("if (request_timed_out)", cancel_pos)
pull_pos = request.index("try_pull_data(conn_fp, item->fd)", timeout_check_pos)
assert deadline_pos < alarm_pos < consumer_pos < cancel_pos < timeout_check_pos < pull_pos
assert 'send_error(408, "Request Timeout"' in request[timeout_check_pos:pull_pos]
# This server handles one request per connection and closes it after
# handle_request(); never drain rejected POST bodies before the timeout gate.
assert request.count("eat_post_data(conn_fp, clen)") == 1
csrf_reject = request[request.index("!httpd_csrf_post_allowed"):request.index("do_logout =")]
assert "eat_post_data(" not in csrf_reject
auth_reject = request[request.index("if (handler->need_auth && login_state == 0"):request.index("if (handler->need_auth && login_state > 1")]
assert "eat_post_data(" not in auth_reject
storage_reject = request[request.index("httpd_storage_route_requires_trusted_session"):request.index("if (method_id == HTTP_METHOD_POST) {", request.index("httpd_storage_route_requires_trusted_session"))]
assert "eat_post_data(" not in storage_reject
main_source = source[source.index("int\nmain("):]
assert "handle_request(conn_fp, item);" in main_source
post_handle = main_source[main_source.index("handle_request(conn_fp, item);"):]
assert post_handle.index("shutdown(item->fd, SHUT_RDWR);") < post_handle.index("fclose(conn_fp);")

assert "httpd_socket_io_timeouts_apply(" in body_timeout_policy
for marker in (
    "test_connection_timeouts_require_receive_and_send_options",
    "test_connection_receive_timeout_failure_rejects_before_send_option",
    "test_connection_send_timeout_failure_rejects_after_receive_setup",
    "test_connection_timeout_errno_less_failure_becomes_eio",
    "test_connection_timeout_invalid_inputs_fail_before_setsockopt",
):
    assert marker in body_timeout_test, marker

timeout_gate = main_source.index("httpd_socket_io_timeouts_apply(")
timeout_reject = main_source.index("continue;", timeout_gate)
timeout_reject_block = main_source[timeout_gate:timeout_reject]
queue_client = main_source.index("FD_SET(item->fd, &active_rfds)", timeout_gate)
assert timeout_gate < timeout_reject < queue_client
assert "shutdown(item->fd, SHUT_RDWR);" in timeout_reject_block
assert "close(item->fd);" in timeout_reject_block
assert "free(item);" in timeout_reject_block
assert "SO_RCVTIMEO" not in main_source[timeout_gate:queue_client]
assert "SO_SNDTIMEO" not in main_source[timeout_gate:queue_client]

assert "request_timed_out = 0;" in request[alarm_pos - 80:alarm_pos]

for marker in (
    "test_success_installs_the_finite_receive_timeout",
    "test_setter_failure_is_preserved",
    "test_errno_less_setter_failure_becomes_eio",
    "test_absolute_body_deadline_scales_and_caps_content_length",
    "httpd_request_body_timeout_seconds(18677761U)",

    "test_invalid_socket_or_unbounded_timeout_fails_before_setter",
):
    assert marker in body_timeout_test, marker

for marker in (
    "if (ch == '\\0')",
    "errno = EPROTO;",
    "errno = EMSGSIZE;",
    "if (ferror(stream))",
    "buffer[length] = '\\0';",
):
    assert marker in policy, marker

for marker in (
    "test_complete_lf_and_crlf_lines_are_preserved",
    "test_embedded_nul_is_rejected_in_request_and_header_lines",
    "test_overlong_and_incomplete_lines_fail_closed",
    "test_clean_eof_and_invalid_arguments_are_distinct",
):
    assert marker in test, marker

def path_filter_match_count(filters, path):
    """Count exact or glob path filters that cover one repository path."""
    matches = 0
    for line in filters.splitlines():
        entry = line.strip()
        if not entry.startswith("- "):
            continue
        pattern = entry[2:].strip().strip('"').strip("'")
        if fnmatchcase(path, pattern):
            matches += 1
    return matches


# Keep the filter matcher independent of the current workflow's glob style.
assert path_filter_match_count('      - ".github/workflows/**"',
                              ".github/workflows/httpd-security.yml") == 1
assert path_filter_match_count('      - "trunk/user/httpd/src/**"',
                              "trunk/user/httpd/src/httpd.c") == 1
assert path_filter_match_count('      - "scripts/check_httpd_request_line.py"',
                              "scripts/check_httpd_request_line.py") == 1
assert path_filter_match_count('      - "scripts/**"',
                              "scripts/check_httpd_request_line.py") == 1
assert path_filter_match_count('      - "scripts/**"',
                              "trunk/user/httpd/src/httpd.c") == 0

filters = workflow.split("jobs:", 1)[0]
push_filters, pr_filters = filters.split("  pull_request:", 1)
required_paths = (
    ".github/workflows/httpd-security.yml",
    "trunk/user/httpd/src/httpd.c",
    "trunk/user/httpd/src/httpd_request_line_policy.h",
    "trunk/user/httpd/src/tests/httpd_request_line_policy.c",
    "trunk/user/httpd/src/httpd_body_timeout_policy.h",
    "trunk/user/httpd/src/tests/httpd_body_timeout_policy.c",
    "scripts/check_httpd_request_line.py",
)
for path in required_paths:
    assert path_filter_match_count(push_filters, path) == 1, (
        f"push path missing/duplicated: {path}"
    )
    assert path_filter_match_count(pr_filters, path) == 1, (
        f"pull_request path missing/duplicated: {path}"
    )

assert "tests/httpd_request_line_policy.c" in workflow
assert "python3 scripts/check_httpd_request_line.py" in workflow
print("HTTPD bounded byte-safe request/header-line integration: PASS")
