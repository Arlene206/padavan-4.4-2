#ifndef XUPNPD_CONFIG_DIRECTORY_COPY_POLICY_H
#define XUPNPD_CONFIG_DIRECTORY_COPY_POLICY_H

#include <errno.h>
#include <stddef.h>

struct xupnpd_config_directory_copy_ops {
	int (*create_stage)(void *context, const char *destination,
			    char *stage_path, size_t stage_path_size);
	int (*copy_into_stage)(void *context, const char *source,
			       const char *stage_path);
	int (*prepare_stage)(void *context, const char *source,
			     const char *stage_path);
	int (*validate_stage)(void *context, const char *stage_path);
	int (*publish_stage)(void *context, char *stage_path,
			     const char *destination);
	int (*discard_stage)(void *context, const char *stage_path);
};

/*
 * Copy into a private sibling directory and publish it only after the entire
 * tree is ready. A failed pre-publication operation discards the staging tree.
 * The publish callback clears stage_path immediately after rename, so a
 * subsequent parent-fsync failure retains the complete visible destination.
 * The primary failure is returned even when staging cleanup also fails;
 * cleanup_status_out reports that secondary failure for recovery logging.
 *
 * Callbacks return zero on success or a positive errno/status on failure.
 */
static inline int
xupnpd_config_directory_copy_publish_with_ops(
	const char *source, const char *destination,
	const struct xupnpd_config_directory_copy_ops *ops, void *context,
	char *stage_path, size_t stage_path_size, int *cleanup_status_out)
{
	int status, cleanup_status = 0;

	if (cleanup_status_out)
		*cleanup_status_out = 0;
	if (!source || !source[0] || !destination || !destination[0] ||
	    !ops || !ops->create_stage || !ops->copy_into_stage ||
	    !ops->prepare_stage || !ops->validate_stage ||
	    !ops->publish_stage || !ops->discard_stage ||
	    !stage_path || stage_path_size == 0) {
		errno = EINVAL;
		return EINVAL;
	}

	stage_path[0] = '\0';
	status = ops->create_stage(context, destination,
				   stage_path, stage_path_size);
	if (status == 0 && stage_path[0] == '\0')
		status = EIO;
	if (status == 0)
		status = ops->copy_into_stage(context, source, stage_path);
	if (status == 0)
		status = ops->prepare_stage(context, source, stage_path);
	if (status == 0)
		status = ops->validate_stage(context, stage_path);
	if (status == 0)
		status = ops->publish_stage(context, stage_path, destination);
	if (status == 0)
		return 0;

	if (status < 0)
		status = EIO;
	if (stage_path[0] != '\0') {
		cleanup_status = ops->discard_stage(context, stage_path);
		if (cleanup_status < 0)
			cleanup_status = EIO;
	}
	if (cleanup_status_out)
		*cleanup_status_out = cleanup_status;
	errno = status;
	return status;
}

#endif /* XUPNPD_CONFIG_DIRECTORY_COPY_POLICY_H */
