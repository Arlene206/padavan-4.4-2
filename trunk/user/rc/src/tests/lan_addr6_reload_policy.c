#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include <string.h>

#include "lan_addr6_reload_policy.h"
#include "lan6_host_address_text_policy.h"

static int clear_status, add_status, restore_status;
static int clear_attempts, add_attempts, restore_attempts, operation_order;
static const void *expected_context;

static void
reset_fake_operations(int clear_result, int add_result, const void *context)
{
	clear_status = clear_result;
	add_status = add_result;
	restore_status = 0;
	clear_attempts = 0;
	add_attempts = 0;
	restore_attempts = 0;
	operation_order = 0;
	expected_context = context;
}

static int
fake_clear_address(void)
{
	assert(operation_order == 0);
	operation_order = 1;
	clear_attempts++;
	return clear_status;
}

static int
fake_add_address(void *context)
{
	assert(operation_order == 1);
	assert(context == expected_context);
	operation_order = 2;
	add_attempts++;
	return add_status;
}


static int
fake_restore_address(void *context)
{
	assert(context == expected_context);
	assert(operation_order == 1 || operation_order == 2);
	operation_order = 3;
	restore_attempts++;
	return restore_status;
}


static void
test_static_mode_policy_preserves_service_type_overrides(void)
{
	int is_static = -1;

	assert(rc_lan_addr6_static_mode_status(
		1, 0, 0, EIO, NULL, &is_static) == 0);
	assert(is_static == 0);
	assert(rc_lan_addr6_static_mode_status(
		0, 1, 0, EIO, NULL, &is_static) == 0);
	assert(is_static == 0);
	assert(rc_lan_addr6_static_mode_status(
		0, 0, 1, EIO, NULL, &is_static) == 0);
	assert(is_static == 1);
}

static void
test_dynamic_static_mode_read_failure_is_not_a_default(void)
{
	int is_static = -1;

	assert(rc_lan_addr6_static_mode_status(
		0, 0, 0, EACCES, "0", &is_static) == EACCES);
	assert(is_static == 0);
}

static void
test_dynamic_static_mode_preserves_nvram_match_defaults(void)
{
	int is_static = -1;

	assert(rc_lan_addr6_static_mode_status(
		0, 0, 0, 0, NULL, &is_static) == EIO);
	assert(rc_lan_addr6_static_mode_status(
		0, 0, 0, 0, "", &is_static) == 0);
	assert(is_static == 0);
	assert(rc_lan_addr6_static_mode_status(
		0, 0, 0, 0, "1", &is_static) == 0);
	assert(is_static == 0);
	assert(rc_lan_addr6_static_mode_status(
		0, 0, 0, 0, "0", &is_static) == 0);
	assert(is_static == 1);
}


static void
test_legacy_integer_parser_preserves_nvram_get_int_defaults(void)
{
	int value = -99;

	assert(rc_lan_addr6_legacy_integer_status(0, NULL, &value) == 0);
	assert(value == 0);
	assert(rc_lan_addr6_legacy_integer_status(0, "", &value) == 0);
	assert(value == 0);
	assert(rc_lan_addr6_legacy_integer_status(0, "not-a-number", &value) == 0);
	assert(value == 0);
	assert(rc_lan_addr6_legacy_integer_status(0, "2trailing", &value) == 0);
	assert(value == 2);
	assert(rc_lan_addr6_legacy_integer_status(0, "-1", &value) == 0);
	assert(value == -1);
	assert(rc_lan_addr6_legacy_integer_status(
		0, "999999999999999999999", &value) == 0);
	assert(value == 0);
}

static void
test_legacy_integer_backend_failure_is_not_zero_default(void)
{
	int value = 73;

	assert(rc_lan_addr6_legacy_integer_status(EIO, "1", &value) == EIO);
	assert(value == 73);
}

