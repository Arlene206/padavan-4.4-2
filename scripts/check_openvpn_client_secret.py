#!/usr/bin/env python3
"""Source contract for private, atomic OpenVPN client credential publication."""
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]


def read(path: str) -> str:
    return (ROOT / path).read_text(encoding="utf-8")


def body(source: str, signature: str) -> str:
    start = source.index(signature)
    brace = source.index("{", start)
    depth = 0
    for pos in range(brace, len(source)):
        if source[pos] == "{":
            depth += 1
        elif source[pos] == "}":
            depth -= 1
            if depth == 0:
                return source[brace + 1 : pos]
    raise AssertionError(f"unterminated function: {signature}")


def ordered(source: str, tokens: tuple[str, ...], label: str) -> None:
    position = -1
    for token in tokens:
        found = source.find(token, position + 1)
        assert found >= 0, f"{label}: missing or out-of-order {token!r}"
        position = found


source = read("trunk/user/rc/src/vpn_openvpn.c")
services_ex = read("trunk/user/rc/src/services_ex.c")
ddns_policy = read("trunk/user/rc/src/ddns_fqdn_policy.h")
ddns_test = read("trunk/user/rc/src/tests/ddns_fqdn_policy.c")
vpn_server = read("trunk/user/rc/src/vpn_server.c")
lease_lock_test = read("trunk/user/rc/src/tests/vpn_server_lease_lock.c")
lease_lock_ppp_test = read("trunk/user/rc/src/tests/vpn_server_lease_lock_ppp.c")
rc_header = read("trunk/user/rc/src/rc.h")
helper = read("trunk/user/rc/src/openvpn_client_secret_file.h")
sync_helper = read("trunk/user/rc/src/config_file_sync.h")
test = read("trunk/user/rc/src/tests/openvpn_client_secret_file.c")
credentials_policy = read("trunk/user/rc/src/openvpn_client_credentials_policy.h")
credentials_policy_test = read("trunk/user/rc/src/tests/openvpn_client_credentials_policy.c")
script_link_policy = read("trunk/user/rc/src/openvpn_script_link.h")
script_link_test = read("trunk/user/rc/src/tests/openvpn_script_link.c")
rollback_policy = read("trunk/user/rc/src/openvpn_start_rollback_policy.h")
rollback_test = read("trunk/user/rc/src/tests/openvpn_start_rollback_policy.c")
config_helper = read("trunk/user/rc/src/openvpn_config_file.h")
config_test = read("trunk/user/rc/src/tests/openvpn_config_file.c")
workflow = read(".github/workflows/openvpn-client-secret.yml")
lease_lock = read("trunk/user/rc/src/vpn_server_lease_lock.h")
lease_policy = read("trunk/user/rc/src/openvpn_server_lease_policy.h")
lease_policy_test = read("trunk/user/rc/src/tests/openvpn_server_lease_policy.c")
lease_lock_test = read("trunk/user/rc/src/tests/vpn_server_lease_lock.c")

assert '#include "openvpn_client_secret_file.h"' in source
assert '#include "vpn_server_lease_lock.h"' in source
assert '#include "config_file_sync.h"' in source
assert '#include "config_file_sync.h"' in vpn_server
assert '#include "openvpn_client_credentials_policy.h"' in source
assert '#include "openvpn_script_link.h"' in source
assert "lstat(path, &before)" in script_link_policy
assert "readlink(path, actual" in script_link_policy
assert "strcmp(actual, target)" in script_link_policy
assert "S_ISLNK" in script_link_policy
assert "openvpn_script_link_ensure" in script_link_test
assert "wrong-target" in script_link_test
assert "regular" in script_link_test

assert "volatile unsigned char *cursor" in credentials_policy
assert "*cursor++ = 0;" in credentials_policy
assert "openvpn_client_credentials_secure_clear" in credentials_policy_test
assert "memcmp(credentials.username, zero_username" in credentials_policy_test
assert "memcmp(credentials.password, zero_password" in credentials_policy_test

secret_writer = body(source, "static int\nopenvpn_create_client_secret")
assert "if (!username || !password)" in secret_writer
secret_writer_compact = "".join(secret_writer.split())
assert "openvpn_client_secret_publish_ex(secret_file,username,password,cleanup,published)" in secret_writer_compact
assert "fopen(" not in secret_writer and "chmod(" not in secret_writer
assert 'nvram_safe_get("vpnc_user")' not in secret_writer
assert 'nvram_safe_get("vpnc_pass")' not in secret_writer

client_snapshot = body(source, "static int\nopenvpn_read_client_config_snapshot")
ordered(client_snapshot, [
    "end_status = nvram_transaction_end(&transaction);",
    "openvpn_client_config_clear_credentials(&pending);",
    "errno = saved_errno;",
    "return -1;",
    "*config = pending;",
    "openvpn_client_config_clear_credentials(&pending);",
    "return 0;",
], "OpenVPN client credential snapshot cleanup")

