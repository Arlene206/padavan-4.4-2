#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include <string.h>

#include "usb_printer_start_policy.h"

struct fixture {
	enum process_presence states[PROCESS_PRESENCE_START_PROBE_ATTEMPTS];
	int scan_errors[PROCESS_PRESENCE_START_PROBE_ATTEMPTS];
	unsigned int state_count;
	unsigned int state_index;
	unsigned int waits[PROCESS_PRESENCE_START_PROBE_ATTEMPTS];
	unsigned int wait_count;
	int wait_error;
};

static enum process_presence
scan_presence(void *opaque, int *scan_error)
{
	struct fixture *fixture = (struct fixture *)opaque;
	unsigned int index = fixture->state_index++;

	assert(index < fixture->state_count);
	if (scan_error)
		*scan_error = fixture->scan_errors[index];
	return fixture->states[index];
}

static int
wait_seconds(unsigned int seconds, void *opaque)
{
	struct fixture *fixture = (struct fixture *)opaque;
	unsigned int index = fixture->wait_count++;

	assert(index < PROCESS_PRESENCE_START_PROBE_ATTEMPTS);
	fixture->waits[index] = seconds;
	return fixture->wait_error;
}

static void
test_confirmed_absence_allows_new_launch_without_wait(void)
{
	struct fixture fixture;
	enum process_presence presence = PROCESS_PRESENCE_UNKNOWN;
	int scan_error = -1, failure_status = -1;

	memset(&fixture, 0, sizeof(fixture));
	fixture.states[0] = PROCESS_PRESENCE_ABSENT;
	fixture.state_count = 1;
	errno = EBUSY;
	assert(usb_printer_start_policy_preflight(
		scan_presence, wait_seconds, &fixture, &presence,
		&scan_error, &failure_status) == 0);
	assert(presence == PROCESS_PRESENCE_ABSENT);
	assert(scan_error == 0 && failure_status == 0);
	assert(fixture.state_index == 1 && fixture.wait_count == 0);
	assert(errno == 0);
}

static void
test_confirmed_running_suppresses_duplicate_launch(void)
{
	struct fixture fixture;
	enum process_presence presence = PROCESS_PRESENCE_UNKNOWN;
	int scan_error = -1, failure_status = -1;

	memset(&fixture, 0, sizeof(fixture));
	fixture.states[0] = PROCESS_PRESENCE_RUNNING;
	fixture.state_count = 1;
	assert(usb_printer_start_policy_preflight(
		scan_presence, wait_seconds, &fixture, &presence,
		&scan_error, &failure_status) == 0);
	assert(presence == PROCESS_PRESENCE_RUNNING);
	assert(failure_status == 0 && scan_error == 0);
	assert(fixture.state_index == 1 && fixture.wait_count == 0);
}

static void
test_transient_eagain_retries_until_running(void)
{
	struct fixture fixture;
	enum process_presence presence = PROCESS_PRESENCE_UNKNOWN;
	int scan_error = -1, failure_status = -1;

	memset(&fixture, 0, sizeof(fixture));
	fixture.states[0] = PROCESS_PRESENCE_UNKNOWN;
	fixture.scan_errors[0] = EAGAIN;
	fixture.states[1] = PROCESS_PRESENCE_RUNNING;
	fixture.state_count = 2;
	assert(usb_printer_start_policy_preflight(
		scan_presence, wait_seconds, &fixture, &presence,
		&scan_error, &failure_status) == 0);
	assert(presence == PROCESS_PRESENCE_RUNNING);
	assert(failure_status == 0 && scan_error == 0);
	assert(fixture.state_index == 2 && fixture.wait_count == 1);
	assert(fixture.waits[0] == PROCESS_PRESENCE_START_RETRY_WAIT_SECONDS);
}

static void
test_transient_eagain_retries_until_absent(void)
{
	struct fixture fixture;
	enum process_presence presence = PROCESS_PRESENCE_UNKNOWN;
	int scan_error = -1, failure_status = -1;

	memset(&fixture, 0, sizeof(fixture));
	fixture.states[0] = PROCESS_PRESENCE_UNKNOWN;
	fixture.scan_errors[0] = EAGAIN;
	fixture.states[1] = PROCESS_PRESENCE_ABSENT;
	fixture.state_count = 2;
	assert(usb_printer_start_policy_preflight(
		scan_presence, wait_seconds, &fixture, &presence,
		&scan_error, &failure_status) == 0);
	assert(presence == PROCESS_PRESENCE_ABSENT);
	assert(failure_status == 0 && scan_error == 0);
	assert(fixture.state_index == 2 && fixture.wait_count == 1);
}

