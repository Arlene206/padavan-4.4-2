#ifndef OPENVPN_PROCESS_STOP_POLICY_H
#define OPENVPN_PROCESS_STOP_POLICY_H

#include <errno.h>
#include <limits.h>
#include <stddef.h>
#include <string.h>
#include <sys/types.h>
#include <process_inventory.h>

/* OpenVPN's writepid directive stores a numeric PID, not a start_time. */
static inline int
openvpn_process_stop_parse_pid(const char *text, size_t length, pid_t *pid)
{
	unsigned long value = 0;
	size_t i;

	if (!text || !pid || length == 0) {
		errno = EINVAL;
		return -1;
	}
	if (text[length - 1] == '\n')
		length--;
	if (length == 0) {
		errno = EINVAL;
		return -1;
	}
	for (i = 0; i < length; i++) {
		unsigned int digit;
		if (text[i] < '0' || text[i] > '9') {
			errno = EINVAL;
			return -1;
		}
		digit = (unsigned int)(text[i] - '0');
		if (value > ((unsigned long)INT_MAX - digit) / 10UL) {
			errno = ERANGE;
			return -1;
		}
		value = value * 10UL + digit;
	}
	if (value <= 1UL) {
		errno = EINVAL;
		return -1;
	}
	*pid = (pid_t)value;
	return 0;
}

/* OpenVPN 2.5 --daemon progname remains argv[2] after POSIX daemon(). */
static inline int
openvpn_process_stop_identity_matches_role(
	const struct process_identity *identity, const char *daemon_name)
{
	return process_identity_argv2_matches(identity, daemon_name);
}

/* A missing writepid file is not proof that its daemon has stopped:
 * require a complete inventory scan before permitting resource cleanup. */
static inline int
openvpn_process_stop_missing_pidfile_other_identity_is_only_process(
	size_t inventory_count, const struct process_identity *inventory_identity,
	const struct process_identity *other_identity)
{
	if (inventory_count != 1 || !inventory_identity || !other_identity)
		return 0;
	return inventory_identity->pid == other_identity->pid &&
	       inventory_identity->start_time == other_identity->start_time &&
	       inventory_identity->argv0_hash == other_identity->argv0_hash &&
	       inventory_identity->argv1_hash == other_identity->argv1_hash &&
	       inventory_identity->argv2_hash == other_identity->argv2_hash &&
	       inventory_identity->comm_truncated == other_identity->comm_truncated &&
	       strcmp(inventory_identity->comm, other_identity->comm) == 0;
}

static inline enum process_presence
openvpn_process_stop_missing_pidfile_presence(
	enum process_presence inventory_presence, int inventory_error,
	int only_other_role_process)
{
	if (inventory_presence == PROCESS_PRESENCE_ABSENT ||
	    (inventory_presence == PROCESS_PRESENCE_RUNNING &&
	     only_other_role_process)) {
		errno = 0;
		return PROCESS_PRESENCE_ABSENT;
	}
	if (inventory_presence == PROCESS_PRESENCE_RUNNING) {
		errno = EAGAIN;
		return PROCESS_PRESENCE_UNKNOWN;
	}
	if (inventory_presence == PROCESS_PRESENCE_UNKNOWN) {
		errno = inventory_error > 0 ? inventory_error : EIO;
		return PROCESS_PRESENCE_UNKNOWN;
	}
	errno = EINVAL;
	return PROCESS_PRESENCE_UNKNOWN;
}

/* Never turn RUNNING or UNKNOWN into a successful teardown postcondition. */
static inline int
openvpn_process_stop_result(enum process_presence presence, int operation_status)
{
	if (operation_status != 0)
		return operation_status;
	return presence == PROCESS_PRESENCE_ABSENT ? 0 : -1;
}

#endif