static void
test_prefix_size_preserves_atoi_legacy_defaults(void)
{
	int prefix_size = -1;

	assert(rc_lan_addr6_legacy_prefix_size(0, NULL, &prefix_size) == 0);
	assert(prefix_size == 64);
	assert(rc_lan_addr6_legacy_prefix_size(0, "", &prefix_size) == 0);
	assert(prefix_size == 64);
	assert(rc_lan_addr6_legacy_prefix_size(0, "not-a-number", &prefix_size) == 0);
	assert(prefix_size == 64);
	assert(rc_lan_addr6_legacy_prefix_size(0, "52trailing", &prefix_size) == 0);
	assert(prefix_size == 52);
	assert(rc_lan_addr6_legacy_prefix_size(0, "48", &prefix_size) == 0);
	assert(prefix_size == 48);
	assert(rc_lan_addr6_legacy_prefix_size(0, "64", &prefix_size) == 0);
	assert(prefix_size == 64);
	assert(rc_lan_addr6_legacy_prefix_size(0, "47", &prefix_size) == 0);
	assert(prefix_size == 64);
	assert(rc_lan_addr6_legacy_prefix_size(0, "65", &prefix_size) == 0);
	assert(prefix_size == 64);
	assert(rc_lan_addr6_legacy_prefix_size(0, "999999999999999999999", &prefix_size) == 0);
	assert(prefix_size == 64);
}

static void
test_prefix_size_backend_error_is_not_a_legacy_default(void)
{
	int prefix_size = 60;

	assert(rc_lan_addr6_legacy_prefix_size(EIO, "48", &prefix_size) == EIO);
	assert(prefix_size == 60);
}

/* A failed static/dynamic selector must not fall back to 600 seconds. */
static void
test_lan_addr6_lifetime_requires_verified_static_mode(void)
{
	int lifetime = 777;

	assert(rc_lan_addr6_lifetime_status(EIO, 0, &lifetime) == EIO);
	assert(lifetime == 777);
	assert(rc_lan_addr6_lifetime_status(0, 0, &lifetime) == 0);
	assert(lifetime == 600);
	assert(rc_lan_addr6_lifetime_status(0, 1, &lifetime) == 0);
	assert(lifetime == 1800);
	assert(rc_lan_addr6_lifetime_status(0, -1, &lifetime) == EINVAL);
	assert(lifetime == 1800);
	assert(rc_lan_addr6_lifetime_status(0, 2, &lifetime) == EINVAL);
	assert(lifetime == 1800);
	assert(rc_lan_addr6_lifetime_status(0, 0, NULL) == EINVAL);
}


static void
test_radv_read_failure_is_not_enabled_by_default(void)
{
	int enabled = 1;

	assert(rc_lan_addr6_radv_enabled_status(EIO, "0", &enabled) == EIO);
	assert(enabled == 0);
}

static void
test_radv_missing_key_preserves_nvram_invmatch_default(void)
{
	int enabled = 0;

	assert(rc_lan_addr6_radv_enabled_status(0, "", &enabled) == 0);
	assert(enabled == 1);
}

static void
test_radv_literal_zero_disables_and_other_values_enable(void)
{
	int enabled = -1;

	assert(rc_lan_addr6_radv_enabled_status(0, "0", &enabled) == 0);
	assert(enabled == 0);
	assert(rc_lan_addr6_radv_enabled_status(0, "1", &enabled) == 0);
	assert(enabled == 1);
	assert(rc_lan_addr6_radv_enabled_status(0, "false", &enabled) == 0);
	assert(enabled == 1);
}

static void
test_radv_policy_rejects_missing_output_or_value(void)
{
	int enabled = 1;

	assert(rc_lan_addr6_radv_enabled_status(0, "0", NULL) == EINVAL);
	assert(rc_lan_addr6_radv_enabled_status(0, NULL, &enabled) == EIO);
	assert(enabled == 0);
}

static void
test_clear_failure_prevents_new_address_publication(void)
{
	const char address[] = "2001:db8::1/64";

	reset_fake_operations(EIO, 0, address);
	assert(rc_lan_addr6_reload_apply(1, fake_clear_address, fake_add_address,
					 (void *)address) == EIO);
	assert(clear_attempts == 1 && add_attempts == 0 && operation_order == 1);
}

static void
test_add_failure_is_returned_after_successful_clear(void)
{
	const char address[] = "2001:db8::2/64";

	reset_fake_operations(0, EADDRINUSE, address);
	assert(rc_lan_addr6_reload_apply(1, fake_clear_address, fake_add_address,
					 (void *)address) == EADDRINUSE);
	assert(clear_attempts == 1 && add_attempts == 1 && operation_order == 2);
}

