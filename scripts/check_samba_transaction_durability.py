#!/usr/bin/env python3
"""Guard the crash-consistency ordering of the Samba passdb/config journal."""

from pathlib import Path

HEADER = Path("trunk/user/rc/src/samba_config_transaction.h").read_text()
SYNC_HEADER = Path("trunk/user/rc/src/config_file_sync.h").read_text()
RETRY_POLICY = Path("trunk/user/rc/src/rc_io_retry_policy.h").read_text()
TRANSACTION_TEST = Path("trunk/user/rc/src/tests/samba_config_transaction.c").read_text()
CONFIG_FILE_HEADER = Path("trunk/user/rc/src/samba_config_file.h").read_text()
CONFIG_FILE_TEST = Path("trunk/user/rc/src/tests/samba_config_file.c").read_text()
STORAGE_SERVICES = Path("trunk/user/rc/src/services_stor.c").read_text()
SERVICE_EX = Path("trunk/user/rc/src/services_ex.c").read_text()
DEV_INIT = Path("trunk/user/scripts/files/sbin/dev_init.sh").read_text()
assert '#include "config_file_sync.h"' in HEADER
assert '#include "config_file_sync.h"' in HEADER
assert "#define CONFIG_FILE_SYNC_MAX_EINTR_RETRIES 8U" in SYNC_HEADER
sync_helper = SYNC_HEADER[SYNC_HEADER.index("config_file_sync_fd(int fd)"):]
assert "for (;;)" in sync_helper
assert "status = CONFIG_FILE_SYNC_FSYNC(fd);" in sync_helper
assert "status == 0 || errno != EINTR" in sync_helper
assert "interruptions >= CONFIG_FILE_SYNC_MAX_EINTR_RETRIES" in sync_helper
assert "++interruptions;" in sync_helper



def body(signature: str) -> str:
    start = HEADER.index(signature)
    opening = HEADER.index("{", start)
    depth = 0
    for offset in range(opening, len(HEADER)):
        char = HEADER[offset]
        if char == "{":
            depth += 1
        elif char == "}":
            depth -= 1
            if depth == 0:
                return HEADER[opening + 1 : offset]
    raise AssertionError(f"unterminated function: {signature}")


def compact(source: str) -> str:
    return "".join(source.split())


assert '#include "rc_io_retry_policy.h"' in HEADER
assert "#define RC_IO_MAX_EINTR_RETRIES 8U" in RETRY_POLICY
assert "#define SAMBA_CONFIG_TRANSACTION_READ" in HEADER
assert "#define SAMBA_CONFIG_TRANSACTION_WRITE" in HEADER
assert "test_transaction_journal_write_eintr_is_bounded" in TRANSACTION_TEST
assert "test_transaction_journal_read_eintr_is_bounded" in TRANSACTION_TEST
assert "test_transaction_lock_acquire_eintr_is_bounded" in TRANSACTION_TEST
assert "test_transaction_lock_rejects_nonregular_path_with_einval" in TRANSACTION_TEST
assert "test_transaction_lock_rejects_hard_link_without_chmod" in TRANSACTION_TEST
assert "st.st_nlink!=1" in compact(body("samba_config_transaction_lock_acquire("))
assert compact(body("samba_config_transaction_lock_acquire(")).index("st.st_nlink!=1") < compact(body("samba_config_transaction_lock_acquire(")).index("fchmod(fd,0600)")
assert "st.st_nlink==2" in compact(TRANSACTION_TEST)
assert "test_transaction_journal_rejects_nonregular_state_with_einval" in TRANSACTION_TEST
assert '#define SAMBA_CONFIG_TRANSACTION_LOCK_FILE "/tmp/samba-config.lock"' in HEADER
assert "/var/run/samba-config.lock" not in HEADER
assert "required_lock_file /tmp/samba-config.lock || exit 1" in DEV_INIT
dev_init_normalized = [" ".join(line.split()) for line in DEV_INIT.splitlines()]
tmp_ready = dev_init_normalized.index("required_dir 1777 /tmp || exit 1")
samba_lock_ready = dev_init_normalized.index(
    "required_lock_file /tmp/samba-config.lock || exit 1")
coldplug = dev_init_normalized.index("mdev -s || exit 1")
assert tmp_ready < samba_lock_ready < coldplug
assert "transaction_script_add_eintr" in TRANSACTION_TEST
assert "TRANSACTION_TEST_IO_SHORT" in TRANSACTION_TEST

