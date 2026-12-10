#!/usr/bin/env python3
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
UQMI = ROOT / "trunk/user/uqmi"
RC = ROOT / "trunk/user/rc/src"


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
                return source[brace + 1:pos]
    raise AssertionError("incomplete function: " + signature)


def main() -> None:
    modem = (RC / "usb_modem.c").read_text()
    modem_header = (RC / "modem_qmi_credentials_file.h").read_text()
    modem_test = (RC / "tests/modem_qmi_credentials_file.c").read_text()
    config_sync_header = (RC / "config_file_sync.h").read_text()
    start_policy = (RC / "modem_wan_start_policy.h").read_text()
    start_policy_test = (RC / "tests/modem_wan_start_policy.c").read_text()
    status_reader = (RC / "modem_qmi_status_file.h").read_text()
    status_reader_test = (RC / "tests/modem_qmi_status_file.c").read_text()
    wds_start = body((UQMI / "commands-wds.c").read_text(), "cmd_wds_start_network_cb(")
    parser = (UQMI / "uqmi-private-credentials.c").read_text()
    parser_header = (UQMI / "uqmi-private-credentials.h").read_text()
    parser_test = (UQMI / "tests/private_credentials.c").read_text()
    uqmi_main = (UQMI / "main.c").read_text()
    uqmi_header = (UQMI / "commands.h").read_text()
    uqmi_commands = (UQMI / "commands.c").read_text()
    uqmi_wds = (UQMI / "commands-wds.c").read_text()
    makefile = (UQMI / "Makefile").read_text()
    workflow = Path(".github/workflows/usb-modem-identity-stability.yml").read_text()

    # The public dispatcher serializes QMI session operations and binds them
    # to the persisted physical USB identity before entering start/stop paths.
    qmi_control = body(modem, "qmi_control_network(const char *control_node, int is_start)")
    assert "modem_qmi_session_lock_acquire(MODEM_QMI_SESSION_LOCK_PATH)" in qmi_control
    assert "modem_node_file_read_identity(" in qmi_control
    assert "modem_qmi_owner_session_preflight(" in qmi_control
    assert "modem_qmi_owner_file_write(MODEM_NODE_DIR, usb_port_id, devnum)" in qmi_control
    qmi_lock = qmi_control.index("modem_qmi_session_lock_acquire(")
    qmi_identity = qmi_control.index("modem_node_file_read_identity(")
    qmi_owner = qmi_control.index("modem_qmi_owner_session_preflight(")
    qmi_owner_write = qmi_control.index("modem_qmi_owner_file_write(")
    qmi_start_call = qmi_control.index("qmi_control_network_start(device_path)")
    assert qmi_lock < qmi_identity < qmi_owner < qmi_owner_write < qmi_start_call
    assert "qmi_control_network_stop_locked(device_path)" in qmi_control

    assert "static int qmi_control_network_stop_locked(char *);" in modem
    assert "qmi_control_network_start(char *device_path)" in modem
    assert "qmi_control_network_rollback_start(char *device_path)" in modem
    qmi_stop = body(modem, "qmi_control_network_stop_locked(char *device_path)")
    pdh_cleanup = qmi_stop.index("cleanup_status = modem_qmi_handle_file_unlink_status(unlink_status, errno);")
    release_gate = qmi_stop.index("if (!modem_qmi_client_id_release_allowed(cleanup_status))", pdh_cleanup)
    release_return = qmi_stop.index("return 1;", release_gate)
    # Stop uses the exact CID that start-network persisted; release remains gated
    # on verified PDH-marker cleanup so a recoverable WDS client is never orphaned.
    cid_read = qmi_stop.index("qmi_client_id = get_qmi_handle(QMI_CLIENT_ID);")
    stop_command = qmi_stop.index('"--stop-network"')
    release_client_option = qmi_stop.index('"--set-client-id"', release_gate)
    release_command = qmi_stop.index('"--release-client-id"', release_gate)
    assert cid_read < stop_command < pdh_cleanup < release_gate < release_return < release_client_option < release_command
    assert qmi_stop.index("client_id_arg", release_client_option) < release_command
    assert "preserving WDS client ID for recovery" in qmi_stop[release_gate:release_return]
    assert "modem_qmi_owner_markers_absent(" in qmi_stop
    assert "modem_qmi_owner_file_remove(MODEM_NODE_DIR)" in qmi_stop
    assert "modem_qmi_client_id_release_allowed(int packet_data_handle_cleanup_status)" in start_policy
    assert "return packet_data_handle_cleanup_status == 0;" in start_policy
    assert "test_qmi_client_id_release_waits_for_pdh_cleanup" in start_policy_test

    qmi_start = body(modem, "qmi_control_network_start(")
    assert "rc_wan_nvram_copy_snapshot(" in qmi_start
    for key in ("modem_pin", "modem_user", "modem_pass", "modem_apn", "modem_nets"):
        assert f'"{key}"' in qmi_start
    assert "rc_wan_nvram_parse_int_value(" in qmi_start
    assert "nvram_safe_get(" not in qmi_start
    assert "nvram_get_int(" not in qmi_start
    assert "modem_qmi_credentials_file_create(pin_code, NULL, NULL" in qmi_start
    assert "modem_qmi_credentials_file_create(NULL, username, password" in qmi_start
    assert qmi_start.count('"--private-credentials-file"') == 2
    for secret_option in ('"--verify-pin1"', '"--username"', '"--password"'):
        assert secret_option not in qmi_start
    for value in ("pin_code", "username", "password"):
        assert f"modem_qmi_credentials_wipe({value}," in qmi_start
    assert "credentials_file.path" in qmi_start
    assert "static int qmi_control_network(const char *, int);" in modem
    qmi_start_compact = "".join(qmi_start.split())
    start_result = qmi_start_compact.index("attempt_status=modem_qmi_start_attempt_status(")
    credential_cleanup = qmi_start_compact.index(
        "cleanup_status=modem_qmi_credentials_file_cleanup_retry(&credentials_file);",
        start_result,
    )
    rollback_gate = qmi_start_compact.index(
        "if(modem_qmi_start_cleanup_failure_requires_stop(cleanup_status,attempt_status,ambiguous_session))",
        credential_cleanup,
    )
    rollback_call = qmi_start_compact.index(
        "qmi_control_network_rollback_start(device_path)", rollback_gate
    )
    rollback_log = qmi_start_compact.index("if(rollback_status!=0)", rollback_call)
    preserve_errno = qmi_start_compact.index("errno=cleanup_status;", rollback_log)
    assert credential_cleanup < rollback_gate < rollback_call < rollback_log < preserve_errno
    rollback_helper = body(modem, "qmi_control_network_rollback_start(")
    assert "return qmi_control_network_stop_locked(device_path);" in rollback_helper
    pending_publish = qmi_start_compact.index(
        "modem_qmi_status_file_publish_pending(QMI_HANDLE_PDH)"
    )
    start_network = qmi_start_compact.index(
        "start_status=_eval(start_argv,NULL,0,NULL)", pending_publish
    )
    assert pending_publish < start_network
    assert "modem_qmi_start_cleanup_failure_requires_stop" in start_policy
    assert "test_qmi_credential_cleanup_failure_rolls_back_possible_session" in start_policy_test
    assert "modem_qmi_status_file_publish_pending(QMI_HANDLE_PDH)" in qmi_start
    assert "qmi_control_network_rollback_start(device_path)" in qmi_start
    assert "modem_qmi_start_attempt_requires_stop(attempt_status,ambiguous_session)" in "".join(qmi_start.split())
    assert "modem_qmi_start_attempt_requires_stop" in start_policy
    assert "test_qmi_ambiguous_start_rolls_back_before_returning_failure" in start_policy_test
    assert "uqmi_status_file_write(\"/tmp/qmi-handle\"" in wds_start
    assert "req->ret = QMI_ERROR_NO_DATA;" in wds_start
    assert 'static const char pending[] = "pending";' in status_reader
    assert "link(staging, path)" in status_reader
    assert "config_file_sync_parent(path)" in status_reader
    assert "config_file_unlink_staged(staging)" in status_reader
    assert "test_qmi_status_file_pending_marker_blocks_duplicate_start" in status_reader_test
    assert "test_qmi_status_file_pending_marker_sync_failure_removes_file" in status_reader_test

    assert '#include "modem_qmi_credentials_file.h"' in modem
    assert "mkdtemp(" in modem_header
    assert "O_NOFOLLOW" in modem_header and "O_DIRECTORY" in modem_header
    assert "(directory_stat.st_mode & 07777) != 0700" in modem_header
    assert "(file_stat.st_mode & 07777) != 0600" in modem_header
    assert "O_CREAT | O_EXCL | O_NOFOLLOW" in modem_header
    assert "fstatat(" in modem_header and "config_file_unlink_staged_at(" in modem_header
    assert "CONFIG_FILE_SYNC_UNLINKAT(directory_fd, stage_name, 0)" in config_sync_header
    assert "CONFIG_FILE_SYNC_MAX_UNLINK_EINTR_RETRIES" in config_sync_header
    assert "modem_qmi_credentials_file_cleanup(" in modem_header
    assert "file->file_identity_valid = 1;" in modem_header
    create = body(modem_header, "modem_qmi_credentials_file_create(")
    assert "MODEM_QMI_CREDENTIALS_CLOSE(dirfd)" in create
    assert "modem_qmi_credentials_file_cleanup_retry(file)" in create
    cleanup = body(modem_header, "modem_qmi_credentials_file_cleanup(struct modem_qmi_credentials_file *file)\n{")
    assert "config_file_unlink_staged_at(" in cleanup
    assert "config_file_unlink_staged_at(" in create
    assert "test_credentials_cleanup_retries_unlink_eintr" in modem_test
    assert "test_credentials_cleanup_bounds_persistent_unlink_eintr" in modem_test
    assert "MODEM_QMI_CREDENTIALS_CLOSE(dirfd)" in cleanup
    assert "file_stat.st_dev != file->file_device" in cleanup
    retry = body(modem_header, "modem_qmi_credentials_file_cleanup_retry(\n\tstruct modem_qmi_credentials_file *file)\n{")
    assert "attempt < 2U" in retry
    assert "status = modem_qmi_credentials_file_cleanup(file);" in retry
    assert "test_cleanup_retry_recovers_after_transient_close_error" in modem_test
    assert "file_stat.st_ino != file->file_inode" in cleanup
    assert "test_private_qmi_credentials_round_trip_and_cleanup" in modem_test
    assert "test_injection_and_incomplete_pairs_are_rejected" in modem_test
    assert "test_cleanup_refuses_replacement_inode" in modem_test
    assert "test_directory_close_eintr_cleans_staged_credentials" in modem_test
    qmi_start = body(modem, "qmi_control_network_start(")
    assert qmi_start.count("if (credentials_file.directory[0])") == 2
    assert qmi_start.index("memset(&credentials_file, 0, sizeof(credentials_file));") < qmi_start.index("modem_qmi_credentials_file_create(pin_code, NULL, NULL,")

    assert '"private-credentials-file"' in uqmi_main
    assert '"d:k:C:"' in uqmi_main
    assert "uqmi_private_credentials_load(" in uqmi_main
    assert "uqmi_add_command_before_requests(private_credentials.pin" in uqmi_main
    assert "uqmi_add_command(private_credentials.username" in uqmi_main
    assert "uqmi_add_command(private_credentials.password" in uqmi_main
    assert "uqmi_private_credentials_clear(&private_credentials)" in uqmi_main

    queue_header = (UQMI / "uqmi-command-queue-policy.h").read_text()
    queue_test = (UQMI / "tests/command_queue.c").read_text()
    append = body(uqmi_commands, "uqmi_add_command(")
    insert = body(uqmi_commands, "uqmi_add_command_before_requests(")
    queue_insert = body(queue_header, "uqmi_cmd_queue_insert(")
    assert "uqmi_cmd_queue_insert(&cmds, &n_cmds, n_cmds" in append
    assert "uqmi_cmd_queue_insert(&cmds, &n_cmds, insert_at" in insert
    assert "int uqmi_add_command(char *arg, int longidx);" in uqmi_header
    assert "if (uqmi_add_command(optarg, cmd_opt) < 0)" in uqmi_main
    assert "uqmi_add_command(private_credentials.username" in uqmi_main
    assert "uqmi_add_command(private_credentials.password" in uqmi_main
    assert "if (!resized)" in queue_insert
    assert "*commands = resized;" in queue_insert
    assert "(*count)++;" in queue_insert
    assert "test_allocation_failure_preserves_existing_queue" in queue_test
    assert "test_invalid_index_and_count_overflow_are_rejected" in queue_test
    insert = body(uqmi_commands, "uqmi_add_command_before_requests(")
    assert "cmds[insert_at].handler->type == CMD_TYPE_OPTION" in insert
    assert "memmove(&resized[index + 1]" in queue_insert
    assert "return -1;" in insert
    assert "reallocate" in queue_insert
    assert "cmds[idx].arg = optarg;" not in uqmi_commands
    assert "uqmi_wipe_memory(uqmi_command_buffer" in uqmi_commands
    assert "uqmi_wds_clear_sensitive_options();" in uqmi_commands
    assert "uqmi_wds_clear_sensitive_options" in uqmi_header
    clear_wds = body(uqmi_wds, "uqmi_wds_clear_sensitive_options(")
    assert "qmi_set_ptr(&wds_sn_req, username, NULL)" in clear_wds
    assert "qmi_set_ptr(&wds_sn_req, password, NULL)" in clear_wds
    assert "qmi_set_ptr(&wds_sn_req, apn, NULL)" in clear_wds
    assert "uqmi-private-credentials.c" in makefile

    assert "openat(dirfd, basename" in parser
    assert "O_RDONLY | O_NOFOLLOW" in parser
    assert "fstatat(dirfd, basename" in parser
    assert parser.index("unlinkat(dirfd, basename, 0)") < parser.index("count = read(")
    assert "directory_stat.st_uid != geteuid()" in parser
    assert "opened_stat.st_uid != geteuid()" in parser
    assert "opened_stat.st_nlink != 1" in parser
    assert "AT_SYMLINK_NOFOLLOW" in parser
    assert "uqmi_private_credentials_wipe(buffer, sizeof(buffer))" in parser
    assert "UQMI_PRIVATE_CREDENTIALS_MAX" in parser_header
    assert "test_symlinks_are_not_followed" in parser_test
    assert "test_file_mode_and_link_count_are_checked" in parser_test
    assert "test_malformed_files_are_consumed_but_not_accepted" in parser_test

    for path in (
        "trunk/user/uqmi/main.c",
        "trunk/user/uqmi/commands.c",
        "trunk/user/uqmi/uqmi-command-queue-policy.h",
        "trunk/user/uqmi/tests/command_queue.c",
        "trunk/user/uqmi/commands.h",
        "trunk/user/uqmi/commands-wds.c",
        "trunk/user/uqmi/uqmi-private-credentials.c",
        "trunk/user/uqmi/uqmi-private-credentials.h",
        "trunk/user/uqmi/tests/private_credentials.c",
        "trunk/user/uqmi/Makefile",
        "trunk/user/rc/src/modem_qmi_credentials_file.h",
        "trunk/user/rc/src/tests/modem_qmi_credentials_file.c",
        "trunk/user/rc/src/modem_wan_start_policy.h",
        "trunk/user/rc/src/tests/modem_wan_start_policy.c",
        "trunk/user/rc/src/usb_modem.c",
        "scripts/check_uqmi_private_credentials.py",
    ):
        assert workflow.count(path) >= 2 if path not in (
            "trunk/user/uqmi/uqmi-private-credentials.c",
            "trunk/user/uqmi/uqmi-private-credentials.h",
            "trunk/user/uqmi/Makefile",
            "trunk/user/rc/src/modem_qmi_credentials_file.h",
            "trunk/user/rc/src/tests/modem_qmi_credentials_file.c",
            "scripts/check_uqmi_private_credentials.py",
        ) else workflow.count(path) >= 1, f"missing workflow path: {path}"

    print("QMI credential isolation and WDS teardown ownership contracts: PASS")


if __name__ == "__main__":
    main()