static void
test_empty_configuration_only_clears_existing_address(void)
{
	reset_fake_operations(0, EIO, NULL);
	assert(rc_lan_addr6_reload_apply(0, fake_clear_address, NULL, NULL) == 0);
	assert(clear_attempts == 1 && add_attempts == 0 && operation_order == 1);
}

static void
test_clear_failure_is_reported_even_without_configured_address(void)
{
	reset_fake_operations(ENODEV, 0, NULL);
	assert(rc_lan_addr6_reload_apply(0, fake_clear_address, NULL, NULL) == ENODEV);
	assert(clear_attempts == 1 && add_attempts == 0);
}

static void
test_missing_callbacks_fail_closed(void)
{
	const char address[] = "2001:db8::3/64";

	reset_fake_operations(0, 0, address);
	assert(rc_lan_addr6_reload_apply(1, NULL, fake_add_address,
					 (void *)address) == EINVAL);
	assert(clear_attempts == 0 && add_attempts == 0);
	assert(rc_lan_addr6_reload_apply(1, fake_clear_address, NULL,
					 (void *)address) == EINVAL);
	assert(clear_attempts == 0 && add_attempts == 0);
}

static void
test_ipv6_prefix_format_is_bounded_and_non_overlapping(void)
{
	char output[46];
	char short_output[8];
	const char longest_literal[] = "ffff:ffff:ffff:ffff:ffff:ffff:ffff:ffff";

	assert(rc_lan_addr6_format_prefix("2001:db8::1", 64,
					  output, sizeof(output)) == 0);
	assert(strcmp(output, "2001:db8::1/64") == 0);
	assert(rc_lan_addr6_format_prefix(longest_literal, 128,
					  output, sizeof(output)) == 0);
	assert(strcmp(output,
		      "ffff:ffff:ffff:ffff:ffff:ffff:ffff:ffff/128") == 0);

	errno = 0;
	assert(rc_lan_addr6_format_prefix(longest_literal, 128,
					  short_output, sizeof(short_output)) == -1);
	assert(errno == ENAMETOOLONG && short_output[0] == '\0');
	assert(rc_lan_addr6_format_prefix("2001:db8::1", -1,
					  output, sizeof(output)) == -1);
	assert(errno == EINVAL && output[0] == '\0');
	assert(rc_lan_addr6_format_prefix("2001:db8::1", 129,
					  output, sizeof(output)) == -1);
	assert(rc_lan_addr6_format_prefix(NULL, 64,
					  output, sizeof(output)) == -1);
	assert(rc_lan_addr6_format_prefix("2001:db8::1", 64,
					  output, 0) == -1);
}


static void
test_reset_rejects_invalid_ipv6_text_instead_of_publishing_empty(void)
{
	assert(rc_lan_addr6_reset_conversion_status(-1, 0, 0) == EINVAL);
}

static void
test_reset_parse_error_is_not_overwritten_by_stale_errno(void)
{
	assert(rc_lan_addr6_reset_conversion_status(-1, 0, ENOMEM) == EINVAL);
}

static void
test_reset_ntop_error_preserves_errno(void)
{
	assert(rc_lan_addr6_reset_conversion_status(64, 0, ENOSPC) == ENOSPC);
}

static void
test_reset_ntop_error_without_errno_uses_eio(void)
{
	assert(rc_lan_addr6_reset_conversion_status(64, 0, 0) == EIO);
}

static void
test_reset_accepts_valid_ipv6_prefix_zero(void)
{
	assert(rc_lan_addr6_reset_conversion_status(0, 1, EIO) == 0);
}

static void
test_nvram_write_status_propagates_backend_errors(void)
{
	assert(rc_lan_addr6_nvram_write_status(0, EACCES) == 0);
	assert(rc_lan_addr6_nvram_write_status(-1, ENOSPC) == ENOSPC);
	assert(rc_lan_addr6_nvram_write_status(-1, 0) == EIO);
	assert(rc_lan_addr6_nvram_write_status(1, 0) == EIO);
}

static void
test_nvram_read_failure_preserves_live_address_without_clear_or_add(void)
{
	const char address[] = "2001:db8::9/64";

	reset_fake_operations(0, 0, address);
	assert(rc_lan_addr6_reload_from_snapshot(
		EIO, address, fake_clear_address, fake_add_address) == EIO);
	assert(clear_attempts == 0 && add_attempts == 0 && operation_order == 0);
}


