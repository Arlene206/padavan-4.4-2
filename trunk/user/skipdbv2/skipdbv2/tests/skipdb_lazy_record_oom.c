#include "SkipDB.h"

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

static int fail_next_cursor_allocation;
static int fail_next_record_allocation;

static int record_key_is(SkipDBRecord *record, const char *expected)
{
    Datum key;
    size_t expected_size;

    if (NULL == record || NULL == expected)
        return 0;
    key = SkipDBRecord_keyDatum(record);
    expected_size = strlen(expected) + 1;
    return key.data != NULL && key.size == expected_size &&
        memcmp(key.data, expected, expected_size) == 0;
}

void *__real_calloc(size_t count, size_t size);

void *__wrap_calloc(size_t count, size_t size)
{
    if (fail_next_cursor_allocation && count == 1 &&
        size == sizeof(SkipDBCursor)) {
        fail_next_cursor_allocation = 0;
        return NULL;
    }
    if (fail_next_record_allocation && count == 1 &&
        size == sizeof(SkipDBRecord)) {
        fail_next_record_allocation = 0;
        return NULL;
    }
    return __real_calloc(count, size);
}

int main(void)
{
    SkipDB *db = NULL;
    SkipDBCursor *cursor = NULL;
    SkipDBRecord *record;
    char path[128];
    int path_length;
    int result = EXIT_FAILURE;

    db = SkipDB_new();
    if (NULL == db) {
        fprintf(stderr, "SkipDB allocation failed\n");
        return EXIT_FAILURE;
    }

    path_length = snprintf(path, sizeof(path), "skipdb_lazy_record_oom_%ld",
        (long)getpid());
    if (path_length < 0 || (size_t)path_length >= sizeof(path)) {
        fprintf(stderr, "test database path overflow\n");
        goto done;
    }

    SkipDB_setPath_(db, path);
    SkipDB_delete(db);
    if (!SkipDB_open(db) || !SkipDB_isOpen(db)) {
        fprintf(stderr, "database open failed\n");
        goto done;
    }

    SkipDB_beginTransaction(db);
    if (!SkipDB_at_put_(db, Datum_FromCString_("alpha"),
            Datum_FromCString_("scheduled")) ||
        !SkipDB_isOpen(db) ||
        !SkipDB_at_put_(db, Datum_FromCString_("apple"),
            Datum_FromCString_("second")) ||
        !SkipDB_isOpen(db)) {
        fprintf(stderr, "could not create lazy-record fixture\n");
        goto done;
    }
    SkipDB_commitTransaction(db);
    if (!SkipDB_isOpen(db)) {
        fprintf(stderr, "fixture commit failed\n");
        goto done;
    }

    /* Reopen to force the data row through SkipDB_recordAtPid_. */
    SkipDB_close(db);
    if (SkipDB_isOpen(db) || !SkipDB_open(db) || !SkipDB_isOpen(db)) {
        fprintf(stderr, "database reopen failed\n");
        goto done;
    }

    fail_next_cursor_allocation = 1;
    record = SkipDB_list_first(db, Datum_FromCString_("alpha"), &cursor);
    if (fail_next_cursor_allocation) {
        fprintf(stderr, "cursor allocation fault was not reached\n");
        goto done;
    }
    if (NULL != record || NULL != cursor || !SkipDB_isOpen(db)) {
        fprintf(stderr, "cursor allocation failure changed database/read state\n");
        goto done;
    }

    cursor = SkipDB_createCursor(db);
    if (NULL == cursor) {
        fprintf(stderr, "could not allocate traversal cursor\n");
        goto done;
    }
    record = SkipDBCursor_first(cursor);
    if (!record_key_is(record, "alpha")) {
        fprintf(stderr, "cursor first did not position on the first lazy record\n");
        goto done;
    }

    /* Fail the second record load to cover SkipDB_list_next(), not just the
     * initial lookup path used by the scheduler's first persisted entry. */
    fail_next_record_allocation = 1;
    errno = 0;
    record = SkipDB_list_next(db, Datum_FromCString_("a"), cursor);
    if (fail_next_record_allocation) {
        fprintf(stderr, "next-record allocation fault was not reached\n");
        goto done;
    }
    if (NULL != record || SkipDB_isOpen(db)) {
        fprintf(stderr, "next-record allocation failure was not fail-closed\n");
        goto done;
    }
    if (errno != ENOMEM) {
        fprintf(stderr, "next-record allocation failure did not preserve ENOMEM\n");
        goto done;
    }
    SkipDBCursor_release(cursor);
    cursor = NULL;

    if (!SkipDB_open(db) || !SkipDB_isOpen(db)) {
        fprintf(stderr, "database failed to reopen after next-record allocation failure\n");
        goto done;
    }

    fail_next_record_allocation = 1;
    errno = 0;
    record = SkipDB_list_first(db, Datum_FromCString_("alpha"), &cursor);
    if (fail_next_record_allocation) {
        fprintf(stderr, "initial record allocation fault was not reached\n");
        goto done;
    }
    if (NULL != record || NULL == cursor || SkipDB_isOpen(db)) {
        fprintf(stderr, "initial record allocation failure was not fail-closed\n");
        goto done;
    }
    if (errno != ENOMEM) {
        fprintf(stderr, "initial record allocation failure did not preserve ENOMEM\n");
        goto done;
    }

    result = EXIT_SUCCESS;
    puts("SkipDB lazy first/next record allocation failures close the database: PASS");

done:
    if (cursor)
        SkipDBCursor_release(cursor);
    SkipDB_delete(db);
    SkipDB_free(db);
    return result;
}
