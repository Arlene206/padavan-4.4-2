#!/usr/bin/env python3
"""Source contract for MTD storage save error propagation."""
from pathlib import Path
import re

ROOT = Path(__file__).resolve().parents[1]
source = (ROOT / "trunk/user/scripts/files/sbin/mtd_storage.sh").read_text()
test = (ROOT / "trunk/user/scripts/tests/mtd_storage_save_retry.sh").read_text()
load_test = (ROOT / "trunk/user/scripts/tests/mtd_storage_load_transaction.sh").read_text()
backup_test = (ROOT / "trunk/user/scripts/tests/mtd_storage_backup_failure.sh").read_text()
restore_test = (ROOT / "trunk/user/scripts/tests/mtd_storage_restore_transaction.sh").read_text()
assert "RESTORE_FAIL_RM_PATH" in restore_test
assert "restore archive cleanup failure unexpectedly reported success" in restore_test
assert "restore extraction cleanup failure unexpectedly reported success" in restore_test
archive_path_header = (ROOT / "trunk/user/busybox/busybox-1.24.x/archival/libarchive/safe_extract_path.h").read_text()
archive_path_test = (ROOT / "trunk/user/busybox/busybox-1.24.x/archival/libarchive/tests/safe_extract_path.c").read_text()
archive_extract_source = (ROOT / "trunk/user/busybox/busybox-1.24.x/archival/libarchive/data_extract_all.c").read_text()
mtd_writer = (ROOT / "trunk/user/mtd_write/src/mtd.c").read_text()
mtd_parse_header = (ROOT / "trunk/user/mtd_write/src/mtd_parse_size_policy.h").read_text()
mtd_parse_test = (ROOT / "trunk/user/mtd_write/tests/mtd_parse_size_policy.c").read_text()
mtd_read_header = (ROOT / "trunk/user/mtd_write/src/mtd_image_read.h").read_text()
mtd_io_retry_header = (ROOT / "trunk/user/mtd_write/src/mtd_io_retry_policy.h").read_text()
mtd_destructive_ioctl_test = (ROOT / "trunk/user/mtd_write/tests/mtd_destructive_ioctl_policy.c").read_text()
mtd_read_test = (ROOT / "trunk/user/mtd_write/tests/mtd_image_read.c").read_text()
mtd_seek_header = (ROOT / "trunk/user/mtd_write/src/mtd_seek_policy.h").read_text()
mtd_seek_test = (ROOT / "trunk/user/mtd_write/tests/mtd_seek_policy.c").read_text()
mtd_erase_header = (ROOT / "trunk/user/mtd_write/src/mtd_erase_blocks.h").read_text()
mtd_erase_test = (ROOT / "trunk/user/mtd_write/tests/mtd_erase_blocks.c").read_text()
mtd_rollover_header = (ROOT / "trunk/user/mtd_write/src/mtd_rollover_policy.h").read_text()
mtd_rollover_test = (ROOT / "trunk/user/mtd_write/tests/mtd_rollover_policy.c").read_text()
mtd_write_all_header = (ROOT / "trunk/user/mtd_write/src/mtd_write_all.h").read_text()
mtd_write_all_test = (ROOT / "trunk/user/mtd_write/tests/mtd_write_all.c").read_text()
mtd_jffs2 = (ROOT / "trunk/user/mtd_write/src/jffs2.c").read_text()
mtd_jffs2_io_header = (ROOT / "trunk/user/mtd_write/src/mtd_jffs2_io.h").read_text()
mtd_jffs2_io_test = (ROOT / "trunk/user/mtd_write/tests/mtd_jffs2_io.c").read_text()
mtd_unlock_header = (ROOT / "trunk/user/mtd_write/src/mtd_unlock_policy.h").read_text()
mtd_unlock_test = (ROOT / "trunk/user/mtd_write/tests/mtd_unlock_policy.c").read_text()
mtd_dump_header = (ROOT / "trunk/user/mtd_write/src/mtd_dump_policy.h").read_text()
mtd_dump_test = (ROOT / "trunk/user/mtd_write/tests/mtd_dump_policy.c").read_text()
mtd_verify_header = (ROOT / "trunk/user/mtd_write/src/mtd_verify_policy.h").read_text()
mtd_verify_test = (ROOT / "trunk/user/mtd_write/tests/mtd_verify_policy.c").read_text()
mtd_fixup_header = (ROOT / "trunk/user/mtd_write/src/mtd_fixup_policy.h").read_text()
mtd_fixup_test = (ROOT / "trunk/user/mtd_write/tests/mtd_fixup_policy.c").read_text()
mtd_strdup_header = (ROOT / "trunk/user/mtd_write/src/mtd_strdup_policy.h").read_text()
mtd_strdup_test = (ROOT / "trunk/user/mtd_write/tests/mtd_strdup_policy.c").read_text()
mtd_geometry_header = (ROOT / "trunk/user/mtd_write/src/mtd_geometry_policy.h").read_text()
mtd_offset_header = (ROOT / "trunk/user/mtd_write/src/mtd_write_offset_policy.h").read_text()
mtd_offset_test = (ROOT / "trunk/user/mtd_write/tests/mtd_write_offset_policy.c").read_text()
mtd_geometry_test = (ROOT / "trunk/user/mtd_write/tests/mtd_geometry_policy.c").read_text()
mtd_type_header = (ROOT / "trunk/user/mtd_write/src/mtd_type_policy.h").read_text()
mtd_write_cleanup_header = (ROOT / "trunk/user/mtd_write/src/mtd_write_cleanup_policy.h").read_text()
mtd_write_cleanup_test = (ROOT / "trunk/user/mtd_write/tests/mtd_write_cleanup_policy.c").read_text()
mtd_close_result_header = (ROOT / "trunk/user/mtd_write/src/mtd_close_result_policy.h").read_text()
mtd_close_result_test = (ROOT / "trunk/user/mtd_write/tests/mtd_close_result_policy.c").read_text()
mtd_buffer_header = (ROOT / "trunk/user/mtd_write/src/mtd_buffer_policy.h").read_text()
mtd_buffer_test = (ROOT / "trunk/user/mtd_write/tests/mtd_buffer_policy.c").read_text()
mtd_type_test = (ROOT / "trunk/user/mtd_write/tests/mtd_type_policy.c").read_text()
mtd_workflow = (ROOT / ".github/workflows/mtd-storage-save-retry.yml").read_text()
xy_workflow = (ROOT / ".github/workflows/xy-c1-firmware-validation.yml").read_text()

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
assert 'if ! (ulimit -f "$load_max_blocks" && tar xf "$tmp" -C "$load_storage" 2>/dev/null); then' in load
assert "Unable to extract bounded storage archive" in load
assert load.count("func_mtd_partition_is_erased") == 2
assert '[ -L "$load_storage/start_script.sh" ] || [ ! -f "$load_storage/start_script.sh" ];' in load
assert "Invalid start_script.sh in MTD storage archive" in load
assert "MTD archive without start_script.sh unexpectedly loaded" in load_test
assert "MTD archive with symlinked start_script.sh unexpectedly loaded" in load_test
assert 'cmp -s "$mtd_part_dev" "$erased_tmp"' in source
assert 'bs="$mtd_part_size" count=1' in source
assert "BZCAT_OVERSIZE=1" in load_test
assert "TAR_OVERSIZE=1" in load_test
assert "TAR_LIMIT_LOG" in load_test
assert "MTD load extracted a tar member larger than the per-file limit" in load_test
assert '[ "$tar_file_limit" = "16384" ]' in load_test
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

