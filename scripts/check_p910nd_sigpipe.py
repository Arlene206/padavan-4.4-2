#!/usr/bin/env python3
"""Pin the SIGPIPE policy to p910nd's bidirectional socket-write path."""

from pathlib import Path
import re

ROOT = Path(__file__).resolve().parents[1]
SOURCE = (ROOT / "trunk/user/p910nd/p910nd.c").read_text()
POLICY = (ROOT / "trunk/user/p910nd/p910nd_sigpipe_policy.h").read_text()
ACCEPT_POLICY = (ROOT / "trunk/user/p910nd/p910nd_accept_policy.h").read_text()
IO_POLICY = (ROOT / "trunk/user/p910nd/p910nd_io_policy.h").read_text()
PID_POLICY = (ROOT / "trunk/user/p910nd/p910nd_pidfile_policy.h").read_text()
TIMEOUT_POLICY = (ROOT / "trunk/user/p910nd/p910nd_timeout_policy.h").read_text()
PORT_POLICY = (ROOT / "trunk/user/p910nd/p910nd_port_policy.h").read_text()
MAKEFILE = (ROOT / "trunk/user/p910nd/Makefile").read_text()


def compact(text):
    return re.sub(r"\s+", " ", text).strip()


def compact_c(text):
    """Remove C comments and whitespace for formatting-independent checks."""
    without_comments = re.sub(
        r"/[*].*?[*]/|//[^\r\n]*", "", text, flags=re.S
    )
    return re.sub(r"\s+", "", without_comments)
assert '#include "p910nd_sigpipe_policy.h"' in SOURCE
assert '#include "p910nd_accept_policy.h"' in SOURCE
assert '#include "p910nd_pidfile_policy.h"' in SOURCE
assert '#include "p910nd_timeout_policy.h"' in SOURCE
assert '#include "p910nd_port_policy.h"' in SOURCE
assert "p910nd_open_pidfile" in PID_POLICY
assert "p910nd_port_policy.h" in MAKEFILE

main_start = SOURCE.index("int main(")
main = SOURCE[main_start:]
main_compact = compact(main)
assert re.search(
    r"if \(bidir && p910nd_install_sigpipe_policy\(\) < 0\)",
    main_compact,
), "bidirectional startup must fail if SIGPIPE policy installation fails"
install_at = main_compact.index("p910nd_install_sigpipe_policy()")
assert install_at < main_compact.index("server(lpnumber)")
assert install_at < main_compact.index("one_job(lpnumber)")


# -v is a terminal informational option: printing the version must return
# before either inetd job handling or standalone listener startup.
version_case_at = main.index("case 'v':")
version_case_end = main.index("case 't':", version_case_at)
version_case = compact_c(main[version_case_at:version_case_end])
assert "show_version();" in version_case
assert "return0;" in version_case
assert "break;" not in version_case



port_policy = compact(PORT_POLICY)
assert "argc != 1" in port_policy
assert "argv[0][0] < '0'" in port_policy
assert "argv[0][0] > '2'" in port_policy
assert "argv[0][1] != '\\0'" in port_policy
assert "errno = EINVAL;" in port_policy

port_parse_at = main.index("p910nd_parse_port_argument(argc, argv, &lpnumber)")
assert port_parse_at > main.index("argv += optind;")
assert "isdigit(argv[0][0])" not in main

timeout_policy = compact(TIMEOUT_POLICY)
assert "strtol(text, &end, 10)" in timeout_policy
assert "end == text" in timeout_policy
assert "errno == ERANGE || value > (long)INT_MAX" in timeout_policy
assert "value <= 0" in timeout_policy
assert "isspace((unsigned char)*end)" in timeout_policy
assert "if (*end != '\\0')" in timeout_policy
assert "*seconds = (int)value" in timeout_policy

