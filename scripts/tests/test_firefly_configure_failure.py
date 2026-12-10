#!/usr/bin/env python3
"""Guard Firefly's Autoconf dependency failures from becoming false successes."""

from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
CONFIGURE_IN = ROOT / "trunk/user/firefly/mt-daapd-svn/configure.in"
CONFIGURE = ROOT / "trunk/user/firefly/mt-daapd-svn/configure"
FIREFLY_MAKE = ROOT / "trunk/user/firefly/Makefile"

CHECKS = (
    ("id3tag", "id3_file_open", "no libid3tag. Try --with-id3tag=dir"),
    ("gdbm", "gdbm_open", "Must have gdbm libraries installed"),
    ("ssl", "SSL_library_init", "Must have openssl libraries installed"),
    ("sqlite", "sqlite_open", "Must have sqlite libraries installed"),
    ("sqlite3", "sqlite3_open", "Must have sqlite3 libraries installed"),
    ("ogg", "ogg_sync_init", "Must have libogg for Ogg/Vorbis support"),
    ("vorbisfile", "ov_open", "Must have libvorbisfile for Ogg/Vorbis support"),
)

configure_in = CONFIGURE_IN.read_text()
configure = CONFIGURE.read_text()
firefly_make = FIREFLY_MAKE.read_text()

for library, symbol, message in CHECKS:
    if library == "id3tag":
        expected = (
            f"AC_CHECK_LIB({library},{symbol},,"
            f"[AC_MSG_ERROR([{message}])],[-lz])"
        )
    else:
        expected = (
            f"AC_CHECK_LIB({library},{symbol},,"
            f"[AC_MSG_ERROR([{message}])])"
        )
    if expected not in configure_in:
        raise SystemExit(
            f"Firefly configure contract: FAIL: {library} failure is not fatal"
        )

    failure = f"error: {message}"
    offset = configure.find(failure)
    if offset < 0 or "(exit 1); exit 1;" not in configure[offset:offset + 500]:
        raise SystemExit(
            f"Firefly configure contract: FAIL: generated {library} failure is not non-zero"
        )
    if f'echo "{message}";exit' in configure:
        raise SystemExit(
            f"Firefly configure contract: FAIL: generated {library} uses status of echo"
        )

# zlib is a dependent library of libid3tag, so it must follow -lid3tag in the
# link probe (the fifth AC_CHECK_LIB argument), not precede it in CFLAGS.
if "AC_CHECK_LIB(id3tag,id3_file_open,,[AC_MSG_ERROR([no libid3tag. Try --with-id3tag=dir])],[-lz])" not in configure_in:
    raise SystemExit("Firefly configure contract: FAIL: zlib is not ordered after libid3tag")
if 'CFLAGS="$CFLAGS -lz"' in configure_in or "CFLAGS=$oldcflags" in configure_in:
    raise SystemExit("Firefly configure contract: FAIL: zlib is incorrectly passed through CFLAGS")
if 'LIBS="-lid3tag -lz $LIBS"' not in configure:
    raise SystemExit("Firefly configure contract: FAIL: generated link probe puts zlib after libid3tag")
if 'CFLAGS="$CFLAGS -lz"' in configure or "CFLAGS=$oldcflags" in configure:
    raise SystemExit("Firefly configure contract: FAIL: generated configure retains the old CFLAGS workaround")

# The checked-in generated configure retains legacy dependency probes that
# are disabled in configure.in; they must also terminate non-zero if reached.
LEGACY_CHECKS = (
    "Must have libvorbis for Ogg/Vorbis support",
    "Must have libFLAC for FLAC support",
)
for message in LEGACY_CHECKS:
    failure = f"error: {message}"
    offset = configure.find(failure)
    if offset < 0 or "(exit 1); exit 1;" not in configure[offset:offset + 500]:
        raise SystemExit(
            f"Firefly configure contract: FAIL: legacy probe {message!r} is not fatal"
        )
    if f'echo "{message}";exit' in configure:
        raise SystemExit(
            f"Firefly configure contract: FAIL: legacy probe {message!r} can return success"
        )

# A stale config_done marker must not suppress regeneration if Makefile vanished.
if '[ -f ./config_done ] && [ -f "$(SRC_NAME)/Makefile" ]' not in firefly_make:
    raise SystemExit("Firefly configure contract: FAIL: config_done is trusted without Makefile")
if '$(MAKE) configure && test -f "$(SRC_NAME)/Makefile" && touch config_done;' not in firefly_make:
    raise SystemExit("Firefly configure contract: FAIL: configure success lacks Makefile postcondition")
if 'rm -f ./config_done;' not in firefly_make:
    raise SystemExit("Firefly configure contract: FAIL: stale config_done is not cleared before retry")

print("Firefly configure dependency failures and Makefile postcondition: PASS")