writer_body_start = mtd_writer.index("mtd_write(int imagefd")
writer_start = mtd_writer.rfind("static int", 0, writer_body_start)
writer_end = mtd_writer.index("static void usage", writer_body_start)
writer = mtd_writer[writer_start:writer_end]
image_check_start = mtd_writer.index("static int\nimage_check(")
image_check_end = mtd_writer.index("\nstatic int", image_check_start + 10)
image_check_source = mtd_writer[image_check_start:image_check_end]
assert '#include "mtd_image_read.h"' in mtd_writer
assert "mtd_image_read_block(read, imagefd, buf" in writer
assert "mtd_image_read_exact_prefix(read, imagefd, buf" in image_check_source
assert "if (read_status < 0)" in image_check_source
assert "image_status < 0" in mtd_writer
assert "image_status == 0 && !force" in mtd_writer
assert "image_fd = mtd_image_open_regular_file(open, fstat, close, filename)" in mtd_writer
assert "imagefd = mtd_image_open_regular_file(open, fstat, close, argv[1])" in mtd_writer
assert "image_fd = open(filename, O_RDONLY)" not in mtd_writer
assert "imagefd = open(argv[1], O_RDONLY)" not in mtd_writer
assert "mtd_image_open_regular_file" in mtd_read_header
assert "O_RDONLY | O_NONBLOCK" in mtd_read_header
assert "S_ISREG(status.st_mode)" in mtd_read_header
assert "persistent image open EINTR was not bounded" in mtd_read_test
assert "non-regular image input was accepted" in mtd_read_test
assert "image fstat failure was hidden by descriptor cleanup" in mtd_read_test
assert "read_prefix_interrupted_then_short" in mtd_read_test
assert "read_prefix_partial_then_error" in mtd_read_test
assert "if (read_status < 0)" in writer and "return -1;" in writer
assert "if (close(fd) < 0 && fixup_status == 0)" in writer
assert "if (fixup_status < 0)" in writer
assert "if (mtd_write(imagefd, device, fis_layout, part_offset) < 0)" in mtd_writer
assert "command_status = 1;" in mtd_writer
assert "if (boot && command_status == 0)" in mtd_writer
assert "return command_status;" in mtd_writer
assert "mtd_io_should_retry(&interruptions, 1)" in mtd_read_header
assert "#define MTD_IO_MAX_INTERRUPTS 8U" in mtd_io_retry_header
assert "if (*interruptions >= MTD_IO_MAX_INTERRUPTS)" in mtd_io_retry_header
for retry_header in (mtd_read_header, mtd_dump_header, mtd_write_all_header,
                     mtd_verify_header, mtd_jffs2_io_header, mtd_rollover_header):
    assert "mtd_io_should_retry" in retry_header, "missing bounded MTD retry policy"
for retry_header in (mtd_read_header, mtd_dump_header, mtd_write_all_header,
                     mtd_verify_header, mtd_rollover_header):
    assert "mtd_io_retry_progress(&interruptions)" in retry_header, "missing retry budget reset after progress"
assert "memset(buffer + *buffer_length, 0xff" in mtd_read_header
assert "return -1;" in mtd_read_header
assert '#include "mtd_parse_size_policy.h"' in mtd_writer
assert "mtd_parse_nonnegative_int(optarg, &jffs2_skip_bytes)" in mtd_writer
for variable in ("part_offset", "dump_len", "offset", "data_size"):
    assert "mtd_parse_size(optarg, &" + variable + ")" in mtd_writer
assert "strtoul(optarg" not in mtd_writer
assert "*first == '-'" in mtd_parse_header
assert "*end !=" in mtd_parse_header
assert "(unsigned long)(size_t)parsed != parsed" in mtd_parse_header
assert "parsed > (size_t)INT_MAX" in mtd_parse_header
for token in (
    '"12junk"', '"-1"', '" -1"', '"08"', '"0x"', '"12 "',
    "unsigned-long overflow was not rejected",
    "integer overflow or truncation was accepted",
    "MTD numeric argument parsing regression: PASS",
):
    assert token in mtd_parse_test, "MTD numeric parser regression misses " + token
for token in (
    "read_partial_then_eio",
    "read_eio",
    "read_interrupted_then_short_eof",
    "read_empty_eof",
    "persistent MTD image read interruption was not bounded",
    "persistent MTD image EAGAIN loop was not bounded",
    "image header retry budget was not reset after progress",
    "MTD image read failure propagation regression: PASS",
):
    assert token in mtd_read_test, "MTD writer regression misses " + token

