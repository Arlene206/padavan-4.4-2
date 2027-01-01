#ifndef PADAVAN_RC_FACTORY_RESET_CLI_POLICY_H
#define PADAVAN_RC_FACTORY_RESET_CLI_POLICY_H

#include <errno.h>

/* Factory reset is a no-operand command; reject typos before erasing NVRAM. */
static inline int
rc_factory_reset_cli_argument_status(int argc)
{
	return argc == 1 ? 0 : EINVAL;
}

/*
 * NVRAM set/commit failures use -1 plus errno. A positive status is also
 * accepted as a stable fallback if a future backend returns errno directly.
 */
static inline int
rc_factory_reset_failure_errno(int operation_status, int operation_errno)
{
	if (operation_status == 0)
		return 0;
	/* A positive status is authoritative; errno only explains -1 failures. */
	if (operation_status > 0)
		return operation_status;
	return operation_errno > 0 ? operation_errno : EIO;
}

#endif /* PADAVAN_RC_FACTORY_RESET_CLI_POLICY_H */
