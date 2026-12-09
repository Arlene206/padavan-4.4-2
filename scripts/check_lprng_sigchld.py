#!/usr/bin/env python3
from pathlib import Path

source = Path("trunk/user/LPRng/src/src/common/lpd.c").read_text()

ioctl_helper = source.index("static int" + chr(10) + "lpd_system_printer_status(")
ioctl_header = source.index("#include <sys/ioctl.h>")
assert ioctl_header < ioctl_helper, "ioctl must be declared before the early printer-status adapter"
assert source.count("#include <sys/ioctl.h>") == 1
printer_policy = Path("trunk/user/LPRng/src/src/include/lpd_printer_io_policy.h").read_text()
printer_test = Path("trunk/user/LPRng/src/src/tests/lpd_printer_io_policy.c").read_text()
dispatch_source = Path("trunk/user/LPRng/src/src/common/lpd_dispatch.c").read_text()
fd_policy = Path("trunk/user/LPRng/src/src/include/lpd_printer_fd_policy.h").read_text()
fd_test = Path("trunk/user/LPRng/src/src/tests/lpd_printer_fd_policy.c").read_text()
start = source.rindex("void sig_child(int sig)")
opening = source.index("{", start)
depth = 0
for position in range(opening, len(source)):
    if source[position] == "{":
        depth += 1
    elif source[position] == "}":
        depth -= 1
        if depth == 0:
            handler = source[opening + 1:position]
            break
else:
    raise AssertionError("incomplete SIGCHLD handler")

for forbidden in ("waitpid(", "fopen(", "fprintf(", "fclose(",
                  "sleep(", "check_prn_status(", "syslog("):
    assert forbidden not in handler, "unsafe SIGCHLD work: " + forbidden
assert "lpd_sigchld_pending = 1" in handler
assert "errno = saved_errno" in handler
assert "lpd_reap_children_with_retry(" in source
assert "lpd_process_pending_children();" in source
assert "sigprocmask(SIG_BLOCK, &child_set, &previous_set)" in source
assert "select_timeout.tv_sec = 1" in source
assert "lptstatus.busy = FALSE" in source

assert '#include <process_io_retry_policy.h>' in source
legacy_start = source.index("static int read_lpd_pidfile_legacy(pid_t *pid)")
legacy_end = source.index("static int read_lpd_pidfile(pid_t *pid)", legacy_start)
legacy_reader = source[legacy_start:legacy_end]
legacy_policy = Path("trunk/user/LPRng/src/src/include/lpd_pidfile_policy.h").read_text()
legacy_test = Path("trunk/user/LPRng/src/src/tests/lpd_pidfile_policy.c").read_text()
assert "lpd_pidfile_read_legacy_bounded(" in legacy_reader
assert "process_io_system_read," in legacy_reader
assert "NULL) < 0" in legacy_reader
assert "process_io_read(" not in legacy_reader
assert "if (errno == EINTR)" not in legacy_reader
assert "while (used <" not in legacy_reader
assert "do {" not in legacy_reader
assert "process_io_read_with_retry(" in legacy_policy
assert "test_legacy_pid_read_stops_after_retry_budget" in legacy_test
assert "test_legacy_pid_read_rejects_oversized_records" in legacy_test

def handler_body(signature):
    start = source.rindex(signature)
    opening = source.index("{", start)
    depth = 0
    for position in range(opening, len(source)):
        if source[position] == "{":
            depth += 1
        elif source[position] == "}":
            depth -= 1
            if depth == 0:
                return source[opening + 1:position]
    raise AssertionError("incomplete handler: " + signature)


cleanup_handler = handler_body("void sig_cleanup(int sig)")
assert "_exit(0);" in cleanup_handler
assert "    exit(" not in cleanup_handler
for forbidden in ("fopen(", "fprintf(", "fclose(", "syslog(", "kill("):
    assert forbidden not in cleanup_handler, "unsafe cleanup-handler work: " + forbidden

remove_handler = handler_body("void sig_remove(int sig)")

# A file descriptor returned by open(2) may be zero when stdin is closed.
# Keep -1 as the unopened/error sentinel, and use the same policy for dispatch
# and the externally visible printer-status helper.
printer_fd_main = handler_body("int main(int argc, char *argv[])")
assert printer_fd_main.index("fd_print = -1;") < printer_fd_main.index(
    "pidfile_state = read_lpd_pidfile(&pid)")
printer_fd_status = handler_body("void checkstatus_usb_par()")
assert "lpd_printer_fd_is_valid(fd_print)" in printer_fd_status
assert "fd_print <= 0" not in printer_fd_status
dispatch_receive_start = dispatch_source.index("case REQ_RECV:")
dispatch_receive_end = dispatch_source.index("case REQ_DSHORT:", dispatch_receive_start)
dispatch_receive = dispatch_source[dispatch_receive_start:dispatch_receive_end]
assert '#include "lpd_printer_fd_policy.h"' in dispatch_source
assert "lpd_printer_fd_is_valid(fd_print)" in dispatch_receive
assert dispatch_receive.index("lpd_printer_fd_is_valid(fd_print)") < dispatch_receive.index("Receive_job(")
assert "fd_print <= 0" not in dispatch_receive
assert "return fd >= 0;" in fd_policy
for marker in ("test_negative_descriptor_is_invalid",
               "test_descriptor_zero_is_valid",
               "test_positive_descriptor_is_valid",
               "LPR printer descriptor validity policy: PASS"):
    assert marker in fd_test, marker

assert "int saved_errno = errno;" in remove_handler
assert "lptstatus.pid" not in remove_handler
assert "sig_atomic_t worker_pid_snapshot;" in remove_handler
assert "worker_pid_snapshot = lpd_signal_worker_pid;" in remove_handler
assert "kill((pid_t)worker_pid_snapshot, SIGKILL)" in remove_handler
assert "static volatile sig_atomic_t lpd_signal_worker_pid;" in source
assert "sizeof(pid_t) <= sizeof(sig_atomic_t)" in source
assert "errno = saved_errno;" in remove_handler

