#include "UDB.h"
#include "UDBRecordInternal.h"

#include <errno.h>
#include <sys/types.h>

#ifdef UDB_RECORD_WRITE_TEST_WRAP
static FILE *udb_record_failure_stream;
static unsigned int udb_record_fail_fwrite_call;
static int udb_record_failure_fd = -1;
static unsigned int udb_record_fail_ftruncate_call;

size_t __real_fwrite(const void *ptr, size_t size, size_t count, FILE *stream);
int __real_ftruncate(int fd, off_t length);

size_t __wrap_fwrite(const void *ptr, size_t size, size_t count, FILE *stream)
{
    if (stream == udb_record_failure_stream &&
        udb_record_fail_fwrite_call > 0 &&
        --udb_record_fail_fwrite_call == 0) {
        errno = EIO;
        return 0;
    }
    return __real_fwrite(ptr, size, count, stream);
}

int __wrap_ftruncate(int fd, off_t length)
{
    if (fd == udb_record_failure_fd &&
        udb_record_fail_ftruncate_call > 0 &&
        --udb_record_fail_ftruncate_call == 0) {
        errno = EIO;
        return -1;
    }
    return __real_ftruncate(fd, length);
}
#endif


#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <limits.h>


static int test_uncommitted_pid_lookup_preserves_database(void)
{
    UDB *db = UDB_new();
    unsigned char payload[] = {0x91, 0x82, 0x73};
    Datum input = {sizeof(payload), payload};
    Datum pending, committed;
    PID_TYPE pid;
    char path[128];
    int path_len, passed = 0;

    if (NULL == db)
        return 0;
    path_len = snprintf(path, sizeof(path), "udb_pending_pid_read_%ld",
        (long)getpid());
    if (path_len < 0 || (size_t)path_len >= sizeof(path))
        goto done;
    UDB_setPath_(db, path);
    UDB_delete(db);
    UDB_open(db);
    if (!UDB_isOpen(db))
        goto done;

    UDB_beginTransaction(db);
    pid = UDB_put_(db, input);
    if (!UDB_isOpen(db) || pid == 0)
        goto done;

    /* The new index mapping exists only in the journal before commit. */
    pending = UDB_at_(db, pid);
    if (pending.size != 0 || pending.data != NULL || !UDB_isOpen(db) ||
        db->index->file->file == NULL || db->index->file->log == NULL) {
        fprintf(stderr, "uncommitted PID lookup closed the active database\\n");
        goto done;
    }

    UDB_commitTransaction(db);
    if (!UDB_isOpen(db))
        goto done;
    committed = UDB_at_(db, pid);
    if (!UDB_isOpen(db) || committed.data == NULL ||
        committed.size != sizeof(payload) ||
        memcmp(committed.data, payload, sizeof(payload)) != 0) {
        fprintf(stderr, "committed PID mapping was not readable after pending EOF\\n");
        goto done;
    }
    passed = 1;

done:
    UDB_delete(db);
    UDB_free(db);
    return passed;
}

static int test_index_read_eof_closes_database(void)
{
    UDB *db = UDB_new();
    unsigned char payload[] = {0x12, 0x34, 0x56};
    Datum input = {sizeof(payload), payload};
    Datum restored;
    PID_TYPE pid;
    size_t offset;
    FILE *index_file;
    char path[128];
    int path_len, passed = 0;

    if (NULL == db)
        return 0;
    path_len = snprintf(path, sizeof(path), "udb_index_eof_read_%ld",
        (long)getpid());
    if (path_len < 0 || (size_t)path_len >= sizeof(path))
        goto done;
    UDB_setPath_(db, path);
    UDB_delete(db);
    UDB_open(db);
    if (!UDB_isOpen(db))
        goto done;

    UDB_beginTransaction(db);
    pid = UDB_put_(db, input);
    if (!UDB_isOpen(db) || pid == 0)
        goto done;
    UDB_commitTransaction(db);
    if (!UDB_isOpen(db) ||
        (size_t)pid > (size_t)-1 / sizeof(UDBIndexEntry))
        goto done;

    /* Simulate external truncation after open, leaving cached maxPos stale. */
    offset = (size_t)pid * sizeof(UDBIndexEntry);
    index_file = db->index->file->file;
    if (NULL == index_file || fflush(index_file) != 0 ||
        ftruncate(fileno(index_file), (off_t)offset) != 0) {
        if (index_file)
            clearerr(index_file);
        goto done;
    }
    clearerr(index_file);

    restored = UDB_at_(db, pid);
    if (restored.size != 0 || restored.data != NULL || UDB_isOpen(db) ||
        db->index->file->file != NULL || db->index->file->log != NULL) {
        fprintf(stderr, "UDB index EOF was mistaken for a missing PID\\n");
        goto done;
    }
    passed = 1;

done:
    UDB_delete(db);
    UDB_free(db);
    return passed;
}


static int test_remove_rejects_header_shaped_payload(void)
{
    UDB *db = UDB_new();
    unsigned char payload[sizeof(UDBRecordHeader) + 8];
    UDBRecordHeader embedded_header;
    Datum input = {sizeof(payload), payload};
    Datum restored;
    Datum forged_datum;
    UDBRecord *record;
    UDBRecord forged = {0};
    PID_TYPE pid;
    char path[128];
    int path_len, passed = 0;

    if (NULL == db)
        return 0;
    memset(payload, 0xa5, sizeof(payload));
    memset(&embedded_header, 0, sizeof(embedded_header));
    embedded_header.tag = RECORD_TAG_NORMAL;
    embedded_header.pid = 77;
    embedded_header.size = 2;
    memcpy(payload + 1, &embedded_header, sizeof(embedded_header));

    path_len = snprintf(path, sizeof(path), "udb_remove_payload_header_%ld",
        (long)getpid());
    if (path_len < 0 || (size_t)path_len >= sizeof(path))
        goto done;
    UDB_setPath_(db, path);
    UDB_delete(db);
    UDB_open(db);
    if (!UDB_isOpen(db))
        goto done;

    UDB_beginTransaction(db);
    pid = UDB_put_(db, input);
    if (!UDB_isOpen(db) || pid == 0)
        goto done;
    UDB_commitTransaction(db);
    if (!UDB_isOpen(db))
        goto done;

    record = UDBRecords_firstRecord(db->records);
    if (NULL == record || UDBRecord_pid(record) != pid || !UDB_isOpen(db))
        goto done;
    if (!UDBRecord_readHeader(record) || UDBRecord_pid(record) != pid ||
        UDBRecord_size(record) != sizeof(payload)) {
        fprintf(stderr, "UDBRecord_readHeader rejected a genuine record boundary\n");
        goto done;
    }
    forged.file = db->records->file;
    forged.pos = UDBRecord_pos(record) + sizeof(UDBRecordHeader) + 1;

    /*
     * The payload bytes deliberately resemble a valid row header, but the
     * public reader must reject them because the offset is not a row boundary.
     */
    {
        long old_file_pos = db->records->file->pos;
        long old_file_max = db->records->file->maxPos;

        if (UDBRecord_readHeader(&forged) ||
            !UDBRecord_isEmpty(&forged) ||
            UDBRecord_pid(&forged) != 0 ||
            UDBRecord_size(&forged) != 0 ||
            db->records->file->pos != old_file_pos ||
            db->records->file->maxPos != old_file_max ||
            !UDB_isOpen(db)) {
            fprintf(stderr, "UDBRecord_readHeader accepted a payload-interior offset\n");
            goto done;
        }
    }

    /* A syntactically valid header inside payload bytes is not a row. */
    forged_datum = UDBRecord_readDatum(&forged);
    if (forged_datum.size != 0 || forged_datum.data != NULL ||
        db->records->file->file == NULL || db->records->file->log == NULL ||
        !UDB_isOpen(db)) {
        fprintf(stderr, "UDBRecord_readDatum returned payload from a forged interior header\\n");
        goto done;
    }
    if (UDBRecords_recordAtPos_(db->records, forged.pos) != NULL ||
        !UDB_isOpen(db)) {
        fprintf(stderr, "UDBRecords_recordAtPos_ accepted a payload-interior offset\n");
        goto done;
    }
    if (UDBRecords_recordAtPos_(db->records, UDBRecord_pos(record)) == NULL ||
        UDBRecord_pid(db->records->record) != pid || !UDB_isOpen(db)) {
        fprintf(stderr, "UDBRecords_recordAtPos_ rejected a real record boundary\n");
        goto done;
    }
    if (UDBRecords_recordAfter_(db->records, &forged) != NULL ||
        !UDB_isOpen(db)) {
        fprintf(stderr, "UDBRecords_recordAfter_ accepted a payload-interior offset\n");
        goto done;
    }
    /*
     * A real boundary does not make the caller's cached header trustworthy.
     * A forged zero size must not make the payload start look like a next row.
     */
    forged.pos = UDBRecord_pos(record);
    forged.header.size = 0;
    if (UDBRecords_recordAfter_(db->records, &forged) != NULL ||
        !UDB_isOpen(db)) {
        fprintf(stderr, "UDBRecords_recordAfter_ trusted a forged cached header size\n");
        goto done;
    }

    /* Keep subsequent removal checks on the original payload-interior offset. */
    forged.pos = UDBRecord_pos(record) + sizeof(UDBRecordHeader) + 1;

    UDB_beginTransaction(db);
    if (!db->withinTransaction) {
        fprintf(stderr, "unable to begin payload-header rejection transaction\n");
        goto done;
    }
    if (UDBRecords_firstEmptyRecordPos_(db->records, UDBRecord_pos(record)) ||
        JFile_logSize(db->records->file) != 0) {
        fprintf(stderr, "UDB free-list pointer accepted a live record offset\n");
        goto done;
    }
    if (UDBRecords_firstEmptyRecordPos_(db->records, forged.pos) ||
        JFile_logSize(db->records->file) != 0) {
        fprintf(stderr, "UDB free-list pointer accepted a payload-interior offset\n");
        goto done;
    }
    forged.header.tag = RECORD_TAG_EMPTY;
    if (UDBRecord_saveHeader(&forged) ||
        JFile_logSize(db->records->file) != 0) {
        fprintf(stderr, "UDB header save accepted a payload-interior offset\n");
        goto done;
    }
    /*
     * Public readHeader rejected this payload-interior offset above. Restore
     * the hostile cached header to verify removal independently validates the
     * physical record chain instead of trusting caller-supplied metadata.
     */
    forged.header = embedded_header;
    if (UDBRecord_remove(&forged) ||
        UDBRecords_removeRecord_(db->records, &forged) ||
        JFile_logSize(db->records->file) != 0) {
        fprintf(stderr, "UDB removal accepted a header-shaped payload offset\\n");
        goto done;
    }
    UDB_commitTransaction(db);
    if (!UDB_isOpen(db))
        goto done;

    restored = UDB_at_(db, pid);
    if (!UDB_isOpen(db) || restored.size != sizeof(payload) ||
        NULL == restored.data ||
        memcmp(restored.data, payload, sizeof(payload)) != 0) {
        fprintf(stderr, "rejecting a payload offset changed the owning row\n");
        goto done;
    }
    passed = 1;

done:
    UDB_delete(db);
    UDB_free(db);
    return passed;
}

static int test_open_rejects_pid_index_payload_pointer(void)
{
    UDB *db = UDB_new();
    unsigned char payload[sizeof(UDBRecordHeader) + 8];
    UDBRecordHeader fake_header;
    Datum input = {sizeof(payload), payload};
    UDBRecord *record;
    UDBIndexEntry forged_entry;
    PID_TYPE pid, fake_pos;
    long path_len, index_offset;
    FILE *data_file, *index_file;
    char path[128];
    int passed = 0;

    if (NULL == db)
        return 0;
    memset(payload, 0x5a, sizeof(payload));
    memset(&fake_header, 0, sizeof(fake_header));

    path_len = snprintf(path, sizeof(path), "udb_index_payload_pointer_%ld",
        (long)getpid());
    if (path_len < 0 || (size_t)path_len >= sizeof(path))
        goto done;
    UDB_setPath_(db, path);
    UDB_delete(db);
    UDB_open(db);
    if (!UDB_isOpen(db))
        goto done;

    UDB_beginTransaction(db);
    pid = UDB_put_(db, input);
    if (!UDB_isOpen(db) || pid == 0)
        goto done;
    UDB_commitTransaction(db);
    if (!UDB_isOpen(db))
        goto done;

    record = UDBRecords_firstRecord(db->records);
    if (NULL == record || UDBRecord_pid(record) != pid || !UDB_isOpen(db))
        goto done;
    fake_pos = UDBRecord_pos(record) + sizeof(UDBRecordHeader) + 1;
    fake_header.tag = RECORD_TAG_NORMAL;
    fake_header.pid = pid;
    fake_header.size = 0;

    /* Place a valid-looking row header inside the real row's payload bytes. */
    data_file = db->records->file->file;
    if (NULL == data_file || fflush(data_file) != 0 ||
        fseek(data_file, (long)(UDBRecord_pos(record) +
            sizeof(UDBRecordHeader) + 1), SEEK_SET) != 0 ||
        fwrite(&fake_header, sizeof(fake_header), 1, data_file) != 1 ||
        fflush(data_file) != 0) {
        if (data_file)
            clearerr(data_file);
        goto done;
    }

    if (pid > (PID_TYPE)LONG_MAX / sizeof(UDBIndexEntry))
        goto done;
    index_offset = (long)(pid * sizeof(UDBIndexEntry));
    forged_entry.pos = fake_pos;
    index_file = db->index->file->file;
    if (NULL == index_file || fflush(index_file) != 0 ||
        fseek(index_file, index_offset, SEEK_SET) != 0 ||
        fwrite(&forged_entry, sizeof(forged_entry), 1, index_file) != 1 ||
        fflush(index_file) != 0) {
        if (index_file)
            clearerr(index_file);
        goto done;
    }

    UDB_close(db);
    UDB_open(db);
    if (UDB_isOpen(db)) {
        fprintf(stderr, "UDB opened with a PID mapping into a payload-interior header\\n");
        goto done;
    }
    passed = 1;

done:
    UDB_delete(db);
    UDB_free(db);
    return passed;
}



static int test_move_short_read_closes_pair(void)
{
    UDB *db = UDB_new();
    unsigned char hole_payload[96];
    unsigned char live_payload[] = {0x21, 0x43, 0x65, 0x87};
    Datum hole_value = {sizeof(hole_payload), hole_payload};
    Datum live_value = {sizeof(live_payload), live_payload};
    PID_TYPE hole_pid = 0, live_pid = 0, hole_pos = 0, source_pos = 0;
    UDBRecord *record, *hole, *source;
    JFile *file;
    FILE *data_file;
    off_t truncated_size;
    char path[160];
    int path_len, passed = 0, move_result;

    if (db == NULL)
        return 0;
    memset(hole_payload, 0xa5, sizeof(hole_payload));
    path_len = snprintf(path, sizeof(path), "udb_move_short_read_%ld",
        (long)getpid());
    if (path_len < 0 || (size_t)path_len >= sizeof(path))
        goto done;
    UDB_setPath_(db, path);
    UDB_delete(db);
    UDB_open(db);
    if (!UDB_isOpen(db))
        goto done;

    UDB_beginTransaction(db);
    hole_pid = UDB_put_(db, hole_value);
    live_pid = UDB_put_(db, live_value);
    if (!UDB_isOpen(db) || hole_pid == 0 || live_pid == 0)
        goto done;
    UDB_commitTransaction(db);
    if (!UDB_isOpen(db))
        goto done;

    record = UDBRecords_firstRecord(db->records);
    if (record == NULL || UDBRecord_pid(record) != hole_pid)
        goto done;
    hole_pos = UDBRecord_pos(record);
    record = UDBRecords_nextRecord(db->records);
    if (record == NULL || UDBRecord_pid(record) != live_pid)
        goto done;
    source_pos = UDBRecord_pos(record);

    UDB_beginTransaction(db);
    UDB_removeAt_(db, hole_pid);
    UDB_commitTransaction(db);
    if (!UDB_isOpen(db))
        goto done;

    hole = UDBRecords_firstEmptyRecord(db->records);
    source = hole ? UDBRecords_recordAfter_(db->records, hole) : NULL;
    if (hole == NULL || source == NULL ||
        UDBRecord_pos(hole) != hole_pos ||
        UDBRecord_pos(source) != source_pos ||
        !UDBRecord_isEmpty(hole) || UDBRecord_isEmpty(source) ||
        UDBRecord_pid(source) != live_pid)
        goto done;

    UDB_beginTransaction(db);
    if (!db->withinTransaction ||
        !UDBRecords_firstEmptyRecordPos_(db->records, hole_pos) ||
        JFile_logSize(db->records->file) == 0)
        goto done;

    /*
     * Keep the source header readable but truncate its payload after one byte.
     * JFile retains the old maxPos, so the move must detect the short read.
     */
    file = db->records->file;
    data_file = file->file;
    truncated_size = (off_t)source_pos +
        (off_t)sizeof(UDBRecordHeader) + 1;
    if (data_file == NULL || fflush(data_file) != 0 ||
        ftruncate(fileno(data_file), truncated_size) != 0) {
        if (data_file)
            clearerr(data_file);
        goto done;
    }
    clearerr(data_file);

    errno = 0;
    move_result = UDBRecord_moveToPos_(source, hole_pos);
    if (move_result != 0 || file->file != NULL || file->log != NULL) {
        fprintf(stderr, "short record payload read left the data/journal pair open\\n");
        goto done;
    }
    if (UDB_isOpen(db)) {
        fprintf(stderr, "UDB remained open after a short compaction source read\\n");
        goto done;
    }
    passed = 1;

done:
    UDB_delete(db);
    UDB_free(db);
    return passed;
}