lock = compact(body("samba_config_transaction_lock_acquire("))
assert "SAMBA_CONFIG_TRANSACTION_FCNTL(fd,F_SETLKW,&lock)" in lock
assert "rc_io_retry_on_eintr(errno,&interruptions)" in lock

for signature, syscall in (
    ("samba_config_transaction_write_state(", "SAMBA_CONFIG_TRANSACTION_WRITE"),
    ("samba_config_transaction_read_state(", "SAMBA_CONFIG_TRANSACTION_READ"),
    ("samba_config_transaction_write_state_with_accounts(", "SAMBA_CONFIG_TRANSACTION_WRITE"),
    ("samba_config_transaction_read_state_with_accounts(", "SAMBA_CONFIG_TRANSACTION_READ"),
):
    journal_io = compact(body(signature))
    assert syscall in journal_io, signature
    assert "rc_io_retry_on_eintr(errno,&interruptions)" in journal_io, signature
    assert "rc_io_retry_progress(&interruptions)" in journal_io, signature

for signature in (
    "samba_config_transaction_read_state(",
    "samba_config_transaction_read_state_with_accounts(",
):
    journal_reader = compact(body(signature))
    assert "SAMBA_CONFIG_TRANSACTION_READ(fd,&extra,1)" in journal_reader
    assert "count<0&&rc_io_retry_on_eintr(errno,&interruptions)" in journal_reader
    assert "count<0?(errno?errno:EIO):EINVAL" in journal_reader



def config_file_body(signature: str) -> str:
    start = CONFIG_FILE_HEADER.index(signature)
    opening = CONFIG_FILE_HEADER.index("{", start)
    depth = 0
    for offset in range(opening, len(CONFIG_FILE_HEADER)):
        char = CONFIG_FILE_HEADER[offset]
        if char == "{":
            depth += 1
        elif char == "}":
            depth -= 1
            if depth == 0:
                return CONFIG_FILE_HEADER[opening + 1 : offset]
    raise AssertionError(f"unterminated Samba config-file function: {signature}")


unlink_helper = compact(config_file_body("samba_config_file_unlink_staged("))
assert "#define SAMBA_CONFIG_FILE_MAX_UNLINK_EINTR_RETRIES 8U" in CONFIG_FILE_HEADER
assert "errno==ENOENT" in unlink_helper
assert "errno!=EINTR" in unlink_helper
assert "interruptions>=SAMBA_CONFIG_FILE_MAX_UNLINK_EINTR_RETRIES" in unlink_helper
assert "++interruptions;" in unlink_helper
open_helper = compact(config_file_body("samba_config_file_open("))
assert "samba_config_file_unlink_staged(staged_path)" in open_helper
discard_helper = compact(config_file_body("samba_config_file_discard("))
assert "static int\nsamba_config_file_discard(FILE **stream, char *staged_path)" in CONFIG_FILE_HEADER
assert "samba_config_file_unlink_staged(staged_path)" in discard_helper
assert "returnresult;" in discard_helper
publish_helper = compact(config_file_body("samba_config_file_publish("))
assert publish_helper.count("samba_config_file_unlink_staged(staged_path)") == 2
assert "samba_config_file_discard(&fp,staged_path)!=0" in "".join(STORAGE_SERVICES.split())
assert "cannot remove incomplete configuration staging file" in STORAGE_SERVICES
assert "samba_file_test_unlink" in CONFIG_FILE_TEST
assert "unlink_call_count==2U" in "".join(CONFIG_FILE_TEST.split())
assert "SAMBA_CONFIG_FILE_MAX_UNLINK_EINTR_RETRIES+1U" in "".join(CONFIG_FILE_TEST.split())
assert "access(staged_copy,F_OK)==0" in "".join(CONFIG_FILE_TEST.split())



# Every production journal deletion uses the shared bounded EINTR-safe helper.
assert "unlink(" not in HEADER
for signature in (
    "samba_config_transaction_write_state(",
    "samba_config_transaction_write_state_with_accounts(",
    "samba_config_transaction_restore_file(",
    "samba_config_transaction_cleanup(",
):
    transaction_fn = compact(body(signature))
    assert "config_file_unlink_staged(" in transaction_fn, signature
    assert "unlink(" not in transaction_fn, signature

