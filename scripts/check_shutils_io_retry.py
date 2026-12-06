#!/usr/bin/env python3
"""Fail when shared stdio helpers regress to unbounded EINTR retry loops."""
from pathlib import Path
import re
import sys

ROOT = Path(__file__).resolve().parents[1]
shared = ROOT / "trunk/user/shared/src"
shutils = (shared / "shutils.c").read_text()
policy = (shared / "process_io_retry_policy.h").read_text()
stdio_policy = (shared / "shutils_stdio_retry_policy.h").read_text()
regression = (shared / "tests/shutils_stdio_retry_policy.c").read_text()


def body(source: str, marker: str) -> str:
    start = source.find(marker)
    if start < 0:
        raise AssertionError(f"missing function {marker}")
    brace = source.find("{", start)
    if brace < 0:
        raise AssertionError(f"missing body for {marker}")
    depth = 0
    for index in range(brace, len(source)):
        if source[index] == "{":
            depth += 1
        elif source[index] == "}":
            depth -= 1
            if depth == 0:
                return source[brace + 1:index]
    raise AssertionError(f"unterminated body for {marker}")


def require(condition: bool, message: str) -> None:
    if not condition:
        raise AssertionError(message)


try:
    require('#include "process_io_retry_policy.h"' in shutils,
            "shutils.c must include the shared bounded-I/O policy")
    compare_policy = (shared / "text_file_compare_policy.h").read_text()
    compare_regression = (shared / "tests/text_file_compare_policy.c").read_text()
    fd2str_policy = (shared / "shutils_fd2str_policy.h").read_text()
    fd2str_regression = (shared / "tests/shutils_fd2str_policy.c").read_text()
    chomp_policy = (shared / "shutils_chomp_policy.h").read_text()
    chomp_regression = (shared / "tests/shutils_chomp_policy.c").read_text()
    shutils_header = (shared / "shutils.h").read_text()
    compare_text = body(shutils, "compare_text_files(")
    compare_compact = " ".join(compare_text.split()).replace("( ", "(")
    require('#include "text_file_compare_policy.h"' in shutils,
            "shutils.c must include the checked text-file comparison policy")
    require(
        "text_file_compare_streams(fp1, fp2, buf1, buf2, sizeof(buf1))"
        in compare_compact,
        "compare_text_files must delegate stream comparisons to the checked policy",
    )
    require("ferror(left)" in compare_policy and "ferror(right)" in compare_policy,
            "the comparison policy must distinguish read errors from EOF")
    require("read_errno > 0 ? read_errno : EIO" in compare_policy,
            "the comparison policy must normalize errno-less stdio failures")
    for marker in (
        "test_equal_and_different_streams",
        "test_read_error_is_not_equal_eof",
        "test_invalid_arguments_fail_closed",
        "Text file comparison read-error policy: PASS",
    ):
        require(marker in compare_regression,
                f"comparison regression must retain {marker!r}")

    require('#include "shutils_chomp_policy.h"' in shutils_header,
            "shutils.h must include the bounded chomp policy")
    require("#define chomp(s) shutils_chomp(s)" in shutils_header,
            "the public chomp macro must avoid empty-string pointer underflow")
    require("while (length > 0U" in chomp_policy,
            "chomp policy must check the length before indexing the last byte")
    for marker in (
        "test_empty_and_null",
        "test_single_character_newlines",
        "test_trailing_and_internal_bytes",
        "Shared chomp empty/single-byte boundary policy: PASS",
    ):
        require(marker in chomp_regression,
                f"chomp regression must retain {marker!r}")

    fd_reader = body(shutils, "fd2str(")
    safe_reader = body(shutils, "safe_fread(")
    safe_writer = body(shutils, "safe_fwrite(")

    require('#include "shutils_fd2str_policy.h"' in shutils,
            "shutils.c must include the fd2str EOF policy")
    require("shutils_fd2str_read_finished(n)" in fd_reader,
            "fd2str must continue after every positive short read")
    require("if ((size_t)n < chunk_size)" not in fd_reader,
            "fd2str must not mistake a short positive read for EOF")
    require("return read_count == 0;" in fd2str_policy,
            "fd2str EOF policy must stop only on a zero-byte read")
    require("return allocation_errno > 0 ? allocation_errno : ENOMEM;" in fd2str_policy,
            "fd2str must normalize a missing realloc errno to ENOMEM")
    realloc_failure = " ".join(fd_reader.split())
    require(
        "int saved_errno = shutils_fd2str_allocation_errno(errno); free(buf); close(fd); errno = saved_errno; return NULL;"
        in realloc_failure,
        "fd2str must restore realloc errno after descriptor cleanup",
    )
    for marker in (
        "test_short_positive_read_is_not_eof",
        "test_zero_read_is_eof",
        "fd2str short-read and allocation-error policy: PASS",
    ):
        require(marker in fd2str_regression,
                f"fd2str regression must retain {marker!r}")

    require("process_io_read(fd, buf + count, chunk_size)" in fd_reader,
            "fd2str must use the bounded process_io_read helper")
    require("errno == EINTR" not in fd_reader,
            "fd2str must not retain an outer unbounded EINTR retry")

    for name, function in (("safe_fread", safe_reader),
                           ("safe_fwrite", safe_writer)):
        require("process_io_retry_interrupted(&interruptions)" in function,
                f"{name} must cap consecutive EINTR retries")
        require("process_io_retry_progress(&interruptions)" in function,
                f"{name} must reset the retry budget after successful progress")
        require("errno = 0;" in function,
                f"{name} must not classify a stale errno as a stream interruption")
        require("shutils_stdio_retry_item_is_safe(size)" in function,
                f"{name} must not retry an interrupted partial multi-byte element")

    require("process_io_retry_progress(" in policy,
            "shared retry policy must expose progress reset")
    require("process_io_retry_progress(&interruptions)" in regression,
            "regression must exercise retry progress reset")
    require("return item_size == 1U;" in stdio_policy,
            "stdio EINTR retry must only resume transfers with exact byte progress")
    require("Shared stdio retry progress and item-boundary policy: PASS" in regression,
            "regression must exercise the item-boundary retry policy")
    print("Shared shutils bounded stdio EINTR source contract: PASS")