timeout_case_at = main.index("case 't':")
timeout_case_end = main.index("break;", timeout_case_at)
timeout_case = compact_c(main[timeout_case_at:timeout_case_end])
assert "p910nd_parse_timeout_seconds(optarg,&timeoutparam)<0" in timeout_case
assert "sscanf(optarg" not in timeout_case

accept_policy = compact(ACCEPT_POLICY)
for error_name in (
    "EINTR", "ECONNABORTED", "EAGAIN", "EWOULDBLOCK", "ENETDOWN",
    "EPROTO", "ENOPROTOOPT", "EHOSTDOWN", "ENONET", "EHOSTUNREACH",
    "EOPNOTSUPP", "ENETUNREACH",
):
    assert f"error == {error_name}" in accept_policy, (
        f"Linux accept transient error {error_name} is not retryable"
    )

policy = compact(POLICY)
assert "action.sa_handler = SIG_IGN;" in policy
assert "sigemptyset(&action.sa_mask)" in policy
assert "sigaction(SIGPIPE, &action, NULL)" in policy

copy_start = SOURCE.index("int copy_stream(")
copy_end = SOURCE.index("int one_job(", copy_start)
copy = compact(SOURCE[copy_start:copy_end])
assert "initBuffer(&printerToNetworkBuffer, lp, fd, 0)" in copy
assert "writeBuffer(&printerToNetworkBuffer)" in copy
printer_read_start = copy.index("if (FD_ISSET(lp, &readfds))")
printer_write_start = copy.index(
    "if (FD_ISSET(lp, &writefds))", printer_read_start
)
printer_read = copy[printer_read_start:printer_write_start]
assert "readBuffer(&printerToNetworkBuffer)" in printer_read
assert "if (result > 0)" in printer_read
assert "p910nd_printer_read_needs_pacing(result)" in printer_read
assert printer_read.index("readBuffer(&printerToNetworkBuffer)") < printer_read.index(
    "p910nd_printer_read_needs_pacing(result)"
)
assert "return result >= 0;" in IO_POLICY
assert "test_printer_read_zero_progress_is_paced" in (
    ROOT / "scripts/test_p910nd_sigpipe.c"
).read_text()
assert "printerToNetworkBuffer.outfd = -1;" in copy
assert "printerToNetworkBuffer.err = 0;" in copy
assert "p910nd_fd_is_selectable(fd, FD_SETSIZE)" in copy
assert "p910nd_fd_is_selectable(lp, FD_SETSIZE)" in copy
assert copy.index("int result;") < copy.index("Buffer_t networkToPrinterBuffer;") < copy.index("p910nd_fd_is_selectable(fd, FD_SETSIZE)")
assert copy.index("p910nd_fd_is_selectable") < copy.index("prepBuffer(&networkToPrinterBuffer")

prep_start = SOURCE.index("void prepBuffer(")
read_start = SOURCE.index("ssize_t readBuffer(", prep_start)
prep = compact(SOURCE[prep_start:read_start])
assert "p910nd_buffer_wants_read(b->infd, b->err, b->eof_read, (size_t)b->bytes, sizeof(b->buffer))" in prep
assert prep.index("p910nd_buffer_wants_read") < prep.index("FD_SET(b->infd, readfds)")

assert '#include "p910nd_io_policy.h"' in SOURCE
io_policy = compact(IO_POLICY)
assert "#define P910ND_IO_MAX_EINTR_RETRIES 8U" in io_policy
assert "if (*retry_count >= P910ND_IO_MAX_EINTR_RETRIES)" in io_policy
assert "p910nd_io_retry_on_eintr(errno, &retry_count)" in io_policy
assert "p910nd_io_retry_progress(unsigned int *retry_count)" in io_policy
assert "return error == EAGAIN || error == EWOULDBLOCK;" in io_policy
assert "return requested > 0 && result == 0;" in io_policy
assert "return fd >= 0 && fd_setsize > 0 && fd < fd_setsize;" in io_policy
assert "p910nd_timespec_deadline_reached" in io_policy
assert "p910nd_timespec_elapsed" in io_policy
assert "p910nd_timespec_add_milliseconds" in io_policy
assert "return eof_read && (pending_bytes == 0 || output_error);" in io_policy
assert "return input_fd >= 0 && !buffer_error && !eof_read && buffered_bytes < capacity;" in io_policy