#ifdef UDB_RECORD_WRITE_TEST_WRAP
static int test_move_write_failure_clears_source_cache(void)
{
    UDB *db = UDB_new();
    unsigned char hole_payload[96];
    unsigned char live_payload[] = {0x21, 0x43, 0x65, 0x87, 0xa9};
    Datum hole_value, live_value, loaded;
    UDBRecord *record, *hole, *source;
    JFile *file;
    PID_TYPE hole_pid = 0, live_pid = 0, hole_pos = 0, source_pos = 0;
    char path[160];
    int path_len, passed = 0, move_result, move_errno;
    size_t log_before;

    if (db == NULL)
        return 0;
    memset(hole_payload, 0xa5, sizeof(hole_payload));
    hole_value.size = sizeof(hole_payload);
    hole_value.data = hole_payload;
    live_value.size = sizeof(live_payload);
    live_value.data = live_payload;
    path_len = snprintf(path, sizeof(path), "udb_move_write_failure_%ld",
        (long)getpid());
    if (path_len < 0 || (size_t)path_len >= sizeof(path))
        goto done;
    UDB_setPath_(db, path);
    UDB_delete(db);
    UDB_open(db);
    if (!UDB_isOpen(db))
        goto done;

    UDB_beginTransaction(db);
    hole_pid = UDB_put_(db, hole_value);
    live_pid = UDB_put_(db, live_value);
    if (!UDB_isOpen(db) || hole_pid == 0 || live_pid == 0)
        goto done;
    UDB_commitTransaction(db);
    if (!UDB_isOpen(db))
        goto done;

    record = UDBRecords_firstRecord(db->records);
    if (record == NULL || UDBRecord_pid(record) != hole_pid)
        goto done;
    hole_pos = UDBRecord_pos(record);
    record = UDBRecords_nextRecord(db->records);
    if (record == NULL || UDBRecord_pid(record) != live_pid)
        goto done;
    source_pos = UDBRecord_pos(record);

    UDB_beginTransaction(db);
    UDB_removeAt_(db, hole_pid);
    UDB_commitTransaction(db);
    if (!UDB_isOpen(db))
        goto done;

    hole = UDBRecords_firstEmptyRecord(db->records);
    source = hole ? UDBRecords_recordAfter_(db->records, hole) : NULL;
    if (hole == NULL || source == NULL ||
        UDBRecord_pos(hole) != hole_pos ||
        UDBRecord_pos(source) != source_pos ||
        !UDBRecord_isEmpty(hole) || UDBRecord_isEmpty(source) ||
        UDBRecord_pid(source) != live_pid)
        goto done;

    loaded = UDBRecord_readDatum(source);
    if (loaded.data == NULL || loaded.size != sizeof(live_payload) ||
        memcmp(loaded.data, live_payload, sizeof(live_payload)) != 0 ||
        source->data == NULL ||
        UArray_size(source->data) != sizeof(live_payload))
        goto done;

    /* Prepare a real transaction so the move reaches its destination write. */
    UDB_beginTransaction(db);
    file = db->records->file;
    if (!db->withinTransaction || file == NULL ||
        !UDBRecords_firstEmptyRecordPos_(db->records, hole_pos) ||
        JFile_logSize(file) == 0 || file->log == NULL)
        goto done;
    log_before = JFile_logSize(file);

    /* Fail the first journal fwrite; JFile's local rollback should succeed. */
    udb_record_failure_stream = file->log;
    udb_record_fail_fwrite_call = 1;
    errno = 0;
    move_result = UDBRecord_moveToPos_(source, hole_pos);
    move_errno = errno;
    udb_record_failure_stream = NULL;
    udb_record_fail_fwrite_call = 0;

    if (move_result != 0 || move_errno != EIO ||
        JFile_logSize(file) != log_before || !UDB_isOpen(db) ||
        file->file == NULL || file->log == NULL) {
        fprintf(stderr, "failed record move did not roll back its journal write\n");
        goto done;
    }
    if (source->header.tag != RECORD_TAG_NORMAL ||
        UDBRecord_pid(source) != live_pid ||
        source->data == NULL || UArray_size(source->data) != 0) {
        fprintf(stderr, "failed record move exposed its scratch record image as cached payload\n");
        goto done;
    }

    /* Discard the uncommitted metadata journal and verify committed bytes. */
    UDB_close(db);
    UDB_open(db);
    if (!UDB_isOpen(db))
        goto done;
    loaded = UDB_at_(db, live_pid);
    if (!UDB_isOpen(db) || loaded.data == NULL ||
        loaded.size != sizeof(live_payload) ||
        memcmp(loaded.data, live_payload, sizeof(live_payload)) != 0) {
        fprintf(stderr, "failed record move changed the committed source row\n");
        goto done;
    }
    loaded = UDB_at_(db, hole_pid);
    if (!UDB_isOpen(db) || loaded.data != NULL || loaded.size != 0 ||
        UDBRecords_firstEmptyRecordPos(db->records) != hole_pos) {
        fprintf(stderr, "failed record move changed the committed destination hole\n");
        goto done;
    }

    passed = 1;

done:
    udb_record_failure_stream = NULL;
    udb_record_fail_fwrite_call = 0;
    UDB_delete(db);
    UDB_free(db);
    return passed;
}
#endif


#ifdef UDB_RECORD_WRITE_TEST_WRAP
static int test_failed_append_invalidates_reused_record_cache(void)
{
    UDB *db = UDB_new();
    unsigned char old_payload[] = {0x18, 0x29, 0x3a, 0x4b};
    unsigned char new_payload[] = {0x5c, 0x6d, 0x7e, 0x8f, 0x90};
    Datum old_value, new_value, loaded;
    UDBRecord *record;
    JFile *file;
    PID_TYPE old_pid = 0, failed_pid;
    char path[160];
    int path_len, passed = 0, save_result, injected, save_errno;
    size_t log_before;

    if (db == NULL)
        return 0;
    old_value.size = sizeof(old_payload);
    old_value.data = old_payload;
    new_value.size = sizeof(new_payload);
    new_value.data = new_payload;
    path_len = snprintf(path, sizeof(path), "udb_failed_append_cache_%ld",
        (long)getpid());
    if (path_len < 0 || (size_t)path_len >= sizeof(path))
        goto done;
    UDB_setPath_(db, path);
    UDB_delete(db);
    UDB_open(db);
    if (!UDB_isOpen(db))
        goto done;

    UDB_beginTransaction(db);
    old_pid = UDB_put_(db, old_value);
    if (!UDB_isOpen(db) || old_pid == 0)
        goto done;
    UDB_commitTransaction(db);
    if (!UDB_isOpen(db))
        goto done;

    record = UDBRecords_firstRecord(db->records);
    if (record == NULL || UDBRecord_pid(record) != old_pid)
        goto done;
    loaded = UDBRecord_readDatum(record);
    if (loaded.data == NULL || loaded.size != sizeof(old_payload) ||
        memcmp(loaded.data, old_payload, sizeof(old_payload)) != 0 ||
        record->data == NULL || UArray_size(record->data) != sizeof(old_payload))
        goto done;

    UDB_beginTransaction(db);
    file = db->records->file;
    if (!db->withinTransaction || file == NULL || file->log == NULL ||
        UDBRecords_newRecord(db->records) != record ||
        UDBRecord_pos(record) != (PID_TYPE)file->maxPos)
        goto done;
    failed_pid = old_pid + 1;
    if (failed_pid == 0)
        goto done;
    UDBRecord_pid_(record, failed_pid);
    log_before = JFile_logSize(file);

    /*
     * The header journal record uses three fwrite calls. Fail the first
     * fwrite of the following payload record, then allow both rollbacks.
     */
    udb_record_failure_stream = file->log;
    udb_record_fail_fwrite_call = 4;
    errno = 0;
    save_result = UDBRecord_saveWithDatum_(record, new_value);
    injected = udb_record_fail_fwrite_call == 0;
    save_errno = errno;
    udb_record_failure_stream = NULL;
    udb_record_fail_fwrite_call = 0;

    if (save_result != 0 || !injected || save_errno != EIO ||
        JFile_logSize(file) != log_before || !UDB_isOpen(db) ||
        file->file == NULL || file->log == NULL) {
        fprintf(stderr, "failed append did not roll back the prepared record journal\n");
        goto done;
    }
    if (record->data == NULL || UArray_size(record->data) != 0) {
        fprintf(stderr, "failed append retained the previous row's payload cache\n");
        goto done;
    }

    UDB_close(db);
    UDB_open(db);
    if (!UDB_isOpen(db))
        goto done;
    loaded = UDB_at_(db, old_pid);
    if (!UDB_isOpen(db) || loaded.data == NULL ||
        loaded.size != sizeof(old_payload) ||
        memcmp(loaded.data, old_payload, sizeof(old_payload)) != 0) {
        fprintf(stderr, "failed append changed the previously committed row\n");
        goto done;
    }

    passed = 1;

done:
    udb_record_failure_stream = NULL;
    udb_record_fail_fwrite_call = 0;
    UDB_delete(db);
    UDB_free(db);
    return passed;
}
#endif

static int test_move_rejects_unrepresentable_residual_hole(void)
{
    UDB *db = UDB_new();
    unsigned char hole_payload[] = {0x10, 0x20, 0x30, 0x40, 0x50};
    unsigned char row_payload[] = {0x61, 0x72, 0x83, 0x94};
    Datum hole_value = {sizeof(hole_payload), hole_payload};
    Datum row_value = {sizeof(row_payload), row_payload};
    PID_TYPE hole_pid = 0, row_pid = 0, hole_pos = 0, row_pos = 0;
    UDBRecord *record;
    UDBRecord *hole;
    UDBRecord *source;
    Datum restored;
    char path[128];
    int path_len, passed = 0;

    if (NULL == db)
        return 0;
    path_len = snprintf(path, sizeof(path), "udb_move_tiny_residual_%ld",
        (long)getpid());
    if (path_len < 0 || (size_t)path_len >= sizeof(path))
        goto done;
    UDB_setPath_(db, path);
    UDB_delete(db);
    UDB_open(db);
    if (!UDB_isOpen(db))
        goto done;

    UDB_beginTransaction(db);
    hole_pid = UDB_put_(db, hole_value);
    row_pid = UDB_put_(db, row_value);
    if (!UDB_isOpen(db) || hole_pid == 0 || row_pid == 0)
        goto done;
    UDB_commitTransaction(db);
    if (!UDB_isOpen(db))
        goto done;

    record = UDBRecords_firstRecord(db->records);
    if (NULL == record || UDBRecord_pid(record) != hole_pid)
        goto done;
    hole_pos = UDBRecord_pos(record);
    record = UDBRecords_nextRecord(db->records);
    if (NULL == record || UDBRecord_pid(record) != row_pid)
        goto done;
    row_pos = UDBRecord_pos(record);

    UDB_beginTransaction(db);
    UDB_removeAt_(db, hole_pid);
    UDB_commitTransaction(db);
    if (!UDB_isOpen(db))
        goto done;

    hole = UDBRecords_firstEmptyRecord(db->records);
    source = hole ? UDBRecords_recordAfter_(db->records, hole) : NULL;
    if (NULL == hole || NULL == source || !UDBRecord_isEmpty(hole) ||
        UDBRecord_isEmpty(source) || UDBRecord_pid(source) != row_pid ||
        UDBRecord_pos(hole) != hole_pos || UDBRecord_pos(source) != row_pos ||
        UDBRecord_totalSize(hole) <= UDBRecord_totalSize(source) ||
        UDBRecord_totalSize(hole) - UDBRecord_totalSize(source) != 1)
        goto done;

    UDB_beginTransaction(db);
    if (!db->withinTransaction)
        goto done;
    if (UDBRecord_moveToPos_(source, hole_pos) ||
        JFile_logSize(db->records->file) != 0 || !UDB_isOpen(db)) {
        fprintf(stderr, "UDB move accepted a hole with an unrepresentable residual fragment\\n");
        goto done;
    }
    UDB_commitTransaction(db);
    if (!UDB_isOpen(db))
        goto done;

    record = UDBRecords_recordAtPos_(db->records, hole_pos);
    if (NULL == record || !UDBRecord_isEmpty(record) || !UDB_isOpen(db))
        goto done;
    record = UDBRecords_recordAtPos_(db->records, row_pos);
    if (NULL == record || UDBRecord_isEmpty(record) ||
        UDBRecord_pid(record) != row_pid || !UDB_isOpen(db))
        goto done;
    restored = UDB_at_(db, row_pid);
    if (!UDB_isOpen(db) || restored.data == NULL ||
        restored.size != sizeof(row_payload) ||
        memcmp(restored.data, row_payload, sizeof(row_payload)) != 0)
        goto done;

    passed = 1;

done:
    UDB_delete(db);
    UDB_free(db);
    return passed;
}


static int test_move_rejects_forward_destination(void)
{
    UDB *db = UDB_new();
    unsigned char source_payload[] = {0x41, 0x52, 0x63, 0x74};
    unsigned char hole_payload[96];
    Datum source_value = {sizeof(source_payload), source_payload};
    Datum hole_value = {sizeof(hole_payload), hole_payload};
    PID_TYPE source_pid = 0, hole_pid = 0, source_pos = 0, hole_pos = 0;
    UDBRecord *record;
    UDBRecord *hole;
    UDBRecord *source;
    Datum restored;
    char path[128];
    int path_len, passed = 0;

    if (NULL == db)
        return 0;
    memset(hole_payload, 0xb7, sizeof(hole_payload));
    path_len = snprintf(path, sizeof(path), "udb_move_forward_reject_%ld",
        (long)getpid());
    if (path_len < 0 || (size_t)path_len >= sizeof(path))
        goto done;
    UDB_setPath_(db, path);
    UDB_delete(db);
    UDB_open(db);
    if (!UDB_isOpen(db))
        goto done;

    UDB_beginTransaction(db);
    source_pid = UDB_put_(db, source_value);
    hole_pid = UDB_put_(db, hole_value);
    if (!UDB_isOpen(db) || source_pid == 0 || hole_pid == 0)
        goto done;
    UDB_commitTransaction(db);
    if (!UDB_isOpen(db))
        goto done;

    record = UDBRecords_firstRecord(db->records);
    if (NULL == record || UDBRecord_pid(record) != source_pid)
        goto done;
    source_pos = UDBRecord_pos(record);
    record = UDBRecords_nextRecord(db->records);
    if (NULL == record || UDBRecord_pid(record) != hole_pid)
        goto done;
    hole_pos = UDBRecord_pos(record);

    UDB_beginTransaction(db);
    UDB_removeAt_(db, hole_pid);
    UDB_commitTransaction(db);
    if (!UDB_isOpen(db))
        goto done;

    hole = UDBRecords_firstEmptyRecord(db->records);
    source = UDBRecords_recordAtPos_(db->records, source_pos);
    if (NULL == hole || NULL == source || !UDBRecord_isEmpty(hole) ||
        UDBRecord_isEmpty(source) || UDBRecord_pid(source) != source_pid ||
        UDBRecord_pos(hole) != hole_pos || source_pos >= hole_pos ||
        UDBRecord_totalSize(hole) <= UDBRecord_totalSize(source) ||
        UDBRecord_totalSize(hole) - UDBRecord_totalSize(source) <
            sizeof(UDBRecordHeader))
        goto done;

    UDB_beginTransaction(db);
    if (!db->withinTransaction)
        goto done;
    if (UDBRecord_moveToPos_(source, hole_pos) ||
        JFile_logSize(db->records->file) != 0 || !UDB_isOpen(db)) {
        fprintf(stderr, "UDB move accepted a forward destination and duplicated a live row\\n");
        goto done;
    }
    UDB_commitTransaction(db);
    if (!UDB_isOpen(db))
        goto done;

    record = UDBRecords_recordAtPos_(db->records, source_pos);
    if (NULL == record || UDBRecord_isEmpty(record) ||
        UDBRecord_pid(record) != source_pid || !UDB_isOpen(db))
        goto done;
    record = UDBRecords_recordAtPos_(db->records, hole_pos);
    if (NULL == record || !UDBRecord_isEmpty(record) || !UDB_isOpen(db))
        goto done;
    restored = UDB_at_(db, source_pid);
    if (!UDB_isOpen(db) || restored.data == NULL ||
        restored.size != sizeof(source_payload) ||
        memcmp(restored.data, source_payload, sizeof(source_payload)) != 0)
        goto done;

    passed = 1;

done:
    UDB_delete(db);
    UDB_free(db);
    return passed;
}


