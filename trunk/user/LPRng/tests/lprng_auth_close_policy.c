#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include <string.h>

#include "../src/src/include/lprng_auth_close_policy.h"

struct close_fixture {
	int result;
	int error;
	int calls;
	int closed_fd;
};

static int
scripted_close(int fd, void *context)
{
	struct close_fixture *fixture = (struct close_fixture *)context;

	++fixture->calls;
	fixture->closed_fd = fd;
	if (fixture->result < 0 && fixture->error != 0)
		errno = fixture->error;
	return fixture->result;
}

static void
test_close_success_releases_ownership(void)
{
	struct close_fixture fixture;
	int fd = 17;

	memset(&fixture, 0, sizeof(fixture));
	errno = EINTR;
	assert(lprng_auth_close_fd(&fd, scripted_close, &fixture) == 0);
	assert(fd == -1);
	assert(fixture.calls == 1 && fixture.closed_fd == 17);
}

static void
test_close_failure_preserves_errno_and_invalidates_fd(void)
{
	struct close_fixture fixture;
	int fd = 23;

	memset(&fixture, 0, sizeof(fixture));
	fixture.result = -1;
	fixture.error = ENOSPC;
	errno = 0;
	assert(lprng_auth_close_fd(&fd, scripted_close, &fixture) == -1);
	assert(errno == ENOSPC);
	assert(fd == -1);
	assert(fixture.calls == 1 && fixture.closed_fd == 23);
}

static void
test_close_failure_without_errno_uses_eio(void)
{
	struct close_fixture fixture;
	int fd = 31;

	memset(&fixture, 0, sizeof(fixture));
	fixture.result = -1;
	errno = 0;
	assert(lprng_auth_close_fd(&fd, scripted_close, &fixture) == -1);
	assert(errno == EIO);
	assert(fd == -1);
	assert(fixture.calls == 1);
}

static void
test_invalid_arguments_do_not_consume_descriptor(void)
{
	struct close_fixture fixture;
	int fd = 41;

	memset(&fixture, 0, sizeof(fixture));
	errno = 0;
	assert(lprng_auth_close_fd(&fd, 0, &fixture) == -1);
	assert(errno == EINVAL);
	assert(fd == 41);
	assert(fixture.calls == 0);
	assert(lprng_auth_close_fd(0, scripted_close, &fixture) == -1);
	assert(errno == EINVAL);
	fd = -1;
	assert(lprng_auth_close_fd(&fd, scripted_close, &fixture) == -1);
	assert(errno == EINVAL);
	assert(fixture.calls == 0);
}

int
main(void)
{
	test_close_success_releases_ownership();
	test_close_failure_preserves_errno_and_invalidates_fd();
	test_close_failure_without_errno_uses_eio();
	test_invalid_arguments_do_not_consume_descriptor();
	puts("PASS: LPRng auth spool closes are checked and single-owner");
	return 0;
}