assert '#include "mtd_seek_policy.h"' in mtd_writer
assert "mtd_seek_absolute(lseek, fd, part_offset)" in writer
assert "mtd_seek_relative(lseek, fd, (off_t)erasesize)" in writer
assert "errno = EOVERFLOW;" in mtd_seek_header
assert "actual != target" in mtd_seek_header
assert "mtd_io_should_retry(&interruptions, 0)" in mtd_seek_header
assert "errno = 0;" in mtd_seek_header
assert "absolute seek did not recover from transient EINTR" in mtd_seek_test
assert "persistent absolute-seek EINTR was not bounded" in mtd_seek_test
assert "seek_file(fd, offset, SEEK_CUR) < 0" in mtd_seek_header
assert "Relative skips remain single-shot, but never leak a stale errno." in mtd_seek_header
assert "relative seek failure without errno was not normalized" in mtd_seek_test
for token in (
    "mtd_seek_absolute", "mtd_seek_relative",
    "absolute seek error was ignored",
    "absolute seek that landed at the wrong offset was accepted",
    "bad-block relative seek error was ignored",
    "absolute offset that cannot fit in off_t was accepted",
    "MTD seek failure propagation regression: PASS",
):
    assert token in mtd_seek_test, "MTD seek regression misses " + token


mtd_erase_start = mtd_writer.index("mtd_erase(const char *mtd)")
mtd_write_start = mtd_writer.index("mtd_write(int imagefd", mtd_erase_start)
mtd_erase_end = mtd_writer.rfind("static int", mtd_erase_start, mtd_write_start)
mtd_erase = mtd_writer[mtd_erase_start:mtd_erase_end]
main_erase_start = mtd_writer.index("while (erase[i] != NULL)")
main_erase_end = mtd_writer.index("switch (cmd)", main_erase_start)
main_erase = mtd_writer[main_erase_start:main_erase_end]
assert '#include "mtd_erase_blocks.h"' in mtd_writer
assert "mtd_erase_blocks((size_t)mtdsize, (size_t)erasesize" in mtd_erase
assert "int close_status = close(fd);" in mtd_erase
assert "mtd_close_result(result, operation_errno, close_status" in mtd_erase
assert "if (mtd_erase(erase[i]) < 0)" in main_erase
assert "if (command_status != 0)" in main_erase
assert "goto sync_and_exit;" in main_erase
assert "if (mtd_erase(device) < 0)" in mtd_writer
assert "sync_and_exit:" in mtd_writer
assert "mtd_io_ioctl_no_retry(ioctl, context->fd, MEMERASE, &erase_info) < 0" in mtd_writer
for token in (
    "test_success_skips_bad_blocks",
    "test_erase_failure_is_reported_after_remaining_blocks",
    "test_bad_block_query_failure_stops_erase",
    "test_invalid_geometry_is_rejected",
    "MTD erase failure propagation regression: PASS",
):
    assert token in mtd_erase_test, "MTD erase regression misses " + token

assert '#include "mtd_rollover_policy.h"' in mtd_writer
assert "mtd_rollover_finish_partition(write, close, fd," in writer
assert writer.index("mtd_rollover_finish_partition(write, close, fd,") < writer.index("mtd = next;")
rollover_close_failure = writer[writer.index("mtd_rollover_finish_partition(write, close, fd,"):writer.index("mtd = next;")]
assert "mtd_write_cleanup_failure(close, free, -1," in rollover_close_failure
assert "str, saved_errno)" in rollover_close_failure
rollover_progress_block = writer[writer.index('if ((size_t)e >= partition_capacity)'):writer.index('bad_block_status = mtd_block_is_bad(fd, (int)physical_offset)')]
assert "mtd_rollover_partition_progress_valid(" in rollover_progress_block
assert "while (written_total < length)" in mtd_rollover_header
assert "mtd_io_should_retry(&interruptions, 0)" in mtd_rollover_header
assert "mtd_io_retry_progress(&interruptions)" in mtd_rollover_header
assert "written_total += (size_t)written" in mtd_rollover_header
assert "close_file(fd) < 0" in mtd_rollover_header
for token in (
    "mtd_rollover_finish_partition", "mock_write_error = ENOSPC",
    "mock_write_error = EINTR", "mock_write_error_call = 2",
    "mock_persistent_eintr = 1", "MTD_IO_MAX_INTERRUPTS + 1",
    "MTD_IO_MAX_INTERRUPTS * 2U + 2U",
    "persistent rollover tail EINTR was not bounded",
    "rollover retry budget was not reset after progress",
    "mock_write_result = 2", "mock_write_result = 0",
    "mock_write_overreport = 1", "mock_close_error = EBADF",
    "partial rollover tail write was not completed",
    "interrupted rollover tail write was not retried",
    "primary write error was overwritten by close",
    "zero-progress rollover tail write was accepted",
    "over-reported rollover tail write was accepted",
    "invalid tail did not fail and close the old descriptor",
    "rollover descriptor close failure was ignored",
    "MTD partition rollover failure propagation regression: PASS",
):
    assert token in mtd_rollover_test, "MTD rollover regression misses " + token

buffer_start = mtd_writer.index("int mtd_write_buffer(")
buffer_end = mtd_writer.index("\nstatic int\nimage_check", buffer_start)
buffer_writer = mtd_writer[buffer_start:buffer_end]
image_check_start = mtd_writer.index("static int\nimage_check(")
image_check_end = mtd_writer.index("\nstatic int", image_check_start + 10)
image_check_source = mtd_writer[image_check_start:image_check_end]
assert '#include "mtd_write_all.h"' in mtd_writer
assert "mtd_seek_absolute(lseek, fd, (size_t)offset)" in buffer_writer
assert "mtd_write_all(write, fd, buf, (size_t)length)" in buffer_writer
assert "if (offset < 0 || length < 0 || (!buf && length > 0))" in buffer_writer
assert "mtd_io_should_retry(&interruptions, 0)" in mtd_write_all_header and "written_total += (size_t)written" in mtd_write_all_header
assert "written == 0" in mtd_write_all_header and "errno = EIO" in mtd_write_all_header
for token in (
    "results[0] = 2", "errors[0] = EINTR", "errors[0] = ENOSPC",
    "results[0] = 0", "results[0] = 6",
    "persistent MTD write interruption was not bounded",
    "partial write did not reset the consecutive retry budget",
    "MTD buffer write failure propagation regression: PASS",
):
    assert token in mtd_write_all_test, "MTD buffer-write test misses " + token

