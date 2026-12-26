#ifndef STORAGE_BULK_EJECT_CLI_POLICY_H
#define STORAGE_BULK_EJECT_CLI_POLICY_H

#include <errno.h>

/* Whole-device MMC and all-storage eject applets do not accept operands. */
static inline int
storage_bulk_eject_cli_argument_status(int argc)
{
	return argc == 1 ? 0 : EINVAL;
}

#endif /* STORAGE_BULK_EJECT_CLI_POLICY_H */
