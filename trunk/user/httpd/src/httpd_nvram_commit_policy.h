#ifndef HTTPD_NVRAM_COMMIT_POLICY_H
#define HTTPD_NVRAM_COMMIT_POLICY_H

#include <errno.h>

/* nvram_manual defers persistence until an explicit commit or reboot. */
#define HTTPD_NVRAM_COMMIT_DEFERRED 1

/* Checked NVRAM APIs return 1=present, 0=missing, negative=I/O error. */
static inline int
httpd_nvram_read_status(int read_result, int saved_errno)
{
	if (read_result < 0)
		return saved_errno > 0 ? saved_errno : EIO;
	return (read_result == 0 || read_result == 1) ? 0 : EIO;
}

/* A setter error can be ambiguous after the value ioctl has succeeded. */
static inline int
httpd_nvram_write_status(int write_result, int saved_errno)
{
	if (write_result == 0)
		return 0;
	return saved_errno > 0 ? saved_errno : EIO;
}

/*
 * A failed read of nvram_manual is not equivalent to the default "commit"
 * mode. Preserve manual-commit semantics unless the setting was read.
 */
static inline int
httpd_nvram_commit_mode_status(int manual_read_status, int manual_mode)
{
	if (manual_read_status != 0)
		return manual_read_status;
	return manual_mode == 1 ? HTTPD_NVRAM_COMMIT_DEFERRED : 0;
}

static inline int
httpd_nvram_wan_nat_sw_mode_action(int read_status, int current_sw_mode)
{
	if (read_status != 0)
		return -1;
	return current_sw_mode == 3 ? 0 : 1;
}

static inline int
httpd_nvram_commit_accepted(int commit_result)
{
	return commit_result == 0 ||
		commit_result == HTTPD_NVRAM_COMMIT_DEFERRED;
}

/* Restore-default reboot is safe only after both marker write and flash commit. */
static inline int
httpd_nvram_restore_allows_reboot(int marker_write_result, int commit_result)
{
	return marker_write_result == 0 && commit_result == 0;
}

static inline int
httpd_nvram_commit_clears_dirty(int commit_result)
{
	return commit_result == 0;
}

static inline int
httpd_nvram_reboot_requires_commit(int manual_mode, int nvram_modified)
{
	return manual_mode || nvram_modified;
}

static inline int
httpd_nvram_reboot_is_safe(int commit_required, int commit_result)
{
	return !commit_required || commit_result == 0;
}

#endif /* HTTPD_NVRAM_COMMIT_POLICY_H */
