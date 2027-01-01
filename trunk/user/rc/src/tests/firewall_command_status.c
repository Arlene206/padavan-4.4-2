#include <assert.h>
#include <stddef.h>
#include <signal.h>
#include "../firewall_command_status.h"

int
main(void)
{
	int status;

	assert(firewall_command_status_ok(0));
	assert(!firewall_command_status_ok(-1));
	assert(!firewall_command_status_ok(1 << 8));

	assert(firewall_command_status_exit_code(0) == 0);
	assert(firewall_command_status_exit_code(7 << 8) == 7);
	assert(firewall_command_status_exit_code(SIGTERM) == -1);
	assert(firewall_command_status_exit_code(-1) == -1);

	assert(firewall_command_status_signal(SIGTERM) == SIGTERM);
	assert(firewall_command_status_signal(1 << 8) == 0);
	assert(firewall_command_status_signal(-1) == 0);

	assert(firewall_command_status_to_errno(0, 0) == 0);
	assert(firewall_command_status_to_errno(7 << 8, 0) == EIO);
	assert(firewall_command_status_to_errno(SIGTERM, 0) == EIO);
	assert(firewall_command_status_to_errno(-1, EACCES) == EACCES);
	assert(firewall_command_status_to_errno(-1, 0) == EIO);

	/*
	 * system() errno is captured before diagnostic logging. The callback
	 * result must restore that first failure even if logging changes errno.
	 */
	errno = EBUSY;
	assert(firewall_command_status_callback_result(-1, EACCES) == -1);
	assert(errno == EACCES);
	assert(firewall_command_status_callback_result(7 << 8, EBUSY) == -1);
	assert(errno == EIO);
	assert(firewall_command_status_callback_result(SIGTERM, ENOSPC) == -1);
	assert(errno == EIO);
	errno = EDOM;
	assert(firewall_command_status_callback_result(0, EACCES) == 0);
	assert(errno == EDOM);

	/* A writer error predates close and cleanup failures. */
	assert(firewall_snapshot_writer_errno(0, 0, 0, 0) == 0);
	assert(firewall_snapshot_writer_errno(7 << 8, 0, 0, 0) == EIO);
	assert(firewall_snapshot_writer_errno(-1, EACCES, 0, 0) == EACCES);
	assert(firewall_snapshot_writer_errno(7 << 8, 0, -1, ENOSPC) == EIO);
	assert(firewall_snapshot_writer_errno(0, 0, -1, ENOSPC) == ENOSPC);
	assert(firewall_snapshot_writer_errno(0, 0, -1, 0) == EIO);
	assert(firewall_snapshot_writer_errno(-1, EACCES, -1, EBADF) == EACCES);

	status = 127 << 8;
	assert(!firewall_command_status_ok(status));
	assert(firewall_command_status_exit_code(status) == 127);

	{
		firewall_restore_state_t state;

		firewall_restore_state_reset(&state);
		assert(firewall_restore_state_ok(&state));

		firewall_restore_state_record(&state, 0);
		assert(firewall_restore_state_ok(&state));

		firewall_restore_state_record(&state, 7 << 8);
		assert(!firewall_restore_state_ok(&state));

		/* Later table success must not clear an earlier failure. */
		firewall_restore_state_record(&state, 0);
		assert(!firewall_restore_state_ok(&state));

		firewall_restore_state_fail(&state);
		assert(!firewall_restore_state_ok(&state));

		firewall_restore_state_reset(&state);
		assert(firewall_restore_state_ok(&state));
		assert(!firewall_restore_state_ok(NULL));
	}

	return 0;
}
