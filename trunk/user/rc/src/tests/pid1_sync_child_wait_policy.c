#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include <string.h>

#include "pid1_sync_child_wait_policy.h"

#define FAKE_CHILD_PID ((pid_t)1234)
#define FAKE_WAIT_MAX 8U
#define FAKE_BACKOFF_MAX 4U

struct fake_wait_step {
	pid_t result;
	int error;
	int options;
	int queue_work;
};

struct fake_sync_wait {
	struct fake_wait_step wait_steps[FAKE_WAIT_MAX];
	unsigned int wait_count;
	unsigned int wait_index;
	int backoff_status[FAKE_BACKOFF_MAX];
	int backoff_error[FAKE_BACKOFF_MAX];
	unsigned int backoff_count;
	unsigned int backoff_index;
	int shutdown_pending;
	int shutdown_on_backoff_failure;
	int queued_work_pending;
	int queued_work_on_backoff_failure;
	unsigned int reaped_count;
	unsigned int reap_pending_count;
	unsigned int wait_error_count;
	unsigned int backoff_error_count;
	pid_t reaped_pid;
	int last_wait_error;
	int last_backoff_error;
};

static void
fake_add_wait(struct fake_sync_wait *fake, pid_t result, int error, int options)
{
	assert(fake->wait_count < FAKE_WAIT_MAX);
	fake->wait_steps[fake->wait_count].result = result;
	fake->wait_steps[fake->wait_count].error = error;
	fake->wait_steps[fake->wait_count].options = options;
	fake->wait_count++;
}

static void
fake_add_wait_with_work(struct fake_sync_wait *fake, pid_t result,
			int error, int options, int queue_work)
{
	fake_add_wait(fake, result, error, options);
	fake->wait_steps[fake->wait_count - 1U].queue_work = queue_work;
}

static void
fake_add_backoff(struct fake_sync_wait *fake, int status, int error)
{
	assert(fake->backoff_count < FAKE_BACKOFF_MAX);
	fake->backoff_status[fake->backoff_count] = status;
	fake->backoff_error[fake->backoff_count] = error;
	fake->backoff_count++;
}

static pid_t
fake_waitpid(pid_t pid, int *status, int options, void *context)
{
	struct fake_sync_wait *fake = (struct fake_sync_wait *)context;
	struct fake_wait_step *step;

	assert(pid == FAKE_CHILD_PID);
	assert(status == NULL);
	assert(fake->wait_index < fake->wait_count);
	step = &fake->wait_steps[fake->wait_index++];
	assert(options == step->options);
	if (step->queue_work)
		fake->queued_work_pending = 1;
	errno = step->error;
	return step->result;
}

static int
fake_backoff(void *context)
{
	struct fake_sync_wait *fake = (struct fake_sync_wait *)context;
	unsigned int index = fake->backoff_index++;

	assert(index < fake->backoff_count);
	errno = fake->backoff_error[index];
	if (fake->backoff_status[index] != 0 && fake->shutdown_on_backoff_failure)
		fake->shutdown_pending = 1;
	if (fake->backoff_status[index] != 0 && fake->queued_work_on_backoff_failure)
		fake->queued_work_pending = 1;
	return fake->backoff_status[index];
}

static int
fake_shutdown_pending(void *context)
{
	struct fake_sync_wait *fake = (struct fake_sync_wait *)context;

	return fake->shutdown_pending;
}

static int
fake_queued_work_pending(void *context)
{
	struct fake_sync_wait *fake = (struct fake_sync_wait *)context;

	return fake->queued_work_pending;
}

static void
fake_record_reaped(void *context, pid_t pid)
{
	struct fake_sync_wait *fake = (struct fake_sync_wait *)context;

	fake->reaped_count++;
	fake->reaped_pid = pid;
}

static void
fake_record_reap_pending(void *context)
{
	struct fake_sync_wait *fake = (struct fake_sync_wait *)context;

	fake->reap_pending_count++;
}

