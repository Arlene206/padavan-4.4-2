#include <errno.h>
#include <stdio.h>
#include <string.h>

#include "service_daemon_wait_policy.h"

#define MAX_EVENTS 16U
#define CHECK(condition) do { \
	if (!(condition)) { \
		fprintf(stderr, "FAIL %s:%d: %s (errno=%d)\n", __FILE__, __LINE__, #condition, errno); \
		return 1; \
	} \
} while (0)

struct fake_wait {
	const char *expected_daemon;
	int states[MAX_EVENTS];
	int errors[MAX_EVENTS];
	unsigned int state_count;
	unsigned int state_index;
	unsigned int delays[MAX_EVENTS];
	unsigned int delay_count;
	int sleep_error;
};

static int
fake_is_running(void *context, const char *daemon)
{
	struct fake_wait *fake = (struct fake_wait *)context;
	unsigned int index;
	int state;

	if (!fake || !daemon || !fake->expected_daemon ||
	    strcmp(daemon, fake->expected_daemon) != 0) {
		errno = EINVAL;
		return PROCESS_PRESENCE_UNKNOWN;
	}
	index = fake->state_index;
	if (index >= fake->state_count) {
		errno = EIO;
		return PROCESS_PRESENCE_UNKNOWN;
	}
	fake->state_index++;
	state = fake->states[index];
	if (fake->errors[index] > 0)
		errno = fake->errors[index];
	else if (state == PROCESS_PRESENCE_UNKNOWN && fake->errors[index] == 0)
		errno = EIO;
	return state;
}

static int
fake_sleep_us(void *context, unsigned int microseconds)
{
	struct fake_wait *fake = (struct fake_wait *)context;

	if (!fake || fake->delay_count >= MAX_EVENTS) {
		errno = EOVERFLOW;
		return -1;
	}
	fake->delays[fake->delay_count++] = microseconds;
	if (fake->sleep_error != 0) {
		if (fake->sleep_error > 0)
			errno = fake->sleep_error;
		return -1;
	}
	return 0;
}

static void
fake_reset(struct fake_wait *fake)
{
	memset(fake, 0, sizeof(*fake));
	fake->expected_daemon = "detect_link";
}

static void
fake_set_states(struct fake_wait *fake, const int *states,
		const int *errors, unsigned int count)
{
	unsigned int i;

	fake->state_count = count;
	for (i = 0; i < count; i++) {
		fake->states[i] = states[i];
		fake->errors[i] = errors ? errors[i] : 0;
	}
}

static const struct service_daemon_wait_ops fake_ops = {
	fake_is_running,
	fake_sleep_us
};

static int
test_absent_pid_file_then_stable_ready_identity(void)
{
	struct fake_wait fake;
	const int states[] = {
		PROCESS_PRESENCE_ABSENT,
		PROCESS_PRESENCE_ABSENT,
		PROCESS_PRESENCE_RUNNING,
		PROCESS_PRESENCE_RUNNING
	};

	fake_reset(&fake);
	fake_set_states(&fake, states, NULL, 4);
	CHECK(service_daemon_wait_for_stable_presence("detect_link", 8,
						      &fake_ops, &fake) == 0);
	CHECK(fake.state_index == 4);
	CHECK(fake.delay_count == 3);
	CHECK(fake.delays[0] == 100000U);
	CHECK(fake.delays[1] == 100000U);
	CHECK(fake.delays[2] == 500000U);
	return 0;
}

static int
test_live_process_without_pidfile_retries_until_stable_ready(void)
{
	struct fake_wait fake;
	const int states[] = {
		PROCESS_PRESENCE_UNKNOWN,
		PROCESS_PRESENCE_ABSENT,
		PROCESS_PRESENCE_RUNNING,
		PROCESS_PRESENCE_RUNNING
	};
	const int errors[] = { EAGAIN, 0, 0, 0 };

	fake_reset(&fake);
	fake_set_states(&fake, states, errors, 4);
	CHECK(service_daemon_wait_for_stable_presence("detect_link", 8,
						      &fake_ops, &fake) == 0);
	CHECK(fake.state_index == 4);
	CHECK(fake.delay_count == 3);
	CHECK(fake.delays[0] == 100000U);
	CHECK(fake.delays[1] == 100000U);
	CHECK(fake.delays[2] == 500000U);
	return 0;
}

