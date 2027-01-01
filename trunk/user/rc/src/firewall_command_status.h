/*
 * Decode system(3)/wait status values for firewall and extension commands.
 */
#ifndef FIREWALL_COMMAND_STATUS_H
#define FIREWALL_COMMAND_STATUS_H

#include <errno.h>
#include <sys/wait.h>

static int
firewall_command_status_ok(int status)
{
	return status >= 0 && WIFEXITED(status) && WEXITSTATUS(status) == 0;
}

static int
firewall_command_status_exit_code(int status)
{
	if (status < 0 || !WIFEXITED(status))
		return -1;

	return WEXITSTATUS(status);
}

static int
firewall_command_status_signal(int status)
{
	if (status < 0 || !WIFSIGNALED(status))
		return 0;

	return WTERMSIG(status);
}

/* Convert system(3)'s encoded result to the errno domain used by RC actions. */
static int
firewall_command_status_to_errno(int status, int system_errno)
{
	if (firewall_command_status_ok(status))
		return 0;
	if (status == -1 && system_errno > 0)
		return system_errno;
	return EIO;
}

/*
 * A restore callback must leave errno describing the command failure even
 * after diagnostic logging, which may itself change errno.
 */
static int
firewall_command_status_callback_result(int status, int command_errno)
{
	int error_number;

	error_number = firewall_command_status_to_errno(status, command_errno);
	if (error_number == 0)
		return 0;
	errno = error_number;
	return -1;
}

/* Preserve the earliest snapshot failure: the writer precedes close/cleanup. */
static int
firewall_snapshot_writer_errno(int command_status, int command_errno,
			       int close_status, int close_errno)
{
	int command_error;

	command_error = firewall_command_status_to_errno(command_status,
							command_errno);
	if (command_error != 0)
		return command_error;
	if (close_status == 0)
		return 0;
	return close_errno > 0 ? close_errno : EIO;
}

typedef struct {
	int failed;
} firewall_restore_state_t;

/* Preserve the first core-table staging/restore failure for this rebuild. */
static void
firewall_restore_state_reset(firewall_restore_state_t *state)
{
	if (state)
		state->failed = 0;
}

static void
firewall_restore_state_fail(firewall_restore_state_t *state)
{
	if (state)
		state->failed = 1;
}

static void
firewall_restore_state_record(firewall_restore_state_t *state, int status)
{
	if (state && !firewall_command_status_ok(status))
		state->failed = 1;
}

static int
firewall_restore_state_ok(const firewall_restore_state_t *state)
{
	return state && !state->failed;
}

#endif
