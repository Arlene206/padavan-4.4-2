#ifndef RC_NVRAM_LEGACY_MIGRATION_POLICY_H
#define RC_NVRAM_LEGACY_MIGRATION_POLICY_H
#include <errno.h>
#include <string.h>

/*
 * rc_nvram_policy_read() returns -1 for a backend read error. Preserve the
 * errno captured from nvram_get_checked(); use EIO only when no cause exists.
 * A successful checked read keeps its 0/1 absent/present result.
 */
static inline int
rc_nvram_legacy_read_result_status(int read_result, int saved_errno)
{
	if (read_result < 0)
		return -(saved_errno > 0 ? saved_errno : EIO);
	if (read_result > 1)
		return -EIO;
	return read_result;
}

struct rc_nvram_legacy_migration_write {
	const char *name;
	const char *value;
};
struct rc_nvram_legacy_migration_ops {
	int (*set)(void *context, const char *name, const char *value);
	int (*unset)(void *context, const char *name);
};

struct rc_nvram_legacy_cleanup_ops {
	int (*read_presence)(void *context, const char *name, int *present);
	int (*unset)(void *context, const char *name);
};

/* Publish every replacement before deleting the only remaining source key. */
static inline int
rc_nvram_legacy_publish_then_unset(
	const struct rc_nvram_legacy_migration_ops *ops,
	void *context, const char *source_key,
	const struct rc_nvram_legacy_migration_write *writes,
	unsigned int write_count, int *changed)
{
	unsigned int i;
	int status;

	if (!ops || !ops->unset || !source_key || !source_key[0] || !changed)
		return EINVAL;
	if (write_count && (!ops->set || !writes))
		return EINVAL;
	/*
	 * Validate the complete migration plan before the first NVRAM mutation.
	 * In particular, never publish a replacement under the legacy source
	 * name: the final unset would otherwise delete the newly-written value.
	 */
	for (i = 0; i < write_count; ++i) {
		if (!writes[i].name || !writes[i].name[0] || !writes[i].value ||
		    strcmp(writes[i].name, source_key) == 0)
			return EINVAL;
	}
	for (i = 0; i < write_count; ++i) {
		status = ops->set(context, writes[i].name, writes[i].value);
		if (status != 0)
			return status;
	}
	status = ops->unset(context, source_key);
	if (status != 0)
		return status;
	*changed = 1;
	return 0;
}

/* Remove an obsolete key only after its presence was checked successfully. */
static inline int
rc_nvram_legacy_cleanup_obsolete(
	const struct rc_nvram_legacy_cleanup_ops *ops,
	void *context, const char *name, int *changed)
{
	int present = 0;
	int status;

	if (!ops || !ops->read_presence || !ops->unset ||
	    !name || !name[0] || !changed)
		return EINVAL;
	status = ops->read_presence(context, name, &present);
	if (status != 0)
		return status;
	if (present != 0 && present != 1)
		return EINVAL;
	if (!present)
		return 0;
	status = ops->unset(context, name);
	if (status != 0)
		return status;
	*changed = 1;
	return 0;
}
#endif
