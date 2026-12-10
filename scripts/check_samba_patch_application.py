#!/usr/bin/env python3
"""Ensure Samba source extraction, patching and configure fail closed."""

import os
import subprocess
import tempfile
from pathlib import Path


MAKEFILE = Path("trunk/user/samba36/Makefile")


def main() -> None:
    makefile = MAKEFILE.read_text(encoding="utf-8")
    lines = makefile.splitlines()

    tar_line = next(line.strip() for line in lines if "tar -xf $(SRC_DIR).tar.gz" in line)
    patch_line = next(
        line.strip()
        for line in lines
        if "cat patches/*.patch | patch -d $(SRC_DIR)" in line
    )
    configure_line = next(
        line.strip() for line in lines
        if "--with-shared-modules=pdb_tdbsam" in line
    )
    mkdir_line = next(line.strip() for line in lines if "mkdir -p bin" in line)

    for label, line in (
        ("tar extraction", tar_line),
        ("patch application", patch_line),
        ("configure", configure_line),
        ("build directory creation", mkdir_line),
    ):
        assert "|| exit " + chr(36) + chr(36) + "?;" in line, (
            f"Samba {label} failure is not propagated: {line}"
        )

    # Execute the exact patch pipeline line from the Makefile with a stub patch
    # binary that fails. A following shell command must not be reached.
    command = patch_line.replace("$(SRC_DIR)", "samba-3.6.25")
    command = command.removesuffix("; \\").rstrip()
    command = command.replace(chr(36) + chr(36), chr(36))
    with tempfile.TemporaryDirectory(prefix="samba-patch-fail-closed-") as tmp:
        root = Path(tmp)
        (root / "patches").mkdir()
        (root / "patches" / "fixture.patch").write_text("fixture", encoding="utf-8")
        (root / "samba-3.6.25").mkdir()
        fake_bin = root / "fake-bin"
        fake_bin.mkdir()
        fake_patch = fake_bin / "patch"
        fake_patch.write_text(
            "#!/bin/sh" + chr(10) + "exit 23" + chr(10),
            encoding="utf-8",
        )
        fake_patch.chmod(0o755)

        env = os.environ.copy()
        env["PATH"] = str(fake_bin) + os.pathsep + env.get("PATH", "")
        result = subprocess.run(
            ["/bin/sh", "-c", command + "; printf CONFIGURE_CONTINUED"],
            cwd=root,
            env=env,
            text=True,
            capture_output=True,
            check=False,
        )
        assert result.returncode == 23, (
            f"patch failure was masked (status={result.returncode}): "
            f"{result.stdout}{result.stderr}"
        )
        assert "CONFIGURE_CONTINUED" not in result.stdout

    print("Samba source extraction/patch/configure fail-closed contract: PASS")


if __name__ == "__main__":
    main()
