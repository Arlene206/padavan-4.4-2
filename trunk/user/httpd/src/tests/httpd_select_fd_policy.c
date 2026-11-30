#include <limits.h>
#include <stdio.h>

#include "httpd_select_fd_policy.h"

int
main(void)
{
	if (httpd_select_fd_valid(-1))
		return 1;
	if (!httpd_select_fd_valid(0))
		return 2;
	if (!httpd_select_fd_valid(FD_SETSIZE - 1))
		return 3;
	if (httpd_select_fd_valid(FD_SETSIZE))
		return 4;
	if (httpd_select_fd_valid(INT_MAX))
		return 5;

	puts("HTTPD select descriptor bounds policy: PASS");
	return 0;
}
