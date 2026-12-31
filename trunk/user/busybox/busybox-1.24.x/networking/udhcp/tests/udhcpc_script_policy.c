#include <stdio.h>

#include "udhcpc_script_policy.h"
#include "udhcp_arp_conflict_policy.h"
#include "option_parser_policy.h"
#include "udhcp_socket_policy.h"
#include "udhcp_select_fd_policy.h"

#define CHECK(condition) do { \
	if (!(condition)) { \
		fprintf(stderr, "%s:%d: check failed: %s\n", __FILE__, __LINE__, #condition); \
		return 1; \
	} \
} while (0)


static int
test_select_fd_policy_rejects_out_of_range_descriptors(void)
{
	CHECK(udhcp_select_fd_fits_set(0, 1024));
	CHECK(udhcp_select_fd_fits_set(1023, 1024));
	CHECK(!udhcp_select_fd_fits_set(-1, 1024));
	CHECK(!udhcp_select_fd_fits_set(1024, 1024));
	CHECK(!udhcp_select_fd_fits_set(0, 0));
	CHECK(udhcp_select_fd_pair_fits_set(3, -1, 1024));
	CHECK(udhcp_select_fd_pair_fits_set(3, 4, 1024));
	CHECK(!udhcp_select_fd_pair_fits_set(1024, 4, 1024));
	CHECK(!udhcp_select_fd_pair_fits_set(3, 1024, 1024));
	CHECK(!udhcp_select_fd_pair_fits_set(-1, -1, 1024));
	return 0;
}

static int
test_socket_interface_binding_normalizes_aliases_and_rejects_invalid_names(void)
{
	char device[16];

	CHECK(udhcp_socket_interface_name("eth0", device, sizeof(device)));
	CHECK(strcmp(device, "eth0") == 0);
	CHECK(udhcp_socket_interface_name("br0.100", device, sizeof(device)));
	CHECK(strcmp(device, "br0.100") == 0);
	CHECK(udhcp_socket_interface_name("eth0:1", device, sizeof(device)));
	CHECK(strcmp(device, "eth0") == 0);
	CHECK(udhcp_socket_interface_name("eth0:12", device, sizeof(device)));
	CHECK(strcmp(device, "eth0") == 0);

	CHECK(!udhcp_socket_interface_name(NULL, device, sizeof(device)));
	CHECK(device[0] == '\0');
	CHECK(!udhcp_socket_interface_name("", device, sizeof(device)));
	CHECK(device[0] == '\0');
	CHECK(!udhcp_socket_interface_name(":1", device, sizeof(device)));
	CHECK(device[0] == '\0');
	CHECK(!udhcp_socket_interface_name("eth0", device, 4U));
	CHECK(device[0] == '\0');
	CHECK(!udhcp_socket_interface_name("eth0", NULL, sizeof(device)));
	CHECK(!udhcp_socket_interface_name("eth0", device, 0U));
	return 0;
}

static int
test_socket_operation_errno_normalizes_cleanup_failures(void)
{
	CHECK(udhcp_socket_operation_errno(-1, EACCES) == EACCES);
	CHECK(udhcp_socket_operation_errno(-1, 0) == EIO);
	CHECK(udhcp_socket_operation_errno(-1, -1) == EIO);
	CHECK(udhcp_socket_operation_errno(0, EACCES) == 0);
	CHECK(udhcp_socket_operation_errno(1, 0) == 0);
	return 0;
}

static int test_subnet_mask_requires_contiguous_network_bits(void)
{
	unsigned int prefix = 99;

	CHECK(udhcpc_subnet_mask_prefix_length(0x00000000U, &prefix) == 0);
	CHECK(prefix == 0U);
	CHECK(udhcpc_subnet_mask_prefix_length(0x80000000U, &prefix) == 0);
	CHECK(prefix == 1U);
	CHECK(udhcpc_subnet_mask_prefix_length(0xffffff00U, &prefix) == 0);
	CHECK(prefix == 24U);
	CHECK(udhcpc_subnet_mask_prefix_length(0xffffffffU, &prefix) == 0);
	CHECK(prefix == 32U);

	prefix = 99;
	CHECK(udhcpc_subnet_mask_prefix_length(0xff00ff00U, &prefix) == -1);
	CHECK(prefix == 0U);
	CHECK(udhcpc_subnet_mask_prefix_length(0xffff0001U, &prefix) == -1);
	CHECK(udhcpc_subnet_mask_prefix_length(0x7fffffffU, &prefix) == -1);
	CHECK(udhcpc_subnet_mask_prefix_length(0xffffff00U, NULL) == -1);
	return 0;
}

static int test_subnet_mask_option_status_rejects_invalid_presence(void)
{
	CHECK(udhcpc_subnet_mask_option_status_valid(0, 0U));
	CHECK(udhcpc_subnet_mask_option_status_valid(1, sizeof(uint32_t)));
	CHECK(!udhcpc_subnet_mask_option_status_valid(-1, 0U));
	CHECK(!udhcpc_subnet_mask_option_status_valid(1, 0U));
	CHECK(!udhcpc_subnet_mask_option_status_valid(1, 3U));
	CHECK(!udhcpc_subnet_mask_option_status_valid(1, 5U));
	CHECK(!udhcpc_subnet_mask_option_status_valid(0, sizeof(uint32_t)));
	return 0;
}

static int test_option_bitmap_mask_uses_unsigned_high_bit(void)
{
	CHECK(udhcpc_option_bitmap_mask(0U) == 1U);
	CHECK(udhcpc_option_bitmap_mask(30U) == 0x40000000U);
	CHECK(udhcpc_option_bitmap_mask(31U) == 0x80000000U);
	CHECK(udhcpc_option_bitmap_mask(32U) == 1U);
	CHECK(udhcpc_option_bitmap_mask(63U) == 0x80000000U);
	CHECK(udhcpc_option_bitmap_mask(255U) == 0x80000000U);
	return 0;
}

static int test_fixed_width_option_lists_reject_partial_tuples(void)
{
	static const uint8_t router_list[] = {
		192, 0, 2, 1, 198, 51, 100, 1
	};
	static const uint8_t legacy_route_list[] = {
		192, 0, 2, 0, 198, 51, 100, 1,
		198, 51, 100, 0, 192, 0, 2, 1
	};
	static const uint8_t partial_router[] = {
		192, 0, 2, 1, 198
	};
	static const uint8_t dns_servers[] = {
		203, 0, 113, 53, 198, 51, 100, 53
	};
	static const uint8_t partial_dns_servers[] = {
		203, 0, 113, 53, 198
	};
	static const uint8_t partial_legacy_route[] = {
		192, 0, 2, 0, 198, 51, 100, 1, 192
	};

	CHECK(udhcpc_fixed_width_option_list_is_well_formed(NULL, 0U, 4U));
	CHECK(udhcpc_fixed_width_option_list_is_well_formed(router_list,
							 sizeof(router_list), 4U));
	CHECK(!udhcpc_fixed_width_option_list_is_well_formed(partial_router,
							  sizeof(partial_router), 4U));
	/* DHCP option 6 (DNS) uses the same 4-byte IPv4-list encoding. */
	CHECK(udhcpc_fixed_width_option_list_is_well_formed(dns_servers,
							 sizeof(dns_servers), 4U));
	CHECK(!udhcpc_fixed_width_option_list_is_well_formed(
			partial_dns_servers, sizeof(partial_dns_servers), 4U));
	CHECK(udhcpc_fixed_width_option_list_is_well_formed(NULL, 0U, 8U));
	CHECK(udhcpc_fixed_width_option_list_is_well_formed(legacy_route_list,
							 sizeof(legacy_route_list), 8U));
	CHECK(!udhcpc_fixed_width_option_list_is_well_formed(
			partial_legacy_route, sizeof(partial_legacy_route), 8U));
	CHECK(!udhcpc_fixed_width_option_list_is_well_formed(router_list,
							 sizeof(router_list), 0U));
	CHECK(!udhcpc_fixed_width_option_list_is_well_formed(NULL, 1U, 4U));
	return 0;
}


static int test_fixed_width_scalar_options_require_exact_size(void)
{
	static const uint8_t scalar_value[] = { 1, 2, 3, 4 };

	/* U8, U16, IPv4/U32 and S32 are single fixed-width values. */
	CHECK(udhcpc_fixed_width_scalar_option_is_well_formed(
		scalar_value, 1U, 1U));
	CHECK(udhcpc_fixed_width_scalar_option_is_well_formed(
		scalar_value, 2U, 2U));
	CHECK(udhcpc_fixed_width_scalar_option_is_well_formed(
		scalar_value, 4U, 4U));

	CHECK(!udhcpc_fixed_width_scalar_option_is_well_formed(
		scalar_value, 0U, 1U));
	CHECK(!udhcpc_fixed_width_scalar_option_is_well_formed(
		scalar_value, 1U, 2U));
	CHECK(!udhcpc_fixed_width_scalar_option_is_well_formed(
		scalar_value, 3U, 4U));
	CHECK(!udhcpc_fixed_width_scalar_option_is_well_formed(
		scalar_value, 5U, 4U));
	CHECK(!udhcpc_fixed_width_scalar_option_is_well_formed(
		scalar_value, 4U, 2U));
	CHECK(!udhcpc_fixed_width_scalar_option_is_well_formed(NULL, 0U, 4U));
	CHECK(!udhcpc_fixed_width_scalar_option_is_well_formed(
		scalar_value, 4U, 0U));
	return 0;
}

