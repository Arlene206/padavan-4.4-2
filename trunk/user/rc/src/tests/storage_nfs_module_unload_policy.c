#include <stdio.h>
#include <errno.h>

#include "storage_nfs_module_unload_policy.h"

#define CHECK(condition) do { \
	if (!(condition)) { \
		fprintf(stderr, "CHECK failed at %s:%d: %s\n", \
			__FILE__, __LINE__, #condition); \
		return 1; \
	} \
} while (0)

static int
test_preflight_states(void)
{
	CHECK(storage_nfs_module_unload_preflight(0, -1) ==
	      STORAGE_NFS_MODULE_UNLOAD_ABSENT);
	CHECK(storage_nfs_module_unload_preflight(-EACCES, -1) ==
	      STORAGE_NFS_MODULE_UNLOAD_UNKNOWN);
	CHECK(storage_nfs_module_unload_preflight(1, -1) ==
	      STORAGE_NFS_MODULE_UNLOAD_UNKNOWN);
	CHECK(storage_nfs_module_unload_preflight(1, 4) ==
	      STORAGE_NFS_MODULE_UNLOAD_BUSY);
	CHECK(storage_nfs_module_unload_preflight(1, 0) ==
	      STORAGE_NFS_MODULE_UNLOAD_ATTEMPT);
	return 0;
}

static int
test_postflight_states(void)
{
	CHECK(storage_nfs_module_unload_postflight(0, -1) ==
	      STORAGE_NFS_MODULE_UNLOAD_REMOVED);
	CHECK(storage_nfs_module_unload_postflight(-EIO, -1) ==
	      STORAGE_NFS_MODULE_UNLOAD_UNKNOWN);
	CHECK(storage_nfs_module_unload_postflight(1, -1) ==
	      STORAGE_NFS_MODULE_UNLOAD_UNKNOWN);
	CHECK(storage_nfs_module_unload_postflight(1, 2) ==
	      STORAGE_NFS_MODULE_UNLOAD_BUSY);
	CHECK(storage_nfs_module_unload_postflight(1, 0) ==
	      STORAGE_NFS_MODULE_UNLOAD_FAILED);
	return 0;
}

int
main(void)
{
	CHECK(test_preflight_states() == 0);
	CHECK(test_postflight_states() == 0);
	puts("NFS module unload preflight/postcondition policy: PASS");
	return 0;
}
