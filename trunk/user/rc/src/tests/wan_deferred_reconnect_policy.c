#define _GNU_SOURCE
#include <assert.h>
#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "ppp_callback_link_policy.h"
#include "wan_deferred_reconnect_policy.h"

struct fake_publisher {
	char name[32];
	long value;
	int result;
	unsigned int calls;
};

static int
fake_publish(void *opaque, const char *name, long value)
{
	struct fake_publisher *publisher = (struct fake_publisher *)opaque;
	assert(publisher != NULL);
	assert(name != NULL);
	assert(strlen(name) < sizeof(publisher->name));
	strcpy(publisher->name, name);
	publisher->value = value;
	publisher->calls++;
	return publisher->result;
}

static void
test_clear_publishes_zero(void)
{
	struct fake_publisher publisher = { "", -1, 0, 0 };
	assert(wan_deferred_reconnect_clear(fake_publish, &publisher) == 0);
	assert(publisher.calls == 1);
	assert(strcmp(publisher.name, "deferred_wanup_t") == 0);
	assert(publisher.value == 0);
}

static void
test_clear_preserves_nvram_failure(void)
{
	struct fake_publisher publisher = { "", -1, ENOSPC, 0 };
	assert(wan_deferred_reconnect_clear(fake_publish, &publisher) == ENOSPC);
	assert(publisher.calls == 1);
	assert(publisher.value == 0);
}

static void
test_schedule_publishes_valid_deadline(void)
{
	struct fake_publisher publisher = { "", -1, 0, 0 };
	assert(wan_deferred_reconnect_schedule(100, 30, fake_publish,
					       &publisher) == 0);
	assert(publisher.calls == 1);
	assert(strcmp(publisher.name, "deferred_wanup_t") == 0);
	assert(publisher.value == 130);
}

static void
test_schedule_propagates_nvram_failure(void)
{
	struct fake_publisher publisher = { "", -1, EIO, 0 };
	assert(wan_deferred_reconnect_schedule(100, 30, fake_publish,
					       &publisher) == EIO);
	assert(publisher.calls == 1);
	assert(publisher.value == 130);
}

static void
test_schedule_rejects_invalid_and_overflowing_deadlines(void)
{
	struct fake_publisher publisher = { "", -1, 0, 0 };
	assert(wan_deferred_reconnect_schedule(-1, 10, fake_publish,
					       &publisher) == EINVAL);
	assert(wan_deferred_reconnect_schedule(10, 0, fake_publish,
					       &publisher) == EINVAL);
	assert(wan_deferred_reconnect_schedule(10, -1, fake_publish,
					       &publisher) == EINVAL);
	assert(wan_deferred_reconnect_schedule((long)INT_MAX - 1, 2,
					       fake_publish, &publisher) == EOVERFLOW);
#if LONG_MAX > INT_MAX
	assert(wan_deferred_reconnect_schedule(10, (long)INT_MAX + 1,
					       fake_publish, &publisher) == EOVERFLOW);
	assert(wan_deferred_reconnect_publish(fake_publish, &publisher,
					      (long)INT_MAX + 1) == EOVERFLOW);
#endif
	assert(publisher.calls == 0);
}

static void
test_missing_publisher_is_rejected(void)
{
	assert(wan_deferred_reconnect_clear(NULL, NULL) == EINVAL);
	assert(wan_deferred_reconnect_schedule(10, 5, NULL, NULL) == EINVAL);
}

static void
test_deadline_due_only_for_published_expired_requests(void)
{
	int due = 1;

	assert(wan_deferred_reconnect_deadline_due(0, 100, &due) == 0);
	assert(due == 0);
	assert(wan_deferred_reconnect_deadline_due(101, 100, &due) == 0);
	assert(due == 0);
	assert(wan_deferred_reconnect_deadline_due(100, 100, &due) == 0);
	assert(due == 1);
	assert(wan_deferred_reconnect_deadline_due(99, 100, &due) == 0);
	assert(due == 1);

	due = 1;
	assert(wan_deferred_reconnect_deadline_due(-1, 100, &due) == EINVAL);
	assert(due == 0);
	assert(wan_deferred_reconnect_deadline_due(99, -1, &due) == EINVAL);
	assert(due == 0);
	assert(wan_deferred_reconnect_deadline_due(99, 100, NULL) == EINVAL);
}