copy_start = source.index("int copy_stream(int fd,int f)")
copy_end = source.index("void processReq_Raw(int fd)", copy_start)
copy_stream = source[copy_start:copy_end]
assert "process_io_read(fd, buffer, sizeof(buffer))" in copy_stream
assert "process_io_write(f, &buffer[index], countread)" in copy_stream
assert "nwrite <= 0" in copy_stream
assert "errno = EIO" in copy_stream
assert "index += nwrite;" in copy_stream
assert "while ((nread = read(" not in copy_stream
assert "nwrite=write(" not in copy_stream
assert "if (nread < 0)" in copy_stream

assert '#include "lpd_socket_send_policy.h"' in source
send_policy = Path("trunk/user/LPRng/src/src/include/lpd_socket_send_policy.h").read_text()
send_test = Path("trunk/user/LPRng/src/src/tests/lpd_socket_send_policy.c").read_text()
send_adapter_signature = "static ssize_t" + chr(10) + "lpd_system_send("
send_adapter = handler_body(send_adapter_signature)
write_adapter_signature = "static ssize_t" + chr(10) + "lpd_system_write("
write_adapter = handler_body(write_adapter_signature)
assert "return lpd_socket_send_no_sigpipe(fd, buffer, length);" in send_adapter
assert "send(fd, buffer, length, MSG_NOSIGNAL)" in send_policy
assert "test_disconnected_peer_returns_epipe_without_sigpipe" in send_test
assert "return write(fd, buffer, length);" in write_adapter
ack_helper = handler_body("void send_ack_packet(int *talk, int ack)")
assert "unsigned char ack_byte = (unsigned char)ack;" in ack_helper
assert "lpd_send_all_with_retry(*talk, &ack_byte, sizeof(ack_byte)," in ack_helper
assert "lpd_system_send, NULL" in ack_helper
assert "lpd_system_write" not in ack_helper
assert "strlen(" not in ack_helper
assert "talk == NULL || *talk < 0" in ack_helper
assert source.count("lpd_send_all_with_retry(") == 2
response_helper = handler_body("lpd_send_client_response(int sockfd")
assert "if (lpd_send_all_with_retry(" in response_helper
assert "saved_errno = errno != 0 ? errno : EIO;" in response_helper
assert response_helper.index("free(*request_buffer)") < response_helper.index("(void)closesocket(sockfd);")
assert response_helper.index("(void)closesocket(sockfd);") < response_helper.index("lpd_reset_close_printer_port();")
assert response_helper.index("lpd_reset_close_printer_port();") < response_helper.index("errno = saved_errno;")
assert "send(sockfd" not in source
assert "write( *talk" not in source
assert "process_io_retry_interrupted(&interruptions)" in send_policy
for marker in ("test_partial_sends_and_eintr_deliver_complete_payload",
               "test_retry_budget_resets_after_progress",
               "test_eintr_exhaustion_is_bounded",
               "test_non_eintr_and_zero_progress_fail_without_retry",
               "test_zero_byte_ack_is_sent_as_one_binary_byte"):
    assert marker in send_test

recv_start = source.index("DWORD RECV(int sockfd , PBYTE pRcvbuf , DWORD dwlen , DWORD timeout)")
wait_start = source.index("int waitsock(int sockfd , int sec , int usec)", recv_start)
reset_start = source.index("void reset_printer(int sec)", wait_start)
recv_body = source[recv_start:wait_start]
wait_body = source[wait_start:reset_start]
assert "ready <= 0" in recv_body
assert "process_io_read(sockfd, pRcvbuf, (size_t)dwlen)" in recv_body
assert "recv(sockfd" not in recv_body
assert "sockfd < 0 || sockfd >= FD_SETSIZE" in wait_body
assert wait_body.index("sockfd >= FD_SETSIZE") < wait_body.index("FD_SET(sockfd")
assert "process_io_retry_interrupted(&interruptions)" in wait_body

raw_listener = source.split("if ((netfd = socket", 1)[1].split("#endif", 1)[0]
assert "netfd >= FD_SETSIZE" in raw_listener
lpr_guard_start = source.index(
    "if (sockfd < 0 || sockfd >= FD_SETSIZE", source.index("sockfd_ASUS = socket")
)
lpr_listeners = source[lpr_guard_start:source.index("while(TRUE)", lpr_guard_start)]
assert "sockfd >= FD_SETSIZE" in lpr_listeners
assert "sockfd_ASUS >= FD_SETSIZE" in lpr_listeners
assert lpr_listeners.index("sockfd_ASUS >= FD_SETSIZE") < lpr_listeners.index("FD_ZERO(&afds)")
assert "nfds = MAX(nfds, netfd)" in lpr_listeners
open_start = source.index("int open_printer(void)")
copy_start = source.index("int copy_stream(int fd,int f)", open_start)
open_printer = source[open_start:copy_start]
assert 'open("/dev/usb/lp0",O_RDWR)' in open_printer
assert 'open("/dev/lp0",O_RDWR)' in open_printer
assert 'open("dev/lp0",O_RDWR)' not in open_printer
process_start = source.index("int processReq(int sockfd, int reject_busy)")
open_start = source.index("case NET_CMD_ID_OPEN:", process_start)
close_start = source.index("case NET_CMD_ID_CLOSE:", open_start)
open_command = source[open_start:close_start]
assert "if(fdPRN < 0)" in open_command
assert "if(fdPRN == 0)" not in open_command

# /proc printer discovery may be unavailable or lack a status line. The
# probe must retain the existing g_useUsb default instead of falling off
# the end of this non-void function.
usb_probe = handler_body("int check_par_usb_prn()")
assert usb_probe.rstrip().endswith("return(g_useUsb);")

# Both legacy printer-status helpers are active function definitions.  A
# dangling block-comment terminator after them breaks the LPRng translation
# unit before it can be linked.
assert "int check_par_usb_prn()//JY: 20031104 change to int from void" in source
assert "void checkstatus_usb_par()" in source
assert "}\\n*/\\n\\n/*JY1114: check printer status*/" not in source


