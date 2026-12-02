#include "UDB.h"

#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <unistd.h>

static int has_value(UDB *db, PID_TYPE pid, const char *expected)
{
    Datum value = UDB_at_(db, pid);
    size_t expected_size = strlen(expected) + 1;

    return value.data != NULL && value.size == expected_size &&
        memcmp(value.data, expected, expected_size) == 0;
}

static int test_tail_truncate_safety(void)
{
    UDB *db = UDB_new();
    PID_TYPE pid = 0;
    PID_TYPE tail_pos;
    long original_max;
    char path[128];
    int path_len;
    int result = 0;

    if (NULL == db) {
        fprintf(stderr, "UDB_new failed for tail truncation test\n");
        return 0;
    }
    path_len = snprintf(path, sizeof(path), "udb_tail_truncate_test_%ld",
        (long)getpid());
    if (path_len < 0 || (size_t)path_len >= sizeof(path)) {
        fprintf(stderr, "unable to construct tail truncation test path\n");
        goto done;
    }

    UDB_setPath_(db, path);
    UDB_delete(db);
    UDB_open(db);
    if (!UDB_isOpen(db)) {
        fprintf(stderr, "tail truncation database did not open\n");
        goto done;
    }

    UDB_beginTransaction(db);
    pid = UDB_put_(db, Datum_FromCString_("live-tail"));
    if (pid == 0 || !UDB_isOpen(db)) {
        fprintf(stderr, "tail truncation fixture append failed\n");
        goto done;
    }
    tail_pos = db->records->record->pos;
    UDB_commitTransaction(db);
    if (!UDB_isOpen(db) || tail_pos < (PID_TYPE)sizeof(PID_TYPE)) {
        fprintf(stderr, "tail truncation fixture commit failed\n");
        goto done;
    }
    original_max = db->records->file->maxPos;

    if (UDBRecords_truncate_(db->records, (off_t)tail_pos) ||
        db->records->file->maxPos != original_max ||
        !UDB_isOpen(db) || !has_value(db, pid, "live-tail")) {
        fprintf(stderr, "record suffix truncation accepted a live row\n");
        goto done;
    }
    if (UDBRecords_truncate_(db->records, (off_t)(tail_pos + 1)) ||
        db->records->file->maxPos != original_max ||
        !UDB_isOpen(db) || !has_value(db, pid, "live-tail")) {
        fprintf(stderr, "record suffix truncation accepted an interior offset\n");
        goto done;
    }

    UDB_beginTransaction(db);
    UDB_removeAt_(db, pid);
    UDB_commitTransaction(db);
    if (!UDB_isOpen(db) ||
        UDBRecords_firstEmptyRecordPos(db->records) != tail_pos) {
        fprintf(stderr, "tail truncation fixture did not publish the free-list pointer\n");
        goto done;
    }
    if (UDBRecords_truncate_(db->records, (off_t)tail_pos) ||
        db->records->file->maxPos != original_max || !UDB_isOpen(db)) {
        fprintf(stderr, "record suffix truncation ignored the persisted free-list pointer\n");
        goto done;
    }

    UDB_beginTransaction(db);
    if (!UDBRecords_firstEmptyRecordPos_(db->records, 0) ||
        UDBRecords_truncate_(db->records, (off_t)tail_pos) ||
        db->records->file->maxPos != original_max || !UDB_isOpen(db)) {
        fprintf(stderr, "record suffix truncation accepted uncommitted metadata\n");
        goto done;
    }
    UDB_commitTransaction(db);
    if (!UDB_isOpen(db) ||
        UDBRecords_firstEmptyRecordPos(db->records) != 0 ||
        !UDBRecords_truncate_(db->records, (off_t)tail_pos) ||
        db->records->file->maxPos != (long)tail_pos) {
        fprintf(stderr, "record suffix truncation rejected a cleared empty tail\n");
        goto done;
    }

    UDB_close(db);
    UDB_open(db);
    if (!UDB_isOpen(db) || db->records->file->maxPos != (long)tail_pos ||
        UDB_at_(db, pid).data != NULL) {
        fprintf(stderr, "empty-tail truncation did not survive reopen\n");
        goto done;
    }

    result = 1;
    puts("udb tail truncation safety passed");

done:
    UDB_delete(db);
    UDB_free(db);
    return result;
}

