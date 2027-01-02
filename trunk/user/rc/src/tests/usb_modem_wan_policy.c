#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include <string.h>

#include "usb_modem_wan_policy.h"
#include "wan_nvram_status_policy.h"

struct fake_nvram_writer {
	int result;
	int saved_errno;
	int calls;
	char name[32];
	int value;
};

static int
fake_nvram_set_int(void *opaque, const char *name, int value)
{
	struct fake_nvram_writer *fake = (struct fake_nvram_writer *)opaque;

	fake->calls++;
	snprintf(fake->name, sizeof(fake->name), "%s", name);
	fake->value = value;
	errno = fake->saved_errno;
	return fake->result;
}

static void
test_success_publishes_unit_key_and_value(void)
{
	struct fake_nvram_writer fake;

	memset(&fake, 0, sizeof(fake));
	fake.saved_errno = EACCES;
	assert(usb_modem_wan_publish_nvram(0, 0, fake_nvram_set_int, &fake) == 0);
	assert(fake.calls == 1);
	assert(strcmp(fake.name, "wan0_modem_dev") == 0);
	assert(fake.value == 0);
}

static void
test_nonzero_unit_formats_expected_key(void)
{
	struct fake_nvram_writer fake;

	memset(&fake, 0, sizeof(fake));
	assert(usb_modem_wan_publish_nvram(12, 7, fake_nvram_set_int, &fake) == 0);
	assert(strcmp(fake.name, "wan12_modem_dev") == 0);
	assert(fake.value == 7);
}

static void
test_write_failure_preserves_errno(void)
{
	struct fake_nvram_writer fake;

	memset(&fake, 0, sizeof(fake));
	fake.result = -1;
	fake.saved_errno = ENOSPC;
	assert(usb_modem_wan_publish_nvram(0, 1, fake_nvram_set_int, &fake) == ENOSPC);
	assert(fake.calls == 1);
}

static void
test_write_failure_without_errno_fails_closed(void)
{
	struct fake_nvram_writer fake;

	memset(&fake, 0, sizeof(fake));
	fake.result = -1;
	assert(usb_modem_wan_publish_nvram(0, 1, fake_nvram_set_int, &fake) == EIO);
	assert(fake.calls == 1);
}

static void
test_unexpected_nonzero_result_fails_closed(void)
{
	struct fake_nvram_writer fake;

	memset(&fake, 0, sizeof(fake));
	fake.result = 1;
	assert(usb_modem_wan_publish_nvram(0, 1, fake_nvram_set_int, &fake) == EIO);
	assert(fake.calls == 1);
}

static void
test_invalid_arguments_do_not_write(void)
{
	struct fake_nvram_writer fake;

	memset(&fake, 0, sizeof(fake));
	assert(usb_modem_wan_publish_nvram(-1, 0, fake_nvram_set_int, &fake) == EINVAL);
	assert(usb_modem_wan_publish_nvram(0, -1, fake_nvram_set_int, &fake) == EINVAL);
	assert(usb_modem_wan_publish_nvram(0, 0, NULL, &fake) == EINVAL);
	assert(fake.calls == 0);
}

static void
test_key_format_rejects_truncation(void)
{
	char key[8] = "x";

	assert(usb_modem_wan_format_nvram_key(0, key, sizeof(key)) == ENAMETOOLONG);
	assert(key[0] == '\0');
}

static void
test_key_format_rejects_invalid_arguments(void)
{
	char key[32];

	assert(usb_modem_wan_format_nvram_key(-1, key, sizeof(key)) == EINVAL);
	assert(usb_modem_wan_format_nvram_key(0, NULL, sizeof(key)) == EINVAL);
	assert(usb_modem_wan_format_nvram_key(0, key, 0) == EINVAL);
}

static void
test_missing_modem_dev_retains_zero_default(void)
{
	int devnum = 99;
	assert(usb_modem_wan_parse_devnum_status(0, 0, NULL, &devnum) == 0);
	assert(devnum == 0);
}

