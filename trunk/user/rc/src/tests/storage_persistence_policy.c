#include <stdio.h>
#include <errno.h>
#include "storage_persistence_policy.h"

int
main(void)
{
	if (!storage_persistence_mtd_may_run(0) ||
	    storage_persistence_mtd_may_run(-1) ||
	    storage_persistence_mtd_may_run(1) ||
	    !storage_persistence_complete(0, 0) ||
	    storage_persistence_complete(-1, 0) ||
	    storage_persistence_complete(1, 0) ||
	    storage_persistence_complete(0, -1) ||
	    storage_persistence_complete(0, 1) ||
	    !storage_persistence_shutdown_services_verified(0, 0, 0, 0, 0) ||
	    !storage_persistence_shutdown_services_verified(1, 0, 0, 0, 0) ||
	    storage_persistence_shutdown_services_verified(2, 0, 0, 0, 0) ||
	    storage_persistence_shutdown_services_verified(-1, 0, 0, 0, 0) ||
	    storage_persistence_shutdown_services_verified(0, EIO, 0, 0, 0) ||
	    storage_persistence_shutdown_services_verified(0, 0, EIO, 0, 0) ||
	    storage_persistence_shutdown_services_verified(0, 0, 0, EIO, 0) ||
	    storage_persistence_shutdown_services_verified(0, 0, 0, 0, EIO)) {
		fprintf(stderr, "storage persistence fail-closed gate regression: FAIL\n");
		return 1;
	}
	puts("storage persistence fail-closed gate regression: PASS");
	return 0;
}
