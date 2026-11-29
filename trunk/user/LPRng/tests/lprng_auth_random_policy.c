#include <assert.h>
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <string.h>
#include <sys/types.h>

#include "../src/src/include/lprng_auth_random_policy.h"

struct random_event {
	ssize_t result;
	int error;
	const char *data;
};

struct random_fixture {
	const struct random_event *events;
	size_t event_count;
	size_t next_event;
	int open_result;
	int open_error;
	int close_result;
	int close_error;
	int open_calls;
	int read_calls;
	int close_calls;
	int closed_fd;
	char opened_path[32];
	int opened_flags;
};

static int
fixture_open(const char *path, int flags, void *context)
{
	struct random_fixture *fixture = (struct random_fixture *)context;

	++fixture->open_calls;
	strncpy(fixture->opened_path, path, sizeof(fixture->opened_path) - 1);
	fixture->opened_path[sizeof(fixture->opened_path) - 1] = '\0';
	fixture->opened_flags = flags;
	if (fixture->open_result < 0 && fixture->open_error != 0)
		errno = fixture->open_error;
	return fixture->open_result;
}

static ssize_t
fixture_read(int fd, void *buffer, size_t length, void *context)
{
	struct random_fixture *fixture = (struct random_fixture *)context;
	const struct random_event *event;

	assert(fd == fixture->open_result);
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
	if (event->result > 0 && (size_t)event->result <= length) {
		assert(event->data != 0);
		memcpy(buffer, event->data, (size_t)event->result);
	}
	return event->result;
}

static int
fixture_close(int fd, void *context)
{
	struct random_fixture *fixture = (struct random_fixture *)context;

	++fixture->close_calls;
	fixture->closed_fd = fd;
	if (fixture->close_result < 0 && fixture->close_error != 0)
		errno = fixture->close_error;
	return fixture->close_result;
}

static void
reset_fixture(struct random_fixture *fixture)
{
	memset(fixture, 0, sizeof(*fixture));
	fixture->open_result = 7;
}

static int
fill_challenge(unsigned char *buffer, size_t length,
               struct random_fixture *fixture)
{
	return lprng_auth_random_fill(buffer, length, fixture_open,
		fixture_read, fixture_close, fixture);
}

static void
test_exact_fill_retries_interruptions_and_partial_reads(void)
{
	static const struct random_event events[] = {
		{ -1, EINTR, 0 }, { 2, 0, "ab" },
		{ -1, EINTR, 0 }, { 2, 0, "cd" }
	};
	struct random_fixture fixture;
	unsigned char bytes[4] = { 0, 0, 0, 0 };

	reset_fixture(&fixture);
	fixture.events = events;
	fixture.event_count = sizeof(events) / sizeof(events[0]);
	assert(fill_challenge(bytes, sizeof(bytes), &fixture) == 0);
	assert(memcmp(bytes, "abcd", sizeof(bytes)) == 0);
	assert(fixture.open_calls == 1 && fixture.read_calls == 4);
	assert(fixture.close_calls == 1 && fixture.closed_fd == 7);
	assert(strcmp(fixture.opened_path, "/dev/urandom") == 0);
	assert(fixture.opened_flags == O_RDONLY);
}

static void
test_repeated_eintr_is_bounded_and_closes_device(void)
{
	static const struct random_event events[] = {
		{ -1, EINTR, 0 }, { -1, EINTR, 0 }, { -1, EINTR, 0 },
		{ -1, EINTR, 0 }, { -1, EINTR, 0 }, { -1, EINTR, 0 },
		{ -1, EINTR, 0 }, { -1, EINTR, 0 }, { -1, EINTR, 0 }
	};
	struct random_fixture fixture;
	unsigned char bytes[1];

	reset_fixture(&fixture);
	fixture.events = events;
	fixture.event_count = sizeof(events) / sizeof(events[0]);
	errno = 0;
	assert(fill_challenge(bytes, sizeof(bytes), &fixture) == -1);
	assert(errno == EINTR);
	assert(fixture.read_calls == LPRNG_AUTH_RANDOM_MAX_EINTR_RETRIES + 1U);
	assert(fixture.close_calls == 1);
}

static void
test_eof_and_read_error_fail_closed(void)
{
	static const struct random_event eof_events[] = { { 0, 0, 0 } };
	static const struct random_event error_events[] = { { -1, EACCES, 0 } };
	struct random_fixture fixture;
	unsigned char bytes[2];

	reset_fixture(&fixture);
	fixture.events = eof_events;
	fixture.event_count = 1;
	errno = 0;
	assert(fill_challenge(bytes, sizeof(bytes), &fixture) == -1);
	assert(errno == EIO);
	assert(fixture.close_calls == 1);

	reset_fixture(&fixture);
	fixture.events = error_events;
	fixture.event_count = 1;
	errno = 0;
	assert(fill_challenge(bytes, sizeof(bytes), &fixture) == -1);
	assert(errno == EACCES);
	assert(fixture.close_calls == 1);
}

static void
test_overreported_read_and_close_failure_fail_closed(void)
{
	static const struct random_event oversized[] = { { 3, 0, "abc" } };
	static const struct random_event complete[] = { { 2, 0, "xy" } };
	struct random_fixture fixture;
	unsigned char bytes[2];

	reset_fixture(&fixture);
	fixture.events = oversized;
	fixture.event_count = 1;
	errno = 0;
	assert(fill_challenge(bytes, sizeof(bytes), &fixture) == -1);
	assert(errno == EIO);
	assert(fixture.close_calls == 1);

	reset_fixture(&fixture);
	fixture.events = complete;
	fixture.event_count = 1;
	fixture.close_result = -1;
	fixture.close_error = EIO;
	errno = 0;
	assert(fill_challenge(bytes, sizeof(bytes), &fixture) == -1);
	assert(errno == EIO);
	assert(fixture.close_calls == 1);
}

static void
test_open_and_argument_errors(void)
{
	struct random_fixture fixture;
	unsigned char bytes[2];

	reset_fixture(&fixture);
	fixture.open_result = -1;
	fixture.open_error = ENOENT;
	errno = 0;
	assert(fill_challenge(bytes, sizeof(bytes), &fixture) == -1);
	assert(errno == ENOENT);
	assert(fixture.close_calls == 0);
	assert(lprng_auth_random_fill(0, 2, fixture_open, fixture_read,
		fixture_close, &fixture) == -1);
	assert(errno == EINVAL);
	assert(lprng_auth_random_fill(bytes, 0, fixture_open, fixture_read,
		fixture_close, &fixture) == -1);
	assert(errno == EINVAL);
}

int
main(void)
{
	test_exact_fill_retries_interruptions_and_partial_reads();
	test_repeated_eintr_is_bounded_and_closes_device();
	test_eof_and_read_error_fail_closed();
	test_overreported_read_and_close_failure_fail_closed();
	test_open_and_argument_errors();
	puts("PASS: MD5 challenges require exact kernel CSPRNG output");
	return 0;
}