static void
test_present_modem_dev_parses_zero_and_nonzero(void)
{
	int devnum = -1;
	assert(usb_modem_wan_parse_devnum_status(1, 0, "0", &devnum) == 0);
	assert(devnum == 0);
	assert(usb_modem_wan_parse_devnum_status(1, 0, "7", &devnum) == 0);
	assert(devnum == 7);
	assert(usb_modem_wan_parse_devnum_status(1, 0, "-1", &devnum) == 0);
	assert(devnum == -1);
}

static void
test_parser_preserves_legacy_atoi_numeric_prefix_semantics(void)
{
	int devnum = 0;
	assert(usb_modem_wan_parse_devnum_status(1, 0, " 2\t", &devnum) == 0);
	assert(devnum == 2);
	assert(usb_modem_wan_parse_devnum_status(1, 0, "2modem", &devnum) == 0);
	assert(devnum == 2);
	assert(usb_modem_wan_parse_devnum_status(1, 0, "modem", &devnum) == 0);
	assert(devnum == 0);
	assert(usb_modem_wan_parse_devnum_status(1, 0, "", &devnum) == 0);
	assert(devnum == 0);
	assert(usb_modem_wan_parse_devnum_status(1, 0, "  \t", &devnum) == 0);
	assert(devnum == 0);
}

static void
test_backend_read_errors_are_not_treated_as_absent_key(void)
{
	int devnum = 7;
	assert(usb_modem_wan_parse_devnum_status(-1, ENOSPC, NULL, &devnum) == ENOSPC);
	assert(devnum == 0);
	assert(usb_modem_wan_parse_devnum_status(-1, 0, NULL, &devnum) == EIO);
	assert(usb_modem_wan_parse_devnum_status(2, 0, "7", &devnum) == EIO);
	assert(usb_modem_wan_parse_devnum_status(1, 0, NULL, &devnum) == EIO);
}

static void
test_integer_overflow_is_reported(void)
{
	int devnum = 0;
	assert(usb_modem_wan_parse_devnum_status(
		1, 0, "999999999999999999999999", &devnum) == ERANGE);
	assert(devnum == 0);
}

static void
test_null_output_is_rejected(void)
{
	assert(usb_modem_wan_parse_devnum_status(0, 0, NULL, NULL) == EINVAL);
}

static void
test_devnum_match_requires_exact_selected_identity(void)
{
	int matches = 0;

	assert(usb_modem_wan_devnum_matches_status(1, 0, "17", 17, &matches) == 0);
	assert(matches == 1);
	assert(usb_modem_wan_devnum_matches_status(1, 0, "18", 17, &matches) == 0);
	assert(matches == 0);
}

static void
test_devnum_match_preserves_absent_key_default(void)
{
	int matches = 1;

	assert(usb_modem_wan_devnum_matches_status(0, 0, NULL, 17, &matches) == 0);
	assert(matches == 0);
	assert(usb_modem_wan_devnum_matches_status(0, 0, NULL, 0, &matches) == 0);
	assert(matches == 1);
}

static void
test_devnum_match_propagates_backend_errors(void)
{
	int matches = 1;

	assert(usb_modem_wan_devnum_matches_status(-1, ENOSPC, NULL, 17, &matches) == ENOSPC);
	assert(matches == 0);
	assert(usb_modem_wan_devnum_matches_status(-1, 0, NULL, 17, &matches) == EIO);
	assert(usb_modem_wan_devnum_matches_status(2, 0, "17", 17, &matches) == EIO);
}

static void
test_devnum_match_rejects_null_output(void)
{
	assert(usb_modem_wan_devnum_matches_status(1, 0, "17", 17, NULL) == EINVAL);
}