static void
test_empty_successful_snapshot_still_clears_stale_address(void)
{
	reset_fake_operations(0, 0, NULL);
	assert(rc_lan_addr6_reload_from_snapshot(
		0, "", fake_clear_address, NULL) == 0);
	assert(clear_attempts == 1 && add_attempts == 0 && operation_order == 1);
}


static void
test_successful_snapshot_replaces_address_after_clear(void)
{
	const char address[] = "2001:db8::10/64";

	reset_fake_operations(0, 0, address);
	assert(rc_lan_addr6_reload_from_snapshot(
		0, address, fake_clear_address, fake_add_address) == 0);
	assert(clear_attempts == 1 && add_attempts == 1 && operation_order == 2);
}


static void
test_snapshot_policy_rejects_missing_address_without_mutation(void)
{
	reset_fake_operations(0, 0, NULL);
	assert(rc_lan_addr6_reload_from_snapshot(
		0, NULL, fake_clear_address, NULL) == EINVAL);
	assert(clear_attempts == 0 && add_attempts == 0);
}



static void
test_reload_recovery_restores_address_after_clear_failure(void)
{
	const char address[] = "2001:db8::41/64";
	int recovery_status = -1;

	reset_fake_operations(EIO, 0, address);
	assert(rc_lan_addr6_reload_apply_with_recovery(
		1, fake_clear_address, fake_add_address, fake_restore_address,
		(void *)address, &recovery_status) == EIO);
	assert(clear_attempts == 1 && add_attempts == 0);
	assert(restore_attempts == 1 && operation_order == 3);
	assert(recovery_status == 0);
}

static void
test_reload_recovery_restores_address_after_add_failure(void)
{
	const char address[] = "2001:db8::42/64";
	int recovery_status = -1;

	reset_fake_operations(0, EADDRINUSE, address);
	assert(rc_lan_addr6_reload_apply_with_recovery(
		1, fake_clear_address, fake_add_address, fake_restore_address,
		(void *)address, &recovery_status) == EADDRINUSE);
	assert(clear_attempts == 1 && add_attempts == 1);
	assert(restore_attempts == 1 && operation_order == 3);
	assert(recovery_status == 0);
}

static void
test_reload_recovery_error_does_not_replace_primary_error(void)
{
	const char address[] = "2001:db8::43/64";
	int recovery_status = 0;

	reset_fake_operations(0, ENOSPC, address);
	restore_status = EIO;
	assert(rc_lan_addr6_reload_apply_with_recovery(
		1, fake_clear_address, fake_add_address, fake_restore_address,
		(void *)address, &recovery_status) == ENOSPC);
	assert(clear_attempts == 1 && add_attempts == 1);
	assert(restore_attempts == 1 && operation_order == 3);
	assert(recovery_status == EIO);
}

static void
test_reload_empty_snapshot_never_attempts_address_recovery(void)
{
	int recovery_status = -1;

	reset_fake_operations(EBUSY, 0, NULL);
	assert(rc_lan_addr6_reload_apply_with_recovery(
		0, fake_clear_address, NULL, NULL, NULL,
		&recovery_status) == EBUSY);
	assert(clear_attempts == 1 && add_attempts == 0);
	assert(restore_attempts == 0 && operation_order == 1);
	assert(recovery_status == 0);
}

static void
test_reload_recovery_requires_restore_callback_before_mutation(void)
{
	const char address[] = "2001:db8::44/64";
	int recovery_status = -1;

	reset_fake_operations(0, 0, address);
	assert(rc_lan_addr6_reload_apply_with_recovery(
		1, fake_clear_address, fake_add_address, NULL,
		(void *)address, &recovery_status) == EINVAL);
	assert(clear_attempts == 0 && add_attempts == 0);
	assert(restore_attempts == 0 && operation_order == 0);
	assert(recovery_status == 0);
}

