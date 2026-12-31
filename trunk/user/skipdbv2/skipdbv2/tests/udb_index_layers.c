#include "UDB.h"

#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <sys/types.h>
#include <stdlib.h>
#include <string.h>
#include <limits.h>
#include <unistd.h>

static int has_value(UDB *db, PID_TYPE pid, const char *expected)
{
    Datum value = UDB_at_(db, pid);
    size_t expected_size = strlen(expected) + 1;
    return value.data != NULL && value.size == expected_size &&
        memcmp(value.data, expected, expected_size) == 0;
}


static int test_index_readiness_closes_incomplete_pair_(int missing_data)
{
    UDB *db = UDB_new();
    JFile *file;
    FILE *lost_stream;
    PID_TYPE pid;
    char path[144];
    int path_len, close_result, result = 0;
    const char payload[] = "committed-before-index-readiness-failure";

    if (NULL == db)
        return 0;
    path_len = snprintf(path, sizeof(path), "udb_index_readiness_%d_%ld",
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

    file = db->index->file;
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

    /* prepareCommit tests stream readiness before inspecting reservation state. */
    errno = 0;
    if (UDBIndex_prepareCommit(db->index) ||
        file->file != NULL || file->log != NULL || errno != EIO) {
        fprintf(stderr, "index readiness left a partial stream pair open\n");
        goto done;
    }

    UDB_close(db);
    UDB_open(db);
    if (!UDB_isOpen(db) || !has_value(db, pid, payload)) {
        fprintf(stderr, "index readiness failure damaged committed data\n");
        goto done;
    }
    result = 1;

done:
    UDB_delete(db);
    UDB_free(db);
    return result;
}

static int test_index_readiness_closes_both_missing_stream_cases(void)
{
    return test_index_readiness_closes_incomplete_pair_(1) &&
        test_index_readiness_closes_incomplete_pair_(0);
}


static int test_index_io_queries_close_incomplete_pair_(
    int operation, int missing_data)
{
    UDB *db = UDB_new();
    JFile *file;
    FILE *lost_stream;
    PID_TYPE pid;
    long expected_count;
    char path[160];
    int path_len, query_rejected = 0, result = 0;
    const char payload[] = "committed-before-index-query-pair-loss";

    if (db == NULL)
        return 0;
    path_len = snprintf(path, sizeof(path), "udb_index_query_pair_%d_%d_%ld",
        operation, missing_data, (long)getpid());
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
    if (!UDB_isOpen(db) || !has_value(db, pid, payload))
        goto done;

    file = db->index->file;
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
            query_rejected = UDBIndex_posForPid_(db->index, pid) == 0;
            break;
        case 1:
            query_rejected = UDBIndex_pidCount(db->index) == -1;
            break;
        case 2:
            query_rejected = UDBIndex_nextPid(db->index) == 0;
            break;
        case 3:
            query_rejected = !UDBIndex_findHoles(db->index);
            break;
        case 4:
            query_rejected = UDBIndex_allocPid(db->index) == 0;
            break;
        case 5:
            query_rejected = !UDBIndex_isReservedPid_(db->index, pid);
            break;
        case 6:
            UDBIndex_begin(db->index);
            query_rejected = !db->index->transactionActive;
            break;
        default:
            goto done;
    }
    if (!query_rejected || file->file != NULL || file->log != NULL ||
        errno != EIO) {
        fprintf(stderr,
            "index I/O query did not close an incomplete pair "
            "(operation=%d missing_data=%d)\\n",
            operation, missing_data);
        goto done;
    }

    UDB_close(db);
    UDB_open(db);
    if (!UDB_isOpen(db) || !has_value(db, pid, payload)) {
        fprintf(stderr, "index query pair failure damaged committed data\\n");
        goto done;
    }
    expected_count = UDBIndex_pidCount(db->index);
    if (expected_count <= (long)pid)
        goto done;
    result = 1;

done:
    UDB_delete(db);
    UDB_free(db);
    return result;
}

static int test_index_io_queries_close_both_missing_stream_sides(void)
{
    int operation, missing_data;
    for (missing_data = 0; missing_data <= 1; ++missing_data) {
        for (operation = 0; operation < 7; ++operation) {
            if (!test_index_io_queries_close_incomplete_pair_(
                    operation, missing_data))
                return 0;
        }
    }
    return 1;
}