unlock_body_start = mtd_writer.index("mtd_unlock_ioctl(int fd, void *lock_info)")
unlock_start = mtd_writer.rfind("static int", 0, unlock_body_start)
unlock_end = mtd_writer.index("struct mtd_erase_context", unlock_body_start)
unlock_writer = mtd_writer[unlock_start:unlock_end]
pre_erase_start = mtd_writer.index("while (erase[i] != NULL)")
pre_erase_end = mtd_writer.index("switch (cmd)", pre_erase_start)
pre_erase = mtd_writer[pre_erase_start:pre_erase_end]
command_unlock_start = mtd_writer.index("case CMD_UNLOCK:")
command_unlock_end = mtd_writer.index("case CMD_VERIFY:", command_unlock_start)
command_unlock = mtd_writer[command_unlock_start:command_unlock_end]
assert '#include "mtd_unlock_policy.h"' in mtd_writer
assert "mtd_unlock_and_close(mtd_unlock_ioctl, close, fd," in unlock_writer
assert "mtd_io_ioctl_with_retry(ioctl, fd, MEMUNLOCK, lock_info)" in unlock_writer
assert "if (!str)" in unlock_writer and "errno = ENOMEM;" in unlock_writer
assert "if (status < 0)" in unlock_writer and "errno = saved_errno;" in unlock_writer
assert "exit(1);" not in unlock_writer
assert "mtd_unlock_first_error(saved_errno, unlock_errno)" in unlock_writer
assert "mtd = next;\n\t\t\tcontinue;" in unlock_writer
assert "mtd_unlock(erase[i]) < 0 && cmd == CMD_UNLOCK" in pre_erase
assert "mtd_unlock(device) < 0" in command_unlock and "command_status = 1;" in command_unlock
assert "status = -1;" in mtd_unlock_header and "close_file(fd) < 0" in mtd_unlock_header
for token in (
    "ioctl_error=ENOTTY", "close_error=EBADF",
    "primary MEMUNLOCK error", "successful unlock and close",
    "mtd_unlock_first_error(0,ENOTTY)",
    "later partition error replaced the first error",
    "missing open failure errno did not become EIO",
    "MTD unlock failure propagation regression: PASS",
):
    assert token in mtd_unlock_test, "MTD unlock regression misses " + token

jffs2_start = mtd_writer.index("case CMD_JFFS2WRITE:")
jffs2_end = mtd_writer.index("case CMD_FIXTRX:", jffs2_start)
jffs2_command = mtd_writer[jffs2_start:jffs2_end]
assert "if (mtd_write_jffs2(device, imagefile, jffs2dir) < 0)" in jffs2_command
assert "command_status = 1;" in jffs2_command

assert '#include "mtd_jffs2_io.h"' in mtd_jffs2
assert "mtd_jffs2_flush_eraseblock(mtd_erase_block, write, lseek" in mtd_jffs2
assert "if (lseek(outfd, erasesize, SEEK_CUR) < 0)" in mtd_jffs2
assert "if (io_error)" in mtd_jffs2
assert "skip = mtd_replace_jffs2(mtd, fd, (int)physical_offset, jffs2file);" in writer
assert "if (skip < 0)" in writer and "append JFFS2 data" in writer
assert "if (close(outfd) < 0 && err == 0)" in mtd_jffs2
assert '#include "mtd_seek_policy.h"' in mtd_jffs2
assert "mtd_seek_absolute(lseek, outfd, (size_t)mtdofs)" in mtd_jffs2
assert "lseek(outfd, (off_t)mtdofs, SEEK_SET)" not in mtd_jffs2
assert "mtd_write_all(write_file, fd, buffer, erase_size)" in mtd_jffs2_io_header
assert "mtd_jffs2_read_eraseblock(read, outfd, buf" in mtd_jffs2
assert "bytes_read = read(outfd, buf, erasesize)" not in mtd_jffs2
assert "mtd_io_should_retry(&interruptions, 0)" in mtd_jffs2_io_header
assert "mtd_io_retry_progress(&interruptions)" in mtd_jffs2_io_header
for token in (
    "erase_error = EIO", "write_error = ENOSPC", "write_error = EIO",
    "seek_error = ESPIPE", "zero-progress MTD page write was accepted",
    "invalid NAND page geometry erased a block",
    "JFFS2 MTD output failure propagation regression: PASS",
):
    assert token in mtd_jffs2_io_test, "JFFS2 writer regression misses " + token

assert "ri.isize = *source_size;" in mtd_jffs2
assert "ri.offset = f_offset;" in mtd_jffs2
assert "(int32_t)*source_size" not in mtd_jffs2
assert "(int32_t)f_offset" not in mtd_jffs2
assert "0xffffffffULL" in mtd_jffs2_io_header

assert '#include "mtd_io_retry_policy.h"' in mtd_writer
mtd_open_start = mtd_writer.index("int mtd_open(")
mtd_open_end = mtd_writer.index("\nint mtd_check_open(", mtd_open_start)
mtd_open_source = mtd_writer[mtd_open_start:mtd_open_end]
assert mtd_open_source.count("mtd_io_open_with_retry(open, dev, flags)") == 2
assert "return mtd_io_open_with_retry(open, mtd, flags);" in mtd_open_source
assert "open(dev, flags)" not in mtd_open_source
assert "mtd_io_ioctl_with_retry(ioctl, fd, MEMGETINFO, &mtdInfo)" in mtd_writer
assert "mtd_io_ioctl_with_retry(ioctl, fd, MEMGETBADBLOCK, &o)" in mtd_writer
assert "mtd_io_ioctl_with_retry(ioctl, fd, MEMUNLOCK, lock_info)" in mtd_writer
assert "mtd_io_ioctl_with_retry(ioctl, context->fd, MEMUNLOCK, &erase_info)" in mtd_writer
assert "mtd_io_ioctl_no_retry(ioctl, fd, MEMERASE, &mtdEraseInfo)" in mtd_writer
assert "mtd_io_ioctl_no_retry(ioctl, context->fd, MEMERASE, &erase_info)" in mtd_writer
assert "ioctl (fd, MEMERASE" not in mtd_writer
assert "ioctl(context->fd, MEMERASE" not in mtd_writer
assert "mtd_io_ioctl_no_retry" in mtd_io_retry_header
assert "static inline void mtd_io_retry_progress(unsigned int *interruptions)" in mtd_io_retry_header
assert "errno = 0;" in mtd_io_retry_header[mtd_io_retry_header.index("mtd_io_ioctl_no_retry"):mtd_io_retry_header.index("/* Reset only after observable")]
assert "if (result < 0 && errno == 0)" in mtd_io_retry_header
for token in (
    "errno-less MEMERASE failure reused stale errno",
    "MEMERASE did not preserve the kernel errno",
    "destructive MEMERASE was retried after EINTR",
    "successful MEMERASE retained stale errno",
    "invalid destructive ioctl arguments were accepted",
):
    assert token in mtd_destructive_ioctl_test, "destructive ioctl regression misses " + token
