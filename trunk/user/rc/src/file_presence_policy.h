#ifndef RC_FILE_PRESENCE_POLICY_H
#define RC_FILE_PRESENCE_POLICY_H
#include <errno.h>
/* Keep missing optional scripts distinct from unexpected stat failures. */
static inline int
rc_regular_file_presence_status(int stat_result, int saved_errno,
                                int is_regular, int *exists)
{
	if (!exists)
		return EINVAL;
	*exists = 0;
	if (stat_result == 0) {
		*exists = !!is_regular;
		return 0;
	}
	if (stat_result != -1)
		return EIO;
	if (saved_errno == ENOENT || saved_errno == ENOTDIR)
		return 0;
	return saved_errno > 0 ? saved_errno : EIO;
}
/* Distinguish absent device nodes from unexpected stat failures. */
static inline int
rc_device_node_presence_status(int stat_result, int saved_errno,
                               int is_device_node, int *exists)
{
	if (!exists)
		return EINVAL;
	*exists = 0;
	if (stat_result == 0) {
		*exists = !!is_device_node;
		return 0;
	}
	if (stat_result != -1)
		return EIO;
	if (saved_errno == ENOENT || saved_errno == ENOTDIR)
		return 0;
	return saved_errno > 0 ? saved_errno : EIO;
}
/* Distinguish absent directories from unexpected stat failures. */
static inline int
rc_directory_presence_status(int stat_result, int saved_errno,
                              int is_directory, int *exists)
{
	if (!exists)
		return EINVAL;
	*exists = 0;
	if (stat_result == 0) {
		*exists = !!is_directory;
		return 0;
	}
	if (stat_result != -1)
		return EIO;
	if (saved_errno == ENOENT || saved_errno == ENOTDIR)
		return 0;
	return saved_errno > 0 ? saved_errno : EIO;
}
#endif
