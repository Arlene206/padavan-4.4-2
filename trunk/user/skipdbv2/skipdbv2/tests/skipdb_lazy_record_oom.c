#include "SkipDB.h"

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

static int fail_next_cursor_allocation;
static int fail_next_record_allocation;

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

    fail_next_record_allocation = 1;
    errno = 0;
    record = SkipDB_list_first(db, Datum_FromCString_("alpha"), &cursor);
    if (fail_next_record_allocation) {
        fprintf(stderr, "record allocation fault was not reached\n");
        goto done;
    }
    if (NULL != record) {
        fprintf(stderr, "prefix lookup returned a record after allocation failure\n");
        goto done;
    }
    if (NULL == cursor) {
        fprintf(stderr, "prefix cursor creation failed before record lookup\n");
        goto done;
    }
    if (SkipDB_isOpen(db)) {
        fprintf(stderr, "lazy record allocation failure left the database open\n");
        goto done;
    }

    if (errno != ENOMEM) {
        fprintf(stderr, "lazy record allocation failure did not preserve ENOMEM\n");
        goto done;
    }

    result = EXIT_SUCCESS;
    puts("SkipDB lazy record allocation failure closes the database: PASS");

done:
    if (cursor)
        SkipDBCursor_release(cursor);
    SkipDB_delete(db);
    SkipDB_free(db);
    return result;
}