static void
test_ndis_stop_target_requires_the_snapshot_physical_identity(void)
{
	assert(usb_modem_wan_ndis_stop_target_status(
		17, "wwan0", 0, 17, "wwan0") == 0);

	/* A different USB device or a reused interface name is never ours. */
	assert(usb_modem_wan_ndis_stop_target_status(
		17, "wwan0", 0, 18, "wwan0") == EXDEV);
	assert(usb_modem_wan_ndis_stop_target_status(
		17, "wwan0", 0, 17, "wwan1") == EXDEV);
	assert(usb_modem_wan_ndis_stop_target_status(
		17, "wwan0", 0, 17, "weth0") == EXDEV);

	/* A hot-unplug is distinguishable from failed metadata inspection. */
	assert(usb_modem_wan_ndis_stop_target_status(
		17, "wwan0", ENOENT, 0, NULL) == ENOENT);
	assert(usb_modem_wan_ndis_stop_target_status(
		17, "wwan0", EACCES, 0, NULL) == EACCES);
	assert(usb_modem_wan_ndis_stop_target_status(
		17, "wwan0", EXDEV, 0, NULL) == EXDEV);
	assert(usb_modem_wan_ndis_stop_target_status(
		17, "wwan0", -1, 0, NULL) == EIO);

	assert(usb_modem_wan_ndis_stop_target_status(
		0, "wwan0", 0, 0, "wwan0") == EINVAL);
	assert(usb_modem_wan_ndis_stop_target_status(
		17, NULL, 0, 17, "wwan0") == EINVAL);
	assert(usb_modem_wan_ndis_stop_target_status(
		17, "wwan0", 0, 17, NULL) == EIO);
}

static void
test_legacy_boolean_fails_closed_on_identity_read_error(void)
{
	assert(usb_modem_wan_legacy_boolean(0, 0) == 0);
	assert(usb_modem_wan_legacy_boolean(0, 1) == 1);
	assert(usb_modem_wan_legacy_boolean(EIO, 0) == 1);
	assert(usb_modem_wan_legacy_boolean(ENOSPC, 1) == 1);
}

static void
test_interface_presence_distinguishes_absent_from_unknown(void)
{
	int interface_present = 1;

	/* A successful flags query proves presence even when the link is down. */
	assert(usb_modem_wan_interface_presence_status(0, 0, ENODEV,
		&interface_present) == 0);
	assert(interface_present == 1);

	/* ENODEV is the only observation treated as conclusively absent. */
	interface_present = 1;
	assert(usb_modem_wan_interface_presence_status(-1, ENODEV, ENODEV,
		&interface_present) == 0);
	assert(interface_present == 0);

	/* Other failed probes must remain errors, never false absence. */
	interface_present = 1;
	assert(usb_modem_wan_interface_presence_status(-1, EACCES, ENODEV,
		&interface_present) == EACCES);
	assert(interface_present == 0);
	assert(usb_modem_wan_interface_presence_status(-1, EIO, ENODEV,
		&interface_present) == EIO);
	assert(usb_modem_wan_interface_presence_status(-1, 0, ENODEV,
		&interface_present) == EIO);
	assert(usb_modem_wan_interface_presence_status(-1, -1, ENODEV,
		&interface_present) == EIO);

	assert(usb_modem_wan_interface_presence_status(-1, ENODEV, ENODEV,
		NULL) == EINVAL);
	assert(usb_modem_wan_interface_presence_status(-1, ENODEV, 0,
		&interface_present) == EINVAL);
}


static void
test_debug_flag_uses_checked_integer_parser(void)
{
	int debug_value = 0;
	int status;

	status = rc_wan_nvram_parse_int_value("1", &debug_value);
	assert(status == 0 && usb_modem_wan_debug_option_is_enabled(status, debug_value));

	status = rc_wan_nvram_parse_int_value("0", &debug_value);
	assert(status == 0 && !usb_modem_wan_debug_option_is_enabled(status, debug_value));

	status = rc_wan_nvram_parse_int_value(" 1 \t", &debug_value);
	assert(status == 0 && usb_modem_wan_debug_option_is_enabled(status, debug_value));

	debug_value = 1;
	status = rc_wan_nvram_parse_int_value("1debug", &debug_value);
	assert(status == EINVAL && !usb_modem_wan_debug_option_is_enabled(status, debug_value));

	debug_value = 1;
	status = rc_wan_nvram_parse_int_value("2147483648", &debug_value);
	assert(status == ERANGE && !usb_modem_wan_debug_option_is_enabled(status, debug_value));
}