usb_probe_procfs = usb_probe.split("#else", 1)[1].split("#endif", 1)[0]
status_branch_start = usb_probe_procfs.index('if(strncmp(buf , "status: "')
assert "return(g_useUsb)" not in usb_probe_procfs[status_branch_start:]
assert usb_probe_procfs.index("fclose(fp);") > usb_probe_procfs.index("while ( fgets")


read_start = source.index("case NET_CMD_ID_READ:")
read_break = source.index("                    break;", read_start)
read_end = source.index("                free(para_buf);", read_break)
read_branch = source[read_start:read_end]
assert "lpd_decode_read_length(" in read_branch
assert "pHdrCmd->ParaLength" in read_branch
assert "para_buf[0]" not in read_branch
assert "para_buf[1]" not in read_branch
assert "lpd_printer_read_count((int)len, read_result, &read_count)" in read_branch
assert "if (read_result < 0)" not in read_branch
assert "if (result > requested)" in printer_policy
assert "select(sockfd + 1" in wait_body

# accept(2) does not guarantee a peer sockaddr on failure. Never pass the
# uninitialized cli_addr to inet_ntoa() until the descriptor has been checked.
accept_dispatch = source.index("if(FD_ISSET(sockfd_ASUS, &rfds))")
accept_guard = source.index("if(clisockfd < 0)", accept_dispatch)
peer_address_copy = source.index("strcpy(clientaddr , inet_ntoa(cli_addr.sin_addr));", accept_dispatch)
accept_calls = [
    source.index("accept(sockfd_ASUS,", accept_dispatch),
    source.index("accept(sockfd,", accept_dispatch),
    source.index("accept(netfd,", accept_dispatch),
]
assert max(accept_calls) < accept_guard < peer_address_copy


auth = Path("trunk/user/LPRng/src/src/common/user_auth.c").read_text()
child_source = Path("trunk/user/LPRng/src/src/common/child.c").read_text()
wait_policy = Path("trunk/user/LPRng/src/src/include/lpd_exact_child_wait_policy.h").read_text()
wait_test = Path("trunk/user/LPRng/src/src/tests/lpd_exact_child_wait_policy.c").read_text()
assert '#include "lpd_exact_child_wait_policy.h"' in child_source
assert auth.count("plp_waitpid_with_retry(pid, &procstatus)") == 2
assert "while( (n = waitpid(pid,&procstatus,0)) != pid )" not in auth
assert "return plp_waitpid(pid, (plp_status_t *)status, options);" in child_source
assert "#define LPD_EXACT_CHILD_WAIT_MAX_EINTR_RETRIES 8U" in wait_policy
assert "interruptions >= LPD_EXACT_CHILD_WAIT_MAX_EINTR_RETRIES" in wait_policy
for marker in ("test_exact_child_retries_eintr_and_preserves_status",
               "test_exact_retry_budget_allows_eight_interruptions",
               "test_exact_retry_exhaustion_returns_eintr",
               "test_exact_wait_fails_fast_for_non_eintr_errors",
               "test_exact_wait_rejects_invalid_inputs_and_unexpected_results"):
    assert marker in wait_test


auth = Path("trunk/user/LPRng/src/src/common/user_auth.c").read_text()
child_source = Path("trunk/user/LPRng/src/src/common/child.c").read_text()
child_header = Path("trunk/user/LPRng/src/src/include/child.h").read_text()
linelist_source = Path("trunk/user/LPRng/src/src/common/linelist.c").read_text()
lpc_source = Path("trunk/user/LPRng/src/src/common/lpc.c").read_text()
lpq_source = Path("trunk/user/LPRng/src/src/common/lpq.c").read_text()
assert auth.count("plp_waitpid_with_retry(pid, &procstatus)") == 2
assert "lpd_auth_waitpid_system" not in auth
assert "plp_waitpid_with_retry" in child_header
assert '#include "lpd_exact_child_wait_policy.h"' in child_source
assert "return plp_waitpid(pid, (plp_status_t *)status, options);" in child_source
child_source_compact = " ".join(child_source.split())
assert ("lpd_wait_exact_child_with_retry(pid, statusPtr, "
        "plp_waitpid_exact_callback, NULL);") in child_source_compact
assert linelist_source.count("plp_waitpid_with_retry(pid,&status)") == 1
assert "while( (n = plp_waitpid(pid,&status,0)) != pid )" not in linelist_source
assert lpc_source.count("plp_waitpid_with_retry(pid,&status)") == 1
assert "while( (result = plp_waitpid(pid,&status,0)) != pid )" not in lpc_source
assert lpq_source.count("plp_waitpid_with_retry(pid,&procstatus)") == 1
assert "while( (n = plp_waitpid(pid,&procstatus,0)) != pid )" not in lpq_source


status_fn = handler_body("void check_prn_status(char *status_prn, char *cliadd_prn)")
open_check = status_fn.index("if (STATUSFILE == NULL)")
status_write = status_fn.index("fprintf(STATUSFILE")
status_close = status_fn.index("fclose(STATUSFILE)")
assert open_check < status_write < status_close
assert "syslog(LOG_ERR, " in status_fn[open_check:status_write]


# A failed file_lock() is not permission to read or mutate shared printer state.
# Descriptor zero remains a valid lock; every negative return must fail closed.
_lock_policy = Path("trunk/user/LPRng/src/src/include/lpd_printer_lock_policy.h").read_text()
_lock_test = Path("trunk/user/LPRng/src/src/tests/lpd_printer_lock_policy.c").read_text()
assert '#include "lpd_printer_lock_policy.h"' in source
assert "return lock_fd >= 0;" in _lock_policy
for _marker in ("test_failed_lock_never_authorizes_shared_state_changes",
                "test_descriptor_zero_is_a_valid_lock",
                "LPRng printer-state lock fail-closed policy: PASS"):
    assert _marker in _lock_test, _marker