server_start = body(source, "int\nstart_openvpn_server(void)")
ordered(server_start, [
    "openvpn_start_role_preflight(SERVER_LOG_NAME,",
    "openvpn_create_server_conf(vpns_cfg, &network, &options)",
    'openvpn_script_link_ensure(vpns_scr, "/sbin/rc",',
    "openvpn_tunif_start(IFNAME_SERVER_TUN, 1, &interface_created)",
], "OpenVPN server callback link gates interface startup")
assert "openvpn_start_rollback_failed(" in server_start
assert "launch_status = launcher_status;" in server_start
assert "if (launcher_status == 0)" in server_start
assert "rc_service_eval_failure_errno(launcher_status, launch_errno)" in server_start
ordered(server_start, [
    "launcher_status = _eval(openvpn_argv, NULL, 0, NULL)",
    "detached_daemon_start_postcondition_with_ops(",
    "if (launch_status != 0)",
    "openvpn_start_rollback_failed(",
    "return 0;",
], "OpenVPN server detached startup rollback")
assert "symlink(\"/sbin/rc\", vpns_scr)" not in server_start

client_start = body(source, "int\nstart_openvpn_client(void)")
ordered(client_start, [
    "openvpn_start_role_preflight(CLIENT_LOG_NAME,",
    "openvpn_read_client_config_snapshot(&config)",
    "vpn_client_clear_runtime_state_status()",
    "openvpn_client_config_clear_credentials(&config);",
    "config_status = openvpn_create_client_conf(vpnc_cfg, &config,",
    "openvpn_client_config_clear_credentials(&config);",
    "if (config_status)",
    "if (config.is_tun)",
], "OpenVPN client credentials erased before interface setup")
ordered(client_start, [
    "openvpn_create_client_conf(vpnc_cfg, &config,",
    'openvpn_script_link_ensure(vpnc_scr, "/sbin/rc",',
    "openvpn_tunif_start(IFNAME_CLIENT_TUN, 0, &interface_created)",
], "OpenVPN client callback link gates interface startup")
assert "openvpn_start_rollback_failed(" in client_start
assert "launch_status = launcher_status;" in client_start
assert "if (launcher_status == 0)" in client_start
assert "rc_service_eval_failure_errno(launcher_status, launch_errno)" in client_start
ordered(client_start, [
    "launcher_status = _eval(openvpn_argv, NULL, 0, NULL)",
    "detached_daemon_start_postcondition_with_ops(",
    "if (launch_status != 0)",
    "openvpn_start_rollback_failed(",
    "return 0;",
], "OpenVPN client detached startup rollback")
assert "symlink(\"/sbin/rc\", vpnc_scr)" not in client_start
rollback_fn = body(source, "static int\nopenvpn_start_rollback_failed")
ordered(rollback_fn, [
    "openvpn_start_rollback_reconcile_with_ops(",
    "daemon_launch_attempted",
    "openvpn_start_rollback_cleanup_owned(process_state,",
    "openvpn_script_link_remove_created(script_path,",
    "if (process_state != PROCESS_PRESENCE_ABSENT)",
], "OpenVPN callback cleanup requires launch-scoped rollback, confirmed process absence and resource ownership")
rollback_stop = body(source, "static int\nopenvpn_start_rollback_stop")
assert "openvpn_stop_pidfile_process(pidfile)" in rollback_stop
assert "SERVER_PID_FILE" in rollback_stop and "CLIENT_PID_FILE" in rollback_stop
assert "SERVER_PID_FILE, 1," in server_start and "SERVER_PID_FILE, 0," in server_start
assert "CLIENT_PID_FILE, 1," in client_start and "CLIENT_PID_FILE, 0," in client_start
assert "openvpn_start_rollback_reconcile_with_ops" in rollback_policy
assert "detached_daemon_start_rollback_with_grace_ops" in rollback_policy
assert "OPENVPN_START_ROLLBACK_GRACE_ATTEMPTS 3U" in rollback_policy
assert "openvpn_start_role_preflight_status" in rollback_policy
assert "PROCESS_PRESENCE_START_NOTIFY" in rollback_policy
assert "openvpn_start_role_preflight" in source
assert "test_started_daemon_rollback_stops_late_child" in rollback_test
assert "test_unstarted_daemon_rollback_never_stops_process" in rollback_test
assert "test_openvpn_rollback_unknown_and_wait_errors_fail_closed" in rollback_test
assert "test_second_running_scan_revokes_absence_confirmation" in rollback_test



server_conf = body(source, "static int\nopenvpn_create_server_conf")
client_conf = body(source, "static int\nopenvpn_create_client_conf")
assert "struct openvpn_client_secret_cleanup secret_cleanup;" not in server_conf
assert "struct openvpn_client_secret_cleanup secret_cleanup;" in client_conf
assert client_conf.index("struct openvpn_client_secret_cleanup secret_cleanup;") < client_conf.index(
    "openvpn_client_secret_cleanup_init(&secret_cleanup)")

client_conf_signature_start = source.index("static int\nopenvpn_create_client_conf")
client_conf_signature_end = source.index("{", client_conf_signature_start)
client_conf_signature = source[client_conf_signature_start:client_conf_signature_end]
assert "int *secret_published_out" in client_conf_signature
client_conf = body(source, "static int\nopenvpn_create_client_conf")
client_conf_compact = "".join(client_conf.split())
assert "*secret_published_out=0;" in client_conf_compact
assert ('openvpn_create_client_secret("secret",config->username,'
        'config->password,&secret_cleanup,secret_published_out)!=0') in client_conf_compact