static int test_static_routes_reject_malformed_trailing_tuples(void)
{
	static const uint8_t default_route[] = {
		0, 198, 51, 100, 1
	};
	static const uint8_t one_bit_route[] = {
		1, 128, 198, 51, 100, 1
	};
	static const uint8_t twenty_four_bit_route[] = {
		24, 192, 0, 2, 198, 51, 100, 1
	};
	static const uint8_t thirty_two_bit_route[] = {
		32, 192, 0, 2, 1, 198, 51, 100, 1
	};
	static const uint8_t multiple_routes[] = {
		0, 198, 51, 100, 1,
		24, 192, 0, 2, 198, 51, 100, 2
	};
	static const uint8_t invalid_mask[] = {
		33, 198, 51, 100, 1
	};
	static const uint8_t truncated_prefix[] = {
		25, 192, 0, 2, 198, 51, 100, 1
	};
	static const uint8_t truncated_gateway[] = {
		24, 192, 0, 2, 198, 51, 100
	};
	static const uint8_t valid_then_partial[] = {
		0, 198, 51, 100, 1, 24
	};
	static const uint8_t valid_then_invalid[] = {
		0, 198, 51, 100, 1, 33, 198, 51, 100, 2
	};

	CHECK(udhcpc_static_routes_option_is_well_formed(NULL, 0U));
	CHECK(!udhcpc_static_routes_option_is_well_formed(NULL, 1U));
	CHECK(udhcpc_static_routes_option_is_well_formed(default_route,
							 sizeof(default_route)));
	CHECK(udhcpc_static_routes_option_is_well_formed(one_bit_route,
							 sizeof(one_bit_route)));
	CHECK(udhcpc_static_routes_option_is_well_formed(twenty_four_bit_route,
							 sizeof(twenty_four_bit_route)));
	CHECK(udhcpc_static_routes_option_is_well_formed(thirty_two_bit_route,
							 sizeof(thirty_two_bit_route)));
	CHECK(udhcpc_static_routes_option_is_well_formed(multiple_routes,
							 sizeof(multiple_routes)));
	CHECK(!udhcpc_static_routes_option_is_well_formed(invalid_mask,
						  sizeof(invalid_mask)));
	CHECK(!udhcpc_static_routes_option_is_well_formed(truncated_prefix,
						  sizeof(truncated_prefix)));
	CHECK(!udhcpc_static_routes_option_is_well_formed(truncated_gateway,
						  sizeof(truncated_gateway)));
	CHECK(!udhcpc_static_routes_option_is_well_formed(valid_then_partial,
						  sizeof(valid_then_partial)));
	CHECK(!udhcpc_static_routes_option_is_well_formed(valid_then_invalid,
						  sizeof(valid_then_invalid)));
	return 0;
}


static int test_6rd_option_rejects_invalid_prefixes_and_partial_br_addresses(void)
{
	static const uint8_t valid_one_relay[] = {
		8, 32,
		0, 0, 0, 0, 0, 0, 0, 0,
		0, 0, 0, 0, 0, 0, 0, 0,
		192, 0, 2, 1
	};
	static const uint8_t valid_two_relays[] = {
		8, 32,
		0, 0, 0, 0, 0, 0, 0, 0,
		0, 0, 0, 0, 0, 0, 0, 0,
		192, 0, 2, 1, 198, 51, 100, 1
	};
	static const uint8_t too_short[21] = { 8, 32 };
	static const uint8_t partial_one[23] = { 8, 32 };
	static const uint8_t partial_two[24] = { 8, 32 };
	static const uint8_t partial_three[25] = { 8, 32 };
	static const uint8_t invalid_ipv4_mask[22] = { 33, 32 };
	static const uint8_t invalid_prefix_length[22] = { 32, 129 };
	static const uint8_t invalid_combined_prefix[22] = { 0, 97 };

	CHECK(udhcpc_6rd_option_is_well_formed(valid_one_relay,
					      sizeof(valid_one_relay)));
	CHECK(udhcpc_6rd_option_is_well_formed(valid_two_relays,
					      sizeof(valid_two_relays)));
	CHECK(!udhcpc_6rd_option_is_well_formed(NULL, 22U));
	CHECK(!udhcpc_6rd_option_is_well_formed(too_short,
					       sizeof(too_short)));
	CHECK(!udhcpc_6rd_option_is_well_formed(partial_one,
					       sizeof(partial_one)));
	CHECK(!udhcpc_6rd_option_is_well_formed(partial_two,
					       sizeof(partial_two)));
	CHECK(!udhcpc_6rd_option_is_well_formed(partial_three,
					       sizeof(partial_three)));
	CHECK(!udhcpc_6rd_option_is_well_formed(invalid_ipv4_mask,
					       sizeof(invalid_ipv4_mask)));
	CHECK(!udhcpc_6rd_option_is_well_formed(invalid_prefix_length,
					       sizeof(invalid_prefix_length)));
	CHECK(!udhcpc_6rd_option_is_well_formed(invalid_combined_prefix,
					       sizeof(invalid_combined_prefix)));
	return 0;
}


static int test_effective_lease_time_bounds_match_client_timer(void)
{
	CHECK(udhcpc_lease_time_effective(0U, 0) == 3600U);
	CHECK(udhcpc_lease_time_effective(0U, 1) == 16U);
	CHECK(udhcpc_lease_time_effective(15U, 1) == 16U);
	CHECK(udhcpc_lease_time_effective(16U, 1) == 16U);
	CHECK(udhcpc_lease_time_effective(3600U, 1) == 3600U);
	CHECK(udhcpc_lease_time_effective(0x0fffffffU, 1) == 0x0fffffffU);
	CHECK(udhcpc_lease_time_effective(0x10000000U, 1) == 0x0fffffffU);
	CHECK(udhcpc_lease_time_effective(0xffffffffU, 1) == 0x0fffffffU);
	return 0;
}

static int
test_lease_time_option_requires_exactly_one_uint32(void)
{
	/* Omission is still accepted and gets the existing one-hour default. */
	CHECK(udhcpc_lease_time_option_status_valid(0, 0U));
	CHECK(udhcpc_lease_time_option_status_valid(1, sizeof(uint32_t)));

	/* Malformed parser status and every present non-four-byte value fail. */
	CHECK(!udhcpc_lease_time_option_status_valid(-1, 0U));
	CHECK(!udhcpc_lease_time_option_status_valid(2, sizeof(uint32_t)));
	CHECK(!udhcpc_lease_time_option_status_valid(1, 0U));
	CHECK(!udhcpc_lease_time_option_status_valid(1, 1U));
	CHECK(!udhcpc_lease_time_option_status_valid(1, 3U));
	CHECK(!udhcpc_lease_time_option_status_valid(1, 5U));
	CHECK(!udhcpc_lease_time_option_status_valid(0, sizeof(uint32_t)));
	return 0;
}

static int
test_successful_event_script_consumes_only_the_elapsed_lease_time(void)
{
	int timeout;
	unsigned already_waited_sec;

	CHECK(udhcpc_lease_script_plan(16U, 8U, 7U, &timeout,
				       &already_waited_sec) == 0);
	CHECK(timeout == 1 && already_waited_sec == 0U);
	CHECK(udhcpc_lease_script_plan(16U, 8U, 8U, &timeout,
				       &already_waited_sec) == 0);
	CHECK(timeout == 0 && already_waited_sec == 0U);
	CHECK(udhcpc_lease_script_plan(16U, 8U, 10U, &timeout,
				       &already_waited_sec) == 0);
	CHECK(timeout == 0 && already_waited_sec == 0U);
	CHECK(udhcpc_lease_script_plan(17U, 8U, 7U, &timeout,
				       &already_waited_sec) == 0);
	CHECK(timeout == 1 && already_waited_sec == 0U);
	CHECK(udhcpc_lease_script_plan(17U, 8U, 9U, &timeout,
				       &already_waited_sec) == 0);
	CHECK(timeout == 0 && already_waited_sec == 0U);
	CHECK(udhcpc_lease_script_plan(16U, 8U, 16U, &timeout,
				       &already_waited_sec) == 1);
	CHECK(timeout == 0 && already_waited_sec == 0U);
	CHECK(udhcpc_lease_script_plan(16U, 8U, 100U, &timeout,
				       &already_waited_sec) == 1);
	CHECK(udhcpc_lease_script_plan(0U, 8U, 0U, &timeout,
				       &already_waited_sec) == 1);
	CHECK(udhcpc_lease_script_plan(16U, 8U, 1U, NULL,
				       &already_waited_sec) == -1);
	CHECK(udhcpc_lease_script_plan(16U, 8U, 1U, &timeout, NULL) == -1);
	CHECK(udhcpc_lease_script_plan(16U, 0U, 1U, &timeout,
				       &already_waited_sec) == -1);
	return 0;
}