# Extract main here; the later daemon-startup contract also uses main_body.
main_body = handler_body("int main(int argc, char *argv[])")
_reconcile_start = main_body.index('lock = file_lock("printer")')
_reconcile_end = main_body.index("#ifdef Raw_Printing_with_ASUS", _reconcile_start)
_reconcile = main_body[_reconcile_start:_reconcile_end]
assert "if (lpd_printer_lock_is_held(lock)) {" in _reconcile
assert _reconcile.index("lpd_printer_lock_is_held(lock)") < _reconcile.index('nvram_set_int_temp("MFP_busy", 0)')
assert _reconcile.index('nvram_set_temp("u2ec_busyip", "")') < _reconcile.index("file_unlock(lock)")

_raw_start = main_body.index("else if(FD_ISSET(netfd, &rfds))")
_raw_end = main_body.index("#endif", _raw_start)
_raw_dispatch = main_body[_raw_start:_raw_end]
assert _raw_dispatch.index('file_lock("printer")') < _raw_dispatch.index("if (!lpd_printer_lock_is_held(lock))")
assert _raw_dispatch.index("if (!lpd_printer_lock_is_held(lock))") < _raw_dispatch.index("continue;") < _raw_dispatch.index("nvram_match(")
assert _raw_dispatch.index("nvram_match(") < _raw_dispatch.index("accept(netfd,")

_reservation_start = main_body.index('lock = file_lock("printer")', _raw_end)
_reservation_end = main_body.index("childpid = fork()", _reservation_start)
_reservation = main_body[_reservation_start:_reservation_end]
assert _reservation.index("if (!lpd_printer_lock_is_held(lock))") < _reservation.index('nvram_invmatch("MFP_busy", "0")')
assert _reservation.index("(void)close(clisockfd);") < _reservation.index("continue;")
_publication_pos = _reservation.index("if (lpd_printer_reservation_publish(")
_publication_path = _reservation[_publication_pos:]
_first_publication_unlock = _publication_path.index("file_unlock(lock)")
_publication_close = _publication_path.index("close(clisockfd);")
_publication_continue = _publication_path.index("continue;")
_success_publication_unlock = _publication_path.rindex("file_unlock(lock)")
assert _first_publication_unlock < _publication_close < _publication_continue
assert _publication_continue < _success_publication_unlock
assert "nvram_set_int_temp(\"MFP_busy\", 1)" not in source

_reservation_policy = Path("trunk/user/LPRng/src/src/include/lpd_printer_reservation_policy.h").read_text()
_reservation_test = Path("trunk/user/LPRng/src/src/tests/lpd_printer_reservation_policy.c").read_text()
assert '#include "lpd_printer_reservation_policy.h"' in source
assert "lpd_printer_reservation_publish(" in _reservation_policy
assert "lpd_printer_reservation_rollback(" in _reservation_policy
assert "return nvram_set_int_temp(\"MFP_busy\", busy_value);" in source
assert "return nvram_set_temp(\"u2ec_busyip\", owner);" in source
for _marker in ("test_complete_reservation_publishes_busy_then_owner",
                "test_busy_publication_failure_rolls_back_uncertain_marker",
                "test_owner_publication_failure_rolls_back_busy_marker",
                "test_failed_busy_rollback_retains_fail_closed_marker",
                "test_invalid_callbacks_fail_without_side_effects",
                "LPRng printer reservation publication policy: PASS"):
    assert _marker in _reservation_test, _marker

_rollback_check_start = source.index("static void\nlpd_rollback_failed_fork(void *context)")
_rollback_check_open = source.index("{", _rollback_check_start)
_rollback_check_depth = 0
for _rollback_check_position in range(_rollback_check_open, len(source)):
    if source[_rollback_check_position] == "{":
        _rollback_check_depth += 1
    elif source[_rollback_check_position] == "}":
        _rollback_check_depth -= 1
        if _rollback_check_depth == 0:
            _rollback_validation = source[_rollback_check_open + 1:_rollback_check_position]
            break
else:
    raise AssertionError("incomplete rollback integration helper")
assert _rollback_validation.index("if (!lpd_printer_lock_is_held(lock))") < _rollback_validation.index("lptstatus.busy = FALSE;")
assert _rollback_validation.index("lptstatus.busy = FALSE;") < _rollback_validation.index("file_unlock(lock);")
assert _rollback_validation.index("file_unlock(lock);") < _rollback_validation.index("(void)close(*client_fd);")
assert "cannot lock printer state after failed LPD fork" in _rollback_validation

# Printer status and write byte counts must fail closed before any pointer use.
assert '#include "lpd_printer_io_policy.h"' in source
assert "lpd_system_printer_status(int fd, int *status" in source
assert source.count("lpd_printer_status_with(") == 4
assert "ioctl(fdPRN,LPGETSTATUS" not in source
assert source.count("lpd_printer_write_progress(") == 2
assert source.count("lpd_printer_read_count(") == 1
assert "lpd_printer_read_count((int)len, read_result, &read_count)" in source
assert "pbuf.len = chunk_len - res_fwrite" in source
assert "pbuf.buf = write_buf + res_fwrite" in source
assert "if (write_failed || res_fwrite != chunk_len)" in source
for token in ("result < 0 && saved_errno > 0 ? saved_errno : EIO",
              "result > requested - *completed", "*completed += result"):
    assert token in printer_policy, token
for token in ("test_read_count_accepts_zero_partial_and_full_reads",
              "test_read_count_rejects_kernel_errors_and_overreports",
              "test_read_count_rejects_invalid_arguments",
              "test_status_query_requires_a_real_success",
              "test_status_query_rejects_invalid_inputs",
              "test_write_progress_accepts_bounded_counts",
              "test_negative_and_oversized_writes_never_advance",
              "test_write_progress_rejects_invalid_state",
              "LPD printer status/write/read-count policy: PASS"):
    assert token in printer_test, token


