#!/usr/bin/env python3
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
SRC = (ROOT / "trunk/user/poptop/pptpd-1.4.0/pptpd.c").read_text()
HDR = (ROOT / "trunk/user/poptop/pptpd-1.4.0/pptpd_pidfile_policy.h").read_text()
TEST = (ROOT / "trunk/user/poptop/pptpd-1.4.0/tests/pptpd_pidfile_policy_test.c").read_text()
MANAGER = (ROOT / "trunk/user/poptop/pptpd-1.4.0/pptpmanager.c").read_text()
BCRELAY = (ROOT / "trunk/user/poptop/pptpd-1.4.0/bcrelay.c").read_text()
BCRELAY_LOG_POLICY = (ROOT / "trunk/user/poptop/pptpd-1.4.0/bcrelay_log_policy.h").read_text()
BCRELAY_LOG_TEST = (ROOT / "trunk/user/poptop/pptpd-1.4.0/tests/bcrelay_log_policy_test.c").read_text()

SELECT_POLICY = (ROOT / "trunk/user/poptop/pptpd-1.4.0/pptpd_select_fd_policy.h").read_text()
SELECT_TEST = (ROOT / "trunk/user/poptop/pptpd-1.4.0/tests/pptpd_select_fd_policy_test.c").read_text()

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
assert "capacity=incoming_len+outgoing_len+2U" in bcrelay_log_policy_compact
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

print("PoPToP daemon PID-file and select descriptor safety source contract: PASS")
