#include <assert.h>
#include <stdio.h>

#include "httpd_process_status_policy.h"

int
main(void)
{
	assert(httpd_process_status_code(PROCESS_PRESENCE_ABSENT) == 0);
	assert(httpd_process_status_code(PROCESS_PRESENCE_RUNNING) == 1);
	assert(httpd_process_status_code(PROCESS_PRESENCE_UNKNOWN) == -1);
	assert(httpd_process_status_code((enum process_presence)99) == -1);

	assert(httpd_process_presence_any(PROCESS_PRESENCE_ABSENT,
					  PROCESS_PRESENCE_ABSENT) ==
	       PROCESS_PRESENCE_ABSENT);
	assert(httpd_process_presence_any(PROCESS_PRESENCE_ABSENT,
					  PROCESS_PRESENCE_RUNNING) ==
	       PROCESS_PRESENCE_RUNNING);
	assert(httpd_process_presence_any(PROCESS_PRESENCE_UNKNOWN,
					  PROCESS_PRESENCE_RUNNING) ==
	       PROCESS_PRESENCE_RUNNING);
	assert(httpd_process_presence_any(PROCESS_PRESENCE_RUNNING,
					  PROCESS_PRESENCE_UNKNOWN) ==
	       PROCESS_PRESENCE_RUNNING);
	assert(httpd_process_presence_any(PROCESS_PRESENCE_UNKNOWN,
					  PROCESS_PRESENCE_ABSENT) ==
	       PROCESS_PRESENCE_UNKNOWN);
	assert(httpd_process_presence_any(PROCESS_PRESENCE_ABSENT,
					  PROCESS_PRESENCE_UNKNOWN) ==
	       PROCESS_PRESENCE_UNKNOWN);
	assert(httpd_process_presence_any(PROCESS_PRESENCE_UNKNOWN,
					  PROCESS_PRESENCE_UNKNOWN) ==
	       PROCESS_PRESENCE_UNKNOWN);
	assert(httpd_process_presence_any((enum process_presence)99,
					  PROCESS_PRESENCE_ABSENT) ==
	       PROCESS_PRESENCE_UNKNOWN);
	puts("HTTPD process status tri-state and aggregate policy: PASS");
	return 0;
}