except AssertionError as exc:
    print(f"Shared shutils bounded stdio EINTR source contract: FAIL: {exc}",
          file=sys.stderr)
    raise SystemExit(1)


# The public int-returning stdio wrappers must reject invalid/overflowing
# requests before any clearerr/fread/fwrite activity, and zero-item requests
# must return without clearing existing stream error state.
stdio_request_policy = (ROOT / "trunk/user/shared/src/shutils_stdio_request_policy.h").read_text()
stdio_request_test = (ROOT / "trunk/user/shared/src/tests/shutils_stdio_request_policy.c").read_text()
assert '#include "shutils_stdio_request_policy.h"' in shutils

def extract_int_function(source, name):
    match = re.search(r"\bint\s+" + re.escape(name) + r"\s*\([^)]*\)\s*\{", source)
    assert match, name
    opening = source.index("{", match.start())
    depth = 0
    for index in range(opening, len(source)):
        if source[index] == "{":
            depth += 1
        elif source[index] == "}":
            depth -= 1
            if depth == 0:
                return source[opening:index + 1]
    raise AssertionError("unterminated " + name)

for name in ("safe_fread", "safe_fwrite"):
    body = " ".join(extract_int_function(shutils, name).split())
    validate = "validation_status = shutils_stdio_request_status(ptr, size, nmemb, stream);"
    assert validate in body, name
    assert body.index(validate) < body.index("do {"), name
    assert "if (validation_status != 0)" in body, name
    assert "errno = validation_status;" in body, name
    assert "return -1;" in body, name
    assert "if (size == 0 || nmemb == 0) return 0;" in body, name
    assert "return (int)ret;" in body, name

for marker in (
    "if (!stream)",
    "if (size == 0U || nmemb == 0U)",
    "if (!buffer)",
    "nmemb > (size_t)INT_MAX",
    "size > (size_t)-1 / nmemb",
    "return EOVERFLOW;",
):
    assert marker in stdio_request_policy, marker
for marker in (
    "test_valid_and_zero_length_requests",
    "test_invalid_arguments_are_rejected",
    "test_item_count_and_size_product_overflow_are_rejected",
    "Shared stdio request-size boundary policy: PASS",
):
    assert marker in stdio_request_test, marker