static int test_index_short_mapping_read_closes_pair(void)
{
    UDB *db = UDB_new();
    unsigned char saved_index[256];
    JFile *file;
    PID_TYPE pid, mapping;
    off_t original_size, truncate_size;
    int fd = -1, result = 0;
    char path[160];
    int path_len;
    const char payload[] = "index-map-short-read-keeps-durable-record";

    if (db == NULL)
        return 0;
    path_len = snprintf(path, sizeof(path), "udb_index_short_read_%ld",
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
    if (!UDB_isOpen(db) || !has_value(db, pid, payload))
        goto done;

    file = db->index->file;
    if (file == NULL || file->file == NULL || file->log == NULL)
        goto done;
    original_size = (off_t)file->maxPos;
    if (original_size <= 0 || (size_t)original_size > sizeof(saved_index))
        goto done;
    truncate_size = (off_t)pid * (off_t)sizeof(UDBIndexEntry) + 1;
    if (truncate_size <= 0 || truncate_size >= original_size)
        goto done;

    fd = open(file->path, O_RDWR);
    if (fd < 0 ||
        pread(fd, saved_index, (size_t)original_size, 0) !=
            (ssize_t)original_size)
        goto done;
    if (ftruncate(fd, truncate_size) != 0)
        goto done;

    /*
     * Reopen FILE streams to discard stdio input state, then restore only the
     * cached extent. The physical PID slot is deliberately one byte short.
     */
    JFile_close(file);
    JFile_open(file);
    if (file->file == NULL || file->log == NULL)
        goto restore;
    file->maxPos = (long)original_size;

    errno = 0;
    mapping = UDBIndex_posForPid_(db->index, pid);
    if (mapping != 0 || file->file != NULL || file->log != NULL ||
        errno != EIO) {
        fprintf(stderr, "short PID mapping read did not close the index pair\\n");
        goto restore;
    }

restore:
    /* Restore the test fixture before asking UDB recovery to reopen it. */
    if (pwrite(fd, saved_index, (size_t)original_size, 0) !=
            (ssize_t)original_size ||
        ftruncate(fd, original_size) != 0 || fsync(fd) != 0)
        goto done;
    close(fd);
    fd = -1;

    UDB_close(db);
    UDB_open(db);
    if (!UDB_isOpen(db) || !has_value(db, pid, payload)) {
        fprintf(stderr, "short PID mapping read damaged committed data\\n");
        goto done;
    }
    result = 1;

done:
    if (fd >= 0)
        close(fd);
    UDB_delete(db);
    UDB_free(db);
    return result;
}

int main(void)
{
    UDB *db = UDB_new();
    PID_TYPE first = 0, second = 0, reused = 0, abandoned = 0;
    char path[128];
    int path_len, result = EXIT_FAILURE;

    if (db == NULL) {
        fprintf(stderr, "UDB_new failed\n");
        return EXIT_FAILURE;
    }
    path_len = snprintf(path, sizeof(path), "udb_index_layers_test_%ld",
        (long)getpid());
    if (path_len < 0 || (size_t)path_len >= sizeof(path)) {
        fprintf(stderr, "unable to construct test path\n");
        goto done;
    }
    UDB_setPath_(db, path);
    if (!test_index_readiness_closes_both_missing_stream_cases())
        goto done;
    if (!test_index_io_queries_close_both_missing_stream_sides()) {
        fprintf(stderr, "index I/O APIs left an incomplete persistence pair open\\n");
        goto done;
    }
    if (!test_index_short_mapping_read_closes_pair()) {
        fprintf(stderr, "short index mapping read did not close the persistence pair\\n");
        goto done;
    }
    UDB_delete(db);
    UDB_open(db);
    if (!UDB_isOpen(db) || UDBIndex_nextPid(db->index) != 1) {
        fprintf(stderr, "fresh index did not establish its sentinel slot\n");
        goto done;
    }
    /* Counting fixed-width PID slots must preserve logical cursor state. */
    {
        JFile *index_file = db->index->file;
        long saved_pos, saved_max, result_count, saved_log_pos;

        JFile_setPosition_(index_file, 0);
        saved_pos = index_file->pos;
        saved_max = index_file->maxPos;
        result_count = UDBIndex_pidCount(db->index);
        if (result_count != 1 || index_file->pos != saved_pos ||
            index_file->maxPos != saved_max) {
            fprintf(stderr, "PID count query changed the index cursor\\n");
            goto done;
        }

        /* Misaligned extents fail closed without altering the caller's state. */
        index_file->maxPos = saved_max + 1;
        result_count = UDBIndex_pidCount(db->index);
        if (result_count != -1 || index_file->pos != saved_pos ||
            index_file->maxPos != saved_max + 1) {
            index_file->pos = saved_pos;
            index_file->maxPos = saved_max;
            fprintf(stderr, "invalid PID count query changed index cursor state\\n");
            goto done;
        }

        /* Mapping writes must reject corrupt extents before logging bytes. */
        index_file->maxPos = -1;
        saved_log_pos = ftell(index_file->log);
        if (saved_log_pos < 0 ||
            UDBIndex_setPos_forPid_(db->index, 0, 0) != 0 ||
            ftell(index_file->log) != saved_log_pos ||
            index_file->pos != saved_pos || index_file->maxPos != -1) {
            index_file->pos = saved_pos;
            index_file->maxPos = saved_max;
            fprintf(stderr, "UDBIndex_setPos_forPid_ accepted a negative extent\\n");
            goto done;
        }

        index_file->maxPos = saved_max + 1;
        saved_log_pos = ftell(index_file->log);
        if (saved_log_pos < 0 ||
            UDBIndex_setPos_forPid_(db->index, 0, 0) != 0 ||
            ftell(index_file->log) != saved_log_pos ||
            index_file->pos != saved_pos || index_file->maxPos != saved_max + 1) {
            index_file->pos = saved_pos;
            index_file->maxPos = saved_max;
            fprintf(stderr, "UDBIndex_setPos_forPid_ accepted a misaligned extent\\n");
            goto done;
        }
        index_file->pos = saved_pos;
        index_file->maxPos = saved_max;
    }

    if (UDBIndex_posForPid_(db->index, (PID_TYPE)-1) != 0 ||
        UDBIndex_setPos_forPid_(db->index, 1, (PID_TYPE)-1) != 0 ||
        UDBIndex_nextPid(db->index) != 1) {
        fprintf(stderr, "overflow PID offset was accepted\n");
        goto done;
    }
    if (UDBIndex_setPos_forPid_(db->index, 1, 2) != 0 ||
        UDBIndex_nextPid(db->index) != 1) {
        fprintf(stderr, "unreserved PID mapping changed index state\n");
        goto done;
    }

    /* Corrupt stack metadata must fail closed before any pointer-array walk. */
    {
        List *holes = db->index->holes;
        List *reserved = db->index->reserved;
        void **saved_hole_items = holes->items;
        size_t saved_hole_size = holes->size, saved_hole_mem = holes->memSize;
        void **saved_reserved_items;
        size_t saved_reserved_size, saved_reserved_mem;
        PID_TYPE saved_max_pid = db->index->maxPid;
        long saved_file_pos = db->index->file->pos;
        long saved_file_max = db->index->file->maxPos;
        PID_TYPE preview, allocation;
        int prepare_result;

        List_preallocateToSize_(reserved, 1);
        if (reserved->items == NULL || reserved->memSize < sizeof(void *) ||
            reserved->size > reserved->memSize / sizeof(void *)) {
            fprintf(stderr, "unable to prepare PID stack corruption fixture\\n");
            goto done;
        }
        saved_reserved_items = reserved->items;
        saved_reserved_size = reserved->size;
        saved_reserved_mem = reserved->memSize;

        holes->items = NULL;
        holes->size = 1;
        holes->memSize = 0;
        preview = UDBIndex_nextPid(db->index);
        allocation = UDBIndex_allocPid(db->index);

        holes->items = saved_hole_items;
        holes->size = saved_hole_size;
        holes->memSize = saved_hole_mem;
        reserved->items = saved_reserved_items;
        reserved->size = saved_reserved_size;
        reserved->memSize = saved_reserved_mem;
        db->index->maxPid = saved_max_pid;
        db->index->file->pos = saved_file_pos;
        db->index->file->maxPos = saved_file_max;

        if (preview != 0 || allocation != 0) {
            fprintf(stderr, "PID allocator accepted malformed free-stack storage\\n");
            goto done;
        }

        saved_reserved_items = reserved->items;
        saved_reserved_size = reserved->size;
        saved_reserved_mem = reserved->memSize;
        reserved->items = NULL;
        reserved->size = 1;
        reserved->memSize = 0;
        prepare_result = UDBIndex_prepareCommit(db->index);
        reserved->items = saved_reserved_items;
        reserved->size = saved_reserved_size;
        reserved->memSize = saved_reserved_mem;
        if (prepare_result != 0) {
            fprintf(stderr, "commit preparation accepted malformed reservation storage\\n");
            goto done;
        }
    }

    /*
     * The last PID whose slot begins below LONG_MAX cannot be allocated if
     * the full fixed-width index entry would extend past the seekable range.
     */
    {
        PID_TYPE previous_max_pid = db->index->maxPid;
        PID_TYPE max_seekable_pid =
            (PID_TYPE)((size_t)LONG_MAX / sizeof(UDBIndexEntry));
        PID_TYPE preview_pid, allocated_pid;
        long previous_max_pos = db->index->file->maxPos;
        long previous_file_pos = db->index->file->pos;
        long boundary_end = (long)(max_seekable_pid * sizeof(UDBIndexEntry));

        if (max_seekable_pid < 2) {
            fprintf(stderr, "seek-range regression is unsupported on this target\n");
            goto done;
        }
        db->index->maxPid = max_seekable_pid - 1;
        db->index->file->maxPos = boundary_end;
        preview_pid = UDBIndex_nextPid(db->index);
        allocated_pid = UDBIndex_allocPid(db->index);
        db->index->maxPid = previous_max_pid;
        db->index->file->maxPos = previous_max_pos;
        db->index->file->pos = previous_file_pos;
        if (preview_pid != 0) {
            fprintf(stderr, "next-PID preview returned a slot beyond LONG_MAX\n");
            goto done;
        }
        if (allocated_pid != 0 || db->index->reserved->size != 0) {
            fprintf(stderr, "allocator returned a PID whose index slot exceeds LONG_MAX\n");
            goto done;
        }
    }

    UDB_beginTransaction(db);
    first = UDB_allocPid(db);
    if (!UDB_isOpen(db) || first != 1 ||
        !UDBIndex_isReservedPid_(db->index, first)) {
        fprintf(stderr, "allocator did not reserve the first PID\n");
        goto done;
    }
    if (UDBIndex_nextPid(db->index) != 2) {
        fprintf(stderr, "PID preview reused the first in-transaction reservation\n");
        goto done;
    }

    second = UDB_allocPid(db);
    if (!UDB_isOpen(db) || second != 2 ||
        !UDBIndex_isReservedPid_(db->index, second)) {
        fprintf(stderr, "allocator did not reserve the second PID\n");
        goto done;
    }
    if (UDBIndex_nextPid(db->index) != 3) {
        fprintf(stderr, "PID preview reused multiple in-transaction reservations\n");
        goto done;
    }
    /* A failed hole insertion must not change the reservation or journal. */
    {
        size_t saved_holes_size = db->index->holes->size;
        long saved_log_pos = ftell(db->index->file->log);
        db->index->holes->size = (size_t)-1;
        if (saved_log_pos < 0 ||
            UDBIndex_setPos_forPid_(db->index, 0, first) != 0 ||
            ftell(db->index->file->log) != saved_log_pos ||
            !List_contains_(db->index->reserved, (void *)first)) {
            db->index->holes->size = saved_holes_size;
            fprintf(stderr, "failed PID release discarded its reservation or wrote a journal entry\\n");
            goto done;
        }
        db->index->holes->size = saved_holes_size;
    }

    if (UDBIndex_setPos_forPid_(db->index,
            (PID_TYPE)(sizeof(PID_TYPE) - 1), first) != 0 ||
        !UDBIndex_isReservedPid_(db->index, first) ||
        !UDBIndex_isReservedPid_(db->index, second)) {
        fprintf(stderr, "index accepted a record offset before the data header\\n");
        goto done;
    }

    UDB_at_put_(db, first, Datum_FromCString_("first"));
    UDB_at_put_(db, second, Datum_FromCString_("second"));
    UDB_commitTransaction(db);
    if (!UDB_isOpen(db) || db->index->reserved->size != 0 ||
        UDBIndex_isReservedPid_(db->index, first) ||
        !has_value(db, first, "first") || !has_value(db, second, "second") ||
        UDBIndex_nextPid(db->index) != 3) {
        fprintf(stderr, "committed index retained reservations or lost mappings\n");
        goto done;
    }

    /* A successful PID lookup must not disturb an unrelated logical cursor. */
    {
        long saved_pos, saved_max;
        PID_TYPE saved_mapping;

        JFile_setPosition_(db->index->file, 0);
        saved_pos = db->index->file->pos;
        saved_max = db->index->file->maxPos;
        saved_mapping = UDBIndex_posForPid_(db->index, first);
        if (saved_mapping == 0 || db->index->file->pos != saved_pos ||
            db->index->file->maxPos != saved_max) {
            fprintf(stderr, "PID mapping lookup changed the index cursor\\n");
            goto done;
        }
    }

    /* A failed delete of a mapped PID must not journal a zero mapping. */
    {
        PID_TYPE saved_mapping = UDBIndex_posForPid_(db->index, first);
        size_t saved_holes_size = db->index->holes->size;
        long saved_log_pos = ftell(db->index->file->log);

        if (saved_mapping == 0 || saved_log_pos < 0) {
            fprintf(stderr, "unable to prepare mapped-PID release regression\\n");
            goto done;
        }
        db->index->holes->size = (size_t)-1;
        if (UDBIndex_setPos_forPid_(db->index, 0, first) != 0 ||
            ftell(db->index->file->log) != saved_log_pos ||
            UDBIndex_posForPid_(db->index, first) != saved_mapping) {
            db->index->holes->size = saved_holes_size;
            fprintf(stderr, "failed PID deletion changed its mapping or journal\\n");
            goto done;
        }
        db->index->holes->size = saved_holes_size;
    }

    UDB_beginTransaction(db);
    UDB_at_put_(db, first, Datum_FromCString_("first-replaced"));
    UDB_commitTransaction(db);
    if (!UDB_isOpen(db) || !has_value(db, first, "first-replaced") ||
        !has_value(db, second, "second")) {
        fprintf(stderr, "existing PID mapping could not be updated after commit\n");
        goto done;
    }

    UDB_beginTransaction(db);
    abandoned = UDB_allocPid(db);
    if (!UDB_isOpen(db) || abandoned != 3 ||
        !UDBIndex_isReservedPid_(db->index, abandoned)) {
        fprintf(stderr, "unwritten reservation was not allocated\n");
        goto done;
    }
    UDB_commitTransaction(db);
    if (!UDB_isOpen(db) || db->index->reserved->size != 0 ||
        UDBIndex_nextPid(db->index) != abandoned) {
        fprintf(stderr, "unwritten reservation was not reclaimed at commit\n");
        goto done;
    }

    UDB_beginTransaction(db);
    UDB_removeAt_(db, first);
    UDB_commitTransaction(db);
    if (!UDB_isOpen(db) || UDBIndex_nextPid(db->index) != first ||
        UDB_at_(db, first).data != NULL) {
        fprintf(stderr, "released PID was not returned to the free stack\n");
        goto done;
    }

    UDB_beginTransaction(db);
    reused = UDB_allocPid(db);
    if (!UDB_isOpen(db) || reused != first ||
        !UDBIndex_isReservedPid_(db->index, reused)) {
        fprintf(stderr, "allocator did not reserve the released PID\n");
        goto done;
    }
    UDB_at_put_(db, reused, Datum_FromCString_("reused"));
    UDB_commitTransaction(db);
    if (!UDB_isOpen(db) || db->index->reserved->size != 0 ||
        UDBIndex_isReservedPid_(db->index, reused) ||
        !has_value(db, reused, "reused") || UDBIndex_nextPid(db->index) != 3) {
        fprintf(stderr, "reused PID remained in a stale free/reserved state\n");
        goto done;
    }

    /* A closed index is unavailable, not an empty PID mapping; do not
     * mutate the cached seek cursor when refusing a read from a closed file. */
    JFile_setPosition_(db->index->file, 0);
    {
        long saved_pos = db->index->file->pos;
        long saved_max = db->index->file->maxPos;

        UDB_close(db);
        if (UDBIndex_posForPid_(db->index, reused) != 0 ||
            db->index->file->pos != saved_pos ||
            db->index->file->maxPos != saved_max) {
            fprintf(stderr, "closed index lookup changed the cached file position\n");
            goto done;
        }
    }
    UDB_open(db);
    if (!UDB_isOpen(db) || !has_value(db, reused, "reused") ||
        !has_value(db, second, "second") || UDBIndex_nextPid(db->index) != 3) {
        fprintf(stderr, "index state did not survive a rebuild on reopen\n");
        goto done;
    }
    result = EXIT_SUCCESS;

done:
    UDB_delete(db);
    UDB_free(db);
    return result;
}