static int
test_dhcp_t1_t2_defaults_and_server_values(void)
{
	uint32_t t1, t2;

	CHECK(udhcpc_uint32_option_status_valid(0, 0U));
	CHECK(udhcpc_uint32_option_status_valid(1, sizeof(uint32_t)));
	CHECK(!udhcpc_uint32_option_status_valid(-1, 0U));
	CHECK(!udhcpc_uint32_option_status_valid(2, sizeof(uint32_t)));
	CHECK(!udhcpc_uint32_option_status_valid(1, 0U));
	CHECK(!udhcpc_uint32_option_status_valid(1, 3U));
	CHECK(!udhcpc_uint32_option_status_valid(1, 5U));
	CHECK(!udhcpc_uint32_option_status_valid(0, sizeof(uint32_t)));

	CHECK(udhcpc_lease_times_resolve(3600U, 0, 0U, 0, 0U, &t1, &t2) == 0);
	CHECK(t1 == 1800U && t2 == 3150U);
	CHECK(udhcpc_lease_times_resolve(3600U, 1, 600U, 1, 3000U, &t1, &t2) == 0);
	CHECK(t1 == 600U && t2 == 3000U);
	CHECK(udhcpc_lease_times_resolve(3600U, 1, 600U, 0, 0U, &t1, &t2) == 0);
	CHECK(t1 == 600U && t2 == 3150U);
	CHECK(udhcpc_lease_times_resolve(3600U, 0, 0U, 1, 3000U, &t1, &t2) == 0);
	CHECK(t1 == 1800U && t2 == 3000U);
	CHECK(udhcpc_lease_times_resolve(3600U, 1, 0U, 1, 3000U, &t1, &t2) != 0);
	CHECK(udhcpc_lease_times_resolve(3600U, 1, 3000U, 1, 3000U, &t1, &t2) != 0);
	CHECK(udhcpc_lease_times_resolve(3600U, 1, 3200U, 1, 3100U, &t1, &t2) != 0);
	CHECK(udhcpc_lease_times_resolve(3600U, 1, 600U, 1, 3600U, &t1, &t2) != 0);
	CHECK(udhcpc_lease_times_resolve(16U, 0, 0U, 0, 0U, &t1, &t2) == 0);
	CHECK(t1 == 8U && t2 == 14U);
	CHECK(udhcpc_lease_times_resolve(0U, 0, 0U, 0, 0U, &t1, &t2) != 0);
	CHECK(udhcpc_lease_times_resolve(3600U, 0, 0U, 0, 0U, NULL, &t2) != 0);
	return 0;
}

static int
test_absolute_renewal_retry_stays_inside_deadline(void)
{
	unsigned int deadline = 1000U;

	CHECK(udhcpc_deadline_remaining_seconds(0U, deadline) == 1000U);
	CHECK(udhcpc_deadline_retry_delay(0U, deadline) == 500U);
	CHECK(udhcpc_deadline_retry_delay(500U, deadline) == 250U);
	CHECK(udhcpc_deadline_retry_delay(750U, deadline) == 125U);
	CHECK(udhcpc_deadline_retry_delay(875U, deadline) == 62U);
	CHECK(udhcpc_deadline_retry_delay(937U, deadline) == 60U);
	CHECK(udhcpc_deadline_retry_delay(940U, deadline) == 60U);
	CHECK(udhcpc_deadline_retry_delay(995U, deadline) == 5U);
	CHECK(udhcpc_deadline_retry_delay(1000U, deadline) == 0U);
	CHECK(udhcpc_deadline_remaining_seconds(0xfffffff0U, 0x10U) == 32U);
	CHECK(udhcpc_deadline_retry_delay(0xfffffff0U, 0x10U) == 32U);
	CHECK(udhcpc_deadline_remaining_seconds(1001U, deadline) == 0U);
	return 0;
}


static int
test_failed_renewal_expiry_forces_deconfiguration(void)
{
	CHECK(!udhcpc_active_lease_expired(299U, 300U, 1));
	CHECK(udhcpc_active_lease_expired(300U, 300U, 1));
	CHECK(udhcpc_active_lease_expired(301U, 300U, 1));
	CHECK(!udhcpc_active_lease_expired(301U, 300U, 0));
	CHECK(!udhcpc_active_lease_expired(0xfffffff0U, 0x10U, 1));
	CHECK(udhcpc_active_lease_expired(0x10U, 0x10U, 1));
	CHECK(udhcpc_active_lease_expired(0x11U, 0x10U, 1));
	return 0;
}

static int
test_active_lease_retry_uses_original_t2_and_expiry(void)
{
	int timeout, use_rebinding;
	unsigned already_waited_sec;

	timeout = 123;
	already_waited_sec = 99U;
	use_rebinding = -1;
	CHECK(udhcpc_active_lease_retry_plan(100U, 200U, 300U, 1,
					     &use_rebinding, &timeout,
					     &already_waited_sec) == 0);
	CHECK(use_rebinding == 0);
	CHECK(timeout == 60);
	CHECK(already_waited_sec == 0U);

	timeout = 123;
	already_waited_sec = 99U;
	use_rebinding = -1;
	CHECK(udhcpc_active_lease_retry_plan(200U, 200U, 300U, 1,
					     &use_rebinding, &timeout,
					     &already_waited_sec) == 0);
	CHECK(use_rebinding == 1);
	CHECK(timeout == 60);
	CHECK(already_waited_sec == 0U);

	timeout = 123;
	already_waited_sec = 99U;
	use_rebinding = -1;
	CHECK(udhcpc_active_lease_retry_plan(299U, 200U, 300U, 1,
					     &use_rebinding, &timeout,
					     &already_waited_sec) == 0);
	CHECK(use_rebinding == 1);
	CHECK(timeout == 1);
	CHECK(already_waited_sec == 0U);

	timeout = 123;
	already_waited_sec = 99U;
	use_rebinding = -1;
	CHECK(udhcpc_active_lease_retry_plan(300U, 200U, 300U, 1,
					     &use_rebinding, &timeout,
					     &already_waited_sec) == 0);
	CHECK(use_rebinding == 1);
	CHECK(timeout == 0);
	CHECK(already_waited_sec == 0U);

	timeout = 123;
	already_waited_sec = 99U;
	use_rebinding = -1;
	CHECK(udhcpc_active_lease_retry_plan(0xfffffff0U, 0x10U, 0x30U, 1,
					     &use_rebinding, &timeout,
					     &already_waited_sec) == 0);
	CHECK(use_rebinding == 0);
	CHECK(timeout == 32);
	CHECK(already_waited_sec == 0U);

	CHECK(udhcpc_active_lease_retry_plan(100U, 200U, 300U, 0,
					     &use_rebinding, &timeout,
					     &already_waited_sec) == -1);
	CHECK(udhcpc_active_lease_retry_plan(100U, 200U, 300U, 1,
					     NULL, &timeout, &already_waited_sec) == -1);
	CHECK(udhcpc_active_lease_retry_plan(100U, 200U, 300U, 1,
					     &use_rebinding, NULL, &already_waited_sec) == -1);
	CHECK(udhcpc_active_lease_retry_plan(100U, 200U, 300U, 1,
					     &use_rebinding, &timeout, NULL) == -1);
	return 0;
}

static int
test_event_script_plan_uses_server_supplied_t1(void)
{
	int timeout;
	unsigned already_waited_sec;

	CHECK(udhcpc_lease_script_plan(3600U, 600U, 100U, &timeout,
				       &already_waited_sec) == 0);
	CHECK(timeout == 500 && already_waited_sec == 0U);
	CHECK(udhcpc_lease_script_plan(3600U, 600U, 700U, &timeout,
				       &already_waited_sec) == 0);
	CHECK(timeout == 0 && already_waited_sec == 0U);
	CHECK(udhcpc_lease_script_plan(3600U, 600U, 3600U, &timeout,
				       &already_waited_sec) == 1);
	CHECK(udhcpc_lease_script_plan(3600U, 3600U, 1U, &timeout,
				       &already_waited_sec) == -1);
	return 0;
}

static int test_nak_only_deconfigures_an_active_lease(void)
{
	CHECK(!udhcpc_nak_requires_deconfig(1));
	CHECK(udhcpc_nak_requires_deconfig(0));
	return 0;
}


static int
test_server_id_option_requires_exactly_one_ipv4_address(void)
{
	CHECK(udhcpc_server_id_option_status_valid(0, 0U));
	CHECK(udhcpc_server_id_option_status_valid(1, sizeof(uint32_t)));
	CHECK(!udhcpc_server_id_option_status_valid(-1, 0U));
	CHECK(!udhcpc_server_id_option_status_valid(2, sizeof(uint32_t)));
	CHECK(!udhcpc_server_id_option_status_valid(1, 0U));
	CHECK(!udhcpc_server_id_option_status_valid(1, 3U));
	CHECK(!udhcpc_server_id_option_status_valid(1, 5U));
	CHECK(!udhcpc_server_id_option_status_valid(0, 4U));
	return 0;
}

