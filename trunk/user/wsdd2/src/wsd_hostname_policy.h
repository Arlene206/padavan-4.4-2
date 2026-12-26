#ifndef WSD_HOSTNAME_POLICY_H
#define WSD_HOSTNAME_POLICY_H

#include <errno.h>
#include <stddef.h>
#include <string.h>

/*
 * gethostname() callers must not pass a buffer smaller than the hostname
 * limit plus its NUL byte. Still validate the returned span before strdup():
 * some libc implementations do not guarantee termination on truncation.
 */
static inline int
wsd_hostname_is_terminated(const char *hostname, size_t capacity)
{
	if (!hostname || capacity == 0) {
		errno = EINVAL;
		return 0;
	}
	if (!memchr(hostname, '\0', capacity)) {
		errno = ENAMETOOLONG;
		return 0;
	}
	return 1;
}

#endif /* WSD_HOSTNAME_POLICY_H */