sync_directory = compact(body("samba_config_transaction_sync_directory("))
assert "open(directory,flags)" in sync_directory
assert "O_DIRECTORY|O_NOFOLLOW" in sync_directory
assert sync_directory.index("config_file_sync_fd(fd)") < sync_directory.index("close(fd)")
sync_parent = compact(body("samba_config_transaction_sync_parent("))
assert "strrchr(parent,'/')" in sync_parent
assert "samba_config_transaction_sync_directory(parent)" in sync_parent

prepare = compact(body("samba_config_transaction_prepare_parent_directory("))
assert prepare.index("fchmod(fd,0700)") < prepare.index("config_file_sync_fd(fd)")
assert "created&&samba_config_transaction_sync_parent(directory)" in prepare

write_state = compact(body("samba_config_transaction_write_state("))
assert write_state.index("config_file_sync_fd(fd)") < write_state.index("rename(next_path,state_path)")
assert write_state.index("rename(next_path,state_path)") < write_state.index(
    "samba_config_transaction_sync_directory(directory)"
)

begin = compact(body("samba_config_transaction_begin("))
assert begin.index("mkdir(directory,0700)") < begin.index(
    "samba_config_transaction_sync_parent(directory)"
)
assert begin.index("samba_config_transaction_sync_parent(directory)") < begin.index(
    "samba_config_transaction_snapshot(passdb_path"
)
assert begin.index("samba_config_transaction_snapshot(config_path") < begin.index(
    'samba_config_transaction_write_state(directory,passdb_had_original,config_had_original,"PREPARED")'
)

restore = compact(body("samba_config_transaction_restore_file("))
assert restore.index("config_file_unlink_staged(target_path)") < restore.index(
    "samba_config_transaction_sync_parent(target_path)"
)
assert restore.index("config_file_unlink_staged(restore_path)") < restore.index(
    "rename(restore_path,target_path)"
)
assert "unlink(" not in restore
assert "test_transaction_restore_retries_unlink_eintr" in TRANSACTION_TEST
assert "CONFIG_FILE_SYNC_MAX_UNLINK_EINTR_RETRIES+1U" in compact(TRANSACTION_TEST)
assert restore.index("rename(restore_path,target_path)") < restore.rindex(
    "samba_config_transaction_sync_parent(target_path)"
)

commit = compact(body("samba_config_transaction_commit("))
assert commit.index("samba_config_transaction_sync_parent(passdb_path)") < commit.index(
    "samba_config_transaction_sync_parent(config_path)"
)
assert commit.index("samba_config_transaction_sync_parent(config_path)") < commit.index(
    '"COMMITTED"'
)

cleanup = compact(body("samba_config_transaction_cleanup("))
marker_unlink = cleanup.index("config_file_unlink_staged(path)")
assert "unlink(" not in cleanup
marker_sync = cleanup.index("samba_config_transaction_sync_directory(directory)")
snapshot_loop = cleanup.index("for(i=0;snapshots[i]!=NULL;++i)")
rmdir = cleanup.index("rmdir(directory)")
assert marker_unlink < marker_sync < snapshot_loop < rmdir
assert cleanup.rindex("samba_config_transaction_sync_directory(directory)") < rmdir
assert rmdir < cleanup.index("samba_config_transaction_sync_parent(directory)")

passdb_sync = compact(body("samba_config_transaction_sync_file("))
assert "flags=O_RDWR" in passdb_sync
assert "flags|=O_NOFOLLOW" in passdb_sync
assert "open(path,flags)" in passdb_sync
assert "fstat(fd,&st)" in passdb_sync
assert "S_ISREG(st.st_mode)" in passdb_sync
assert "st.st_uid!=geteuid()" in passdb_sync
assert "(st.st_mode&07777)!=0600" in passdb_sync
assert passdb_sync.index("config_file_sync_fd(fd)") < passdb_sync.index("close(fd)")

print("Samba paired-transaction directory durability contract: PASS")

from pathlib import Path

SERVICES = Path("trunk/user/rc/src/services_stor.c").read_text()


