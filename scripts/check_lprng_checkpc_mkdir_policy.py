#!/usr/bin/env python3
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
SOURCE = ROOT / "trunk/user/LPRng/src/src/common/checkpc.c"
POLICY = ROOT / "trunk/user/LPRng/src/src/include/lprng_checkpc_mkdir_policy.h"


def function_body(source: str, signature: str) -> str:
    start = source.index(signature)
    opening = source.index("{", start)
    depth = 0
    for index in range(opening, len(source)):
        if source[index] == "{":
            depth += 1
        elif source[index] == "}":
            depth -= 1
            if depth == 0:
                return source[opening + 1:index]
    raise AssertionError(f"unterminated function: {signature}")


def main() -> None:
    source = SOURCE.read_text(encoding="utf-8")
    policy = POLICY.read_text(encoding="utf-8")
    assert '#include "lprng_checkpc_mkdir_policy.h"' in source

    wrapper = function_body(source, "void mkdir_path( char *path )")
    assert "lprng_checkpc_mkdir_path(path) < 0" in wrapper
    assert "Errormsg(errno)" in wrapper and "exit(1)" in wrapper
    assert "stat(" not in wrapper and "mkdir(" not in wrapper

    caller_start = source.index("if( stat( path, &statb ) ){")
    caller = source[caller_start:caller_start + 500]
    fix_gate = caller.index("if( Fix ){")
    mkdir_call = caller.index("mkdir_path( path );")
    assert mkdir_call > fix_gate

    assert "if (errno != ENOENT)" in policy
    assert "if (saved_errno != EEXIST)" in policy
    assert "if (!S_ISDIR(status.st_mode))" in policy
    assert "*slash = '/';" in policy
    print("LPRng checkpc recursive lockfile-directory source contract: PASS")


if __name__ == "__main__":
    main()