assert "*secret_published_out=1;" not in client_conf_compact
secret_gate = "if (i_auth == 1) {"
assert secret_gate in client_conf
config_open = "fp = openvpn_config_file_open(conf_file"
assert client_conf.index(secret_gate) < client_conf.index(config_open)
assert "openvpn_client_secret_cleanup_init(&secret_cleanup)" in client_conf
assert "openvpn_client_secret_cleanup_staged(&secret_cleanup)" in client_conf
assert client_conf.index("return 1;", client_conf.index(secret_gate)) < client_conf.index(config_open)
assert 'fprintf(fp, "auth-user-pass %s\\n", "secret");' in client_conf
assert client_conf.count(
    'openvpn_create_client_secret("secret", config->username,') == 1
assert "secret_published_out" in client_conf_compact

assert 'strpbrk(username, "\\r\\n")' in helper
assert 'strpbrk(password, "\\r\\n")' in helper
assert helper.index('strpbrk(username, "\\r\\n")') < helper.index("fd = OPENVPN_CLIENT_SECRET_MKSTEMP(staged_path)")
assert helper.index('strpbrk(password, "\\r\\n")') < helper.index("fd = OPENVPN_CLIENT_SECRET_MKSTEMP(staged_path)")

assert "config_file_open_parent_dir(" in helper
assert "fcntl(fd, F_SETFD, FD_CLOEXEC)" in helper
assert "fcntl(fd, F_SETFD, FD_CLOEXEC)" in config_helper
assert "O_DIRECTORY | O_NOFOLLOW" in sync_helper
assert "next_fd = config_file_openat_with_retry(" in sync_helper
assert "directory_fd = config_file_open_with_retry(" in sync_helper
assert "fd = config_file_openat_with_retry(" in sync_helper
assert '"/proc/self/fd/%d/%s.tmp.XXXXXX"' in helper
ordered(helper, [
    "directory_fd = config_file_open_parent_dir(",
    "fd = OPENVPN_CLIENT_SECRET_MKSTEMP(staged_path)",
    "fchmod(fd, S_IRUSR | S_IWUSR)",
    'fp = fdopen(fd, "w")',
    'fprintf(fp, "%s\\n%s\\n", username, password)',
    "fflush(fp)",
    "config_file_sync_fd(fileno(fp))",
    "fclose(fp)",
    "renameat(directory_fd, staged_name,",
    "config_file_sync_fd(directory_fd)",
], "private credential publication through a pinned parent directory")
assert "config_file_sync_fd(int fd)" in sync_helper
assert "CONFIG_FILE_SYNC_MAX_EINTR_RETRIES 8U" in sync_helper
assert "interruptions >= CONFIG_FILE_SYNC_MAX_EINTR_RETRIES" in sync_helper
assert "CONFIG_FILE_SYNC_FSYNC(fd)" in sync_helper
assert "CONFIG_FILE_SYNC_MAX_EINTR_RETRIES" in test
assert "CONFIG_FILE_SYNC_MAX_EINTR_RETRIES + 2U" in test
assert "CONFIG_FILE_SYNC_MAX_EINTR_RETRIES + 1U" in test
unlink_cleanup = body(helper, "openvpn_client_secret_unlink_staged(")
assert "OPENVPN_CLIENT_SECRET_MAX_UNLINK_EINTR_RETRIES 8U" in helper
assert "interruptions >= OPENVPN_CLIENT_SECRET_MAX_UNLINK_EINTR_RETRIES" in unlink_cleanup
assert "errno == ENOENT" in unlink_cleanup
assert "openvpn_client_secret_unlink_staged(staged_path)" in helper
assert "cleanup->directory_fd = directory_fd" in helper
assert "cleanup->staged_path" in helper
assert "openvpn_client_secret_cleanup_staged(&secret_cleanup)" in client_conf
assert "VPN credential staging cleanup remains pending at %s" in client_conf

stale_cleanup = body(helper, "openvpn_client_secret_cleanup_stale(")
ordered(stale_cleanup, [
    "config_file_open_parent_dir(",
    "fdopendir(scan_fd)",
    "readdir(directory)",
    "fstatat(directory_fd, entry->d_name, &st,",
    "AT_SYMLINK_NOFOLLOW",
    "S_ISREG(st.st_mode)",
    "st.st_uid != geteuid()",
    "st.st_nlink != 1",
    "S_IRUSR | S_IWUSR",
    "config_file_unlink_staged_at(directory_fd, entry->d_name)",
    "config_file_sync_fd(directory_fd)",
], "stale private OpenVPN credential staging cleanup")
secret_remove = body(helper, "openvpn_client_secret_remove(")
ordered(secret_remove, [
    "config_file_open_parent_dir(",
    "config_file_unlink_staged_at(directory_fd, target_name)",
    "config_file_sync_fd(directory_fd)",
    "close(directory_fd)",
], "durable OpenVPN published credential removal")
assert "unlinkat removes a symlink itself" in secret_remove
assert "openvpn_client_secret_remove(symlink_path) == 0" in test
assert "openvpn_secret_unlinkat_eintr_remaining = 2" in test
assert "openvpn_secret_unlinkat_eacces_remaining = 1" in test
assert "access(secret, F_OK) == 0" in test
assert "openvpn_client_secret_cleanup_stale(secret)" in test
assert "secret.tmp.A1b2C3" in test
assert "secret.tmp.D4e5F6" in test
assert "secret.tmp.G7h8J9" in test
assert "AT_SYMLINK_NOFOLLOW" in stale_cleanup
assert "openvpn_client_secret_cleanup_stale(CLIENT_ROOT_DIR \"/secret\")" in client_conf
assert client_conf.index("openvpn_client_secret_cleanup_stale(") < client_conf.index("for (i=0; i<4; i++)")
secret_cleanup_if_stopped = body(
    source, "static void\nopenvpn_client_secret_remove_if_stopped(")