def function_body(source: str, signature: str) -> str:
    start = source.index(signature)
    opening = source.index("{", start)
    depth = 0
    for offset in range(opening, len(source)):
        if source[offset] == "{":
            depth += 1
        elif source[offset] == "}":
            depth -= 1
            if depth == 0:
                return source[opening + 1 : offset]
    raise AssertionError(f"unterminated function: {signature}")


run_samba = compact(function_body(SERVICES, "int run_samba(void)"))
state_read = run_samba.index("samba_config_transaction_read_state_with_accounts(")
abort_call = run_samba.index("samba_config_transaction_abort_with_accounts(")
assert state_read < abort_call
assert "state_result==1&&is_committed" in run_samba
assert "elseif(state_result==1)" in run_samba
assert "prior transaction outcome is unavailable" in SERVICES
assert "publication remains committed; recovery journal cleanup completed" in SERVICES
assert "publication rolled back" in SERVICES
assert "paired publication rollback failed" not in SERVICES
transaction_begin = run_samba.index("samba_config_transaction_begin_with_accounts(")
passwd_publish = run_samba.index("recreate_passwd_unix_snapshot_locked(")
credential_failure = run_samba.index("if(credential_failed)")
passdb_sync_call = run_samba.index("samba_config_transaction_sync_file(staged_passdb)")
config_publish = run_samba.index("write_smb_conf_unlocked(router_username,account_list_snapshot,sh_num)!=0")
commit_call = run_samba.index("samba_config_transaction_commit_with_accounts(")
assert transaction_begin < passwd_publish < credential_failure < passdb_sync_call < config_publish < commit_call
assert "transaction_active=1" in run_samba
assert "samba_config_transaction_recover_with_accounts(" in run_samba
assert "stagedpassdbcouldnotbedurablysynchronized" in run_samba


# Credential-bearing temporary files must always use bounded EINTR-safe cleanup.
smbpasswd_stdin = compact(function_body(SERVICES, "samba_run_smbpasswd("))
assert smbpasswd_stdin.count("config_file_unlink_staged(input_path)") == 2
assert "unable to remove private smbpasswd stdin staging file" in SERVICES
passdb_remove = compact(function_body(SERVICES, "samba_remove_private_passdb("))
assert "config_file_unlink_staged(staged_path)" in passdb_remove
passdb_prepare = compact(function_body(SERVICES, "samba_prepare_private_passdb("))
assert "samba_remove_private_passdb(staged_path)" in passdb_prepare
assert "unable to remove private passdb staging file" in SERVICES
assert "samba_remove_private_passdb(staged_passdb)" in SERVICES
assert "unlink(input_path)" not in smbpasswd_stdin
assert "unlink(staged_path)" not in passdb_prepare

print("Samba private credential staging cleanup contract: PASS")
print("Samba committed-versus-rolled-back recovery reporting: PASS")


# V2 journal covers all four mutually dependent account/configuration files.
v2_write = compact(body("samba_config_transaction_write_state_with_accounts("))
v2_read = compact(body("samba_config_transaction_read_state_with_accounts("))
v2_recover = compact(body("samba_config_transaction_recover_with_accounts("))
v2_begin = compact(body("samba_config_transaction_begin_with_accounts("))
v2_commit = compact(body("samba_config_transaction_commit_with_accounts("))
assert '"PADAVAN_SAMBA_CONFIG_TXN_V2' in v2_write
assert "PASSWD=%d" in v2_write and "GROUP=%d" in v2_write
assert '"PADAVAN_SAMBA_CONFIG_TXN_V1' in v2_read
assert '"PADAVAN_SAMBA_CONFIG_TXN_V2' in v2_read
assert '*tracks_accounts=0' in v2_read and '*tracks_accounts=1' in v2_read
assert v2_begin.index('samba_config_transaction_snapshot(passdb_path') < v2_begin.index('samba_config_transaction_snapshot(config_path')
assert v2_begin.index('samba_config_transaction_snapshot(config_path') < v2_begin.index('samba_config_transaction_snapshot(passwd_path')
assert v2_begin.index('samba_config_transaction_snapshot(passwd_path') < v2_begin.index('samba_config_transaction_snapshot(group_path')
assert v2_begin.index('samba_config_transaction_snapshot(group_path') < v2_begin.index('"PREPARED"')
assert v2_recover.index('config_path,config_snapshot') < v2_recover.index('passdb_path,passdb_snapshot')
assert v2_recover.index('passdb_path,passdb_snapshot') < v2_recover.index('group_path,group_snapshot')
assert v2_recover.index('group_path,group_snapshot') < v2_recover.index('passwd_path,passwd_snapshot')
assert 'samba_config_transaction_recover(directory,passdb_path,config_path)' in v2_recover
assert 'samba_config_transaction_sync_regular_file(config_path)' in v2_commit
assert 'samba_config_transaction_sync_regular_file(passwd_path)' in v2_commit
assert 'samba_config_transaction_sync_regular_file(group_path)' in v2_commit
assert v2_commit.index('samba_config_transaction_sync_regular_file(group_path)') < v2_commit.index('"COMMITTED"')
assert 'samba_config_transaction_sync_parent(passwd_path)' in v2_commit
assert 'samba_config_transaction_sync_parent(group_path)' in v2_commit
assert 'samba_config_transaction_cleanup(directory)' in v2_commit

