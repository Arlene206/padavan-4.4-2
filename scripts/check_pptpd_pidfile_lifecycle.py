#!/usr/bin/env python3
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
SRC = (ROOT / "trunk/user/poptop/pptpd-1.4.0/pptpd.c").read_text()
HDR = (ROOT / "trunk/user/poptop/pptpd-1.4.0/pptpd_pidfile_policy.h").read_text()
TEST = (ROOT / "trunk/user/poptop/pptpd-1.4.0/tests/pptpd_pidfile_policy_test.c").read_text()
IP_RANGE_POLICY = (ROOT / "trunk/user/poptop/pptpd-1.4.0/pptpd_ip_range_policy.h").read_text()
IP_RANGE_TEST = (ROOT / "trunk/user/poptop/pptpd-1.4.0/tests/pptpd_ip_range_policy_test.c").read_text()
MANAGER = (ROOT / "trunk/user/poptop/pptpd-1.4.0/pptpmanager.c").read_text()
BCRELAY = (ROOT / "trunk/user/poptop/pptpd-1.4.0/bcrelay.c").read_text()
BCRELAY_LOG_POLICY = (ROOT / "trunk/user/poptop/pptpd-1.4.0/bcrelay_log_policy.h").read_text()
BCRELAY_LOG_TEST = (ROOT / "trunk/user/poptop/pptpd-1.4.0/tests/bcrelay_log_policy_test.c").read_text()

SELECT_POLICY = (ROOT / "trunk/user/poptop/pptpd-1.4.0/pptpd_select_fd_policy.h").read_text()
SELECT_TEST = (ROOT / "trunk/user/poptop/pptpd-1.4.0/tests/pptpd_select_fd_policy_test.c").read_text()
COMPAT = (ROOT / "trunk/user/poptop/pptpd-1.4.0/compat.c").read_text()
SIGPIPE_POLICY = (ROOT / "trunk/user/poptop/pptpd-1.4.0/pptpd_sigpipe_policy.h").read_text()
SIGPIPE_TEST = (ROOT / "trunk/user/poptop/pptpd-1.4.0/tests/pptpd_sigpipe_policy_test.c").read_text()
MANAGER_POLICY = (ROOT / "trunk/user/poptop/pptpd-1.4.0/pptpd_manager_policy.h").read_text()
MANAGER_TEST = (ROOT / "trunk/user/poptop/pptpd-1.4.0/tests/pptpd_manager_cleanup_policy_test.c").read_text()
MANAGER_HEADER = (ROOT / "trunk/user/poptop/pptpd-1.4.0/pptpmanager.h").read_text()

MAKEFILE = (ROOT / "trunk/user/poptop/pptpd-1.4.0/Makefile.am").read_text()
WORKFLOW = (ROOT / ".github/workflows/pptpd-pidfile-stability.yml").read_text()

main_start = SRC.rindex("int main(int argc, char **argv)")
writer_start = SRC.rindex("static int log_pid(const char *pid_file)")
assert main_start < writer_start
main = SRC[main_start:writer_start]
writer_end = SRC.index("\n}\n", writer_start) + 2
writer = SRC[writer_start:writer_end]

daemon_start = main.index("if (daemon(0, 0) == -1)")
daemon_end = main.index('openlog("pptpd"', daemon_start)
daemon_error = main[daemon_start:daemon_end]
assert 'syslog_perror("daemon")' in daemon_error and "return 1;" in daemon_error
assert main.index("if (log_pid(pid_file) != 0)") < main.index("pptp_manager(argc, argv)")
assert "return 1;" in main[main.index("if (log_pid(pid_file) != 0)"):main.index("pptp_manager(argc, argv)")]
pidfile_failure_start = main.index("if (log_pid(pid_file) != 0)")
pidfile_failure_end = main.index("pptp_manager(argc, argv)", pidfile_failure_start)
pidfile_failure = main[pidfile_failure_start:pidfile_failure_end]
assert "pptpd_cleanup_child_after_pidfile_failure" in pidfile_failure
assert "bcrelayfork, kill" in pidfile_failure
assert pidfile_failure.index("pptpd_cleanup_child_after_pidfile_failure") < pidfile_failure.index("errno = saved_errno;") < pidfile_failure.index("return 1;")
assert "pptpd_cleanup_child_after_pidfile_failure" in HDR
assert "kill_fn(child_pid, SIGTERM)" in HDR and "errno == ESRCH" in HDR