printer_cleanup = handler_body("static void lpd_reset_close_printer_port(void)")
assert printer_cleanup.index("reset_printer(10);") < printer_cleanup.index("(void)close(fdPRN);")
assert printer_cleanup.index("(void)close(fdPRN);") < printer_cleanup.index("fdPRN = -1;")
process_request = handler_body("int processReq(int sockfd, int reject_busy)")
assert process_request.count("lpd_reset_close_printer_port();") == 12
assert process_request.count("if (lpd_send_client_response(") == 16
assert "lpd_send_all_with_retry(" not in process_request
assert process_request.count("free(pReadbuf);") == 4
assert process_request.count("reset_printer(10);") == 1
assert "if(bCancel == TRUE)" in process_request
assert "(void)close(fdPRN);\n                    fdPRN = -1;" in process_request

closesocket_body = handler_body("int closesocket(int sockfd)")
assert "return close(sockfd);" in closesocket_body

main_body = handler_body("int main(int argc, char *argv[])")
assert "if (listen(sockfd_ASUS, 15) < 0)" in main_body

def require_startup_failure_cleanup(message, *, remove_pidfile=False):
    begin = main_body.index(message)
    end = main_body.index("}", begin)
    block = main_body[begin:end]
    assert "exit(1);" in block, message
    if remove_pidfile:
        assert '(void)unlink("/var/run/lpdparent.pid");' in block, message

require_startup_failure_cleanup("can't open stream socket: %m")
require_startup_failure_cleanup("can't bind socket with port %d: %m")
require_startup_failure_cleanup("can't open stream socket for LPR: %m", remove_pidfile=True)
require_startup_failure_cleanup("can't bind socket for LPR: %m", remove_pidfile=True)
require_startup_failure_cleanup("cannot open stream socket for raw printing", remove_pidfile=True)
require_startup_failure_cleanup("cannot setsocketopt for raw printing", remove_pidfile=True)
require_startup_failure_cleanup("cannot bind socket with port %d for raw printing", remove_pidfile=True)
require_startup_failure_cleanup("cannot listen socket for raw printing", remove_pidfile=True)
require_startup_failure_cleanup("raw print socket fd %d exceeds select limit %d", remove_pidfile=True)
require_startup_failure_cleanup("LPR listener fd exceeds select limit %d", remove_pidfile=True)
assert "can't listen on ASUS LPR port" in main_body
assert '(void)unlink("/var/run/lpdparent.pid");' in main_body

print("LPRng signal-handler safety integration contract: PASS")


# A failed fork has no child to emit SIGCHLD; undo the pre-fork reservation.
_lpd_root = Path(__file__).resolve().parents[1]
_lpd_source = (_lpd_root / "trunk/user/LPRng/src/src/common/lpd.c").read_text()
_fork_policy = (_lpd_root / "trunk/user/LPRng/src/src/include/lpd_fork_failure_policy.h").read_text()
_fork_test = (_lpd_root / "trunk/user/LPRng/src/src/tests/lpd_fork_failure_policy.c").read_text()

assert '#include "lpd_fork_failure_policy.h"' in _lpd_source
assert "typedef void (*lpd_fork_failure_rollback_fn)(void *context);" in _fork_policy
assert "fork_errno = errno != 0 ? errno : EAGAIN;" in _fork_policy
assert "errno = fork_errno;" in _fork_policy
assert "lpd_handle_fork_result((pid_t)childpid," in _lpd_source

_fork_call = _lpd_source.index("childpid = fork();")
_fork_result = _lpd_source.index("lpd_handle_fork_result", _fork_call)
_fork_continue = _lpd_source.index("continue;", _fork_result)
_child_branch = _lpd_source.index("if (childpid == 0)", _fork_result)
_parent_publish = _lpd_source.index("lptstatus.pid = childpid", _child_branch)
assert _fork_call < _fork_result < _fork_continue < _child_branch < _parent_publish

_rollback_start = _lpd_source.index("static void\nlpd_rollback_failed_fork(void *context)")
_rollback_open = _lpd_source.index("{", _rollback_start)
_rollback_depth = 0
for _rollback_position in range(_rollback_open, len(_lpd_source)):
    if _lpd_source[_rollback_position] == "{":
        _rollback_depth += 1
    elif _lpd_source[_rollback_position] == "}":
        _rollback_depth -= 1
        if _rollback_depth == 0:
            _rollback_source = _lpd_source[_rollback_open + 1:_rollback_position]
            break
else:
    raise AssertionError("incomplete printer rollback helper")
for _required in (
    'file_lock("printer")',
    "lptstatus.busy = FALSE;",
    "lptstatus.pid = 0;",
    "lptstatus.addr[0] = 0;",
    "busy = FALSE;",
    'nvram_set_int_temp("MFP_busy", 0);',
    'nvram_set_temp("u2ec_busyip", "");',
    "file_unlock(lock);",
    "(void)close(*client_fd);",
    "*client_fd = -1;",
):
    assert _required in _rollback_source, _required

for _required in (
    "lpd_handle_fork_result((pid_t)42, fake_rollback, &state)",
    "lpd_handle_fork_result((pid_t)0, fake_rollback, &state)",
    "lpd_handle_fork_result((pid_t)-1, fake_rollback, &state)",
    "assert(errno == EAGAIN);",
    "assert(errno == EINVAL);",
    "assert(state.rollback_count == 1);",
):
    assert _required in _fork_test, _required


