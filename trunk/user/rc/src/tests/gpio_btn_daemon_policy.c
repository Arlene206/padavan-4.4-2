#include <errno.h>
#include <stdio.h>

#include "gpio_btn_daemon_policy.h"

#define CHECK(condition) do { \
	if (!(condition)) { \
		fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__, #condition); \
		return 1; \
	} \
} while (0)

static int
test_running_daemon_satisfies_start(void)
{
	CHECK(gpio_btn_start_policy_status(0, PROCESS_PRESENCE_RUNNING) == 0);
	CHECK(gpio_btn_start_policy_status(0, PROCESS_PRESENCE_RUNNING) == 0);
	return 0;
}

static int
test_missing_daemon_fails_start(void)
{
	CHECK(gpio_btn_start_policy_status(0, PROCESS_PRESENCE_ABSENT) == ESRCH);
	return 0;
}

static int
test_unknown_inventory_fails_closed(void)
{
	CHECK(gpio_btn_start_policy_status(0, PROCESS_PRESENCE_UNKNOWN) == EIO);
	CHECK(gpio_btn_start_policy_status(0, (enum process_presence)99) == EIO);
	return 0;
}

static int
test_launcher_error_is_preserved(void)
{
	CHECK(gpio_btn_start_policy_status(EIO, PROCESS_PRESENCE_UNKNOWN) == EIO);
	CHECK(gpio_btn_start_policy_status(EBUSY, PROCESS_PRESENCE_RUNNING) == EBUSY);
	CHECK(gpio_btn_start_policy_status(-1, PROCESS_PRESENCE_ABSENT) == -1);
	return 0;
}

struct startup_wait_fixture {
	int result;
	int error;
	unsigned int calls;
	unsigned int seconds;
};

static int
fixture_startup_wait(void *context, unsigned int seconds)
{
	struct startup_wait_fixture *fixture =
		(struct startup_wait_fixture *)context;

	fixture->calls++;
	fixture->seconds = seconds;
	if (fixture->error != 0)
		errno = fixture->error;
	return fixture->result;
}

static int
test_startup_wait_status_preserves_interruption(void)
{
	struct startup_wait_fixture fixture;

	fixture.result = 0;
	fixture.error = 0;
	fixture.calls = 0;
	fixture.seconds = 0;
	CHECK(gpio_btn_start_wait_status_with(
		fixture_startup_wait, &fixture, 1U) == 0);
	CHECK(fixture.calls == 1U && fixture.seconds == 1U);

	fixture.result = -1;
	fixture.error = EINTR;
	fixture.calls = 0;
	errno = 0;
	CHECK(gpio_btn_start_wait_status_with(
		fixture_startup_wait, &fixture, 1U) == EINTR);
	CHECK(fixture.calls == 1U);

	fixture.result = -1;
	fixture.error = 0;
	fixture.calls = 0;
	errno = EINTR;
	CHECK(gpio_btn_start_wait_status_with(
		fixture_startup_wait, &fixture, 1U) == EIO);
	CHECK(fixture.calls == 1U);

	errno = 0;
	CHECK(gpio_btn_start_wait_status_with(NULL, &fixture, 1U) == EINVAL);
	CHECK(errno == EINVAL);
	CHECK(gpio_btn_start_wait_status_with(
		fixture_startup_wait, &fixture, 0U) == EINVAL);
	CHECK(errno == EINVAL);
	return 0;
}

int
main(void)
{
	CHECK(test_running_daemon_satisfies_start() == 0);
	CHECK(test_missing_daemon_fails_start() == 0);
	CHECK(test_launcher_error_is_preserved() == 0);
	CHECK(test_unknown_inventory_fails_closed() == 0);
	CHECK(test_startup_wait_status_preserves_interruption() == 0);
	puts("GPIO button daemon startup postcondition policy: PASS");
	return 0;
}