assert mtd_workflow.count('      - "trunk/user/mtd_write/tests/mtd_destructive_ioctl_policy.c"') == 2
assert "Run MTD destructive ioctl no-retry errno regression" in mtd_workflow
assert "mtd_io_open_with_retry" in mtd_io_retry_header
assert "mtd_io_should_retry(&interruptions, 0)" in mtd_io_retry_header
assert "mtd_io_ioctl_with_retry" in mtd_io_retry_header
assert "mtd_io_fopen_with_retry" in mtd_io_retry_header
assert "mtd_io_fgets_with_retry" in mtd_io_retry_header
assert "mtd_io_fopen_with_retry(fopen, \"/proc/mtd\", \"r\")" in mtd_open_source
assert "mtd_io_fgets_with_retry(" in mtd_open_source
assert "if (read_status < 0)" in mtd_open_source
assert "fgets(dev, sizeof(dev), fp)" not in mtd_open_source
assert "hard procfs table read error was treated as EOF" in mtd_jffs2_io_test
assert "persistent procfs table read EINTR was not bounded" in mtd_jffs2_io_test
assert "clean procfs table EOF inherited stale errno" in mtd_jffs2_io_test
assert "safe MTD ioctl did not retry EINTR" in mtd_jffs2_io_test
assert "persistent safe MTD ioctl EINTR was not bounded" in mtd_jffs2_io_test
assert "hard MTD ioctl error was retried or overwritten" in mtd_jffs2_io_test
assert "MTD device open did not retry EINTR with original flags" in mtd_jffs2_io_test
assert "persistent MTD device-open EINTR was not bounded" in mtd_jffs2_io_test
assert "non-EINTR MTD open error was retried or overwritten" in mtd_jffs2_io_test
assert "mtd_jffs2_open_source(open, name)" in mtd_jffs2
assert "mtd_jffs2_get_source_size(fstat, fd, &st, source_size)" in mtd_jffs2
assert "O_RDONLY | O_NONBLOCK" in mtd_jffs2_io_header
assert "if (!S_ISREG(status->st_mode))" in mtd_jffs2_io_header
assert "non-regular JFFS2 source was accepted" in mtd_jffs2_io_test
assert "mtd_jffs2_read_source(read, fd, wbuf" in mtd_jffs2
assert "mtd_jffs2_close_source(close, fd, io_error)" in mtd_jffs2
assert "f_offset != *source_size" in mtd_jffs2
assert "add_file(filename, target_ino, &source_size) < 0" in mtd_jffs2
assert "get_filesize(" not in mtd_jffs2
for token in (
    "open_errors[0] = EINTR",
    "fstat_error = EACCES",
    "0x100000000ULL",
    "read_error = EINTR",
    "read_error = EIO",
    "existing JFFS2 eraseblock short reads were not completed",
    "existing JFFS2 eraseblock read did not retry EINTR",
    "partial eraseblock EOF was not distinguished from read failure",
    "existing partition read error was treated as end-of-space",
    "persistent partition-read EINTR was not bounded",
    "persistent JFFS2 source-open interruption was not bounded",
    "persistent JFFS2 source-read interruption was not bounded",
    "close_error = EBADF",
    "source close failure replaced the earlier read error",
):
    assert token in mtd_jffs2_io_test, "JFFS2 input regression misses " + token

assert '#include "mtd_dump_policy.h"' in mtd_writer
assert "static void\nindicate_writing(" in mtd_writer
assert "static int\nmtd_dump(" in mtd_writer
assert "mtd_dump_copy_range(mtd_dump_bad_block, lseek, read, write," in mtd_writer
assert "if (mtd_dump(device, offset, dump_len) < 0)" in mtd_writer
assert "bad_block_status < 0" in mtd_writer
assert "return -1;" in mtd_writer[mtd_writer.index("int mtd_block_is_bad("):mtd_writer.index("int mtd_erase_block(")]
assert "mtd_seek_absolute(seek_file, fd, start_offset)" in mtd_dump_header
assert "mtd_seek_relative(seek_file, fd, seek_length)" in mtd_dump_header
assert "mtd_write_all(write_file, output_fd, buffer, chunk)" in mtd_dump_header
assert "mtd_dump_read_exact(read_file, fd, buffer, chunk)" in mtd_dump_header
for token in (
    "bad_block_offset = 4", "read_error_once = 1", "read_hard_error = EIO",
    "write_error = ENOSPC", "seek_error = ESPIPE", "bad_query_error = EIO",
    "explicit dump length silently truncated",
    "persistent MTD dump read interruption was not bounded",
    "MTD dump read/seek/write failure regression: PASS",
):
    assert token in mtd_dump_test, "MTD dump regression misses " + token


assert '#include "mtd_verify_policy.h"' in mtd_writer
assert "static int\nmtd_verify_image(" in mtd_writer
assert "mtd_verify_compare(mtd_verify_bad_block, lseek, read," in mtd_writer
assert "if (mtd_verify_image(device, imagefile, part_offset) < 0)" in mtd_writer
assert 'strcmp(filename, "-") == 0' in mtd_writer
assert "persistent image verify EINTR loop was not bounded" in mtd_verify_test
assert "persistent flash verify EINTR loop was not bounded" in mtd_verify_test
assert "mtd_verify_read_some" in mtd_verify_header
assert "mtd_verify_read_exact" in mtd_verify_header
assert "mtd_seek_relative(seek_file, mtd_fd, seek_length)" in mtd_verify_header
assert mtd_workflow.count('      - "trunk/user/mtd_write/src/mtd_verify_policy.h"') == 2
assert mtd_workflow.count('      - "trunk/user/mtd_write/tests/mtd_verify_policy.c"') == 2
assert "Run MTD image verification regression" in mtd_workflow
for token in (
    "badblock=0",
    "ieintr=feintr=1",
    "ierror=EIO",
    "flash_error=EIO",
    "baderror=EIO",
    "seekrel=ESPIPE",
    "all-bad partition",
    "MTD image verification regression: PASS",
):
    assert token in mtd_verify_test, "MTD verify regression misses " + token


