#!/usr/bin/env python3
"""Guard WSDD2's asynchronous signal handler against unsafe libc/logging calls."""

from pathlib import Path
import re

ROOT = Path(__file__).resolve().parents[1]
SOURCE = ROOT / "trunk/user/wsdd2/src/wsdd2.c"


def function_body(text: str, signature: str) -> str:
    start = text.find(signature)
    if start < 0:
        raise AssertionError(f"missing function: {signature}")
    opening = text.find("{", start)
    if opening < 0:
        raise AssertionError(f"missing function body: {signature}")

    depth = 0
    for index in range(opening, len(text)):
        if text[index] == "{":
            depth += 1
        elif text[index] == "}":
            depth -= 1
            if depth == 0:
                return text[opening + 1:index]
    raise AssertionError(f"unterminated function: {signature}")


def main() -> None:
    source = SOURCE.read_text(encoding="utf-8")
    assert re.search(r"volatile\s+sig_atomic_t\s+restart\s*;", source), (
        "restart state must remain a volatile sig_atomic_t"
    )
    body = function_body(source, "static void sighandler(int sig)")
    normalized = re.sub(r"\s+", " ", body).strip()
    expected = (
        "(void)sig; switch (sig) { case SIGHUP: restart = 1; break; "
        "default: restart = 2; }"
    )
    assert normalized == expected, (
        "signal handler must only update restart's sig_atomic_t state; "
        f"found: {normalized}"
    )
    assert "strsignal(" not in body and "DEBUG(" not in body, (
        "signal handler must not format or emit logs asynchronously"
    )
    assert "sigaction(SIGINT, &sigact, &oldact)" in source
    assert "sigaction(SIGHUP, &sigact, &oldact)" in source
    assert "sigaction(SIGTERM, &sigact, &oldact)" in source
    print("WSDD2 async-signal-safe handler regression: PASS")


if __name__ == "__main__":
    main()
