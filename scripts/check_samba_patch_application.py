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
    configure_line = next(
        line.strip() for line in lines
        if "--with-shared-modules=pdb_tdbsam" in line
    )
    mkdir_line = next(line.strip() for line in lines if "mkdir -p bin" in line)

    loop_start = next(
        index for index, line in enumerate(lines)
        if line.strip().startswith("found_patch=no;")
    )
    loop_end = next(
        index for index in range(loop_start, len(lines))
        if '"$$found_patch" = yes' in lines[index] and "exit 1" in lines[index]
    )
    patch_loop = [line.strip() for line in lines[loop_start:loop_end + 1]]

    assert any('[ -f "$$patch_file" ] || continue;' in line for line in patch_loop), (
        "patch-file existence check must survive GNU Make expansion"
    )
    assert any(
        'patch -d $(SRC_DIR) -r - -N -p1 < "$$patch_file" || exit 1;' in line
        for line in patch_loop
    ), "patch input must use the escaped shell loop variable"
    assert any(
        '[ "$$found_patch" = yes ] || exit 1;' in line for line in patch_loop
    ), "the non-empty patch-series check must survive GNU Make expansion"
    assert not any("cat patches/*.patch | patch" in line for line in lines)

    for label, line in (
        ("tar extraction", tar_line),
        ("patch loop", patch_loop[-1]),
        ("configure", configure_line),
        ("build directory creation", mkdir_line),
    ):
        assert "|| exit 1;" in line, (
            f"Samba {label} failure is not propagated: {line}"
        )

    # Run the exact extracted patch loop through GNU Make. Executing the shell
    # text directly would miss Make consuming one-character dollar variables.
    tab = chr(9)
    slash = chr(92)
    newline = chr(10)
    make_recipe = [
        "SRC_DIR := samba-3.6.25",
        ".PHONY: check",
        "check:",
        tab + "( " + slash,
    ]
    make_recipe.extend(tab + tab + line for line in patch_loop)
    make_recipe.extend([
        tab + tab + ": > configure.calls; " + slash,
        tab + ")",
    ])

    with tempfile.TemporaryDirectory(prefix="samba-patch-make-expansion-") as tmp:
        root = Path(tmp)
        (root / "patches").mkdir()
        fixture_patch = root / "patches" / "fixture.patch"
        fixture_patch.write_text("fixture" + newline, encoding="utf-8")
        (root / "samba-3.6.25").mkdir()

        fake_bin = root / "fake-bin"
        fake_bin.mkdir()
        fake_patch = fake_bin / "patch"
        fake_patch.write_text(
            "#!/bin/sh" + newline
            + "printf called >> patch.calls" + newline
            + 'if [ "$PATCH_FAIL" = 1 ]; then exit 23; fi' + newline
            + "exit 0" + newline,
            encoding="utf-8",
        )
        fake_patch.chmod(0o755)
        makefile = root / "patch-loop.mk"
        makefile.write_text(newline.join(make_recipe) + newline, encoding="utf-8")

        env = os.environ.copy()
        env["PATH"] = str(fake_bin) + os.pathsep + env.get("PATH", "")
        command = ["make", "-f", str(makefile), "check"]

        # Success proves both $$patch_file and $$found_patch survive Make
        # expansion and the selected patch is actually passed to the stub.
        env["PATCH_FAIL"] = "0"
        result = subprocess.run(
            command, cwd=root, env=env, text=True,
            capture_output=True, check=False,
        )
        assert result.returncode == 0, result.stdout + result.stderr
        assert (root / "patch.calls").read_text(encoding="utf-8") == "called"
        assert (root / "configure.calls").exists()

        # A nonzero patch status must abort before the configure continuation.
        (root / "patch.calls").unlink()
        (root / "configure.calls").unlink()
        env["PATCH_FAIL"] = "1"
        result = subprocess.run(
            command, cwd=root, env=env, text=True,
            capture_output=True, check=False,
        )
        assert result.returncode != 0, (
            "failing patch command did not fail the GNU Make recipe"
        )
        assert (root / "patch.calls").read_text(encoding="utf-8") == "called", (
            "the failing patch stub was not invoked; Make variable expansion is wrong"
        )
        assert not (root / "configure.calls").exists(), (
            "configuration continued after a patch failure"
        )

        # An empty patch series must fail closed rather than configuring an
        # unpacked vendor tree without any of the required patch set.
        (root / "patch.calls").unlink()
        fixture_patch.unlink()
        env["PATCH_FAIL"] = "0"
        result = subprocess.run(
            command, cwd=root, env=env, text=True,
            capture_output=True, check=False,
        )
        assert result.returncode != 0, "empty patch series unexpectedly succeeded"
        assert not (root / "patch.calls").exists()
        assert not (root / "configure.calls").exists()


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
