#!/usr/bin/env python3
"""Ensure Samba patch/configuration failures are visible and cache-safe."""

import os
import subprocess
import tempfile
import time
from pathlib import Path


MAKEFILE = Path("trunk/user/samba36/Makefile")


def check_fail_closed_patch_pipeline(lines: list[str]) -> None:
    tar_line = next(line.strip() for line in lines if "tar -xf $(SRC_DIR).tar.gz" in line)
    patch_line = next(
        line.strip()
        for line in lines
        if 'patch -d $(SRC_DIR) -r - -N -p1 < "$patch_file"' in line
    )
    assert not any("cat patches/*.patch | patch" in line for line in lines)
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
        assert "|| exit 1;" in line, (
            f"Samba {label} failure is not propagated: {line}"
        )

    # Execute the exact per-file patch command with a stub patch binary that fails.
    # A following configure command must not be reached.
    command = patch_line.replace("$(SRC_DIR)", "samba-3.6.25")
    command = command.replace(chr(36) + chr(36), chr(36))
    command = command.removesuffix("; \\").rstrip()
    with tempfile.TemporaryDirectory(prefix="samba-patch-fail-closed-") as tmp:
        root = Path(tmp)
        (root / "patches").mkdir()
        (root / "patches" / "fixture.patch").write_text("fixture", encoding="utf-8")
        (root / "samba-3.6.25").mkdir()
        fake_bin = root / "fake-bin"
        fake_bin.mkdir()
        fake_patch = fake_bin / "patch"
        fake_patch.write_text(
            "#!/bin/sh" + chr(10) + "printf called >> patch.calls" + chr(10) + "exit 23" + chr(10),
            encoding="utf-8",
        )
        fake_patch.chmod(0o755)

        env = os.environ.copy()
        env["PATH"] = str(fake_bin) + os.pathsep + env.get("PATH", "")
        env["patch_file"] = str(root / "patches" / "fixture.patch")
        result = subprocess.run(
            ["/bin/sh", "-c", command + "; printf CONFIGURE_CONTINUED"],
            cwd=root,
            env=env,
            text=True,
            capture_output=True,
            check=False,
        )
        assert result.returncode == 1, (
            f"patch failure was masked (status={result.returncode}): "
            f"{result.stdout}{result.stderr}"
        )
        assert (root / "patch.calls").read_text(encoding="utf-8") == "called", (
            "patch stub was not invoked; shell escaping or input redirection is wrong"
        )
        assert "CONFIGURE_CONTINUED" not in result.stdout


