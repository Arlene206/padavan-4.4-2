#include <assert.h>
#include <errno.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>

#include "samba_daemon_policy.h"
#include "service_start_status.h"

struct fake_daemon {
	const enum process_presence *states;
	size_t state_count;
	size_t next_state;
	int state_errno;
	unsigned int slept_us;
	int sleep_status;
	int sleep_errno;
};

static enum process_presence
fake_get_presence(void *context, const char *daemon)
{
	struct fake_daemon *fake = (struct fake_daemon *)context;
	enum process_presence state;

	assert(strcmp(daemon, "nmbd") == 0);
	if (fake->next_state < fake->state_count)
		state = fake->states[fake->next_state++];
	else {
		fake->next_state++;
		state = PROCESS_PRESENCE_ABSENT;
	}
	if (state == PROCESS_PRESENCE_UNKNOWN)
		errno = fake->state_errno ? fake->state_errno : EIO;
	return state;
}

static int
fake_sleep_us(void *context, unsigned int microseconds)
{
	struct fake_daemon *fake = (struct fake_daemon *)context;

	fake->slept_us += microseconds;
	if (fake->sleep_status != 0) {
		errno = fake->sleep_errno ? fake->sleep_errno : EIO;
		return -1;
	}
	return 0;
}

static const struct samba_daemon_wait_ops fake_ops = {
	fake_get_presence,
	fake_sleep_us
};


static void
test_retries_transient_inventory_race_before_first_running_sample(void)
{
	const enum process_presence states[] = {
		PROCESS_PRESENCE_UNKNOWN,
		PROCESS_PRESENCE_RUNNING,
		PROCESS_PRESENCE_RUNNING
	};
	struct fake_daemon fake = { states, 3, 0, EAGAIN, 0, 0, 0 };

	assert(samba_daemon_wait_for_stable_presence("nmbd", 3,
						     &fake_ops, &fake) == 0);
	assert(fake.next_state == 3);
	assert(fake.slept_us == 600000U);
}

static void
test_retries_transient_inventory_race_during_stability_sample(void)
{
	const enum process_presence states[] = {
		PROCESS_PRESENCE_RUNNING,
		PROCESS_PRESENCE_UNKNOWN,
		PROCESS_PRESENCE_RUNNING,
		PROCESS_PRESENCE_RUNNING
	};
	struct fake_daemon fake = { states, 4, 0, EAGAIN, 0, 0, 0 };

	assert(samba_daemon_wait_for_stable_presence("nmbd", 4,
						     &fake_ops, &fake) == 0);
	assert(fake.next_state == 4);
	assert(fake.slept_us == 1100000U);
}

static void
test_eagain_exhaustion_returns_bounded_timeout(void)
{
	const enum process_presence states[] = {
		PROCESS_PRESENCE_UNKNOWN,
		PROCESS_PRESENCE_UNKNOWN,
		PROCESS_PRESENCE_UNKNOWN
	};
	struct fake_daemon fake = { states, 3, 0, EAGAIN, 0, 0, 0 };

	errno = 0;
	assert(samba_daemon_wait_for_stable_presence("nmbd", 3,
						     &fake_ops, &fake) == -1);
	assert(errno == ETIMEDOUT);
	assert(fake.next_state == 3);
	assert(fake.slept_us == 200000U);
}

static void
test_stop_errno_survives_diagnostic_logging(void)
{
	int stop_errno, result_errno;

	/* kill_services() returns an errno-backed failure; logmessage may clobber it. */
	errno = ENOENT;
	stop_errno = rc_service_stop_failure_errno(-1, errno);
	assert(stop_errno == ENOENT);
	errno = EBADF; /* The diagnostic logger may overwrite errno. */
	rc_service_lifecycle_restore_errno(stop_errno);
	assert(errno == ENOENT);
	errno = EACCES; /* Storage-lock release is another cleanup boundary. */
	rc_service_lifecycle_restore_errno(stop_errno);
	assert(errno == ENOENT);

	/* restart_nmbd() must restore its operation error after snapshot and lock cleanup. */
	errno = ENOTDIR;
	result_errno = rc_service_stop_failure_errno(-1, errno);
	errno = EBADF; /* Snapshot release may replace the operation errno. */
	errno = EACCES; /* Storage-lock release may replace it again. */
	rc_service_lifecycle_restore_errno(result_errno);
	assert(errno == ENOTDIR);

	assert(rc_service_stop_failure_errno(0, EACCES) == 0);
	assert(rc_service_stop_failure_errno(ETIMEDOUT, EACCES) == ETIMEDOUT);
	assert(rc_service_stop_failure_errno(-1, 0) == EIO);
}