static int test_record_move_requires_journal(void)
{
    UDB *db = UDB_new();
    UDBRecord *source = NULL;
    UDBRecord *clone = NULL;
    UDBRecord *hole = NULL;
    PID_TYPE hole_pid = 0;
    PID_TYPE source_pid = 0;
    PID_TYPE hole_pos = 0;
    PID_TYPE source_pos = 0;
    size_t log_before;
    char path[128];
    int path_len;
    int result = 0;

    if (NULL == db) {
        fprintf(stderr, "UDB_new failed for journaled move test\n");
        return 0;
    }
    path_len = snprintf(path, sizeof(path), "udb_move_journal_test_%ld",
        (long)getpid());
    if (path_len < 0 || (size_t)path_len >= sizeof(path)) {
        fprintf(stderr, "unable to construct journaled move test path\n");
        goto done;
    }

    UDB_setPath_(db, path);
    UDB_delete(db);
    UDB_open(db);
    if (!UDB_isOpen(db)) {
        fprintf(stderr, "journaled move test database did not open\n");
        goto done;
    }

    UDB_beginTransaction(db);
    hole_pid = UDB_put_(db,
        Datum_FromCString_("large-hole-payload-0123456789"));
    if (hole_pid == 0 || !UDB_isOpen(db)) {
        fprintf(stderr, "journaled move hole fixture failed\n");
        goto done;
    }
    hole_pos = db->records->record->pos;
    source_pid = UDB_put_(db, Datum_FromCString_("x"));
    if (source_pid == 0 || !UDB_isOpen(db)) {
        fprintf(stderr, "journaled move source fixture failed\n");
        goto done;
    }
    source_pos = db->records->record->pos;
    UDB_commitTransaction(db);
    if (!UDB_isOpen(db) || hole_pos >= source_pos) {
        fprintf(stderr, "journaled move fixtures did not commit in physical order\n");
        goto done;
    }

    UDB_beginTransaction(db);
    UDB_removeAt_(db, hole_pid);
    UDB_commitTransaction(db);
    if (!UDB_isOpen(db) ||
        UDBRecords_firstEmptyRecordPos(db->records) != hole_pos) {
        fprintf(stderr, "journaled move destination hole was not published\n");
        goto done;
    }

    source = UDBRecords_recordAtPos_(db->records, source_pos);
    if (NULL == source || UDBRecord_isEmpty(source)) {
        fprintf(stderr, "journaled move source row was not readable\n");
        goto done;
    }
    clone = UDBRecord_clone(source);
    if (NULL == clone) {
        fprintf(stderr, "journaled move source clone failed\n");
        goto done;
    }
    log_before = JFile_logSize(db->records->file);
    if (UDBRecord_moveToPos_(clone, hole_pos) ||
        JFile_logSize(db->records->file) != log_before ||
        !UDB_isOpen(db)) {
        fprintf(stderr, "record move wrote outside a durable journal transaction\n");
        goto done;
    }

    hole = UDBRecords_recordAtPos_(db->records, hole_pos);
    if (NULL == hole || !UDBRecord_isEmpty(hole) ||
        !has_value(db, source_pid, "x") || !UDB_isOpen(db)) {
        fprintf(stderr, "rejected unjournaled move changed source or destination\n");
        goto done;
    }

    result = 1;
    puts("udb record move journal guard passed");

done:
    if (clone)
        UDBRecord_free(clone);
    UDB_delete(db);
    UDB_free(db);
    return result;
}

