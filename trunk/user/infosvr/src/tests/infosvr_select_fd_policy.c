#include <limits.h>
#include <stdio.h>

#include "infosvr_select_fd_policy.h"

int
main(void)
{
	if (infosvr_select_fd_valid(-1))
		return 1;
	if (!infosvr_select_fd_valid(0))
		return 2;
	if (!infosvr_select_fd_valid(FD_SETSIZE - 1))
		return 3;
	if (infosvr_select_fd_valid(FD_SETSIZE))
		return 4;
	if (infosvr_select_fd_valid(INT_MAX))
		return 5;

	printf("infosvr select descriptor bounds policy: PASS\n");
	return 0;
}
