#include "SkipDB.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

static void *target_list_items;
static int fail_target_realloc;
static int target_realloc_failed;

void *__real_io_freerealloc(void *pointer, size_t size);

void *__wrap_io_freerealloc(void *pointer, size_t size)
{
    if (fail_target_realloc && pointer == target_list_items) {
        fail_target_realloc = 0;
        target_realloc_failed = 1;
        return NULL;
    }
    return __real_io_freerealloc(pointer, size);
}

static int datum_is(Datum actual, const char *expected)
{
    size_t length = expected ? strlen(expected) + 1 : 0;

    return actual.size == length &&
        (length == 0 || (actual.data != NULL &&
            memcmp(actual.data, expected, length) == 0));
}

static int value_is(SkipDB *db, const char *key, const char *expected)
{
    return datum_is(SkipDB_at_(db, Datum_FromCString_(key)), expected);
}

/*
 * Make the next dirtyRecords append require a realloc without freeing or
 * corrupting the backing allocation. The injected realloc failure models
 * the allocator failure that List_append_ otherwise hides from its caller.
 */
static int arm_dirty_queue_failure(SkipDB *db)
{
    if (NULL == db || NULL == db->dirtyRecords ||
        db->dirtyRecords->size != 0 || NULL == db->dirtyRecords->items)
        return 0;

    db->dirtyRecords->memSize = 0;
    target_list_items = db->dirtyRecords->items;
    fail_target_realloc = 1;
    target_realloc_failed = 0;
    return 1;
}

static int recover_and_check(SkipDB *db, const char *key,
    const char *expected_value, int key_must_be_absent)
{
    if (!SkipDB_open(db) || !SkipDB_isOpen(db)) {
        fprintf(stderr, "dirty-queue OOM database reopen failed\n");
        return 0;
    }

    if (key_must_be_absent) {
        if (SkipDB_exists(db, Datum_FromCString_(key))) {
            fprintf(stderr, "failed insert survived transaction recovery\n");
            return 0;
        }
    } else if (!value_is(db, key, expected_value)) {
        fprintf(stderr, "failed update changed the durable value\n");
        return 0;
    }
    return 1;
}


static int root_creation_failure_is_reported(void)
{
    SkipDB *db = SkipDB_new();
    char path[160];
    int path_length;
    int open_status;
    int success = 0;

    if (NULL == db) {
        fprintf(stderr, "root-failure SkipDB allocation failed\n");
        return 0;
    }
    path_length = snprintf(path, sizeof(path), "skipdb_dirty_queue_root_oom_%ld",
        (long)getpid());
    if (path_length < 0 || (size_t)path_length >= sizeof(path)) {
        fprintf(stderr, "root-failure path overflow\n");
        goto done;
    }

    SkipDB_setPath_(db, path);
    SkipDB_delete(db);
    if (!arm_dirty_queue_failure(db)) {
        fprintf(stderr, "unable to arm root dirty queue failure\n");
        goto done;
    }
    open_status = SkipDB_open(db);
    if (fail_target_realloc || !target_realloc_failed ||
        open_status != 0 || SkipDB_isOpen(db)) {
        fprintf(stderr,
            "root open reported success or stayed open after dirty queue OOM\n");
        goto done;
    }
    success = 1;

done:
    fail_target_realloc = 0;
    target_list_items = NULL;
    SkipDB_delete(db);
    SkipDB_free(db);
    return success;
}

int main(void)
{
    SkipDB *db = NULL;
    char path[160];
    int path_length;
    int result = EXIT_FAILURE;
    int write_status;

    if (!root_creation_failure_is_reported())
        return EXIT_FAILURE;

    db = SkipDB_new();
    if (NULL == db) {
        fprintf(stderr, "SkipDB allocation failed\n");
        return EXIT_FAILURE;
    }

    path_length = snprintf(path, sizeof(path), "skipdb_dirty_queue_oom_%ld",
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
    if (!SkipDB_at_put_(db, Datum_FromCString_("seed"),
            Datum_FromCString_("original")) || !SkipDB_isOpen(db)) {
        fprintf(stderr, "seed insertion failed\n");
        goto done;
    }
    SkipDB_commitTransaction(db);
    if (!SkipDB_isOpen(db)) {
        fprintf(stderr, "seed transaction commit failed\n");
        goto done;
    }

    /* New-record insertion must report failure when its dirty queue cannot grow. */
    SkipDB_beginTransaction(db);
    if (!arm_dirty_queue_failure(db)) {
        fprintf(stderr, "unable to arm dirty queue insertion failure\n");
        goto done;
    }
    write_status = SkipDB_at_put_(db, Datum_FromCString_("uncommitted"),
        Datum_FromCString_("value"));
    if (fail_target_realloc || !target_realloc_failed ||
        write_status != 0 || SkipDB_isOpen(db)) {
        fprintf(stderr,
            "insert reported success or kept the database open after dirty queue OOM\n");
        goto done;
    }
    if (!recover_and_check(db, "uncommitted", NULL, 1)) {
        goto done;
    }

    /* Replacing an existing value must not claim success after queue failure. */
    SkipDB_beginTransaction(db);
    if (!arm_dirty_queue_failure(db)) {
        fprintf(stderr, "unable to arm dirty queue update failure\n");
        goto done;
    }
    write_status = SkipDB_at_put_(db, Datum_FromCString_("seed"),
        Datum_FromCString_("updated"));
    if (fail_target_realloc || !target_realloc_failed ||
        write_status != 0 || SkipDB_isOpen(db)) {
        fprintf(stderr,
            "update reported success or kept the database open after dirty queue OOM\n");
        goto done;
    }
    if (!recover_and_check(db, "seed", "original", 0)) {
        goto done;
    }

    /* The transaction-only replace API has the same failure contract. */
    SkipDB_beginTransaction(db);
    if (!arm_dirty_queue_failure(db)) {
        fprintf(stderr, "unable to arm dirty queue replace failure\n");
        goto done;
    }
    write_status = SkipDB_replace_put_(db, Datum_FromCString_("seed"),
        Datum_FromCString_("replaced"));
    if (fail_target_realloc || !target_realloc_failed ||
        write_status != 0 || SkipDB_isOpen(db)) {
        fprintf(stderr,
            "replace reported success or kept the database open after dirty queue OOM\n");
        goto done;
    }
    if (!recover_and_check(db, "seed", "original", 0)) {
        goto done;
    }

    result = EXIT_SUCCESS;
    puts("SkipDB insert/update/replace dirty-queue allocation failures: PASS");

done:
    if (fail_target_realloc)
        fail_target_realloc = 0;
    target_list_items = NULL;
    SkipDB_delete(db);
    SkipDB_free(db);
    return result;
}