ordered(secret_cleanup_if_stopped, [
    "openvpn_start_rollback_presence(NULL, &scan_error)",
    "process_state == PROCESS_PRESENCE_ABSENT",
    "openvpn_client_secret_remove(CLIENT_ROOT_DIR \"/secret\")",
], "OpenVPN client secret cleanup only after confirmed daemon absence")
assert "OpenVPN client credential cleanup deferred" in secret_cleanup_if_stopped
rollback = body(source, "static int\nopenvpn_start_rollback_failed(")
assert "client_secret_created" in rollback
assert "process_state == PROCESS_PRESENCE_ABSENT" in rollback
assert "openvpn_client_secret_remove(CLIENT_ROOT_DIR \"/secret\")" in rollback
assert "openvpn_client_secret_remove_if_stopped(\"configuration\")" in client_start
assert "openvpn_client_secret_remove_if_stopped(\"callback preparation\")" in client_start

client_stop = body(source, "int\nstop_openvpn_client(void)")
ordered(client_stop, [
    "openvpn_stop_pidfile_process(CLIENT_PID_FILE)",
    "openvpn_tunif_stop(IFNAME_CLIENT_TUN)",
    "openvpn_client_secret_cleanup_stale(CLIENT_ROOT_DIR \"/secret\")",
    "openvpn_client_secret_remove(CLIENT_ROOT_DIR \"/secret\")",
    "config_file_unlink_staged(vpnc_scr)",
], "OpenVPN client credential cleanup after daemon stop")

assert "openvpn_client_secret_cleanup_staged(&cleanup)" in test
assert "openvpn_secret_unlink_eacces_remaining = 2U" in test
assert "saved_errno = errno ? errno : EIO" in helper
assert "openvpn_secret_test_unlink" in test
assert "openvpn_secret_unlink_calls == 2U" in test
assert "openvpn_secret_unlink_eacces_remaining" in test
assert "count_staged_files(directory, \"secret.tmp.\") == 1" in test
assert "errno = saved_errno" in helper
assert "O_TRUNC" not in helper

for signature, label in (
    ("static int\nopenvpn_create_server_conf", "server"),
    ("static int\nopenvpn_create_client_conf", "client"),
):
    config_body = body(source, signature)
    config_compact = "".join(config_body.split())
    assert "openvpn_config_file_open(conf_file,staged_conf,sizeof(staged_conf),&staged_dir_fd)" in config_compact, label
    assert "openvpn_config_file_publish(&fp,staged_conf,conf_file,0644,&staged_dir_fd)" in config_compact, label
    assert 'fopen(conf_file, "w+")' not in config_body, label
    assert "chmod(conf_file, 0644)" not in config_body, label

ccd_body = body(source, "static int\nopenvpn_create_server_acl")
server_body = body(source, "static int\nopenvpn_create_server_conf")
assert "lstat(vpns_ccd, &ccd_stat)" in ccd_body
assert "!S_ISDIR(ccd_stat.st_mode)" in ccd_body
ccd_compact = "".join(ccd_body.split())
assert "openvpn_config_file_open(ccf,staged_ccf,sizeof(staged_ccf),&ccf_dir_fd)" in ccd_compact
assert "openvpn_config_file_publish(&fp_ccf,staged_ccf,ccf,0644,&ccf_dir_fd)" in ccd_compact
assert 'fopen(ccf, "w+")' not in ccd_body
assert "chmod(ccf, 0644)" not in ccd_body
acl_gate = 'if (!openvpn_create_server_acl(fp, "ccd", vnet, vmsk))'
assert acl_gate in server_body
assert server_body.index(acl_gate) < server_body.index(
    "openvpn_config_file_publish(&fp, staged_conf, conf_file, 0644,")
assert "openvpn_config_file_discard(&fp, staged_conf" in server_body[server_body.index(acl_gate):]
assert server_body.index("return 1;", server_body.index(acl_gate)) < server_body.index(
    "openvpn_config_file_publish(&fp, staged_conf, conf_file, 0644,")

