#include <assert.h>
#include <errno.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>
#include <sys/types.h>

#include "../src/src/include/lprng_md5_file_read_policy.h"
#include "../src/src/include/lprng_md5_key_policy.h"

struct read_event {
    ssize_t result;
    int error;
    const char *data;
};

struct read_fixture {
    const struct read_event *events;
    size_t event_count;
    size_t next_event;
    size_t read_calls;
    unsigned char digest_input[64];
    size_t digest_length;
};

static ssize_t
fixture_read(int fd, void *buffer, size_t length, void *context)
{
    struct read_fixture *fixture = (struct read_fixture *)context;
    const struct read_event *event;

    assert(fd == 9);
    ++fixture->read_calls;
    if (fixture->next_event >= fixture->event_count) {
        errno = EIO;
        return -1;
    }

    event = &fixture->events[fixture->next_event++];
    if (event->result < 0) {
        errno = event->error;
        return -1;
    }
    if ((size_t)event->result <= length && event->result > 0) {
        assert(event->data != NULL);
        memcpy(buffer, event->data, (size_t)event->result);
    }
    return event->result;
}

static void
fixture_update(void *digest_context, const void *buffer, size_t length)
{
    struct read_fixture *fixture = (struct read_fixture *)digest_context;

    assert(length <= sizeof(fixture->digest_input) - fixture->digest_length);
    memcpy(fixture->digest_input + fixture->digest_length, buffer, length);
    fixture->digest_length += length;
}

#define EINTR_EVENT { -1, EINTR, NULL }
#define EOF_EVENT { 0, 0, NULL }

static void
test_eintr_retry_boundary(void)
{
    static const struct read_event events[] = {
        EINTR_EVENT, EINTR_EVENT, EINTR_EVENT, EINTR_EVENT,
        EINTR_EVENT, EINTR_EVENT, EINTR_EVENT, EINTR_EVENT,
        { 3, 0, "abc" }, EOF_EVENT
    };
    struct read_fixture fixture;

    memset(&fixture, 0, sizeof(fixture));
    fixture.events = events;
    fixture.event_count = sizeof(events) / sizeof(events[0]);

    assert(lprng_md5_file_read_update(9, &fixture, fixture_read,
                                      fixture_update, &fixture) == 0);
    assert(fixture.read_calls == 10);
    assert(fixture.digest_length == 3);
    assert(memcmp(fixture.digest_input, "abc", 3) == 0);
}

static void
test_repeated_eintr_fails_closed(void)
{
    static const struct read_event events[] = {
        EINTR_EVENT, EINTR_EVENT, EINTR_EVENT, EINTR_EVENT, EINTR_EVENT,
        EINTR_EVENT, EINTR_EVENT, EINTR_EVENT, EINTR_EVENT
    };
    struct read_fixture fixture;

    memset(&fixture, 0, sizeof(fixture));
    fixture.events = events;
    fixture.event_count = sizeof(events) / sizeof(events[0]);

    errno = 0;
    assert(lprng_md5_file_read_update(9, &fixture, fixture_read,
                                      fixture_update, &fixture) == -1);
    assert(errno == EINTR);
    assert(fixture.read_calls == LPRNG_MD5_FILE_MAX_EINTR_RETRIES + 1U);
    assert(fixture.digest_length == 0);
}

static void
test_positive_progress_resets_retry_budget(void)
{
    static const struct read_event events[] = {
        { 1, 0, "a" },
        EINTR_EVENT, EINTR_EVENT, EINTR_EVENT, EINTR_EVENT,
        EINTR_EVENT, EINTR_EVENT, EINTR_EVENT, EINTR_EVENT,
        { 2, 0, "bc" }, EOF_EVENT
    };
    struct read_fixture fixture;

    memset(&fixture, 0, sizeof(fixture));
    fixture.events = events;
    fixture.event_count = sizeof(events) / sizeof(events[0]);

    assert(lprng_md5_file_read_update(9, &fixture, fixture_read,
                                      fixture_update, &fixture) == 0);
    assert(fixture.digest_length == 3);
    assert(memcmp(fixture.digest_input, "abc", 3) == 0);
    assert(fixture.read_calls == 11);
}

