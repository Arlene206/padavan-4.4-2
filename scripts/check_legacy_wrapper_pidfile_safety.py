#!/usr/bin/env python3
"""Prevent stale-pidfile signals and plaintext credential exposure in legacy wrappers."""
from pathlib import Path
import re

ROOT = Path(__file__).resolve().parents[1]
SOURCES = (
    ROOT / "trunk/user/scutclient/scripts/scutclient.sh",
    ROOT / "trunk/user/mentohust/scripts/mentohust.sh",
)
TEST = ROOT / "scripts/tests/legacy_wrapper_pidfile_safety.sh"

for source in SOURCES:
    content = source.read_text()
    if "pidfile" in content or re.search(r"\bkill\s+-9\b", content):
        raise SystemExit(
            "legacy wrapper pidfile safety: FAIL: unsafe stale PID handling remains in "
            + str(source.relative_to(ROOT))
        )

pidfile_source = (ROOT / "trunk/user/shared/src/shutils.c").read_text()
pidfile_policy = (ROOT / "trunk/user/shared/src/shutils_pidfile_policy.h").read_text()
pidfile_test = (ROOT / "trunk/user/shared/tests/shutils_pidfile_open.c").read_text()
if "#include <sys/stat.h>" not in pidfile_policy:
    raise SystemExit("legacy pidfile open: FAIL: metadata policy header is not self-contained")
if "shutils_pidfile_metadata_is_safe(&st, geteuid())" not in pidfile_source:
    raise SystemExit("legacy pidfile open: FAIL: privileged signalling skips owner/metadata validation")
for token in ("(status->st_mode & S_IFMT) == S_IFREG", "status->st_uid == owner", "status->st_nlink == 1", "(status->st_mode & 022) == 0"):
    if token not in pidfile_policy:
        raise SystemExit("legacy pidfile open: FAIL: owner/mode/link policy missing: " + token)
if "metadata_policy_rejects_unsafe_files" not in pidfile_test:
    raise SystemExit("legacy pidfile open regression: FAIL: unsafe metadata cases are not tested")
if "fd = shutils_pidfile_open(pidfile);" not in pidfile_source:
    raise SystemExit("legacy pidfile open: FAIL: production helper does not use the no-follow path")
if "shutils_pidfile_path_matches(pidfile, &st)" not in pidfile_source:
    raise SystemExit("legacy pidfile signalling: FAIL: path identity is not revalidated before signal")
for token in ("lstat(pidfile, &path_status)", "path_status.st_dev != opened->st_dev",
              "path_status.st_ino != opened->st_ino",
              "shutils_pidfile_metadata_is_safe(&path_status, opened->st_uid)"):
    if token not in pidfile_policy:
        raise SystemExit("legacy pidfile signalling: FAIL: path identity policy missing: " + token)
if "pidfile_path_revalidation_rejects_replacements" not in pidfile_test:
    raise SystemExit("legacy pidfile signalling regression: FAIL: path replacement coverage missing")
if "O_NOFOLLOW" not in pidfile_policy or "O_NONBLOCK" not in pidfile_policy:
    raise SystemExit("legacy pidfile open: FAIL: symlink/FIFO-safe flags are missing")
if "O_CLOEXEC" not in pidfile_policy:
    raise SystemExit("legacy pidfile open: FAIL: privileged descriptor is inheritable across exec")
if "fcntl(fd, F_GETFD)" not in pidfile_test or "FD_CLOEXEC" not in pidfile_test:
    raise SystemExit("legacy pidfile open regression: FAIL: close-on-exec flag is not tested")
for marker in (
    "regular_pidfile_opens",
    "symlink_pidfile_is_rejected",
    "errno == ELOOP",
    "shutils_pidfile_open",
):
    if marker not in pidfile_test:
        raise SystemExit("legacy pidfile open regression: FAIL: missing " + marker)

mentohust = SOURCES[1].read_text()
if "mktemp" in mentohust:
    raise SystemExit("MentoHUST credential security: FAIL: runtime still depends on disabled BusyBox mktemp")
for token in (
    "umask 077",
    "CONFIG_MKTEMP is disabled in the firmware BusyBox configuration",
    'conf_stage_candidate="$conf_dir/.$conf_base.stage.$.$conf_stage_attempt"',
    'if (umask 077; mkdir "$conf_stage_candidate" 2>/dev/null); then',
    'conf_tmp="$conf_stage_dir/$conf_base"',
    'chmod 700 "$conf_stage_dir"',
    'chmod 600 "$conf_tmp"',
    'mv -f "$conf_tmp" "$conf_file"',
    'func_cleanup_private_config_stage "$conf_tmp" "$conf_stage_dir"',
    'chmod 600 "$conf_tmp"',
    'mv -f "$conf_tmp" "$conf_file"',
    'func_restrict_private_config "$bin_conf_file"',
    'if [ -L "$conf_file" ] || [ -d "$conf_file" ]; then',
    'case "$value" in',
    'newline=${newline%x}',
):
    if token not in mentohust:
        raise SystemExit(f"MentoHUST credential security: FAIL: missing private publication contract {token}")
if "sed -i" in mentohust:
    raise SystemExit("MentoHUST credential security: FAIL: unsafe sed-based config interpolation remains")