# WINS-only startup publishes smb.conf under the same crash journal and lock order.
def service_body(source: str, signature: str) -> str:
    start = source.index(signature)
    opening = source.index("{", start)
    depth = 0
    for offset in range(opening, len(source)):
        if source[offset] == "{":
            depth += 1
        elif source[offset] == "}":
            depth -= 1
            if depth == 0:
                return source[opening + 1 : offset]
    raise AssertionError(f"unterminated service function: {signature}")


assert '#include "shutils.h"' in SERVICE_EX
assert '#include "bin_sem_asus.h"' in SERVICE_EX
wins = compact(service_body(SERVICE_EX, "start_wins(void)"))
assert wins.index("file_lock(PASSWD_ACCOUNT_TRANSACTION_LOCK_TAG)") < wins.index(
    "samba_config_transaction_lock_acquire("
)
assert wins.index("samba_config_transaction_lock_acquire(") < wins.index(
    "samba_config_transaction_recover("
)
assert wins.index("samba_config_transaction_recover(") < wins.index(
    "samba_config_transaction_begin("
)
assert wins.index("samba_config_transaction_begin(") < wins.index(
    "samba_config_file_open(SAMBA_CONF"
)
assert wins.index("samba_config_file_publish(&fp,staged_path,SAMBA_CONF)") < wins.index(
    "samba_config_transaction_commit("
)
assert "transaction_active=1" in wins
assert "samba_config_transaction_read_state(" in wins
assert "samba_config_transaction_abort(" in wins
assert wins.index("samba_config_transaction_abort(") < wins.index(
    "samba_config_transaction_lock_release(lock_fd)"
)
assert wins.index("samba_config_transaction_lock_release(lock_fd)") < wins.index(
    "file_unlock(account_lock_fd)"
)
assert "test_wins_only_config_recovery_restores_the_published_candidate" in TRANSACTION_TEST
assert "cannot journal WINS configuration publication" in SERVICE_EX
assert "WINS configuration publication rolled back" in SERVICE_EX

# Both service callers must snapshot the operation errno before lock release,
# then merge cleanup status without allowing close() to replace the first error.
cleanup_policy = body("samba_config_transaction_merge_cleanup_status(")
assert "operation_status != 0" in cleanup_policy
assert "operation_errno > 0 ? operation_errno : EIO" in cleanup_policy
assert "cleanup_errno > 0 ? cleanup_errno : EIO" in cleanup_policy
assert "test_cleanup_status_preserves_first_error" in TRANSACTION_TEST

def service_body(source: str, signature: str) -> str:
    start = source.index(signature)
    opening = source.index("{", start)
    depth = 0
    for offset in range(opening, len(source)):
        if source[offset] == "{":
            depth += 1
        elif source[offset] == "}":
            depth -= 1
            if depth == 0:
                return source[opening + 1 : offset]
    raise AssertionError(f"unterminated service function: {signature}")