def check_stale_patch_cache(recipe: str) -> None:
    with tempfile.TemporaryDirectory(prefix="samba-patch-cache-") as tmp:
        root = Path(tmp)
        (root / "patches").mkdir()
        (root / "patches" / "504.patch").write_text("retained patch", encoding="utf-8")
        (root / "patches" / "505.patch").write_text("new patch", encoding="utf-8")
        (root / "samba-3.6.25").mkdir()
        (root / "samba-3.6.25" / "stale-source").write_text("stale", encoding="utf-8")
        (root / "Makefile").write_text("old makefile", encoding="utf-8")
        (root / "samba-3.6.25.tar.gz").write_text("old archive", encoding="utf-8")
        marker = root / "config_done"
        marker.write_text("old config", encoding="utf-8")

        base = time.time() - 100
        for path in (root / "Makefile", root / "samba-3.6.25.tar.gz", marker):
            os.utime(path, (base, base))
        patch = root / "patches" / "505.patch"
        os.utime(patch, (base + 50, base + 50))
        os.utime(root / "patches" / "504.patch", (base, base))
        # Keep the directory older so this first pass specifically exercises
        # the existing per-file modified-patch timestamp check.
        os.utime(root / "patches", (base, base))

        fake_bin = root / "fake-bin"
        fake_bin.mkdir()
        fake_make = fake_bin / "make"
        fake_make.write_text(
            "#!/bin/sh" + chr(10)
            + "if [ -d samba-3.6.25 ]; then exit 17; fi" + chr(10)
            + "printf called >> configure.calls" + chr(10)
            + "mkdir -p samba-3.6.25" + chr(10)
            + "exit 0" + chr(10),
            encoding="utf-8",
        )
        fake_make.chmod(0o755)

        env = os.environ.copy()
        env["PATH"] = str(fake_bin) + os.pathsep + env.get("PATH", "")
        result = subprocess.run(
            ["/bin/sh", "-c", recipe],
            cwd=root,
            env=env,
            text=True,
            capture_output=True,
            check=False,
        )
        assert result.returncode == 0, result.stdout + result.stderr
        calls = root / "configure.calls"
        assert calls.read_text(encoding="utf-8") == "called"
        assert marker.exists()
        assert (root / "samba-3.6.25").is_dir()

        # An unchanged patch set keeps the valid extraction/configuration cache.
        calls.unlink()
        result = subprocess.run(
            ["/bin/sh", "-c", recipe],
            cwd=root,
            env=env,
            text=True,
            capture_output=True,
            check=False,
        )
        assert result.returncode == 0, result.stdout + result.stderr
        assert not calls.exists(), "unchanged patch set unexpectedly reconfigured"

        # Removing config_done (the clean/distclean path) must also force
        # source re-extraction, even when an unpacked tree remains.
        marker.unlink()
        result = subprocess.run(
            ["/bin/sh", "-c", recipe],
            cwd=root,
            env=env,
            text=True,
            capture_output=True,
            check=False,
        )
        assert result.returncode == 0, result.stdout + result.stderr
        assert calls.read_text(encoding="utf-8") == "called"

        # Deleting a patch changes the patch directory timestamp but leaves
        # every remaining patch older than config_done. The package must still
        # discard the previously patched tree and rebuild from vendor source.
        calls.unlink()
        patch.unlink()
        directory_time = time.time() + 1
        os.utime(root / "patches", (directory_time, directory_time))
        result = subprocess.run(
            ["/bin/sh", "-c", recipe],
            cwd=root,
            env=env,
            text=True,
            capture_output=True,
            check=False,
        )
        assert result.returncode == 0, result.stdout + result.stderr
        assert calls.read_text(encoding="utf-8") == "called", (
            "deleting a patch did not invalidate the extracted source cache"
        )

        # Removing the whole patch directory must not leave an old patched
        # tree eligible for reuse. The configure path will then fail closed
        # because there is no patch series to apply.
        calls.unlink()
        for remaining_patch in (root / "patches").glob("*.patch"):
            remaining_patch.unlink()
        (root / "patches").rmdir()
        result = subprocess.run(
            ["/bin/sh", "-c", recipe],
            cwd=root,
            env=env,
            text=True,
            capture_output=True,
            check=False,
        )
        assert result.returncode == 0, result.stdout + result.stderr
        assert calls.read_text(encoding="utf-8") == "called", (
            "removing the patch directory did not invalidate the extracted source cache"
        )


def main() -> None:
    makefile = MAKEFILE.read_text(encoding="utf-8")
    lines = makefile.splitlines()

    check_fail_closed_patch_pipeline(lines)

    start = lines.index("config_test:")
    end = lines.index("configure:")
    config_lines = [
        line.strip().rstrip("\\").strip()
        for line in lines[start + 1:end]
        if line.strip()
    ]
    recipe = " ".join(config_lines).replace("$(SRC_DIR)", "samba-3.6.25")
    assert "[ ! -f ./config_done ]" in recipe
    assert "[ ! -d samba-3.6.25 ]" in recipe
    assert "[ ! -d patches ]" in recipe
    assert "[ patches -nt ./config_done ]" in recipe
    assert "find patches -type f -name '*.patch' -newer ./config_done" in recipe
    assert "rm -rf samba-3.6.25" in recipe
    check_stale_patch_cache(recipe)

    print("Samba patch failure propagation: PASS")
    print("Samba source-cache invalidation after patch additions, modifications, deletions and directory removal: PASS")


if __name__ == "__main__":
    main()
