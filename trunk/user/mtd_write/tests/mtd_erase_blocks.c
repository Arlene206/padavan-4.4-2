#include <errno.h>
#include <stdio.h>
#include <string.h>

#include "../src/mtd_erase_blocks.h"

#define TEST_BLOCK_SIZE 4
#define TEST_PARTITION_SIZE 16
#define TEST_BLOCK_COUNT (TEST_PARTITION_SIZE / TEST_BLOCK_SIZE)

struct fake_mtd {
    int bad[TEST_BLOCK_COUNT];
    int bad_query_error;
    int erase_error;
    int bad_queries;
    int erase_calls;
    size_t bad_offsets[TEST_BLOCK_COUNT];
    size_t erase_offsets[TEST_BLOCK_COUNT];
};

static int
fake_is_bad_block(void *opaque, size_t offset)
{
    struct fake_mtd *fake = opaque;
    int index = (int)(offset / TEST_BLOCK_SIZE);

    fake->bad_offsets[fake->bad_queries++] = offset;
    if (index == fake->bad_query_error) {
        errno = EIO;
        return -1;
    }
    return fake->bad[index];
}

static int
fake_erase_block(void *opaque, size_t offset)
{
    struct fake_mtd *fake = opaque;
    int index = (int)(offset / TEST_BLOCK_SIZE);

    fake->erase_offsets[fake->erase_calls++] = offset;
    if (index == fake->erase_error) {
        errno = ENOSPC;
        return -1;
    }
    return 0;
}

static int
test_success_skips_bad_blocks(void)
{
    struct fake_mtd fake;
    size_t failed_offset = 999;

    memset(&fake, 0, sizeof(fake));
    fake.bad_query_error = -1;
    fake.erase_error = -1;
    fake.bad[1] = 1;

    if (mtd_erase_blocks(TEST_PARTITION_SIZE, TEST_BLOCK_SIZE,
            fake_is_bad_block, fake_erase_block, &fake, &failed_offset) != 0)
        return 0;
    return fake.bad_queries == 4 && fake.erase_calls == 3 &&
        fake.erase_offsets[0] == 0 && fake.erase_offsets[1] == 8 &&
        fake.erase_offsets[2] == 12 && failed_offset == 0;
}

static int
test_erase_failure_is_reported_after_remaining_blocks(void)
{
    struct fake_mtd fake;
    size_t failed_offset = 999;

    memset(&fake, 0, sizeof(fake));
    fake.bad_query_error = -1;
    fake.erase_error = 1;

    if (mtd_erase_blocks(TEST_PARTITION_SIZE, TEST_BLOCK_SIZE,
            fake_is_bad_block, fake_erase_block, &fake, &failed_offset) == 0)
        return 0;
    return fake.erase_calls == 4 && fake.erase_offsets[0] == 0 &&
        fake.erase_offsets[1] == 4 && fake.erase_offsets[2] == 8 &&
        fake.erase_offsets[3] == 12 && failed_offset == 4 &&
        errno == ENOSPC;
}

static int
test_bad_block_query_failure_stops_erase(void)
{
    struct fake_mtd fake;
    size_t failed_offset = 999;

    memset(&fake, 0, sizeof(fake));
    fake.bad_query_error = 1;
    fake.erase_error = -1;

    if (mtd_erase_blocks(TEST_PARTITION_SIZE, TEST_BLOCK_SIZE,
            fake_is_bad_block, fake_erase_block, &fake, &failed_offset) == 0)
        return 0;
    return fake.bad_queries == 2 && fake.erase_calls == 1 &&
        failed_offset == 4 && errno == EIO;
}

static int
test_invalid_geometry_is_rejected(void)
{
    struct fake_mtd fake;

    memset(&fake, 0, sizeof(fake));
    fake.bad_query_error = -1;
    fake.erase_error = -1;
    errno = 0;
    if (mtd_erase_blocks(10, TEST_BLOCK_SIZE, fake_is_bad_block,
            fake_erase_block, &fake, NULL) == 0)
        return 0;
    return errno == EINVAL && fake.bad_queries == 0 && fake.erase_calls == 0;
}

int
main(void)
{
    if (!test_success_skips_bad_blocks()) {
        fprintf(stderr, "MTD erase loop failed good/bad-block case\\n");
        return 1;
    }
    if (!test_erase_failure_is_reported_after_remaining_blocks()) {
        fprintf(stderr, "MTD erase loop hid or stopped after erase failure\\n");
        return 1;
    }
    if (!test_bad_block_query_failure_stops_erase()) {
        fprintf(stderr, "MTD erase loop continued after unknown bad-block status\\n");
        return 1;
    }
    if (!test_invalid_geometry_is_rejected()) {
        fprintf(stderr, "MTD erase loop accepted partial erase geometry\\n");
        return 1;
    }

    puts("MTD erase failure propagation regression: PASS");
    return 0;
}