int
main(void)
{
	test_stop_errno_survives_diagnostic_logging();
	test_retries_transient_inventory_race_before_first_running_sample();
	test_retries_transient_inventory_race_during_stability_sample();
	test_eagain_exhaustion_returns_bounded_timeout();

	assert(!samba_failed_start_may_leave_daemon(PROCESS_PRESENCE_ABSENT));
	assert(samba_stop_error_compensated_by_absence(
		-1, PROCESS_PRESENCE_ABSENT));
	assert(samba_stop_error_compensated_by_absence(
		EPERM, PROCESS_PRESENCE_ABSENT));
	assert(!samba_stop_error_compensated_by_absence(
		0, PROCESS_PRESENCE_ABSENT));
	assert(!samba_stop_error_compensated_by_absence(
		-1, PROCESS_PRESENCE_RUNNING));
	assert(!samba_stop_error_compensated_by_absence(
		EPERM, PROCESS_PRESENCE_UNKNOWN));
	assert(!samba_stop_error_compensated_by_absence(
		-1, (enum process_presence)9));
	assert(samba_failed_start_may_leave_daemon(PROCESS_PRESENCE_RUNNING));
	assert(samba_failed_start_may_leave_daemon(PROCESS_PRESENCE_UNKNOWN));
	assert(samba_failed_start_may_leave_daemon((enum process_presence)9));

	{
		const enum process_presence states[] = {
			PROCESS_PRESENCE_ABSENT,
			PROCESS_PRESENCE_RUNNING,
			PROCESS_PRESENCE_RUNNING
		};
		struct fake_daemon fake = { states, 3, 0, 0, 0, 0, 0 };

		assert(samba_daemon_wait_for_stable_presence("nmbd", 3,
							     &fake_ops, &fake) == 0);
		assert(fake.next_state == 3);
		assert(fake.slept_us == 600000U);
	}

	{
		const enum process_presence states[] = {
			PROCESS_PRESENCE_RUNNING,
			PROCESS_PRESENCE_ABSENT,
			PROCESS_PRESENCE_ABSENT
		};
		struct fake_daemon fake = { states, 3, 0, 0, 0, 0, 0 };

		errno = 0;
		assert(samba_daemon_wait_for_stable_presence("nmbd", 2,
							     &fake_ops, &fake) == -1);
		assert(errno == ETIMEDOUT);
		assert(fake.next_state == 3);
		assert(fake.slept_us == 600000U);
	}

	{
		const enum process_presence states[] = {
			PROCESS_PRESENCE_UNKNOWN
		};
		struct fake_daemon fake = { states, 1, 0, EACCES, 0, 0, 0 };

		errno = 0;
		assert(samba_daemon_wait_for_stable_presence("nmbd", 2,
							     &fake_ops, &fake) == -1);
		assert(errno == EACCES);
		assert(fake.next_state == 1 && fake.slept_us == 0);
	}

	{
		const enum process_presence states[] = {
			PROCESS_PRESENCE_RUNNING,
			PROCESS_PRESENCE_UNKNOWN
		};
		struct fake_daemon fake = { states, 2, 0, EPERM, 0, 0, 0 };

		errno = 0;
		assert(samba_daemon_wait_for_stable_presence("nmbd", 2,
							     &fake_ops, &fake) == -1);
		assert(errno == EPERM);
		assert(fake.next_state == 2 && fake.slept_us == 500000U);
	}

	{
		const enum process_presence states[] = {
			(enum process_presence)9
		};
		struct fake_daemon fake = { states, 1, 0, 0, 0, 0, 0 };

		errno = 0;
		assert(samba_daemon_wait_for_stable_presence("nmbd", 1,
							     &fake_ops, &fake) == -1);
		assert(errno == EIO);
		assert(fake.next_state == 1 && fake.slept_us == 0);
	}

	{
		struct fake_daemon fake = { NULL, 0, 0, 0, 0, 0, 0 };

		errno = 0;
		assert(samba_daemon_wait_for_stable_presence("nmbd", 0,
							     &fake_ops, &fake) == -1);
		assert(errno == EINVAL);
		assert(fake.next_state == 0 && fake.slept_us == 0);
	}

	{
		struct fake_daemon fake = { NULL, 0, 0, 0, 0, 0, 0 };

		errno = 0;
		assert(samba_daemon_wait_for_stable_presence("nmbd", 1,
							     NULL, &fake) == -1);
		assert(errno == EINVAL);
	}


	{
		const enum process_presence states[] = { PROCESS_PRESENCE_RUNNING };
		struct fake_daemon fake = { states, 1, 0, 0, 0, -1, EACCES };

		errno = 0;
		assert(samba_daemon_wait_for_stable_presence("nmbd", 2,
							     &fake_ops, &fake) == -1);
		assert(errno == EACCES);
		assert(fake.next_state == 1 && fake.slept_us == 500000U);
	}

	puts("Samba tri-state daemon readiness policy: PASS");
	return 0;
}