assert "typedef unsigned long long p910nd_byte_count_t;" in io_policy
assert "p910nd_byte_count_add" in io_policy
assert "if (amount > ULLONG_MAX - total)" in io_policy

lock_tests = (ROOT / "scripts/test_p910nd_sigpipe.c").read_text()
for marker in (
    "test_timeout_parser_accepts_positive_decimal_values",
    "test_timeout_parser_rejects_partial_and_invalid_values",
    "test_port_parser_defaults_and_accepts_documented_values",
    "test_port_parser_rejects_malformed_or_ambiguous_arguments",
    'p910nd_parse_timeout_seconds("2147483648", &seconds)',
    "p910nd port, timeout, lock-file and PID-file safety policies: PASS",
):
    assert marker in lock_tests, marker
assert "p910nd_timeout_policy.h" in MAKEFILE

assert "test_io_retry_budget_rejects_persistent_eintr" in lock_tests
pid_policy = compact_c(PID_POLICY)
assert "p910nd_pidfile_metadata_valid" in pid_policy
assert "actual_owner==owner" in pid_policy
assert "link_count==1" in pid_policy
assert "(mode&(S_IWGRP|S_IWOTH))==0" in pid_policy
assert "open(path,O_WRONLY|O_CREAT|O_NOFOLLOW|O_NONBLOCK,0600)" in pid_policy
assert "fstat(fd,&status)" in pid_policy
assert "fchmod(fd,0600)" in pid_policy
assert "ftruncate(fd,0)" in pid_policy
assert "test_pidfile_open_rejects_symlink_without_truncating_target" in lock_tests
assert "test_pidfile_open_rejects_fifo_without_blocking" in lock_tests
assert "test_pidfile_open_rejects_hard_link_before_truncation" in lock_tests
assert "test_pidfile_open_truncates_only_validated_owned_regular_file" in lock_tests
assert "write_result=write_fn(stream,pid,context);" in pid_policy
assert "close_result=close_fn(stream,context);" in pid_policy
assert "if(write_result<0)" in pid_policy
assert "if(close_result<0&&saved_errno==0)" in pid_policy
assert "unlink_fn(path,opened_status,context)" in pid_policy
LOCK_POLICY = (ROOT / "trunk/user/p910nd/p910nd_lock_policy.h").read_text()
assert '#include "p910nd_lock_policy.h"' in SOURCE
lock_policy = compact_c(LOCK_POLICY)
assert "#defineP910ND_LOCK_MAX_EINTR_RETRIES8U" in lock_policy
assert "p910nd_lock_apply_with_retry" in lock_policy
assert "if(saved_errno!=EINTR||retries>=P910ND_LOCK_MAX_EINTR_RETRIES)" in lock_policy
assert "S_ISREG(mode)" in lock_policy
assert "actual_owner==owner" in lock_policy
assert "link_count==1" in lock_policy
assert "(mode&(S_IWGRP|S_IWOTH))==0" in lock_policy
assert "test_lock_metadata_requires_owned_private_regular_inode" in lock_tests
assert "test_lock_open_rejects_symbolic_links" in lock_tests
assert "test_lock_metadata_detects_hard_link_aliases" in lock_tests