assert "O_NOFOLLOW | O_NONBLOCK | O_CLOEXEC" in writer
assert "pptpd_pidfile_fd_is_safe_with_stat(fd, geteuid()," in writer
assert "pptpd_pidfile_fd_is_safe_with_stat" in writer
assert "pptpd_pidfile_write_record_with_state" in writer
assert "if (did_truncate)" in writer
assert "pptpd_pidfile_unlink_if_same" in writer
assert "struct stat pidfile_stat" in writer
assert "pptpd_pidfile_path_matches" in writer and "pptpd_pidfile_path_matches" in HDR
assert writer.index("if (close(fd) != 0)") < writer.index("if (pptpd_pidfile_path_matches") < writer.rindex("return 0;")
assert "pptpd_pidfile_path_matches" in HDR and "lstat(path, &st)" in HDR
assert "st.st_dev != device" in HDR and "st.st_ino != inode" in HDR
assert "ESTALE" in HDR and "test_pidfile_publication_rejects_replaced_target" in TEST
assert "fopen(" not in writer and "fprintf(" not in writer
assert "PPTPD_PIDFILE_MAX_EINTR 8U" in HDR
assert "st->st_nlink != 1" in HDR and "S_IWGRP | S_IWOTH" in HDR
assert "st.st_nlink != 1" in HDR
assert "if (n == 0" in HDR and "errno == EINTR" in HDR
for test in ("test_fd_policy", "test_partial_and_interrupted_writes",
             "test_bounded_eintr_and_truncate_failure",
             "test_partial_write_cleanup", "test_cleanup_rejects_replaced_target",
             "test_path_match_rejects_added_hardlink",
             "test_child_cleanup_policy"):
    assert test in TEST