static int
test_pidfile_eagain_after_stability_probe_reenters_bounded_wait(void)
{
	struct fake_wait fake;
	const int states[] = {
		PROCESS_PRESENCE_RUNNING,
		PROCESS_PRESENCE_UNKNOWN,
		PROCESS_PRESENCE_RUNNING,
		PROCESS_PRESENCE_RUNNING
	};
	const int errors[] = { 0, EAGAIN, 0, 0 };

	fake_reset(&fake);
	fake.expected_daemon = "detect_internet";
	fake_set_states(&fake, states, errors, 4);
	CHECK(service_daemon_wait_for_stable_presence("detect_internet", 2,
						      &fake_ops, &fake) == 0);
	CHECK(fake.state_index == 4);
	CHECK(fake.delay_count == 3);
	CHECK(fake.delays[0] == 500000U);
	CHECK(fake.delays[1] == 100000U);
	CHECK(fake.delays[2] == 500000U);
	return 0;
}

static int
test_persistent_pidfile_eagain_exhausts_bounded_wait(void)
{
	struct fake_wait fake;
	const int states[] = {
		PROCESS_PRESENCE_UNKNOWN,
		PROCESS_PRESENCE_UNKNOWN,
		PROCESS_PRESENCE_UNKNOWN
	};
	const int errors[] = { EAGAIN, EAGAIN, EAGAIN };

	fake_reset(&fake);
	fake_set_states(&fake, states, errors, 3);
	errno = 0;
	CHECK(service_daemon_wait_for_stable_presence("detect_link", 3,
						      &fake_ops, &fake) == -1);
	CHECK(errno == ETIMEDOUT);
	CHECK(fake.state_index == 3);
	CHECK(fake.delay_count == 3);
	CHECK(fake.delays[0] == 100000U);
	CHECK(fake.delays[1] == 100000U);
	CHECK(fake.delays[2] == 100000U);
	return 0;
}

static int
test_detect_internet_daemon_reaches_stable_pidfile_readiness(void)
{
	struct fake_wait fake;
	const int states[] = {
		PROCESS_PRESENCE_ABSENT,
		PROCESS_PRESENCE_ABSENT,
		PROCESS_PRESENCE_RUNNING,
		PROCESS_PRESENCE_RUNNING
	};

	fake_reset(&fake);
	fake.expected_daemon = "detect_internet";
	fake_set_states(&fake, states, NULL, 4);
	CHECK(service_daemon_wait_for_stable_presence("detect_internet", 8,
						      &fake_ops, &fake) == 0);
	CHECK(fake.state_index == 4);
	CHECK(fake.delay_count == 3);
	CHECK(fake.delays[0] == 100000U);
	CHECK(fake.delays[1] == 100000U);
	CHECK(fake.delays[2] == 500000U);
	return 0;
}

static int
test_transient_daemon_exit_is_not_reported_ready(void)
{
	struct fake_wait fake;
	const int states[] = {
		PROCESS_PRESENCE_RUNNING,
		PROCESS_PRESENCE_ABSENT,
		PROCESS_PRESENCE_ABSENT
	};

	fake_reset(&fake);
	fake_set_states(&fake, states, NULL, 3);
	errno = 0;
	CHECK(service_daemon_wait_for_stable_presence("detect_link", 2,
						      &fake_ops, &fake) == -1);
	CHECK(errno == ETIMEDOUT);
	CHECK(fake.state_index == 3);
	CHECK(fake.delay_count == 3);
	CHECK(fake.delays[0] == 500000U);
	CHECK(fake.delays[1] == 100000U);
	CHECK(fake.delays[2] == 100000U);
	return 0;
}

static int
test_unknown_pid_file_state_fails_immediately(void)
{
	struct fake_wait fake;
	const int states[] = { PROCESS_PRESENCE_UNKNOWN };
	const int errors[] = { EACCES };

	fake_reset(&fake);
	fake_set_states(&fake, states, errors, 1);
	errno = 0;
	CHECK(service_daemon_wait_for_stable_presence("detect_link", 8,
						      &fake_ops, &fake) == -1);
	CHECK(errno == EACCES);
	CHECK(fake.state_index == 1);
	CHECK(fake.delay_count == 0);
	return 0;
}

