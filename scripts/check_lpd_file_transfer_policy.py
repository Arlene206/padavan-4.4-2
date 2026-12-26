#!/usr/bin/env python3
"""Verify that LPR control-file payloads are stored, not silently discarded."""
from pathlib import Path

ROOT = Path(".")
source = (ROOT / "trunk/user/LPRng/src/src/common/linksupport.c").read_text()
receive = (ROOT / "trunk/user/LPRng/src/src/common/lpd_rcvjob.c").read_text()
policy = (ROOT / "trunk/user/LPRng/src/src/include/lpd_file_transfer_policy.h").read_text()
receive_policy = policy
receive = (ROOT / "trunk/user/LPRng/src/src/common/lpd_rcvjob.c").read_text()
test = (ROOT / "trunk/user/LPRng/src/src/tests/lpd_file_transfer_policy.c").read_text()
makefile = (ROOT / "trunk/user/LPRng/src/src/Makefile.brcm").read_text()
jobs = (ROOT / "trunk/user/LPRng/src/src/common/lpd_jobs.c").read_text()

start = source.index("\nint Link_file_read(char *host") + 1
end = source.index("\n}", start) + 2
reader = source[start:end]
test_start = source.index("\nint Link_file_read_test(") + 1
test_end = source.index("\nint Link_file_read(", test_start) + 1
test_reader = source[test_start:test_end]

assert '#include "lpd_file_transfer_policy.h"' in source
assert "if (writetimeout > 0)" in reader
assert "cnt = Write_fd_len_timeout(writetimeout, fd, str, i );" in reader
assert "cnt = lpd_file_transfer_write_all(fd, str, (size_t)i, write);" in reader
assert "lpd_file_transfer_write_failed(cnt, Alarm_timed_out)" in reader
assert "lpd_file_transfer_read_failed(i, Alarm_timed_out, *count != 0)" in reader
assert "A zero result with no requested length is normal EOF." in reader
assert "result < 0" in policy and "exact_length != 0 && result == 0" in policy
copy_start = jobs.index("char *Make_temp_copy(")
copy_end = jobs.index(" error:", copy_start)
copy_function = jobs[copy_start:copy_end]
assert '#include "lpd_file_transfer_policy.h"' in jobs
assert "if (unlink(path) == 0)" in copy_function
assert "if (link(srcfile, path) == 0)" in copy_function
assert "} else if (errno == ENOENT) {" in copy_function
assert "create a replacement before copying into it" in copy_function
assert copy_function.count("Make_temp_fd_in_dir(&path, destdir)") == 3
assert copy_function.index("Make_temp_fd_in_dir(&path, destdir)") < copy_function.index("if (link(srcfile, path) == 0)")
assert copy_function.rindex("Make_temp_fd_in_dir(&path, destdir)") > copy_function.index("if (link(srcfile, path) == 0)")
assert "if (lpd_file_transfer_copy_stream" in copy_function
assert "saved_errno = errno ? errno : EIO;" in copy_function
assert "lpd_file_transfer_write_all" not in test_reader
assert "if (writetimeout > 0)" not in test_reader
assert "sleep(10)" not in reader
assert "//JY1111" not in reader

# The active ASUS build defines TEST_WRITE: control files take Link_file_read(),
# while print-data files intentionally use the printer-direct Link_file_read_test().
assert "-DTEST_WRITE" in makefile
transfer_start = receive.index("#if TEST_WRITE")
transfer_end = receive.index("\n#else\n\t\tstatus = Link_file_read( ShortRemote_FQDN", transfer_start)
branch = receive[transfer_start:transfer_end]
assert "if(filetype != DATA_FILE)" in branch
assert "Link_file_read( ShortRemote_FQDN, sock," in branch
assert "temp_fd, &read_len, &ack" in branch
assert "Link_file_read_test( ShortRemote_FQDN, sock," in branch
assert "else\t{" in branch