manager_compact = "".join(MANAGER.split())
assert '#include "pptpd_select_fd_policy.h"' in MANAGER
assert "if(!pptpd_select_fd_is_safe(sig_fd))" in manager_compact
assert "if(!pptpd_select_fd_is_safe(*hostSocket))" in manager_compact
assert "if(clientSocket>=0&&!pptpd_select_fd_is_safe(clientSocket))" in manager_compact
assert "pptpd_select_prepare_read_set(&connSet,hostSocket,sig_fd,listen_enabled,&max_fd)" in manager_compact
assert manager_compact.index("pptpd_select_prepare_read_set(&connSet,hostSocket,sig_fd,listen_enabled,&max_fd)") < manager_compact.index("select(max_fd+1,&connSet,NULL,NULL,NULL)")
assert "if(errno==EINTR)continue;" in manager_compact
assert "FD_SET(sig_fd,&connSet)" not in manager_compact
assert "FD_SET(hostSocket,&connSet)" not in manager_compact
assert "pptpd_select_prepare_read_set(&rfds,clientSocket,sig_fd,1,&max_fd)" in manager_compact
assert manager_compact.index("pptpd_select_prepare_read_set(&rfds,clientSocket,sig_fd,1,&max_fd)") < manager_compact.index("select(max_fd+1,&rfds,NULL,NULL,&tv)")
assert "FD_ISSET(sig_fd,&rfds)" in manager_compact
assert "signum=sigpipe_read()" in manager_compact
assert "if(signum==SIGCHLD)sigchld_responder(signum)" in manager_compact
assert "elseif(signum==SIGTERM){close(clientSocket);returnsignum;}" in manager_compact
assert "if(!FD_ISSET(clientSocket,&rfds))continue;" in manager_compact
assert "peek_status=recv(clientSocket,&ph,sizeof(ph),MSG_PEEK)" in manager_compact
assert "if(peek_status<0&&errno==EINTR)continue;" in manager_compact
assert "FD_ZERO(read_set)" in SELECT_POLICY
assert "pptpd_select_prepare_read_set" in SELECT_POLICY
assert "test_read_set_is_rebuilt_for_each_select_attempt" in SELECT_TEST
assert "pptpd_select_timeout_remaining" in SELECT_POLICY
assert "test_client_timeout_preserves_deadline_across_interruptions" in SELECT_TEST
assert "gettimeofday(&wait_started,NULL)" in manager_compact
assert "pptpd_select_timeout_remaining(&wait_started,pptp_stimeout,&now,&tv)" in manager_compact
assert "FD_ZERO(&rfds)" not in manager_compact
assert "if(errno==EINTR)continue;" in manager_compact
assert "if((*hostSocket=vrf_socket(vrf,AF_INET,SOCK_STREAM,0))<0)" in manager_compact
assert "clientSocket=0;" not in manager_compact
assert "elseif(clientSocket!=0)" not in manager_compact
assert "close(clientSocket);continue;" in manager_compact
assert "FD_SETSIZE" in SELECT_POLICY
assert "test_descriptor_zero_and_fd_set_boundaries" in SELECT_TEST
assert '#include "pptpd_select_fd_policy.h"' in BCRELAY
bcrelay_compact = "".join(BCRELAY.split())
assert "FD_ZERO(&sock_set);max_nfds=0;" in bcrelay_compact
assert "pptpd_select_add_fd(&sock_set,cur_ifsnr[i].sock_nr,&max_nfds)" in bcrelay_compact
assert "select(max_nfds,&sock_set,(fd_set*)NULL,(fd_set*)NULL,&time_2_wait)" in bcrelay_compact
assert "select(MAXIF,&sock_set" not in bcrelay_compact
assert "FD_SET(cur_ifsnr[i].sock_nr,&sock_set)" not in bcrelay_compact
assert "test_select_nfds_tracks_the_highest_descriptor" in SELECT_TEST
assert "#define MAX_IFLOGTOSTR 64" in BCRELAY
assert '#include "bcrelay_log_policy.h"' in BCRELAY
assert "bcrelay_format_interface_log(str_tr,sizeof(str_tr),ifp->ifname,idx,ifp->index,ifnr->sock_nr)<0" in bcrelay_compact
assert "staticcharstr_tr[160]" in bcrelay_compact
assert "snprintf(str_tr,sizeof(str_tr)" in bcrelay_compact
bcrelay_log_policy_compact = "".join(BCRELAY_LOG_POLICY.split())
assert "snprintf(buffer,buffer_size" in bcrelay_log_policy_compact
assert "(size_t)written>=buffer_size" in "".join(BCRELAY_LOG_POLICY.split())
assert "test_interface_log_uses_bounded_full_size_format" in BCRELAY_LOG_TEST
assert "staticchar*interfaces;" in bcrelay_compact
assert "bcrelay_create_interface_filter(ifin,ifout,&interfaces)!=0" in bcrelay_compact
assert "sprintf(interfaces" not in bcrelay_compact
assert "bcrelay_create_interface_filter" in bcrelay_log_policy_compact
assert "if(filter==NULL)" in bcrelay_log_policy_compact
assert "*filter=NULL" in bcrelay_log_policy_compact
assert "if(incoming_len==0&&outgoing_len==0)" in bcrelay_log_policy_compact
assert "separator_len=incoming_len!=0&&outgoing_len!=0?1U:0U" in bcrelay_log_policy_compact
assert "capacity=incoming_len+outgoing_len+separator_len+1U" in bcrelay_log_policy_compact
assert "if(separator_len!=0)written=snprintf(value,capacity,\"%s|%s\",incoming,outgoing);" in bcrelay_log_policy_compact
assert "written=snprintf(value,capacity,\"%s\",incoming_len!=0?incoming:outgoing);" in bcrelay_log_policy_compact
assert "value=(char*)malloc(capacity)" in bcrelay_log_policy_compact
assert "*filter=value" in bcrelay_log_policy_compact
assert "test_dynamic_interface_filter_preserves_long_patterns" in BCRELAY_LOG_TEST
assert "test_interface_filter_rejects_null_arguments" in BCRELAY_LOG_TEST


select_policy_compact = "".join(SELECT_POLICY.split())
assert "pptpd_select_set_receive_low_water" in SELECT_POLICY
assert "getsockopt(fd,SOL_SOCKET,SO_RCVLOWAT" in select_policy_compact
assert "setsockopt(fd,SOL_SOCKET,SO_RCVLOWAT" in select_policy_compact
assert "pptpd_select_set_receive_low_water(clientSocket,(int)sizeof(ph),&saved_rcvlowat)" in manager_compact
assert "pptpd_select_restore_receive_low_water(clientSocket,saved_rcvlowat)" in manager_compact
assert manager_compact.index("pptpd_select_restore_receive_low_water(clientSocket,saved_rcvlowat)") < manager_compact.index("if(peek_status!=(ssize_t)sizeof(ph))")
assert "test_tcp_select_waits_for_complete_header" in SELECT_TEST