lease_parent = body(source, "static int\nopenvpn_server_lease_parent_is_current")
lease_update = body(source, "static int\nopenvpn_server_lease_update")
lease_connect = body(source, "static void\non_server_client_connect")
lease_disconnect = body(source, "static void\non_server_client_disconnect")
assert "getppid()" in lease_parent and "open(SERVER_PID_FILE" in lease_parent
assert "O_NONBLOCK" in lease_parent
assert "O_NOFOLLOW" in lease_parent and "O_CLOEXEC" in lease_parent
assert "fstat(fd, &st)" in lease_parent and "openvpn_server_lease_pid_matches" in lease_parent
assert "st.st_uid != (uid_t)0" in lease_parent
ordered(lease_update, [
    "vpn_server_lease_lock_acquire(VPN_SERVER_LEASE_LOCK_FILE)",
    "openvpn_server_lease_parent_is_current()",
    "source_fd = open(path, O_RDONLY | O_NONBLOCK | O_NOFOLLOW | O_CLOEXEC)",
    "fstat(source_fd, &source_stat)",
    "source_stat.st_uid != geteuid()",
    'source = fdopen(source_fd, "r")',
    "openvpn_config_file_open(path, staged_path",
    "openvpn_server_lease_copy(source, stage",
    "openvpn_config_file_publish(&stage, staged_path, path, 0644,",
    "vpn_server_lease_lock_release(lock_fd)",
], "shared locked, current-daemon OpenVPN lease update")
assert "return stale_callback ? -2 : -1;" in lease_update
lease_clear = body(source, "static int\nopenvpn_server_lease_clear")
ordered(lease_clear, [
    "vpn_server_lease_lock_acquire(VPN_SERVER_LEASE_LOCK_FILE)",
    "config_file_unlink_staged(SERVER_PID_FILE)",
    "config_file_unlink_staged(VPN_SERVER_LEASE_FILE)",
    "vpn_server_lease_lock_release(lock_fd)",
], "OpenVPN clear fences callbacks before deleting leases")
root_clear = body(vpn_server, "static int\nclear_vpns_lease_file")
assert '#define VPN_SERVER_OPENVPN_PID_FILE' in rc_header
ordered(root_clear, [
    "vpn_server_lease_lock_acquire(VPN_SERVER_LEASE_LOCK_FILE)",
    "config_file_unlink_staged(VPN_SERVER_OPENVPN_PID_FILE)",
    "config_file_unlink_staged(VPN_SERVER_LEASE_FILE)",
    "vpn_server_lease_lock_release(lock_fd)",
], "RC clear fences OpenVPN callbacks before deleting leases")
assert "unlink(" not in lease_clear
assert "unlink(" not in root_clear
assert "if (source_fd >= 0)" in lease_update
assert "openvpn_server_lease_pid_matches" in lease_policy
assert "openvpn_server_lease_pid_matches" in lease_policy_test
assert "fgetc(source)" in lease_policy and "if (ch == '\\0')" in lease_policy
assert "if (ch == EOF && ferror(source))" in lease_policy
assert "errno = EOVERFLOW;" in lease_policy
assert "assert(errno == EOVERFLOW);" in lease_policy_test
assert r"laptop\0ignored" in lease_policy_test
assert "fgets(line, sizeof(line), source)" not in lease_policy
for token in ('lstat("/tmp", &tmp_stat)',
              "vpn_server_lease_lock_tmp_directory_is_trusted(&tmp_stat)",
              "S_ISVTX", "O_WRONLY | O_NONBLOCK", "O_NOFOLLOW", "O_CLOEXEC",
              '#if defined(APP_OPENVPN)', '#else /* !APP_OPENVPN */'):
    assert token in lease_lock, token
for token in ("getgrnam(SYS_GROUP_NOGROUP)", "fchown(fd, owner_uid, group_gid)",
              "VPN_SERVER_LEASE_LOCK_MODE", "O_NOFOLLOW", "O_CLOEXEC",
              "st.st_uid != owner_uid", "st.st_gid != group_gid", "F_SETLKW"):
    assert token in lease_lock, token
assert "fork()" in lease_lock_test and "select(" in lease_lock_test
assert "getpwnam(\"nobody\")" in lease_lock_test
assert "lstat(\"/tmp\", &tmp_stat)" in lease_lock
ppp_lock = lease_lock.split("#else /* !APP_OPENVPN */", 1)[1]
assert 'lstat("/tmp", &tmp_stat)' in ppp_lock
assert "vpn_server_lease_lock_tmp_directory_is_trusted(&tmp_stat)" in ppp_lock
assert "test_tmp_directory_trust_policy" in lease_lock_ppp_test
assert "setgid(vpn_group->gr_gid)" in lease_lock_test
assert "setuid(vpn_user->pw_uid)" in lease_lock_test
assert "#define APP_OPENVPN 1" in lease_lock_test
assert "(st.st_mode & 07777) == 0620" in lease_lock_test
assert "mkfifo(path, 0600)" in lease_lock_test
assert "errno == ENXIO" in lease_lock_test

