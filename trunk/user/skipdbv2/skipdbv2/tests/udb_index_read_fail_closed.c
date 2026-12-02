#include "UDB.h"

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

static FILE *target_ftell_stream;
static int fail_target_ftell_once;
static unsigned int successful_ftells_before_failure;
static FILE *target_fseek_stream;
static int fail_target_fseek_once;

long __real_ftell(FILE *stream);
int __real_fseek(FILE *stream, long offset, int whence);

int __wrap_fseek(FILE *stream, long offset, int whence)
{
    if (stream == target_fseek_stream && fail_target_fseek_once) {
        fail_target_fseek_once = 0;
        errno = EIO;
        return -1;
    }
    return __real_fseek(stream, offset, whence);
}

long __wrap_ftell(FILE *stream)
{
    if (stream == target_ftell_stream && fail_target_ftell_once) {
        if (successful_ftells_before_failure > 0) {
            --successful_ftells_before_failure;
            return __real_ftell(stream);
        }
        fail_target_ftell_once = 0;
        errno = EIO;
        return -1;
    }
    return __real_ftell(stream);
}

static int value_is(UDB *db, PID_TYPE pid, const char *expected)
{
    Datum value = UDB_at_(db, pid);
    size_t expected_size = strlen(expected) + 1;

    return value.data != NULL && value.size == expected_size &&
        memcmp(value.data, expected, expected_size) == 0;
}

static int parent_recovers_after_stream_error(UDB *db, FILE **stream_slot,
    PID_TYPE pid, const char *payload, const char *label)
{
    FILE *stream;
    unsigned char probe = 0;
    int fd;

    if (db == NULL || stream_slot == NULL || (stream = *stream_slot) == NULL) {
        fprintf(stderr, "%s journal stream is unavailable before injection\\n",
            label);
        return 0;
    }
    if (fseek(stream, 0, SEEK_END) != 0 ||
        (fd = fileno(stream)) < 0 || close(fd) != 0) {
        fprintf(stderr, "could not prepare %s journal FILE error fault\\n",
            label);
        return 0;
    }

    errno = 0;
    if (fread(&probe, 1, 1, stream) != 0 || !ferror(stream) ||
        !db->isOpen || *stream_slot != stream) {
        fprintf(stderr, "%s journal FILE fault did not retain its stdio error\\n",
            label);
        return 0;
    }
    if (UDB_isOpen(db) || db->isOpen || *stream_slot != NULL ||
        db->index->file->file != NULL || db->index->file->log != NULL ||
        db->records->file->file != NULL || db->records->file->log != NULL ||
        db->commitMarker.file != NULL) {
        fprintf(stderr,
            "UDB status accepted a failed %s journal stream with a pending stdio error\\n",
            label);
        return 0;
    }

    UDB_open(db);
    if (!UDB_isOpen(db) || !value_is(db, pid, payload)) {
        fprintf(stderr, "database did not recover after %s journal stream error\\n",
            label);
        return 0;
    }
    return 1;
}

