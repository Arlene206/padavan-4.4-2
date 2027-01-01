/* GNU89 regression tests for DHCP lease-file framing and open policy. */
#define _GNU_SOURCE
#include <assert.h>
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
#include "udhcp_lease_file_read_policy.h"

static void
test_complete_header_and_record(void)
{
    assert(udhcp_lease_file_read_status(sizeof(long long), sizeof(long long)) ==
           UDHCP_LEASE_FILE_READ_COMPLETE);
    assert(udhcp_lease_file_read_status(32, 32) ==
           UDHCP_LEASE_FILE_READ_COMPLETE);
}

static void
test_eof_is_distinct_from_truncation(void)
{
    assert(udhcp_lease_file_read_status(0, 8) ==
           UDHCP_LEASE_FILE_READ_EOF);
    assert(udhcp_lease_file_read_status(1, 8) ==
           UDHCP_LEASE_FILE_READ_ERROR);
    assert(udhcp_lease_file_read_status(31, 32) ==
           UDHCP_LEASE_FILE_READ_ERROR);
    assert(udhcp_lease_file_read_status(33, 32) ==
           UDHCP_LEASE_FILE_READ_ERROR);
}

static void
test_read_errors_are_rejected(void)
{
    assert(udhcp_lease_file_read_status(-1, 8) ==
           UDHCP_LEASE_FILE_READ_ERROR);
}

static void
test_file_size_is_bounded_by_the_configured_record_capacity(void)
{
    assert(udhcp_lease_file_size_within_limit(8, 2, 8, 32));
    assert(udhcp_lease_file_size_within_limit(40, 2, 8, 32));
    assert(udhcp_lease_file_size_within_limit(72, 2, 8, 32));
    assert(!udhcp_lease_file_size_within_limit(73, 2, 8, 32));
    assert(!udhcp_lease_file_size_within_limit(-1, 2, 8, 32));
    assert(!udhcp_lease_file_size_within_limit(8, (size_t)-1, 8, 32));
}

static void
test_read_open_accepts_only_regular_non_symlink_files(void)
{
    char directory[] = "/tmp/udhcp-lease-read.XXXXXX";
    char regular[256], link_path[256], fifo_path[256];
    int fd;
    struct stat st;

    assert(mkdtemp(directory) != NULL);
    assert(snprintf(regular, sizeof(regular), "%s/leases", directory) > 0);
    assert(snprintf(link_path, sizeof(link_path), "%s/lease-link", directory) > 0);
    assert(snprintf(fifo_path, sizeof(fifo_path), "%s/lease-fifo", directory) > 0);

    fd = open(regular, O_WRONLY | O_CREAT | O_EXCL, 0600);
    assert(fd >= 0);
    assert(write(fd, "lease", 5) == 5);
    assert(close(fd) == 0);

    fd = udhcp_lease_file_open_readonly(regular);
    assert(fd >= 0);
    assert(fstat(fd, &st) == 0 && S_ISREG(st.st_mode));
    assert(close(fd) == 0);

    assert(symlink(regular, link_path) == 0);
    errno = 0;
    assert(udhcp_lease_file_open_readonly(link_path) == -1);
    assert(errno == ELOOP);

    assert(mkfifo(fifo_path, 0600) == 0);
    errno = 0;
    assert(udhcp_lease_file_open_readonly(fifo_path) == -1);
    assert(errno == EINVAL);

    errno = 0;
    assert(udhcp_lease_file_open_readonly(directory) == -1);
    assert(errno == EINVAL);

    errno = 0;
    assert(udhcp_lease_file_open_readonly("") == -1);
    assert(errno == EINVAL);

    assert(unlink(fifo_path) == 0);
    assert(unlink(link_path) == 0);
    assert(unlink(regular) == 0);
    assert(rmdir(directory) == 0);
}

int
main(void)
{
    test_complete_header_and_record();
    test_eof_is_distinct_from_truncation();
    test_read_errors_are_rejected();
    test_file_size_is_bounded_by_the_configured_record_capacity();
    test_read_open_accepts_only_regular_non_symlink_files();
    puts("DHCP lease file framing, size-bound and safe-open policy regression: PASS");
    return 0;
}