assert '#include "mtd_fixup_policy.h"' in mtd_writer
assert "mtd_fixup_status(trx_fixup(fd, mtd))" in mtd_writer or "callback_status = trx_fixup(fd, mtd)" in mtd_writer
assert "mtd_fixup_status(mtd_fixtrx(device, offset, data_size))" in mtd_writer
assert "mtd_fixup_status(mtd_resetbc(device))" in mtd_writer
assert "mtd_fixup_status(mtd_fixseama(device, 0, data_size))" in mtd_writer
assert "mtd_fixup_status(mtd_fixwrgg(device, 0, data_size))" in mtd_writer
assert "fixup_status < 0" in mtd_writer
assert "errno = EIO" in mtd_fixup_header
assert "callback errno was not preserved" in mtd_fixup_test
assert "missing callback errno did not become EIO" in mtd_fixup_test
assert '#include "mtd_fixup_policy.h"' in mtd_jffs2
assert "mtd_jffs2_trx_fixup_status(trx_fixup, outfd, mtd)" in mtd_jffs2
assert "if (mtd_jffs2_trx_fixup_status(trx_fixup, outfd, mtd) < 0)" in mtd_jffs2
assert "JFFS2 TRX fixup failure was not propagated" in mtd_fixup_test
assert mtd_workflow.count('      - "trunk/user/mtd_write/src/mtd_fixup_policy.h"') == 2
assert mtd_workflow.count('      - "trunk/user/mtd_write/tests/mtd_fixup_policy.c"') == 2
assert "Run MTD target fixup status regression" in mtd_workflow


assert '#include "mtd_strdup_policy.h"' in mtd_writer
assert "mtd_strdup_checked(strdup, mtd, &str)" in mtd_writer
assert "mtd_buffer_reserve(realloc, &buf, &buf_capacity" in mtd_writer[
    mtd_writer.index("static int mtd_check("):
    mtd_writer.index("static int", mtd_writer.index("static int mtd_check(") + 12)
]
assert "static size_t buf_capacity = 0;" in mtd_writer
assert "errno = ENOMEM" in mtd_buffer_header
assert "free(str)" in mtd_writer[mtd_writer.index("static int mtd_check("):mtd_writer.index("static int",mtd_writer.index("static int mtd_check(")+12)]
assert "mtd_strdup_checked" in mtd_strdup_header
assert "allocator ENOMEM was not propagated" in mtd_strdup_test
assert "missing allocator errno did not become ENOMEM" in mtd_strdup_test

mtd_check_start = mtd_writer.index("static int mtd_check(")
mtd_check_end = mtd_writer.index("\nstatic int", mtd_check_start + 12)
mtd_check_source = mtd_writer[mtd_check_start:mtd_check_end]
mtd_write_start = mtd_writer.index("static int\nmtd_write(int imagefd,")
mtd_write_end = mtd_writer.index("\nstatic void usage", mtd_write_start)
mtd_write_source = mtd_writer[mtd_write_start:mtd_write_end]
assert "mtd_strdup_checked(strdup, mtd, &str)" in mtd_check_source
assert "if (str)" in mtd_check_source and "free(str)" in mtd_check_source
assert "mtd_buffer_reserve(realloc, &buf, &buf_capacity" in mtd_check_source
assert "static size_t buf_capacity = 0;" in mtd_writer
assert "saved_errno = errno ? errno : ENOMEM" in mtd_check_source
assert "close(fd)" in mtd_check_source
assert "mtd_close_result(0, 0, close_status, close_errno" in mtd_check_source
assert "Could not close MTD device" in mtd_check_source
assert '#include "mtd_buffer_policy.h"' in mtd_writer
assert "required <= *capacity" in mtd_buffer_header
assert "errno = 0;" in mtd_buffer_header and "errno = ENOMEM;" in mtd_buffer_header
for token in (
    "larger later partition did not grow",
    "smaller partition caused a needless shrink",
    "failed growth did not preserve buffer",
    "allocator failure without errno did not become ENOMEM",
    "MTD multi-partition image buffer capacity regression: PASS",
):
    assert token in mtd_buffer_test, "MTD buffer-capacity test misses " + token
assert "errno = saved_errno" in mtd_check_source
assert "mtd_strdup_checked(strdup, mtd, &str)" in mtd_write_source
assert "copy MTD device list" in mtd_write_source
assert "mtd_write_all(write, fd, buf, (size_t)buflen)" in mtd_write_source
assert "mtd_rollover_is_partition_exhausted(" in mtd_write_source
assert "partition_capacity, (size_t)e, next != NULL" in mtd_write_source
assert "int saved_errno = ENOSPC;" in rollover_progress_block
assert "str, saved_errno);" in rollover_progress_block
assert "mid-partition erase failure incorrectly permitted rollover" in mtd_rollover_test
assert "end-of-partition erase failure did not permit rollover" in mtd_rollover_test
assert "mtd_rollover_partition_progress_valid(" in mtd_write_source
assert "skip_bad_blocks = 0;" in mtd_write_source
assert "NULL, 0) < 0" in mtd_write_source
assert "buf + offset" not in mtd_write_source
assert "bad-block byte count beyond partition size was accepted" in mtd_rollover_test
assert "unwritten good blocks" in mtd_rollover_test
assert mtd_write_source.index("if ((size_t)e >= partition_capacity)") < mtd_write_source.index("mtd_block_is_bad(fd, (int)physical_offset)")
assert "No next MTD partition after %s" in mtd_write_source
assert "Error writing image." not in mtd_write_source
assert "exit(1)" not in mtd_write_source
assert "Failed to erase block" in mtd_write_source and "close(fd)" in mtd_write_source
assert "allocator ENOMEM was not propagated" in mtd_strdup_test
assert "missing allocator errno did not become ENOMEM" in mtd_strdup_test

