#!/usr/bin/env python3
"""Regression for the SQLite cross-configure option set."""

from pathlib import Path
import subprocess

ROOT = Path(__file__).resolve().parents[2]
MAKEFILE = ROOT / "trunk/libs/libsqlite/Makefile"
FILTER = "CONFIGURE_ARGS := $(filter-out --target=%,$(CONFIGURE_ARGS))"


def main() -> None:
    source = MAKEFILE.read_text()
    package_include = source.index("include $(INCLUDE_DIR)/package.mk")
    filter_position = source.index(FILTER)
    package_args = source.index("CONFIGURE_ARGS +=")
    assert package_include < filter_position < package_args, (
        "SQLite must remove the generic --target option after package.mk "
        "sets CONFIGURE_ARGS and before package-specific options are appended"
    )

    fixture = """CONFIGURE_ARGS = --target=mipsel-linux --host=mipsel-linux --build=x86_64-pc-linux-gnu --disable-dependency-tracking
CONFIGURE_ARGS := $(filter-out --target=%,$(CONFIGURE_ARGS))
CONFIGURE_ARGS += --disable-readline --disable-debug
.PHONY: print-configure-args
print-configure-args:
\t@printf '%s\\n' '$(CONFIGURE_ARGS)'
"""
    result = subprocess.run(
        ["make", "--no-print-directory", "-f", "-", "print-configure-args"],
        input=fixture,
        text=True,
        capture_output=True,
        check=False,
    )
    assert result.returncode == 0, result.stderr
    args = result.stdout.split()
    assert "--target=mipsel-linux" not in args, args
    assert "--host=mipsel-linux" in args, args
    assert "--build=x86_64-pc-linux-gnu" in args, args
    assert "--disable-readline" in args and "--disable-debug" in args, args
    print("SQLite configure keeps host/build cross flags and drops unsupported --target: PASS")


if __name__ == "__main__":
    main()