lock_start = SOURCE.index("int get_lock(")
lock_end = SOURCE.index("/* Initializes the buffer", lock_start)
lock_source = compact_c(SOURCE[lock_start:lock_end])
assert "open(lockname,O_CREAT|O_RDWR|O_NOFOLLOW,0600)" in lock_source
assert "fstat(fd,&status)" in lock_source
assert "p910nd_lock_file_metadata_valid(status.st_mode,geteuid(),status.st_uid,status.st_nlink)" in lock_source
lock_apply_match = re.search(
    r"static\s+int\s+p910nd_lock_set_blocking\(", SOURCE
)
assert lock_apply_match is not None
lock_apply_start = lock_apply_match.start()
lock_apply_end = SOURCE.index("int get_lock(", lock_apply_start)
lock_apply_source = compact_c(SOURCE[lock_apply_start:lock_apply_end])
assert "fcntl(fd,F_SETLKW,lock)" in lock_apply_source
assert "p910nd_lock_apply_with_retry(fd,&lplock,p910nd_lock_set_blocking)" in lock_source
assert "test_lock_acquire_retries_eintr_with_a_hard_limit" in lock_tests
assert "lockfd=fd;" in lock_source
assert "close(fd);" in lock_source
assert "lockfd=-1;" in lock_source
assert lock_source.index("fstat(fd,&status)") < lock_source.index("p910nd_lock_apply_with_retry")
assert lock_source.index("p910nd_lock_file_metadata_valid") < lock_source.index("p910nd_lock_apply_with_retry")
assert "errno=saved_errno;" in pid_policy
pid_tests = (ROOT / "scripts/test_p910nd_sigpipe.c").read_text()
for marker in (
    "test_pidfile_publish_requires_write_and_close_success",
    "test_pidfile_write_failure_closes_and_unlinks_partial_marker",
    "test_pidfile_close_failure_unlinks_marker",
    "test_pidfile_write_error_remains_primary_when_close_also_fails",
    "test_pidfile_invalid_arguments_fail_before_consuming_stream",
    "test_pidfile_unlink_never_removes_a_replacement_inode",
    "test_pidfile_unlink_is_idempotent_for_the_owned_inode",
):
    assert marker in pid_tests

assert "test_monotonic_timespec_policy" in (ROOT / "scripts/test_p910nd_sigpipe.c").read_text()
assert "test_eof_completion_waits_for_buffer_drain" in pid_tests
assert "test_read_interest_stops_after_stream_error" in pid_tests
assert "test_accept_retries_transient_connection_errors" in pid_tests

assert "test_byte_counters_do_not_overflow_signed_int" in pid_tests
assert "$(PROG): p910nd.c p910nd_io_policy.h p910nd_sigpipe_policy.h p910nd_accept_policy.h p910nd_pidfile_policy.h p910nd_lock_policy.h" in MAKEFILE
assert "$(CC) -o $@ p910nd.c $(CFLAGS) $(DEFINES) $(LIBS)" in MAKEFILE

read_start = SOURCE.index("ssize_t readBuffer(")
write_start = SOURCE.index("ssize_t writeBuffer(", read_start)
read_body = compact(SOURCE[read_start:write_start])
assert "p910nd_read_retry_eintr(b->infd, b->buffer + b->endidx, avail, read)" in read_body
assert "if (p910nd_io_would_block(errno))" in read_body

copy_start = SOURCE.index("int copy_stream(")
copy_end = SOURCE.index("int one_job(", copy_start)
copy = compact(SOURCE[copy_start:copy_end])
assert "errno == EINTR && p910nd_io_retry_on_eintr(errno, &select_interruptions)" in copy
assert "p910nd_io_retry_progress(&select_interruptions)" in copy
assert "clock_gettime(CLOCK_MONOTONIC" in copy
assert "gettimeofday(" not in copy
assert "p910nd_timespec_deadline_reached" in copy
assert "p910nd_timespec_elapsed" in copy
assert "p910nd_timespec_add_milliseconds" in copy