assert mtd_workflow.count('      - "trunk/user/mtd_write/src/mtd_strdup_policy.h"') == 2
assert mtd_workflow.count('      - "trunk/user/mtd_write/tests/mtd_strdup_policy.c"') == 2
assert "Run MTD device-list allocation regression" in mtd_workflow


assert '#include "mtd_geometry_policy.h"' in mtd_writer
assert "mtd_geometry_to_int(mtdInfo.size, mtdInfo.erasesize" in mtd_writer
assert "close(fd)" in mtd_writer[mtd_writer.index("int mtd_check_open("):mtd_writer.index("\nint mtd_block_is_bad")]
assert "errno = saved_errno" in mtd_writer[mtd_writer.index("int mtd_check_open("):mtd_writer.index("\nint mtd_block_is_bad")]
assert "size > (uint32_t)INT_MAX" in mtd_geometry_header
assert "erase_size > (uint32_t)INT_MAX" in mtd_geometry_header
assert "device size overflowed the signed globals" in mtd_geometry_test
assert "zero erase size was accepted" in mtd_geometry_test
assert "size % erase_size != 0" in mtd_geometry_header
assert "mtd_geometry_compatible(first_erasesize, erasesize)" in mtd_check_source
assert "Incompatible MTD erase geometry" in mtd_check_source
assert "mixed erase geometries were accepted" in mtd_geometry_test
assert mtd_workflow.count('      - "trunk/user/mtd_write/src/mtd_geometry_policy.h"') == 2
assert mtd_workflow.count('      - "trunk/user/mtd_write/tests/mtd_geometry_policy.c"') == 2
assert '#include "mtd_type_policy.h"' in mtd_writer
assert "mtd_type_is_nand(mtdtype, MTD_NANDFLASH" in mtd_writer
assert "MLC/TLC NAND was not classified as NAND" in mtd_type_test
assert "NOR flash was incorrectly classified as NAND" in mtd_type_test
assert '#include "mtd_write_cleanup_policy.h"' in mtd_writer
assert "mtd_write_cleanup_failure(close, free, fd, str, saved_errno)" in writer
assert "if (str)" in writer and "free(str)" in writer
assert "errno = failure_errno ? failure_errno : EIO" in mtd_write_cleanup_header
assert "close error overwrote the primary I/O error" in mtd_write_cleanup_test
assert "already-closed descriptor cleanup" in mtd_write_cleanup_test
assert '#include "mtd_close_result_policy.h"' in mtd_writer
assert "mtd_close_result(result, operation_errno, close_status" in mtd_writer
assert "operation failure over a secondary close failure" in mtd_close_result_header
assert "close failure replaced the original erase error" in mtd_close_result_test
assert mtd_workflow.count('      - "trunk/user/mtd_write/src/mtd_close_result_policy.h"') == 2
assert mtd_workflow.count('      - "trunk/user/mtd_write/src/mtd_buffer_policy.h"') == 2
assert mtd_workflow.count('      - "trunk/user/mtd_write/tests/mtd_buffer_policy.c"') == 2
assert "Run MTD multi-partition buffer capacity regression" in mtd_workflow
assert "trunk/user/mtd_write/src/mtd_buffer_policy.h" in xy_workflow
assert mtd_workflow.count('      - "trunk/user/mtd_write/tests/mtd_close_result_policy.c"') == 2
assert "Run MTD close error precedence regression" in mtd_workflow
assert mtd_workflow.count('      - "trunk/user/mtd_write/src/mtd_write_cleanup_policy.h"') == 2
assert mtd_workflow.count('      - "trunk/user/mtd_write/tests/mtd_write_cleanup_policy.c"') == 2
assert "Run MTD write cleanup regression" in mtd_workflow
assert mtd_workflow.count('      - "trunk/user/mtd_write/src/mtd_type_policy.h"') == 2
assert mtd_workflow.count('      - "trunk/user/mtd_write/tests/mtd_type_policy.c"') == 2
assert "Run MTD NAND type classification regression" in mtd_workflow
assert "Run MTD geometry validation regression" in mtd_workflow


assert '#include "mtd_write_offset_policy.h"' in mtd_writer
assert "mtd_write_offset_window(" in mtd_check_source
assert re.search(r"mtd_write_offset_window\(\(size_t\)mtdsize,\s*partition_offset,\s*\(size_t\)erasesize,\s*erase_required", mtd_check_source)
assert "erase_required" in mtd_check_source
assert "mtd_write_offset_window(" in mtd_write_source
assert re.search(r"mtd_write_offset_window\(\(size_t\)mtdsize,\s*part_offset,\s*\(size_t\)erasesize", mtd_write_source)
assert "mtd_write_physical_offset(" in mtd_write_source
assert "mtd_write_offset_has_capacity(" in mtd_write_source
assert "next_bytes > partition_capacity - written_bytes - skipped_bad_bytes" in mtd_offset_header
assert "mtd_block_is_bad(fd, (int)physical_offset)" in mtd_write_source
assert "mtd_erase_block(fd, (int)physical_offset)" in mtd_write_source
assert "mtd_replace_jffs2(mtd, fd, (int)physical_offset, jffs2file)" in writer
assert "mtd_check(device, part_offset, !no_erase || jffs2file != NULL)" in mtd_writer
assert "mtd_check(device, 0, 1)" in mtd_writer
assert "relative_offset >= partition_size - partition_offset" in mtd_offset_header
assert "partition_offset % erase_size" in mtd_offset_header
assert "MTD partition-offset mapping regression: PASS" in mtd_offset_test
for token in (
    "aligned offset did not produce remaining partition capacity",
    "relative erase offset was not translated to the physical MTD offset",
    "first erase block ignored the requested partition offset",
    "unaligned erase offset was accepted",
    "no-erase mode rejected a valid byte offset",
    "offset exactly at partition end was accepted",
    "offset beyond partition end was accepted",
    "zero erase size was accepted",
    "physical offset at partition end was accepted",
    "exact-fit MTD write window was rejected",
    "write crossing the remaining partition boundary was accepted",
    "bad-block skips beyond remaining capacity were accepted",
    "size_t write-capacity overflow was accepted",
):
    assert token in mtd_offset_test, "MTD offset regression misses " + token