assert "if (source_fd < 0 && (!is_add || errno != ENOENT))" in lease_update
assert "openvpn_server_lease_copy(source, stage" in lease_update
assert "fclose(source)" in lease_update
lease_compact = "".join(lease_update.split())
assert "openvpn_config_file_open(path,staged_path,sizeof(staged_path),&stage_dir_fd)" in lease_compact
assert "openvpn_config_file_publish(&stage,staged_path,path,0644,&stage_dir_fd)" in lease_compact
assert "openvpn_config_file_discard(&stage,staged_path,&stage_dir_fd)" in lease_compact
assert "openvpn_server_lease_update(VPN_SERVER_LEASE_FILE, 1" in lease_connect
assert "openvpn_server_lease_update(VPN_SERVER_LEASE_FILE, 0" in lease_disconnect
for callback, label in ((lease_connect, "connect"), (lease_disconnect, "disconnect")):
    ordered(callback, ["openvpn_server_lease_update(", "if (lease_status != 0)",
                       "if (lease_status == -2)", "return;",
                       "if (check_if_file_exist(script_name))", "_eval(hook_argv, NULL, 0, NULL)"],
            f"{label} hook independent of bookkeeping failures but fenced for stale daemon")
    assert "lease_status = openvpn_server_lease_update(" in callback

assert 'fopen(clients_l2, "w")' not in source
assert "rename(clients_l2, clients_l1)" not in source
assert "config_file_open_parent_dir(" in sync_helper
assert "next_fd = config_file_openat_with_retry(" in sync_helper
assert "O_DIRECTORY | O_NOFOLLOW | O_CLOEXEC" in sync_helper
assert "O_DIRECTORY | O_NOFOLLOW" in sync_helper
assert '"/proc/self/fd/%d/%s.tmp.XXXXXX"' in config_helper
ordered(config_helper, [
    "parent_fd = config_file_open_parent_dir(",
    "fd = OPENVPN_CONFIG_FILE_MKSTEMP(staged_path)",
    "fstat(fd, &st)",
    "fchmod(fd, S_IRUSR | S_IWUSR)",
    'fp = fdopen(fd, "w")',
    "fflush(fp)",
    "ferror(fp)",
    "sync_result = config_file_sync_fd(fd)",
    "fchmod(fd, mode)",
    "sync_result = config_file_sync_fd(fd)",
    "fclose(fp)",
    "renameat(*directory_fd, staged_name,",
    "config_file_sync_fd(*directory_fd)",
], "private staged atomic OpenVPN configuration publication")
assert "renameat(directory_fd, staged_name," in helper
assert "config_file_sync_fd(directory_fd)" in helper
assert "unlinkat(*directory_fd, staged_name, 0)" in config_helper
assert "openvpn_config_file_discard(stream, staged_path, directory_fd)" in config_helper
config_open = body(config_helper, "openvpn_config_file_open(")
config_open_call = config_open.index("OPENVPN_CONFIG_FILE_MKSTEMP(staged_path)")
config_open_fail = config_open.index("if (fd < 0)", config_open_call)
config_open_clear = config_open.index("staged_path[0]", config_open_fail)
config_open_goto = config_open.index("goto failed;", config_open_fail)
assert config_open_fail < config_open_clear < config_open_goto
secret_publish = body(helper, "openvpn_client_secret_publish_ex(")
secret_publish_call = secret_publish.index("OPENVPN_CLIENT_SECRET_MKSTEMP(staged_path)")
secret_publish_fail = secret_publish.index("if (fd < 0)", secret_publish_call)
secret_publish_clear = secret_publish.index("staged_path[0]", secret_publish_fail)
secret_publish_goto = secret_publish.index("goto failed;", secret_publish_fail)
assert secret_publish_fail < secret_publish_clear < secret_publish_goto
secret_rename = secret_publish.index("renameat(directory_fd, staged_name,")
secret_visible = secret_publish.index("*published = 1;", secret_rename)
secret_parent_sync = secret_publish.index("config_file_sync_fd(directory_fd)", secret_visible)
assert secret_rename < secret_visible < secret_parent_sync
assert "*published = 0;" in secret_publish
secret_compat = body(helper, "openvpn_client_secret_publish(")
assert "openvpn_client_secret_publish_ex(" in secret_compat
assert "cleanup, NULL" in secret_compat
secret_conf = body(source, "static int\nopenvpn_create_client_conf(")
secret_conf_compact = "".join(secret_conf.split())
assert ("openvpn_create_client_secret(\"secret\",config->username,"
        "config->password,&secret_cleanup,secret_published_out)") in secret_conf_compact
assert "*secret_published_out=1;" not in secret_conf_compact
assert "secret_published_out" in secret_conf
assert "openvpn_client_secret_publish_ex(" in secret_writer
assert "config_file_test_mkstemp_fail" in config_test
assert "openvpn_secret_mkstemp_fail" in test
assert "mkstemp_collision" in config_test and "mkstemp_collision" in test
assert "keep-collision-target" in config_test and "keep-collision-target" in test
assert "CONFIG_FILE_SYNC_MAX_EINTR_RETRIES 8U" in sync_helper
sync_fd = body(sync_helper, "config_file_sync_fd(")
assert "interruptions >= CONFIG_FILE_SYNC_MAX_EINTR_RETRIES" in sync_fd
assert "errno != EINTR" in sync_fd
assert "CONFIG_FILE_SYNC_FSYNC(fd)" in sync_fd
assert "config_file_test_fsync_always_eintr" in config_test
assert "FD_CLOEXEC" in config_test
assert "stage_directory_fd == -1" in config_test
assert "CONFIG_FILE_SYNC_MAX_EINTR_RETRIES + 1U" in config_test
assert "config_file_test_fsync_fail_from_call" in config_test
assert "CONFIG_FILE_SYNC_MAX_EINTR_RETRIES + 2U" in config_test
assert "do {\n\t\tsync_result = fsync(fd);" not in config_helper
for (label, source_test) in (("credential", test), ("config", config_test)):
    assert "config_file_sync_parent(" in source_test, label
    assert "linked-parent" in source_test, label
