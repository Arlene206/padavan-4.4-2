#!/usr/bin/env python3
"""Check the OpenSSL 3.0.21 X9.42 KDF failure-cleanup patch."""

import shutil
import subprocess
import tempfile
from pathlib import Path


PATCH = Path(
    "trunk/libs/libssl/patches/"
    "131-fix-x942kdf-output-and-buffer-cleanup.patch"
)
MAKEFILE = Path("trunk/libs/libssl/Makefile")
TARGET = "providers/implementations/kdfs/x942kdf.c"

EXPECTED = [
    "@@ -209,4 +209,8 @@",
    "+    *der = NULL;",
    "+    *der_len = 0;",
    "+    *out_ctr = NULL;",
    "@@ -258,4 +262,6 @@",
    "+        OPENSSL_free(der_buf);",
    "@@ -402,1 +408,1 @@",
    "-    unsigned char *ctr;",
    "+    unsigned char *ctr = NULL;",
]


def build_upstream_fixture() -> str:
    # Preserve the upstream 3.0.21 line offsets used by the patch so a changed
    # hunk cannot silently apply to an unrelated occurrence.
    lines = ["/* unrelated upstream source */"] * 208
    lines.extend([
        "    WPACKET pkt;",
        "    uint32_t keylen_bits;",
        "",
        "    /* keylenbits must fit into 4 bytes */",
    ])
    lines.extend(["/* unrelated upstream source */"] * (257 - len(lines)))
    lines.extend([
        "err:",
        "    WPACKET_cleanup(&pkt);",
        "    return ret;",
        "}",
    ])
    lines.extend(["/* unrelated upstream source */"] * (401 - len(lines)))
    lines.append("    unsigned char *ctr;")
    return "\n".join(lines) + "\n"


def main() -> None:
    patch_text = PATCH.read_text(encoding="utf-8")
    if not patch_text.startswith("From "):
        raise AssertionError("patch must retain its package-series mail header")
    if "--- a/" + TARGET not in patch_text or "+++ b/" + TARGET not in patch_text:
        raise AssertionError("patch must target the OpenSSL 3.0.21 X9.42 KDF source")
    for line in EXPECTED:
        if line not in patch_text:
            raise AssertionError(f"required patch hunk is missing: {line}")

    makefile = MAKEFILE.read_text(encoding="utf-8")
    if "PKG_VERSION:=3.0.21" not in makefile:
        raise AssertionError("patch target must match the pinned OpenSSL source version")

    compiler = shutil.which("patch")
    if not compiler:
        raise SystemExit("patch utility is required for the OpenSSL patch regression")

    with tempfile.TemporaryDirectory(prefix="openssl-x942kdf-cleanup-") as tmp:
        root = Path(tmp)
        target = root / TARGET
        target.parent.mkdir(parents=True)
        target.write_text(build_upstream_fixture(), encoding="utf-8")

        for args in (["--dry-run"], []):
            result = subprocess.run(
                [compiler] + args + ["--batch", "-p1"],
                input=patch_text,
                text=True,
                cwd=root,
                capture_output=True,
                check=False,
            )
            if result.returncode:
                raise AssertionError(result.stdout + result.stderr)

        patched = target.read_text(encoding="utf-8")
        if "    *der = NULL;\n    *der_len = 0;\n    *out_ctr = NULL;" not in patched:
            raise AssertionError("failed encoding must clear all output values")
        if "    if (!ret)\n        OPENSSL_free(der_buf);\n    return ret;" not in patched:
            raise AssertionError("failed DER encoding must release its allocated buffer")
        if "    unsigned char *ctr = NULL;" not in patched:
            raise AssertionError("derive counter output pointer must be initialized")

    print("OpenSSL X9.42 KDF output initialization and error cleanup patch: PASS")


if __name__ == "__main__":
    main()
