#!/usr/bin/env python3
"""Pin SkipDBv2 persisted timer allocation failures to the startup gate."""

from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
MANAGER = ROOT / "trunk/user/skipdbv2/skipdbv2/mgr"
scheduler = (MANAGER / "skipd_scheduler.c").read_text(encoding="utf-8")
internal = (MANAGER / "skipd_internal.h").read_text(encoding="utf-8")
main_source = (MANAGER / "skipd.c").read_text(encoding="utf-8")
search_source = (ROOT / "trunk/user/skipdbv2/skipdbv2/skipdb/SkipDBSearch.c").read_text(encoding="utf-8")
links_source = (ROOT / "trunk/user/skipdbv2/skipdbv2/skipdb/SkipDBRecordLinks.c").read_text(encoding="utf-8")
cmake_source = (ROOT / "trunk/user/skipdbv2/skipdbv2/CMakeLists.txt").read_text(encoding="utf-8")
oom_test_source = (ROOT / "trunk/user/skipdbv2/skipdbv2/tests/skipdb_lazy_record_oom.c").read_text(encoding="utf-8")
prefix_source = (ROOT / "trunk/user/skipdbv2/skipdbv2/skipdb/SkipDBPrefix.c").read_text(encoding="utf-8")
prefix_header = (ROOT / "trunk/user/skipdbv2/skipdbv2/skipdb/SkipDB.h").read_text(encoding="utf-8")
prefix_test_source = (ROOT / "trunk/user/skipdbv2/skipdbv2/tests/skipdb_prefix.c").read_text(encoding="utf-8")
dirty_write_source = (ROOT / "trunk/user/skipdbv2/skipdbv2/skipdb/SkipDBWrite.c").read_text(encoding="utf-8")
dirty_queue_test_source = (ROOT / "trunk/user/skipdbv2/skipdbv2/tests/skipdb_dirty_queue_oom.c").read_text(encoding="utf-8")
skipdb_lifecycle_source = (ROOT / "trunk/user/skipdbv2/skipdbv2/skipdb/SkipDB.c").read_text(encoding="utf-8")
udb_recovery_source = (ROOT / "trunk/user/skipdbv2/skipdbv2/udb/UDBRecovery.c").read_text(encoding="utf-8")
udb_lifecycle_test_source = (ROOT / "trunk/user/skipdbv2/skipdbv2/tests/udb_transaction_lifecycle.c").read_text(encoding="utf-8")
assert "skipdb_lazy_record_oom_test" in cmake_source
assert 'LINK_FLAGS "-Wl,--wrap=calloc"' in cmake_source
assert "fail_next_record_allocation" in oom_test_source
assert "fail_next_cursor_allocation" in oom_test_source
assert "size == sizeof(SkipDBCursor)" in oom_test_source
assert "SkipDB_list_next(db, Datum_FromCString_(\"a\"), cursor)" in oom_test_source
assert "next-record allocation failure did not preserve ENOMEM" in oom_test_source
assert "first/next record allocation failures close the database" in oom_test_source
assert "record_key_is(record, \"alpha\")" in oom_test_source
assert "record = SkipDBCursor_first(cursor);" in oom_test_source

# Datum has no CString/binary discriminator; raw byte-prefix APIs must retain
# every byte, including a trailing NUL, while legacy entry points stay stable.
assert "SkipDB_list_first_bytes" in prefix_header
assert "SkipDB_list_next_bytes" in prefix_header
assert "SkipDB_list_prefix_bytes" in prefix_header
assert "strip_cstring_terminator && prefix.data[prefix_len - 1] == 0" in prefix_source
assert "SkipDB_list_firstWithPolicy_(self, k, pcur, 0)" in prefix_source
assert "SkipDB_list_nextWithPolicy_(self, k, cursor, 0)" in prefix_source
assert "SkipDB_list_prefixWithPolicy_(self, k, ctx, callback, 0)" in prefix_source
assert "binary prefix with trailing NUL cursor boundary mismatch" in prefix_test_source
assert "binary prefix with trailing NUL callback boundary mismatch" in prefix_test_source
assert "add_test(NAME skipdb_prefix_test COMMAND skipdb_prefix_test)" in cmake_source

