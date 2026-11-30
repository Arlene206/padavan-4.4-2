#!/usr/bin/env python3
"""Fail when shared stdio helpers regress to unbounded EINTR retry loops."""
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[1]
shared = ROOT / "trunk/user/shared/src"
shutils = (shared / "shutils.c").read_text()
policy = (shared / "process_io_retry_policy.h").read_text()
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
    fd_reader = body(shutils, "fd2str(")
    safe_reader = body(shutils, "safe_fread(")
    safe_writer = body(shutils, "safe_fwrite(")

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

    require("process_io_retry_progress(" in policy,
            "shared retry policy must expose progress reset")
    require("process_io_retry_progress(&interruptions)" in regression,
            "regression must exercise retry progress reset")
    print("Shared shutils bounded stdio EINTR source contract: PASS")
except AssertionError as exc:
    print(f"Shared shutils bounded stdio EINTR source contract: FAIL: {exc}",
          file=sys.stderr)
    raise SystemExit(1)