static int test_record_move_rejects_empty_source(void)
{
    UDB *db = UDB_new();
    UDBRecord *source = NULL;
    UDBRecord *clone = NULL;
    UDBRecord *destination = NULL;
    PID_TYPE destination_pid = 0;
    PID_TYPE source_pid = 0;
    PID_TYPE destination_pos = 0;
    PID_TYPE source_pos = 0;
    size_t log_before;
    char path[128];
    int path_len;
    int result = 0;

    if (NULL == db) {
        fprintf(stderr, "UDB_new failed for empty-source move test\n");
        return 0;
    }
    path_len = snprintf(path, sizeof(path), "udb_move_empty_source_test_%ld",
        (long)getpid());
    if (path_len < 0 || (size_t)path_len >= sizeof(path)) {
        fprintf(stderr, "unable to construct empty-source move test path\n");
        goto done;
    }

    UDB_setPath_(db, path);
    UDB_delete(db);
    UDB_open(db);
    if (!UDB_isOpen(db)) {
        fprintf(stderr, "empty-source move database did not open\n");
        goto done;
    }

    UDB_beginTransaction(db);
    destination_pid = UDB_put_(db,
        Datum_FromCString_("large-empty-destination-payload-for-move"));
    if (destination_pid == 0 || !UDB_isOpen(db)) {
        fprintf(stderr, "empty-source move destination fixture failed\n");
        goto done;
    }
    destination_pos = UDBRecord_pos(db->records->record);
    source_pid = UDB_put_(db, Datum_FromCString_("tiny"));
    if (source_pid == 0 || !UDB_isOpen(db)) {
        fprintf(stderr, "empty-source move source fixture failed\n");
        goto done;
    }
    source_pos = UDBRecord_pos(db->records->record);
    UDB_commitTransaction(db);
    if (!UDB_isOpen(db) || source_pos <= destination_pos) {
        fprintf(stderr, "empty-source move fixtures did not commit in physical order\n");
        goto done;
    }

    UDB_beginTransaction(db);
    UDB_removeAt_(db, destination_pid);
    UDB_removeAt_(db, source_pid);
    UDB_commitTransaction(db);
    if (!UDB_isOpen(db) ||
        UDBRecords_firstEmptyRecordPos(db->records) != destination_pos) {
        fprintf(stderr, "empty-source move rows were not published as free extents\n");
        goto done;
    }

    source = UDBRecords_recordAtPos_(db->records, source_pos);
    if (NULL == source || !UDBRecord_isEmpty(source)) {
        fprintf(stderr, "empty-source move source tombstone is unavailable\n");
        goto done;
    }
    clone = UDBRecord_clone(source);
    if (NULL == clone) {
        fprintf(stderr, "empty-source move source clone failed\n");
        goto done;
    }

    UDB_beginTransaction(db);
    if (!db->withinTransaction ||
        !UDBRecords_firstEmptyRecordPos_(db->records, source_pos)) {
        fprintf(stderr, "empty-source move could not prepare journal metadata\n");
        goto done;
    }
    log_before = JFile_logSize(db->records->file);
    if (log_before == 0 || UDBRecord_moveToPos_(clone, destination_pos) ||
        JFile_logSize(db->records->file) != log_before || !UDB_isOpen(db)) {
        fprintf(stderr, "record move accepted an empty source row\n");
        goto done;
    }

    destination = UDBRecords_recordAtPos_(db->records, destination_pos);
    if (NULL == destination || !UDBRecord_isEmpty(destination) ||
        !UDB_isOpen(db)) {
        fprintf(stderr, "empty-source move changed its destination hole\n");
        goto done;
    }
    source = UDBRecords_recordAtPos_(db->records, source_pos);
    if (NULL == source || !UDBRecord_isEmpty(source) || !UDB_isOpen(db)) {
        fprintf(stderr, "empty-source move changed its source tombstone\n");
        goto done;
    }

    UDB_close(db);
    UDB_open(db);
    if (!UDB_isOpen(db) ||
        UDBRecords_firstEmptyRecordPos(db->records) != destination_pos ||
        UDB_at_(db, destination_pid).data != NULL ||
        UDB_at_(db, source_pid).data != NULL) {
        fprintf(stderr, "empty-source move rejection did not survive recovery\n");
        goto done;
    }

    result = 1;
    puts("udb record move empty-source guard passed");

done:
    if (clone)
        UDBRecord_free(clone);
    UDB_delete(db);
    UDB_free(db);
    return result;
}