# A failed dirtyRecords growth closes UDB; public write APIs must report failure.
assert "if (!SkipDB_isOpen(self))" in dirty_write_source
assert "skipdb_dirty_queue_oom_test" in cmake_source
assert '"-Wl,--wrap=io_freerealloc"' in cmake_source
for failure_message in (
    "insert reported success or kept the database open after dirty queue OOM",
    "update reported success or kept the database open after dirty queue OOM",
    "replace reported success or kept the database open after dirty queue OOM",
):
    assert failure_message in dirty_queue_test_source

open_start = skipdb_lifecycle_source.index("SKIPDB_API int SkipDB_open(SkipDB *self)")
root_read_pos = skipdb_lifecycle_source.index("SkipDB_readRootRecord(self);", open_start)
open_failed_pos = skipdb_lifecycle_source.index("if (!SkipDB_isOpen(self))", root_read_pos)
header_check_pos = skipdb_lifecycle_source.index("if (NULL == self->header)", root_read_pos)
assert root_read_pos < open_failed_pos < header_check_pos
assert "root open reported success or stayed open after dirty queue OOM" in dirty_queue_test_source

# UDB's two-file commit marker requires journals and full-sync barriers on both streams before open.
journal_gate_start = udb_recovery_source.index("static int UDB_transactionPersistenceEnabled_(UDB *self)")
journal_gate_end = udb_recovery_source.index("int UDB_streamsOpen_(UDB *self)", journal_gate_start)
journal_gate = udb_recovery_source[journal_gate_start:journal_gate_end]
assert "self->index->file->journalingOn" in journal_gate
assert "self->records->file->journalingOn" in journal_gate
assert "self->index->file->fullSync" in journal_gate
assert "self->records->file->fullSync" in journal_gate
open_start = udb_recovery_source.index("void UDB_open(UDB *self)")
early_gate = udb_recovery_source.index("if (!UDB_transactionPersistenceEnabled_(self))", open_start)
marker_open = udb_recovery_source.index("UDBCommitMarker_open", open_start)
assert early_gate < marker_open
assert "coordinated transactions require journaling and full sync on both files" in udb_recovery_source
assert "rejects_non_journaled_stream(db, UDBIndex_jfile(db->index)" in udb_lifecycle_test_source
assert "rejects_non_journaled_stream(db, UDBRecords_jfile(db->records)" in udb_lifecycle_test_source
assert "opened files before rejecting it" in udb_lifecycle_test_source
assert "rejects_non_full_sync_stream(db, UDBIndex_jfile(db->index)" in udb_lifecycle_test_source
assert "rejects_non_full_sync_stream(db, UDBRecords_jfile(db->records)" in udb_lifecycle_test_source
assert "rejects_full_sync_disable_during_commit(db," in udb_lifecycle_test_source
assert "file->fullSync = 0;" in udb_lifecycle_test_source
assert "after reopen" in udb_lifecycle_test_source
assert "SkipDB_isOpen(db)" in oom_test_source

record_alloc_start = search_source.index("record = SkipDBRecord_newWithDB_(self);")
record_alloc_end = search_source.index("BStream_setData_length_(self->stream", record_alloc_start)
record_alloc_failure = search_source[record_alloc_start:record_alloc_end]
assert "if (NULL == record)" in record_alloc_failure
assert "UDB_close(self->udb);" in record_alloc_failure, (
    "lazy record allocation failure can be mistaken for normal prefix-scan EOF"
)
assert "errno = ENOMEM;" in record_alloc_failure
forward_pid_failure = links_source[links_source.index("r = SkipDB_recordAtPid_(db, p->pid);"):links_source.index("if (!SkipDBRecord_cachedReferenceIsValid_(self, p, r))", links_source.index("r = SkipDB_recordAtPid_(db, p->pid);"))]
assert "if (SkipDB_isOpen(db))" in forward_pid_failure
assert "UDB_close(SkipDB_udb(db));" in forward_pid_failure
assert forward_pid_failure.index("if (SkipDB_isOpen(db))") < forward_pid_failure.index("UDB_close(SkipDB_udb(db));")

