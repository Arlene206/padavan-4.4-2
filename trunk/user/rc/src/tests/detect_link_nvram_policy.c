#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include <string.h>

#include "detect_link_nvram_policy.h"
#include "wan_ifname_policy.h"

struct fake_writer {
	int calls;
	int result;
	int last_status;
};

static int
fake_write_status(void *context, int status)
{
	struct fake_writer *writer = (struct fake_writer *)context;

	if (!writer)
		return EINVAL;
	writer->calls++;
	writer->last_status = status;
	return writer->result;
}

static void
test_failed_publication_is_retried(void)
{
	struct fake_writer writer;
	int last_published = -1;

	writer.calls = 0;
	writer.result = -1;
	writer.last_status = -1;

	assert(detect_link_publish_wan_status(
		1, &last_published, fake_write_status, &writer) == -1);
	assert(writer.calls == 1);
	assert(writer.last_status == 1);
	assert(last_published == -1);

	writer.result = 0;
	assert(detect_link_publish_wan_status(
		1, &last_published, fake_write_status, &writer) == 0);
	assert(writer.calls == 2);
	assert(last_published == 1);

	assert(detect_link_publish_wan_status(
		1, &last_published, fake_write_status, &writer) == 0);
	assert(writer.calls == 2);
}

static void
test_changed_state_retries_without_replaying_side_effects(void)
{
	struct fake_writer writer;
	int last_published = 1;

	writer.calls = 0;
	writer.result = -1;
	writer.last_status = -1;

	assert(detect_link_publish_wan_status(
		0, &last_published, fake_write_status, &writer) == -1);
	assert(writer.calls == 1);
	assert(last_published == 1);

	writer.result = 0;
	assert(detect_link_publish_wan_status(
		0, &last_published, fake_write_status, &writer) == 0);
	assert(writer.calls == 2);
	assert(last_published == 0);
}

static void
test_first_known_status_forces_refresh(void)
{
	/* The first known sample must be handled even if already published. */
	assert(detect_link_wan_status_refresh_required(-1, 0, 0, 0, 0) == 1);
	assert(detect_link_wan_status_refresh_required(-1, 1, 1, 0, 0) == 1);
	/* Once handled and published, an unchanged sample is quiet. */
	assert(detect_link_wan_status_refresh_required(0, 0, 0, 0, 0) == 0);
	assert(detect_link_wan_status_refresh_required(1, 1, 1, 0, 0) == 0);
	/* A link transition or unconfirmed NVRAM publication remains active. */
	assert(detect_link_wan_status_refresh_required(0, 1, 1, 0, 0) == 1);
	assert(detect_link_wan_status_refresh_required(0, 0, -1, 0, 0) == 1);
	assert(detect_link_wan_status_refresh_required(0, 0, 0, EIO, 0) == 1);
	assert(detect_link_wan_status_refresh_required(0, 0, 0, 0, EIO) == 1);
}


static void
test_wan_notification_is_gated_by_link_transition(void)
{
	/* Initial known state and real transitions may notify once. */
	assert(detect_link_wan_notification_required(-1, 0, 2) == 1);
	assert(detect_link_wan_notification_required(-1, 1, 2) == 1);
	assert(detect_link_wan_notification_required(0, 1, 2) == 1);
	assert(detect_link_wan_notification_required(1, 0, 2) == 1);
	/* A handler retry caused only by LED/NVRAM errors must stay quiet. */
	assert(detect_link_wan_notification_required(0, 0, 2) == 0);
	assert(detect_link_wan_notification_required(1, 1, 2) == 0);
	/* Preserve the existing startup grace period. */
	assert(detect_link_wan_notification_required(-1, 0, 1) == 0);
}


static void
test_wan_link_sample_stays_unknown_until_success(void)
{
	int known = 0;

	assert(detect_link_wan_sample_known(known, -1) == 0);
	assert(detect_link_wan_sample_known(known, -EIO) == 0);
	assert(detect_link_wan_sample_known(known, 0) == 1);
	assert(detect_link_wan_sample_known(known, 1) == 1);
	assert(detect_link_wan_sample_known(1, -1) == 1);
	assert(detect_link_wan_sample_known(1, EIO) == 1);
}

static void
test_failed_refresh_blocks_stale_wan_side_effects(void)
{
	/* A cached status is usable until a scheduled refresh actually fails. */
	assert(detect_link_wan_sample_actions_allowed(1, 0, -EIO) == 1);
	assert(detect_link_wan_sample_actions_allowed(1, 1, 0) == 1);
	assert(detect_link_wan_sample_actions_allowed(1, 1, 1) == 1);
	assert(detect_link_wan_sample_actions_allowed(1, 1, -EIO) == 0);
	assert(detect_link_wan_sample_actions_allowed(0, 0, 0) == 0);
	assert(detect_link_wan_sample_actions_allowed(0, 1, 1) == 0);
}

