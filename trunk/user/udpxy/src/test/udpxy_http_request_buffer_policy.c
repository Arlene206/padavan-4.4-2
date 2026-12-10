/* GNU89 bounds regression for the UDPXY received-request string boundary. */
#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include <string.h>

#include "udpxy_http_request_buffer_policy.h"

static void
test_empty_and_full_payloads_are_terminated(void)
{
    char buffer[6];

    memset(buffer, 'X', sizeof(buffer));
    assert(udpxy_http_request_terminate(buffer, sizeof(buffer), 0) == 0);
    assert(buffer[0] == '\0');

    memset(buffer, 'Y', sizeof(buffer));
    assert(udpxy_http_request_terminate(buffer, sizeof(buffer), 5) == 0);
    assert(memcmp(buffer, "YYYYY\0", sizeof(buffer)) == 0);
}

static void
test_invalid_lengths_fail_without_mutating_buffer(void)
{
    char buffer[6];
    char expected[6];

    memset(buffer, 'Z', sizeof(buffer));
    memcpy(expected, buffer, sizeof(buffer));
    errno = 0;
    assert(udpxy_http_request_terminate(buffer, sizeof(buffer), 6) == -1);
    assert(errno == EINVAL);
    assert(memcmp(buffer, expected, sizeof(buffer)) == 0);

    errno = 0;
    assert(udpxy_http_request_terminate(buffer, sizeof(buffer), -1) == -1);
    assert(errno == EINVAL);
    assert(memcmp(buffer, expected, sizeof(buffer)) == 0);

    errno = 0;
    assert(udpxy_http_request_terminate(NULL, sizeof(buffer), 0) == -1);
    assert(errno == EINVAL);

    errno = 0;
    assert(udpxy_http_request_terminate(buffer, 0U, 0) == -1);
    assert(errno == EINVAL);
    assert(memcmp(buffer, expected, sizeof(buffer)) == 0);
}

int
main(void)
{
    test_empty_and_full_payloads_are_terminated();
    test_invalid_lengths_fail_without_mutating_buffer();
    puts("UDPXY received HTTP request termination regression: PASS");
    return 0;
}