assert 'openvpn_client_secret_publish(' in test
assert 'openvpn_client_secret_publish_ex(' in test
assert '"visible-after-sync-failure"' not in test
assert 'visible-user\\nvisible-password' in test
assert "assert(published == 1);" in test
assert "assert(published == 0);" in test
assert 'linked_secret, "redirected-user"' in test
assert "read_exact(secret, \"retry-user\\nretry-password\\n\")" in test
assert "begin_config(linked_config" in config_test
assert "stage_directory_fd == -1" in config_test
assert "read_exact(config, \"new-config\\n\")" in config_test
assert "errno == ELOOP || errno == ENOTDIR" in test
assert "errno == ELOOP || errno == ENOTDIR" in config_test

assert "unlink(staged_path)" in config_helper
assert "errno = saved_errno" in config_helper
assert "RLIMIT_FSIZE" in config_test and "write_errno == EFBIG" in config_test
assert "staged_stat.st_mode & 0777" in config_test
assert "after.st_mode & 0777" in config_test
assert "before.st_ino != after.st_ino" in config_test
assert "last-good-config" in config_test

assert "assert((before.st_mode & 0777) == 0666)" in test
assert "assert((after.st_mode & 0777) == 0600)" in test
assert 'count_staged_files(directory, "blocked.tmp.") == 0' in test

paths = (
    "trunk/user/rc/src/rc.h",
    "trunk/user/rc/src/services_ex.c",
    "trunk/user/rc/src/ddns_fqdn_policy.h",
    "trunk/user/rc/src/tests/ddns_fqdn_policy.c",
    "trunk/user/rc/src/vpn_server.c",
    "trunk/user/rc/src/vpn_openvpn.c",
    "trunk/user/rc/src/openvpn_client_secret_file.h",
    "trunk/user/rc/src/config_file_sync.h",
    "trunk/user/rc/src/openvpn_config_file.h",
    "trunk/user/rc/src/openvpn_server_lease_policy.h",
    "trunk/user/rc/src/vpn_server_lease_lock.h",
    "trunk/user/rc/src/tests/openvpn_client_secret_file.c",
    "trunk/user/rc/src/tests/openvpn_config_file.c",
    "trunk/user/rc/src/tests/openvpn_server_lease_policy.c",
    "trunk/user/rc/src/openvpn_client_credentials_policy.h",
    "trunk/user/rc/src/tests/openvpn_client_credentials_policy.c",
    "trunk/user/rc/src/openvpn_script_link.h",
    "trunk/user/rc/src/tests/openvpn_script_link.c",
    "trunk/user/rc/src/tests/vpn_server_lease_lock.c",
    "scripts/check_openvpn_client_secret.py",
    ".github/workflows/openvpn-client-secret.yml",
)
push, remaining = workflow.split("  pull_request:", 1)
pr = remaining.split("  workflow_dispatch:", 1)[0]
for path in paths:
    quoted = "'" + path + "'"
    assert push.count(quoted) == 1, f"push path filter must contain exactly one {path}"
    assert pr.count(quoted) == 1, f"pull_request path filter must contain exactly one {path}"

print("OpenVPN client credential source and workflow contracts: PASS")# Server-side export embeds a freshly generated client private key.
# Use private atomic publication and fail closed for every key/generator error.
export_key_reader = body(source, "static int\nopenvpn_add_key")
ordered(export_key_reader, [
    "open(buff, O_RDONLY | O_NONBLOCK | O_NOFOLLOW | O_CLOEXEC)",
    "fstat(fd, &st)",
    "S_ISREG(st.st_mode)",
    "st.st_uid != geteuid()",
    "st.st_nlink != 1",
    'fdopen(fd, "r")',
    'strstr(buff, "-----BEGIN ")',
    'strstr(buff, "-----END ")',
    "ferror(fpk)",
    "fclose(fpk)",
], "OpenVPN embedded key validation")
assert "secret_key = (strcmp(key_sect, \"key\") == 0" in export_key_reader
assert "(st.st_mode & 0077) != 0" in export_key_reader
assert "if (skip_head || !seen_end)" in export_key_reader
ddns_resolver_start = services_ex.index("int\nget_ddns_fqdn_status(")
ddns_resolver_end = services_ex.index(
    "/* Preserve the legacy API", ddns_resolver_start
)
ddns_resolver = services_ex[ddns_resolver_start:ddns_resolver_end]
ordered(ddns_resolver, [
    "rc_wan_nvram_copy_snapshot(",
    "primary_system = get_inadyn_system(ddns_server);",
    "secondary_system = get_inadyn_system(ddns2_server);",
    "ddns_fqdn_select_status(",
], "DDNS hostname selection uses one checked NVRAM snapshot")
for key in ("ddns_enable_x", "ddns_server_x", "ddns_hostname_x",
            "ddns_hostname2_x", "ddns_hostname3_x", "ddns2_server", "ddns2_hname"):
    assert '"' + key + '"' in ddns_resolver, key