static int test_next_record_at_eof_after_tail_compaction(void)
{
    UDB *db = UDB_new();
    unsigned char payload[] = {0x19, 0x2a, 0x3b, 0x4c, 0x5d};
    Datum value = {sizeof(payload), payload};
    UDBRecord *record;
    PID_TYPE pid = 0;
    char path[128];
    int path_len, passed = 0;

    if (db == NULL)
        return 0;
    path_len = snprintf(path, sizeof(path), "udb_tail_compact_eof_%ld",
        (long)getpid());
    if (path_len < 0 || (size_t)path_len >= sizeof(path))
        goto done;
    UDB_setPath_(db, path);
    UDB_delete(db);
    UDB_open(db);
    if (!UDB_isOpen(db))
        goto done;

    UDB_beginTransaction(db);
    pid = UDB_put_(db, value);
    if (!UDB_isOpen(db) || pid == 0)
        goto done;
    UDB_commitTransaction(db);
    if (!UDB_isOpen(db))
        goto done;

    record = UDBRecords_firstRecord(db->records);
    if (record == NULL || UDBRecord_pid(record) != pid)
        goto done;
    if (UDBRecord_readDatum(record).data == NULL)
        goto done;

    UDB_beginTransaction(db);
    UDB_removeAt_(db, pid);
    UDB_commitTransaction(db);
    if (!UDB_isOpen(db) || !UDBRecord_isEmpty(db->records->record))
        goto done;

    /* The trailing empty extent is removed and the shared cursor is at EOF. */
    if (UDB_compactStep(db) != 0 || !UDB_isOpen(db) ||
        db->records->file->maxPos != (long)sizeof(PID_TYPE) ||
        db->records->record->pos != (PID_TYPE)db->records->file->maxPos) {
        fprintf(stderr, "tail-hole compaction did not leave a valid EOF cursor\\n");
        goto done;
    }

    /*
     * Traversing from that cursor must be a normal end-of-chain result.
     * Previously the attempted header read treated EOF as corruption and
     * closed an otherwise healthy data/journal pair.
     */
    if (UDBRecords_nextRecord(db->records) != NULL || !UDB_isOpen(db) ||
        db->records->file->file == NULL || db->records->file->log == NULL) {
        fprintf(stderr, "next-record at EOF closed a healthy compacted database\\n");
        goto done;
    }

    passed = 1;

done:
    UDB_delete(db);
    UDB_free(db);
    return passed;
}

static int test_compaction_splits_larger_hole(void)
{
    UDB *compact_db = UDB_new();
    unsigned char large_payload[96];
    unsigned char small_payload[] = {0x31, 0x42, 0x53, 0x64};
    Datum large_value = {sizeof(large_payload), large_payload};
    Datum small_value = {sizeof(small_payload), small_payload};
    PID_TYPE large_pid = 0, small_pid = 0, hole_pos = 0, hole_pid = 0;
    PID_TYPE hole_total_size, record_total_size, expected_empty_pos;
    char path[128];
    int path_len, passed = 0;

    if (NULL == compact_db)
        return 0;
    memset(large_payload, 0xa5, sizeof(large_payload));
    path_len = snprintf(path, sizeof(path), "udb_compact_split_test_%ld",
        (long)getpid());
    if (path_len < 0 || (size_t)path_len >= sizeof(path))
        goto done;
    UDB_setPath_(compact_db, path);
    UDB_delete(compact_db);
    UDB_open(compact_db);
    if (!UDB_isOpen(compact_db))
        goto done;

    UDB_beginTransaction(compact_db);
    large_pid = UDB_put_(compact_db, large_value);
    small_pid = UDB_put_(compact_db, small_value);
    if (!UDB_isOpen(compact_db) || large_pid == 0 || small_pid == 0)
        goto done;
    UDB_commitTransaction(compact_db);
    if (!UDB_isOpen(compact_db))
        goto done;

    UDB_beginTransaction(compact_db);
    UDB_removeAt_(compact_db, large_pid);
    UDB_commitTransaction(compact_db);
    if (!UDB_isOpen(compact_db))
        goto done;

    {
        UDBRecord *hole = UDBRecords_firstEmptyRecord(compact_db->records);
        UDBRecord *next = hole
            ? UDBRecords_recordAfter_(compact_db->records, hole) : NULL;

        if (NULL == hole || NULL == next || !UDBRecord_isEmpty(hole) ||
            UDBRecord_isEmpty(next) || UDBRecord_pid(next) != small_pid)
            goto done;
        hole_pos = UDBRecord_pos(hole);
        hole_pid = UDBRecord_pid(hole);
        hole_total_size = UDBRecord_totalSize(hole);
        record_total_size = UDBRecord_totalSize(next);
        if (hole_total_size <= record_total_size ||
            hole_total_size - record_total_size < sizeof(UDBRecordHeader))
            goto done;
        expected_empty_pos = hole_pos + record_total_size;
    }

    if (UDB_compactStep(compact_db) != 1 || !UDB_isOpen(compact_db)) {
        fprintf(stderr, "larger-hole compaction step failed\n");
        goto done;
    }
    /* The compaction cursor remains on the retired source extent. */
    if (compact_db->records->record == NULL ||
        !UDBRecord_isEmpty(compact_db->records->record) ||
        compact_db->records->record->data == NULL ||
        UArray_size(compact_db->records->record->data) != 0) {
        fprintf(stderr, "compaction retained retired source payload bytes\n");
        goto done;
    }
    {
        Datum restored = UDB_at_(compact_db, small_pid);
        if (!UDB_isOpen(compact_db) || restored.data == NULL ||
            restored.size != sizeof(small_payload) ||
            memcmp(restored.data, small_payload, sizeof(small_payload)) != 0) {
            fprintf(stderr, "compaction damaged the moved row payload\n");
            goto done;
        }
    }
    if (UDBRecords_firstEmptyRecordPos(compact_db->records) != expected_empty_pos ||
        !UDB_isOpen(compact_db)) {
        fprintf(stderr, "compaction did not persist the residual-hole boundary\n");
        goto done;
    }
    {
        UDBRecord *residual = UDBRecords_firstEmptyRecord(compact_db->records);
        if (residual == NULL || !UDBRecord_isEmpty(residual) ||
            UDBRecord_pos(residual) != expected_empty_pos ||
            UDBRecord_pid(residual) != hole_pid) {
            fprintf(stderr, "compaction residual hole lost its original PID identity\n");
            goto done;
        }
    }

    {
        UDBRecord *scan = UDBRecords_firstRecord(compact_db->records);
        if (NULL == scan || UDBRecord_isEmpty(scan) ||
            UDBRecord_pid(scan) != small_pid)
            goto done;
        scan = UDBRecords_nextRecord(compact_db->records);
        if (NULL == scan || !UDBRecord_isEmpty(scan)) {
            fprintf(stderr, "compaction lost the residual empty extent\n");
            goto done;
        }
        scan = UDBRecords_nextRecord(compact_db->records);
        if (NULL == scan || !UDBRecord_isEmpty(scan)) {
            fprintf(stderr, "compaction did not tombstone the old live row\n");
            goto done;
        }
        if (UDBRecords_nextRecord(compact_db->records) != NULL ||
            !UDB_isOpen(compact_db)) {
            fprintf(stderr, "physical record chain broke after larger-hole compaction\n");
            goto done;
        }
    }
    passed = 1;

done:
    UDB_delete(compact_db);
    UDB_free(compact_db);
    return passed;
}

static int test_compaction_exact_fit_invalidates_cursor_cache(void)
{
    UDB *db = UDB_new();
    unsigned char payload[] = {0x21, 0x43, 0x65, 0x87, 0xa9};
    Datum value = {sizeof(payload), payload};
    PID_TYPE first_pid = 0, second_pid = 0;
    PID_TYPE hole_pos, hole_pid, hole_size, total_size;
    UDBRecord *hole, *next, *cursor;
    char path[128];
    int path_len, passed = 0;

    if (db == NULL)
        return 0;
    path_len = snprintf(path, sizeof(path), "udb_compact_exact_fit_%ld",
        (long)getpid());
    if (path_len < 0 || (size_t)path_len >= sizeof(path))
        goto done;

    UDB_setPath_(db, path);
    UDB_delete(db);
    UDB_open(db);
    if (!UDB_isOpen(db))
        goto done;

    UDB_beginTransaction(db);
    first_pid = UDB_put_(db, value);
    second_pid = UDB_put_(db, value);
    if (!UDB_isOpen(db) || first_pid == 0 || second_pid == 0)
        goto done;
    UDB_commitTransaction(db);
    if (!UDB_isOpen(db))
        goto done;

    UDB_beginTransaction(db);
    UDB_removeAt_(db, first_pid);
    UDB_commitTransaction(db);
    if (!UDB_isOpen(db))
        goto done;

    hole = UDBRecords_firstEmptyRecord(db->records);
    next = hole ? UDBRecords_recordAfter_(db->records, hole) : NULL;
    if (hole == NULL || next == NULL || !UDBRecord_isEmpty(hole) ||
        UDBRecord_isEmpty(next) || UDBRecord_pid(next) != second_pid)
        goto done;

    hole_pos = UDBRecord_pos(hole);
    hole_pid = UDBRecord_pid(hole);
    hole_size = UDBRecord_size(hole);
    total_size = UDBRecord_totalSize(hole);
    if (total_size == 0 || total_size != UDBRecord_totalSize(next))
        goto done;

    if (UDB_compactStep(db) != 1 || !UDB_isOpen(db)) {
        fprintf(stderr, "exact-fit compaction step failed\n");
        goto done;
    }

    cursor = db->records->record;
    if (cursor == NULL ||
        UDBRecord_pos(cursor) != hole_pos + total_size ||
        !UDBRecord_isEmpty(cursor) || UDBRecord_pid(cursor) != hole_pid ||
        UDBRecord_size(cursor) != hole_size || cursor->data == NULL ||
        UArray_size(cursor->data) != 0) {
        fprintf(stderr, "exact-fit compaction cursor retained stale row state\n");
        goto done;
    }

    {
        Datum restored = UDB_at_(db, second_pid);
        if (!UDB_isOpen(db) || restored.data == NULL ||
            restored.size != sizeof(payload) ||
            memcmp(restored.data, payload, sizeof(payload)) != 0) {
            fprintf(stderr, "exact-fit compaction damaged the moved row\n");
            goto done;
        }
    }
    if (UDBRecords_firstEmptyRecordPos(db->records) != hole_pos + total_size ||
        !UDB_isOpen(db))
        goto done;

    passed = 1;

done:
    UDB_delete(db);
    UDB_free(db);
    return passed;
}


static int test_append_invalidates_reused_record_cache(void)
{
    UDB *db = UDB_new();
    unsigned char old_payload[] = {0x11, 0x22, 0x33, 0x44};
    unsigned char new_payload[] = {0xaa, 0xbb, 0xcc, 0xdd, 0xee, 0xff};
    Datum old_value = {sizeof(old_payload), old_payload};
    Datum new_value = {sizeof(new_payload), new_payload};
    Datum loaded;
    UDBRecord *record;
    PID_TYPE old_pid = 0, new_pid = 0;
    char path[128];
    int path_len, passed = 0;

    if (db == NULL)
        return 0;
    path_len = snprintf(path, sizeof(path), "udb_append_cache_%ld",
        (long)getpid());
    if (path_len < 0 || (size_t)path_len >= sizeof(path))
        goto done;

    UDB_setPath_(db, path);
    UDB_delete(db);
    UDB_open(db);
    if (!UDB_isOpen(db))
        goto done;

    UDB_beginTransaction(db);
    old_pid = UDB_put_(db, old_value);
    if (!UDB_isOpen(db) || old_pid == 0)
        goto done;
    UDB_commitTransaction(db);
    if (!UDB_isOpen(db))
        goto done;

    record = UDBRecords_firstRecord(db->records);
    if (record == NULL || UDBRecord_pid(record) != old_pid)
        goto done;
    loaded = UDBRecord_readDatum(record);
    if (loaded.data == NULL || loaded.size != sizeof(old_payload) ||
        memcmp(loaded.data, old_payload, sizeof(old_payload)) != 0 ||
        record->data == NULL ||
        UArray_size(record->data) != sizeof(old_payload))
        goto done;

    /*
     * Explicitly moving the shared cursor to EOF must invalidate the previous
     * row's payload before a subsequent append has a chance to succeed/fail.
     */
    UDB_beginTransaction(db);
    if (UDBRecords_newRecord(db->records) != record ||
        UDBRecord_pos(record) != (PID_TYPE)db->records->file->maxPos ||
        record->data == NULL || UArray_size(record->data) != 0) {
        fprintf(stderr, "new-record cursor retained the previous row payload cache\\n");
        goto done;
    }
    new_pid = UDB_put_(db, new_value);
    if (!UDB_isOpen(db) || new_pid == 0 || new_pid == old_pid ||
        UDBRecord_pid(record) != new_pid) {
        fprintf(stderr, "append did not reuse the expected record cursor\\n");
        goto done;
    }
    if (record->data == NULL || UArray_size(record->data) != 0) {
        fprintf(stderr, "append left a stale cached record payload\\n");
        goto done;
    }

    UDB_commitTransaction(db);
    if (!UDB_isOpen(db))
        goto done;
    loaded = UDB_at_(db, new_pid);
    if (!UDB_isOpen(db) || loaded.data == NULL ||
        loaded.size != sizeof(new_payload) ||
        memcmp(loaded.data, new_payload, sizeof(new_payload)) != 0) {
        fprintf(stderr, "appended row payload was not readable\\n");
        goto done;
    }

    passed = 1;

done:
    UDB_delete(db);
    UDB_free(db);
    return passed;
}



static int test_cursor_reposition_invalidates_payload_cache(void)
{
    UDB *db = UDB_new();
    unsigned char first_payload[] = {0x13, 0x24, 0x35, 0x46};
    unsigned char second_payload[] = {0x57, 0x68, 0x79};
    Datum first_input = {sizeof(first_payload), first_payload};
    Datum second_input = {sizeof(second_payload), second_payload};
    Datum loaded;
    UDBRecord *cursor, *next;
    PID_TYPE first_pid = 0, second_pid = 0;
    char path[128];
    int path_len, passed = 0;

    if (db == NULL)
        return 0;
    path_len = snprintf(path, sizeof(path), "udb_cursor_cache_%ld",
        (long)getpid());
    if (path_len < 0 || (size_t)path_len >= sizeof(path))
        goto done;

    UDB_setPath_(db, path);
    UDB_delete(db);
    UDB_open(db);
    if (!UDB_isOpen(db))
        goto done;

    UDB_beginTransaction(db);
    first_pid = UDB_put_(db, first_input);
    second_pid = UDB_put_(db, second_input);
    if (!UDB_isOpen(db) || first_pid == 0 || second_pid == 0 ||
        first_pid == second_pid)
        goto done;
    UDB_commitTransaction(db);
    if (!UDB_isOpen(db))
        goto done;

    cursor = UDBRecords_firstRecord(db->records);
    if (cursor == NULL || UDBRecord_pid(cursor) != first_pid)
        goto done;
    loaded = UDBRecord_readDatum(cursor);
    if (loaded.data == NULL || loaded.size != sizeof(first_payload) ||
        memcmp(loaded.data, first_payload, sizeof(first_payload)) != 0 ||
        cursor->data == NULL ||
        UArray_size(cursor->data) != sizeof(first_payload))
        goto done;

    /* Advancing the shared cursor changes its row identity and drops its cache. */
    next = UDBRecords_nextRecord(db->records);
    if (next != cursor || next == NULL ||
        UDBRecord_pid(next) != second_pid ||
        next->data == NULL || UArray_size(next->data) != 0 ||
        !UDB_isOpen(db)) {
        fprintf(stderr, "cursor reposition retained the previous row payload cache\\n");
        goto done;
    }

    loaded = UDBRecord_readDatum(next);
    if (loaded.data == NULL || loaded.size != sizeof(second_payload) ||
        memcmp(loaded.data, second_payload, sizeof(second_payload)) != 0) {
        fprintf(stderr, "next record payload was not readable after cache invalidation\\n");
        goto done;
    }

    /*
     * The public position setter must invalidate the whole cached record
     * identity, not just payload bytes. Repeating the same position preserves
     * a valid cache; changing the offset drops PID/size/tag and payload.
     */
    {
        PID_TYPE loaded_pos = UDBRecord_pos(next);
        UDBRecord_setPos_(next, loaded_pos);
        if (UDBRecord_pid(next) != second_pid ||
            UDBRecord_size(next) != sizeof(second_payload) ||
            UArray_size(next->data) != sizeof(second_payload)) {
            fprintf(stderr, "same-position assignment invalidated a valid record cache\\n");
            goto done;
        }
        UDBRecord_setPos_(next, loaded_pos + 1);
        if (UDBRecord_pos(next) != loaded_pos + 1 ||
            next->header.tag != RECORD_TAG_EMPTY ||
            UDBRecord_pid(next) != 0 || UDBRecord_size(next) != 0 ||
            !UDBRecord_isEmpty(next) || UArray_size(next->data) != 0) {
            fprintf(stderr, "record position change retained stale header or payload state\\n");
            goto done;
        }
    }

    passed = 1;

done:
    UDB_delete(db);
    UDB_free(db);
    return passed;
}