# Busy accepts are deliberately processed on the main server process to send
# ERR_SERVER_OCCUPIED. Pin the explicit dispatch mode, packet gate and OPEN
# denial so a stale FALSE global cannot reopen a printer already in use.
busy_policy = Path("trunk/user/LPRng/src/src/include/lpd_busy_request_policy.h").read_text()
busy_test = Path("trunk/user/LPRng/src/src/tests/lpd_busy_request_policy.c").read_text()
busy_main = handler_body("int main(int argc, char *argv[])")
busy_process = handler_body("int processReq(int sockfd, int reject_busy)")
assert '#include "lpd_busy_request_policy.h"' in source
assert busy_main.count("processReq(clisockfd, 1)") == 1
assert busy_main.count("processReq(clisockfd, 0)") == 1
assert "lpd_busy_reject_non_open_packet(" in busy_process
assert busy_process.index("lpd_busy_reject_non_open_packet(") < busy_process.index("if( pHdrCmd != NULL)")
assert "free(para_buf);" in busy_process[busy_process.index("lpd_busy_reject_non_open_packet("):]
assert "lpd_busy_printer_open_allowed(reject_busy," in busy_process
assert busy_process.index("lpd_busy_printer_open_allowed(reject_busy,") < busy_process.index("fdPRN = open(")
assert "lpd_busy_printer_open_allowed" in busy_policy
assert "test_busy_session_accepts_only_open_for_occupied_reply" in busy_test
assert "test_worker_open_requires_no_other_local_owner" in busy_test

# The LPR command line is read into SMALLBUFFER and passed here as a mutable
# string. Never copy that peer-controlled token into the historical 32-byte
# stack array. Keep both the active and alternate LPD implementation safe.
queue_policy = Path("trunk/user/LPRng/src/src/include/lpd_queue_name_policy.h").read_text()
queue_test = Path("trunk/user/LPRng/src/src/tests/lpd_queue_name_policy.c").read_text()
lpd_lisa_source = Path("trunk/user/LPRng/src/src/common/lpd_lisa.c").read_text()
queue_function = handler_body("int get_queue_name(char *input)")
lisa_queue_start = lpd_lisa_source.index("int get_queue_name(char *input)")
lisa_queue_end = lpd_lisa_source.index("\n}", lisa_queue_start) + 2
lisa_queue_function = lpd_lisa_source[lisa_queue_start:lisa_queue_end]
assert '#include "lpd_queue_name_policy.h"' in source
assert "lpd_queue_name_prepare(input)" in queue_function
assert "QueueName_got[32]" not in queue_function
assert "strcpy(" not in queue_function
assert "return 0;" in queue_function  # preserve the configured legacy queue bypass
assert '#include "lpd_queue_name_policy.h"' in lpd_lisa_source
assert "lpd_queue_name_prepare(input)" in lisa_queue_function
assert "QueueName_got[32]" not in lisa_queue_function
assert "strcpy(" not in lisa_queue_function
assert 'return strcmp(input, "LPRServer");' in lisa_queue_function
assert "test_long_untrusted_queue_token_is_not_copied_to_fixed_buffer" in queue_test
assert "test_null_request_is_rejected" in queue_test
assert "last_space = strrchr(input, ' ')" in queue_policy
# Active ASUS LPR uses the main accept process when another worker is busy.
# Job_remove can run in a forked request process whose lptstatus globals are a
# stale snapshot; only a PID-generation-validated signal may reach that worker.
dispatch_source = Path("trunk/user/LPRng/src/src/common/lpd_dispatch.c").read_text()
remove_case_start = dispatch_source.index("case REQ_REMOVE:")
remove_case_end = dispatch_source.index("case REQ_CONTROL:", remove_case_start)
remove_case = dispatch_source[remove_case_start:remove_case_end]
assert '#include "lpd_busy_request_policy.h"' in dispatch_source
assert "lpd_remove_request_allowed(ignore_busy == 0)" in remove_case
assert "send_ack_packet(talk, ACK_FAIL)" in remove_case
assert remove_case.index("lpd_remove_request_allowed(") < remove_case.index("Job_remove(")
assert "lpd_remove_request_allowed(int serving_busy_parent)" in busy_policy
assert "test_busy_parent_cannot_cancel_the_active_print_worker" in busy_test
lpd_remove_source = Path("trunk/user/LPRng/src/src/common/lpd_remove.c").read_text()
lp_header = Path("trunk/user/LPRng/src/src/include/lp.h").read_text()
child_header = Path("trunk/user/LPRng/src/src/include/child.h").read_text()
assert "unsigned long long start_time;" in lp_header
assert "lpd_child_read_start_time(childpid, &lptstatus.start_time)" in source
assert "lpd_child_signal_identity((pid_t)lptstatus.pid," in lpd_remove_source
assert "kill(lptstatus.pid, SIGKILL)" not in lpd_remove_source
assert "lpd_child_signal_identity(pid_t child" in child_header
child_source = Path("trunk/user/LPRng/src/src/common/child.c").read_text()
identity_start = child_source.rindex("int" + chr(10) + "lpd_child_signal_identity(")
identity_open = child_source.index("{", identity_start)
identity_depth = 0
for identity_position in range(identity_open, len(child_source)):
    if child_source[identity_position] == "{":
        identity_depth += 1
    elif child_source[identity_position] == "}":
        identity_depth -= 1
        if identity_depth == 0:
            identity_signal = child_source[identity_open + 1:identity_position]
            break
else:
    raise AssertionError("incomplete lpd_child_signal_identity helper")
assert "lpd_child_record_is_current(&record)" in identity_signal
assert "kill(child, signal_number)" in identity_signal
assert "saved_errno = errno > 0 ? errno : EIO" in identity_signal
assert "return saved_errno == ESRCH ? 0 : -1" in identity_signal
print("LPRng queue-name bounded parsing contract: PASS")


# The ASUS LPR status file is local state, but its contents can be malformed or
# truncated. Never copy its value into printerstatus[32] without a length and
# terminator check, and close both descriptors on every read path.
status_source = Path("trunk/user/LPRng/src/src/common/lpd_status.c").read_text()
status_policy = Path("trunk/user/LPRng/src/src/include/lpd_printer_status_policy.h").read_text()
status_test = Path("trunk/user/LPRng/src/src/tests/lpd_printer_status_policy.c").read_text()
status_start = status_source.index("int Job_status( int *sock, char *input )")
status_open = status_source.index("{", status_start)
status_depth = 0
for status_position in range(status_open, len(status_source)):
    if status_source[status_position] == "{":
        status_depth += 1
    elif status_source[status_position] == "}":
        status_depth -= 1
        if status_depth == 0:
            status_handler = status_source[status_open + 1:status_position]
            break