static void
test_runtime_snapshot_reads_protocol_only_for_non_modem_wan(void)
{
	int required = -1;

	assert(usb_modem_wan_protocol_snapshot_required(
		USB_MODEM_WAN_IDENTITY_ONLY, 0, &required) == 0 && required == 0);
	assert(usb_modem_wan_protocol_snapshot_required(
		USB_MODEM_WAN_IDENTITY_DHCP_CALLBACK, 0, &required) == 0 && required == 1);
	assert(usb_modem_wan_protocol_snapshot_required(
		USB_MODEM_WAN_IDENTITY_DHCP_CALLBACK, 1, &required) == 0 && required == 1);
	assert(usb_modem_wan_protocol_snapshot_required(
		USB_MODEM_WAN_IDENTITY_DHCP_CALLBACK, 2, &required) == 0 && required == 1);
	assert(usb_modem_wan_protocol_snapshot_required(
		USB_MODEM_WAN_IDENTITY_RUNTIME, 0, &required) == 0 && required == 1);
	assert(usb_modem_wan_protocol_snapshot_required(
		USB_MODEM_WAN_IDENTITY_RUNTIME, 1, &required) == 0 && required == 0);
	assert(usb_modem_wan_protocol_snapshot_required(
		USB_MODEM_WAN_IDENTITY_RUNTIME, 2, &required) == 0 && required == 0);

	required = -1;
	assert(usb_modem_wan_protocol_snapshot_required(3, 0, &required) == EINVAL &&
	       required == 0);
	required = -1;
	assert(usb_modem_wan_protocol_snapshot_required(
		USB_MODEM_WAN_IDENTITY_RUNTIME, -1, &required) == EINVAL && required == 0);
	assert(usb_modem_wan_protocol_snapshot_required(
		USB_MODEM_WAN_IDENTITY_RUNTIME, 0, NULL) == EINVAL);
}

static void
test_dhcp_callback_identity_uses_coherent_modem_ppp_snapshot(void)
{
	int modem_unit_id = 0, wan_proto = 0, is_manual = 1;
	const int pppoe = 1, pptp = 2, l2tp = 3, dhcp = 4, static_proto = 5;
	assert(usb_modem_wan_callback_identity_resolve(
		"ppp0", 17, 0, "", 0, 10, 10, EIO, 0,
		pppoe, pptp, l2tp, dhcp, static_proto, 1,
		&modem_unit_id, &wan_proto, &is_manual) == 0);
	assert(modem_unit_id == 1 && wan_proto == 0 && is_manual == 0);
	assert(usb_modem_wan_callback_identity_resolve(
		"ppp0", 0, 0, "", 0, 10, 10, 0, pppoe,
		pppoe, pptp, l2tp, dhcp, static_proto, 1,
		&modem_unit_id, &wan_proto, &is_manual) == 0);
	assert(modem_unit_id == 0 && wan_proto == pppoe && is_manual == 1);
}

static void
test_dhcp_callback_identity_matches_ndis_snapshot_interface(void)
{
	int modem_unit_id = 0, wan_proto = 0, is_manual = 1;
	assert(usb_modem_wan_callback_identity_resolve(
		"wwan0", 17, 0, "wwan0", 1, -1, 10, 0, 0,
		1, 2, 3, 4, 5, 1,
		&modem_unit_id, &wan_proto, &is_manual) == 0);
	assert(modem_unit_id == 2 && wan_proto == 0 && is_manual == 0);
}

static void
test_dhcp_callback_identity_uses_protocol_when_modem_interface_differs(void)
{
	int modem_unit_id = 9, wan_proto = 9, is_manual = 9;
	assert(usb_modem_wan_callback_identity_resolve(
		"wwan0", 17, 0, "wwan1", 1, -1, 10, 0, 4,
		1, 2, 3, 4, 5, 1,
		&modem_unit_id, &wan_proto, &is_manual) == 0);
	assert(modem_unit_id == 0 && wan_proto == 4 && is_manual == 0);
}

static void
test_dhcp_callback_identity_propagates_ifname_read_error(void)
{
	int modem_unit_id = 9, wan_proto = 9, is_manual = 9;
	assert(usb_modem_wan_callback_identity_resolve(
		"wwan0", 17, EACCES, NULL, 1, -1, 10, 0, 4,
		1, 2, 3, 4, 5, 1,
		&modem_unit_id, &wan_proto, &is_manual) == EACCES);
	assert(modem_unit_id == 0 && wan_proto == 0 && is_manual == 0);
}

