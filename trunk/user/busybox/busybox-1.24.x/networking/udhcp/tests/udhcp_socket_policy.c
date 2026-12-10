/* GNU89 regression tests for DHCP socket error preservation across close. */
#include <assert.h>
#include <errno.h>
#include <stdio.h>

#include "udhcp_socket_policy.h"

static int
simulate_failed_io_cleanup(int operation_status, int operation_errno,
                           int close_errno)
{
    int saved_errno;

    errno = operation_errno;
    saved_errno = errno;

    /* A close(2) failure may overwrite the errno from the failed I/O. */
    errno = close_errno;
    if (operation_status < 0)
        errno = udhcp_socket_operation_errno(operation_status, saved_errno);
    return errno;
}

static int
simulate_socket_creation_failure(int socket_errno)
{
	int saved_errno;

	errno = 0;
	errno = socket_errno; /* model socket(2) failure */
	saved_errno = errno;
	return udhcp_socket_operation_errno(-1, saved_errno);
}

static void
test_socket_creation_failure_captures_errno_before_shared_report(void)
{
	assert(simulate_socket_creation_failure(EMFILE) == EMFILE);
	assert(simulate_socket_creation_failure(0) == EIO);
}

static void
test_failed_socket_operations_keep_the_primary_error(void)
{
    assert(simulate_failed_io_cleanup(-1, EACCES, EBADF) == EACCES);
    assert(simulate_failed_io_cleanup(-1, EADDRINUSE, EINTR) == EADDRINUSE);
    assert(simulate_failed_io_cleanup(-1, ECONNREFUSED, EIO) == ECONNREFUSED);
}

static void
test_errno_less_socket_failure_maps_to_eio(void)
{
    assert(simulate_failed_io_cleanup(-1, 0, EBADF) == EIO);
    assert(simulate_failed_io_cleanup(-1, -1, EINTR) == EIO);
    assert(udhcp_socket_operation_errno(-2, 0) == EIO);
}

static void
test_ioctl_failure_keeps_primary_error_after_socket_close(void)
{
    assert(simulate_failed_io_cleanup(-1, EADDRNOTAVAIL, EBADF) == EADDRNOTAVAIL);
}

static void
test_success_does_not_invent_an_operation_error(void)
{
    assert(udhcp_socket_operation_errno(1, EACCES) == 0);
    assert(udhcp_socket_operation_errno(0, EBADF) == 0);
}

int
main(void)
{
    test_socket_creation_failure_captures_errno_before_shared_report();
    test_failed_socket_operations_keep_the_primary_error();
    test_errno_less_socket_failure_maps_to_eio();
    test_ioctl_failure_keeps_primary_error_after_socket_close();
    test_success_does_not_invent_an_operation_error();
    puts("DHCP socket send errno preservation regression: PASS");
    return 0;
}