write_body = compact(SOURCE[write_start:copy_start])
assert "p910nd_write_retry_eintr(b->outfd, b->buffer + b->startidx, avail, write)" in write_body
assert "if (result < 0 && p910nd_io_would_block(errno))" in write_body
assert "p910nd_write_no_progress(result, avail)" in write_body
assert "p910nd_buffer_finish_after_eof( b->eof_read, (size_t)b->bytes, b->err)" in write_body
assert "int timeout_expired = 0;" in copy
assert "if (timeoutparam > 0 && !timeout_expired)" in copy
assert "networkToPrinterBuffer.eof_read = 1;" in copy
assert "p910nd_buffer_finish_after_eof( networkToPrinterBuffer.eof_read, (size_t)networkToPrinterBuffer.bytes, networkToPrinterBuffer.err)" in copy
assert "networkToPrinterBuffer.eof_sent = 1;" not in copy
assert "timeout_expired = 1;" in copy

assert re.search(r"p910nd_byte_count_t\s+totalin\s*;", SOURCE)
assert re.search(r"p910nd_byte_count_t\s+totalout\s*;", SOURCE)
assert "p910nd_byte_count_add(b->totalin, (size_t)result)" in compact(SOURCE)
assert "p910nd_byte_count_add(b->totalout, (size_t)result)" in compact(SOURCE)
assert "Finished job: %llu/%llu bytes sent to printer" in SOURCE
assert "%llu/%llu bytes sent to network" in SOURCE
assert "errno = EIO;" in write_body

# Opening the default printer path must not retain open_printer()'s
# automatic local array in the global device pointer across retries.
open_printer_start = SOURCE.index("int open_printer(")
open_printer_end = SOURCE.index("int get_lock(", open_printer_start)
open_printer = re.sub(
    r"/[*].*?[*]/", "", SOURCE[open_printer_start:open_printer_end], flags=re.S
)
assert re.search(r"const\s+char\s*\*\s*printer_device\s*;", open_printer)
assert re.search(
    r"printer_device\s*=\s*device\s*\?\s*device\s*:\s*lpname\s*;",
    open_printer,
)
assert re.search(r"open\s*\(\s*printer_device\s*,", open_printer)
assert re.search(
    r'dolog\s*\(\s*LOGOPTS\s*,\s*"%s: %m, will try opening later\\n"'
    r'\s*,\s*printer_device\s*\)',
    open_printer,
)
assert not re.search(r"device\s*=\s*lpname\s*;", open_printer)

# accept(2) overwrites addrlen with the actual peer-address length.
# The server is dual-stack, so each iteration must reset the sockaddr storage
# and its capacity before accepting a new IPv4/IPv6 peer.
server_start = SOURCE.index("void server(")
server_end = SOURCE.index("int is_standalone(", server_start)
server = compact_c(SOURCE[server_start:server_end])
accept_loop = (
    "for(;;){"
    "clientlen=sizeof(client);"
    "memset(&client,0,sizeof(client));"
    "for(;;){"
    "fd=accept(netfd,(structsockaddr*)&client,&clientlen);"
    "if(fd>=0){p910nd_io_retry_progress(&accept_interruptions);break;}"
    "if(errno==EINTR){"
    "if(p910nd_io_retry_on_eintr(errno,&accept_interruptions))continue;"
    "break;"
    "}"
    "p910nd_io_retry_progress(&accept_interruptions);"
    "if(!p910nd_accept_error_should_retry(errno))break;"
    "}"
    "if(fd<0)break;"
)
assert accept_loop in server, (
    "server must reset accept address storage/length on every iteration "
    "and retry interrupted or transient network accept errors"
)
accept_loop_at = server.index(accept_loop)
assert accept_loop_at < server.index("get_ip_str((structsockaddr*)&client", accept_loop_at)
assert accept_loop_at < server.index("hosts_ctl(", accept_loop_at) if "hosts_ctl(" in server else True