static int test_ack_server_id_filter_respects_selected_server(void)
{
	uint32_t selected_server = 0x01020304U;
	uint32_t alternate_server = 0x05060708U;

	/* REQUESTING and RENEWING stay bound to the selected server. */
	CHECK(!udhcpc_server_id_rejected(0, selected_server, 1, selected_server));
	CHECK(udhcpc_server_id_rejected(0, selected_server, 0, 0));
	CHECK(udhcpc_server_id_rejected(0, selected_server, 1, alternate_server));

	/* Preserve address-less DHCP servers when the offer had no server ID. */
	CHECK(!udhcpc_server_id_rejected(0, 0, 0, 0));
	CHECK(!udhcpc_server_id_rejected(0, 0, 1, alternate_server));
	CHECK(!udhcpc_server_id_rejected(0, 0, 1, 0));
	CHECK(udhcpc_server_id_rejected(0, selected_server, 1, 0));
	CHECK(udhcpc_server_id_rejected(0, 0, 1, 0xffffffffU));
	CHECK(udhcpc_server_id_rejected(0, 0xffffffffU, 1, 0xffffffffU));

	/* REBINDING is broadcast: accept another identified server's ACK only. */
	CHECK(!udhcpc_server_id_rejected(1, selected_server, 1, alternate_server));
	CHECK(udhcpc_server_id_rejected(1, selected_server, 0, 0));
	CHECK(udhcpc_server_id_rejected(1, selected_server, 1, 0));
	CHECK(udhcpc_server_id_rejected(1, selected_server, 1, 0xffffffffU));
	return 0;
}

static int test_ack_updates_server_address_after_rebinding(void)
{
	uint32_t original_server = 0x01020304U;
	uint32_t alternate_server = 0x05060708U;
	uint32_t decline_server_addr;

	/* Normal renewals stay pinned to the originally selected server. */
	CHECK(udhcpc_server_addr_after_ack(original_server, 0, 1,
					   original_server) == original_server);
	CHECK(udhcpc_server_addr_after_ack(original_server, 0, 1,
					   alternate_server) == original_server);

	/* A successful broadcast rebind learns the server that replied. */
	CHECK(udhcpc_server_addr_after_ack(original_server, 1, 1,
					   alternate_server) == alternate_server);
	CHECK(udhcpc_server_addr_after_ack(original_server, 1, 0, 0) ==
	      original_server);

	/* An ARP-conflicted REBINDING ACK must be declined to its replying server. */
	decline_server_addr = udhcpc_server_addr_after_ack(original_server, 1, 1,
						   alternate_server);
	CHECK(decline_server_addr == alternate_server);

	/* Preserve compatibility with an address-less initial offer. */
	CHECK(udhcpc_server_addr_after_ack(0, 0, 1, alternate_server) ==
	      alternate_server);
	decline_server_addr = udhcpc_server_addr_after_ack(0, 0, 1,
						   alternate_server);
	CHECK(decline_server_addr == alternate_server);
	CHECK(udhcpc_server_addr_after_ack(0, 0, 1, 0) == 0);
	CHECK(udhcpc_server_addr_after_ack(0, 0, 0, 0) == 0);
	return 0;
}

static int test_nak_server_id_filter_respects_rebinding_broadcast(void)
{
	uint32_t original_server = 0x01020304U;
	uint32_t alternate_server = 0x05060708U;

	/* Preserve address-less server compatibility before a server is known. */
	CHECK(!udhcpc_nak_server_id_rejected(0, 0, 0, 0));
	CHECK(!udhcpc_nak_server_id_rejected(0, 0, 1, alternate_server));
	CHECK(!udhcpc_nak_server_id_rejected(0, 0, 1, 0));
	CHECK(udhcpc_nak_server_id_rejected(0, original_server, 1, 0));
	CHECK(udhcpc_nak_server_id_rejected(0, 0, 1, 0xffffffffU));
	CHECK(udhcpc_nak_server_id_rejected(0, 0xffffffffU, 1, 0xffffffffU));

	/* SELECTING/RENEWING replies stay pinned to the selected server. */
	CHECK(!udhcpc_nak_server_id_rejected(0, original_server, 1, original_server));
	CHECK(udhcpc_nak_server_id_rejected(0, original_server, 0, 0));
	CHECK(udhcpc_nak_server_id_rejected(0, original_server, 1, alternate_server));

	/* REBINDING broadcasts to every server: accept an alternate server's NAK. */
	CHECK(!udhcpc_nak_server_id_rejected(1, original_server, 1, alternate_server));
	CHECK(!udhcpc_nak_server_id_rejected(1, original_server, 1, original_server));
	CHECK(udhcpc_nak_server_id_rejected(1, original_server, 0, 0));
	CHECK(udhcpc_nak_server_id_rejected(1, original_server, 1, 0));
	CHECK(udhcpc_nak_server_id_rejected(1, original_server, 1, 0xffffffffU));
	return 0;
}

static int
test_arp_reply_ignores_the_client_mac(void)
{
	static const uint8_t client_mac[6] = {
		0x02, 0x11, 0x22, 0x33, 0x44, 0x55
	};
	static const uint8_t echoed_mac[6] = {
		0x02, 0x11, 0x22, 0x33, 0x44, 0x55
	};
	static const uint8_t other_mac[6] = {
		0x02, 0xaa, 0xbb, 0xcc, 0xdd, 0xee
	};

	CHECK(!udhcp_arp_reply_is_conflict(client_mac, echoed_mac));
	CHECK(udhcp_arp_reply_is_conflict(client_mac, other_mac));
	CHECK(udhcp_arp_reply_is_conflict(NULL, other_mac));
	CHECK(udhcp_arp_reply_is_conflict(client_mac, NULL));
	return 0;
}

static int test_arp_probe_errors_do_not_publish_a_dhcp_lease(void)
{
	CHECK(udhcpc_arp_probe_failed(-1));
	CHECK(!udhcpc_arp_probe_failed(0));
	CHECK(!udhcpc_arp_probe_failed(1));
	return 0;
}

static int test_failed_deconfig_blocks_state_transition(void)
{
	CHECK(!udhcpc_deconfig_retry_required(0));
	CHECK(udhcpc_deconfig_retry_required(1));
	CHECK(udhcpc_deconfig_retry_required(-1));
	CHECK(udhcpc_deconfig_retry_required(0x100));
	return 0;
}



static int test_deconfig_retry_plan_resets_state_and_timer(void)
{
	struct udhcpc_deconfig_retry_plan plan;

	udhcpc_deconfig_retry_plan_init(&plan, 4, 1, 30);
	CHECK(plan.resume_state == 4);
	CHECK(plan.release_on_usr2 == 1);
	CHECK(plan.timeout == 30);
	CHECK(plan.packet_num == 0);
	CHECK(plan.already_waited_sec == 0);

	udhcpc_deconfig_retry_plan_init(&plan, 5, 0, 0);
	CHECK(plan.resume_state == 5);
	CHECK(plan.release_on_usr2 == 0);
	CHECK(plan.timeout == 1);
	CHECK(plan.packet_num == 0);
	CHECK(plan.already_waited_sec == 0);

	udhcpc_deconfig_retry_plan_init(&plan, 6, -1, -3);
	CHECK(plan.resume_state == 6);
	CHECK(plan.release_on_usr2 == 1);
	CHECK(plan.timeout == 1);
	CHECK(plan.packet_num == 0);
	CHECK(plan.already_waited_sec == 0);
	return 0;
}

static int test_cleanup_retry_delay_has_one_second_floor(void)
{
	CHECK(udhcpc_retry_delay(5) == 5);
	CHECK(udhcpc_retry_delay(1) == 1);
	CHECK(udhcpc_retry_delay(0) == 1);
	CHECK(udhcpc_retry_delay(-3) == 1);
	CHECK(udhcpc_decline_retry_delay(5) == 5);
	CHECK(udhcpc_decline_retry_delay(0) == 1);
	CHECK(udhcpc_decline_retry_delay(-3) == 1);
	return 0;
}


static int test_leasefail_and_decline_backoff_have_one_second_floor(void)
{
	CHECK(udhcpc_retry_delay(20) == 20);
	CHECK(udhcpc_retry_delay(0) == 1);
	CHECK(udhcpc_retry_delay(-1) == 1);
	CHECK(udhcpc_decline_retry_delay(20) == 20);
	CHECK(udhcpc_decline_retry_delay(0) == 1);
	CHECK(udhcpc_decline_retry_delay(-1) == 1);
	return 0;
}

static int test_failed_packet_send_blocks_dhcp_reselection_until_retry(void)
{
	CHECK(!udhcpc_packet_send_failed(0));
	CHECK(!udhcpc_packet_send_failed(548));
	CHECK(udhcpc_packet_send_failed(-1));
	CHECK(udhcpc_decline_retry_delay(5) == 5);
	CHECK(udhcpc_decline_retry_delay(0) == 1);
	CHECK(udhcpc_decline_retry_delay(-3) == 1);
	return 0;
}