# Signal-pipe descriptors must preserve existing flags while adding CLOEXEC
# and the writer's nonblocking mode; failures must close both owned ends.
assert '#include "pptpd_sigpipe_policy.h"' in COMPAT
sigpipe_create_start = COMPAT.index("int sigpipe_create()")
sigpipe_create_end = COMPAT.index("/* generic handler for signals", sigpipe_create_start)
sigpipe_create = COMPAT[sigpipe_create_start:sigpipe_create_end]
sigpipe_create_compact = "".join(sigpipe_create.split())
assert "pipe(sigpipe)" in sigpipe_create
assert "pptpd_sigpipe_configure_descriptor(sigpipe[0],0,sigpipe_fcntl)" in sigpipe_create_compact
assert "pptpd_sigpipe_configure_descriptor(sigpipe[1],FLAG_TO_SET,sigpipe_fcntl)" in sigpipe_create_compact
assert sigpipe_create.index("saved_errno = errno") < sigpipe_create.index("sigpipe_close()")
assert sigpipe_create.index("sigpipe_close()") < sigpipe_create.index("errno = saved_errno")
assert "return -1;" in sigpipe_create
sigpipe_close_start = COMPAT.index("void sigpipe_close()")
sigpipe_close = COMPAT[sigpipe_close_start:]
assert "sigpipe[0] = -1;" in sigpipe_close
assert "sigpipe[1] = -1;" in sigpipe_close

sigpipe_handler_start = COMPAT.index("void sigpipe_handler(int signum)")
sigpipe_handler_end = COMPAT.index("/* assign a signal number", sigpipe_handler_start)
sigpipe_handler = COMPAT[sigpipe_handler_start:sigpipe_handler_end]
assert "sigpipe_termination_pending = 1" in sigpipe_handler
assert "sigpipe_child_pending = 1" in sigpipe_handler
assert "pptpd_sigpipe_write_event(sigpipe[1], signum, write)" in sigpipe_handler
assert "fcntl_fn(fd, F_GETFD, 0)" in SIGPIPE_POLICY
assert "flags | FD_CLOEXEC" in SIGPIPE_POLICY
assert "fcntl_fn(fd, F_GETFL, 0)" in SIGPIPE_POLICY
assert "flags | nonblock_flag" in SIGPIPE_POLICY
assert "test_pipe_descriptor_flags_are_preserved" in SIGPIPE_TEST
assert "test_pipe_descriptor_configuration_stops_on_fcntl_failure" in SIGPIPE_TEST
assert "test_invalid_pipe_descriptor_is_rejected" in SIGPIPE_TEST
assert "test_termination_and_child_events_are_prioritized" in SIGPIPE_TEST

assert "tests/pptpd_sigpipe_policy_test.c" in MAKEFILE
assert "pptpd_sigpipe_policy.h" in MAKEFILE
assert WORKFLOW.count('"trunk/user/poptop/pptpd-1.4.0/compat.c"') == 2
assert WORKFLOW.count('"trunk/user/poptop/pptpd-1.4.0/pptpd_sigpipe_policy.h"') == 2
assert WORKFLOW.count('"trunk/user/poptop/pptpd-1.4.0/tests/pptpd_sigpipe_policy_test.c"') == 2
assert "Compile and run signal-pipe descriptor and handler policy regression" in WORKFLOW