static void
test_reload_snapshot_read_error_skips_clear_and_recovery(void)
{
	const char address[] = "2001:db8::45/64";
	int recovery_status = -1;

	reset_fake_operations(0, 0, address);
	assert(rc_lan_addr6_reload_from_snapshot_with_recovery(
		EIO, address, fake_clear_address, fake_add_address,
		fake_restore_address, &recovery_status) == EIO);
	assert(clear_attempts == 0 && add_attempts == 0);
	assert(restore_attempts == 0 && operation_order == 0);
	assert(recovery_status == 0);
}

static void
test_invalid_stored_address_snapshot_skips_clear_and_recovery(void)
{
	const char *invalid_addresses[] = {
		"not-an-ipv6-address",
		"2001:db8::1/129",
		"2001:db8::1\\n192.0.2.9 bad.example"
	};
	size_t i;

	for (i = 0; i < sizeof(invalid_addresses) / sizeof(invalid_addresses[0]); ++i) {
		int status = lan6_host_address_text_status(invalid_addresses[i]);
		int recovery_status = -1;

		assert(status != 0);
		reset_fake_operations(0, 0, invalid_addresses[i]);
		assert(rc_lan_addr6_reload_from_snapshot_with_recovery(
			       status, invalid_addresses[i], fake_clear_address,
			       fake_add_address, fake_restore_address,
			       &recovery_status) == status);
		assert(clear_attempts == 0 && add_attempts == 0);
		assert(restore_attempts == 0 && operation_order == 0);
		assert(recovery_status == 0);
	}
}

static void
test_reload_recovery_success_keeps_normal_clear_add_order(void)
{
	const char address[] = "2001:db8::46/64";
	int recovery_status = -1;

	reset_fake_operations(0, 0, address);
	assert(rc_lan_addr6_reload_apply_with_recovery(
		1, fake_clear_address, fake_add_address, fake_restore_address,
		(void *)address, &recovery_status) == 0);
	assert(clear_attempts == 1 && add_attempts == 1);
	assert(restore_attempts == 0 && operation_order == 2);
	assert(recovery_status == 0);
}

int
main(void)
{


	test_radv_read_failure_is_not_enabled_by_default();
	test_radv_missing_key_preserves_nvram_invmatch_default();
	test_radv_literal_zero_disables_and_other_values_enable();
	test_radv_policy_rejects_missing_output_or_value();
	test_static_mode_policy_preserves_service_type_overrides();
	test_dynamic_static_mode_read_failure_is_not_a_default();
	test_dynamic_static_mode_preserves_nvram_match_defaults();

	test_legacy_integer_parser_preserves_nvram_get_int_defaults();
	test_legacy_integer_backend_failure_is_not_zero_default();
	test_prefix_size_preserves_atoi_legacy_defaults();
	test_prefix_size_backend_error_is_not_a_legacy_default();
	test_lan_addr6_lifetime_requires_verified_static_mode();
	test_ipv6_prefix_format_is_bounded_and_non_overlapping();
	test_nvram_read_failure_preserves_live_address_without_clear_or_add();
	test_empty_successful_snapshot_still_clears_stale_address();
	test_successful_snapshot_replaces_address_after_clear();
	test_snapshot_policy_rejects_missing_address_without_mutation();
	test_clear_failure_prevents_new_address_publication();
	test_reload_recovery_restores_address_after_clear_failure();
	test_reload_recovery_restores_address_after_add_failure();
	test_reload_recovery_error_does_not_replace_primary_error();
	test_reload_empty_snapshot_never_attempts_address_recovery();
	test_reload_recovery_requires_restore_callback_before_mutation();
	test_reload_snapshot_read_error_skips_clear_and_recovery();
	test_invalid_stored_address_snapshot_skips_clear_and_recovery();
	test_reload_recovery_success_keeps_normal_clear_add_order();
	test_add_failure_is_returned_after_successful_clear();
	test_empty_configuration_only_clears_existing_address();
	test_clear_failure_is_reported_even_without_configured_address();
	test_missing_callbacks_fail_closed();
	test_reset_rejects_invalid_ipv6_text_instead_of_publishing_empty();
	test_reset_parse_error_is_not_overwritten_by_stale_errno();
	test_reset_ntop_error_preserves_errno();
	test_reset_ntop_error_without_errno_uses_eio();
	test_reset_accepts_valid_ipv6_prefix_zero();
	test_nvram_write_status_propagates_backend_errors();
	puts("LAN IPv6 address reload and NVRAM publication status regression: PASS");
	return 0;
}
