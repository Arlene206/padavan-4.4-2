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
	puts("HTTPD process status tri-state mapping: PASS");
	return 0;
}