else:
    raise AssertionError("incomplete Job_status handler")
assert '#include "lpd_printer_status_policy.h"' in status_source
assert "lpd_printer_status_extract(" in status_handler
assert "strncpy(printerstatus" not in status_handler
assert "fdPRNPARorUSB < 0" in status_handler
assert "fclose(READSTATUSFILE)" in status_handler
assert "close(fdPRNPARorUSB)" in status_handler
assert status_handler.index("close(fdPRNPARorUSB)") < status_handler.index('SNPRINTF(buffertosend')
assert "status_parse_failed || !have_status" in status_handler
assert status_handler.index("status_parse_failed || !have_status") < status_handler.index('SNPRINTF(buffertosend')
assert '#include "lpd_socket_send_policy.h"' in status_source
assert "lpd_status_send_adapter" in status_source
assert "lpd_socket_send_no_sigpipe(fd, buffer, length)" in status_source
assert "lpd_send_all_with_retry(*sock, buffertosend, strlen(buffertosend)," in status_handler
assert "write(*sock, buffertosend" not in status_handler
assert "value_length >= destination_size" in status_policy
assert "destination[value_length] = '\\0'" in status_policy
assert "test_overlong_value_is_rejected_without_partial_copy" in status_test
assert "test_malformed_quotes_and_trailing_data_are_rejected" in status_test

print("LPRng busy-session admission contract: PASS")

# waitpid() makes the numeric PID reusable before returning. Hold SIGUSR2
# across that boundary, detach the owner PID inside the callback, and only
# then restore the mask so sig_remove() can never hit a recycled PID.
reap_policy = Path("trunk/user/LPRng/src/src/include/lpd_child_reap_policy.h").read_text()
reap_test = Path("trunk/user/LPRng/src/src/tests/lpd_child_reap_policy.c").read_text()
wait_wrapper = handler_body("static pid_t lpd_waitpid_system(")
restore_guard = handler_body("static int\nlpd_restore_sigusr2_reap_guard(")
reaped_callback = handler_body("static void lpd_record_reaped_child(")
reap_loop = handler_body("static void lpd_reap_children_in_process_context(")
wait_call = wait_wrapper.index("waitpid(child, status, options)")
assert wait_wrapper.index("sigaddset(&remove_set, SIGUSR2)") < wait_call
assert wait_wrapper.index("sigprocmask(SIG_BLOCK, &remove_set, &guard->previous_set)") < wait_call
assert wait_wrapper.index("guard->blocked = 1;") < wait_call
assert "if (guard->blocked)" in wait_wrapper
assert "if (reaped <= 0)" in wait_wrapper
assert "lpd_restore_sigusr2_reap_guard(guard)" in wait_wrapper
assert "sigprocmask(SIG_SETMASK, &guard->previous_set, NULL)" in restore_guard
detach_owner = reaped_callback.index("lpd_reap_owner_pid_detach(child, &lptstatus.pid)")
clear_generation = reaped_callback.index("lptstatus.start_time = 0ULL;")
clear_signal_pid = reaped_callback.index("lpd_signal_worker_pid = 0;")
restore_owner = reaped_callback.index("lpd_restore_sigusr2_reap_guard(guard)")
status_publish = reaped_callback.index('lpd_open_status_file("/var/state/parport", "svr_status")')
grace_sleep = reaped_callback.index("sleep(remaining)")
assert detach_owner < clear_generation < clear_signal_pid < restore_owner < status_publish < grace_sleep
assert "lptstatus.pid = 0;" in reaped_callback  # only fail-closed detach error
assert "lptstatus.busy = FALSE;" in reaped_callback
rollback_end = source.index("static volatile sig_atomic_t lpd_sigchld_pending")
rollback_body = source[:rollback_end]
assert "lptstatus.start_time = 0ULL;" in rollback_body
assert "lpd_signal_worker_pid = 0;" in rollback_body
assert "lpd_reap_children_with_retry(lpd_waitpid_system," in reap_loop
assert "lpd_record_reaped_child," in reap_loop
assert "&guard, &reaped_count" in reap_loop
assert "lpd_restore_sigusr2_reap_guard(&guard)" in reap_loop
assert "lpd_reap_owner_pid_detach(pid_t child, int *owner_pid)" in reap_policy
assert "test_reaped_owner_pid_is_detached_only_for_matching_child" in reap_test
assert "test_reaped_owner_pid_detach_rejects_invalid_inputs" in reap_test



# SIGUSR2 can arrive after fork() but before the parent publishes lptstatus.pid
# and its /proc start_time. Keep a latch only for that bounded publication
# window, then apply it from the main loop after reaping and identity validation.
remove_handler = handler_body("void sig_remove(int sig)")
remove_take = handler_body("static int lpd_take_sigusr2_pending(void)")
remove_process = handler_body("static void lpd_process_pending_remove(void)")
remove_policy = Path("trunk/user/LPRng/src/src/include/lpd_child_reap_policy.h").read_text()
remove_test = Path("trunk/user/LPRng/src/src/tests/lpd_child_reap_policy.c").read_text()
assert "lpd_child_remove_signal_action(" in remove_handler
assert "case LPD_CHILD_REMOVE_SIGNAL_DEFERRED:" in remove_handler
assert "lpd_sigusr2_pending = 1;" in remove_handler
assert "case LPD_CHILD_REMOVE_SIGNAL_IMMEDIATE:" in remove_handler
assert "lptstatus.pid" not in remove_handler
assert "sig_atomic_t worker_pid_snapshot;" in remove_handler
assert "worker_pid_snapshot = lpd_signal_worker_pid;" in remove_handler
assert "kill((pid_t)worker_pid_snapshot, SIGKILL)" in remove_handler
assert "static volatile sig_atomic_t lpd_signal_worker_pid;" in source
assert "sizeof(pid_t) <= sizeof(sig_atomic_t)" in source
assert "sigaddset(&remove_set, SIGUSR2)" in remove_take
assert "sigprocmask(SIG_BLOCK, &remove_set, &previous_set)" in remove_take
assert "sigprocmask(SIG_SETMASK, &previous_set, NULL)" in remove_take
assert remove_process.index("lpd_take_sigusr2_pending()") < remove_process.index("lptstatus.pid")
assert "lptstatus.start_time" in remove_process
assert "lpd_child_remove_signal_decision(1, child, start_time)" in remove_process
assert "lpd_child_signal_identity(child, start_time, SIGKILL)" in remove_process
assert "lpd_child_remove_signal_action(int worker_fork_pending, pid_t owner_pid)" in remove_policy
assert "LPD_CHILD_REMOVE_SIGNAL_DEFERRED" in remove_policy
assert "LPD_CHILD_REMOVE_SIGNAL_IMMEDIATE" in remove_policy
assert "lpd_child_remove_signal_decision(int pending, pid_t child," in remove_policy
assert "lpd_child_remove_signal_decision(1, (pid_t)-1, 987654ULL) == -1" in remove_test
for marker in ("test_signal_pid_snapshot_uses_sig_atomic_storage",
               "test_remove_signal_is_deferred_for_the_entire_worker_admission_window",
               "test_remove_signal_without_a_pending_request_is_a_noop",
               "test_remove_signal_rejects_unverified_worker_identity"):
    assert marker in remove_test