static int
test_identity_disappearing_after_first_probe_fails(void)
{
	struct fake_wait fake;
	const int states[] = {
		PROCESS_PRESENCE_RUNNING,
		PROCESS_PRESENCE_UNKNOWN
	};
	const int errors[] = { 0, EIO };

	fake_reset(&fake);
	fake_set_states(&fake, states, errors, 2);
	errno = 0;
	CHECK(service_daemon_wait_for_stable_presence("detect_link", 8,
						      &fake_ops, &fake) == -1);
	CHECK(errno == EIO);
	CHECK(fake.state_index == 2);
	CHECK(fake.delay_count == 1);
	CHECK(fake.delays[0] == 500000U);
	return 0;
}

static int
test_unknown_probe_without_errno_does_not_inherit_absence_error(void)
{
	struct fake_wait fake;
	const int states[] = {
		PROCESS_PRESENCE_ABSENT,
		PROCESS_PRESENCE_UNKNOWN
	};
	const int errors[] = { ENOENT, -1 };

	fake_reset(&fake);
	fake_set_states(&fake, states, errors, 2);
	errno = 0;
	CHECK(service_daemon_wait_for_stable_presence("detect_link", 2,
						      &fake_ops, &fake) == -1);
	CHECK(errno == EIO);
	CHECK(fake.state_index == 2);
	CHECK(fake.delay_count == 1);
	CHECK(fake.delays[0] == 100000U);
	return 0;
}

static int
test_sleep_failure_without_errno_does_not_inherit_probe_error(void)
{
	struct fake_wait fake;
	const int states[] = { PROCESS_PRESENCE_RUNNING };

	fake_reset(&fake);
	fake_set_states(&fake, states, NULL, 1);
	fake.sleep_error = -1;
	errno = ENOENT;
	CHECK(service_daemon_wait_for_stable_presence("detect_link", 8,
						      &fake_ops, &fake) == -1);
	CHECK(errno == EIO);
	CHECK(fake.state_index == 1);
	CHECK(fake.delay_count == 1);
	return 0;
}

static int
test_wait_sleep_failure_propagates(void)
{
	struct fake_wait fake;
	const int states[] = { PROCESS_PRESENCE_RUNNING };

	fake_reset(&fake);
	fake_set_states(&fake, states, NULL, 1);
	fake.sleep_error = EBUSY;
	errno = 0;
	CHECK(service_daemon_wait_for_stable_presence("detect_link", 8,
						      &fake_ops, &fake) == -1);
	CHECK(errno == EBUSY);
	CHECK(fake.state_index == 1);
	CHECK(fake.delay_count == 1);
	return 0;
}

static int
test_invalid_policy_arguments_fail_closed(void)
{
	CHECK(service_daemon_wait_for_stable_presence("detect_link", 0,
						      &fake_ops, NULL) == -1);
	CHECK(errno == EINVAL);
	return 0;
}

int
main(void)
{
	CHECK(test_absent_pid_file_then_stable_ready_identity() == 0);
	CHECK(test_live_process_without_pidfile_retries_until_stable_ready() == 0);
	CHECK(test_pidfile_eagain_after_stability_probe_reenters_bounded_wait() == 0);
	CHECK(test_persistent_pidfile_eagain_exhausts_bounded_wait() == 0);
	CHECK(test_detect_internet_daemon_reaches_stable_pidfile_readiness() == 0);
	CHECK(test_transient_daemon_exit_is_not_reported_ready() == 0);
	CHECK(test_unknown_pid_file_state_fails_immediately() == 0);
	CHECK(test_identity_disappearing_after_first_probe_fails() == 0);
	CHECK(test_unknown_probe_without_errno_does_not_inherit_absence_error() == 0);
	CHECK(test_sleep_failure_without_errno_does_not_inherit_probe_error() == 0);
	CHECK(test_wait_sleep_failure_propagates() == 0);
	CHECK(test_invalid_policy_arguments_fail_closed() == 0);
	puts("service detached-daemon readiness policy: PASS");
	return 0;
}