for source, signature, lock_release in (
    (SERVICE_EX, "start_wins(void)", "samba_config_transaction_lock_release(lock_fd)"),
    (STORAGE_SERVICES, "int run_samba(void)", "samba_config_transaction_lock_release(lock_fd)"),
):
    caller = compact(service_body(source, signature))
    capture = "operation_errno=result!=0?(errno>0?errno:EIO):0;"
    merge = "samba_config_transaction_merge_cleanup_status(result,operation_errno,release_status,release_errno,&final_errno)"

    if signature == "start_wins(void)":
        # WINS still captures its final operation errno once before cleanup.
        assert capture in caller
        assert caller.index(capture) < caller.index(lock_release)
    else:
        # run_samba captures required operation failures at their source; the
        # out: fallback must never replace a previously saved first error.
        fallback = "if(result!=0&&operation_errno==0)operation_errno=errno>0?errno:EIO;"
        nmbd_call = caller.index('if(samba_ensure_daemon("nmbd",&nmbd_snapshot)!=0)')
        nmbd_capture = caller.index(
            "operation_errno=rc_first_service_start_errno(operation_errno,-1,errno);",
            nmbd_call)
        smbd_call = caller.index('if(samba_ensure_daemon("smbd",&smbd_snapshot)!=0)')
        smbd_capture = caller.index(
            "operation_errno=rc_first_service_start_errno(operation_errno,-1,errno);",
            smbd_call)
        fastpath_call = caller.index(
            "fastpath_status=config_smb_fastpath_status(1);", smbd_call)
        fastpath_capture = caller.index(
            "operation_errno=rc_first_service_start_errno(operation_errno,fastpath_status,errno);",
            fastpath_call)
        fallback_pos = caller.index(fallback)
        assert 'errno=0;if(samba_ensure_daemon("nmbd",&nmbd_snapshot)!=0)' in caller
        assert 'errno=0;if(samba_ensure_daemon("smbd",&smbd_snapshot)!=0)' in caller
        assert "errno=0;fastpath_status=config_smb_fastpath_status(1);" in caller
        assert nmbd_call < nmbd_capture < smbd_call < smbd_capture < fastpath_call < fastpath_capture < fallback_pos
        assert fallback in caller
        assert fallback_pos < caller.index(lock_release)

    assert merge in caller
    assert caller.index(lock_release) < caller.index(merge)
    assert "if(result!=0)errno=final_errno;" in caller
    assert caller.index(merge) < caller.index("if(result!=0)errno=final_errno;")

print("Samba first-error preservation across transaction-lock cleanup: PASS")
print("WINS-only Samba configuration crash-recovery and lock-order contract: PASS")



# The standalone smb.conf refresh used by restart_nmbd() must journal its
# rename-before-directory-fsync window just like WINS and full Samba startup.
standalone_config = compact(service_body(STORAGE_SERVICES, "write_smb_conf(void)"))
assert standalone_config.index("samba_config_transaction_lock_acquire(") < standalone_config.index(
    "samba_config_transaction_recover("
)
assert standalone_config.index("samba_config_transaction_recover(") < standalone_config.index(
    "samba_config_transaction_begin("
)
assert standalone_config.index("samba_config_transaction_begin(") < standalone_config.index(
    "write_smb_conf_unlocked(NULL,NULL,0)"
)
assert standalone_config.index("write_smb_conf_unlocked(NULL,NULL,0)") < standalone_config.index(
    "samba_config_transaction_commit("
)
assert standalone_config.index("samba_config_transaction_commit(") < standalone_config.index(
    "samba_config_transaction_abort("
)
assert "transaction_active=1" in standalone_config
assert "samba_config_transaction_read_state(" in standalone_config
assert "samba_config_transaction_merge_cleanup_status(" in standalone_config
assert "test_config_only_commit_sync_failure_rolls_back_published_config" in TRANSACTION_TEST

# Standalone smb.conf generation reads account names/ACLs and must share the
# established account -> Samba lock order used by run_samba() and start_wins().
assert standalone_config.index("file_lock(PASSWD_ACCOUNT_TRANSACTION_LOCK_TAG)") < standalone_config.index(
    "samba_config_transaction_lock_acquire("
)
assert "if(account_lock_fd<0)" in standalone_config
assert standalone_config.count("file_unlock(account_lock_fd)") == 2
assert "saved_errno=errno>0?errno:EIO;" in standalone_config
assert standalone_config.index("saved_errno=errno>0?errno:EIO;") < standalone_config.index(
    "file_unlock(account_lock_fd)"
)
assert standalone_config.index("samba_config_transaction_lock_release(lock_fd)") < standalone_config.rindex(
    "file_unlock(account_lock_fd)"
)
print("Standalone Samba account/journal lock order and reverse release contract: PASS")

print("Standalone Samba configuration refresh rollback and durability contract: PASS")
