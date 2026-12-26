#include <stdio.h>
#include <errno.h>

#include "inicd_start_policy.h"

#define CHECK(condition) do { \
	if (!(condition)) { \
		fprintf(stderr, "%s:%d: check failed: %s\n", __FILE__, __LINE__, #condition); \
		return 1; \
	} \
} while (0)

int
main(void)
{
	CHECK(inicd_start_presence_status(PROCESS_PRESENCE_RUNNING, 0) == 0);
	CHECK(inicd_start_presence_status(PROCESS_PRESENCE_ABSENT, 0) == EAGAIN);
	CHECK(inicd_start_presence_status(PROCESS_PRESENCE_UNKNOWN, EACCES) == EACCES);
	CHECK(inicd_start_presence_status(PROCESS_PRESENCE_UNKNOWN, 0) == EIO);
	CHECK(inicd_start_presence_status((enum process_presence)99, 0) == EIO);

	CHECK(inicd_start_presence_allows_launch(PROCESS_PRESENCE_ABSENT));
	CHECK(!inicd_start_presence_allows_launch(PROCESS_PRESENCE_RUNNING));
	CHECK(!inicd_start_presence_allows_launch(PROCESS_PRESENCE_UNKNOWN));
	CHECK(!inicd_start_presence_allows_launch((enum process_presence)99));

	CHECK(inicd_start_should_retry(PROCESS_PRESENCE_ABSENT, 0, 0));
	CHECK(inicd_start_should_retry(PROCESS_PRESENCE_ABSENT, 0, 1));
	CHECK(inicd_start_should_retry(PROCESS_PRESENCE_ABSENT, 0, 2));
	CHECK(!inicd_start_should_retry(PROCESS_PRESENCE_ABSENT, 0, 3));
	CHECK(!inicd_start_should_retry(PROCESS_PRESENCE_RUNNING, 0, 0));
	CHECK(inicd_start_should_retry(PROCESS_PRESENCE_UNKNOWN, EAGAIN, 0));
	CHECK(inicd_start_should_retry(PROCESS_PRESENCE_UNKNOWN, EAGAIN, 1));
	CHECK(inicd_start_should_retry(PROCESS_PRESENCE_UNKNOWN, EAGAIN, 2));
	CHECK(!inicd_start_should_retry(PROCESS_PRESENCE_UNKNOWN, EAGAIN, 3));
	CHECK(!inicd_start_should_retry(PROCESS_PRESENCE_UNKNOWN, EACCES, 0));
	CHECK(!inicd_start_should_retry(PROCESS_PRESENCE_UNKNOWN, EIO, 0));
	CHECK(!inicd_start_should_retry(PROCESS_PRESENCE_UNKNOWN, 0, 0));
	CHECK(!inicd_start_should_retry((enum process_presence)99, EAGAIN, 0));

	puts("iNIC detached-daemon readiness policy: PASS");
	return 0;
}
