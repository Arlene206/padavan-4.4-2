#!/usr/bin/env python3
"""Source contract for MTD storage save error propagation."""
from pathlib import Path
import re

ROOT = Path(__file__).resolve().parents[1]
source = (ROOT / "trunk/user/scripts/files/sbin/mtd_storage.sh").read_text()
test = (ROOT / "trunk/user/scripts/tests/mtd_storage_save_retry.sh").read_text()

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
assert cli.index('func_tarb') < cli.index('func_save')
print("MTD storage save status propagation contract: PASS")