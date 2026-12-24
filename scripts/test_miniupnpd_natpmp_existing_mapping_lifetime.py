#!/usr/bin/env python3
"""Exercise NAT-PMP response lifetime capping for pre-existing mappings."""

from __future__ import annotations

import os
from pathlib import Path
import shlex
import subprocess
import tempfile


ROOT = Path(__file__).resolve().parents[1]
SOURCE = ROOT / "trunk/user/miniupnpd/miniupnpd-2.x/natpmp.c"
POLICY = ROOT / "trunk/user/miniupnpd/miniupnpd-2.x/miniupnpd_redirect_query_policy.h"

C_TEST = r"""
#include <assert.h>
#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <time.h>

#include "miniupnpd_lease_time_policy.h"
#include "miniupnpd_redirect_query_policy.h"

static void test_finite_existing_mapping_caps_requested_lifetime(void)
{
    unsigned int response = 0;

    assert(miniupnpd_natpmp_existing_mapping_lifetime_at(
        3600U, 1100U, (time_t)1000, &response) == 0);
    assert(response == 100U);
}

static void test_finite_existing_mapping_never_exceeds_request(void)
{
    unsigned int response = 0;

    assert(miniupnpd_natpmp_existing_mapping_lifetime_at(
        120U, 7000U, (time_t)1000, &response) == 0);
    assert(response == 120U);
}

static void test_permanent_mapping_keeps_requested_lifetime(void)
{
    unsigned int response = 0;

    /* A permanent mapping needs no wall-clock conversion. */
    assert(miniupnpd_natpmp_existing_mapping_lifetime_at(
        3600U, 0U, (time_t)-1, &response) == 0);
    assert(response == 3600U);
}

static void test_expired_finite_mapping_fails_closed(void)
{
    unsigned int response = 123U;

    errno = 0;
    assert(miniupnpd_natpmp_existing_mapping_lifetime_at(
        3600U, 999U, (time_t)1000, &response) == -1);
    assert(errno == ENOENT);
    assert(response == 123U);
}

static void test_clock_conversion_error_is_reported(void)
{
    unsigned int response = 123U;

    errno = 0;
    assert(miniupnpd_natpmp_existing_mapping_lifetime_at(
        3600U, 1100U, (time_t)-1, &response) == -1);
    assert(errno == EIO);
    assert(response == 123U);
}

static void test_null_response_pointer_is_rejected(void)
{
    errno = 0;
    assert(miniupnpd_natpmp_existing_mapping_lifetime_at(
        3600U, 1100U, (time_t)1000, NULL) == -1);
    assert(errno == EINVAL);
}

static void test_runtime_wrapper_keeps_static_mapping_without_clock(void)
{
    unsigned int response = 0;

    assert(miniupnpd_natpmp_existing_mapping_lifetime(
        90U, 0U, &response) == 0);
    assert(response == 90U);
}

int main(void)
{
    test_finite_existing_mapping_caps_requested_lifetime();
    test_finite_existing_mapping_never_exceeds_request();
    test_permanent_mapping_keeps_requested_lifetime();
    test_expired_finite_mapping_fails_closed();
    test_clock_conversion_error_is_reported();
    test_null_response_pointer_is_rejected();
    test_runtime_wrapper_keeps_static_mapping_without_clock();
    puts("MiniUPnP NAT-PMP existing mapping lifetime regression: PASS");
    return 0;
}
"""


def main() -> None:
    source = SOURCE.read_text()
    assert "timestamp = 0;" in source
    assert "mapping_rhost, sizeof(mapping_rhost),\n\t\t\t\t\t\t&timestamp, 0, 0);" in source
    assert "miniupnpd_natpmp_existing_mapping_lifetime(" in source
    assert "lifetime = existing_mapping_lifetime;" in source

    with tempfile.TemporaryDirectory(prefix="natpmp-existing-lifetime-") as directory:
        c_file = Path(directory) / "natpmp_existing_lifetime_test.c"
        binary = Path(directory) / "natpmp_existing_lifetime_test"
        c_file.write_text(C_TEST)
        compiler = shlex.split(os.environ.get("CC", "cc"))
        subprocess.run(
            compiler + [
                "-std=gnu89", "-Wall", "-Wextra", "-Werror",
                "-fsanitize=address,undefined", "-fno-omit-frame-pointer",
                "-I", str(POLICY.parent),
                str(c_file), "-o", str(binary),
            ],
            check=True,
            cwd=ROOT,
        )
        environment = os.environ.copy()
        environment["ASAN_OPTIONS"] = "detect_leaks=1:abort_on_error=1"
        environment["UBSAN_OPTIONS"] = "halt_on_error=1"
        subprocess.run([str(binary)], check=True, cwd=ROOT, env=environment)


if __name__ == "__main__":
    main()