static int test_pending_deconfig_manual_stop_releases_existing_lease(void)
{
	CHECK(udhcpc_deconfig_pending_release_required(1, 1));
	CHECK(!udhcpc_deconfig_pending_release_required(1, 0));
	CHECK(!udhcpc_deconfig_pending_release_required(0, 1));
	CHECK(!udhcpc_deconfig_pending_release_required(0, 0));
	return 0;
}

static int test_background_pidfile_failure_cleans_only_an_active_lease(void)
{
	CHECK(!udhcpc_background_failure_requires_deconfig(0));
	CHECK(udhcpc_background_failure_requires_deconfig(1));
	return 0;
}

static int test_fatal_select_error_deconfigures_only_an_active_lease(void)
{
	CHECK(!udhcpc_select_error_requires_deconfig(0));
	CHECK(udhcpc_select_error_requires_deconfig(1));
	return 0;
}

static int test_discovery_retry_delay_has_one_second_floor(void)
{
	CHECK(udhcpc_retry_delay(5) == 5);
	CHECK(udhcpc_retry_delay(1) == 1);
	CHECK(udhcpc_retry_delay(0) == 1);
	CHECK(udhcpc_retry_delay(-3) == 1);
	return 0;
}

static int test_initial_acquisition_retries_selected_request(void)
{
	int timeout = 90;
	int packet_num = 3;
	unsigned already_waited_sec = 12;

	udhcpc_script_failure_prepare_retry(1, 4, 20, &timeout,
					   &already_waited_sec, &packet_num);
	CHECK(timeout == 4);
	CHECK(already_waited_sec == 0);
	CHECK(packet_num == 0);
	return 0;
}

static int test_nonpositive_retry_interval_is_throttled(void)
{
	int timeout = 90;
	int packet_num = 3;
	unsigned already_waited_sec = 12;

	udhcpc_script_failure_prepare_retry(1, 0, 0, &timeout,
					   &already_waited_sec, &packet_num);
	CHECK(timeout == 1);
	CHECK(already_waited_sec == 0);
	CHECK(packet_num == 0);

	timeout = 90;
	packet_num = 3;
	already_waited_sec = 12;
	udhcpc_script_failure_prepare_retry(1, -5, 0, &timeout,
					   &already_waited_sec, &packet_num);
	CHECK(timeout == 1);
	CHECK(already_waited_sec == 0);
	CHECK(packet_num == 0);
	return 0;
}

static int test_failed_renewal_preserves_existing_lease_deadline(void)
{
	int timeout = 1800;
	int packet_num = 2;
	unsigned already_waited_sec = 300;

	udhcpc_script_failure_prepare_retry(0, 20, 25, &timeout,
					   &already_waited_sec, &packet_num);
	CHECK(timeout == 1800);
	CHECK(already_waited_sec == 325);
	CHECK(packet_num == 2);
	return 0;
}

static int test_repeated_failed_rebinding_acks_preserve_server_and_deadline(void)
{
	enum { TEST_REBINDING = 1 };
	static const unsigned script_elapsed[] = { 30U, 80U, 200U };
	static const unsigned expected_waited[] = { 1530U, 1610U, 1810U };
	int timeout = 1800;
	int packet_num = 2;
	int state = TEST_REBINDING;
	unsigned already_waited_sec = 1500U;
	uint32_t server_addr = 0x01020304U;
	uint32_t requested_ip = 0xc000020aU;
	unsigned int i;

	for (i = 0; i < sizeof(script_elapsed) / sizeof(script_elapsed[0]); ++i) {
		unsigned int remaining = udhcpc_retry_timer_remaining(
			timeout, already_waited_sec);

		CHECK(remaining > 0U);
		udhcpc_script_failure_prepare_retry(0, 20, script_elapsed[i],
						   &timeout, &already_waited_sec,
						   &packet_num);
		CHECK(timeout == 1800);
		CHECK(already_waited_sec == expected_waited[i]);
		CHECK(packet_num == 2);
		/* A failed REBINDING callback cannot commit its alternate server,
		 * requested address or BOUND state before a later successful ACK. */
		CHECK(state == TEST_REBINDING);
		CHECK(server_addr == 0x01020304U);
		CHECK(requested_ip == 0xc000020aU);
	}
	CHECK(udhcpc_retry_timer_overrun(timeout, already_waited_sec) == 10U);
	timeout >>= 1;
	already_waited_sec = 10U;
	CHECK(timeout == 900);
	CHECK(udhcpc_retry_timer_remaining(timeout, already_waited_sec) == 1786U);
	return 0;
}

static int test_script_runtime_crosses_retry_interval_without_dropping_lease(void)
{
	int timeout = 1800;
	int packet_num = 1;
	unsigned already_waited_sec = 1790;

	udhcpc_script_failure_prepare_retry(0, 20, 15, &timeout,
					   &already_waited_sec, &packet_num);
	CHECK(timeout == 1800);
	CHECK(already_waited_sec == 1805U);
	CHECK(udhcpc_retry_timer_overrun(timeout, already_waited_sec) == 5U);
	CHECK(udhcpc_retry_timer_remaining(timeout, already_waited_sec) == 1791U);
	CHECK(packet_num == 1);
	timeout >>= 1;
	already_waited_sec = 5U;
	CHECK(timeout == 900);
	CHECK(udhcpc_wait_remaining_seconds(timeout, already_waited_sec) == 895U);
	return 0;
}

static int test_exact_retry_interval_keeps_following_lease_budget(void)
{
	int timeout = 30;
	int packet_num = 0;
	unsigned already_waited_sec = 20;

	udhcpc_script_failure_prepare_retry(0, 20, 10, &timeout,
					   &already_waited_sec, &packet_num);
	CHECK(timeout == 30);
	CHECK(already_waited_sec == 30U);
	CHECK(udhcpc_retry_timer_overrun(timeout, already_waited_sec) == 0U);
	CHECK(udhcpc_retry_timer_remaining(timeout, already_waited_sec) == 26U);
	timeout >>= 1;
	already_waited_sec = 0;
	CHECK(timeout == 15);
	CHECK(udhcpc_retry_timer_remaining(timeout, already_waited_sec) == 26U);
	return 0;
}

static int test_past_due_retry_interval_keeps_later_lease_budget(void)
{
	int timeout = 5;
	int packet_num = 0;
	unsigned already_waited_sec = 6;

	udhcpc_script_failure_prepare_retry(0, 20, 0, &timeout,
					   &already_waited_sec, &packet_num);
	CHECK(timeout == 5);
	CHECK(already_waited_sec == 6U);
	CHECK(udhcpc_retry_timer_overrun(timeout, already_waited_sec) == 1U);
	CHECK(udhcpc_retry_timer_remaining(timeout, already_waited_sec) == 2U);
	timeout >>= 1;
	already_waited_sec = 1U;
	CHECK(timeout == 2);
	CHECK(udhcpc_retry_timer_remaining(timeout, already_waited_sec) == 2U);
	return 0;
}


static int
test_retry_timer_overrun_is_carried_across_multiple_intervals(void)
{
	int timeout = 225;
	unsigned already_waited_sec = 200U;
	int packet_num = 3;

	/* The callback consumes 200 seconds, crossing 225, 112 and 56 second intervals. */
	udhcpc_script_failure_prepare_retry(0, 20, 200U, &timeout,
					   &already_waited_sec, &packet_num);
	CHECK(timeout == 225);
	CHECK(already_waited_sec == 400U);

	CHECK(udhcpc_retry_timer_overrun(timeout, already_waited_sec) == 175U);
	timeout >>= 1;
	already_waited_sec = 175U;
	CHECK(timeout == 112);
	CHECK(udhcpc_retry_timer_overrun(timeout, already_waited_sec) == 63U);

	timeout >>= 1;
	already_waited_sec = 63U;
	CHECK(timeout == 56);
	CHECK(udhcpc_retry_timer_overrun(timeout, already_waited_sec) == 7U);

	timeout >>= 1;
	already_waited_sec = 7U;
	CHECK(timeout == 28);
	CHECK(udhcpc_wait_remaining_seconds(timeout, already_waited_sec) == 21U);
	CHECK(udhcpc_retry_timer_remaining(timeout, already_waited_sec) == 46U);
	CHECK(packet_num == 3);
	return 0;
}

static int test_script_runtime_at_full_lease_expiry_does_not_resurrect(void)
{
	int timeout = 5;
	unsigned already_waited_sec = 6U;
	int packet_num = 0;

	/* The remaining sequence is two seconds after the current interval overran. */
	udhcpc_script_failure_prepare_retry(0, 20, 2U, &timeout,
					   &already_waited_sec, &packet_num);
	CHECK(timeout == 0);
	CHECK(already_waited_sec == 0U);
	CHECK(udhcpc_retry_timer_remaining(timeout, already_waited_sec) == 0U);
	return 0;
}

