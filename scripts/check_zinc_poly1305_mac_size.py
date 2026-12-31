#!/usr/bin/env python3
"""Guard the Poly1305 wrapper's 16-byte MAC buffer annotation."""

import shutil
import subprocess
import tempfile
from pathlib import Path


SOURCE = Path(
    "trunk/linux-4.4.x/net/wireguard/crypto/zinc/poly1305/poly1305.c"
)
SIGNATURE = "static inline void poly1305_emit("

PREAMBLE = r'''#include <stdbool.h>
typedef unsigned char u8;
typedef unsigned int u32;
typedef int simd_context_t;
#define POLY1305_KEY_SIZE 32
#define POLY1305_MAC_SIZE 16

static inline bool poly1305_emit_arch(void *ctx,
                                      u8 mac[POLY1305_MAC_SIZE],
                                      const u32 nonce[4],
                                      simd_context_t *simd_context)
{
        (void)ctx;
        (void)mac;
        (void)nonce;
        (void)simd_context;
        return false;
}

static inline void poly1305_emit_generic(void *ctx,
                                         u8 mac[POLY1305_MAC_SIZE],
                                         const u32 nonce[4])
{
        (void)ctx;
        (void)mac;
        (void)nonce;
}
'''

CALLER = r'''
void poly1305_final_fixture(u8 mac[POLY1305_MAC_SIZE])
{
        u32 nonce[4] = { 0, 0, 0, 0 };
        poly1305_emit(0, mac, nonce, 0);
}
'''


def extract_function(source: str) -> str:
    start = source.find(SIGNATURE)
    if start < 0:
        raise AssertionError("poly1305_emit wrapper is missing")
    brace = source.find("{", start)
    if brace < 0:
        raise AssertionError("poly1305_emit wrapper has no body")
    depth = 0
    for pos in range(brace, len(source)):
        if source[pos] == "{":
            depth += 1
        elif source[pos] == "}":
            depth -= 1
            if depth == 0:
                return source[start:pos + 1]
    raise AssertionError("unterminated poly1305_emit wrapper")


def main() -> None:
    source = SOURCE.read_text(encoding="utf-8")
    function = extract_function(source)
    signature_end = function.index("{")
    signature = function[:signature_end]
    expected = "u8 mac[POLY1305_MAC_SIZE]"
    if expected not in signature or "POLY1305_KEY_SIZE" in signature:
        raise AssertionError(
            "poly1305_emit must advertise a POLY1305_MAC_SIZE buffer, not key size"
        )

    compiler = shutil.which("cc")
    if not compiler:
        raise SystemExit("C compiler is required for the Poly1305 annotation regression")

    with tempfile.TemporaryDirectory(prefix="poly1305-mac-size-") as tmp:
        root = Path(tmp)
        harness = root / "poly1305_mac_size.c"
        obj = root / "poly1305_mac_size.o"
        harness.write_text(PREAMBLE + "\n" + function + "\n" + CALLER,
                           encoding="utf-8")
        result = subprocess.run(
            [compiler, "-std=gnu89", "-O2", "-Wall", "-Wextra",
             "-Werror=stringop-overflow", "-c", str(harness), "-o", str(obj)],
            text=True, capture_output=True, check=False)
        if result.returncode:
            raise AssertionError(result.stdout + result.stderr)

    print("Poly1305 MAC buffer annotation and GCC bounds diagnostic: PASS")


if __name__ == "__main__":
    main()
