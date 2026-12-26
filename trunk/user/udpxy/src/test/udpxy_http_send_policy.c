/* GNU89 regression tests for complete UDPXY HTTP response writes. */
#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include <string.h>
#include <sys/types.h>

#include "udpxy_http_send_policy.h"

struct fake_sender {
    const ssize_t *results;
    size_t result_count;
    size_t next_result;
    char output[64];
    size_t output_length;
};

static ssize_t
fake_send(int fd, const void *buffer, size_t length, void *context)
{
    struct fake_sender *sender = (struct fake_sender *)context;
    ssize_t result;

    (void)fd;
    assert(sender->next_result < sender->result_count);
    result = sender->results[sender->next_result++];
    if (result > 0) {
        assert((size_t)result <= length);
        assert(sender->output_length + (size_t)result <= sizeof(sender->output));
        memcpy(sender->output + sender->output_length, buffer, (size_t)result);
        sender->output_length += (size_t)result;
    }
    if (result < 0)
        errno = EINTR;
    return result;
}

static ssize_t
fatal_send(int fd, const void *buffer, size_t length, void *context)
{
    int *calls = (int *)context;
    (void)fd;
    (void)buffer;
    (void)length;
    ++*calls;
    errno = EAGAIN;
    return -1;
}

static ssize_t
oversized_send(int fd, const void *buffer, size_t length, void *context)
{
    (void)fd;
    (void)buffer;
    (void)context;
    return (ssize_t)(length + 1U);
}

static ssize_t
zero_send(int fd, const void *buffer, size_t length, void *context)
{
    (void)fd;
    (void)buffer;
    (void)length;
    (void)context;
    return 0;
}

static void
test_short_writes_and_eintr_complete_the_response(void)
{
    static const ssize_t results[] = { -1, 3, 2, 4, 10 };
    const char message[] = "HTTP/1.1 200 OK\r\n\r\n";
    struct fake_sender sender;

    memset(&sender, 0, sizeof(sender));
    sender.results = results;
    sender.result_count = sizeof(results) / sizeof(results[0]);
    assert(udpxy_http_send_all_with(7, message, sizeof(message) - 1U,
                                    fake_send, &sender) == 0);
    assert(sender.next_result == 5U);
    assert(sender.output_length == sizeof(message) - 1U);
    assert(memcmp(sender.output, message, sizeof(message) - 1U) == 0);
}

static void
test_repeated_eintr_is_bounded(void)
{
    static const ssize_t results[] = {
        -1, -1, -1, -1, -1, -1, -1, -1, -1
    };
    struct fake_sender sender;
    int rc;

    memset(&sender, 0, sizeof(sender));
    sender.results = results;
    sender.result_count = sizeof(results) / sizeof(results[0]);
    errno = 0;
    rc = udpxy_http_send_all_with(7, "x", 1U, fake_send, &sender);
    assert(rc == -1);
    assert(errno == EINTR);
    assert(sender.next_result == UDPXY_HTTP_SEND_EINTR_RETRY_LIMIT + 1U);
    assert(sender.output_length == 0U);
}

static void
test_zero_write_fails_with_epipe(void)
{
    errno = 0;
    assert(udpxy_http_send_all_with(7, "x", 1U, zero_send, NULL) == -1);
    assert(errno == EPIPE);
}

static void
test_fatal_error_is_propagated_without_retry(void)
{
    int calls = 0;

    errno = 0;
    assert(udpxy_http_send_all_with(7, "x", 1U, fatal_send, &calls) == -1);
    assert(errno == EAGAIN);
    assert(calls == 1);
}

static void
test_sender_cannot_advance_past_remaining_bytes(void)
{
    errno = 0;
    assert(udpxy_http_send_all_with(7, "x", 1U, oversized_send, NULL) == -1);
    assert(errno == EIO);
}

static void
test_status_page_generation_gate(void)
{
    assert(udpxy_http_status_page_ready(0, 1U, 1U));
    assert(udpxy_http_status_page_ready(0, 16U, 16U));
    assert(!udpxy_http_status_page_ready(-1, 1U, 16U));
    assert(!udpxy_http_status_page_ready(0, 0U, 16U));
    assert(!udpxy_http_status_page_ready(0, 17U, 16U));
    assert(!udpxy_http_status_page_ready(0, (size_t)-1, 16U));
}

static void
test_empty_message_and_invalid_arguments(void)
{
    assert(udpxy_http_send_all_with(7, NULL, 0U, zero_send, NULL) == 0);
    errno = 0;
    assert(udpxy_http_send_all_with(7, NULL, 1U, zero_send, NULL) == -1);
    assert(errno == EINVAL);
    errno = 0;
    assert(udpxy_http_send_all_with(7, "x", 1U, NULL, NULL) == -1);
    assert(errno == EINVAL);
}

int
main(void)
{
    test_short_writes_and_eintr_complete_the_response();
    test_repeated_eintr_is_bounded();
    test_zero_write_fails_with_epipe();
    test_fatal_error_is_propagated_without_retry();
    test_sender_cannot_advance_past_remaining_bytes();
    test_empty_message_and_invalid_arguments();
    test_status_page_generation_gate();
    puts("UDPXY HTTP bounded EINTR retry regression: PASS");
    puts("UDPXY HTTP response complete-send regression: PASS");
    puts("UDPXY HTTP status page send gate regression: PASS");
    return 0;
}