static int test_reopen_path_switch_invalidates_record_cache(void)
{
    UDB *db = UDB_new();
    unsigned char first_payload[] = {0x11, 0x22, 0x33, 0x44, 0x55};
    unsigned char second_payload[] = {0xa1, 0xb2, 0xc3, 0xd4, 0xe5, 0xf6};
    Datum first_input = {sizeof(first_payload), first_payload};
    Datum second_input = {sizeof(second_payload), second_payload};
    Datum loaded;
    UDBRecord *record;
    PID_TYPE first_pid = 0, second_pid = 0;
    char first_path[128], second_path[128];
    int first_len, second_len, passed = 0;
    int first_path_ready = 0, second_path_ready = 0;

    if (db == NULL)
        return 0;
    first_len = snprintf(first_path, sizeof(first_path),
        "udb_reopen_cache_a_%ld", (long)getpid());
    second_len = snprintf(second_path, sizeof(second_path),
        "udb_reopen_cache_b_%ld", (long)getpid());
    if (first_len < 0 || (size_t)first_len >= sizeof(first_path) ||
        second_len < 0 || (size_t)second_len >= sizeof(second_path))
        goto done;
    first_path_ready = 1;
    second_path_ready = 1;

    UDB_setPath_(db, first_path);
    UDB_delete(db);
    UDB_open(db);
    if (!UDB_isOpen(db))
        goto done;
    UDB_beginTransaction(db);
    first_pid = UDB_put_(db, first_input);
    if (!UDB_isOpen(db) || first_pid == 0)
        goto done;
    UDB_commitTransaction(db);
    if (!UDB_isOpen(db))
        goto done;

    record = UDBRecords_firstRecord(db->records);
    if (record == NULL || UDBRecord_pid(record) != first_pid)
        goto done;
    loaded = UDBRecord_readDatum(record);
    if (loaded.data == NULL || loaded.size != sizeof(first_payload) ||
        memcmp(loaded.data, first_payload, sizeof(first_payload)) != 0 ||
        record->data == NULL ||
        UArray_size(record->data) != sizeof(first_payload))
        goto done;

    /* Reuse the same UDB/JFile structs for a second database at the same row offset. */
    UDB_close(db);
    UDB_setPath_(db, second_path);
    UDB_open(db);
    if (!UDB_isOpen(db))
        goto done;
    UDB_beginTransaction(db);
    second_pid = UDB_put_(db, second_input);
    if (!UDB_isOpen(db) || second_pid == 0)
        goto done;
    UDB_commitTransaction(db);
    if (!UDB_isOpen(db))
        goto done;

    record = UDBRecords_firstRecord(db->records);
    if (record == NULL || UDBRecord_pid(record) != second_pid)
        goto done;
    loaded = UDBRecord_readDatum(record);
    if (loaded.data == NULL || loaded.size != sizeof(second_payload) ||
        memcmp(loaded.data, second_payload, sizeof(second_payload)) != 0 ||
        record->data == NULL ||
        UArray_size(record->data) != sizeof(second_payload))
        goto done;

    /* Switching back leaves position 4 unchanged; open must invalidate the B cache. */
    UDB_close(db);
    UDB_setPath_(db, first_path);
    UDB_open(db);
    if (!UDB_isOpen(db))
        goto done;
    record = UDBRecords_firstRecord(db->records);
    if (record == NULL || UDBRecord_pid(record) != first_pid ||
        record->data == NULL || UArray_size(record->data) != 0) {
        fprintf(stderr, "reopening another database retained the prior path's payload cache\\n");
        goto done;
    }
    loaded = UDBRecord_readDatum(record);
    if (loaded.data == NULL || loaded.size != sizeof(first_payload) ||
        memcmp(loaded.data, first_payload, sizeof(first_payload)) != 0) {
        fprintf(stderr, "reopened database row payload did not match its own file\\n");
        goto done;
    }

    passed = 1;

done:
    if (db != NULL) {
        UDB_close(db);
        if (first_path_ready) {
            UDB_setPath_(db, first_path);
            UDB_delete(db);
        }
        if (second_path_ready) {
            UDB_setPath_(db, second_path);
            UDB_delete(db);
        }
        UDB_free(db);
    }
    return passed;
}

static int test_file_rebind_invalidates_payload_cache(void)
{
    JFile *original_file = JFile_new();
    JFile *replacement_file = JFile_new();
    UDBRecord *record = UDBRecord_new();
    UArray *cache;
    unsigned char payload[] = {0x42, 0x53, 0x64, 0x75};
    int passed = 0;

    if (original_file == NULL || replacement_file == NULL || record == NULL)
        goto done;
    UDBRecord_setJFile_(record, original_file);
    cache = UDBRecord_data(record);
    if (cache == NULL)
        goto done;
    UArray_setSize_(cache, sizeof(payload));
    if (UArray_size(cache) != sizeof(payload) ||
        UArray_bytes(cache) == NULL)
        goto done;
    memcpy(UArray_bytes(cache), payload, sizeof(payload));

    /*
     * Prime all file-scoped cursor state. A different JFile cannot inherit
     * this offset, tag, PID, size, or payload from the original file.
     */
    UDBRecord_setPos_(record, (PID_TYPE)37);
    record->header.tag = RECORD_TAG_NORMAL;
    record->header.pid = (PID_TYPE)91;
    record->header.size = (PID_TYPE)sizeof(payload);
    UArray_setSize_(cache, sizeof(payload));
    if (UArray_size(cache) != sizeof(payload) || UArray_bytes(cache) == NULL)
        goto done;
    memcpy(UArray_bytes(cache), payload, sizeof(payload));

    UDBRecord_setJFile_(record, replacement_file);
    if (record->file != replacement_file ||
        UDBRecord_pos(record) != 0 ||
        record->header.tag != RECORD_TAG_EMPTY ||
        UDBRecord_pid(record) != 0 || UDBRecord_size(record) != 0 ||
        !UDBRecord_isEmpty(record) ||
        record->data == NULL || UArray_size(record->data) != 0) {
        fprintf(stderr, "file rebind retained previous record identity or payload cache\\n");
        goto done;
    }

    passed = 1;

done:
    UDBRecord_free(record);
    JFile_free(original_file);
    JFile_free(replacement_file);
    return passed;
}

static int test_public_header_tombstone_clears_cache(void)
{
    UDB *db = UDB_new();
    UDBRecord *record;
    Datum value = Datum_FromCString_("public-header-tombstone-cache");
    Datum loaded;
    PID_TYPE pid;
    char path[128];
    int path_len, passed = 0;

    if (db == NULL)
        return 0;
    path_len = snprintf(path, sizeof(path), "udb_public_header_tombstone_%ld",
        (long)getpid());
    if (path_len < 0 || (size_t)path_len >= sizeof(path))
        goto done;

    UDB_setPath_(db, path);
    UDB_delete(db);
    UDB_open(db);
    if (!UDB_isOpen(db))
        goto done;

    UDB_beginTransaction(db);
    pid = UDB_put_(db, value);
    if (!UDB_isOpen(db) || pid == 0)
        goto done;
    UDB_commitTransaction(db);
    if (!UDB_isOpen(db))
        goto done;

    record = UDBRecords_firstRecord(db->records);
    if (record == NULL || UDBRecord_pid(record) != pid)
        goto done;
    loaded = UDBRecord_readDatum(record);
    if (loaded.data == NULL || loaded.size != value.size ||
        memcmp(loaded.data, value.data, value.size) != 0 ||
        record->data == NULL || UArray_size(record->data) != value.size)
        goto done;

    /* Abort after exercising the public low-level header API. */
    UDB_beginTransaction(db);
    record->header.tag = RECORD_TAG_EMPTY;
    if (!UDBRecord_saveHeader(record) || !UDB_isOpen(db) ||
        !UDBRecord_isEmpty(record) || record->data == NULL ||
        UArray_size(record->data) != 0) {
        fprintf(stderr, "public tombstone header save retained cached payload\\n");
        goto done;
    }
    UDB_close(db);
    passed = 1;

done:
    UDB_delete(db);
    UDB_free(db);
    return passed;
}


static int test_first_empty_pointer_rejects_payload_header(void)
{
    UDB *db = UDB_new();
    unsigned char payload[sizeof(UDBRecordHeader) + 8];
    UDBRecordHeader embedded_header;
    Datum input = {sizeof(payload), payload};
    Datum restored;
    UDBRecord *record;
    PID_TYPE pid, fake_pos = 0, saved_empty_pos = 0;
    long saved_file_pos = 0, saved_max_pos = 0;
    FILE *data_file = NULL;
    char path[128];
    int path_len, metadata_corrupted = 0, passed = 0;

    if (NULL == db)
        return 0;
    memset(payload, 0x5a, sizeof(payload));
    memset(&embedded_header, 0, sizeof(embedded_header));
    embedded_header.tag = RECORD_TAG_EMPTY;
    embedded_header.pid = 77;
    embedded_header.size = 0;
    memcpy(payload + 1, &embedded_header, sizeof(embedded_header));

    path_len = snprintf(path, sizeof(path), "udb_first_empty_payload_header_%ld",
        (long)getpid());
    if (path_len < 0 || (size_t)path_len >= sizeof(path))
        goto done;
    UDB_setPath_(db, path);
    UDB_delete(db);
    UDB_open(db);
    if (!UDB_isOpen(db))
        goto done;

    UDB_beginTransaction(db);
    pid = UDB_put_(db, input);
    if (!UDB_isOpen(db) || pid == 0)
        goto done;
    UDB_commitTransaction(db);
    if (!UDB_isOpen(db))
        goto done;

    record = UDBRecords_firstRecord(db->records);
    if (NULL == record || UDBRecord_pid(record) != pid)
        goto done;
    fake_pos = UDBRecord_pos(record) + sizeof(UDBRecordHeader) + 1;

    data_file = db->records->file->file;
    saved_file_pos = db->records->file->pos;
    saved_max_pos = db->records->file->maxPos;
    if (fflush(data_file) != 0 ||
        fseek(data_file, 0, SEEK_SET) != 0 ||
        fread(&saved_empty_pos, sizeof(saved_empty_pos), 1, data_file) != 1 ||
        fseek(data_file, 0, SEEK_SET) != 0 ||
        fwrite(&fake_pos, sizeof(fake_pos), 1, data_file) != 1 ||
        fflush(data_file) != 0) {
        clearerr(data_file);
        goto done;
    }
    metadata_corrupted = 1;
    clearerr(data_file);
    if (fseek(data_file, saved_file_pos, SEEK_SET) != 0)
        goto restore;
    db->records->file->pos = saved_file_pos;
    db->records->file->maxPos = saved_max_pos;

    if (UDBRecords_firstEmptyRecordPos(db->records) != 0 ||
        UDBRecords_firstEmptyRecord(db->records) != NULL ||
        !UDB_isOpen(db)) {
        fprintf(stderr, "UDB free-list getter trusted a payload-interior header\n");
        goto restore;
    }

    /* The exposed in-memory cache must be validated independently of disk metadata. */
    db->records->firstEmptyPos = fake_pos;
    if (UDBRecords_firstEmptyRecord(db->records) != NULL ||
        db->records->firstEmptyPos != 0 || !UDB_isOpen(db)) {
        fprintf(stderr, "UDB in-memory free-list cache trusted a payload-interior header\n");
        goto restore;
    }

    db->records->firstEmptyPos = fake_pos;
    if (UDB_compactStep(db) != 0 ||
        db->records->firstEmptyPos != 0 || !UDB_isOpen(db)) {
        fprintf(stderr, "UDB compaction trusted a payload-interior first-empty cache\\n");
        goto restore;
    }

    db->records->firstEmptyPos = fake_pos;
    if (UDB_compactStep(db) != 0 ||
        db->records->firstEmptyPos != 0 || !UDB_isOpen(db)) {
        fprintf(stderr, "UDB compaction trusted a payload-interior first-empty cache\\n");
        goto restore;
    }

    restored = UDB_at_(db, pid);
    if (!UDB_isOpen(db) || restored.data == NULL ||
        restored.size != sizeof(payload) ||
        memcmp(restored.data, payload, sizeof(payload)) != 0) {
        fprintf(stderr, "rejecting a forged free-list pointer changed the row payload\n");
        goto restore;
    }
    passed = 1;

restore:
    if (metadata_corrupted && data_file != NULL) {
        if (fflush(data_file) != 0 ||
            fseek(data_file, 0, SEEK_SET) != 0 ||
            fwrite(&saved_empty_pos, sizeof(saved_empty_pos), 1, data_file) != 1 ||
            fflush(data_file) != 0) {
            clearerr(data_file);
            passed = 0;
        } else {
            clearerr(data_file);
            (void)fseek(data_file, saved_file_pos, SEEK_SET);
            db->records->file->pos = saved_file_pos;
            db->records->file->maxPos = saved_max_pos;
        }
    }

done:
    UDB_delete(db);
    UDB_free(db);
    return passed;
}


static int test_record_lookup_closes_on_corrupt_chain(void)
{
    UDB *db = UDB_new();
    unsigned char payload[sizeof(UDBRecordHeader) + 16];
    Datum input = {sizeof(payload), payload};
    UDBRecord *record;
    UDBRecordHeader damaged;
    PID_TYPE pid, pos;
    FILE *data_file;
    char path[128];
    int path_len, passed = 0;

    if (NULL == db)
        return 0;
    memset(payload, 0x6d, sizeof(payload));
    path_len = snprintf(path, sizeof(path), "udb_corrupt_chain_lookup_%ld",
        (long)getpid());
    if (path_len < 0 || (size_t)path_len >= sizeof(path))
        goto done;
    UDB_setPath_(db, path);
    UDB_delete(db);
    UDB_open(db);
    if (!UDB_isOpen(db))
        goto done;

    UDB_beginTransaction(db);
    pid = UDB_put_(db, input);
    if (!UDB_isOpen(db) || pid == 0)
        goto done;
    UDB_commitTransaction(db);
    if (!UDB_isOpen(db))
        goto done;

    record = UDBRecords_firstRecord(db->records);
    if (NULL == record || UDBRecord_pid(record) != pid)
        goto done;
    pos = UDBRecord_pos(record);
    damaged = record->header;
    damaged.tag = 0xff;
    data_file = db->records->file->file;
    if (NULL == data_file || fflush(data_file) != 0 ||
        fseek(data_file, (long)pos, SEEK_SET) != 0 ||
        fwrite(&damaged, sizeof(damaged), 1, data_file) != 1 ||
        fflush(data_file) != 0) {
        if (data_file)
            clearerr(data_file);
        goto done;
    }
    clearerr(data_file);

    /* The offset is in-range, but proving it is a boundary crosses a corrupt row. */
    if (UDBRecords_recordAtPos_(db->records, pos + 1) != NULL ||
        db->records->file->file != NULL || db->records->file->log != NULL) {
        fprintf(stderr, "corrupt record chain left record data/journal streams open\\n");
        goto done;
    }
    passed = 1;

done:
    UDB_delete(db);
    UDB_free(db);
    return passed;
}


static int test_record_after_preserves_caller_payload_cache(void)
{
    UDB *db = UDB_new();
    UDBRecord *cursor;
    UDBRecord *snapshot = NULL;
    UDBRecord *next;
    unsigned char first_payload[] = {0x21, 0x00, 0x43, 0x85, 0xfe};
    unsigned char second_payload[] = {0x66, 0x77, 0x88};
    Datum first_input = {sizeof(first_payload), first_payload};
    Datum second_input = {sizeof(second_payload), second_payload};
    Datum loaded;
    PID_TYPE first_pid, second_pid;
    char path[128];
    int path_len, passed = 0;

    if (db == NULL)
        return 0;
    path_len = snprintf(path, sizeof(path), "udb_record_after_empty_cache_%ld",
        (long)getpid());
    if (path_len < 0 || (size_t)path_len >= sizeof(path))
        goto done;

    UDB_setPath_(db, path);
    UDB_delete(db);
    UDB_open(db);
    if (!UDB_isOpen(db))
        goto done;

    UDB_beginTransaction(db);
    first_pid = UDB_put_(db, first_input);
    second_pid = UDB_put_(db, second_input);
    if (!UDB_isOpen(db) || first_pid == 0 || second_pid == 0 ||
        first_pid == second_pid)
        goto done;
    UDB_commitTransaction(db);
    if (!UDB_isOpen(db))
        goto done;

    cursor = UDBRecords_firstRecord(db->records);
    if (cursor == NULL || UDBRecord_pid(cursor) != first_pid)
        goto done;
    snapshot = UDBRecord_clone(cursor);
    if (snapshot == NULL)
        goto done;
    loaded = UDBRecord_readDatum(snapshot);
    if (loaded.data == NULL || loaded.size != sizeof(first_payload) ||
        memcmp(loaded.data, first_payload, sizeof(first_payload)) != 0 ||
        snapshot->data == NULL ||
        UArray_size(snapshot->data) != sizeof(first_payload))
        goto done;

    /* Retain a loaded snapshot while its persisted row becomes a tombstone. */
    UDB_beginTransaction(db);
    if (!db->withinTransaction)
        goto done;
    UDB_removeAt_(db, first_pid);
    if (!UDB_isOpen(db))
        goto done;
    UDB_commitTransaction(db);
    if (!UDB_isOpen(db))
        goto done;

    next = UDBRecords_recordAfter_(db->records, snapshot);
    if (next == NULL || UDBRecord_isEmpty(next) ||
        UDBRecord_pid(next) != second_pid ||
        UDBRecord_size(next) != sizeof(second_payload) ||
        !UDB_isOpen(db))
        goto done;

    if (snapshot->header.tag != RECORD_TAG_NORMAL ||
        UDBRecord_pid(snapshot) != first_pid ||
        UDBRecord_size(snapshot) != sizeof(first_payload) ||
        snapshot->data == NULL ||
        UArray_size(snapshot->data) != sizeof(first_payload) ||
        memcmp(UArray_bytes(snapshot->data), first_payload,
            sizeof(first_payload)) != 0) {
        fprintf(stderr, "recordAfter traversal cleared caller-owned payload cache\n");
        goto done;
    }

    passed = 1;

done:
    if (snapshot != NULL)
        UDBRecord_free(snapshot);
    UDB_delete(db);
    UDB_free(db);
    return passed;
}