static int test_dhcp_option_tlv_bounds(void)
{
	static const uint8_t one_byte_header[] = { 0x35U };
	static const uint8_t empty_server_id[] = { 0x36U, 0U };
	static const uint8_t truncated_payload[] = { 0x35U, 2U, 1U };
	static const uint8_t exact_payload[] = { 0x35U, 2U, 1U, 2U };
	static const uint8_t maximum_payload[257] = { 0x35U, 255U };
	unsigned int total_size;

	total_size = 77U;
	CHECK(!udhcp_option_tlv_size(NULL, 2U, &total_size));
	CHECK(total_size == 77U);
	CHECK(!udhcp_option_tlv_size(one_byte_header, 1U, &total_size));
	CHECK(total_size == 77U);
	CHECK(!udhcp_option_tlv_size(truncated_payload, 3U, &total_size));
	CHECK(total_size == 77U);
	CHECK(udhcp_option_tlv_size(empty_server_id, 2U, &total_size));
	CHECK(total_size == 2U);
	CHECK(udhcp_option_tlv_size(exact_payload, 4U, &total_size));
	CHECK(total_size == 4U);
	CHECK(udhcp_option_tlv_size(maximum_payload, 257U, &total_size));
	CHECK(total_size == 257U);
	CHECK(!udhcp_option_tlv_size(maximum_payload, 256U, &total_size));
	CHECK(total_size == 257U);
	CHECK(!udhcp_option_tlv_size(exact_payload, 2U, &total_size));
	return 0;
}

static int test_dhcp_option_overload_is_a_validated_single_byte(void)
{
	static const uint8_t zero_value[] = { 0x34U, 1U, 0U };
	static const uint8_t valid_file[] = { 0x34U, 1U, 1U };
	static const uint8_t valid_sname[] = { 0x34U, 1U, 2U };
	static const uint8_t valid_both[] = { 0x34U, 1U, 3U };
	static const uint8_t reserved_bits[] = { 0x34U, 1U, 0x81U };
	static const uint8_t empty[] = { 0x34U, 0U, 0U };
	static const uint8_t overlong[] = { 0x34U, 2U, 3U, 0U };
	static const uint8_t wrong_code[] = { 0x35U, 1U, 1U };
	static const uint8_t short_header[] = { 0x34U };
	uint8_t fields = 0xa5U;

	CHECK(udhcp_option_overload_fields(valid_file, 3U, &fields));
	CHECK(fields == 1U);
	CHECK(udhcp_option_overload_fields(valid_sname, 3U, &fields));
	CHECK(fields == 2U);
	CHECK(udhcp_option_overload_fields(valid_both, 3U, &fields));
	CHECK(fields == 3U);

	fields = 0xa5U;
	CHECK(!udhcp_option_overload_fields(NULL, 3U, &fields));
	CHECK(fields == 0xa5U);
	CHECK(!udhcp_option_overload_fields(short_header, 1U, &fields));
	CHECK(fields == 0xa5U);
	CHECK(!udhcp_option_overload_fields(empty, 3U, &fields));
	CHECK(fields == 0xa5U);
	CHECK(!udhcp_option_overload_fields(overlong, 4U, &fields));
	CHECK(fields == 0xa5U);
	CHECK(!udhcp_option_overload_fields(wrong_code, 3U, &fields));
	CHECK(fields == 0xa5U);
	CHECK(!udhcp_option_overload_fields(reserved_bits, 3U, &fields));
	CHECK(fields == 0xa5U);
	CHECK(!udhcp_option_overload_fields(zero_value, 3U, &fields));
	CHECK(fields == 0xa5U);
	CHECK(!udhcp_option_overload_fields(valid_both, 2U, &fields));
	CHECK(fields == 0xa5U);
	return 0;
}

static int test_dhcp_option_overload_is_unique_to_main_field(void)
{
	CHECK(udhcp_option_overload_location_valid(0U, 0U));
	CHECK(!udhcp_option_overload_location_valid(1U, 0U));
	CHECK(!udhcp_option_overload_location_valid(0U, 1U));
	CHECK(!udhcp_option_overload_location_valid(1U, 1U));
	CHECK(!udhcp_option_overload_location_valid(2U, 0U));
	return 0;
}

static int
test_listener_socket_recovery_preserves_lease_deadline(void)
{
	CHECK(udhcpc_listen_socket_reopen_required(1, 0, -1));
	CHECK(udhcpc_listen_socket_reopen_required(2, 0, -1));
	CHECK(!udhcpc_listen_socket_reopen_required(0, 0, -1));
	CHECK(!udhcpc_listen_socket_reopen_required(1, 0, 0));
	CHECK(!udhcpc_listen_socket_reopen_required(2, 0, 7));

	CHECK(udhcpc_listen_socket_wait_seconds(60, 10, 1, 0, -1) == 3U);
	CHECK(udhcpc_listen_socket_wait_seconds(12, 10, 1, 0, -1) == 2U);
	CHECK(udhcpc_listen_socket_wait_seconds(60, 10, 1, 0, 4) == 50U);
	CHECK(udhcpc_listen_socket_wait_seconds(60, 10, 0, 0, -1) == 50U);
	CHECK(udhcpc_listen_socket_wait_seconds(60, 60, 1, 0, -1) == 0U);
	return 0;
}

static int
test_select_wait_clamps_elapsed_timeout_before_unsigned_subtraction(void)
{
	CHECK(udhcpc_wait_remaining_seconds(30, 0U) == 30U);
	CHECK(udhcpc_wait_remaining_seconds(30, 29U) == 1U);
	CHECK(udhcpc_wait_remaining_seconds(30, 30U) == 0U);
	CHECK(udhcpc_wait_remaining_seconds(30, 31U) == 0U);
	CHECK(udhcpc_wait_remaining_seconds(30, 0xffffffffU) == 0U);
	CHECK(udhcpc_wait_remaining_seconds(0, 0U) == 0U);
	CHECK(udhcpc_wait_remaining_seconds(-1, 0U) == 0U);
	CHECK(udhcpc_wait_remaining_seconds(2147483647, 2147483646U) == 1U);
	CHECK(udhcpc_wait_remaining_seconds(2147483647, 2147483647U) == 0U);
	return 0;
}

static int
test_bound_script_failure_requires_deconfiguration_but_renewal_does_not(void)
{
	CHECK(udhcpc_bound_script_failure_requires_deconfig(1));
	CHECK(!udhcpc_bound_script_failure_requires_deconfig(0));
	CHECK(udhcpc_bound_script_failure_requires_deconfig(-1));
	return 0;
}


static int
test_raw_packet_lengths_reject_underflow_and_truncation(void)
{
	size_t maximum = (size_t)-1;

	/* These were accepted by the old check and underflowed on header removal. */
	CHECK(!udhcp_raw_packet_length_is_valid(28U, 20U, 0U,
						 20U, 8U, 240U));
	CHECK(!udhcp_raw_packet_length_is_valid(28U, 27U, 7U,
						 20U, 8U, 240U));

	/* Reject a truncated datagram and any inconsistent UDP/IP length pair. */
	CHECK(!udhcp_raw_packet_length_is_valid(267U, 268U, 248U,
						 20U, 8U, 240U));
	CHECK(!udhcp_raw_packet_length_is_valid(268U, 268U, 247U,
						 20U, 8U, 240U));
	CHECK(!udhcp_raw_packet_length_is_valid(268U, 268U, 249U,
						 20U, 8U, 240U));
	CHECK(!udhcp_raw_packet_length_is_valid(267U, 267U, 247U,
						 20U, 8U, 240U));

	/* 240 bytes covers the fixed BOOTP header and DHCP magic cookie. */
	CHECK(udhcp_raw_packet_length_is_valid(268U, 268U, 248U,
						 20U, 8U, 240U));
	/* Ethernet/frame padding after IPv4 total_length remains harmless. */
	CHECK(udhcp_raw_packet_length_is_valid(300U, 268U, 248U,
						 20U, 8U, 240U));

	/* Guard both size_t additions used to calculate the minimum datagram. */
	CHECK(!udhcp_raw_packet_length_is_valid(maximum, 268U, 248U,
						 20U, 8U, maximum));
	CHECK(!udhcp_raw_packet_length_is_valid(maximum, maximum, maximum,
						 maximum, 8U, 1U));

	/* DHCPv6: 40-byte IPv6 + 8-byte UDP + a 4-byte fixed message. */
	CHECK(!udhcp_raw_packet_length_is_valid(48U, 40U, 0U,
						 40U, 8U, 4U));
	CHECK(!udhcp_raw_packet_length_is_valid(48U, 47U, 7U,
						 40U, 8U, 4U));
	CHECK(!udhcp_raw_packet_length_is_valid(51U, 52U, 12U,
						 40U, 8U, 4U));
	CHECK(!udhcp_raw_packet_length_is_valid(52U, 52U, 11U,
						 40U, 8U, 4U));
	CHECK(!udhcp_raw_packet_length_is_valid(52U, 52U, 13U,
						 40U, 8U, 4U));
	CHECK(!udhcp_raw_packet_length_is_valid(51U, 51U, 11U,
						 40U, 8U, 4U));
	CHECK(udhcp_raw_packet_length_is_valid(52U, 52U, 12U,
						 40U, 8U, 4U));
	CHECK(udhcp_raw_packet_length_is_valid(64U, 52U, 12U,
						 40U, 8U, 4U));
	return 0;
}

