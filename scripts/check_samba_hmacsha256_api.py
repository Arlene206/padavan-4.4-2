#!/usr/bin/env python3
"""Guard the Samba HMAC-SHA256 digest API and header guard."""

from pathlib import Path


PATCH = Path(
    "trunk/user/samba36/patches/"
    "504-fix-hmacsha256-digest-contract.patch"
)


def main() -> None:
    patch = PATCH.read_text(encoding="utf-8")
    guard = " #ifndef _HMAC_SHA256_H\n+#define _HMAC_SHA256_H"
    old = "-void hmac_sha256_final(uint8_t digest[20], struct HMACSHA256Context *ctx);"
    new = (
        "+void hmac_sha256_final("
        "uint8_t digest[SHA256_DIGEST_LENGTH], "
        "struct HMACSHA256Context *ctx);"
    )
    assert "--- a/lib/crypto/hmacsha256.h" in patch
    assert guard in patch, "HMAC-SHA256 header guard must define its macro"
    assert old in patch
    assert new in patch
    print("Samba HMAC-SHA256 header contract: PASS")


if __name__ == "__main__":
    main()