static int test_truncated_payload_read_closes_database(void)
{
    UDB *db = UDB_new();
    UDBRecord *record;
    Datum value;
    PID_TYPE pid, record_pos;
    char path[128];
    int path_len, fd = -1, result = 0;
    off_t truncated_size, physical_size = -1;
    struct stat physical_stat;
    int physical_stat_result = -1;
    const char payload[] = "payload-must-not-be-mistaken-for-an-empty-record";

    if (NULL == db)
        return 0;
    path_len = snprintf(path, sizeof(path), "udb_short_payload_read_%ld",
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
    if (pid == 0 || !UDB_isOpen(db))
        goto done;
    record_pos = UDBRecord_pos(db->records->record);
    UDB_commitTransaction(db);
    if (!UDB_isOpen(db) || !has_value(db, pid, payload) ||
        record_pos > (PID_TYPE)LONG_MAX -
            sizeof(UDBRecordHeader) - sizeof(payload))
        goto done;

    /*
     * The successful read above may leave payload bytes in stdio's input
     * buffer. Discard that buffer before changing the file through another fd,
     * otherwise the following read can return stale bytes after ftruncate().
     */
    if (fseek(db->records->file->file, 0, SEEK_END) != 0)
        goto done;

    /* Truncate after open so JFile's cached committed extent is stale. */
    truncated_size = (off_t)record_pos +
        (off_t)sizeof(UDBRecordHeader) + (off_t)strlen(payload) - 1;
    fd = open(db->records->file->path, O_WRONLY);
    if (fd < 0 || ftruncate(fd, truncated_size) != 0)
        goto done;
    close(fd);
    fd = -1;
    physical_stat_result = stat(db->records->file->path, &physical_stat);
    if (physical_stat_result == 0)
        physical_size = physical_stat.st_size;

    record = UDBRecords_recordAtPos_(db->records, record_pos);
    if (NULL == record)
        goto done;
    errno = 0;
    value = UDBRecord_readDatum(record);
    if (value.data != NULL || value.size != 0 ||
        db->records->file->file != NULL ||
        db->records->file->log != NULL || errno != EIO) {
        fprintf(stderr, "short payload read returned an empty value without closing the database\n");
        fprintf(stderr,
            "short-read diagnostic: value=%p size=%lu data_stream=%p journal_stream=%p "
            "errno=%d header_tag=%d header_pid=%lu header_size=%lu record_pos=%lu "
            "maxPos=%ld logical_pos=%ld truncated_size=%lld physical_size=%lld stat=%d "
            "stream_error=%d stream_eof=%d\\n",
            value.data, (unsigned long)value.size,
            (void *)db->records->file->file, (void *)db->records->file->log,
            errno, record->header.tag, (unsigned long)record->header.pid,
            (unsigned long)record->header.size, (unsigned long)record_pos,
            db->records->file->maxPos, db->records->file->pos,
            (long long)truncated_size, (long long)physical_size,
            physical_stat_result,
            db->records->file->file ? ferror(db->records->file->file) : -1,
            db->records->file->file ? feof(db->records->file->file) : -1);
        goto done;
    }
    if (UDB_isOpen(db)) {
        fprintf(stderr, "database remained open after a truncated committed payload\n");
        goto done;
    }

    result = 1;
    puts("udb short payload read failure closed the persistence pair");

done:
    if (fd >= 0)
        close(fd);
    UDB_delete(db);
    UDB_free(db);
    return result;
}


static int test_records_readiness_closes_incomplete_pair_(int missing_data)
{
    UDB *db = UDB_new();
    JFile *file;
    FILE *lost_stream;
    PID_TYPE pid;
    char path[144];
    int path_len, close_result, result = 0;
    const char payload[] = "committed-before-records-readiness-failure";

    if (NULL == db)
        return 0;
    path_len = snprintf(path, sizeof(path), "udb_records_readiness_%d_%ld",
        missing_data, (long)getpid());
    if (path_len < 0 || (size_t)path_len >= sizeof(path))
        goto done;
    UDB_setPath_(db, path);
    UDB_delete(db);
    UDB_open(db);
    if (!UDB_isOpen(db))
        goto done;

    UDB_beginTransaction(db);
    pid = UDB_put_(db, Datum_FromCString_(payload));
    if (pid == 0 || !UDB_isOpen(db))
        goto done;
    UDB_commitTransaction(db);
    if (!UDB_isOpen(db) || !has_value(db, pid, payload))
        goto done;

    file = db->records->file;
    if (file == NULL || file->file == NULL || file->log == NULL)
        goto done;
    lost_stream = missing_data ? file->file : file->log;
    if (missing_data)
        file->file = NULL;
    else
        file->log = NULL;
    close_result = fclose(lost_stream);
    if (close_result != 0)
        goto done;

    /*
     * Truncation's readiness guard runs before its later dirty-journal check.
     * It must therefore validate and close the surviving half itself.
     */
    errno = 0;
    if (UDBRecords_truncate_(db->records, (off_t)sizeof(PID_TYPE)) ||
        file->file != NULL || file->log != NULL || errno != EIO) {
        fprintf(stderr, "records readiness left a partial stream pair open\n");
        goto done;
    }

    UDB_close(db);
    UDB_open(db);
    if (!UDB_isOpen(db) || !has_value(db, pid, payload)) {
        fprintf(stderr, "records readiness failure damaged committed data\n");
        goto done;
    }
    result = 1;

done:
    UDB_delete(db);
    UDB_free(db);
    return result;
}

static int test_records_readiness_closes_both_missing_stream_cases(void)
{
    return test_records_readiness_closes_incomplete_pair_(1) &&
        test_records_readiness_closes_incomplete_pair_(0);
}


static int test_record_read_closes_incomplete_pair_(
    int missing_data, int read_header)
{
    UDB *db = UDB_new();
    UDBRecord *record;
    JFile *file;
    FILE *lost_stream;
    PID_TYPE pid, record_pos;
    Datum value;
    char path[160];
    int path_len, close_result, read_result = 0, result = 0;
    const char payload[] = "record-read-before-incomplete-pair";

    if (NULL == db)
        return 0;
    path_len = snprintf(path, sizeof(path), "udb_record_read_pair_%d_%d_%ld",
        missing_data, read_header, (long)getpid());
    if (path_len < 0 || (size_t)path_len >= sizeof(path))
        goto done;
    UDB_setPath_(db, path);
    UDB_delete(db);
    UDB_open(db);
    if (!UDB_isOpen(db))
        goto done;

    UDB_beginTransaction(db);
    pid = UDB_put_(db, Datum_FromCString_(payload));
    if (pid == 0 || !UDB_isOpen(db))
        goto done;
    record_pos = UDBRecord_pos(db->records->record);
    UDB_commitTransaction(db);
    if (!UDB_isOpen(db) || record_pos == 0 || !has_value(db, pid, payload))
        goto done;

    record = UDBRecords_recordAtPos_(db->records, record_pos);
    file = db->records->file;
    if (record == NULL || file == NULL || file->file == NULL || file->log == NULL)
        goto done;

    lost_stream = missing_data ? file->file : file->log;
    if (missing_data)
        file->file = NULL;
    else
        file->log = NULL;
    close_result = fclose(lost_stream);
    if (close_result != 0)
        goto done;

    errno = 0;
    if (read_header) {
        read_result = UDBRecord_readHeader(record);
        if (read_result != 0) {
            fprintf(stderr, "record header read accepted an incomplete persistence pair\n");
            goto done;
        }
    } else {
        value = UDBRecord_readDatum(record);
        if (value.data != NULL || value.size != 0) {
            fprintf(stderr, "record payload read accepted an incomplete persistence pair\n");
            goto done;
        }
    }
    if (file->file != NULL || file->log != NULL || errno != EIO) {
        fprintf(stderr, "record read left a partial stream pair open (data=%d journal=%d errno=%d)\n",
            file->file != NULL, file->log != NULL, errno);
        goto done;
    }

    UDB_close(db);
    UDB_open(db);
    if (!UDB_isOpen(db) || !has_value(db, pid, payload)) {
        fprintf(stderr, "committed record was lost after record-read failure\n");
        goto done;
    }
    result = 1;

done:
    UDB_delete(db);
    UDB_free(db);
    return result;
}

static int test_record_read_apis_close_incomplete_pairs(void)
{
    int missing_data, read_header;

    for (missing_data = 0; missing_data <= 1; ++missing_data) {
        for (read_header = 0; read_header <= 1; ++read_header) {
            if (!test_record_read_closes_incomplete_pair_(
                    missing_data, read_header))
                return 0;
        }
    }
    return 1;
}


static int test_records_cursor_closes_incomplete_pair_(
    int missing_data, int operation)
{
    UDB *db = UDB_new();
    JFile *file;
    FILE *lost_stream;
    UDBRecord *record_result = NULL;
    PID_TYPE pid, record_pos;
    char path[160];
    int path_len, close_result, result = 0;
    const char payload[] = "committed-before-cursor-readiness-failure";

    if (NULL == db)
        return 0;
    path_len = snprintf(path, sizeof(path), "udb_cursor_pair_%d_%d_%ld",
        missing_data, operation, (long)getpid());
    if (path_len < 0 || (size_t)path_len >= sizeof(path))
        goto done;
    UDB_setPath_(db, path);
    UDB_delete(db);
    UDB_open(db);
    if (!UDB_isOpen(db))
        goto done;

    UDB_beginTransaction(db);
    pid = UDB_put_(db, Datum_FromCString_(payload));
    if (pid == 0 || !UDB_isOpen(db))
        goto done;
    record_pos = UDBRecord_pos(db->records->record);
    UDB_commitTransaction(db);
    if (!UDB_isOpen(db) || record_pos == 0 || !has_value(db, pid, payload))
        goto done;
    if (NULL == UDBRecords_recordAtPos_(db->records, record_pos))
        goto done;

    file = db->records->file;
    if (file == NULL || file->file == NULL || file->log == NULL)
        goto done;
    lost_stream = missing_data ? file->file : file->log;
    if (missing_data)
        file->file = NULL;
    else
        file->log = NULL;
    close_result = fclose(lost_stream);
    if (close_result != 0)
        goto done;

    errno = 0;
    switch (operation) {
    case 0:
        record_result = UDBRecords_firstRecord(db->records);
        break;
    case 1:
        record_result = UDBRecords_newRecord(db->records);
        break;
    case 2:
        record_result = UDBRecords_nextRecord(db->records);
        break;
    default:
        goto done;
    }
    if (record_result != NULL || file->file != NULL || file->log != NULL ||
        errno != EIO) {
        fprintf(stderr, "records cursor left an incomplete persistence pair open (op=%d data=%d journal=%d errno=%d)\n",
            operation, file->file != NULL, file->log != NULL, errno);
        goto done;
    }

    UDB_close(db);
    UDB_open(db);
    if (!UDB_isOpen(db) || !has_value(db, pid, payload)) {
        fprintf(stderr, "records cursor failure damaged committed data\n");
        goto done;
    }
    result = 1;

done:
    UDB_delete(db);
    UDB_free(db);
    return result;
}

static int test_records_cursor_closes_incomplete_pairs(void)
{
    int missing_data, operation;

    for (missing_data = 0; missing_data <= 1; ++missing_data) {
        for (operation = 0; operation <= 2; ++operation) {
            if (!test_records_cursor_closes_incomplete_pair_(
                    missing_data, operation))
                return 0;
        }
    }
    return 1;
}

int main(void)
{
    UDB empty_db = {0};
    UDB *db = NULL;
    Datum invalid;
    PID_TYPE pid = 0;
    char path[128];
    int path_len;
    int result = EXIT_FAILURE;

    /* Public diagnostic helpers must tolerate absent/uninitialized databases. */
    UDB_show(NULL);
    UDB_showIndex(NULL);
    UDB_show(&empty_db);
    UDB_showIndex(&empty_db);

    db = UDB_new();
    if (NULL == db) {
        fprintf(stderr, "UDB_new failed\n");
        return EXIT_FAILURE;
    }
    path_len = snprintf(path, sizeof(path), "udb_record_api_test_%ld",
        (long)getpid());
    if (path_len < 0 || (size_t)path_len >= sizeof(path)) {
        fprintf(stderr, "unable to construct test database path\n");
        goto done;
    }

    UDB_setPath_(db, path);
    /*
     * Updating both journal paths is atomic: if either basename cannot be
     * derived, neither live path may change.
     */
    {
        char index_log_before[256];
        char records_log_before[256];
        char *records_path;
        int index_len, records_len;

        if (NULL == db->index || NULL == db->records ||
            NULL == db->index->file || NULL == db->records->file ||
            NULL == db->index->file->logPath ||
            NULL == db->records->file->logPath) {
            fprintf(stderr, "database journal paths were not initialized\n");
            goto done;
        }
        index_len = snprintf(index_log_before, sizeof(index_log_before), "%s",
            db->index->file->logPath);
        records_len = snprintf(records_log_before, sizeof(records_log_before), "%s",
            db->records->file->logPath);
        if (index_len < 0 || (size_t)index_len >= sizeof(index_log_before) ||
            records_len < 0 || (size_t)records_len >= sizeof(records_log_before)) {
            fprintf(stderr, "database journal paths exceeded test buffers\n");
            goto done;
        }

        records_path = db->records->file->path;
        db->records->file->path = "";
        UDB_setLogPath_(db, "unused-test-log-dir");
        db->records->file->path = records_path;

        if (strcmp(db->index->file->logPath, index_log_before) != 0 ||
            strcmp(db->records->file->logPath, records_log_before) != 0) {
            fprintf(stderr, "database log paths changed after a failed staged update\n");
            goto done;
        }
    }
    UDB_delete(db);
    UDB_open(db);
    if (!UDB_isOpen(db)) {
        fprintf(stderr, "database did not open\n");
        goto done;
    }

    /* Writes and PID reservations are transaction-only operations. */
    invalid.size = 1;
    invalid.data = NULL;
    if (UDB_allocPid(db) != 0 ||
        UDB_put_(db, Datum_FromCString_("outside-transaction")) != 0 ||
        !UDB_isOpen(db)) {
        fprintf(stderr, "write was accepted outside a transaction\n");
        goto done;
    }

    UDB_beginTransaction(db);
    if (!UDB_isOpen(db) || UDB_put_(db, invalid) != 0 ||
        !UDB_isOpen(db)) {
        fprintf(stderr, "invalid datum was not rejected without poisoning the transaction\n");
        goto done;
    }
    pid = UDB_put_(db, Datum_FromCString_("first-value"));
    if (pid == 0 || !UDB_isOpen(db)) {
        fprintf(stderr, "valid append failed after invalid datum rejection\n");
        goto done;
    }
    UDB_commitTransaction(db);
    if (!UDB_isOpen(db) || !has_value(db, pid, "first-value")) {
        fprintf(stderr, "appended record did not persist\n");
        goto done;
    }

    UDB_beginTransaction(db);
    UDB_at_put_(db, pid, Datum_FromCString_("updated-value"));
    if (!UDB_isOpen(db)) {
        fprintf(stderr, "record replacement failed\n");
        goto done;
    }
    UDB_commitTransaction(db);
    if (!UDB_isOpen(db) || !has_value(db, pid, "updated-value")) {
        fprintf(stderr, "replacement value did not persist\n");
        goto done;
    }

    UDB_beginTransaction(db);
    UDB_removeAt_(db, pid);
    if (!UDB_isOpen(db)) {
        fprintf(stderr, "record removal failed\n");
        goto done;
    }
    UDB_commitTransaction(db);
    if (!UDB_isOpen(db) || UDB_at_(db, pid).data != NULL) {
        fprintf(stderr, "removed record remained readable\n");
        goto done;
    }

    UDB_close(db);
    UDB_open(db);
    if (!UDB_isOpen(db) || UDB_at_(db, pid).data != NULL) {
        fprintf(stderr, "removed record reappeared after reopen\n");
        goto done;
    }

    if (!test_tail_truncate_safety())
        goto done;

    if (!test_record_move_requires_journal())
        goto done;

    if (!test_record_move_rejects_empty_source())
        goto done;

    if (!test_truncated_payload_read_closes_database())
        goto done;

    if (!test_records_readiness_closes_both_missing_stream_cases())
        goto done;

    if (!test_record_read_apis_close_incomplete_pairs())
        goto done;

    if (!test_records_cursor_closes_incomplete_pairs())
        goto done;

    result = EXIT_SUCCESS;

done:
    UDB_delete(db);
    UDB_free(db);
    return result;
}
