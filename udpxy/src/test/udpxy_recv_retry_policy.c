/* GNU89 tests for bounded EINTR handling on UDPXY request reads. */
#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include <string.h>
#include <sys/types.h>

ssize_t udpxy_test_recv(int sockfd, void *buffer, size_t length, int flags);

#include "udpxy_recv_retry_policy.h"

static const int *results;
static const int *errors;
static size_t result_count;
static size_t next_result;
static unsigned int calls;

ssize_t
udpxy_test_recv(int sockfd, void *buffer, size_t length, int flags)
{
    int result;
    (void)sockfd;
    (void)flags;
    assert(next_result < result_count);
    result = results[next_result];
    errno = errors ? errors[next_result] : 0;
    ++next_result;
    ++calls;
    if (result > 0) {
        size_t written = (size_t)result;
        assert(written <= length);
        memset(buffer, 'R', written);
    }
    return (ssize_t)result;
}

static void
reset_script(const int *new_results, const int *new_errors, size_t count)
{
    results = new_results;
    errors = new_errors;
    result_count = count;
    next_result = 0;
    calls = 0;
}

static void
test_eintr_then_request_bytes(void)
{
    static const int sequence[] = { -1, -1, 4 };
    static const int errnos[] = { EINTR, EINTR, 0 };
    char buffer[8] = { 0 };
    ssize_t received;

    reset_script(sequence, errnos, 3U);
    received = udpxy_recv_with_retry(7, buffer, sizeof(buffer), 0);
    assert(received == 4);
    assert(calls == 3U);
    assert(memcmp(buffer, "RRRR", 4U) == 0);
}

static void
test_eintr_retry_limit(void)
{
    static const int sequence[] = { -1, -1, -1, -1, -1, -1, -1, -1, -1 };
    static const int errnos[] = {
        EINTR, EINTR, EINTR, EINTR, EINTR, EINTR, EINTR, EINTR, EINTR
    };

    reset_script(sequence, errnos, 9U);
    errno = 0;
    assert(udpxy_recv_with_retry(7, NULL, 0U, 0) == -1);
    assert(errno == EINTR);
    assert(calls == UDPXY_IO_EINTR_RETRY_LIMIT + 1U);
}

static void
test_non_eintr_error_and_eof(void)
{
    static const int failure[] = { -1 };
    static const int failure_errno[] = { EAGAIN };
    static const int eof[] = { 0 };

    reset_script(failure, failure_errno, 1U);
    assert(udpxy_recv_with_retry(7, NULL, 0U, 0) == -1);
    assert(errno == EAGAIN);
    assert(calls == 1U);

    reset_script(eof, NULL, 1U);
    assert(udpxy_recv_with_retry(7, NULL, 0U, 0) == 0);
    assert(calls == 1U);
}

int
main(void)
{
    test_eintr_then_request_bytes();
    test_eintr_retry_limit();
    test_non_eintr_error_and_eof();
    puts("UDPXY request receive bounded EINTR regression: PASS");
    return 0;
}
