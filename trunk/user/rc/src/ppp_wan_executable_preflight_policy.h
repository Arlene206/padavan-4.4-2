#ifndef PPP_WAN_EXECUTABLE_PREFLIGHT_POLICY_H
#define PPP_WAN_EXECUTABLE_PREFLIGHT_POLICY_H

#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>

/*
 * Check the executable used by the WAN PPP launcher. Follow symlinks
 * like test -f/-x, but reject directories and other non-regular objects.
 * Return zero on success and a positive errno value on failure.
 */
static inline int
ppp_wan_executable_preflight_status(const char *path)
{
	struct stat status;

	if (!path || !path[0])
		return EINVAL;

	errno = 0;
	if (stat(path, &status) != 0)
		return errno > 0 ? errno : EIO;
	if (!S_ISREG(status.st_mode))
		return EACCES;

	errno = 0;
	if (access(path, X_OK) != 0)
		return errno > 0 ? errno : EACCES;

	return 0;
}

#endif
