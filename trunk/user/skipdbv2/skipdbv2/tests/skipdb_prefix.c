#include "SkipDB.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

typedef struct {
    const char *const *expected;
    size_t expected_count;
    size_t seen;
    int failed;
} PrefixCapture;

typedef struct {
    const unsigned char *const *expected;
    size_t expected_count;
    size_t key_size;
    size_t seen;
    int failed;
} PrefixBytesCapture;

static int record_has_key(SkipDBRecord *record, const char *expected)
{
    Datum key;
    size_t length;

    if (NULL == record || NULL == expected)
        return 0;
    key = SkipDBRecord_keyDatum(record);
    length = strlen(expected) + 1;
    return key.data != NULL && key.size == length &&
        memcmp(key.data, expected, length) == 0;
}

static int record_has_bytes(SkipDBRecord *record,
    const unsigned char *expected, size_t expected_size)
{
    Datum key;

    if (NULL == record || NULL == expected)
        return 0;
    key = SkipDBRecord_keyDatum(record);
    return key.data != NULL && key.size == expected_size &&
        memcmp(key.data, expected, expected_size) == 0;
}

static void capture_prefix_bytes_record(SkipDB *db, SkipDBRecord *record,
    void *context)
{
    PrefixBytesCapture *capture = (PrefixBytesCapture *)context;

    (void)db;
    if (NULL == capture || capture->failed)
        return;
    if (capture->seen >= capture->expected_count ||
        !record_has_bytes(record, capture->expected[capture->seen],
            capture->key_size)) {
        capture->failed = 1;
        return;
    }
    capture->seen++;
}

static int cursor_matches_bytes(SkipDB *db, Datum prefix,
    const unsigned char *const *expected, size_t expected_count,
    size_t key_size)
{
    SkipDBCursor *cursor = NULL;
    SkipDBRecord *record = SkipDB_list_first_bytes(db, prefix, &cursor);
    size_t i;
    int matches;

    if (NULL == cursor)
        return 0;
    for (i = 0; i < expected_count; ++i) {
        if (!record_has_bytes(record, expected[i], key_size)) {
            SkipDBCursor_release(cursor);
            return 0;
        }
        record = SkipDB_list_next_bytes(db, prefix, cursor);
    }
    matches = record == NULL;
    SkipDBCursor_release(cursor);
    return matches;
}

static int callback_matches_bytes(SkipDB *db, Datum prefix,
    const unsigned char *const *expected, size_t expected_count,
    size_t key_size)
{
    PrefixBytesCapture capture;

    capture.expected = expected;
    capture.expected_count = expected_count;
    capture.key_size = key_size;
    capture.seen = 0;
    capture.failed = 0;
    SkipDB_list_prefix_bytes(db, prefix, &capture,
        capture_prefix_bytes_record);
    return !capture.failed && capture.seen == expected_count;
}

static void capture_prefix_record(SkipDB *db, SkipDBRecord *record, void *context)
{
    PrefixCapture *capture = (PrefixCapture *)context;

    (void)db;
    if (NULL == capture || capture->failed)
        return;
    if (capture->seen >= capture->expected_count ||
        !record_has_key(record, capture->expected[capture->seen])) {
        capture->failed = 1;
        return;
    }
    capture->seen++;
}

static int callback_matches(SkipDB *db, Datum prefix,
    const char *const *expected, size_t expected_count)
{
    PrefixCapture capture;

    capture.expected = expected;
    capture.expected_count = expected_count;
    capture.seen = 0;
    capture.failed = 0;
    SkipDB_list_prefix(db, prefix, &capture, capture_prefix_record);
    return !capture.failed && capture.seen == expected_count;
}

static int insert_key(SkipDB *db, const char *key)
{
    return SkipDB_at_put_(db, Datum_FromCString_(key),
        Datum_FromCString_(key));
}

static int cursor_matches(SkipDB *db, Datum prefix,
    const char *const *expected, size_t expected_count)
{
    SkipDBCursor *cursor = NULL;
    SkipDBRecord *record = SkipDB_list_first(db, prefix, &cursor);
    size_t i;
    int matches;

    if (NULL == cursor)
        return 0;
    for (i = 0; i < expected_count; ++i) {
        if (!record_has_key(record, expected[i])) {
            SkipDBCursor_release(cursor);
            return 0;
        }
        record = SkipDB_list_next(db, prefix, cursor);
    }
    matches = record == NULL;
    SkipDBCursor_release(cursor);
    return matches;
}

static int fail(const char *message)
{
    fprintf(stderr, "skipdb_prefix_test: %s\n", message);
    return EXIT_FAILURE;
}