static int test_startup_protects_unindexed_physical_pids(void)
{
    UDB *high_db = UDB_new();
    UDB *hole_db = UDB_new();
    UDBRecord *record;
    unsigned char high_raw_payload[] = {0x31, 0x00, 0x82, 0xfe};
    unsigned char high_managed_payload[] = {0x43, 0x54, 0x65};
    unsigned char seed_payload[] = {0x10, 0x20};
    unsigned char hole_raw_payload[] = {0x71, 0x00, 0x92, 0xfd};
    unsigned char hole_managed_payload[] = {0x93, 0xa4, 0xb5};
    Datum high_raw = {sizeof(high_raw_payload), high_raw_payload};
    Datum high_managed = {sizeof(high_managed_payload), high_managed_payload};
    Datum seed = {sizeof(seed_payload), seed_payload};
    Datum hole_raw = {sizeof(hole_raw_payload), hole_raw_payload};
    Datum hole_managed = {sizeof(hole_managed_payload), hole_managed_payload};
    Datum restored;
    PID_TYPE managed_pid, seed_pid;
    char high_path[128], hole_path[128];
    int high_path_len, hole_path_len;
    int found_unindexed_row = 0;
    int passed = 0;

    if (high_db == NULL || hole_db == NULL)
        goto done;
    high_path_len = snprintf(high_path, sizeof(high_path),
        "udb_unindexed_high_pid_%ld", (long)getpid());
    hole_path_len = snprintf(hole_path, sizeof(hole_path),
        "udb_unindexed_hole_pid_%ld", (long)getpid());
    if (high_path_len < 0 || (size_t)high_path_len >= sizeof(high_path) ||
        hole_path_len < 0 || (size_t)hole_path_len >= sizeof(hole_path))
        goto done;

    /* A high caller-assigned PID must raise the allocator high-water mark. */
    UDB_setPath_(high_db, high_path);
    UDB_delete(high_db);
    UDB_open(high_db);
    if (!UDB_isOpen(high_db))
        goto done;

    UDB_beginTransaction(high_db);
    if (!high_db->withinTransaction)
        goto done;
    record = UDBRecords_newRecord(high_db->records);
    if (record == NULL)
        goto done;
    UDBRecord_pid_(record, (PID_TYPE)1);
    if (!UDBRecord_saveWithDatum_(record, high_raw) || !UDB_isOpen(high_db))
        goto done;
    UDB_commitTransaction(high_db);
    if (!UDB_isOpen(high_db))
        goto done;

    UDB_close(high_db);
    UDB_open(high_db);
    if (!UDB_isOpen(high_db))
        goto done;
    UDB_beginTransaction(high_db);
    managed_pid = UDB_put_(high_db, high_managed);
    if (!UDB_isOpen(high_db) || managed_pid != (PID_TYPE)2) {
        fprintf(stderr, "startup reused PID occupied by an unindexed physical row\n");
        goto done;
    }
    UDB_commitTransaction(high_db);
    if (!UDB_isOpen(high_db))
        goto done;

    UDB_close(high_db);
    UDB_open(high_db);
    if (!UDB_isOpen(high_db))
        goto done;
    restored = UDB_at_(high_db, (PID_TYPE)1);
    if (!UDB_isOpen(high_db) || restored.data != NULL || restored.size != 0)
        goto done;
    restored = UDB_at_(high_db, (PID_TYPE)2);
    if (!UDB_isOpen(high_db) || restored.data == NULL ||
        restored.size != sizeof(high_managed_payload) ||
        memcmp(restored.data, high_managed_payload,
            sizeof(high_managed_payload)) != 0)
        goto done;

    record = UDBRecords_firstRecord(high_db->records);
    if (record == NULL || UDBRecord_pid(record) != (PID_TYPE)1 ||
        UDBRecord_isEmpty(record) || !UDB_isOpen(high_db))
        goto done;
    restored = UDBRecord_readDatum(record);
    if (restored.data == NULL || restored.size != sizeof(high_raw_payload) ||
        memcmp(restored.data, high_raw_payload, sizeof(high_raw_payload)) != 0)
        goto done;

    /*
     * Also protect a low-level row which occupies a PID already present in
     * the index's free-list after the indexed row was removed.
     */
    UDB_setPath_(hole_db, hole_path);
    UDB_delete(hole_db);
    UDB_open(hole_db);
    if (!UDB_isOpen(hole_db))
        goto done;

    UDB_beginTransaction(hole_db);
    seed_pid = UDB_put_(hole_db, seed);
    if (!UDB_isOpen(hole_db) || seed_pid != (PID_TYPE)1)
        goto done;
    UDB_commitTransaction(hole_db);
    if (!UDB_isOpen(hole_db))
        goto done;

    UDB_beginTransaction(hole_db);
    UDB_removeAt_(hole_db, seed_pid);
    if (!UDB_isOpen(hole_db))
        goto done;
    UDB_commitTransaction(hole_db);
    if (!UDB_isOpen(hole_db))
        goto done;

    UDB_beginTransaction(hole_db);
    if (!hole_db->withinTransaction)
        goto done;
    record = UDBRecords_newRecord(hole_db->records);
    if (record == NULL)
        goto done;
    UDBRecord_pid_(record, (PID_TYPE)1);
    if (!UDBRecord_saveWithDatum_(record, hole_raw) || !UDB_isOpen(hole_db))
        goto done;
    UDB_commitTransaction(hole_db);
    if (!UDB_isOpen(hole_db))
        goto done;

    UDB_close(hole_db);
    UDB_open(hole_db);
    if (!UDB_isOpen(hole_db))
        goto done;
    UDB_beginTransaction(hole_db);
    managed_pid = UDB_put_(hole_db, hole_managed);
    if (!UDB_isOpen(hole_db) || managed_pid != (PID_TYPE)2) {
        fprintf(stderr, "startup reused a PID retained by an unindexed physical row in a released index hole\n");
        goto done;
    }
    UDB_commitTransaction(hole_db);
    if (!UDB_isOpen(hole_db))
        goto done;

    UDB_close(hole_db);
    UDB_open(hole_db);
    if (!UDB_isOpen(hole_db))
        goto done;
    restored = UDB_at_(hole_db, (PID_TYPE)1);
    if (!UDB_isOpen(hole_db) || restored.data != NULL || restored.size != 0)
        goto done;
    restored = UDB_at_(hole_db, (PID_TYPE)2);
    if (!UDB_isOpen(hole_db) || restored.data == NULL ||
        restored.size != sizeof(hole_managed_payload) ||
        memcmp(restored.data, hole_managed_payload,
            sizeof(hole_managed_payload)) != 0)
        goto done;

    record = UDBRecords_firstRecord(hole_db->records);
    while (record != NULL) {
        if (!UDBRecord_isEmpty(record) &&
            UDBRecord_pid(record) == (PID_TYPE)1) {
            restored = UDBRecord_readDatum(record);
            if (restored.data != NULL &&
                restored.size == sizeof(hole_raw_payload) &&
                memcmp(restored.data, hole_raw_payload,
                    sizeof(hole_raw_payload)) == 0) {
                found_unindexed_row = 1;
                break;
            }
        }
        record = UDBRecords_nextRecord(hole_db->records);
    }
    if (!UDB_isOpen(hole_db) || !found_unindexed_row) {
        fprintf(stderr, "unindexed physical row was lost during PID-hole reconciliation\n");
        goto done;
    }

    passed = 1;

done:
    if (high_db != NULL) {
        UDB_delete(high_db);
        UDB_free(high_db);
    }
    if (hole_db != NULL) {
        UDB_delete(hole_db);
        UDB_free(hole_db);
    }
    return passed;
}

static int test_startup_rejects_duplicate_unindexed_physical_pids(void)
{
    UDB *high_db = UDB_new();
    UDB *hole_db = UDB_new();
    UDBRecord *record;
    unsigned char first_payload[] = {0x31, 0x42, 0x53};
    unsigned char second_payload[] = {0x64, 0x75, 0x86};
    unsigned char seed_payload[] = {0x17, 0x28};
    Datum first = {sizeof(first_payload), first_payload};
    Datum second = {sizeof(second_payload), second_payload};
    Datum seed = {sizeof(seed_payload), seed_payload};
    PID_TYPE seed_pid;
    char high_path[128], hole_path[128];
    int high_path_len, hole_path_len;
    int passed = 0;

    if (high_db == NULL || hole_db == NULL)
        goto done;
    high_path_len = snprintf(high_path, sizeof(high_path),
        "udb_duplicate_unindexed_high_%ld", (long)getpid());
    hole_path_len = snprintf(hole_path, sizeof(hole_path),
        "udb_duplicate_unindexed_hole_%ld", (long)getpid());
    if (high_path_len < 0 || (size_t)high_path_len >= sizeof(high_path) ||
        hole_path_len < 0 || (size_t)hole_path_len >= sizeof(hole_path))
        goto done;

    /* Two unindexed rows beyond index EOF must not share one physical PID. */
    UDB_setPath_(high_db, high_path);
    UDB_delete(high_db);
    UDB_open(high_db);
    if (!UDB_isOpen(high_db))
        goto done;
    UDB_beginTransaction(high_db);
    if (!high_db->withinTransaction)
        goto done;
    record = UDBRecords_newRecord(high_db->records);
    if (record == NULL)
        goto done;
    UDBRecord_pid_(record, (PID_TYPE)64);
    if (!UDBRecord_saveWithDatum_(record, first) || !UDB_isOpen(high_db))
        goto done;
    record = UDBRecords_newRecord(high_db->records);
    if (record == NULL)
        goto done;
    UDBRecord_pid_(record, (PID_TYPE)64);
    if (!UDBRecord_saveWithDatum_(record, second) || !UDB_isOpen(high_db))
        goto done;
    UDB_commitTransaction(high_db);
    if (!UDB_isOpen(high_db))
        goto done;
    UDB_close(high_db);
    UDB_open(high_db);
    if (UDB_isOpen(high_db)) {
        fprintf(stderr, "duplicate PID beyond index EOF was accepted\n");
        goto done;
    }

    /* Repeat with an in-range PID whose index mapping is a reusable hole. */
    UDB_setPath_(hole_db, hole_path);
    UDB_delete(hole_db);
    UDB_open(hole_db);
    if (!UDB_isOpen(hole_db))
        goto done;
    UDB_beginTransaction(hole_db);
    seed_pid = UDB_put_(hole_db, seed);
    if (!UDB_isOpen(hole_db) || seed_pid != (PID_TYPE)1)
        goto done;
    UDB_commitTransaction(hole_db);
    if (!UDB_isOpen(hole_db))
        goto done;
    UDB_beginTransaction(hole_db);
    UDB_removeAt_(hole_db, seed_pid);
    if (!UDB_isOpen(hole_db))
        goto done;
    UDB_commitTransaction(hole_db);
    if (!UDB_isOpen(hole_db))
        goto done;

    UDB_beginTransaction(hole_db);
    if (!hole_db->withinTransaction)
        goto done;
    record = UDBRecords_newRecord(hole_db->records);
    if (record == NULL)
        goto done;
    UDBRecord_pid_(record, seed_pid);
    if (!UDBRecord_saveWithDatum_(record, first) || !UDB_isOpen(hole_db))
        goto done;
    record = UDBRecords_newRecord(hole_db->records);
    if (record == NULL)
        goto done;
    UDBRecord_pid_(record, seed_pid);
    if (!UDBRecord_saveWithDatum_(record, second) || !UDB_isOpen(hole_db))
        goto done;
    UDB_commitTransaction(hole_db);
    if (!UDB_isOpen(hole_db))
        goto done;
    UDB_close(hole_db);
    UDB_open(hole_db);
    if (UDB_isOpen(hole_db)) {
        fprintf(stderr, "duplicate PID in a released index hole was accepted\n");
        goto done;
    }

    passed = 1;

done:
    if (high_db != NULL) {
        UDB_delete(high_db);
        UDB_free(high_db);
    }
    if (hole_db != NULL) {
        UDB_delete(hole_db);
        UDB_free(hole_db);
    }
    return passed;
}


#ifdef UDB_RECORD_WRITE_TEST_WRAP
static int test_record_header_mutator_rejects_missing_data_stream_(
    int operation)
{
    UDB *db = UDB_new();
    UDBRecord *record;
    JFile *file;
    FILE *lost_data;
    PID_TYPE pid;
    Datum restored;
    const char baseline[] = "committed-before-record-header-mutation";
    char path[160];
    int path_len, mutation_result = 0, passed = 0;

    if (NULL == db)
        return 0;
    path_len = snprintf(path, sizeof(path), "udb_record_header_mutator_%d_%ld",
        operation, (long)getpid());
    if (path_len < 0 || (size_t)path_len >= sizeof(path))
        goto done;
    UDB_setPath_(db, path);
    UDB_delete(db);
    UDB_open(db);
    if (!UDB_isOpen(db))
        goto done;

    UDB_beginTransaction(db);
    pid = UDB_put_(db, Datum_FromCString_(baseline));
    if (!UDB_isOpen(db) || pid == 0)
        goto done;
    UDB_commitTransaction(db);
    if (!UDB_isOpen(db))
        goto done;

    record = UDBRecords_firstRecord(db->records);
    file = db->records->file;
    if (record == NULL || UDBRecord_pid(record) != pid ||
        file == NULL || file->file == NULL || file->log == NULL)
        goto done;

    /* A data-stream loss must also close the still-live journal. */
    lost_data = file->file;
    file->file = NULL;
    if (fclose(lost_data) != 0)
        goto done;

    errno = 0;
    switch (operation) {
        case 0:
            mutation_result = UDBRecord_remove(record);
            break;
        case 1:
            mutation_result = UDBRecord_saveHeader(record);
            break;
        case 2:
            mutation_result = UDBRecord_saveHeaderAtKnownPosition_(record);
            break;
        default:
            goto done;
    }
    if (mutation_result != 0 || file->file != NULL || file->log != NULL ||
        errno != EIO) {
        fprintf(stderr,
            "record header mutator did not close a missing-data pair (operation=%d)\n",
            operation);
        goto done;
    }

    UDB_close(db);
    UDB_open(db);
    if (!UDB_isOpen(db))
        goto done;
    restored = UDB_at_(db, pid);
    if (!UDB_isOpen(db) || restored.data == NULL ||
        restored.size != sizeof(baseline) ||
        memcmp(restored.data, baseline, sizeof(baseline)) != 0) {
        fprintf(stderr, "record header mutation failure damaged committed data\n");
        goto done;
    }
    passed = 1;

done:
    UDB_delete(db);
    UDB_free(db);
    return passed;
}

static int test_record_header_mutators_reject_missing_data_stream(void)
{
    int operation;
    for (operation = 0; operation < 3; ++operation) {
        if (!test_record_header_mutator_rejects_missing_data_stream_(operation))
            return 0;
    }
    return 1;
}

