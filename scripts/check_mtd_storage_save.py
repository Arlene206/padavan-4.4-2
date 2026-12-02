#!/usr/bin/env python3
"""Source contract for MTD storage save error propagation."""
from pathlib import Path
import re

ROOT = Path(__file__).resolve().parents[1]
source = (ROOT / "trunk/user/scripts/files/sbin/mtd_storage.sh").read_text()
test = (ROOT / "trunk/user/scripts/tests/mtd_storage_save_retry.sh").read_text()
load_test = (ROOT / "trunk/user/scripts/tests/mtd_storage_load_transaction.sh").read_text()
backup_test = (ROOT / "trunk/user/scripts/tests/mtd_storage_backup_failure.sh").read_text()

match = re.search(r"(?ms)^func_save\(\)\n\{(.*?)^\}\s*$", source)
if match is None:
    match = re.search(r"(?ms)^func_save\(\)\n\{(.*?)^\}\n", source)
assert match is not None, "func_save() definition missing"
save = match.group(1)
assert "local fsz hash_tmp" in save
assert 'if ! rm -f "$tbz" "$hash_tmp"; then' in save
assert 'result=1' in save
assert 'return "$result"' in save
assert save.rstrip().endswith('return "$result"'), "cleanup must not overwrite the MTD save result"
assert 'hash_tmp="${hsh}.tmp.' + chr(36) * 2 + '"' in save, "hash staging name must be unique per process"
assert "local fsz hash_tmp save_status=0" not in save
assert "save_status" not in save, "helper and CLI must share the global result contract"
assert 'MTD_WRITE_FAIL=1 run_mtd save' in test
assert 'MTD failure unexpectedly succeeded' in test
assert 'MTD storage save retry regression: PASS' in test

cli = source.split('save)', 1)[1].split(';;', 1)[0]
assert 'if [ -e "$slk" ] || [ -L "$slk" ]; then' in cli
assert cli.index('if [ -e "$slk" ] || [ -L "$slk" ]; then') < cli.index('func_get_mtd')
assert cli.index('func_tarb') < cli.index('func_save')
assert "dangling storage save-lock symlink was ignored" in test
assert "directory storage save-lock marker was ignored" in test

load_match = re.search(r"(?ms)^func_load\(\)\n\{(.*?)^\}\s*$", source)
if load_match is None:
    load_match = re.search(r"(?ms)^func_load\(\)\n\{(.*?)^\}\n", source)
assert load_match is not None, "func_load() definition missing"
load = load_match.group(1)
assert "local load_max_blocks=16384" in load
assert 'ulimit -f "$load_max_blocks"' in load
assert load.count("func_mtd_partition_is_erased") == 2
assert '[ -L "$load_storage/start_script.sh" ] || [ ! -f "$load_storage/start_script.sh" ];' in load
assert "Invalid start_script.sh in MTD storage archive" in load
assert "MTD archive without start_script.sh unexpectedly loaded" in load_test
assert "MTD archive with symlinked start_script.sh unexpectedly loaded" in load_test
assert 'cmp -s "$mtd_part_dev" "$erased_tmp"' in source
assert 'bs="$mtd_part_size" count=1' in source
assert "BZCAT_OVERSIZE=1" in load_test
assert "corrupt non-empty MTD unexpectedly loaded" in load_test
assert "only this exact state may release the lock" in load_test
assert 'while IFS= read -r mtd_read_arg; do' in load_test
assert '[ "$mtd_read_arg" = "$sandbox/mtdblock100" ]' in load_test
assert '[ "$mtd_read_arg" = "$sandbox/mtdblock10" ]' in load_test
assert 'grep -Fqx "$sandbox/mtdblock100"' not in load_test

backup_match = re.search(r"(?ms)^func_backup\(\)\n\{(.*?)^\}\s*$", source)
if backup_match is None:
    backup_match = re.search(r"(?ms)^func_backup\(\)\n\{(.*?)^\}\n", source)
assert backup_match is not None, "func_backup() definition missing"
backup = backup_match.group(1)
assert 'if ! rm -f "$tmp"; then' in backup
assert 'Cannot remove verified temporary tarball: $tmp' in backup
assert 'result=1' in backup and 'return "$result"' in backup
assert backup.rstrip().endswith('return 0'), "successful cleanup must retain the normal success path"
assert "RM_STORAGE_TAR_FAIL_ON=2" in backup_test
assert "backup cleanup failure unexpectedly reported success" in backup_test
assert "backup retry after cleanup failure did not recover" in backup_test
assert "MTD storage backup cleanup failure and retry regression: PASS" in backup_test

print("MTD storage save/backup status propagation contract: PASS")