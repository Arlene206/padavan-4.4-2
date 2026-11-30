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
assert "local fsz hash_tmp save_status=0" in save
assert 'if ! rm -f "$tbz" "$hash_tmp"; then' in save
assert 'save_status=1' in save
assert 'return "$save_status"' in save
assert save.rstrip().endswith('return "$save_status"'), "cleanup must not overwrite the MTD save result"
assert "result=1" not in save, "func_save must use its own status accumulator"
assert 'MTD_WRITE_FAIL=1 run_mtd save' in test
assert 'MTD failure unexpectedly succeeded' in test
assert 'MTD storage save retry regression: PASS' in test

cli = source.split('save)', 1)[1].split(';;', 1)[0]
assert cli.index('func_tarb') < cli.index('func_save')
print("MTD storage save status propagation contract: PASS")