static void
test_repeated_eagain_times_out_with_inter_probe_waits_only(void)
{
	struct fixture fixture;
	enum process_presence presence = PROCESS_PRESENCE_ABSENT;
	int scan_error = 0, failure_status = 0;
	unsigned int i;

	memset(&fixture, 0, sizeof(fixture));
	for (i = 0; i < PROCESS_PRESENCE_START_PROBE_ATTEMPTS; ++i) {
		fixture.states[i] = PROCESS_PRESENCE_UNKNOWN;
		fixture.scan_errors[i] = EAGAIN;
	}
	fixture.state_count = PROCESS_PRESENCE_START_PROBE_ATTEMPTS;
	errno = 0;
	assert(usb_printer_start_policy_preflight(
		scan_presence, wait_seconds, &fixture, &presence,
		&scan_error, &failure_status) == -1);
	assert(failure_status == ETIMEDOUT && errno == ETIMEDOUT);
	assert(presence == PROCESS_PRESENCE_UNKNOWN && scan_error == EAGAIN);
	assert(fixture.state_index == PROCESS_PRESENCE_START_PROBE_ATTEMPTS);
	assert(fixture.wait_count == PROCESS_PRESENCE_START_PROBE_ATTEMPTS - 1U);
}

static void
test_permanent_unknown_fails_closed_without_retry(void)
{
	struct fixture fixture;
	enum process_presence presence = PROCESS_PRESENCE_RUNNING;
	int scan_error = -1, failure_status = 0;

	memset(&fixture, 0, sizeof(fixture));
	fixture.states[0] = PROCESS_PRESENCE_UNKNOWN;
	fixture.scan_errors[0] = EACCES;
	fixture.state_count = 1;
	assert(usb_printer_start_policy_preflight(
		scan_presence, wait_seconds, &fixture, &presence,
		&scan_error, &failure_status) == -1);
	assert(failure_status == EACCES && errno == EACCES);
	assert(presence == PROCESS_PRESENCE_UNKNOWN && scan_error == EACCES);
	assert(fixture.state_index == 1 && fixture.wait_count == 0);
}

static void
test_missing_errno_and_invalid_enum_fail_closed(void)
{
	struct fixture fixture;
	enum process_presence presence = PROCESS_PRESENCE_ABSENT;
	int scan_error = -1, failure_status = 0;

	memset(&fixture, 0, sizeof(fixture));
	fixture.states[0] = PROCESS_PRESENCE_UNKNOWN;
	fixture.state_count = 1;
	assert(usb_printer_start_policy_preflight(
		scan_presence, wait_seconds, &fixture, &presence,
		&scan_error, &failure_status) == -1);
	assert(failure_status == EIO && errno == EIO);
	assert(scan_error == 0 && fixture.wait_count == 0);

	memset(&fixture, 0, sizeof(fixture));
	fixture.states[0] = (enum process_presence)99;
	fixture.state_count = 1;
	assert(usb_printer_start_policy_preflight(
		scan_presence, wait_seconds, &fixture, &presence,
		&scan_error, &failure_status) == -1);
	assert(failure_status == EIO && errno == EIO);
	assert(presence == PROCESS_PRESENCE_UNKNOWN);
	assert(fixture.state_index == 1 && fixture.wait_count == 0);
}

static void
test_wait_failure_preserves_errno_and_stops_probing(void)
{
	struct fixture fixture;
	enum process_presence presence = PROCESS_PRESENCE_RUNNING;
	int scan_error = 0, failure_status = 0;

	memset(&fixture, 0, sizeof(fixture));
	fixture.states[0] = PROCESS_PRESENCE_UNKNOWN;
	fixture.scan_errors[0] = EAGAIN;
	fixture.state_count = 1;
	fixture.wait_error = EBUSY;
	assert(usb_printer_start_policy_preflight(
		scan_presence, wait_seconds, &fixture, &presence,
		&scan_error, &failure_status) == -1);
	assert(failure_status == EBUSY && errno == EBUSY);
	assert(presence == PROCESS_PRESENCE_UNKNOWN && scan_error == EAGAIN);
	assert(fixture.state_index == 1 && fixture.wait_count == 1);
}

static void
test_invalid_arguments_fail_closed(void)
{
	struct fixture fixture;
	enum process_presence presence;
	int failure_status = 0;

	memset(&fixture, 0, sizeof(fixture));
	assert(usb_printer_start_policy_preflight(
		NULL, wait_seconds, &fixture, &presence, NULL,
		&failure_status) == -1);
	assert(failure_status == EINVAL && errno == EINVAL);
	assert(usb_printer_start_policy_preflight(
		scan_presence, wait_seconds, &fixture, NULL, NULL,
		&failure_status) == -1);
	assert(failure_status == EINVAL && errno == EINVAL);
	assert(usb_printer_start_policy_preflight(
		scan_presence, NULL, &fixture, &presence, NULL,
		&failure_status) == -1);
	assert(failure_status == EINVAL && errno == EINVAL);
	assert(usb_printer_start_policy_preflight(
		scan_presence, wait_seconds, &fixture, &presence, NULL,
		NULL) == -1);
	assert(errno == EINVAL);
}

int
main(void)
{
	test_confirmed_absence_allows_new_launch_without_wait();
	test_confirmed_running_suppresses_duplicate_launch();
	test_transient_eagain_retries_until_running();
	test_transient_eagain_retries_until_absent();
	test_repeated_eagain_times_out_with_inter_probe_waits_only();
	test_permanent_unknown_fails_closed_without_retry();
	test_missing_errno_and_invalid_enum_fail_closed();
	test_wait_failure_preserves_errno_and_stops_probing();
	test_invalid_arguments_fail_closed();
	puts("USB printer process-presence preflight retry policy: PASS");
	return 0;
}