# A duplicate standalone start blocks in F_SETLKW while the current server
# owns the printer lock. It must not replace the live PID record until the
# lock is actually acquired, otherwise stopproc can target the waiting child.
server_start = SOURCE.index("void server(")
server_end = SOURCE.index("int is_standalone(", server_start)
server_lifecycle = compact(SOURCE[server_start:server_end])
lock_acquire = "if (get_lock(lpnumber) == 0) exit(1);"
pidfile_open = "pidfd = p910nd_open_pidfile(pidfilename, geteuid(), &pidfile_status)"
pidfile_stream = 'f = fdopen(pidfd, "w")'
assert lock_acquire in server_lifecycle
assert pidfile_open in server_lifecycle
assert pidfile_stream in server_lifecycle
assert server_lifecycle.index("setsid()") < server_lifecycle.index(lock_acquire)
assert server_lifecycle.index(lock_acquire) < server_lifecycle.index(pidfile_open) < server_lifecycle.index(pidfile_stream), (
    "p910nd must validate the PID inode after acquiring its singleton lock"
)

server_compact = compact_c(SOURCE[server_start:server_end])
assert "p910nd_finish_pidfile(f,pidfilename,getpid(),&pidfile_status,p910nd_pidfile_write_record," in server_compact
assert "p910nd_pidfile_close_stream,p910nd_pidfile_unlink_path,NULL)<0" in server_compact
pid_failure_at = server_lifecycle.index("p910nd_finish_pidfile(")
pid_failure_end = server_lifecycle.index("exit(1);", pid_failure_at)
pid_failure = server_lifecycle[pid_failure_at:pid_failure_end]
assert "cannot publish PID" in pid_failure
assert "free_lock();" in pid_failure

pid_open_failure_at = server_lifecycle.index("if (pidfd < 0)")
pid_open_failure_end = server_lifecycle.index("exit(1);", pid_open_failure_at)
assert "free_lock();" in server_lifecycle[pid_open_failure_at:pid_open_failure_end]
pid_stream_failure_at = server_lifecycle.index("if (f == NULL)", pid_open_failure_at)
pid_stream_failure_end = server_lifecycle.index("exit(1);", pid_stream_failure_at)
pid_stream_failure = server_lifecycle[pid_stream_failure_at:pid_stream_failure_end]
assert "close(pidfd);" in pid_stream_failure
assert "p910nd_pidfile_unlink_if_same(pidfilename, &pidfile_status);" in pid_stream_failure
assert "free_lock();" in pid_stream_failure

# Every post-publication server startup/accept failure must retire the PID
# record as well as release the singleton lock.
server_source = SOURCE[server_start:server_end]
gai_error_at = server_source.index("if (gai_result != 0)")
gai_error_end = server_source.index("ressave = res", gai_error_at)
gai_error = server_source[gai_error_at:gai_error_end]
assert "gai_strerror(gai_result)" in gai_error
assert "p910nd_pidfile_unlink_if_same(pidfilename, &pidfile_status);" in gai_error
assert "free_lock();" in gai_error
assert "exit(1);" in gai_error

listener_failure_at = server_source.index("if (res == NULL)", server_source.index("while (res)"))
listener_failure_end = server_source.index("for (;;)", listener_failure_at)
listener_failure = server_source[listener_failure_at:listener_failure_end]
assert "p910nd_pidfile_unlink_if_same(pidfilename, &pidfile_status);" in listener_failure
assert "freeaddrinfo(ressave);" in listener_failure
assert "free_lock();" in listener_failure
assert "exit(1);" in listener_failure

# The optional getprotobyname path also aborts after PID publication.
protocol_failure_at = server_source.index('if ((proto = getprotobyname("tcp")) == NULL)')
protocol_failure_end = server_source.index("exit(1);", protocol_failure_at)
protocol_failure = server_source[protocol_failure_at:protocol_failure_end]
assert "p910nd_pidfile_unlink_if_same(pidfilename, &pidfile_status);" in protocol_failure
assert "freeaddrinfo(ressave);" in protocol_failure
assert "free_lock();" in protocol_failure

