#ifndef PADAVAN_RC_FACTORY_RESET_CLI_POLICY_H
#define PADAVAN_RC_FACTORY_RESET_CLI_POLICY_H

#include <errno.h>

/* Factory reset is a no-operand command; reject typos before erasing NVRAM. */
static inline int
rc_factory_reset_cli_argument_status(int argc)
{
	return argc == 1 ? 0 : EINVAL;
}

#endif /* PADAVAN_RC_FACTORY_RESET_CLI_POLICY_H */