main_body = handler_body("int main(int argc, char *argv[])")
loop_start = main_body.index("while(TRUE)")
assert main_body.index("lpd_process_pending_children();", loop_start) < main_body.index(
    "lpd_process_pending_remove();", loop_start)
fork_marker = main_body.index("lpd_worker_fork_pending = 1;")
reservation_publish = main_body.index("lpd_printer_reservation_publish(")
# The if condition is split across lines in the legacy C source. Find the
# nearest opening condition before the call and require only whitespace
# between its opening parenthesis and the reservation helper.
reservation_failure = main_body.rfind("if (", 0, reservation_publish)
assert reservation_failure >= 0
assert main_body[reservation_failure + len("if ("):reservation_publish].strip() == ""
reservation_failure_clear = main_body.index("lpd_worker_fork_pending = 0;", reservation_failure)
reservation_pending_clear = main_body.index("lpd_sigusr2_pending = 0;", reservation_failure)
fork_call = main_body.index("childpid = fork();", reservation_publish)
assert fork_marker < reservation_publish < reservation_failure_clear < reservation_pending_clear < fork_call
assert main_body.index("file_unlock(lock);", reservation_failure) < fork_call
fork_failure_clear = main_body.index("lpd_worker_fork_pending = 0;", fork_call)
fork_failure_pending_clear = main_body.index("lpd_sigusr2_pending = 0;", fork_call)
child_branch = main_body.index("if (childpid == 0)", fork_call)
child_clear = main_body.index("lpd_worker_fork_pending = 0;", child_branch)
child_pending_clear = main_body.index("lpd_sigusr2_pending = 0;", child_branch)
identity_publish = main_body.index("lpd_child_read_start_time(childpid, &lptstatus.start_time)")
signal_pid_publish = main_body.index("lpd_signal_worker_pid = (sig_atomic_t)childpid;")
parent_clear = main_body.index("lpd_worker_fork_pending = 0;", identity_publish)
assert fork_call < fork_failure_clear < fork_failure_pending_clear < child_branch
assert child_branch < child_clear < child_pending_clear < identity_publish < signal_pid_publish < parent_clear
identity_failure = main_body[identity_publish:parent_clear]
assert "lptstatus.start_time = 0ULL;" in identity_failure
assert "kill_result = kill(childpid, SIGKILL);" in identity_failure
assert "lpd_untracked_child_kill_result(childpid, kill_result," in identity_failure
assert identity_failure.index("kill_result = kill(childpid, SIGKILL);") < identity_failure.index(
    "lpd_untracked_child_kill_result(childpid, kill_result,")
assert identity_failure.index("lpd_untracked_child_kill_result(") < identity_failure.index(
    "errno = identity_errno;")
assert "or terminate untracked child" in identity_failure
assert "SIGCHLD only" in identity_failure and "waitpid()" in identity_failure
reap_policy = Path("trunk/user/LPRng/src/src/include/lpd_child_reap_policy.h").read_text()
reap_test = Path("trunk/user/LPRng/src/src/tests/lpd_child_reap_policy.c").read_text()
assert "lpd_untracked_child_kill_result(pid_t child" in reap_policy
assert "test_untracked_child_termination_requires_a_safe_direct_child_result" in reap_test
print("LPRng deferred SIGUSR2 worker-publication regression contract: PASS")

# Test_port() also waits for the child running the STTY portability probe.
# EINTR does not mean that child exited; keep waiting instead of reporting a
# false failure and abandoning an owned child.
checkpc_source = Path("trunk/user/LPRng/src/src/common/checkpc.c").read_text()
test_port_start = checkpc_source.index("void Test_port(")
test_port_open = checkpc_source.index("{", test_port_start)
test_port_depth = 0
for test_port_position in range(test_port_open, len(checkpc_source)):
    if checkpc_source[test_port_position] == "{":
        test_port_depth += 1
    elif checkpc_source[test_port_position] == "}":
        test_port_depth -= 1
        if test_port_depth == 0:
            test_port_body = checkpc_source[test_port_open + 1:test_port_position]
            break
else:
    raise AssertionError("incomplete CheckPC Test_port function")

stty_start = test_port_body.index("Checking stty functions")
stty_wait_start = test_port_body.index(
    "result = plp_waitpid( -1, &status, 0 );", stty_start)
stty_wait_end = test_port_body.index(
    "if( status == 0 )", stty_wait_start)
stty_wait = test_port_body[stty_wait_start:stty_wait_end]
assert "else if( result == -1 && errno != EINTR )" in stty_wait
assert "else if( result == -1 && errno == EINTR )" not in stty_wait