for declaration in (
    "int server_init_delay(EV_P_ skipd_server *server);",
    "int server_init_time(EV_P_ skipd_server *server);",
):
    assert declaration in internal, f"missing status-bearing declaration: {declaration}"

delay_start = scheduler.index("int server_init_delay(")
time_start = scheduler.index("int server_init_time(")
sync_start = scheduler.index("void server_sync(")
restore_functions = (
    ("delay", scheduler[delay_start:time_start],
     "malloc(sizeof(delay_cmd))", "if(NULL == delay_obj)"),
    ("time", scheduler[time_start:sync_start],
     "calloc(1, sizeof(time_cmd))", "if (NULL == time_obj)"),
)
for name, body, allocation, null_check in restore_functions:
    cursor_start = body.index("record = SkipDB_list_first(server->db, skey, &cursor);")
    errno_reset = body.rfind("errno = 0;", 0, cursor_start)
    cursor_failure = body.index("if (NULL == cursor)", cursor_start)
    cursor_status = body.index("restore_errno = errno != 0 ? errno :", cursor_failure)
    closed_db = body.index("else if (NULL == record && !SkipDB_isOpen(server->db))", cursor_failure)
    closed_errno = body.index("restore_errno = errno != 0 ? errno : EIO;", closed_db)
    loop_start = body.index("while (restore_status == 0 && NULL != record)", closed_db)
    allocation_pos = body.index(allocation, loop_start)
    null_pos = body.index(null_check, allocation_pos)
    failure_pos = body.index("restore_status = -1;", null_pos)
    alloc_errno = body.index("restore_errno = ENOMEM;", failure_pos)
    break_pos = body.index("break;", alloc_errno)
    release_pos = body.index("SkipDBCursor_release(cursor)", break_pos)
    errno_pos = body.index("errno = restore_errno;", release_pos)
    return_pos = body.index("return restore_status;", errno_pos)
    assert 0 <= cursor_start - errno_reset < 40
    assert errno_reset < cursor_start < cursor_failure < cursor_status < closed_db < closed_errno < loop_start
    assert allocation_pos < null_pos < failure_pos < alloc_errno < break_pos < release_pos < errno_pos < return_pos
    lines = body.splitlines()
    for line_number, line in enumerate(lines):
        if "record = SkipDB_list_next(server->db, skey, cursor);" in line:
            assert line_number > 0 and lines[line_number - 1].strip() == "errno = 0;"
    end_failure = body.index("if (restore_status == 0 && !SkipDB_isOpen(server->db))")
    end_errno = body.index("restore_errno = errno != 0 ? errno : EIO;", end_failure)
    cursor_release = body.index("SkipDBCursor_release(cursor)", end_errno)
    assert end_failure < end_errno < cursor_release
    assert "int restore_status = 0;" in body
    assert "int restore_errno = 0;" in body

main = main_source[main_source.index("int main("):]
startup_order = [
    main.index("if (server_init(server, max_queue) != 0)"),
    main.index("restore_status = server_init_delay(EV_A_ server);"),
    main.index("if (restore_status == 0)"),
    main.index("restore_status = server_init_time(EV_A_ server);"),
    main.index("if (restore_status == 0 && !SkipDB_isOpen(server->db))"),
    main.index("if (restore_status != 0)"),
    main.index("ev_io_init(&server->io"),
    main.index("skipd_daemonize(server->pid_path)"),
]
assert startup_order == sorted(startup_order)

failure_cleanup = main[
    main.index("if (restore_status != 0)"):
    main.index("ev_io_init(&server->io")
]
for cleanup in (
    "close(server->fd);",
    "SkipDB_close(server->db);",
    "unix_socket_release_instance_lock();",
    "skipd_script_cleanup();",
    "return EXIT_FAILURE;",
):
    assert cleanup in failure_cleanup, f"missing startup failure cleanup: {cleanup}"

print("SkipDBv2 persisted schedule OOM failures block daemon readiness: PASS")
