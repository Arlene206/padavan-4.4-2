#ifndef PADAVAN_BUSYBOX_INIT_ASKFIRST_POLICY_H
#define PADAVAN_BUSYBOX_INIT_ASKFIRST_POLICY_H

#include <fcntl.h>

/* Keep all other file-status flags intact while making console input block. */
static inline int
init_askfirst_input_flags(int flags)
{
	if (flags < 0)
		return flags;
	return flags & ~O_NONBLOCK;
}

#endif /* PADAVAN_BUSYBOX_INIT_ASKFIRST_POLICY_H */
