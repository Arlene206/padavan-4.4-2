#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>

#include "xl2tpd_control_fifo_policy.h"

static struct stat
valid_fifo_status(void)
{
	struct stat status;

	memset(&status, 0, sizeof(status));
	status.st_mode = S_IFIFO | 0600;
	status.st_uid = (uid_t)1234;
	status.st_nlink = 1;
	return status;
}

static void
test_valid_fifo_is_accepted(void)
{
	struct stat status = valid_fifo_status();

	assert(xl2tpd_control_fifo_stat_status(&status, (uid_t)1234) == 0);
	assert(errno == 0);
}

static void
test_null_and_non_fifo_are_rejected(void)
{
	struct stat status = valid_fifo_status();

	assert(xl2tpd_control_fifo_stat_status(NULL, (uid_t)1234) == EINVAL);
	assert(errno == EINVAL);
	status.st_mode = S_IFREG | 0600;
	assert(xl2tpd_control_fifo_stat_status(&status, (uid_t)1234) == EINVAL);
	assert(errno == EINVAL);
}

static void
test_foreign_owner_is_rejected(void)
{
	struct stat status = valid_fifo_status();

	assert(xl2tpd_control_fifo_stat_status(&status, (uid_t)1235) == EPERM);
	assert(errno == EPERM);
}

static void
test_permissive_or_special_mode_is_rejected(void)
{
	struct stat status = valid_fifo_status();

	status.st_mode = S_IFIFO | 0660;
	assert(xl2tpd_control_fifo_stat_status(&status, (uid_t)1234) == EPERM);
	status.st_mode = S_IFIFO | 04600;
	assert(xl2tpd_control_fifo_stat_status(&status, (uid_t)1234) == EPERM);
	assert(errno == EPERM);
}

static void
test_unexpected_link_count_is_rejected(void)
{
	struct stat status = valid_fifo_status();

	status.st_nlink = 2;
	assert(xl2tpd_control_fifo_stat_status(&status, (uid_t)1234) == EPERM);
	status.st_nlink = 0;
	assert(xl2tpd_control_fifo_stat_status(&status, (uid_t)1234) == EPERM);
	assert(errno == EPERM);
}

int
main(void)
{
	test_valid_fifo_is_accepted();
	test_null_and_non_fifo_are_rejected();
	test_foreign_owner_is_rejected();
	test_permissive_or_special_mode_is_rejected();
	test_unexpected_link_count_is_rejected();
	puts("xl2tpd control FIFO trust policy: PASS");
	return 0;
}