static int test_record_header_save_failure_restores_cache_and_cursor(void)
{
    UDB *db = UDB_new();
    UDBRecord *record;
    JFile *file;
    PID_TYPE pid, eof_pid;
    UDBRecordHeader caller_header;
    Datum restored;
    const char payload[] = "record-header-save-rollback";
    char path[160];
    int path_len, save_result, passed = 0;
    long old_file_pos, old_max_pos;

    if (NULL == db)
        return 0;
    path_len = snprintf(path, sizeof(path), "udb_record_header_save_%ld",
        (long)getpid());
    if (path_len < 0 || (size_t)path_len >= sizeof(path))
        goto done;
    UDB_setPath_(db, path);
    UDB_delete(db);
    UDB_open(db);
    if (!UDB_isOpen(db))
        goto done;

    UDB_beginTransaction(db);
    pid = UDB_put_(db, Datum_FromCString_(payload));
    if (!UDB_isOpen(db) || pid == 0)
        goto done;
    UDB_commitTransaction(db);
    if (!UDB_isOpen(db))
        goto done;

    record = UDBRecords_firstRecord(db->records);
    file = db->records->file;
    if (record == NULL || file == NULL || file->file == NULL ||
        file->log == NULL)
        goto done;

    /* Expose a cursor change if the failed header write is not rolled back. */
    JFile_setPosition_(file, 0);
    old_file_pos = file->pos;
    old_max_pos = file->maxPos;
    record->header.tag = RECORD_TAG_EMPTY;

    udb_record_failure_stream = file->log;
    udb_record_fail_fwrite_call = 1;
    errno = 0;
    save_result = UDBRecord_saveHeader(record);
    udb_record_failure_stream = NULL;
    udb_record_fail_fwrite_call = 0;

    if (save_result != 0 || record->header.tag != RECORD_TAG_NORMAL ||
        file->pos != old_file_pos || file->maxPos != old_max_pos ||
        file->file == NULL || file->log == NULL || !UDB_isOpen(db)) {
        fprintf(stderr, "UDBRecord_saveHeader failure did not restore cached header and cursor\n");
        goto done;
    }

    restored = UDB_at_(db, pid);
    if (!UDB_isOpen(db) || restored.data == NULL ||
        restored.size != sizeof(payload) ||
        memcmp(restored.data, payload, sizeof(payload)) != 0) {
        fprintf(stderr, "failed record-header save changed the persisted row\n");
        goto done;
    }

    /*
     * An EOF save has no persisted header to restore. A failed append must
     * preserve the caller's staged header rather than copy uninitialized
     * bytes from the existing-row validation path.
     */
    if (pid >= (PID_TYPE)LONG_MAX)
        goto done;
    record = UDBRecords_newRecord(db->records);
    file = db->records->file;
    if (record == NULL || file == NULL || file->file == NULL ||
        file->log == NULL || record->pos != (PID_TYPE)file->maxPos)
        goto done;
    eof_pid = pid + 1;
    record->header.tag = RECORD_TAG_NORMAL;
    record->header.pid = eof_pid;
    record->header.size = 0;
    caller_header = record->header;

    /* Exercise cursor rollback independently of the EOF append offset. */
    JFile_setPosition_(file, 0);
    old_file_pos = file->pos;
    old_max_pos = file->maxPos;
    udb_record_failure_stream = file->log;
    udb_record_fail_fwrite_call = 1;
    errno = 0;
    save_result = UDBRecord_saveHeader(record);
    udb_record_failure_stream = NULL;
    udb_record_fail_fwrite_call = 0;

    if (save_result != 0 || record->header.tag != caller_header.tag ||
        record->header.pid != caller_header.pid ||
        record->header.size != caller_header.size ||
        file->pos != old_file_pos || file->maxPos != old_max_pos ||
        file->file == NULL || file->log == NULL || !UDB_isOpen(db)) {
        fprintf(stderr, "EOF header-save failure did not restore the caller header and cursor\n");
        goto done;
    }
    passed = 1;

done:
    udb_record_failure_stream = NULL;
    udb_record_fail_fwrite_call = 0;
    UDB_delete(db);
    UDB_free(db);
    return passed;
}


static int test_record_save_rejects_incomplete_pair(void)
{
    UDB *db = UDB_new();
    UDBRecord *record;
    JFile *file;
    FILE *lost_log;
    PID_TYPE pid, rejected_pid;
    Datum restored;
    char path[160];
    int path_len, save_result, passed = 0;
    const char baseline[] = "durable-before-missing-journal";

    if (NULL == db)
        return 0;
    path_len = snprintf(path, sizeof(path), "udb_record_missing_journal_%ld",
        (long)getpid());
    if (path_len < 0 || (size_t)path_len >= sizeof(path))
        goto done;
    UDB_setPath_(db, path);
    UDB_delete(db);
    UDB_open(db);
    if (!UDB_isOpen(db))
        goto done;

    UDB_beginTransaction(db);
    pid = UDB_put_(db, Datum_FromCString_(baseline));
    if (!UDB_isOpen(db) || pid == 0)
        goto done;
    UDB_commitTransaction(db);
    if (!UDB_isOpen(db) || pid == (PID_TYPE)LONG_MAX)
        goto done;

    UDB_beginTransaction(db);
    record = UDBRecords_newRecord(db->records);
    file = db->records->file;
    if (record == NULL || file == NULL || file->file == NULL ||
        file->log == NULL)
        goto done;
    rejected_pid = pid + 1;
    UDBRecord_pid_(record, rejected_pid);

    /*
     * A journaled JFile is one persistence pair. A direct record save must
     * close the surviving data stream when its journal disappears, rather
     * than returning early and leaving a half-open pair reusable.
     */
    lost_log = file->log;
    file->log = NULL;
    if (fclose(lost_log) != 0)
        goto done;
    errno = 0;
    save_result = UDBRecord_saveWithDatum_(
        record, Datum_FromCString_("must-not-append"));
    if (save_result != 0 || file->file != NULL || file->log != NULL ||
        errno != EIO) {
        fprintf(stderr, "UDBRecord_saveWithDatum_ accepted or left an incomplete persistence pair open\\n");
        goto done;
    }

    /* Reopening must retain the prior commit and discard the rejected write. */
    UDB_close(db);
    UDB_open(db);
    if (!UDB_isOpen(db))
        goto done;
    restored = UDB_at_(db, pid);
    if (!UDB_isOpen(db) || restored.data == NULL ||
        restored.size != sizeof(baseline) ||
        memcmp(restored.data, baseline, sizeof(baseline)) != 0) {
        fprintf(stderr, "committed record was lost after missing-journal rejection\\n");
        goto done;
    }
    restored = UDB_at_(db, rejected_pid);
    if (!UDB_isOpen(db) || restored.data != NULL || restored.size != 0) {
        fprintf(stderr, "record append survived an incomplete-pair rejection\\n");
        goto done;
    }
    passed = 1;

done:
    UDB_delete(db);
    UDB_free(db);
    return passed;
}

static int test_record_save_rollback_failure_closes_pair(void)
{
    UDB *db = UDB_new();
    UDBRecord *record;
    JFile *file;
    PID_TYPE pid, rejected_pid;
    Datum restored;
    char path[160];
    int path_len, save_result, passed = 0;
    const char baseline[] = "durable-before-record-rollback-failure";

    if (NULL == db)
        return 0;
    path_len = snprintf(path, sizeof(path), "udb_record_rollback_%ld",
        (long)getpid());
    if (path_len < 0 || (size_t)path_len >= sizeof(path))
        goto done;
    UDB_setPath_(db, path);
    UDB_delete(db);
    UDB_open(db);
    if (!UDB_isOpen(db))
        goto done;

    UDB_beginTransaction(db);
    pid = UDB_put_(db, Datum_FromCString_(baseline));
    if (!UDB_isOpen(db) || pid == 0)
        goto done;
    UDB_commitTransaction(db);
    if (!UDB_isOpen(db) || pid == (PID_TYPE)LONG_MAX)
        goto done;

    UDB_beginTransaction(db);
    record = UDBRecords_newRecord(db->records);
    file = db->records->file;
    if (record == NULL || file == NULL || file->file == NULL ||
        file->log == NULL)
        goto done;
    rejected_pid = pid + 1;
    UDBRecord_pid_(record, rejected_pid);

    /*
     * The row header uses three fwrite calls. Fail the first write of the
     * payload transaction, let JFile roll that item back, then fail the
     * outer record rollback's second ftruncate.
     */
    udb_record_failure_stream = file->log;
    udb_record_fail_fwrite_call = 4;
    udb_record_failure_fd = fileno(file->log);
    udb_record_fail_ftruncate_call = 2;
    errno = 0;
    save_result = UDBRecord_saveWithDatum_(
        record, Datum_FromCString_("rejected-uncommitted-record"));
    udb_record_failure_stream = NULL;
    udb_record_fail_fwrite_call = 0;
    udb_record_failure_fd = -1;
    udb_record_fail_ftruncate_call = 0;

    if (save_result != 0 || file->file != NULL || file->log != NULL ||
        errno != EIO) {
        fprintf(stderr, "record rollback failure left a partial data/journal pair open\n");
        goto done;
    }

    /* The incomplete record transaction must not disturb prior committed data. */
    UDB_close(db);
    UDB_open(db);
    if (!UDB_isOpen(db))
        goto done;
    restored = UDB_at_(db, pid);
    if (!UDB_isOpen(db) || restored.data == NULL ||
        restored.size != sizeof(baseline) ||
        memcmp(restored.data, baseline, sizeof(baseline)) != 0) {
        fprintf(stderr, "committed record was lost after rollback failure recovery\n");
        goto done;
    }
    restored = UDB_at_(db, rejected_pid);
    if (!UDB_isOpen(db) || restored.data != NULL || restored.size != 0) {
        fprintf(stderr, "rejected record survived rollback failure recovery\n");
        goto done;
    }
    passed = 1;

done:
    udb_record_failure_stream = NULL;
    udb_record_fail_fwrite_call = 0;
    udb_record_failure_fd = -1;
    udb_record_fail_ftruncate_call = 0;
    UDB_delete(db);
    UDB_free(db);
    return passed;
}
#endif

static int test_free_list_query_closes_incomplete_stream_pair_(
    int operation, int missing_data)
{
    UDB *db = UDB_new();
    JFile *file;
    FILE *lost_stream;
    PID_TYPE pid;
    Datum restored;
    const char baseline[] = "committed-before-free-list-pair-loss";
    char path[160];
    int path_len, passed = 0, query_result = 0;

    if (NULL == db)
        return 0;
    path_len = snprintf(path, sizeof(path), "udb_free_list_pair_%d_%d_%ld",
        missing_data, operation, (long)getpid());
    if (path_len < 0 || (size_t)path_len >= sizeof(path))
        goto done;
    UDB_setPath_(db, path);
    UDB_delete(db);
    UDB_open(db);
    if (!UDB_isOpen(db))
        goto done;

    UDB_beginTransaction(db);
    pid = UDB_put_(db, Datum_FromCString_(baseline));
    if (!UDB_isOpen(db) || pid == 0)
        goto done;
    UDB_commitTransaction(db);
    if (!UDB_isOpen(db))
        goto done;

    file = db->records->file;
    if (file == NULL || file->file == NULL || file->log == NULL)
        goto done;
    lost_stream = missing_data ? file->file : file->log;
    if (missing_data)
        file->file = NULL;
    else
        file->log = NULL;
    if (fclose(lost_stream) != 0)
        goto done;

    errno = 0;
    switch (operation) {
        case 0:
            query_result = UDBRecords_firstEmptyRecordPos(db->records) == 0;
            break;
        case 1:
            query_result = UDBRecords_firstEmptyRecord(db->records) == NULL;
            break;
        case 2:
            query_result = !UDBRecords_firstEmptyRecordPos_(db->records, 0);
            break;
        default:
            goto done;
    }
    if (!query_result || file->file != NULL || file->log != NULL ||
        errno != EIO) {
        fprintf(stderr,
            "free-list query did not close an incomplete stream pair (missing_data=%d operation=%d)\n",
            missing_data, operation);
        goto done;
    }

    UDB_close(db);
    UDB_open(db);
    if (!UDB_isOpen(db))
        goto done;
    restored = UDB_at_(db, pid);
    if (!UDB_isOpen(db) || restored.data == NULL ||
        restored.size != sizeof(baseline) ||
        memcmp(restored.data, baseline, sizeof(baseline)) != 0) {
        fprintf(stderr, "free-list pair failure damaged committed data\n");
        goto done;
    }
    passed = 1;

done:
    UDB_delete(db);
    UDB_free(db);
    return passed;
}

static int test_free_list_queries_reject_both_missing_stream_sides(void)
{
    int operation, missing_data;
    for (missing_data = 0; missing_data <= 1; ++missing_data) {
        for (operation = 0; operation < 3; ++operation) {
            if (!test_free_list_query_closes_incomplete_stream_pair_(
                    operation, missing_data))
                return 0;
        }
    }
    return 1;
}