assert mtd_workflow.count('      - "trunk/user/mtd_write/src/mtd_write_offset_policy.h"') == 2
assert mtd_workflow.count('      - "trunk/user/mtd_write/tests/mtd_write_offset_policy.c"') == 2
assert "Run MTD partition-offset mapping regression" in mtd_workflow

assert mtd_workflow.count('      - "trunk/user/mtd_write/src/mtd_io_retry_policy.h"') == 2
assert mtd_workflow.count('      - "trunk/user/mtd_write/src/mtd_parse_size_policy.h"') == 2
assert mtd_workflow.count('      - "trunk/user/mtd_write/tests/mtd_parse_size_policy.c"') == 2
assert xy_workflow.count('      - "trunk/user/mtd_write/src/mtd_io_retry_policy.h"') == 1
assert xy_workflow.count('      - "trunk/user/mtd_write/src/mtd_parse_size_policy.h"') == 1
assert xy_workflow.count('      - "trunk/user/mtd_write/src/mtd_io_retry_policy.h"') == 1

# Exercise the existing MTD restore transaction and descriptor-pinned
# BusyBox archive extraction guard. Keep these tests on both push and PR path
# filters so archive changes cannot bypass the MTD restore safety gate.
assert "BUSYBOX_BIN" in restore_test
assert "symlink" in restore_test.lower()
assert "bb_archive_open_parent_dir" in archive_path_header
assert "openat(dir_fd, component" in archive_path_header
assert "O_NOFOLLOW | O_CLOEXEC" in archive_path_header
assert "mkdirat(dir_fd, component, 0777)" in archive_path_header
assert "bb_archive_open_parent_dir(file_header->name," in archive_extract_source
assert "bb_archive_open_parent_dir(file_header->link_target, 0," in archive_extract_source
assert "bb_archive_unlink_old_entry_at(parent_fd, member_leaf)" in archive_extract_source
assert "linkat(link_parent_fd, link_leaf," in archive_extract_source
assert "bb_archive_path_has_unsafe_component" not in archive_extract_source
assert "bb_archive_symlink_target_is_valid(file_header->link_target)" in archive_extract_source
for token in (
    '"parent-link/child"',
    '"../outside"',
    '"/etc/passwd"',
    '"leaf/.."',
    "test_parent_fd_pins_directory_after_symlink_swap()",
    "test_parent_open_rejects_symlink_and_non_directory_components()",
    "test_missing_parent_directories_are_created_safely()",
    "test_unlink_symlink_without_following_target()",
    "test_unlink_hardlink_without_changing_shared_inode()",
    "assert(rmdir(temp_root) == 0)",
):
    assert token in archive_path_test, "archive path regression misses " + token

for path in (
    '      - "trunk/user/scripts/tests/mtd_storage_restore_transaction.sh"',
    '      - "trunk/user/busybox/busybox-1.24.x/archival/libarchive/safe_extract_path.h"',
    '      - "trunk/user/busybox/busybox-1.24.x/archival/libarchive/data_extract_all.c"',
    '      - "trunk/user/busybox/busybox-1.24.x/archival/libarchive/tests/safe_extract_path.c"',
):
    assert mtd_workflow.count(path) == 2, "MTD workflow must watch push and PR changes for " + path
assert "sh -n trunk/user/scripts/tests/mtd_storage_restore_transaction.sh" in mtd_workflow
assert "Run MTD storage restore transaction regression" in mtd_workflow
assert "sh trunk/user/scripts/tests/mtd_storage_restore_transaction.sh" in mtd_workflow
restore_start = source.index("func_restore()")
restore_end = source.index("\nfunc_erase()", restore_start)
restore_source = source[restore_start:restore_end]
assert restore_source.rfind('rm -f "$rtbz"') < restore_source.rfind('rm -f "$slk"')
assert restore_source.rfind('rm -rf "$tmp_storage"') < restore_source.rfind('rm -f "$slk"')
assert 'if [ "$cleanup_status" -ne 0 ]; then' in restore_source
assert "Compile and run BusyBox archive path-safety regression" in mtd_workflow
assert "cc -std=gnu89 -Wall -Wextra -Werror -fsanitize=address,undefined" in mtd_workflow
assert 'ASAN_OPTIONS=detect_leaks=1 "$RUNNER_TEMP/bb-safe-extract-path-test"' in mtd_workflow


# The RC wrappers expose errno-style status, never raw system(3) wait status.
rc_source = (ROOT / "trunk/user/rc/src/rc.c").read_text()
service_status_header = (ROOT / "trunk/user/rc/src/service_start_status.h").read_text()
assert "rc_service_system_command_status" in service_status_header

def rc_function_body(signature):
    start = rc_source.index(signature)
    brace = rc_source.index("{", start)
    depth = 0
    for pos in range(brace, len(rc_source)):
        if rc_source[pos] == "{":
            depth += 1
        elif rc_source[pos] == "}":
            depth -= 1
            if depth == 0:
                return rc_source[brace + 1:pos]
    raise AssertionError("unterminated RC function: " + signature)

for signature, operation in (
    ("write_storage_to_mtd(void)", "save"),
    ("erase_storage(void)", "erase"),
):
    wrapper = rc_function_body(signature)
    compact = "".join(wrapper.split())
    assert "intwait_status,command_errno,status;" in compact, signature
    assert "errno=0;" in compact, signature
    assert f'wait_status=doSystem("/sbin/mtd_storage.sh%s","{operation}");' in compact, signature
    assert "command_errno=errno;" in compact, signature
    assert "status=rc_service_system_command_status(wait_status,command_errno);" in compact, signature
    assert "if(status!=0)errno=status;" in compact, signature
    assert "returnstatus;" in compact, signature
    assert compact.index("wait_status=doSystem(") < compact.index("command_errno=errno;") < compact.index("rc_service_system_command_status(") < compact.index("returnstatus;")

assert "Compile and run RC LAN restart first-error aggregation regression" in mtd_workflow
assert "trunk/user/rc/src/tests/service_start_status.c" in mtd_workflow
assert "Verify RC MTD save/erase wrappers normalize system wait status" in mtd_workflow
print("MTD storage save/backup and bounded I/O retry/read/seek/erase/no-retry errno/rollover/buffer/unlock/JFFS2/dump/verify/fixup/allocation/geometry/offset failure contracts: PASS")