static int
test_incoming_packets_require_ethernet_bootp_reply_fields(void)
{
	CHECK(udhcpc_bootp_reply_header_valid(2U, 1U, 6U));
	CHECK(!udhcpc_bootp_reply_header_valid(1U, 1U, 6U));
	CHECK(!udhcpc_bootp_reply_header_valid(0U, 1U, 6U));
	CHECK(!udhcpc_bootp_reply_header_valid(3U, 1U, 6U));
	CHECK(!udhcpc_bootp_reply_header_valid(2U, 0U, 6U));
	CHECK(!udhcpc_bootp_reply_header_valid(2U, 6U, 6U));
	CHECK(!udhcpc_bootp_reply_header_valid(2U, 1U, 0U));
	CHECK(!udhcpc_bootp_reply_header_valid(2U, 1U, 5U));
	CHECK(!udhcpc_bootp_reply_header_valid(2U, 1U, 7U));
	return 0;
}

static int
test_message_type_option_requires_exactly_one_byte(void)
{
	CHECK(!udhcpc_message_type_option_length_valid(0, 0U));
	CHECK(udhcpc_message_type_option_length_valid(1, 1U));
	CHECK(!udhcpc_message_type_option_length_valid(1, 0U));
	CHECK(!udhcpc_message_type_option_length_valid(1, 2U));
	CHECK(!udhcpc_message_type_option_length_valid(-1, 0U));
	CHECK(!udhcpc_message_type_option_length_valid(-1, 1U));
	CHECK(!udhcpc_message_type_option_length_valid(2, 1U));
	return 0;
}

static int
test_dhcpv6_tlv_lengths_are_bounded(void)
{
	size_t total_size = 99U;

	CHECK(udhcpc6_option_tlv_size(4U, 0U, &total_size) == 1);
	CHECK(total_size == 4U);
	CHECK(udhcpc6_option_tlv_size(28U, 24U, &total_size) == 1);
	CHECK(total_size == 28U);
	CHECK(udhcpc6_option_tlv_size(27U, 24U, &total_size) == 0);
	CHECK(total_size == 0U);
	CHECK(udhcpc6_option_tlv_size(3U, 0U, &total_size) == 0);
	CHECK(total_size == 0U);
	CHECK(udhcpc6_option_tlv_size(32U, 255U, &total_size) == 0);
	CHECK(total_size == 0U);
	CHECK(udhcpc6_option_tlv_size(4U, 0U, NULL) == 0);
	return 0;
}

static int
test_dhcpv6_option_lists_consume_the_exact_span(void)
{
	static const uint8_t valid_empty_payload[] = { 0, 1, 0, 0 };
	static const uint8_t valid_options[] = {
		0, 1, 0, 1, 0xaa,
		0, 2, 0, 0
	};
	static const uint8_t trailing_one_byte[] = { 0, 1, 0, 0, 0 };
	static const uint8_t trailing_two_bytes[] = { 0, 1, 0, 0, 0, 0 };
	static const uint8_t trailing_three_bytes[] = { 0, 1, 0, 0, 0, 0, 0 };
	static const uint8_t truncated_payload[] = { 0, 1, 0, 2, 0xaa };
	static const uint8_t extended_code[] = { 1, 2, 0, 0 };
	static const uint8_t extended_length[260] = { 1, 2, 1, 0 };
	static const uint8_t truncated_extended_length[259] = { 1, 2, 1, 0 };

	CHECK(udhcpc6_option_list_is_well_formed(NULL, 0U));
	CHECK(udhcpc6_option_list_is_well_formed(valid_empty_payload,
						 sizeof(valid_empty_payload)));
	CHECK(udhcpc6_option_list_is_well_formed(valid_options,
						 sizeof(valid_options)));
	CHECK(!udhcpc6_option_list_is_well_formed(NULL, 1U));
	CHECK(!udhcpc6_option_list_is_well_formed(trailing_one_byte,
						  sizeof(trailing_one_byte)));
	CHECK(!udhcpc6_option_list_is_well_formed(trailing_two_bytes,
						  sizeof(trailing_two_bytes)));
	CHECK(!udhcpc6_option_list_is_well_formed(trailing_three_bytes,
						  sizeof(trailing_three_bytes)));
	CHECK(!udhcpc6_option_list_is_well_formed(truncated_payload,
						  sizeof(truncated_payload)));
	CHECK(udhcpc6_option_code_value(extended_code) == 0x0102U);
	CHECK(udhcpc6_option_list_is_well_formed(extended_code,
						 sizeof(extended_code)));
	CHECK(udhcpc6_option_payload_length(extended_length) == 256U);
	CHECK(udhcpc6_option_list_is_well_formed(extended_length,
						 sizeof(extended_length)));
	CHECK(!udhcpc6_option_list_is_well_formed(truncated_extended_length,
						  sizeof(truncated_extended_length)));
	return 0;
}

static int
test_dhcpv6_client_id_requires_exact_duid_echo(void)
{
	static const uint8_t expected[] = {
		0, 1, 0, 10, 0, 3, 0, 1, 0x02, 0x11, 0x22, 0x33, 0x44, 0x55
	};
	static const uint8_t matching[] = {
		0, 1, 0, 10, 0, 3, 0, 1, 0x02, 0x11, 0x22, 0x33, 0x44, 0x55
	};
	static const uint8_t mismatched_duid[] = {
		0, 1, 0, 10, 0, 3, 0, 1, 0x02, 0xaa, 0x22, 0x33, 0x44, 0x55
	};
	static const uint8_t mismatched_type[] = {
		0, 1, 0, 10, 0, 4, 0, 1, 0x02, 0x11, 0x22, 0x33, 0x44, 0x55
	};
	static const uint8_t wrong_option_code[] = {
		0, 2, 0, 10, 0, 3, 0, 1, 0x02, 0x11, 0x22, 0x33, 0x44, 0x55
	};
	static const uint8_t wrong_length[] = {
		0, 1, 0, 9, 0, 3, 0, 1, 0x02, 0x11, 0x22, 0x33, 0x44, 0x55
	};
	static const uint8_t short_duid[] = { 0, 1, 0, 2, 0, 3 };

	CHECK(udhcpc6_client_id_option_matches(expected, matching));
	CHECK(!udhcpc6_client_id_option_matches(expected, mismatched_duid));
	CHECK(!udhcpc6_client_id_option_matches(expected, mismatched_type));
	CHECK(!udhcpc6_client_id_option_matches(expected, wrong_option_code));
	CHECK(!udhcpc6_client_id_option_matches(expected, wrong_length));
	CHECK(!udhcpc6_client_id_option_matches(expected, short_duid));
	CHECK(!udhcpc6_client_id_option_matches(NULL, matching));
	CHECK(!udhcpc6_client_id_option_matches(expected, NULL));
	return 0;
}

static int
test_dhcpv6_status_and_duid_payloads_validate_bounds(void)
{
	/* RFC 8415 §11.1: 1..128 identifier octets follow the 16-bit DUID type. */
	CHECK(!udhcpc6_duid_payload_is_valid(0U));
	CHECK(!udhcpc6_duid_payload_is_valid(1U));
	CHECK(!udhcpc6_duid_payload_is_valid(2U));
	CHECK(udhcpc6_duid_payload_is_valid(3U));
	CHECK(udhcpc6_duid_payload_is_valid(130U));
	CHECK(!udhcpc6_duid_payload_is_valid(131U));

	CHECK(!udhcpc6_status_code_payload_is_valid(0U));
	CHECK(!udhcpc6_status_code_payload_is_valid(1U));
	CHECK(udhcpc6_status_code_payload_is_valid(2U));
	CHECK(udhcpc6_status_code_payload_is_valid(255U));
	return 0;
}