# Fatal manager errors must return to pptpd.c so the daemon can stop BCrelay.
manager_start = MANAGER.index("int pptp_manager(")
manager_end = MANAGER.index("/*\n * Author: Kevin Thayer", manager_start)
manager_function = MANAGER[manager_start:manager_end]
assert "exit(-1)" not in manager_function
assert manager_function.count("pptpd_manager_error_status(") == 7
assert "return signum;" in manager_function
assert "pptpd_manager_error_status" in MANAGER_POLICY
assert "saved_errno > 0 ? saved_errno : EIO" in MANAGER_POLICY
assert "pptpd_clear_reaped_child_pid" in MANAGER_POLICY
assert "reaped_pid <= 0" in MANAGER_POLICY and "*tracked_child_pid != reaped_pid" in MANAGER_POLICY
assert "void pptpd_note_child_reaped(pid_t child_pid);" in MANAGER_HEADER
assert "test_reaped_companion_child_pid_is_cleared_only_on_exact_match" in MANAGER_TEST
reaper_start = MANAGER.index("static void sigchld_responder(int sig)")
reaper_end = MANAGER.index("\nint pptp_manager(", reaper_start)
reaper = MANAGER[reaper_start:reaper_end]
assert "pptpd_note_child_reaped(child);" in reaper
assert reaper.index("pptpd_note_child_reaped(child);") < reaper.index("slot_find_by_pid(child)")
callback_start = SRC.index("void pptpd_note_child_reaped(pid_t child_pid)")
callback_end = SRC.index("\n}", callback_start) + 2
callback = SRC[callback_start:callback_end]
assert "pptpd_clear_reaped_child_pid(child_pid, &bcrelayfork)" in callback
assert callback.index("pptpd_clear_reaped_child_pid") < callback.index("#else")
assert "test_manager_errors_return_to_daemon_cleanup" in MANAGER_TEST
assert "pptpd_manager_error_status(EADDRINUSE)" in MANAGER_TEST
assert "pptpd_manager_error_status(0)" in MANAGER_TEST
assert "pptpd_manager_policy.h" in MAKEFILE
assert "tests/pptpd_manager_cleanup_policy_test.c" in MAKEFILE
assert "pptpd_manager_policy.h" in MAKEFILE[MAKEFILE.index("pptpmanager.o:"):]
assert WORKFLOW.count('"trunk/user/poptop/pptpd-1.4.0/pptpd_manager_policy.h"') == 2
assert WORKFLOW.count('"trunk/user/poptop/pptpd-1.4.0/tests/pptpd_manager_cleanup_policy_test.c"') == 2
assert "Compile and run manager failure cleanup regression" in WORKFLOW
manager_main_status = main.index("manager_status = pptp_manager(argc, argv);")
bcrelay_cleanup = main.index("kill(bcrelayfork, SIGTERM);", manager_main_status)
assert manager_main_status < bcrelay_cleanup < main.index("return manager_status < 0 ? 1 : 0;", manager_main_status)

# Range-list entries must be validated before any component is inspected or expanded.
assert '#include "pptpd_ip_range_policy.h"' in SRC
range_classifier_start = SRC.index("static int isIpRange(char *str)")
range_classifier_end = SRC.index("/* process a type 0 (LOCAL) or type 1 (REMOTE) IP string */",
                                 range_classifier_start)
range_classifier = SRC[range_classifier_start:range_classifier_end]
assert "return pptpd_is_ipv4_range_candidate(str);" in range_classifier
assert "do {" not in range_classifier
range_process_start = SRC.index("static void processIPStr(int type, char *ipstr)\n{")
range_process_end = SRC.index("\n}\n", range_process_start) + 2
range_process = SRC[range_process_start:range_process_end]
assert "tmpstr2[0] == '\\0'" in range_process
assert "pptpd_parse_ipv4_range(tmpstr2, &range)" in range_process
assert "for (n = range.lower; n <= range.upper; ++n)" in range_process
assert "snprintf(tmpstr5, sizeof(tmpstr5)" in range_process
assert "sscanf(" not in range_process
assert "sprintf(" not in range_process
assert "pptpd_ipv4_component_value" in IP_RANGE_POLICY
assert "parsed > 255U" in IP_RANGE_POLICY
assert "upper < lower" in IP_RANGE_POLICY
assert "if (!text || !*text)" in IP_RANGE_POLICY
for marker in ("test_legacy_range_positions",
               "test_empty_and_incomplete_fields_are_rejected",
               "test_range_and_octet_bounds",
               "test_invalid_api_arguments",
               "test_expansion_matches_legacy_forms"):
    assert marker in IP_RANGE_TEST
assert "tests/pptpd_ip_range_policy_test.c" in MAKEFILE
assert "pptpd_ip_range_policy.h" in MAKEFILE
assert WORKFLOW.count('"trunk/user/poptop/pptpd-1.4.0/pptpd_ip_range_policy.h"') == 2
assert WORKFLOW.count('"trunk/user/poptop/pptpd-1.4.0/tests/pptpd_ip_range_policy_test.c"') == 2
assert "Compile and run IPv4 range parser policy regression" in WORKFLOW

print("PoPToP daemon PID-file, signal-pipe and select descriptor safety source contract: PASS")
