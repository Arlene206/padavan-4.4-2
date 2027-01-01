#include <assert.h>
#include <errno.h>
#include <stdio.h>

#include "samba_fastpath_policy.h"
#include "service_start_status.h"

static void
test_run_samba_daemon_and_fastpath_first_error_survives_logging(void)
{
	int operation_errno = 0;

	/* A failed nmbd transition is captured before the smbd transition. */
	operation_errno = rc_first_service_start_errno(operation_errno, -1, ENOSPC);
	assert(operation_errno == ENOSPC);

	/* A later smbd failure or positive fastpath status cannot replace it. */
	operation_errno = rc_first_service_start_errno(operation_errno, -1, EACCES);
	operation_errno = rc_first_service_start_errno(operation_errno, EIO, EIO);
	assert(operation_errno == ENOSPC);

	/* The final errno must survive diagnostics, rollback and lock cleanup. */
	errno = EBUSY;
	rc_service_lifecycle_restore_errno(operation_errno);
	assert(errno == ENOSPC);

	/* A fastpath failure is primary when both daemons completed successfully. */
	operation_errno = 0;
	operation_errno = rc_first_service_start_errno(operation_errno, EACCES, EACCES);
	operation_errno = rc_first_service_start_errno(operation_errno, -1, EBUSY);
	assert(operation_errno == EACCES);
}

int
main(void)
{
	test_run_samba_daemon_and_fastpath_first_error_survives_logging();

	assert(samba_fastpath_should_enable(1, PROCESS_PRESENCE_RUNNING));
	assert(!samba_fastpath_should_enable(1, PROCESS_PRESENCE_ABSENT));
	assert(!samba_fastpath_should_enable(1, PROCESS_PRESENCE_UNKNOWN));
	assert(!samba_fastpath_should_enable(1, (enum process_presence)9));
	assert(!samba_fastpath_should_enable(0, PROCESS_PRESENCE_RUNNING));
	assert(!samba_fastpath_should_enable(-1, PROCESS_PRESENCE_RUNNING));

	{
		int configured = -1;

		assert(samba_fastpath_selector_status(0, 1, &configured) == 0);
		assert(configured == 1);
		assert(samba_fastpath_selector_status(0, 0, &configured) == 0);
		assert(configured == 0);
		assert(samba_fastpath_selector_status(EIO, 1, &configured) == EIO);
		assert(configured == 0);
		assert(samba_fastpath_selector_status(EACCES, 1, &configured) == EACCES);
		assert(samba_fastpath_selector_status(-1, 1, &configured) == EIO);
		assert(samba_fastpath_selector_status(0, 2, &configured) == EINVAL);
		assert(samba_fastpath_selector_status(0, -1, &configured) == EINVAL);
		assert(samba_fastpath_selector_status(0, 1, NULL) == EINVAL);
	}

	assert(samba_fastpath_config_status(0) == 0);
	/* The hook is optional on platforms without the driver implementation. */
	assert(samba_fastpath_config_status(ENOENT) == 0);
	assert(samba_fastpath_config_status(EIO) == EIO);
	assert(samba_fastpath_config_status(EACCES) == EACCES);
	assert(samba_fastpath_config_status(-1) == EIO);

	assert(samba_fastpath_presence_status(PROCESS_PRESENCE_RUNNING, 0) == 0);
	assert(samba_fastpath_presence_status(PROCESS_PRESENCE_ABSENT, 0) == 0);
	assert(samba_fastpath_presence_status(PROCESS_PRESENCE_UNKNOWN, EACCES) == EACCES);
	assert(samba_fastpath_presence_status(PROCESS_PRESENCE_UNKNOWN, 0) == EIO);
	assert(samba_fastpath_presence_status(PROCESS_PRESENCE_UNKNOWN, -1) == EIO);
	assert(samba_fastpath_presence_status((enum process_presence)9, 0) == EINVAL);

	{
		int available = 91;

		assert(samba_fastpath_address_status(0, 1, &available) == 0);
		assert(available == 1);
		assert(samba_fastpath_address_status(0, 0, &available) == 0);
		assert(available == 0);
		assert(samba_fastpath_address_status(EADDRNOTAVAIL, 0, &available) == 0);
		assert(available == 0);
		assert(samba_fastpath_address_status(EACCES, 0, &available) == EACCES);
		assert(available == 0);
		assert(samba_fastpath_address_status(EIO, 0, &available) == EIO);
		assert(available == 0);
		assert(samba_fastpath_address_status(-1, 0, &available) == EIO);
		assert(available == 0);
		assert(samba_fastpath_address_status(0, 2, &available) == EINVAL);
		assert(available == 0);
		assert(samba_fastpath_address_status(0, 1, NULL) == EINVAL);
	}

	assert(samba_fastpath_stop_result(0, 0) == 0);
	/* No proc hook means this kernel has no SMB fastpath state to clear. */
	assert(samba_fastpath_stop_result(0, ENOENT) == 0);
	assert(samba_fastpath_stop_result(0, EIO) == -1);
	assert(samba_fastpath_stop_result(0, EACCES) == -1);
	assert(samba_fastpath_stop_result(-1, EIO) == -1);
	assert(samba_fastpath_stop_result(-2, EIO) == -2);
	assert(samba_fastpath_stop_result(7, EIO) == 7);

	puts("Samba fastpath process-presence, address-status and stop-state policy: PASS");
	return 0;
}