static void
test_composite_lan_led_waits_for_valid_wan_sample(void)
{
	assert(detect_link_lan_led_refresh_allowed(2, 0) == 1);
	assert(detect_link_lan_led_refresh_allowed(3, 0) == 0);
	assert(detect_link_lan_led_refresh_allowed(3, 1) == 1);
	assert(detect_link_lan_led_refresh_allowed(1, 0) == 0);
	assert(detect_link_lan_led_refresh_allowed(1, 1) == 1);
}

static void
test_ap_mode_cache_changes_only_after_successful_read(void)
{
	int cached_ap_mode = 1;

	assert(detect_link_apply_ap_mode_read(EIO, 0, &cached_ap_mode) == EIO);
	assert(cached_ap_mode == 1);
	assert(detect_link_apply_ap_mode_read(0, 0, &cached_ap_mode) == 0);
	assert(cached_ap_mode == 0);
	assert(detect_link_apply_ap_mode_read(0, 1, &cached_ap_mode) == 0);
	assert(cached_ap_mode == 1);
	assert(detect_link_apply_ap_mode_read(0, 1, NULL) == EINVAL);
}

static void
test_post_wan_hook_retries_failed_snapshot(void)
{
	int pending = 1;

	assert(detect_link_post_wan_script_completion_status(EIO, &pending) == EIO);
	assert(pending == 1);
	assert(detect_link_post_wan_script_completion_status(-EIO, &pending) == EIO);
	assert(pending == 1);
	assert(detect_link_post_wan_script_completion_status(0, &pending) == 0);
	assert(pending == 0);
	assert(detect_link_post_wan_script_completion_status(0, NULL) == EINVAL);
}

static void
test_post_wan_hook_retries_dispatch_failure(void)
{
	int pending = 1;

	assert(detect_link_post_wan_script_dispatch_status(
		-1, EMFILE, &pending) == EMFILE);
	assert(pending == 1);
	assert(detect_link_post_wan_script_dispatch_status(
		-1, 0, &pending) == EIO);
	assert(pending == 1);

	/* Once system() starts the shell, do not replay hook side effects. */
	assert(detect_link_post_wan_script_dispatch_status(
		0, 0, &pending) == 0);
	assert(pending == 0);
	pending = 1;
	assert(detect_link_post_wan_script_dispatch_status(
		256, 0, &pending) == 0);
	assert(pending == 0);
	assert(detect_link_post_wan_script_dispatch_status(
		-1, EIO, NULL) == EINVAL);
}

static void
test_post_wan_interface_snapshot_fails_closed(void)
{
	char ifname[16];

	memset(ifname, 0xa5, sizeof(ifname));
	assert(wan_ifname_snapshot_status(EIO, "eth0",
					  ifname, sizeof(ifname)) == EIO);
	assert(ifname[0] == '\0');
	assert(wan_ifname_snapshot_status(0, "eth0;reboot",
					  ifname, sizeof(ifname)) == EINVAL);
	assert(ifname[0] == '\0');
	assert(wan_ifname_snapshot_status(0, "eth0\nreboot",
					  ifname, sizeof(ifname)) == EINVAL);
	assert(ifname[0] == '\0');
	assert(wan_ifname_snapshot_status(0, "1234567890123456",
					  ifname, sizeof(ifname)) == ENAMETOOLONG);
	assert(ifname[0] == '\0');
	assert(wan_ifname_snapshot_status(0, "",
					  ifname, sizeof(ifname)) == EINVAL);
	assert(ifname[0] == '\0');
	assert(wan_ifname_snapshot_status(0, "eth0",
					  ifname, sizeof(ifname)) == 0);
	assert(strcmp(ifname, "eth0") == 0);
}

static void
test_invalid_policy_arguments_fail_closed(void)
{
	struct fake_writer writer;

	writer.calls = 0;
	writer.result = 0;
	writer.last_status = -1;
	assert(detect_link_publish_wan_status(
		1, NULL, fake_write_status, &writer) == EINVAL);
	assert(detect_link_publish_wan_status(
		1, &writer.last_status, NULL, &writer) == EINVAL);
	assert(writer.calls == 0);
}

int
main(void)
{
	test_failed_publication_is_retried();
	test_changed_state_retries_without_replaying_side_effects();
	test_first_known_status_forces_refresh();
	test_wan_notification_is_gated_by_link_transition();
	test_wan_link_sample_stays_unknown_until_success();
	test_failed_refresh_blocks_stale_wan_side_effects();
	test_composite_lan_led_waits_for_valid_wan_sample();
	test_ap_mode_cache_changes_only_after_successful_read();
	test_post_wan_hook_retries_failed_snapshot();
	test_post_wan_hook_retries_dispatch_failure();
	test_post_wan_interface_snapshot_fails_closed();
	test_invalid_policy_arguments_fail_closed();
	puts("detect_link WAN NVRAM mirror retry policy: PASS");
	return 0;
}
