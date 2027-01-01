#include <stdio.h>

#include "httpd_nvram_commit_policy.h"

static int
test_checked_nvram_status_preserves_backend_errors(void)
{
	if (httpd_nvram_read_status(0, 0) != 0 ||
	    httpd_nvram_read_status(1, 0) != 0 ||
	    httpd_nvram_read_status(-1, EACCES) != EACCES ||
	    httpd_nvram_read_status(-1, 0) != EIO ||
	    httpd_nvram_read_status(2, 0) != EIO)
		return 1;
	if (httpd_nvram_write_status(0, EIO) != 0 ||
	    httpd_nvram_write_status(-1, EACCES) != EACCES ||
	    httpd_nvram_write_status(-1, 0) != EIO ||
	    httpd_nvram_write_status(1, 0) != EIO)
		return 1;
	return 0;
}

static int
test_manual_commit_read_error_fails_closed(void)
{
	if (httpd_nvram_commit_mode_status(0, 0) != 0 ||
	    httpd_nvram_commit_mode_status(0, 1) !=
			HTTPD_NVRAM_COMMIT_DEFERRED ||
	    httpd_nvram_commit_mode_status(-1, 0) != -1 ||
	    httpd_nvram_commit_mode_status(-1, 1) != -1 ||
	    httpd_nvram_commit_mode_status(EIO, 0) != EIO)
		return 1;
	return 0;
}

static int
test_wan_nat_mode_update_requires_checked_sw_mode(void)
{
	if (httpd_nvram_wan_nat_sw_mode_action(0, 3) != 0)
		return 1;
	if (httpd_nvram_wan_nat_sw_mode_action(0, 1) != 1 ||
	    httpd_nvram_wan_nat_sw_mode_action(0, 4) != 1)
		return 1;
	if (httpd_nvram_wan_nat_sw_mode_action(-1, 0) != -1 ||
	    httpd_nvram_wan_nat_sw_mode_action(-1, 3) != -1 ||
	    httpd_nvram_wan_nat_sw_mode_action(EIO, 1) != -1)
		return 1;
	return 0;
}

static int
test_manual_commit_is_accepted_for_runtime_apply(void)
{
	if (!httpd_nvram_commit_accepted(0) ||
	    !httpd_nvram_commit_accepted(HTTPD_NVRAM_COMMIT_DEFERRED) ||
	    httpd_nvram_commit_accepted(-1) ||
	    httpd_nvram_commit_accepted(EIO))
		return 1;
	return 0;
}

static int
test_restore_reboot_requires_marker_and_persisted_commit(void)
{
	if (!httpd_nvram_restore_allows_reboot(0, 0))
		return 1;
	if (httpd_nvram_restore_allows_reboot(-1, 0) ||
	    httpd_nvram_restore_allows_reboot(0, -1) ||
	    httpd_nvram_restore_allows_reboot(-1, -1) ||
	    httpd_nvram_restore_allows_reboot(1, 0) ||
	    httpd_nvram_restore_allows_reboot(0, HTTPD_NVRAM_COMMIT_DEFERRED))
		return 1;
	return 0;
}

static int
test_dirty_state_tracks_durability(void)
{
	if (!httpd_nvram_commit_clears_dirty(0))
		return 1;
	if (httpd_nvram_commit_clears_dirty(-1))
		return 1;
	if (httpd_nvram_commit_clears_dirty(HTTPD_NVRAM_COMMIT_DEFERRED))
		return 1;
	return 0;
}

static int
test_manual_mode_defers_until_commit(void)
{
	if (!httpd_nvram_reboot_requires_commit(1, 0))
		return 1;
	if (!httpd_nvram_reboot_requires_commit(1, 1))
		return 1;
	if (httpd_nvram_reboot_requires_commit(0, 0))
		return 1;
	if (!httpd_nvram_reboot_requires_commit(0, 1))
		return 1;
	return 0;
}

static int
test_failed_commit_blocks_reboot(void)
{
	if (httpd_nvram_reboot_is_safe(1, -1))
		return 1;
	if (httpd_nvram_reboot_is_safe(1, HTTPD_NVRAM_COMMIT_DEFERRED))
		return 1;
	if (!httpd_nvram_reboot_is_safe(1, 0))
		return 1;
	if (!httpd_nvram_reboot_is_safe(0, -1))
		return 1;
	return 0;
}

int
main(void)
{
	if (test_checked_nvram_status_preserves_backend_errors() ||
	    test_manual_commit_read_error_fails_closed() ||
	    test_wan_nat_mode_update_requires_checked_sw_mode() ||
	    test_manual_commit_is_accepted_for_runtime_apply() ||
	    test_restore_reboot_requires_marker_and_persisted_commit() ||
	    test_dirty_state_tracks_durability() ||
	    test_manual_mode_defers_until_commit() ||
	    test_failed_commit_blocks_reboot()) {
		fprintf(stderr, "HTTPD NVRAM commit policy: FAIL\n");
		return 1;
	}
	printf("HTTPD NVRAM commit policy: PASS\n");
	return 0;
}