accept_failure_at = server_source.index('dolog(LOGOPTS, "accept: %m')
accept_failure = server_source[accept_failure_at:]
assert "(void)close(netfd);" in accept_failure
assert "p910nd_pidfile_unlink_if_same(pidfilename, &pidfile_status);" in accept_failure
assert accept_failure.index("(void)close(netfd);") < accept_failure.index("p910nd_pidfile_unlink_if_same(pidfilename, &pidfile_status);") < accept_failure.index("free_lock();")


# inetd mode must expose lock, stream and printer-close failures to its caller.
one_job_start = SOURCE.index("int one_job(")
one_job_end = SOURCE.index("void server(", one_job_start)
one_job = compact_c(SOURCE[one_job_start:one_job_end])
assert "if(get_lock(lpnumber)==0)return-1;" in one_job
assert "if(copy_stream(0,lp)<0)" in one_job
assert "saved_errno=errno?errno:EIO;" in one_job
assert "if(close(lp)<0&&saved_errno==0)" in one_job
assert "errno=saved_errno;return-1;" in one_job
assert "return0;" in one_job
assert "return one_job(lpnumber) < 0 ? 1 : 0;" in main_compact
integration_script = (ROOT / "scripts/test_p910nd_sigpipe.sh").read_text()
for marker in (
    "LOCKFILE_DIR",
    'os.symlink("/dev/null", lock_path)',
    'run_job("/dev/null")',
    'run_job("/dev/full")',
    "inetd invocation hid the singleton-lock failure",
    "inetd invocation hid the printer write failure",
    "p910nd inetd job status propagation: PASS",
):
    assert marker in integration_script, marker


TEST_SCRIPT = (ROOT / "scripts/test_p910nd_sigpipe.sh").read_text()
PID_TEST = (ROOT / "scripts/test_p910nd_sigpipe.c").read_text()
assert '"/p910%cd"' in SOURCE
assert 'lock_path = os.path.join(lock_dir, "p9100d")' in TEST_SCRIPT

pid_policy = compact_c(PID_POLICY)
assert "p910nd_pidfile_path_is_same" in pid_policy
assert "lstat(path,&path_status)" in pid_policy
assert "path_status.st_dev!=opened_status->st_dev" in pid_policy
assert "path_status.st_ino!=opened_status->st_ino" in pid_policy
assert "p910nd_pidfile_unlink_if_same" in pid_policy
assert "p910nd_pidfile_path_is_same(path,opened_status)" in pid_policy
open_policy_start = pid_policy.index("p910nd_open_pidfile(")
open_policy_end = pid_policy.index("typedefint(*p910nd_pidfile_write_fn", open_policy_start)
open_policy = pid_policy[open_policy_start:open_policy_end]
assert open_policy.index("p910nd_pidfile_path_is_same(path,&status)") < open_policy.index("ftruncate(fd,0)")
assert "structstat*opened_status" in open_policy
assert "typedefint(*p910nd_pidfile_unlink_fn)(constchar*path,conststructstat*opened_status,void*context)" in pid_policy

assert "p910nd_open_pidfile(pidfilename,geteuid(),&pidfile_status)" in server_compact
assert "p910nd_finish_pidfile(f,pidfilename,getpid(),&pidfile_status," in server_compact
assert "p910nd_pidfile_path_is_same(pidfilename,&pidfile_status)" in server_compact
assert "p910nd_pidfile_unlink_if_same(pidfilename,&pidfile_status)" in server_compact
assert "unlink(pidfilename)" not in server_compact
assert "test_pidfile_unlink_never_removes_a_replacement_inode" in PID_TEST
assert "test_pidfile_unlink_is_idempotent_for_the_owned_inode" in PID_TEST
print("p910nd version exit, inetd status, bidirectional SIGPIPE, stream-I/O and inode-bound PID cleanup source contract: PASS")