assert "#define LPD_FILE_TRANSFER_EINTR_RETRY_LIMIT 8U" in policy
assert "written == 0" in policy
assert "errno == EINTR" in policy
assert "interrupted < LPD_FILE_TRANSFER_EINTR_RETRY_LIMIT" in policy
assert "return result != 0 || timed_out != 0;" in policy
assert '#include "lpd_file_transfer_policy.h"' in receive
assert "lpd_parse_file_length(line + 1," in receive
assert "strtod(line+1,&filename)" not in receive
assert "file_length_result < 0" in receive
receive_start = receive.index("int Receive_job(")
receive_end = receive.index("\n#ifdef ORIGINAL_DEBUG//JY@1020\n/***************************************************************************\n * Block Job Transfer", receive_start)
receive_job = receive[receive_start:receive_end]
assert "error[0] = '\\0';" in receive_job
assert "line_result = lpd_file_transfer_line_result(status, rlen);" in receive_job
line_error_pos = receive_job.index("line_result == LPD_FILE_TRANSFER_LINE_ERROR")
line_eof_pos = receive_job.index("line_result == LPD_FILE_TRANSFER_LINE_EOF")
assert line_error_pos < line_eof_pos
assert "status = 0;" not in receive_job[line_error_pos:line_eof_pos]
assert "if (status != 0 || error[0] != '\\0')" in receive_job
assert "check_prn_status(\"BUSY or ERROR\", clientaddr);" in receive_job
assert "Remove_tempfiles();" in receive_job
assert "return status != 0 ? status : -1;" in receive_job
assert "#if 0//JY1111" not in receive_job
assert "lpd_file_job_size_add(jobsize, file_len, &jobsize)" in receive
assert "LPD_MAX_EXACT_FILE_LENGTH 9007199254740991.0" in receive_policy
assert "900719925474099.0" in receive_policy
assert "if (*cursor && !isspace(*cursor))" in receive_policy
for token in (
    "test_receive_line_status_and_eof_are_distinguished",
    "lpd_file_transfer_line_result(1, 12)",
    "lpd_file_transfer_line_result(0, -1)",
    "test_complete_write_is_success",
    "test_failed_or_unexpected_write_results_fail_closed",
    "test_timeout_fails_even_after_write_helper_success",
    "test_unknown_length_read_distinguishes_eof_from_io_errors",
    "test_exact_length_read_rejects_eof_and_all_modes_reject_timeout",
    "lpd_file_transfer_read_failed(-1, 0, 0)",
    "lpd_file_transfer_read_failed(0, 0, 1)",
    "test_copy_stream_retries_and_preserves_exact_payload",
    "test_copy_stream_fails_after_partial_data_on_source_error",
    "test_copy_stream_rejects_persistent_read_eintr",
    "test_copy_stream_rejects_zero_progress_destination",
    "test_partial_writes_complete_exact_payload",
    "test_eintr_retries_are_bounded_and_reset_after_progress",
    "test_eintr_storm_fails_after_retry_limit",
    "test_zero_progress_fails_immediately",
    "test_non_eintr_error_is_preserved",
    "test_impossible_overreported_write_fails",
    "test_empty_and_invalid_write_arguments",
    "test_file_length_parser_accepts_unsigned_decimal_counts",
    "test_file_length_parser_rejects_ambiguous_numeric_forms",
    "test_file_length_parser_distinguishes_non_length_commands",
    'const char *commands[] = { "", "n", "i", "x", NULL }',
    "test_cumulative_job_length_is_bounded",
    "9007199254740992 data",
    "\"NaN data\"",
    "\"Infinity data\"",
    "lpd_file_job_size_add(LPD_MAX_EXACT_FILE_LENGTH, 1.0",
    "lpd_file_transfer_write_failed(-1, 0)",
    "lpd_file_transfer_write_failed(0, 1)",
):
    assert token in test

print("LPR control-file payload storage and bounded writes integration: PASS")
