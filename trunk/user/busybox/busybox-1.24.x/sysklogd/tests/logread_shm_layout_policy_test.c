#include <assert.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include "logread_shm_layout_policy.h"
static void test_valid_layout(void)
{
    assert(logread_shm_segment_size_valid(4096, 8));
    assert(logread_shm_header_valid(4096, 8, 4087, 0));
    assert(logread_shm_header_valid(4096, 8, 4087, 4086));
    /* A stale SysV segment can exceed the current logical ring capacity. */
    assert(logread_shm_header_valid(8192, 8, 4087, 4086));
    assert(logread_shm_cursor_valid(0, 4087));
    assert(logread_shm_cursor_valid(4086, 4087));
}
static void test_invalid_segment_sizes(void)
{
    assert(!logread_shm_segment_size_valid(8, 8));
    assert(!logread_shm_segment_size_valid(9, 8));
    assert(!logread_shm_segment_size_valid(7, 8));
    assert(!logread_shm_segment_size_valid(SIZE_MAX, 0));
    assert(!logread_shm_segment_size_valid(4096, SIZE_MAX));
}
static void test_corrupt_header(void)
{
    assert(!logread_shm_header_valid(4096, 8, 0, 0));
    assert(!logread_shm_header_valid(4096, 8, -1, 0));
    assert(logread_shm_header_valid(4096, 8, 4086, 0));
    assert(!logread_shm_header_valid(4096, 8, 4088, 0));
    assert(!logread_shm_header_valid(4096, 8, 4087, -1));
    assert(!logread_shm_header_valid(4096, 8, 4087, 4087));
}
static void test_cursor_and_sentinel(void)
{
    assert(!logread_shm_cursor_valid(4087, 4087));
    assert(!logread_shm_cursor_valid(1, 0));
    assert(!logread_shm_sentinel_valid('X'));
    assert(logread_shm_sentinel_valid('\0'));
}
int main(void)
{
    test_valid_layout();
    test_invalid_segment_sizes();
    test_corrupt_header();
    test_cursor_and_sentinel();
    puts("BusyBox logread shared-memory layout policy: PASS");
    return 0;
}
