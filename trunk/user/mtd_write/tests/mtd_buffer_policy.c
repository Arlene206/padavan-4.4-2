#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../src/mtd_buffer_policy.h"

static int realloc_calls;
static size_t requested_size;
static int fail_realloc;
static int fail_without_errno;

static void *
mock_realloc(void *buffer, size_t size)
{
    realloc_calls++;
    requested_size = size;
    if (fail_realloc) {
        if (!fail_without_errno)
            errno = ENOSPC;
        return NULL;
    }
    return realloc(buffer, size);
}

static int
fail(const char *message)
{
    fprintf(stderr,
            "MTD multi-partition image buffer capacity regression: FAIL: %s\n",
            message);
    return 1;
}

int
main(void)
{
    char *buffer = NULL;
    char *original;
    size_t capacity = 0;

    if (mtd_buffer_reserve(mock_realloc, &buffer, &capacity, 4096) != 0 ||
        !buffer || capacity != 4096 || realloc_calls != 1 ||
        requested_size != 4096)
        return fail("first partition buffer allocation failed");
    memcpy(buffer, "first-partition", sizeof("first-partition"));

    if (mtd_buffer_reserve(mock_realloc, &buffer, &capacity, 2048) != 0 ||
        capacity != 4096 || realloc_calls != 1)
        return fail("smaller partition caused a needless shrink/reallocation");

    if (mtd_buffer_reserve(mock_realloc, &buffer, &capacity, 16384) != 0 ||
        !buffer || capacity != 16384 || realloc_calls != 2 ||
        requested_size != 16384 ||
        memcmp(buffer, "first-partition", sizeof("first-partition")) != 0)
        return fail("larger later partition did not grow while preserving data");

    original = buffer;
    fail_realloc = 1;
    fail_without_errno = 0;
    errno = 0;
    if (mtd_buffer_reserve(mock_realloc, &buffer, &capacity, 32768) != -1 ||
        errno != ENOSPC || buffer != original || capacity != 16384)
        return fail("failed growth did not preserve buffer, capacity and errno");

    fail_without_errno = 1;
    errno = EBUSY;
    if (mtd_buffer_reserve(mock_realloc, &buffer, &capacity, 32768) != -1 ||
        errno != ENOMEM || buffer != original || capacity != 16384)
        return fail("allocator failure without errno did not become ENOMEM");

    if (mtd_buffer_reserve(NULL, &buffer, &capacity, 65536) != -1 ||
        errno != EINVAL || buffer != original || capacity != 16384)
        return fail("missing allocator callback was not rejected safely");

    free(buffer);
    puts("MTD multi-partition image buffer capacity regression: PASS");
    return 0;
}
