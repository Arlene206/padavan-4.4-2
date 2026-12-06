#include <assert.h>
#include <stdio.h>

#include "httpd_wan_status_policy.h"

int
main(void)
{
	assert(httpd_wan_ppp_status(PROCESS_PRESENCE_RUNNING) ==
	       HTTPD_WAN_PPP_STATUS_WAIT);
	assert(httpd_wan_ppp_status(PROCESS_PRESENCE_ABSENT) ==
	       HTTPD_WAN_PPP_STATUS_INACTIVE);
	assert(httpd_wan_ppp_status(PROCESS_PRESENCE_UNKNOWN) ==
	       HTTPD_WAN_PPP_STATUS_UNKNOWN);
	assert(httpd_wan_ppp_status((enum process_presence)99) ==
	       HTTPD_WAN_PPP_STATUS_UNKNOWN);

	puts("HTTPD PPP WAN process status tri-state policy: PASS");
	return 0;
}
