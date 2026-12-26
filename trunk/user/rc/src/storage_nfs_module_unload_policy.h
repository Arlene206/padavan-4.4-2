#ifndef STORAGE_NFS_MODULE_UNLOAD_POLICY_H
#define STORAGE_NFS_MODULE_UNLOAD_POLICY_H

/*
 * Best-effort NFS module teardown needs two independent observations:
 * /sys/module presence distinguishes absence from an unreadable refcnt file,
 * and the final refcount distinguishes a busy module from a failed rmmod.
 */
enum storage_nfs_module_unload_state {
	STORAGE_NFS_MODULE_UNLOAD_UNKNOWN = -1,
	STORAGE_NFS_MODULE_UNLOAD_ABSENT = 0,
	STORAGE_NFS_MODULE_UNLOAD_ATTEMPT = 1,
	STORAGE_NFS_MODULE_UNLOAD_BUSY = 2,
	STORAGE_NFS_MODULE_UNLOAD_REMOVED = 3,
	STORAGE_NFS_MODULE_UNLOAD_FAILED = 4
};

static inline enum storage_nfs_module_unload_state
storage_nfs_module_unload_preflight(int module_status, int refcount)
{
	if (module_status == 0)
		return STORAGE_NFS_MODULE_UNLOAD_ABSENT;
	if (module_status < 0 || refcount < 0)
		return STORAGE_NFS_MODULE_UNLOAD_UNKNOWN;
	if (refcount > 0)
		return STORAGE_NFS_MODULE_UNLOAD_BUSY;
	return STORAGE_NFS_MODULE_UNLOAD_ATTEMPT;
}

static inline enum storage_nfs_module_unload_state
storage_nfs_module_unload_postflight(int module_status, int refcount)
{
	if (module_status == 0)
		return STORAGE_NFS_MODULE_UNLOAD_REMOVED;
	if (module_status < 0 || refcount < 0)
		return STORAGE_NFS_MODULE_UNLOAD_UNKNOWN;
	if (refcount > 0)
		return STORAGE_NFS_MODULE_UNLOAD_BUSY;
	return STORAGE_NFS_MODULE_UNLOAD_FAILED;
}

#endif /* STORAGE_NFS_MODULE_UNLOAD_POLICY_H */