static void
fake_report_wait_error(void *context, int error)
{
	struct fake_sync_wait *fake = (struct fake_sync_wait *)context;

	fake->wait_error_count++;
	fake->last_wait_error = error;
}

static void
fake_report_backoff_error(void *context, int error)
{
	struct fake_sync_wait *fake = (struct fake_sync_wait *)context;

	fake->backoff_error_count++;
	fake->last_backoff_error = error;
}

static const struct pid1_sync_child_wait_ops fake_ops = {
	fake_waitpid,
	fake_backoff,
	fake_shutdown_pending,
	fake_queued_work_pending,
	fake_record_reaped,
	fake_record_reap_pending,
	fake_report_wait_error,
	fake_report_backoff_error
};

static void
fake_init(struct fake_sync_wait *fake)
{
	memset(fake, 0, sizeof(*fake));
}

static void
test_successful_backoff_keeps_bounded_wnohang_polling(void)
{
	struct fake_sync_wait fake;

	fake_init(&fake);
	fake_add_wait(&fake, 0, 0, WNOHANG);
	fake_add_wait(&fake, FAKE_CHILD_PID, 0, WNOHANG);
	fake_add_backoff(&fake, 0, 0);

	assert(pid1_sync_child_wait_with(FAKE_CHILD_PID, &fake_ops, &fake) == 0);
	assert(fake.wait_index == 2U);
	assert(fake.backoff_index == 1U);
	assert(fake.reaped_count == 1U);
	assert(fake.reaped_pid == FAKE_CHILD_PID);
	assert(fake.reap_pending_count == 0U);
}

static void
test_interrupted_backoff_switches_to_blocking_wait_for_same_child(void)
{
	struct fake_sync_wait fake;

	fake_init(&fake);
	fake_add_wait(&fake, 0, 0, WNOHANG);
	fake_add_wait(&fake, FAKE_CHILD_PID, 0, 0);
	fake_add_backoff(&fake, -1, EINTR);

	assert(pid1_sync_child_wait_with(FAKE_CHILD_PID, &fake_ops, &fake) == 0);
	assert(fake.wait_index == 2U);
	assert(fake.backoff_index == 1U);
	assert(fake.backoff_error_count == 1U);
	assert(fake.last_backoff_error == EINTR);
	assert(fake.reaped_count == 1U);
	assert(fake.reap_pending_count == 0U);
}

static void
test_non_eintr_backoff_error_returns_to_pid1_without_blocking(void)
{
	struct fake_sync_wait fake;

	fake_init(&fake);
	fake_add_wait(&fake, 0, 0, WNOHANG);
	fake_add_backoff(&fake, -1, EIO);

	errno = 0;
	assert(pid1_sync_child_wait_with(FAKE_CHILD_PID, &fake_ops, &fake) == -1);
	assert(errno == EIO);
	assert(fake.wait_index == 1U);
	assert(fake.backoff_index == 1U);
	assert(fake.backoff_error_count == 1U);
	assert(fake.last_backoff_error == EIO);
	assert(fake.wait_error_count == 0U);
	assert(fake.reaped_count == 0U);
	assert(fake.reap_pending_count == 1U);
}

static void
test_positive_backoff_status_is_preserved_without_errno(void)
{
	struct fake_sync_wait fake;

	fake_init(&fake);
	fake_add_wait(&fake, 0, 0, WNOHANG);
	fake_add_backoff(&fake, EIO, 0);

	errno = 0;
	assert(pid1_sync_child_wait_with(FAKE_CHILD_PID, &fake_ops, &fake) == -1);
	assert(errno == EIO);
	assert(fake.wait_index == 1U);
	assert(fake.backoff_index == 1U);
	assert(fake.backoff_error_count == 1U);
	assert(fake.last_backoff_error == EIO);
	assert(fake.wait_error_count == 0U);
	assert(fake.reaped_count == 0U);
	assert(fake.reap_pending_count == 1U);
}