static void
test_non_eintr_error_is_preserved(void)
{
    static const struct read_event events[] = {
        { 2, 0, "ok" }, { -1, EIO, NULL }
    };
    struct read_fixture fixture;

    memset(&fixture, 0, sizeof(fixture));
    fixture.events = events;
    fixture.event_count = sizeof(events) / sizeof(events[0]);

    errno = 0;
    assert(lprng_md5_file_read_update(9, &fixture, fixture_read,
                                      fixture_update, &fixture) == -1);
    assert(errno == EIO);
    assert(fixture.digest_length == 2);
    assert(memcmp(fixture.digest_input, "ok", 2) == 0);
}

static void
test_oversized_callback_result_is_rejected(void)
{
    static const struct read_event events[] = {
        { (ssize_t)LPRNG_MD5_FILE_READ_BUFFER_SIZE + 1, 0, NULL }
    };
    struct read_fixture fixture;

    memset(&fixture, 0, sizeof(fixture));
    fixture.events = events;
    fixture.event_count = sizeof(events) / sizeof(events[0]);

    errno = 0;
    assert(lprng_md5_file_read_update(9, &fixture, fixture_read,
                                      fixture_update, &fixture) == -1);
    assert(errno == EIO);
    assert(fixture.digest_length == 0);
}

static void
test_invalid_arguments_are_rejected(void)
{
    struct read_fixture fixture;

    memset(&fixture, 0, sizeof(fixture));
    errno = 0;
    assert(lprng_md5_file_read_update(9, NULL, fixture_read,
                                      fixture_update, &fixture) == -1);
    assert(errno == EINVAL);
    assert(lprng_md5_file_read_update(-1, &fixture, fixture_read,
                                      fixture_update, &fixture) == -1);
    assert(errno == EINVAL);
}

static void
test_key_copy_terminates_the_largest_fitting_value(void)
{
    char destination[16];
    size_t copied = 99;

    memset(destination, 'x', sizeof(destination));
    assert(lprng_md5_key_copy(destination, sizeof(destination),
                              "123456789012345", &copied) == 0);
    assert(copied == 15);
    assert(memcmp(destination, "123456789012345", 15) == 0);
    assert(destination[15] == '\0');
}

static void
test_key_copy_rejects_truncation(void)
{
    char destination[16];
    size_t copied = 99;

    memset(destination, 'x', sizeof(destination));
    errno = 0;
    assert(lprng_md5_key_copy(destination, sizeof(destination),
                              "1234567890123456", &copied) == -1);
    assert(errno == EOVERFLOW);
    assert(destination[0] == '\0');
    assert(copied == 0);
}

static void
test_key_copy_handles_empty_and_invalid_inputs(void)
{
    char destination[4] = { 'x', 'x', 'x', 'x' };
    size_t copied = 99;

    assert(lprng_md5_key_copy(destination, sizeof(destination), "",
                              &copied) == 0);
    assert(copied == 0);
    assert(destination[0] == '\0');

    errno = 0;
    assert(lprng_md5_key_copy(destination, 0, "key", &copied) == -1);
    assert(errno == EINVAL);
    errno = 0;
    assert(lprng_md5_key_copy(NULL, sizeof(destination), "key",
                              &copied) == -1);
    assert(errno == EINVAL);
}

int
main(void)
{
    test_key_copy_terminates_the_largest_fitting_value();
    test_key_copy_rejects_truncation();
    test_key_copy_handles_empty_and_invalid_inputs();
    test_eintr_retry_boundary();
    test_repeated_eintr_fails_closed();
    test_positive_progress_resets_retry_budget();
    test_non_eintr_error_is_preserved();
    test_oversized_callback_result_is_rejected();
    test_invalid_arguments_are_rejected();
    puts("PASS: LPRng MD5 file reads require complete input and bound EINTR");
    return 0;
}