static void
test_dhcp_callback_identity_propagates_protocol_read_error(void)
{
	int modem_unit_id = 9, wan_proto = 9, is_manual = 9;
	assert(usb_modem_wan_callback_identity_resolve(
		"eth2", 0, 0, "", 0, -1, 10, EIO, 0,
		1, 2, 3, 4, 5, 1,
		&modem_unit_id, &wan_proto, &is_manual) == EIO);
	assert(modem_unit_id == 0 && wan_proto == 0 && is_manual == 0);
}

static void
test_dhcp_callback_identity_rejects_unknown_protocol(void)
{
	int modem_unit_id = 9, wan_proto = 9, is_manual = 9;
	assert(usb_modem_wan_callback_identity_resolve(
		"eth2", 0, 0, "", 0, -1, 10, 0, 99,
		1, 2, 3, 4, 5, 1,
		&modem_unit_id, &wan_proto, &is_manual) == EINVAL);
	assert(modem_unit_id == 0 && wan_proto == 0 && is_manual == 0);
}

static void
test_dhcp_callback_identity_skips_protocol_for_non_callback_callers(void)
{
	int modem_unit_id = 9, wan_proto = 9, is_manual = 9;
	assert(usb_modem_wan_callback_identity_resolve(
		"eth2", 0, 0, NULL, 0, -1, 10, EIO, 0,
		1, 2, 3, 4, 5, 0,
		&modem_unit_id, &wan_proto, &is_manual) == 0);
	assert(modem_unit_id == 0 && wan_proto == 0 && is_manual == 0);
}

static void
test_dhcp_callback_identity_rejects_invalid_selectors(void)
{
	int modem_unit_id, wan_proto, is_manual;
	assert(usb_modem_wan_callback_identity_resolve(
		"eth2", 0, 0, "", 2, -1, 10, 0, 4,
		1, 2, 3, 4, 5, 1,
		&modem_unit_id, &wan_proto, &is_manual) == EINVAL);
	assert(usb_modem_wan_callback_identity_resolve(
		"eth2", 0, 0, "", 0, -1, 10, 0, 4,
		1, 2, 3, 4, 5, 2,
		&modem_unit_id, &wan_proto, &is_manual) == EINVAL);
}


int
main(void)
{
	test_success_publishes_unit_key_and_value();
	test_nonzero_unit_formats_expected_key();
	test_write_failure_preserves_errno();
	test_write_failure_without_errno_fails_closed();
	test_unexpected_nonzero_result_fails_closed();
	test_invalid_arguments_do_not_write();
	test_key_format_rejects_truncation();
	test_key_format_rejects_invalid_arguments();
	test_missing_modem_dev_retains_zero_default();
	test_present_modem_dev_parses_zero_and_nonzero();
	test_parser_preserves_legacy_atoi_numeric_prefix_semantics();
	test_backend_read_errors_are_not_treated_as_absent_key();
	test_integer_overflow_is_reported();
	test_null_output_is_rejected();
	test_devnum_match_requires_exact_selected_identity();
	test_devnum_match_preserves_absent_key_default();
	test_devnum_match_propagates_backend_errors();
	test_devnum_match_rejects_null_output();
	test_ndis_stop_target_requires_the_snapshot_physical_identity();
	test_legacy_boolean_fails_closed_on_identity_read_error();
	test_interface_presence_distinguishes_absent_from_unknown();
	test_debug_flag_uses_checked_integer_parser();
	test_runtime_snapshot_reads_protocol_only_for_non_modem_wan();
	test_dhcp_callback_identity_uses_coherent_modem_ppp_snapshot();
	test_dhcp_callback_identity_matches_ndis_snapshot_interface();
	test_dhcp_callback_identity_uses_protocol_when_modem_interface_differs();
	test_dhcp_callback_identity_propagates_ifname_read_error();
	test_dhcp_callback_identity_propagates_protocol_read_error();
	test_dhcp_callback_identity_rejects_unknown_protocol();
	test_dhcp_callback_identity_skips_protocol_for_non_callback_callers();
	test_dhcp_callback_identity_rejects_invalid_selectors();
	puts("USB modem WAN checked identity read and tri-state interface presence policy regression: PASS");
	return 0;
}
