#ifndef __FLASH_MTD_ERRNO_POLICY_H__
#define __FLASH_MTD_ERRNO_POLICY_H__

#include <errno.h>

/* Keep the first failed MTD operation's errno across descriptor cleanup. */
static inline int
flash_mtd_errno_after_cleanup(int saved_errno)
{
	return saved_errno > 0 ? saved_errno : EIO;
}

#endif /* __FLASH_MTD_ERRNO_POLICY_H__ */