int main(void)
{
    static const char *const prefix_keys[] = {
        "al", "albatross", "alpha", "alphabet", "alpine"
    };
    static const char *const all_keys[] = {
        "al", "albatross", "alpha", "alphabet", "alpine", "apple", "beta", "gamma"
    };
    static const char *const inserted_keys[] = {
        "alpha", "alpine", "beta", "al", "alphabet", "albatross", "gamma", "apple"
    };
    static unsigned char binary_key_one[] = { 'a', 0, 'x' };
    static unsigned char binary_key_two[] = { 'a', 0, 'y' };
    static unsigned char binary_neighbor_key[] = { 'a', 'b', 'x' };
    static const unsigned char *const binary_expected[] = {
        binary_key_one, binary_key_two
    };
    unsigned char binary_prefix_data[] = { 'a', 0 };
    unsigned char byte_prefix_data[] = { 'a', 'l' };
    SkipDB *db = NULL;
    SkipDBCursor *cursor = NULL;
    SkipDBRecord *record;
    Datum prefix = Datum_FromCString_("al");
    Datum byte_prefix = Datum_FromData_length_(byte_prefix_data, sizeof(byte_prefix_data));
    Datum binary_zero_prefix = Datum_FromData_length_(binary_prefix_data, sizeof(binary_prefix_data));
    Datum empty_prefix = Datum_FromCString_("");
    Datum missing_prefix = Datum_FromCString_("zz");
    char path[128];
    int path_length;
    size_t i;
    int result = EXIT_FAILURE;

    db = SkipDB_new();
    if (NULL == db)
        return fail("database allocation failed");
    path_length = snprintf(path, sizeof(path), "skipdb_prefix_test_%ld",
        (long)getpid());
    if (path_length < 0 || (size_t)path_length >= sizeof(path)) {
        result = fail("test path overflow");
        goto done;
    }

    SkipDB_setPath_(db, path);
    SkipDB_delete(db);
    if (!SkipDB_open(db) || !SkipDB_isOpen(db)) {
        result = fail("database open failed");
        goto done;
    }

    SkipDB_beginTransaction(db);
    for (i = 0; i < sizeof(inserted_keys) / sizeof(inserted_keys[0]); ++i) {
        if (!SkipDB_at_put_(db, Datum_FromCString_(inserted_keys[i]),
            Datum_FromCString_(inserted_keys[i])) || !SkipDB_isOpen(db)) {
            result = fail("fixture insertion failed");
            goto done;
        }
    }
    SkipDB_commitTransaction(db);
    if (!SkipDB_isOpen(db) || SkipDB_count(db) != 8) {
        result = fail("fixture commit/count failed");
        goto done;
    }

    if (!cursor_matches(db, prefix, prefix_keys,
        sizeof(prefix_keys) / sizeof(prefix_keys[0]))) {
        result = fail("string prefix cursor order or boundary mismatch");
        goto done;
    }
    if (!cursor_matches(db, byte_prefix, prefix_keys,
        sizeof(prefix_keys) / sizeof(prefix_keys[0]))) {
        result = fail("binary prefix cursor mismatch");
        goto done;
    }

    if (!callback_matches(db, prefix, prefix_keys,
        sizeof(prefix_keys) / sizeof(prefix_keys[0]))) {
        result = fail("callback prefix scan mismatch");
        goto done;
    }
    if (!callback_matches(db, byte_prefix, prefix_keys,
        sizeof(prefix_keys) / sizeof(prefix_keys[0]))) {
        result = fail("binary prefix callback mismatch");
        goto done;
    }
    if (!callback_matches(db, empty_prefix, all_keys,
        sizeof(all_keys) / sizeof(all_keys[0]))) {
        result = fail("empty-string prefix did not scan all records");
        goto done;
    }

    /* A length-delimited binary prefix ending in NUL must retain that byte. */
    SkipDB_beginTransaction(db);
    if (!SkipDB_at_put_(db,
            Datum_FromData_length_(binary_key_one, sizeof(binary_key_one)),
            Datum_FromCString_("binary-x")) ||
        !SkipDB_at_put_(db,
            Datum_FromData_length_(binary_key_two, sizeof(binary_key_two)),
            Datum_FromCString_("binary-y")) ||
        !SkipDB_at_put_(db,
            Datum_FromData_length_(binary_neighbor_key, sizeof(binary_neighbor_key)),
            Datum_FromCString_("neighbor"))) {
        result = fail("binary key fixture insertion failed");
        goto done;
    }
    SkipDB_commitTransaction(db);
    if (!SkipDB_isOpen(db) || SkipDB_count(db) != 11) {
        result = fail("binary key fixture commit/count failed");
        goto done;
    }
    if (!cursor_matches_bytes(db, binary_zero_prefix, binary_expected,
        sizeof(binary_expected) / sizeof(binary_expected[0]),
        sizeof(binary_key_one))) {
        result = fail("binary prefix with trailing NUL cursor boundary mismatch");
        goto done;
    }
    if (!callback_matches_bytes(db, binary_zero_prefix, binary_expected,
        sizeof(binary_expected) / sizeof(binary_expected[0]),
        sizeof(binary_key_one))) {
        result = fail("binary prefix with trailing NUL callback boundary mismatch");
        goto done;
    }

    record = SkipDB_list_first(db, missing_prefix, &cursor);
    if (record != NULL || NULL == cursor) {
        result = fail("missing prefix did not return an empty cursor result");
        goto done;
    }
    SkipDBCursor_release(cursor);
    cursor = NULL;

    result = EXIT_SUCCESS;
    puts("SkipDB prefix query tests passed");

done:
    if (cursor)
        SkipDBCursor_release(cursor);
    SkipDB_delete(db);
    SkipDB_free(db);
    return result;
}