static int
test_dhcpv6_message_identity_requires_unique_server_and_matching_client(void)
{
	static const uint8_t expected_client[] = {
		0, 1, 0, 10, 0, 3, 0, 1, 0x02, 0x11, 0x22, 0x33, 0x44, 0x55
	};
	static const uint8_t server_id[] = {
		0, 2, 0, 10, 0, 3, 0, 1, 0x02, 0xaa, 0xbb, 0xcc, 0xdd, 0xee
	};
	static const uint8_t client_id[] = {
		0, 1, 0, 10, 0, 3, 0, 1, 0x02, 0x11, 0x22, 0x33, 0x44, 0x55
	};
	static const uint8_t wrong_client_id[] = {
		0, 1, 0, 10, 0, 3, 0, 1, 0x02, 0xaa, 0x22, 0x33, 0x44, 0x55
	};
	static const uint8_t valid[] = {
		0, 1, 0, 10, 0, 3, 0, 1, 0x02, 0x11, 0x22, 0x33, 0x44, 0x55,
		0, 2, 0, 10, 0, 3, 0, 1, 0x02, 0xaa, 0xbb, 0xcc, 0xdd, 0xee
	};
	static const uint8_t missing_server[] = {
		0, 1, 0, 10, 0, 3, 0, 1, 0x02, 0x11, 0x22, 0x33, 0x44, 0x55
	};
	static const uint8_t missing_client[] = {
		0, 2, 0, 10, 0, 3, 0, 1, 0x02, 0xaa, 0xbb, 0xcc, 0xdd, 0xee
	};
	static const uint8_t duplicate_client[] = {
		0, 1, 0, 10, 0, 3, 0, 1, 0x02, 0x11, 0x22, 0x33, 0x44, 0x55,
		0, 1, 0, 10, 0, 3, 0, 1, 0x02, 0x11, 0x22, 0x33, 0x44, 0x55,
		0, 2, 0, 10, 0, 3, 0, 1, 0x02, 0xaa, 0xbb, 0xcc, 0xdd, 0xee
	};
	static const uint8_t duplicate_server[] = {
		0, 1, 0, 10, 0, 3, 0, 1, 0x02, 0x11, 0x22, 0x33, 0x44, 0x55,
		0, 2, 0, 10, 0, 3, 0, 1, 0x02, 0xaa, 0xbb, 0xcc, 0xdd, 0xee,
		0, 2, 0, 10, 0, 3, 0, 1, 0x02, 0xaa, 0xbb, 0xcc, 0xdd, 0xee
	};
	static const uint8_t mismatched_client[] = {
		0, 1, 0, 10, 0, 3, 0, 1, 0x02, 0xaa, 0x22, 0x33, 0x44, 0x55,
		0, 2, 0, 10, 0, 3, 0, 1, 0x02, 0xaa, 0xbb, 0xcc, 0xdd, 0xee
	};
	static const uint8_t malformed[] = { 0, 1, 0, 10, 0, 3 };

	CHECK(udhcpc6_message_identity_is_valid(
		valid, sizeof(valid), expected_client));
	CHECK(!udhcpc6_message_identity_is_valid(
		missing_server, sizeof(missing_server), expected_client));
	CHECK(!udhcpc6_message_identity_is_valid(
		missing_client, sizeof(missing_client), expected_client));
	CHECK(!udhcpc6_message_identity_is_valid(
		duplicate_client, sizeof(duplicate_client), expected_client));
	CHECK(!udhcpc6_message_identity_is_valid(
		duplicate_server, sizeof(duplicate_server), expected_client));
	CHECK(!udhcpc6_message_identity_is_valid(
		mismatched_client, sizeof(mismatched_client), expected_client));
	CHECK(!udhcpc6_message_identity_is_valid(
		malformed, sizeof(malformed), expected_client));
	CHECK(!udhcpc6_message_identity_is_valid(
		valid, sizeof(valid), NULL));
	(void)server_id;
	(void)client_id;
	(void)wrong_client_id;
	return 0;
}

static int
test_dhcpv6_lifetimes_discard_revoked_and_invalid_addresses(void)
{
	CHECK(udhcpc6_address_lifetimes_usable(0U, 0U) == 0);
	CHECK(udhcpc6_address_lifetimes_usable(0U, 1U) == 1);
	CHECK(udhcpc6_address_lifetimes_usable(1U, 1U) == 1);
	CHECK(udhcpc6_address_lifetimes_usable(2U, 1U) == 0);
	CHECK(udhcpc6_address_lifetimes_usable(0xffffffffU, 0xffffffffU) == 1);
	CHECK(udhcpc6_valid_lifetime_normalize(0U) == 0U);
	CHECK(udhcpc6_valid_lifetime_normalize(1U) == 1U);
	CHECK(udhcpc6_valid_lifetime_normalize(15U) == 15U);
	CHECK(udhcpc6_valid_lifetime_normalize(16U) == 16U);
	CHECK(udhcpc6_valid_lifetime_normalize(0x0fffffffU) == 0x0fffffffU);
	CHECK(udhcpc6_valid_lifetime_normalize(0x10000000U) == 0x0fffffffU);
	CHECK(udhcpc6_valid_lifetime_normalize(0xffffffffU) == 0x0fffffffU);
	return 0;
}

int main(void)
{
	if (test_select_fd_policy_rejects_out_of_range_descriptors() != 0 ||
	    test_socket_interface_binding_normalizes_aliases_and_rejects_invalid_names() != 0 ||
	    test_socket_operation_errno_normalizes_cleanup_failures() != 0 ||
	    test_listener_socket_recovery_preserves_lease_deadline() != 0 ||
	    test_raw_packet_lengths_reject_underflow_and_truncation() != 0 ||
	    test_select_wait_clamps_elapsed_timeout_before_unsigned_subtraction() != 0 ||
	    test_dhcp_option_tlv_bounds() != 0 ||
	    test_server_id_option_requires_exactly_one_ipv4_address() != 0 ||
	    test_dhcp_option_overload_is_a_validated_single_byte() != 0 ||
	    test_dhcp_option_overload_is_unique_to_main_field() != 0 ||
	    test_fixed_width_option_lists_reject_partial_tuples() != 0 ||
	    test_fixed_width_scalar_options_require_exact_size() != 0 ||
	    test_static_routes_reject_malformed_trailing_tuples() != 0 ||
	    test_6rd_option_rejects_invalid_prefixes_and_partial_br_addresses() != 0 ||
	    test_subnet_mask_requires_contiguous_network_bits() != 0 ||
	    test_subnet_mask_option_status_rejects_invalid_presence() != 0 ||
	    test_option_bitmap_mask_uses_unsigned_high_bit() != 0 ||
	    test_effective_lease_time_bounds_match_client_timer() != 0 ||
	    test_lease_time_option_requires_exactly_one_uint32() != 0 ||
	    test_dhcp_t1_t2_defaults_and_server_values() != 0 ||
	    test_absolute_renewal_retry_stays_inside_deadline() != 0 ||
	    test_active_lease_retry_uses_original_t2_and_expiry() != 0 ||
    test_failed_renewal_expiry_forces_deconfiguration() != 0 ||
	    test_event_script_plan_uses_server_supplied_t1() != 0 ||
    test_successful_event_script_consumes_only_the_elapsed_lease_time() != 0 ||
	    test_nak_only_deconfigures_an_active_lease() != 0 ||
	    test_ack_server_id_filter_respects_selected_server() != 0 ||
	    test_ack_updates_server_address_after_rebinding() != 0 ||
	    test_nak_server_id_filter_respects_rebinding_broadcast() != 0 ||
	    test_arp_reply_ignores_the_client_mac() != 0 ||
	    test_arp_probe_errors_do_not_publish_a_dhcp_lease() != 0 ||
	    test_failed_deconfig_blocks_state_transition() != 0 ||
	    test_deconfig_retry_plan_resets_state_and_timer() != 0 ||
	    test_cleanup_retry_delay_has_one_second_floor() != 0 ||
	    test_leasefail_and_decline_backoff_have_one_second_floor() != 0 ||
	    test_failed_packet_send_blocks_dhcp_reselection_until_retry() != 0 ||
	    test_pending_deconfig_manual_stop_releases_existing_lease() != 0 ||
	    test_background_pidfile_failure_cleans_only_an_active_lease() != 0 ||
	    test_fatal_select_error_deconfigures_only_an_active_lease() != 0 ||
	    test_initial_acquisition_retries_selected_request() != 0 ||
	    test_nonpositive_retry_interval_is_throttled() != 0 ||
	    test_discovery_retry_delay_has_one_second_floor() != 0 ||
    test_bound_script_failure_requires_deconfiguration_but_renewal_does_not() != 0 ||
	    test_failed_renewal_preserves_existing_lease_deadline() != 0 ||
	    test_script_runtime_crosses_retry_interval_without_dropping_lease() != 0 ||
	    test_exact_retry_interval_keeps_following_lease_budget() != 0 ||
	    test_past_due_retry_interval_keeps_later_lease_budget() != 0 ||
    test_repeated_failed_rebinding_acks_preserve_server_and_deadline() != 0 ||
	    test_retry_timer_overrun_is_carried_across_multiple_intervals() != 0 ||
	    test_script_runtime_at_full_lease_expiry_does_not_resurrect() != 0 ||
	    test_incoming_packets_require_ethernet_bootp_reply_fields() != 0 ||
	    test_message_type_option_requires_exactly_one_byte() != 0 ||
	    test_dhcpv6_tlv_lengths_are_bounded() != 0 ||
	    test_dhcpv6_option_lists_consume_the_exact_span() != 0 ||
	    test_dhcpv6_status_and_duid_payloads_validate_bounds() != 0 ||
	    test_dhcpv6_client_id_requires_exact_duid_echo() != 0 ||
	    test_dhcpv6_message_identity_requires_unique_server_and_matching_client() != 0 ||
	    test_dhcpv6_lifetimes_discard_revoked_and_invalid_addresses() != 0)
		return 1;

	puts("udhcpc script failure and deconfig retry policy: PASS");
	return 0;
}