assert "inadyn_nvram_snapshot_begin" in ddns_resolver
assert "inadyn_nvram_snapshot_end" in ddns_resolver
assert "ddns_fqdn_status" in rc_header
assert "ddns_fqdn_provider_supported" in ddns_policy
assert "ddns_fqdn_valid_hostname" in ddns_policy
assert "ddns_fqdn_asus_hostname_valid" in ddns_policy
assert "ddns_fqdn_asus_hostname_valid(hostname1)" in ddns_policy
assert "length > 253" in ddns_policy and "length > 254" in ddns_policy
asus_validator = body(ddns_policy, "ddns_fqdn_asus_hostname_valid(const char *hostname)")
assert "ch >= 'A' && ch <= 'Z'" in asus_validator
assert "memcmp(" not in asus_validator
assert "test_unrooted_hostname_cannot_exceed_253_octets" in ddns_test
assert "ch == '-'" in ddns_policy
assert "ENAMETOOLONG" in ddns_policy
remote_host_validator = body(source, "openvpn_safe_remote_host(const char *host)")
ordered(remote_host_validator, [
    "len = strlen(host);",
    "if (host[len - 1] == '.')",
    "len--;",
    "if (len == 0 || len > 253)"
], "OpenVPN host validation must count the terminal DNS root dot outside the 253-character limit")
assert "test_maximum_length_fqdn_with_root_dot_is_valid" in ddns_test

for token in ("test_primary_provider_hostname_priority",
              "test_primary_hostname_fallback_order",
              "test_asus_provider_requires_managed_suffix",
              "test_unsupported_primary_provider_falls_back_to_secondary",
              "test_selected_hostname_is_copied_and_never_truncated",
              "test_remote_hostname_rejects_configuration_injection"):
    assert token in ddns_test, token

export_fn = body(source, "int\novpn_server_expcli_main(int argc, char **argv)")
export_compact = "".join(export_fn.split())
assert "openvpn_config_file_open(tmp_ovpn_conf,staged_ovpn_conf,sizeof(staged_ovpn_conf),&staged_dir_fd)" in export_compact
assert "openvpn_config_file_publish(&fp,staged_ovpn_conf,tmp_ovpn_conf,0600,&staged_dir_fd)" in export_compact
ordered(export_fn, [
    'char tmp_ovpn_path[] = "/tmp/export_ovpn.XXXXXX"',
    "if (!mkdtemp(tmp_ovpn_path))",
    'setenv("CRT_PATH_CLI", tmp_ovpn_path, 1)',
    "cert_status = _eval(cert_argv, NULL, 0, NULL)",
    'unsetenv("CRT_PATH_CLI")',
    "if (cert_status != 0)",
    "fp = openvpn_config_file_open(tmp_ovpn_conf, staged_ovpn_conf",
    'openvpn_add_key(fp, SERVER_CERT_DIR, openvpn_server_keys[0], "ca")',
    'openvpn_add_key(fp, tmp_ovpn_path, openvpn_client_keys[1], "cert")',
    'openvpn_add_key(fp, tmp_ovpn_path, openvpn_client_keys[2], "key")',
    "keygen_status = doSystem(",
    "if (keygen_status != 0)",
    "chmod(tls_client_key_path, S_IRUSR | S_IWUSR)",
    'openvpn_client_keys[3], "tls-crypt-v2") != 0',
    "openvpn_export_remove_tempdir(tmp_ovpn_path)",
    "openvpn_config_file_publish(&fp, staged_ovpn_conf",
], "private, fail-closed OpenVPN client export")
assert "openvpn_config_file_discard(&fp, staged_ovpn_conf" in export_fn
assert 'fopen(tmp_ovpn_conf, "w+")' not in export_fn
assert "unix2dos" not in export_fn
assert "chmod(tmp_ovpn_conf" not in export_fn
assert "if (env_set && unsetenv(" in export_fn
assert "staged_dir_fd >= 0" in export_fn
assert "openvpn_config_file_discard(&fp, staged_ovpn_conf" in export_fn
assert "get_ddns_fqdn_status(wan_addr_buffer,sizeof(wan_addr_buffer))" in export_compact
assert "get_ddns_fqdn()" not in export_fn
assert "openvpn_safe_remote_host(wan_addr)" in export_compact
assert export_compact.index("openvpn_safe_remote_host(wan_addr)") < export_compact.index('fprintf(fp,"remote%s%d\\n",wan_addr,options.port)')
assert "get_wan_unit_value(0, \"ipaddr\")" not in export_fn
assert "get_wan_unit_value_copy_status(0,\"ipaddr\",wan_addr_buffer" in export_compact
assert "char wan_addr_buffer[NVRAM_MAX_VALUE_LEN + 1]" in export_fn
assert "if (temp_dir_created)" in export_fn

print("OpenVPN client credential and private export source/workflow contracts: PASS")