static void
test_interrupted_wnohang_switches_to_blocking_wait(void)
{
	struct fake_sync_wait fake;

	fake_init(&fake);
	fake_add_wait(&fake, -1, EINTR, WNOHANG);
	fake_add_wait(&fake, FAKE_CHILD_PID, 0, 0);
	fake_add_backoff(&fake, -1, EINTR);

	assert(pid1_sync_child_wait_with(FAKE_CHILD_PID, &fake_ops, &fake) == 0);
	assert(fake.wait_index == 2U);
	assert(fake.backoff_index == 1U);
	assert(fake.reaped_count == 1U);
	assert(fake.reap_pending_count == 0U);
}

static void
test_blocking_wait_retries_eintr_without_returning_to_wnohang_polling(void)
{
	struct fake_sync_wait fake;

	fake_init(&fake);
	fake_add_wait(&fake, 0, 0, WNOHANG);
	fake_add_wait(&fake, -1, EINTR, 0);
	fake_add_wait(&fake, FAKE_CHILD_PID, 0, 0);
	fake_add_backoff(&fake, -1, EINTR);

	assert(pid1_sync_child_wait_with(FAKE_CHILD_PID, &fake_ops, &fake) == 0);
	assert(fake.wait_index == 3U);
	assert(fake.wait_steps[1].options == 0);
	assert(fake.wait_steps[2].options == 0);
	assert(fake.backoff_index == 1U);
	assert(fake.reaped_count == 1U);
}

static void
test_queued_work_during_interrupted_backoff_returns_to_pid1(void)
{
	struct fake_sync_wait fake;

	fake_init(&fake);
	fake.queued_work_on_backoff_failure = 1;
	fake_add_wait(&fake, 0, 0, WNOHANG);
	fake_add_backoff(&fake, -1, EINTR);

	errno = 0;
	assert(pid1_sync_child_wait_with(FAKE_CHILD_PID, &fake_ops, &fake) == -1);
	assert(errno == EINTR);
	assert(fake.wait_index == 1U);
	assert(fake.backoff_index == 1U);
	assert(fake.queued_work_pending == 1);
	assert(fake.reaped_count == 0U);
	assert(fake.reap_pending_count == 1U);
}

static void
test_queued_work_interrupting_blocking_wait_returns_to_pid1(void)
{
	struct fake_sync_wait fake;

	fake_init(&fake);
	fake_add_wait(&fake, 0, 0, WNOHANG);
	fake_add_backoff(&fake, -1, EINTR);
	fake_add_wait_with_work(&fake, -1, EINTR, 0, 1);

	errno = 0;
	assert(pid1_sync_child_wait_with(FAKE_CHILD_PID, &fake_ops, &fake) == -1);
	assert(errno == EINTR);
	assert(fake.wait_index == 2U);
	assert(fake.backoff_index == 1U);
	assert(fake.queued_work_pending == 1);
	assert(fake.reaped_count == 0U);
	assert(fake.reap_pending_count == 1U);
}

static void
test_shutdown_request_schedules_reap_and_returns(void)
{
	struct fake_sync_wait fake;

	fake_init(&fake);
	fake.shutdown_pending = 1;
	fake_add_wait(&fake, -1, EINTR, WNOHANG);

	errno = 0;
	assert(pid1_sync_child_wait_with(FAKE_CHILD_PID, &fake_ops, &fake) == -1);
	assert(errno == EINTR);
	assert(fake.wait_index == 1U);
	assert(fake.backoff_index == 0U);
	assert(fake.reaped_count == 0U);
	assert(fake.reap_pending_count == 1U);
}

static void
test_shutdown_during_backoff_schedules_reap_without_blocking(void)
{
	struct fake_sync_wait fake;

	fake_init(&fake);
	fake.shutdown_on_backoff_failure = 1;
	fake_add_wait(&fake, 0, 0, WNOHANG);
	fake_add_backoff(&fake, -1, EINTR);

	errno = 0;
	assert(pid1_sync_child_wait_with(FAKE_CHILD_PID, &fake_ops, &fake) == -1);
	assert(errno == EINTR);
	assert(fake.wait_index == 1U);
	assert(fake.backoff_index == 1U);
	assert(fake.reaped_count == 0U);
	assert(fake.reap_pending_count == 1U);
}