static void
test_deferred_reconnect_requires_verified_router_mode(void)
{
	int start_wan = 1;
	int clear_deadline = 1;

	/* An unreadable mode must neither start WAN nor consume the request. */
	assert(wan_deferred_reconnect_mode_action(EIO, 0, &start_wan,
						  &clear_deadline) == EIO);
	assert(start_wan == 0 && clear_deadline == 0);

	/* AP mode cancels the stale delayed request instead of starting WAN. */
	assert(wan_deferred_reconnect_mode_action(0, 1, &start_wan,
						  &clear_deadline) == 0);
	assert(start_wan == 0 && clear_deadline == 1);

	/* Router mode is the only state that authorizes deferred WAN startup. */
	assert(wan_deferred_reconnect_mode_action(0, 0, &start_wan,
						  &clear_deadline) == 0);
	assert(start_wan == 1 && clear_deadline == 0);

	/* A malformed mode value fails closed and resets both output flags. */
	assert(wan_deferred_reconnect_mode_action(0, 2, &start_wan,
						  &clear_deadline) == EINVAL);
	assert(start_wan == 0 && clear_deadline == 0);
	assert(wan_deferred_reconnect_mode_action(0, 0, NULL,
						  &clear_deadline) == EINVAL);
}


static void
test_deferred_callback_marker_requires_exact_owned_link(void)
{
	char directory[] = "/tmp/wan-deferred-callback.XXXXXX";
	char path[PATH_MAX];
	int link_state, link_errno, callback_ready = 9;
	int fd;

	assert(mkdtemp(directory) != NULL);
	assert(snprintf(path, sizeof(path), "%s/udhcpc.script", directory) > 0);

	/* A missing callback link permits deferred startup. */
	errno = 0;
	link_state = ppp_callback_link_state_with(
		"/sbin/rc", path, &ppp_callback_link_system_ops);
	link_errno = errno;
	assert(wan_deferred_reconnect_callback_ready(
		link_state, link_errno, &callback_ready) == 0);
	assert(callback_ready == 0);

	/* An attacker-planted regular file is a collision, never an active marker. */
	fd = open(path, O_WRONLY | O_CREAT | O_EXCL, 0600);
	assert(fd >= 0 && close(fd) == 0);
	errno = 0;
	link_state = ppp_callback_link_state_with(
		"/sbin/rc", path, &ppp_callback_link_system_ops);
	link_errno = errno;
	assert(link_state == -1 && link_errno == EEXIST);
	assert(wan_deferred_reconnect_callback_ready(
		link_state, link_errno, &callback_ready) == EEXIST);
	assert(callback_ready == 0);
	assert(unlink(path) == 0);

	/* Only the exact root-owned RC callback symlink suppresses a duplicate. */
	assert(symlink("/sbin/rc", path) == 0);
	errno = 0;
	link_state = ppp_callback_link_state_with(
		"/sbin/rc", path, &ppp_callback_link_system_ops);
	link_errno = errno;
	assert(wan_deferred_reconnect_callback_ready(
		link_state, link_errno, &callback_ready) == 0);
	assert(callback_ready == 1);
	assert(unlink(path) == 0);

	/* A foreign target also leaves the retryable request unconsumed. */
	assert(symlink("/tmp/not-rc", path) == 0);
	errno = 0;
	link_state = ppp_callback_link_state_with(
		"/sbin/rc", path, &ppp_callback_link_system_ops);
	link_errno = errno;
	assert(link_state == -1 && link_errno == EEXIST);
	assert(wan_deferred_reconnect_callback_ready(
		link_state, link_errno, &callback_ready) == EEXIST);
	assert(callback_ready == 0);
	assert(unlink(path) == 0);
	assert(rmdir(directory) == 0);

	callback_ready = 9;
	assert(wan_deferred_reconnect_callback_ready(-1, 0,
		&callback_ready) == EIO);
	assert(callback_ready == 0);
	assert(wan_deferred_reconnect_callback_ready(2, EIO,
		&callback_ready) == EIO);
	assert(callback_ready == 0);
	assert(wan_deferred_reconnect_callback_ready(0, 0, NULL) == EINVAL);
}


int
main(void)
{
	test_clear_publishes_zero();
	test_clear_preserves_nvram_failure();
	test_deadline_due_only_for_published_expired_requests();
	test_deferred_reconnect_requires_verified_router_mode();
	test_deferred_callback_marker_requires_exact_owned_link();
	test_schedule_publishes_valid_deadline();
	test_schedule_propagates_nvram_failure();
	test_schedule_rejects_invalid_and_overflowing_deadlines();
	test_missing_publisher_is_rejected();
	return 0;
}
