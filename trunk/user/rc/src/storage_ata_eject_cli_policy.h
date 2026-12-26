#ifndef STORAGE_ATA_EJECT_CLI_POLICY_H
#define STORAGE_ATA_EJECT_CLI_POLICY_H

#include <errno.h>

/* The ATA eject applet accepts zero or one optional device operand. */
static inline int
storage_ata_eject_cli_argument_status(int argc)
{
	if (argc < 1 || argc > 2)
		return EINVAL;
	return 0;
}

#endif /* STORAGE_ATA_EJECT_CLI_POLICY_H */