static void
test_nonblocking_wait_error_schedules_pid1_reap_without_retry(void)
{
	struct fake_sync_wait fake;

	fake_init(&fake);
	fake_add_wait(&fake, -1, EIO, WNOHANG);

	errno = 0;
	assert(pid1_sync_child_wait_with(FAKE_CHILD_PID, &fake_ops, &fake) == -1);
	assert(errno == EIO);
	assert(fake.wait_index == 1U);
	assert(fake.backoff_index == 0U);
	assert(fake.wait_error_count == 1U);
	assert(fake.last_wait_error == EIO);
	assert(fake.reaped_count == 0U);
	assert(fake.reap_pending_count == 1U);
}

static void
test_blocking_wait_error_schedules_pid1_reap(void)
{
	struct fake_sync_wait fake;

	fake_init(&fake);
	fake_add_wait(&fake, 0, 0, WNOHANG);
	fake_add_wait(&fake, -1, EIO, 0);
	fake_add_backoff(&fake, -1, EINTR);

	errno = 0;
	assert(pid1_sync_child_wait_with(FAKE_CHILD_PID, &fake_ops, &fake) == -1);
	assert(errno == EIO);
	assert(fake.wait_index == 2U);
	assert(fake.backoff_index == 1U);
	assert(fake.wait_error_count == 1U);
	assert(fake.last_wait_error == EIO);
	assert(fake.reap_pending_count == 1U);
}

static void
test_echild_is_recorded_as_already_reaped(void)
{
	struct fake_sync_wait fake;

	fake_init(&fake);
	fake_add_wait(&fake, -1, ECHILD, WNOHANG);

	assert(pid1_sync_child_wait_with(FAKE_CHILD_PID, &fake_ops, &fake) == 0);
	assert(fake.wait_index == 1U);
	assert(fake.backoff_index == 0U);
	assert(fake.reaped_count == 1U);
	assert(fake.reaped_pid == FAKE_CHILD_PID);
}

static void
test_invalid_pid_or_ops_are_rejected(void)
{
	struct fake_sync_wait fake;

	fake_init(&fake);
	errno = 0;
	assert(pid1_sync_child_wait_with(0, &fake_ops, &fake) == -1);
	assert(errno == EINVAL);
	errno = 0;
	assert(pid1_sync_child_wait_with(FAKE_CHILD_PID, NULL, &fake) == -1);
	assert(errno == EINVAL);
	{
		struct pid1_sync_child_wait_ops invalid_ops = fake_ops;

		invalid_ops.queued_work_pending_fn = NULL;
		errno = 0;
		assert(pid1_sync_child_wait_with(
				FAKE_CHILD_PID, &invalid_ops, &fake) == -1);
		assert(errno == EINVAL);
	}
}

int
main(void)
{
	test_successful_backoff_keeps_bounded_wnohang_polling();
	test_interrupted_backoff_switches_to_blocking_wait_for_same_child();
	test_non_eintr_backoff_error_returns_to_pid1_without_blocking();
	test_positive_backoff_status_is_preserved_without_errno();
	test_interrupted_wnohang_switches_to_blocking_wait();
	test_blocking_wait_retries_eintr_without_returning_to_wnohang_polling();
	test_queued_work_during_interrupted_backoff_returns_to_pid1();
	test_queued_work_interrupting_blocking_wait_returns_to_pid1();
	test_shutdown_request_schedules_reap_and_returns();
	test_shutdown_during_backoff_schedules_reap_without_blocking();
	test_nonblocking_wait_error_schedules_pid1_reap_without_retry();
	test_blocking_wait_error_schedules_pid1_reap();
	test_echild_is_recorded_as_already_reaped();
	test_invalid_pid_or_ops_are_rejected();
	puts("PID 1 synchronous recovery-shell wait fallback regression: PASS");
	return 0;
}