int main(void)
{
    if (!test_move_short_read_closes_pair()) {
        fprintf(stderr, "move short-read pair-closure regression failed\\n");
        return EXIT_FAILURE;
    }
#ifdef UDB_RECORD_WRITE_TEST_WRAP
    if (!test_move_write_failure_clears_source_cache()) {
        fprintf(stderr, "move write-failure payload-cache regression failed\\n");
        return EXIT_FAILURE;
    }
#endif
#ifdef UDB_RECORD_WRITE_TEST_WRAP
    if (!test_failed_append_invalidates_reused_record_cache()) {
        fprintf(stderr, "failed-append payload-cache regression failed\\n");
        return EXIT_FAILURE;
    }
#endif

    if (!test_startup_rejects_duplicate_unindexed_physical_pids()) {
        fprintf(stderr, "duplicate unindexed physical PID startup regression failed\n");
        return EXIT_FAILURE;
    }

    if (!test_startup_protects_unindexed_physical_pids()) {
        fprintf(stderr, "unindexed physical PID allocator reconciliation regression failed\n");
        return EXIT_FAILURE;
    }

    if (!test_uncommitted_pid_lookup_preserves_database()) {
        fprintf(stderr, "uncommitted PID lookup regression failed\\n");
        return EXIT_FAILURE;
    }

    if (!test_index_read_eof_closes_database()) {
        fprintf(stderr, "index EOF read regression failed\\n");
        return EXIT_FAILURE;
    }
    if (!test_free_list_queries_reject_both_missing_stream_sides()) {
        fprintf(stderr, "free-list queries left a partial persistence pair open\n");
        return EXIT_FAILURE;
    }


    UDB *db = NULL;
    UDB *foreign_db = NULL;
    UDBRecord *record = NULL;
    UDBRecord *clone = NULL;
    UDBRecord *trusted_clone = NULL;
    UDBRecord *probe = NULL;
    UDBRecord *foreign_record = NULL;
    UDBRecord *foreign_source_clone = NULL;
    PID_TYPE foreign_pid = 0;
    PID_TYPE foreign_pid2 = 0;
    PID_TYPE foreign_target_pos = 0;
    unsigned char payload[] = {0x41, 0x00, 0x7f, 0x80, 0xff, 0x5a};
    Datum input = {sizeof(payload), payload};
    Datum invalid = {1, NULL};
    Datum restored;
    PID_TYPE saved_pos;
    long saved_file_end;
    char path[128];
    char foreign_path[128];
    int path_len, foreign_path_len;
    int result = EXIT_FAILURE;

    if (!test_open_rejects_pid_index_payload_pointer()) {
        fprintf(stderr, "payload-header PID-index startup validation regression failed\\n");
        return EXIT_FAILURE;
    }

    if (!test_record_lookup_closes_on_corrupt_chain()) {
        fprintf(stderr, "corrupt-chain record lookup regression failed\\n");
        return EXIT_FAILURE;
    }

    if (!test_remove_rejects_header_shaped_payload()) {
        fprintf(stderr, "payload-header removal boundary regression failed\n");
        return EXIT_FAILURE;
    }

    if (!test_first_empty_pointer_rejects_payload_header()) {
        fprintf(stderr, "payload-header free-list pointer regression failed\n");
        return EXIT_FAILURE;
    }

    if (!test_move_rejects_forward_destination()) {
        fprintf(stderr, "forward-destination move regression failed\\n");
        return EXIT_FAILURE;
    }

    if (!test_move_rejects_unrepresentable_residual_hole()) {
        fprintf(stderr, "unrepresentable residual-hole move regression failed\\n");
        return EXIT_FAILURE;
    }

    if (!test_next_record_at_eof_after_tail_compaction()) {
        fprintf(stderr, "tail-compaction EOF cursor regression failed\\n");
        return EXIT_FAILURE;
    }
    if (!test_compaction_splits_larger_hole()) {
        fprintf(stderr, "larger-hole compaction split regression failed\n");
        return EXIT_FAILURE;
    }

    if (!test_compaction_exact_fit_invalidates_cursor_cache()) {
        fprintf(stderr, "exact-fit compaction cache regression failed\n");
        return EXIT_FAILURE;
    }

    if (!test_append_invalidates_reused_record_cache()) {
        fprintf(stderr, "append record-cache regression failed\\n");
        return EXIT_FAILURE;
    }
    if (!test_cursor_reposition_invalidates_payload_cache()) {
        fprintf(stderr, "cursor reposition payload-cache regression failed\\n");
        return EXIT_FAILURE;
    }
    if (!test_reopen_path_switch_invalidates_record_cache()) {
        fprintf(stderr, "reopened path payload-cache regression failed\\n");
        return EXIT_FAILURE;
    }
    if (!test_file_rebind_invalidates_payload_cache()) {
        fprintf(stderr, "file rebind payload-cache regression failed\\n");
        return EXIT_FAILURE;
    }

    if (!test_public_header_tombstone_clears_cache()) {
        fprintf(stderr, "public tombstone-header cache regression failed\\n");
        return EXIT_FAILURE;
    }

    if (!test_record_after_preserves_caller_payload_cache()) {
        fprintf(stderr, "recordAfter payload-cache alias regression failed\n");
        return EXIT_FAILURE;
    }

    db = UDB_new();
    if (NULL == db) {
        fprintf(stderr, "UDB_new failed\n");
        return EXIT_FAILURE;
    }

    path_len = snprintf(path, sizeof(path), "udb_record_storage_test_%ld",
        (long)getpid());
    if (path_len < 0 || (size_t)path_len >= sizeof(path)) {
        fprintf(stderr, "unable to construct test database path\n");
        goto done;
    }

    UDB_setPath_(db, path);
    /* Public metadata accessors must be safe for absent records/files. */
    {
        UDBRecord null_file_record;

        memset(&null_file_record, 0, sizeof(null_file_record));
        null_file_record.pos = (PID_TYPE)23;
        UDBRecord_setJFile_(NULL, NULL);
        UDBRecord_setPos_(NULL, (PID_TYPE)99);
        UDBRecord_setPosToEnd(NULL);
        UDBRecord_pid_(NULL, (PID_TYPE)99);
        UDBRecord_size_(NULL, (PID_TYPE)99);
        UDBRecord_show(NULL);
        UDBRecord_setPosToEnd(&null_file_record);
        if (UDBRecord_pos(NULL) != 0 || UDBRecord_pid(NULL) != 0 ||
            UDBRecord_size(NULL) != 0 || UDBRecord_isEmpty(NULL) ||
            UDBRecord_totalSize(NULL) != 0 ||
            null_file_record.pos != (PID_TYPE)23) {
            fprintf(stderr, "record metadata accessors were not NULL-safe\n");
            goto done;
        }
    }
    UDB_delete(db);
    UDB_open(db);
    if (!UDB_isOpen(db) || NULL == db->records || NULL == db->records->file) {
        fprintf(stderr, "database record stream did not open\n");
        goto done;
    }

    record = UDBRecord_new();
    if (NULL == record) {
        fprintf(stderr, "UDBRecord allocation failed\n");
        goto done;
    }
    UDBRecord_setJFile_(record, db->records->file);

    /* Exercise the append/write path with binary data, including NUL/high bits. */
    UDB_beginTransaction(db);
    UDBRecord_setPosToEnd(record);
    UDBRecord_pid_(record, (PID_TYPE)77);
    if (!UDB_isOpen(db) || !UDBRecord_saveWithDatum_(record, input)) {
        fprintf(stderr, "binary record append failed\n");
        goto done;
    }
    UDB_commitTransaction(db);
    if (!UDB_isOpen(db)) {
        fprintf(stderr, "record append transaction did not commit\n");
        goto done;
    }

    /* Free-list metadata I/O must preserve an unrelated record cursor. */
    {
        long cursor_pos, cursor_max;

        UDB_beginTransaction(db);
        if (!UDB_isOpen(db)) {
            fprintf(stderr, "free-list cursor fixture transaction did not begin\\n");
            goto done;
        }
        JFile_setPosition_(db->records->file, (long)UDBRecord_pos(record));
        cursor_pos = db->records->file->pos;
        cursor_max = db->records->file->maxPos;

        if (UDBRecords_firstEmptyRecordPos(db->records) != 0 ||
            db->records->file->pos != cursor_pos ||
            db->records->file->maxPos != cursor_max) {
            fprintf(stderr, "free-list metadata read changed the record cursor\\n");
            UDB_close(db);
            goto done;
        }
        if (!UDBRecords_firstEmptyRecordPos_(db->records, 0) ||
            db->records->file->pos != cursor_pos ||
            db->records->file->maxPos != cursor_max) {
            fprintf(stderr, "free-list metadata write changed the record cursor\\n");
            UDB_close(db);
            goto done;
        }
        UDB_commitTransaction(db);
        if (!UDB_isOpen(db)) {
            fprintf(stderr, "free-list cursor fixture transaction failed to commit\\n");
            goto done;
        }
    }

    saved_pos = UDBRecord_pos(record);
    saved_file_end = db->records->file->maxPos;
    if (UDBRecord_totalSize(record) !=
        (PID_TYPE)(sizeof(UDBRecordHeader) + sizeof(payload)) ||
        saved_file_end < 0 || saved_pos >= (PID_TYPE)saved_file_end ||
        !UDBRecord_readHeader(record) ||
        UDBRecord_pid(record) != (PID_TYPE)77 ||
        UDBRecord_size(record) != (PID_TYPE)sizeof(payload)) {
        fprintf(stderr, "record header/size round-trip failed\n");
        goto done;
    }

    restored = UDBRecord_readDatum(record);
    if (restored.data == NULL || restored.size != sizeof(payload) ||
        memcmp(restored.data, payload, sizeof(payload)) != 0) {
        fprintf(stderr, "binary payload round-trip failed\n");
        goto done;
    }

    /*
     * Failed public and trusted header reads must not leave a prior row's
     * cached payload or metadata visible through the caller-owned record.
     */
    clone = UDBRecord_clone(record);
    if (NULL == clone) {
        fprintf(stderr, "unable to clone payload for failed-read regression\n");
        goto done;
    }
    UDBRecord_setPos_(clone,
        saved_pos + sizeof(UDBRecordHeader) + (PID_TYPE)1);
    restored = UDBRecord_readDatum(clone);
    if (restored.data != NULL || restored.size != 0 ||
        NULL == clone->data || clone->data->size != 0 ||
        !UDBRecord_isEmpty(clone) || UDBRecord_pid(clone) != 0 ||
        UDBRecord_size(clone) != 0 || !UDB_isOpen(db)) {
        fprintf(stderr, "failed boundary read retained stale record state\n");
        goto done;
    }

    /* A public failed header read must invalidate a repopulated payload too. */
    UDBRecord_setPos_(clone, saved_pos);
    restored = UDBRecord_readDatum(clone);
    if (restored.data == NULL || restored.size != sizeof(payload) ||
        clone->data == NULL || clone->data->size != sizeof(payload)) {
        fprintf(stderr, "unable to repopulate payload for failed-header regression\n");
        goto done;
    }
    UDBRecord_setPos_(clone,
        saved_pos + sizeof(UDBRecordHeader) + (PID_TYPE)1);
    if (UDBRecord_readHeader(clone) || !UDBRecord_isEmpty(clone) ||
        UDBRecord_pid(clone) != 0 || UDBRecord_size(clone) != 0 ||
        clone->data == NULL || clone->data->size != 0 || !UDB_isOpen(db)) {
        fprintf(stderr, "failed public header read retained stale record payload\n");
        goto done;
    }

    /* Exercise the trusted header reader's short-extent rejection path. */
    UDBRecord_setPos_(clone, saved_pos);
    restored = UDBRecord_readDatum(clone);
    if (restored.data == NULL || restored.size != sizeof(payload) ||
        clone->data == NULL || clone->data->size != sizeof(payload)) {
        fprintf(stderr, "unable to repopulate payload for truncated-header regression\n");
        goto done;
    }
    UDBRecord_setPos_(clone,
        (PID_TYPE)db->records->file->maxPos - (PID_TYPE)1);
    if (UDBRecord_readHeaderAtKnownPosition_(clone) ||
        !UDBRecord_isEmpty(clone) || UDBRecord_pid(clone) != 0 ||
        UDBRecord_size(clone) != 0 || clone->data == NULL ||
        clone->data->size != 0 || !UDB_isOpen(db)) {
        fprintf(stderr, "failed known-position header read retained stale record payload\n");
        goto done;
    }

    UDBRecord_free(clone);
    clone = NULL;

    /* A closed stream is unavailable, not a corrupt record header. */
    {
        UDBRecordHeader saved_header = record->header;
        PID_TYPE saved_record_pos = record->pos;
        long saved_file_pos = db->records->file->pos;
        long saved_file_max = db->records->file->maxPos;

        if (record->data == NULL ||
            UArray_size(record->data) != sizeof(payload)) {
            fprintf(stderr, "closed-stream fixture did not cache its payload\\n");
            goto done;
        }
        UDB_close(db);
        restored = UDBRecord_readDatum(record);
        if (restored.data != NULL || restored.size != 0 ||
            record->header.tag != saved_header.tag ||
            record->header.pid != saved_header.pid ||
            record->header.size != saved_header.size ||
            record->pos != saved_record_pos ||
            record->data == NULL || UArray_size(record->data) != 0 ||
            db->records->file->pos != saved_file_pos ||
            db->records->file->maxPos != saved_file_max) {
            fprintf(stderr, "closed record payload read mutated cached metadata or retained payload\\n");
            goto done;
        }
        if (UDBRecord_readHeader(record) != 0 ||
            record->header.tag != saved_header.tag ||
            record->header.pid != saved_header.pid ||
            record->header.size != saved_header.size ||
            record->pos != saved_record_pos ||
            db->records->file->pos != saved_file_pos ||
            db->records->file->maxPos != saved_file_max) {
            fprintf(stderr, "closed record header read mutated cached state\\n");
            goto done;
        }
        UDB_open(db);
        if (!UDB_isOpen(db) || !UDBRecord_readHeader(record)) {
            fprintf(stderr, "record stream did not recover after closed-header guard\\n");
            goto done;
        }
    }

    /*
     * saveWithDatum_ is append-only in both journaling modes. Allowing a
     * cached live-record position here bypasses the index replacement path.
     */
    {
        size_t log_before = JFile_logSize(db->records->file);
        long max_before = db->records->file->maxPos;
        PID_TYPE pos_before = UDBRecord_pos(record);

        if (UDBRecord_saveWithDatum_(record, input) ||
            JFile_logSize(db->records->file) != log_before ||
            db->records->file->maxPos != max_before ||
            UDBRecord_pos(record) != pos_before) {
            (void)JFile_clipLog(db->records->file);
            fprintf(stderr, "record save accepted a non-append position\n");
            goto done;
        }
    }

    /* A record header writer must never overwrite the offset-zero metadata. */
    {
        UDBRecord metadata_probe;
        size_t journal_before, journal_after;
        long max_before;
        int save_accepted;

        memset(&metadata_probe, 0, sizeof(metadata_probe));
        UDBRecord_setJFile_(&metadata_probe, db->records->file);
        UDBRecord_setPos_(&metadata_probe, 0);
        metadata_probe.header.tag = RECORD_TAG_NORMAL;
        metadata_probe.header.pid = (PID_TYPE)77;
        metadata_probe.header.size = (PID_TYPE)sizeof(payload);
        journal_before = JFile_logSize(db->records->file);
        save_accepted = UDBRecord_saveHeader(&metadata_probe);
        journal_after = JFile_logSize(db->records->file);
        if (save_accepted || journal_after != journal_before) {
            (void)JFile_clipLog(db->records->file);
            fprintf(stderr, "record header writer accepted reserved metadata offset\n");
            goto done;
        }

        /* An append header may start at EOF, but never beyond it. */
        max_before = db->records->file->maxPos;
        UDBRecord_setPos_(&metadata_probe, (PID_TYPE)max_before + (PID_TYPE)1);
        journal_before = JFile_logSize(db->records->file);
        save_accepted = UDBRecord_saveHeader(&metadata_probe);
        journal_after = JFile_logSize(db->records->file);
        if (save_accepted || journal_after != journal_before ||
            db->records->file->maxPos != max_before) {
            (void)JFile_clipLog(db->records->file);
            fprintf(stderr, "record header writer accepted a position past EOF\n");
            goto done;
        }
    }

    /* Payload reads must not trust a stale cached size or PID. */
    record->header.pid = 0;
    record->header.size = 1;
    restored = UDBRecord_readDatum(record);
    if (restored.data == NULL || restored.size != sizeof(payload) ||
        UDBRecord_pid(record) != 77 ||
        UDBRecord_size(record) != sizeof(payload) ||
        memcmp(restored.data, payload, sizeof(payload)) != 0) {
        fprintf(stderr, "record payload read trusted stale header size\n");
        goto done;
    }

    /*
     * Advancing a sequential cursor must derive its offset from the persisted
     * header, not the public record object's possibly stale cache.
     */
    {
        UDBRecord *cursor = UDBRecords_recordAtPos_(db->records, saved_pos);

        if (NULL == cursor) {
            fprintf(stderr, "unable to position record cursor for stale-header regression\n");
            goto done;
        }
        cursor->header.pid = 0;
        cursor->header.size = 1;
        if (UDBRecords_nextRecord(db->records) != NULL ||
            NULL == db->records->file->file ||
            UDBRecord_pid(cursor) != (PID_TYPE)77 ||
            UDBRecord_size(cursor) != (PID_TYPE)sizeof(payload)) {
            fprintf(stderr, "record cursor trusted stale cached extent\n");
            goto done;
        }
    }

    /* A physical move must not trust a caller-modified cached extent. */
    {
        int move_accepted;

        if (JFile_logSize(db->records->file) != 0) {
            fprintf(stderr, "record move stale-header fixture had a pending journal\\n");
            goto done;
        }
        record->header.pid = 0;
        record->header.size = 1;
        move_accepted = UDBRecord_moveToPos_(record, saved_pos + 1);
        if (JFile_clipLog(db->records->file) != 0) {
            fprintf(stderr, "unable to discard uncommitted record-move fixture\\n");
            goto done;
        }
        clearerr(db->records->file->file);
        if (move_accepted) {
            fprintf(stderr, "record move trusted stale cached size\\n");
            goto done;
        }
        if (!UDBRecord_readHeader(record) ||
            UDBRecord_pid(record) != (PID_TYPE)77 ||
            UDBRecord_size(record) != (PID_TYPE)sizeof(payload)) {
            fprintf(stderr, "record move failure did not retain persisted metadata\\n");
            goto done;
        }
        restored = UDBRecord_readDatum(record);
        if (restored.data == NULL || restored.size != sizeof(payload) ||
            memcmp(restored.data, payload, sizeof(payload)) != 0) {
            fprintf(stderr, "record move failure damaged the source payload\\n");
            goto done;
        }
    }

    /*
     * Even bytes that decode as a valid record header cannot make offset zero
     * a physical row: that location is reserved for free-list metadata.
     */
    {
        FILE *data_file = db->records->file->file;
        unsigned char saved_prefix[sizeof(UDBRecordHeader)];
        UDBRecordHeader forged_header;
        UDBRecord metadata_probe = {0};
        long old_pos = db->records->file->pos;
        long old_max = db->records->file->maxPos;
        int forged_header_accepted = 0;
        int restore_ok = 1;

        if (fseek(data_file, 0, SEEK_SET) != 0 ||
            fread(saved_prefix, sizeof(saved_prefix), 1, data_file) != 1) {
            fprintf(stderr, "unable to save offset-zero bytes for reader regression\n");
            goto done;
        }
        memset(&forged_header, 0, sizeof(forged_header));
        forged_header.tag = RECORD_TAG_EMPTY;
        forged_header.pid = (PID_TYPE)1;
        forged_header.size = 0;

        if (fseek(data_file, 0, SEEK_SET) != 0 ||
            fwrite(&forged_header, sizeof(forged_header), 1, data_file) != 1 ||
            fflush(data_file) != 0) {
            restore_ok = 0;
            if (fseek(data_file, 0, SEEK_SET) == 0 &&
                fwrite(saved_prefix, sizeof(saved_prefix), 1, data_file) == 1 &&
                fflush(data_file) == 0)
                restore_ok = 1;
            clearerr(data_file);
            db->records->file->pos = old_pos;
            db->records->file->maxPos = old_max;
            fprintf(stderr, "unable to craft offset-zero reader fixture\n");
            if (!restore_ok)
                fprintf(stderr, "unable to restore offset-zero reader fixture\n");
            goto done;
        }

        UDBRecord_setJFile_(&metadata_probe, db->records->file);
        UDBRecord_setPos_(&metadata_probe, (PID_TYPE)0);
        forged_header_accepted = UDBRecord_readHeader(&metadata_probe);

        if (fseek(data_file, 0, SEEK_SET) != 0 ||
            fwrite(saved_prefix, sizeof(saved_prefix), 1, data_file) != 1 ||
            fflush(data_file) != 0) {
            clearerr(data_file);
            db->records->file->pos = old_pos;
            db->records->file->maxPos = old_max;
            fprintf(stderr, "unable to restore offset-zero bytes after reader regression\n");
            goto done;
        }
        clearerr(data_file);
        db->records->file->pos = old_pos;
        db->records->file->maxPos = old_max;
        if (forged_header_accepted) {
            fprintf(stderr, "record reader accepted offset-zero metadata as a physical row\n");
            goto done;
        }
    }

    /*
     * Offset zero stores free-list metadata, not a physical record. Craft
     * metadata/header bytes that would otherwise decode as a valid EMPTY row.
     */
    {
        FILE *data_file = db->records->file->file;
        PID_TYPE saved_empty_pos, forged_empty_pos = (PID_TYPE)1;
        UDBRecordHeader saved_header, forged_header;
        int forged_lookup_accepted = 0;
        int restore_ok = 1;

        if (fseek(data_file, 0, SEEK_SET) != 0 ||
            fread(&saved_empty_pos, sizeof(saved_empty_pos), 1, data_file) != 1 ||
            fseek(data_file, (long)saved_pos, SEEK_SET) != 0 ||
            fread(&saved_header, sizeof(saved_header), 1, data_file) != 1) {
            fprintf(stderr, "unable to save record metadata for boundary test\n");
            goto done;
        }
        memset(&forged_header, 0, sizeof(forged_header));
        forged_header.tag = RECORD_TAG_EMPTY;
        forged_header.pid = (PID_TYPE)1;
        forged_header.size = (PID_TYPE)1;

        if (fseek(data_file, (long)saved_pos, SEEK_SET) != 0 ||
            fwrite(&forged_header, sizeof(forged_header), 1, data_file) != 1 ||
            fseek(data_file, 0, SEEK_SET) != 0 ||
            fwrite(&forged_empty_pos, sizeof(forged_empty_pos), 1, data_file) != 1 ||
            fflush(data_file) != 0) {
            if (fseek(data_file, (long)saved_pos, SEEK_SET) != 0 ||
                fwrite(&saved_header, sizeof(saved_header), 1, data_file) != 1)
                restore_ok = 0;
            if (fseek(data_file, 0, SEEK_SET) != 0 ||
                fwrite(&saved_empty_pos, sizeof(saved_empty_pos), 1, data_file) != 1)
                restore_ok = 0;
            if (fflush(data_file) != 0)
                restore_ok = 0;
            clearerr(data_file);
            fprintf(stderr, "unable to craft record metadata boundary fixture\n");
            if (!restore_ok)
                fprintf(stderr, "unable to restore record metadata boundary fixture\n");
            goto done;
        }

        forged_lookup_accepted =
            UDBRecords_recordAtPos_(db->records, (PID_TYPE)0) != NULL;

        /* Restore disk state before asserting so later cases see an intact DB. */
        if (fseek(data_file, (long)saved_pos, SEEK_SET) != 0 ||
            fwrite(&saved_header, sizeof(saved_header), 1, data_file) != 1 ||
            fseek(data_file, 0, SEEK_SET) != 0 ||
            fwrite(&saved_empty_pos, sizeof(saved_empty_pos), 1, data_file) != 1 ||
            fflush(data_file) != 0) {
            clearerr(data_file);
            fprintf(stderr, "unable to restore record metadata after boundary test\n");
            goto done;
        }
        clearerr(data_file);
        if (forged_lookup_accepted) {
            fprintf(stderr, "record cursor accepted metadata offset as a physical row\n");
            goto done;
        }
        if (UDBRecords_recordAtPos_(db->records, saved_pos) == NULL ||
            UDBRecord_pid(db->records->record) != (PID_TYPE)77) {
            fprintf(stderr, "record cursor did not recover after metadata boundary rejection\n");
            goto done;
        }
    }

    /* A clone owns a distinct payload buffer and safely rejects NULL. */
    if (UDBRecord_clone(NULL) != NULL) {
        fprintf(stderr, "UDBRecord clone accepted a NULL source\n");
        goto done;
    }
    clone = UDBRecord_clone(record);
    if (NULL == clone) {
        fprintf(stderr, "UDBRecord clone allocation failed\n");
        goto done;
    }
    if (clone == record) {
        clone = NULL;
        fprintf(stderr, "UDBRecord clone returned the source object\n");
        goto done;
    }
    if (clone->data == record->data) {
        /* Keep the regression failure from double-freeing a shallow clone. */
        clone->data = NULL;
        UDBRecord_free(clone);
        clone = NULL;
        fprintf(stderr, "UDBRecord clone aliased the source payload\n");
        goto done;
    }
    if (clone->file != record->file || clone->pos != record->pos ||
        clone->header.tag != record->header.tag ||
        clone->header.pid != record->header.pid ||
        clone->header.size != record->header.size ||
        NULL == clone->data || clone->data->itemSize != 1 ||
        clone->data->size != sizeof(payload) ||
        NULL == UArray_bytes(clone->data) ||
        memcmp(UArray_bytes(clone->data), payload, sizeof(payload)) != 0) {
        fprintf(stderr, "UDBRecord clone did not preserve metadata and payload\n");
        goto done;
    }
    UDBRecord_free(clone);
    clone = NULL;
    restored = UDBRecord_readDatum(record);
    if (restored.data == NULL || restored.size != sizeof(payload) ||
        memcmp(restored.data, payload, sizeof(payload)) != 0) {
        fprintf(stderr, "freeing a record clone damaged the source payload\n");
        goto done;
    }

    /* Offset zero stores free-list metadata, never a physical record. */
    if (UDBRecord_moveToPos_(record, 0) ||
        !UDBRecord_readHeader(record) ||
        UDBRecord_pid(record) != (PID_TYPE)77 ||
        UDBRecord_size(record) != (PID_TYPE)sizeof(payload)) {
        fprintf(stderr, "record move accepted reserved metadata offset\n");
        goto done;
    }

    /* Invalid inputs and out-of-file moves must fail without changing bytes. */
    if (UDBRecord_saveWithDatum_(record, invalid) ||
        UDBRecord_moveToPos_(record, (PID_TYPE)saved_file_end)) {
        fprintf(stderr, "invalid write or out-of-range move was accepted\n");
        goto done;
    }
    restored = UDBRecord_readDatum(record);
    if (restored.data == NULL || restored.size != sizeof(payload) ||
        memcmp(restored.data, payload, sizeof(payload)) != 0) {
        fprintf(stderr, "rejected operation damaged the record payload\n");
        goto done;
    }

    /* A partial trailing header is rejected before any header read is attempted. */
    probe = UDBRecord_new();
    if (NULL == probe) {
        fprintf(stderr, "UDBRecord probe allocation failed\n");
        goto done;
    }
    UDBRecord_setJFile_(probe, db->records->file);
    UDBRecord_setPos_(probe, (PID_TYPE)(saved_file_end - 1));
    if (UDBRecord_readHeader(probe) || !UDBRecord_isEmpty(probe)) {
        fprintf(stderr, "truncated record header was accepted\n");
        goto done;
    }

    /* Refuse to remove a truncated trailing record header. */
    if (UDBRecord_remove(probe) ||
        db->records->file->maxPos != saved_file_end) {
        fprintf(stderr, "removal accepted a truncated record position\n");
        goto done;
    }

    /* Removal must ignore stale cached PID/size and invalidate cached payloads. */
    clone = UDBRecord_clone(record);
    trusted_clone = UDBRecord_clone(record);
    if (clone == NULL || trusted_clone == NULL) {
        fprintf(stderr, "unable to clone payload for tombstone-header regressions\n");
        goto done;
    }
    record->header.pid = 0;
    record->header.size = 0;
    UDB_beginTransaction(db);
    if (!UDBRecord_remove(record)) {
        fprintf(stderr, "record tombstone write failed\n");
        goto done;
    }
    if (record->data == NULL || UArray_size(record->data) != 0) {
        fprintf(stderr, "record removal retained tombstoned payload bytes\n");
        goto done;
    }
    UDB_commitTransaction(db);
    if (!UDB_isOpen(db) || !UDBRecord_readHeader(record) ||
        !UDBRecord_isEmpty(record) || UDBRecord_pid(record) != 77 ||
        UDBRecord_size(record) != sizeof(payload) || record->data == NULL ||
        UArray_size(record->data) != 0) {
        fprintf(stderr, "record tombstone did not preserve metadata or clear payload\n");
        goto done;
    }

    if (!UDBRecord_readHeader(clone) || !UDBRecord_isEmpty(clone) ||
        UDBRecord_pid(clone) != 77 || UDBRecord_size(clone) != sizeof(payload) ||
        clone->data == NULL || UArray_size(clone->data) != 0) {
        fprintf(stderr, "UDBRecord_readHeader exposed tombstoned payload\n");
        goto done;
    }
    UDBRecord_free(clone);
    clone = NULL;

    if (!UDBRecord_readHeaderAtKnownPosition_(trusted_clone) ||
        !UDBRecord_isEmpty(trusted_clone) ||
        UDBRecord_pid(trusted_clone) != 77 ||
        UDBRecord_size(trusted_clone) != sizeof(payload) ||
        trusted_clone->data == NULL || UArray_size(trusted_clone->data) != 0) {
        fprintf(stderr, "trusted header reader exposed tombstoned payload\n");
        goto done;
    }
    UDBRecord_free(trusted_clone);
    trusted_clone = NULL;

    restored = UDBRecord_readDatum(record);
    if (restored.data != NULL || restored.size != 0 ||
        !UDBRecord_isEmpty(record) ||
        (record->data && UArray_size(record->data) != 0) ||
        !UDB_isOpen(db)) {
        fprintf(stderr, "UDBRecord_readDatum exposed a tombstoned payload\n");
        goto done;
    }

    /*
     * UDBRecords record cursors are scoped to one JFile. A foreign record
     * must never be interpreted at the same byte offset in this database,
     * or tombstoned through the other database's file handle.
     */
    foreign_db = UDB_new();
    if (NULL == foreign_db) {
        fprintf(stderr, "foreign UDB allocation failed\n");
        goto done;
    }
    foreign_path_len = snprintf(foreign_path, sizeof(foreign_path),
        "udb_record_storage_foreign_%ld", (long)getpid());
    if (foreign_path_len < 0 ||
        (size_t)foreign_path_len >= sizeof(foreign_path)) {
        fprintf(stderr, "unable to construct foreign database path\n");
        goto done;
    }
    UDB_setPath_(foreign_db, foreign_path);
    UDB_delete(foreign_db);
    UDB_open(foreign_db);
    if (!UDB_isOpen(foreign_db)) {
        fprintf(stderr, "foreign UDB open failed\n");
        goto done;
    }
    {
        unsigned char foreign_payload = 0x7b;
        Datum foreign_datum = {1, &foreign_payload};
        UDB_beginTransaction(foreign_db);
        foreign_pid = UDB_put_(foreign_db, foreign_datum);
        if (!UDB_isOpen(foreign_db) || foreign_pid == 0) {
            fprintf(stderr, "foreign UDB fixture append failed\n");
            goto done;
        }
        UDB_commitTransaction(foreign_db);
        if (!UDB_isOpen(foreign_db)) {
            fprintf(stderr, "foreign UDB fixture commit failed\n");
            goto done;
        }
    }
    UDB_beginTransaction(foreign_db);
    foreign_pid2 = UDB_put_(foreign_db, Datum_FromCString_("occupied-destination"));
    if (!UDB_isOpen(foreign_db) || foreign_pid2 == 0) {
        fprintf(stderr, "occupied destination fixture append failed\n");
        goto done;
    }
    UDB_commitTransaction(foreign_db);
    {
        Datum destination_value = UDB_at_(foreign_db, foreign_pid2);
        if (!UDB_isOpen(foreign_db) || destination_value.data == NULL ||
            destination_value.size != sizeof("occupied-destination") ||
            memcmp(destination_value.data, "occupied-destination",
                sizeof("occupied-destination")) != 0) {
            fprintf(stderr, "occupied destination fixture commit failed\n");
            goto done;
        }
    }

    foreign_record = UDBRecords_firstRecord(foreign_db->records);
    if (NULL == foreign_record || foreign_record->file != foreign_db->records->file ||
        UDBRecord_size(foreign_record) != 1 || UDBRecord_isEmpty(foreign_record)) {
        fprintf(stderr, "foreign UDB record fixture was not readable\n");
        goto done;
    }

    /* A record move must not overwrite a different live record. */
    foreign_source_clone = UDBRecord_clone(foreign_record);
    if (NULL == foreign_source_clone) {
        fprintf(stderr, "unable to clone source for occupied-destination regression\n");
        goto done;
    }
    {
        UDBRecord *target_record =
            UDBRecords_recordAfter_(foreign_db->records, foreign_record);
        if (NULL == target_record || UDBRecord_isEmpty(target_record)) {
            fprintf(stderr, "occupied destination record was not readable\n");
            goto done;
        }
        foreign_target_pos = UDBRecord_pos(target_record);
    }
    UDB_beginTransaction(foreign_db);
    if (UDBRecord_moveToPos_(foreign_source_clone, foreign_target_pos)) {
        fprintf(stderr, "record move overwrote an occupied destination\n");
        goto done;
    }
    UDB_commitTransaction(foreign_db);
    {
        Datum first_value = UDB_at_(foreign_db, foreign_pid);
        if (!UDB_isOpen(foreign_db) || !UDB_isOpen(db) ||
            first_value.data == NULL || first_value.size != 1 ||
            first_value.data[0] != 0x7b) {
            fprintf(stderr, "source row changed after rejected move\n");
            goto done;
        }
    }
    {
        /* UDB_at_ reuses the records cursor buffer, so read/check serially. */
        Datum destination_value = UDB_at_(foreign_db, foreign_pid2);
        if (!UDB_isOpen(foreign_db) || !UDB_isOpen(db) ||
            destination_value.data == NULL ||
            destination_value.size != sizeof("occupied-destination") ||
            memcmp(destination_value.data, "occupied-destination",
                sizeof("occupied-destination")) != 0) {
            fprintf(stderr, "occupied destination row changed after rejected move\n");
            goto done;
        }
    }
    /* Keep the original foreign row stable while the shared cursor advances. */
    foreign_record = foreign_source_clone;
    foreign_source_clone = NULL;

    /* The foreign record ends inside this DB's longer record payload. */
    if (UDBRecords_recordAfter_(db->records, foreign_record) != NULL ||
        !UDB_isOpen(db)) {
        fprintf(stderr, "UDBRecords_recordAfter_ accepted a foreign record file\n");
        goto done;
    }

    /* Make the foreign file writable so a missing owner guard is observable. */
    UDB_beginTransaction(foreign_db);
    if (UDBRecords_removeRecord_(db->records, foreign_record) != 0 ||
        !UDBRecord_readHeader(foreign_record) ||
        UDBRecord_isEmpty(foreign_record)) {
        fprintf(stderr, "UDBRecords_removeRecord_ mutated a foreign record\n");
        goto done;
    }
    UDB_commitTransaction(foreign_db);
    if (!UDB_isOpen(foreign_db) || !UDB_isOpen(db)) {
        fprintf(stderr, "cross-store record rejection damaged a database\n");
        goto done;
    }

    /* Invalid EOF metadata must not hand out the previous shared cursor. */
    {
        PID_TYPE saved_record_pos = db->records->record->pos;
        long saved_file_pos = db->records->file->pos;
        long saved_max_pos = db->records->file->maxPos;

        size_t log_before_invalid_extent = JFile_logSize(db->records->file);
        PID_TYPE saved_first_empty = db->records->firstEmptyPos;

        db->records->file->maxPos = -1;
        if (UDBRecords_newRecord(db->records) != NULL ||
            db->records->record->pos != saved_record_pos ||
            db->records->file->pos != saved_file_pos) {
            db->records->file->maxPos = saved_max_pos;
            fprintf(stderr, "UDBRecords_newRecord accepted a negative maxPos\n");
            goto done;
        }
        if (UDBRecords_firstEmptyRecordPos_(db->records, 0) ||
            JFile_logSize(db->records->file) != log_before_invalid_extent ||
            db->records->file->pos != saved_file_pos ||
            db->records->file->maxPos != -1 ||
            db->records->firstEmptyPos != saved_first_empty) {
            db->records->file->maxPos = saved_max_pos;
            fprintf(stderr, "UDBRecords_firstEmptyRecordPos_ accepted a negative maxPos\n");
            goto done;
        }
        db->records->file->maxPos = (long)sizeof(PID_TYPE) - 1;
        log_before_invalid_extent = JFile_logSize(db->records->file);
        if (UDBRecords_firstEmptyRecordPos_(db->records, 0) ||
            JFile_logSize(db->records->file) != log_before_invalid_extent ||
            db->records->file->pos != saved_file_pos ||
            db->records->file->maxPos != (long)sizeof(PID_TYPE) - 1 ||
            db->records->firstEmptyPos != saved_first_empty) {
            db->records->file->maxPos = saved_max_pos;
            fprintf(stderr, "UDBRecords_firstEmptyRecordPos_ accepted a truncated metadata extent\n");
            goto done;
        }
        db->records->file->maxPos = saved_max_pos;
        if (UDBRecords_newRecord(db->records) != db->records->record ||
            db->records->record->pos != (PID_TYPE)saved_max_pos) {
            fprintf(stderr, "UDBRecords_newRecord failed at a valid EOF\n");
            goto done;
        }
    }

#ifdef UDB_RECORD_WRITE_TEST_WRAP
    if (!test_record_header_mutators_reject_missing_data_stream()) {
        fprintf(stderr, "UDB record header mutators left a partial stream pair open\n");
        goto done;
    }
    if (!test_record_header_save_failure_restores_cache_and_cursor()) {
        fprintf(stderr, "UDB record header-save rollback regression failed\\n");
        goto done;
    }
    if (!test_record_save_rollback_failure_closes_pair()) {
        fprintf(stderr, "UDB record rollback failure did not close the complete persistence pair\n");
        goto done;
    }
    if (!test_record_save_rejects_incomplete_pair()) {
        fprintf(stderr, "UDB record save did not close an incomplete persistence pair\\n");
        goto done;
    }
#endif
    result = EXIT_SUCCESS;
    puts("udb record storage test passed");

done:
    if (foreign_source_clone) UDBRecord_free(foreign_source_clone);
    if (foreign_record && (!foreign_db || foreign_record != foreign_db->records->record))
        UDBRecord_free(foreign_record);
    if (clone) UDBRecord_free(clone);
    if (trusted_clone) UDBRecord_free(trusted_clone);
    if (probe) UDBRecord_free(probe);
    if (record) UDBRecord_free(record);
    UDB_delete(foreign_db);
    UDB_free(foreign_db);
    UDB_delete(db);
    UDB_free(db);
    return result;
}
