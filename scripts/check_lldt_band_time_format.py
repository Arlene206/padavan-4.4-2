#!/usr/bin/env python3
"""Check LLTD timeval diagnostics use format specifiers matching their types."""

import re
import subprocess
import tempfile
from pathlib import Path


SOURCE = Path("trunk/user/lldt/src/band.c")


def main() -> None:
    source = SOURCE.read_text(encoding="utf-8")
    match = re.search(
        r'dbgprintf\("will hello at ([^"]+)",\s*(.*?)\);',
        source,
        re.DOTALL,
    )
    assert match is not None, "LLTD hello-time trace call not found"
    assert match.group(1) == "%lld.%06lld\\n"
    arguments = " ".join(match.group(2).split())
    assert arguments == (
        "(long long)now.tv_sec, (long long)now.tv_usec"
    ), "both timeval fields must be cast to the matching long long type"

    # Compile and execute the same format/argument contract with diagnostics
    # promoted to errors. Explicit casts make it portable across target ABIs
    # where timeval fields are typedefed as either long or long long.
    program = r'''
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <sys/time.h>

int main(void)
{
    struct timeval now;
    char output[64];
    int length;

    now.tv_sec = (time_t)1234567890123LL;
    now.tv_usec = (suseconds_t)123456;
    length = snprintf(output, sizeof(output), "%lld.%06lld\\n",
                      (long long)now.tv_sec, (long long)now.tv_usec);
    assert(length == 20);
    assert(strcmp(output, "1234567890123.123456\\n") == 0);
    return 0;
}
'''
    with tempfile.TemporaryDirectory(prefix="lldt-time-format-") as tmp:
        root = Path(tmp)
        test_source = root / "time-format.c"
        binary = root / "time-format"
        test_source.write_text(program, encoding="utf-8")
        compiled = subprocess.run(
            [
                "cc", "-std=gnu89", "-Wall", "-Wextra", "-Wformat=2",
                "-Werror=format", str(test_source), "-o", str(binary),
            ],
            text=True,
            capture_output=True,
            check=False,
        )
        assert compiled.returncode == 0, compiled.stdout + compiled.stderr
        executed = subprocess.run(
            [str(binary)], text=True, capture_output=True, check=False
        )
        assert executed.returncode == 0, executed.stdout + executed.stderr

    print("LLTD timeval debug format portability: PASS")


if __name__ == "__main__":
    main()