test = TEST.read_text()
for marker in (
    "2147483647",
    "scutclient wrapper consumed or rewrote",
    "mentohust wrapper consumed or rewrote",
    'MENTOHUST_TEST_BINARY="$TEST_BIN/bin_mentohust"',
    'sed "s|/usr/bin/bin_mentohust|$MENTOHUST_TEST_BINARY|g"',
    'sh "$MENTOHUST_TEST_SOURCE" start',
    "generated MentoHUST credentials are not stored mode 0600",
    "existing MentoHUST config permissions were not restricted",
    "MentoHUST accepted a symlink config destination",
    "MentoHUST accepted a line-break-bearing setting",
    "MentoHUST accepted a carriage-return-bearing setting",
    r"printf 'invalid-secret\rInjected=1'",
    "SCUTClient credentials appeared in process argv",
    "SCUTClient accepted an unconsumed private credential file",
    "SCUTClient accepted a newline-bearing password",
    "SCUTClient accepted a carriage-return-bearing password",
    "Legacy wrappers preserve stale-pidfile safety and SCUTClient/MentoHUST credential confidentiality",
):
    if marker not in test:
        raise SystemExit(f"legacy wrapper security: FAIL: missing regression marker {marker}")

scutclient = SOURCES[0].read_text()
credentials_source = (ROOT / "trunk/user/scutclient/patches/scutclient_credentials.c").read_text()
credentials_patch = (ROOT / "trunk/user/scutclient/patches/0001-private-credentials-file.patch").read_text()
scutclient_makefile = (ROOT / "trunk/user/scutclient/Makefile").read_text()
for token in (
    'scutclient_tmp_candidate="$scutclient_tmp_root/.scutclient-auth.$$.$scutclient_tmp_attempt"',
    'if mkdir "$scutclient_tmp_candidate" 2>/dev/null; then',
    'if [ $((scutclient_tmp_root_mode_value & 0022)) -ne 0 ] &&',
    'if ! (set -C; : > "$scutclient_credentials_file") 2>/dev/null; then',
    'chmod 700 "$scutclient_credentials_dir"',
    'chmod 600 "$scutclient_credentials_file"',
    'printf \'username=%s\\npassword=%s\\n\'',
    '--credentials-file "$scutclient_credentials_file"',
    'func_wait_credentials_consumed',
    "trap 'func_credentials_cleanup' 0",
    'scutclient_cr=$(printf \'\\r\')',
):
    if token not in scutclient:
        raise SystemExit(f"SCUTClient credential security: FAIL: missing wrapper contract {token}")
if "mktemp" in scutclient:
    raise SystemExit("SCUTClient credential security: FAIL: runtime still depends on disabled mktemp")

status_writer = (ROOT / "trunk/user/scutclient/scripts/scutclient_status_file.sh").read_text()
for token in (
    'tmp_candidate="$status_dir/.scutclient-status.$$.$tmp_attempt"',
    'if (set -C; : > "$tmp_candidate") 2>/dev/null; then',
    'mv -f "$tmp_file" "$status_file"',
    'chmod 600 "$tmp_file"',
):
    if token not in status_writer:
        raise SystemExit(f"SCUTClient status publisher: FAIL: missing atomic private staging contract {token}")
if "mktemp" in status_writer:
    raise SystemExit("SCUTClient status publisher: FAIL: runtime still depends on disabled mktemp")

if '-u "$scutclient_username_value" -p "$scutclient_password_value"' in scutclient:
    raise SystemExit("SCUTClient credential security: FAIL: plaintext credentials remain in process argv")
if "mktemp" in scutclient:
    raise SystemExit("SCUTClient credential security: FAIL: production wrapper depends on disabled BusyBox mktemp")

status_writer = (ROOT / "trunk/user/scutclient/scripts/scutclient_status_file.sh").read_text()
for token in (
    "tmp_attempt=0",
    'tmp_candidate="$status_dir/.scutclient-status.$$.$tmp_attempt"',
    '(set -C; : > "$tmp_candidate") 2>/dev/null',
    'chmod 600 "$tmp_file"',
    'mv -f "$tmp_file" "$status_file"',
):
    if token not in status_writer:
        raise SystemExit(f"SCUTClient status hook: FAIL: missing atomic staging contract {token}")
if "mktemp" in status_writer:
    raise SystemExit("SCUTClient status hook: FAIL: production hook depends on disabled BusyBox mktemp")

for token in (
    "O_NOFOLLOW",
    "O_DIRECTORY",
    "AT_SYMLINK_NOFOLLOW",
    "openat(dirfd, basename",
    "fstatat(dirfd, basename",
    "unlinkat(dirfd, basename",
    "(directory_stat.st_mode & 07777) != 0700",
    "fstat(fd, &opened_stat)",
    "S_ISREG(opened_stat.st_mode)",
    "opened_stat.st_uid != geteuid()",
    "(opened_stat.st_mode & 07777) != 0600",
    "opened_stat.st_nlink != 1",
    "fstatat(dirfd, basename, &path_stat, AT_SYMLINK_NOFOLLOW)",
    "unlinkat(dirfd, basename, 0)",
    "SCUTCLIENT_CREDENTIALS_MAX 4096",
    "private parent directory",
    'memcmp(buffer, "username=",',
    'memcmp(pass_start, "password=",',
):
    if token not in credentials_source:
        raise SystemExit(f"SCUTClient credential parser: FAIL: missing private-file validation {token}")
for token in (
    '{"credentials-file", required_argument, NULL, \'F\'}',
    "scutclient_load_credentials_file(credentials_file, &UserName, &Password)",
    "src/scutclient_credentials.c",
):
    if token not in credentials_patch:
        raise SystemExit(f"SCUTClient upstream overlay: FAIL: missing patch contract {token}")
if not all(token in scutclient_makefile for token in (
    "apply_credentials_overlay: extract_test",
    "config_test: apply_credentials_overlay",
    "patch -d $(SRC_NAME) -p1",
    "scutclient_credentials.c",
)):
    raise SystemExit("SCUTClient package integration: FAIL: overlay is not applied before configuration")

print("Legacy wrapper stale-pidfile and SCUTClient/MentoHUST credential security contracts: PASS")