int main(void)
{
    static const char payload[] = "index-read-must-fail-closed";
    UDB *db = UDB_new();
    PID_TYPE pid = 0;
    PID_TYPE empty_pid = 0;
    char path[160];
    int path_len;
    int result = EXIT_FAILURE;
    Datum failed_read;

    if (NULL == db) {
        fprintf(stderr, "UDB allocation failed\n");
        return EXIT_FAILURE;
    }

    path_len = snprintf(path, sizeof(path), "udb_index_read_fail_closed_%ld",
        (long)getpid());
    if (path_len < 0 || (size_t)path_len >= sizeof(path)) {
        fprintf(stderr, "test database path overflow\n");
        goto done;
    }

    UDB_setPath_(db, path);
    UDB_delete(db);
    UDB_open(db);
    if (!UDB_isOpen(db)) {
        fprintf(stderr, "test database failed to open\n");
        goto done;
    }

    UDB_beginTransaction(db);
    pid = UDB_put_(db, Datum_FromCString_(payload));
    if (pid == 0 || !UDB_isOpen(db)) {
        fprintf(stderr, "test record append failed\n");
        goto done;
    }
    {
        Datum empty_value;
        empty_value.size = 0;
        empty_value.data = NULL;
        /* The empty row exercises UDB_at_'s second header read. */
        if ((empty_pid = UDB_put_(db, empty_value)) == 0 || !UDB_isOpen(db)) {
            fprintf(stderr, "zero-length test record append failed\n");
            goto done;
        }
    }
    UDB_commitTransaction(db);
    if (!UDB_isOpen(db) || !value_is(db, pid, payload)) {
        fprintf(stderr, "test record did not commit\n");
        goto done;
    }

    if (NULL == db->index || NULL == db->index->file ||
        NULL == db->index->file->file || NULL == db->records ||
        NULL == db->records->file || NULL == db->records->file->file) {
        fprintf(stderr, "test database streams are unavailable before injection\n");
        goto done;
    }

    /*
     * JFile_fread succeeds in reading the index slot, then fails its ftell.
     * JFile closes the index JFile streams; UDB must close the companion data
     * stream and commit marker rather than report the PID as merely absent.
     */
    target_ftell_stream = db->index->file->file;
    fail_target_ftell_once = 1;
    errno = 0;
    failed_read = UDB_at_(db, pid);
    target_ftell_stream = NULL;

    if (fail_target_ftell_once || failed_read.data != NULL ||
        UDB_isOpen(db) || db->index->file->file != NULL ||
        db->records->file->file != NULL) {
        fprintf(stderr,
            "index ftell failure did not close the parent database\n");
        goto done;
    }

    UDB_open(db);
    if (!UDB_isOpen(db) || !value_is(db, pid, payload)) {
        fprintf(stderr, "database did not recover the committed value after index read failure\n");
        goto done;
    }

    /*
     * The first record-header read succeeds, while UDB_at_'s second read
     * loses its post-read ftell. For an empty datum, the old code saw neither
     * ferror (the stream was already closed) nor a positive size with NULL
     * data, and incorrectly left the parent database open.
     */
    target_ftell_stream = db->records->file->file;
    successful_ftells_before_failure = 1;
    fail_target_ftell_once = 1;
    errno = 0;
    failed_read = UDB_at_(db, empty_pid);
    target_ftell_stream = NULL;
    successful_ftells_before_failure = 0;

    if (fail_target_ftell_once || failed_read.data != NULL ||
        UDB_isOpen(db) || db->records->file->file != NULL) {
        fprintf(stderr,
            "zero-length record read ftell failure did not close the parent database\n");
        goto done;
    }

    UDB_open(db);
    if (!UDB_isOpen(db) || !value_is(db, pid, payload)) {
        fprintf(stderr, "database did not recover after zero-length record read failure\n");
        goto done;
    }
    {
        Datum empty_value = UDB_at_(db, empty_pid);
        if (!UDB_isOpen(db) || empty_value.size != 0) {
            fprintf(stderr, "committed zero-length value was not readable after recovery\n");
            goto done;
        }
    }

    /*
     * Free-list scans and mapping updates also inspect FILE flags after a PID
     * lookup. They must return failure, not dereference a stream that JFile
     * closed after its post-read ftell failed.
     */
    target_ftell_stream = db->index->file->file;
    fail_target_ftell_once = 1;
    errno = 0;
    if (UDBIndex_findHoles(db->index) != 0 || fail_target_ftell_once ||
        db->index->file->file != NULL) {
        fprintf(stderr, "PID free-list scan did not fail safely after index ftell error\n");
        goto done;
    }
    target_ftell_stream = NULL;
    UDB_close(db);
    UDB_open(db);
    if (!UDB_isOpen(db) || !value_is(db, pid, payload)) {
        fprintf(stderr, "database did not recover after free-list scan failure\n");
        goto done;
    }

    {
        PID_TYPE mapped_pos = UDBIndex_posForPid_(db->index, pid);
        int set_result;
        if (mapped_pos == 0) {
            fprintf(stderr, "PID mapping was unavailable before update fault injection\n");
            goto done;
        }
        UDB_beginTransaction(db);
        target_ftell_stream = db->index->file->file;
        fail_target_ftell_once = 1;
        errno = 0;
        set_result = UDBIndex_setPos_forPid_(db->index, mapped_pos, pid);
        target_ftell_stream = NULL;
        if (set_result != 0 || fail_target_ftell_once ||
            db->index->file->file != NULL) {
            fprintf(stderr, "PID mapping update dereferenced or accepted a closed index stream\n");
            goto done;
        }
    }
    UDB_close(db);
    UDB_open(db);
    if (!UDB_isOpen(db) || !value_is(db, pid, payload)) {
        fprintf(stderr, "database did not recover after PID mapping update failure\n");
        goto done;
    }

    /*
     * A failed fseek need not set the FILE error indicator. JFile_fread must
     * therefore close the coupled data/journal streams rather than let UDB
     * mistake a failed index lookup for an absent PID.
     */
    target_fseek_stream = db->index->file->file;
    fail_target_fseek_once = 1;
    errno = 0;
    failed_read = UDB_at_(db, pid);
    target_fseek_stream = NULL;
    if (fail_target_fseek_once || failed_read.data != NULL ||
        UDB_isOpen(db) || db->index->file->file != NULL ||
        db->records->file->file != NULL) {
        fprintf(stderr, "index fseek failure did not close the parent database\n");
        goto done;
    }

    UDB_open(db);
    if (!UDB_isOpen(db) || !value_is(db, pid, payload)) {
        fprintf(stderr, "database did not recover after index fseek failure\n");
        goto done;
    }

    UDB_close(db);
    UDB_open(db);
    if (!UDB_isOpen(db) || !value_is(db, pid, payload)) {
        fprintf(stderr, "committed value did not survive a second reopen\n");
        goto done;
    }

    /*
     * The public UDBRecords cursor can close only its own JFile after a
     * position-query failure. The parent UDB must not keep reporting an open
     * transaction or leave its other streams/commit marker live.
     */
    UDB_beginTransaction(db);
    if (!db->withinTransaction || !UDB_isOpen(db)) {
        fprintf(stderr, "test transaction failed to start before public cursor fault injection\\n");
        goto done;
    }
    target_ftell_stream = db->records->file->file;
    fail_target_ftell_once = 1;
    errno = 0;
    if (UDBRecords_firstRecord(db->records) != NULL ||
        fail_target_ftell_once || db->records->file->file != NULL) {
        fprintf(stderr, "public record cursor did not hit injected ftell failure\\n");
        goto done;
    }
    target_ftell_stream = NULL;
    if (UDB_allocPid(db) != 0 || db->isOpen || db->withinTransaction ||
        db->index->file->file != NULL || db->index->file->log != NULL ||
        db->records->file->log != NULL || db->commitMarker.file != NULL) {
        fprintf(stderr, "transaction API left a stale open parent after cursor I/O failure\\n");
        goto done;
    }
    UDB_open(db);
    if (!UDB_isOpen(db) || !value_is(db, pid, payload)) {
        fprintf(stderr, "database did not recover after public cursor failure\\n");
        goto done;
    }

    /* The status query itself must also reconcile a broken sub-object stream. */
    target_ftell_stream = db->records->file->file;
    fail_target_ftell_once = 1;
    errno = 0;
    if (UDBRecords_firstRecord(db->records) != NULL ||
        fail_target_ftell_once || db->records->file->file != NULL) {
        fprintf(stderr, "public record cursor did not hit second ftell injection\\n");
        goto done;
    }
    target_ftell_stream = NULL;
    if (UDB_nextPid(db) != 0 || db->isOpen || db->index->file->file != NULL ||
        db->index->file->log != NULL || db->records->file->log != NULL ||
        db->commitMarker.file != NULL) {
        fprintf(stderr, "UDB_nextPid left the parent open after a sub-object I/O failure\\n");
        goto done;
    }
    UDB_open(db);
    if (!UDB_isOpen(db) || !value_is(db, pid, payload)) {
        fprintf(stderr, "database did not recover after UDB_isOpen reconciliation\\n");
        goto done;
    }

    /*
     * The transaction predicate is used by mutators that may be called while
     * no transaction is active. It must still reconcile a failed child stream
     * instead of leaving the parent falsely open.
     */
    JFile_setPosition_(db->records->file, 0);
    target_ftell_stream = db->records->file->file;
    fail_target_ftell_once = 1;
    errno = 0;
    {
        PID_TYPE record_probe = 0;
        if (JFile_fread(db->records->file, &record_probe,
                sizeof(record_probe), 1) != 0 ||
            fail_target_ftell_once || db->records->file->file != NULL ||
            db->records->file->log != NULL || !db->isOpen) {
            fprintf(stderr, "non-transactional records fault did not isolate the child JFile\n");
            goto done;
        }
    }
    target_ftell_stream = NULL;
    if (UDB_allocPid(db) != 0 || db->isOpen || db->withinTransaction ||
        db->index->file->file != NULL || db->index->file->log != NULL ||
        db->records->file->log != NULL || db->commitMarker.file != NULL) {
        fprintf(stderr, "UDB_allocPid left a stale parent after non-transactional I/O failure\n");
        goto done;
    }
    UDB_open(db);
    if (!UDB_isOpen(db) || !value_is(db, pid, payload)) {
        fprintf(stderr, "database did not recover after non-transactional status reconciliation\n");
        goto done;
    }

    /*
     * Commit is also a public lifecycle boundary. A low-level records read can
     * close one JFile while the UDB transaction flag is still set; commit
     * must reconcile before pre-committing the healthy sibling journal.
     */
    UDB_beginTransaction(db);
    if (!db->withinTransaction || !UDB_isOpen(db)) {
        fprintf(stderr, "test transaction failed to start before commit fault injection\n");
        goto done;
    }
    JFile_setPosition_(db->records->file, 0);
    target_ftell_stream = db->records->file->file;
    fail_target_ftell_once = 1;
    errno = 0;
    {
        PID_TYPE record_probe = 0;
        if (JFile_fread(db->records->file, &record_probe,
                sizeof(record_probe), 1) != 0 ||
            fail_target_ftell_once || db->records->file->file != NULL ||
            db->records->file->log != NULL || !db->isOpen ||
            !db->withinTransaction || db->index->file->file == NULL ||
            db->index->file->log == NULL) {
            fprintf(stderr, "commit fault injection did not isolate the records JFile\n");
            goto done;
        }
    }
    target_ftell_stream = NULL;
    UDB_commitTransaction(db);
    if (db->isOpen || db->withinTransaction ||
        db->index->file->file != NULL || db->index->file->log != NULL ||
        db->records->file->log != NULL || db->commitMarker.file != NULL) {
        fprintf(stderr, "UDB_commitTransaction left a stale parent after records I/O failure\n");
        goto done;
    }
    UDB_open(db);
    if (!UDB_isOpen(db) || !value_is(db, pid, payload)) {
        fprintf(stderr, "database did not recover after transaction commit reconciliation\n");
        goto done;
    }

    /*
     * Compaction can return normally when there are no holes. It must still
     * reconcile an index JFile that a low-level read closed independently.
     */
    JFile_setPosition_(db->index->file, 0);
    target_ftell_stream = db->index->file->file;
    fail_target_ftell_once = 1;
    errno = 0;
    {
        PID_TYPE probe = 0;
        if (JFile_fread(db->index->file, &probe, sizeof(probe), 1) != 0 ||
            fail_target_ftell_once || db->index->file->file != NULL ||
            db->index->file->log != NULL || !db->isOpen ||
            db->records->file->file == NULL) {
            fprintf(stderr, "direct PID-index stream fault did not isolate the child JFile\n");
            goto done;
        }
    }
    target_ftell_stream = NULL;
    (void)UDB_compactStep(db);
    if (db->isOpen || db->withinTransaction ||
        db->records->file->file != NULL || db->records->file->log != NULL ||
        db->commitMarker.file != NULL) {
        fprintf(stderr, "UDB_compactStep left a stale parent after PID-index I/O failure\n");
        goto done;
    }
    UDB_open(db);
    if (!UDB_isOpen(db) || !value_is(db, pid, payload)) {
        fprintf(stderr, "database did not recover after compaction status reconciliation\n");
        goto done;
    }

    /*
     * A tombstoned PID has a valid zero index mapping, so its lookup normally
     * returns "missing" without reading the records file. If that sibling
     * JFile has already failed closed, the parent still must be reconciled.
     */
    UDB_beginTransaction(db);
    UDB_removeAt_(db, empty_pid);
    if (!db->withinTransaction || !UDB_isOpen(db)) {
        fprintf(stderr, "zero-length PID removal failed before stale-parent test\n");
        goto done;
    }
    UDB_commitTransaction(db);
    if (!UDB_isOpen(db)) {
        fprintf(stderr, "zero-length PID removal did not commit\n");
        goto done;
    }
    {
        Datum removed = UDB_at_(db, empty_pid);
        if (!UDB_isOpen(db) || removed.data != NULL || removed.size != 0) {
            fprintf(stderr, "removed PID did not become a normal missing lookup\n");
            goto done;
        }
    }

    JFile_setPosition_(db->records->file, 0);
    target_ftell_stream = db->records->file->file;
    fail_target_ftell_once = 1;
    errno = 0;
    {
        PID_TYPE record_probe = 0;
        if (JFile_fread(db->records->file, &record_probe,
                sizeof(record_probe), 1) != 0 ||
            fail_target_ftell_once || db->records->file->file != NULL ||
            db->records->file->log != NULL || !db->isOpen ||
            db->index->file->file == NULL || db->index->file->log == NULL) {
            fprintf(stderr, "direct records stream fault did not isolate the child JFile\n");
            goto done;
        }
    }
    target_ftell_stream = NULL;
    {
        Datum missing = UDB_at_(db, empty_pid);
        if (missing.data != NULL || missing.size != 0 || db->isOpen ||
            db->withinTransaction || db->index->file->file != NULL ||
            db->index->file->log != NULL || db->records->file->log != NULL ||
            db->commitMarker.file != NULL) {
            fprintf(stderr, "missing PID lookup left a stale parent after records I/O failure\n");
            goto done;
        }
    }
    UDB_open(db);
    if (!UDB_isOpen(db) || !value_is(db, pid, payload)) {
        fprintf(stderr, "database did not recover after missing PID stream reconciliation\n");
        goto done;
    }
    {
        Datum missing = UDB_at_(db, empty_pid);
        if (!UDB_isOpen(db) || missing.data != NULL || missing.size != 0) {
            fprintf(stderr, "removed PID was resurrected after records stream recovery\n");
            goto done;
        }
    }

    /*
     * UDB_open is itself a recovery boundary. A low-level JFile failure can
     * close one child while leaving the parent's cached isOpen flag set.
     * Reopen must reconcile that stale flag rather than return early.
     */
    JFile_setPosition_(db->records->file, 0);
    target_ftell_stream = db->records->file->file;
    fail_target_ftell_once = 1;
    errno = 0;
    {
        PID_TYPE reopen_probe = 0;
        if (JFile_fread(db->records->file, &reopen_probe,
                sizeof(reopen_probe), 1) != 0 ||
            fail_target_ftell_once || db->records->file->file != NULL ||
            db->records->file->log != NULL) {
            fprintf(stderr, "direct reopen fault did not close the records JFile\n");
            goto done;
        }
    }
    target_ftell_stream = NULL;
    if (!db->isOpen) {
        fprintf(stderr, "direct reopen fixture did not retain the stale parent flag\n");
        goto done;
    }
    UDB_open(db);
    if (!UDB_isOpen(db) || !value_is(db, pid, payload)) {
        fprintf(stderr, "UDB_open did not reconcile and recover a failed records JFile\n");
        goto done;
    }

    /*
     * The commit marker is part of the coordinated persistence unit too.
     * Losing its FILE must make the parent report closed, even if both data
     * and journal pairs are still healthy.
     */
    UDBCommitMarker_close(&db->commitMarker);
    if (db->commitMarker.file != NULL || !db->isOpen ||
        db->index->file->file == NULL || db->records->file->file == NULL) {
        fprintf(stderr, "commit-marker fault did not isolate the marker stream\n");
        goto done;
    }
    if (UDB_isOpen(db) || db->isOpen ||
        db->index->file->file != NULL || db->index->file->log != NULL ||
        db->records->file->file != NULL || db->records->file->log != NULL ||
        db->commitMarker.file != NULL) {
        fprintf(stderr, "UDB status accepted a missing commit-marker stream\n");
        goto done;
    }
    UDB_open(db);
    if (!UDB_isOpen(db) || !value_is(db, pid, payload)) {
        fprintf(stderr, "database did not recover after commit-marker stream reconciliation\n");
        goto done;
    }

    /*
     * A commit-marker FILE can remain non-NULL after its descriptor becomes
     * unusable. Verify that the parent-health predicate checks its stdio error
     * indicator independently of the index and records streams.
     */
    {
        FILE *marker_stream = db->commitMarker.file;
        unsigned char marker_probe = 0;
        int marker_fd;
        if (fseek(marker_stream, 0, SEEK_SET) != 0 ||
            (marker_fd = fileno(marker_stream)) < 0 ||
            close(marker_fd) != 0) {
            fprintf(stderr, "could not prepare commit-marker FILE error fault\n");
            goto done;
        }
        errno = 0;
        if (fread(&marker_probe, 1, 1, marker_stream) != 0 ||
            !ferror(marker_stream) || !db->isOpen ||
            db->commitMarker.file != marker_stream) {
            fprintf(stderr, "commit-marker FILE fault did not retain its stdio error indicator\n");
            goto done;
        }
    }
    if (UDB_isOpen(db) || db->isOpen ||
        db->records->file->file != NULL || db->records->file->log != NULL ||
        db->index->file->file != NULL || db->index->file->log != NULL ||
        db->commitMarker.file != NULL) {
        fprintf(stderr, "UDB status accepted a commit-marker FILE with a pending stdio error\n");
        goto done;
    }
    UDB_open(db);
    if (!UDB_isOpen(db) || !value_is(db, pid, payload)) {
        fprintf(stderr, "database did not recover after commit-marker FILE error reconciliation\\n");
        goto done;
    }

    /*
     * A FILE can remain non-NULL after stdio reports a read error. Parent
     * health must reject that state as well as a stream that was closed.
     */
    {
        FILE *records_stream = db->records->file->file;
        unsigned char probe = 0;
        int records_fd;
        if (fseek(records_stream, 0, SEEK_END) != 0 ||
            (records_fd = fileno(records_stream)) < 0 ||
            close(records_fd) != 0) {
            fprintf(stderr, "could not prepare a live FILE error-indicator fault\n");
            goto done;
        }
        errno = 0;
        if (fread(&probe, 1, 1, records_stream) != 0 ||
            !ferror(records_stream) || !db->isOpen ||
            db->records->file->file != records_stream) {
            fprintf(stderr, "records FILE fault did not retain its stdio error indicator\n");
            goto done;
        }
    }
    if (UDB_isOpen(db) || db->isOpen ||
        db->records->file->file != NULL || db->records->file->log != NULL ||
        db->index->file->file != NULL || db->index->file->log != NULL ||
        db->commitMarker.file != NULL) {
        fprintf(stderr, "UDB status accepted a records FILE with a pending stdio error\n");
        goto done;
    }
    UDB_open(db);
    if (!UDB_isOpen(db) || !value_is(db, pid, payload)) {
        fprintf(stderr, "database did not recover after records FILE error reconciliation\n");
        goto done;
    }

    if (!parent_recovers_after_stream_error(db, &db->index->file->log,
            pid, payload, "index") ||
        !parent_recovers_after_stream_error(db, &db->records->file->log,
            pid, payload, "records")) {
        goto done;
    }

    result = EXIT_SUCCESS;
    puts("UDB parent status reconciles failed data, journal and marker streams: PASS");

done:
    target_ftell_stream = NULL;
    fail_target_ftell_once = 0;
    UDB_delete(db);
    UDB_free(db);
    return result;
}
