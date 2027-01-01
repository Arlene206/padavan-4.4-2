#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include <string.h>
#include <sys/select.h>

#include "detect_internet_host_policy.h"

struct fake_nvram {
	const char *names[8];
	const char *values[8];
	unsigned int count;
	unsigned int calls;
	char cache[128];
	const char *fail_name;
	int failure_status;
};

static int
fake_nvram_get(void *context, const char *param_name, char **value)
{
	struct fake_nvram *fake = (struct fake_nvram *)context;
	unsigned int i;

	if (!fake || !param_name || !value)
		return EINVAL;
	fake->calls++;
	if (fake->fail_name && strcmp(fake->fail_name, param_name) == 0) {
		errno = fake->failure_status;
		*value = NULL;
		return -1;
	}
	for (i = 0; i < fake->count; ++i) {
		if (strcmp(fake->names[i], param_name) == 0) {
			snprintf(fake->cache, sizeof(fake->cache), "%s",
				 fake->values[i]);
			*value = fake->cache;
			return 1;
		}
	}
	*value = NULL;
	return 0;
}

static void
test_endpoint_address_survives_port_cache_reuse(void)
{
	struct fake_nvram fake;
	char address[16];
	int port;

	memset(&fake, 0, sizeof(fake));
	fake.names[0] = "di_addr0";
	fake.values[0] = "192.0.2.25";
	fake.names[1] = "di_port0";
	fake.values[1] = "5353";
	fake.count = 2;

	assert(detect_internet_read_endpoint(fake_nvram_get, &fake,
					     "di_addr0", "di_port0",
					     address, sizeof(address),
					     &port) == 0);
	assert(fake.calls == 2);
	assert(strcmp(fake.cache, "5353") == 0);
	assert(strcmp(address, "192.0.2.25") == 0);
	assert(port == 5353);
}

static void
test_missing_endpoint_uses_legacy_empty_address_and_default_port(void)
{
	struct fake_nvram fake;
	char address[16] = "stale";
	int port = 999;

	memset(&fake, 0, sizeof(fake));
	assert(detect_internet_read_endpoint(fake_nvram_get, &fake,
					     "di_addr0", "di_port0",
					     address, sizeof(address),
					     &port) == 0);
	assert(fake.calls == 2);
	assert(address[0] == '\0');
	assert(port == 53);
}

static void
test_invalid_or_out_of_range_port_uses_legacy_default(void)
{
	struct fake_nvram fake;
	char address[16];
	int port;

	memset(&fake, 0, sizeof(fake));
	fake.names[0] = "di_addr0";
	fake.values[0] = "192.0.2.25";
	fake.names[1] = "di_port0";
	fake.values[1] = "not-a-port";
	fake.names[2] = "di_port1";
	fake.values[2] = "70000";
	fake.count = 3;

	assert(detect_internet_read_endpoint(fake_nvram_get, &fake,
					     "di_addr0", "di_port0",
					     address, sizeof(address),
					     &port) == 0);
	assert(port == 53);
	assert(detect_internet_read_int_setting(fake_nvram_get, &fake,
						"di_port1", 1, 65535,
						53, &port) == 0);
	assert(port == 53);
}

static void
test_address_backend_error_is_not_treated_as_missing_host(void)
{
	struct fake_nvram fake;
	char address[16] = "stale";
	int port = 999;

	memset(&fake, 0, sizeof(fake));
	fake.fail_name = "di_addr0";
	fake.failure_status = EACCES;
	assert(detect_internet_read_endpoint(fake_nvram_get, &fake,
					     "di_addr0", "di_port0",
					     address, sizeof(address),
					     &port) == EACCES);
	assert(fake.calls == 1);
	assert(address[0] == '\0');
	assert(port == 0);
}

static void
test_port_backend_error_invalidates_entire_endpoint(void)
{
	struct fake_nvram fake;
	char address[16] = "stale";
	int port = 999;

	memset(&fake, 0, sizeof(fake));
	fake.names[0] = "di_addr0";
	fake.values[0] = "192.0.2.25";
	fake.count = 1;
	fake.fail_name = "di_port0";
	fake.failure_status = EIO;

	assert(detect_internet_read_endpoint(fake_nvram_get, &fake,
					     "di_addr0", "di_port0",
					     address, sizeof(address),
					     &port) == EIO);
	assert(fake.calls == 2);
	assert(address[0] == '\0');
	assert(port == 0);
}

static void
test_oversized_address_fails_without_truncation(void)
{
	struct fake_nvram fake;
	char address[16];
	int port;

	memset(&fake, 0, sizeof(fake));
	fake.names[0] = "di_addr0";
	fake.values[0] = "192.0.2.123456789";
	fake.names[1] = "di_port0";
	fake.values[1] = "53";
	fake.count = 2;
	assert(detect_internet_read_endpoint(fake_nvram_get, &fake,
					     "di_addr0", "di_port0",
					     address, sizeof(address),
					     &port) == ENAMETOOLONG);
	assert(fake.calls == 1);
	assert(address[0] == '\0');
	assert(port == 0);
}

static void
test_runtime_integer_backend_error_is_not_replaced_by_default(void)
{
	struct fake_nvram fake;
	int timeout = 99;

	memset(&fake, 0, sizeof(fake));
	fake.fail_name = "di_timeout";
	fake.failure_status = EACCES;
	assert(detect_internet_read_int_setting(fake_nvram_get, &fake,
						"di_timeout", 1, 10, 3,
						&timeout) == EACCES);
	assert(fake.calls == 1);
	assert(timeout == 3);
}

static void
test_poll_mode_uses_legacy_range_fallback(void)
{
	struct fake_nvram fake;
	int poll_mode;

	memset(&fake, 0, sizeof(fake));
	fake.names[0] = "di_poll_mode";
	fake.values[0] = "2";
	fake.count = 1;
	assert(detect_internet_read_int_setting(fake_nvram_get, &fake,
						"di_poll_mode", 0, 1, 0,
						&poll_mode) == 0);
	assert(poll_mode == 0);
}

static void
test_select_fdset_bounds_before_fd_set(void)
{
	assert(detect_internet_select_fd_status(0, FD_SETSIZE) == 0);
	assert(detect_internet_select_fd_status(FD_SETSIZE - 1, FD_SETSIZE) == 0);
	assert(detect_internet_select_fd_status(FD_SETSIZE, FD_SETSIZE) == EOVERFLOW);
	assert(detect_internet_select_fd_status(FD_SETSIZE + 1, FD_SETSIZE) == EOVERFLOW);
	assert(detect_internet_select_fd_status(-1, FD_SETSIZE) == EINVAL);
	assert(detect_internet_select_fd_status(0, 0) == EINVAL);
}

static void
test_select_retries_only_non_pause_interruptions(void)
{
	assert(detect_internet_select_should_retry(-1, EINTR, 0));
	assert(!detect_internet_select_should_retry(-1, EINTR, 1));
	assert(!detect_internet_select_should_retry(-1, EIO, 0));
	assert(!detect_internet_select_should_retry(0, EINTR, 0));
	assert(!detect_internet_select_should_retry(1, 0, 0));
}

static void
test_connect_eintr_restarts_on_fresh_socket_with_budget(void)
{
	assert(detect_internet_connect_retry_fresh_socket(-1, EINTR, 0, 0U));
	assert(detect_internet_connect_retry_fresh_socket(
		-1, EINTR, 0, DETECT_INTERNET_CONNECT_MAX_EINTR_RETRIES - 1U));
	assert(!detect_internet_connect_retry_fresh_socket(
		-1, EINTR, 0, DETECT_INTERNET_CONNECT_MAX_EINTR_RETRIES));
	assert(!detect_internet_connect_retry_fresh_socket(-1, EINTR, 1, 0U));
	assert(!detect_internet_connect_retry_fresh_socket(-1, EINPROGRESS, 0, 0U));
	assert(!detect_internet_connect_retry_fresh_socket(0, EINTR, 0, 0U));
}

static void
test_connect_failure_errno_survives_socket_close(void)
{
	/* Simulate close() overwriting errno after the primary operation failed. */
	errno = ECONNREFUSED;
	{
		int operation_errno = errno;
		errno = EIO;
		errno = detect_internet_connect_errno_after_close(-1, operation_errno);
	}
	assert(errno == ECONNREFUSED);

	/* A failure without a usable primary errno has a deterministic fallback. */
	errno = EIO;
	assert(detect_internet_connect_errno_after_close(-1, 0) == EIO);

	/* Successful connect must not leak a cleanup errno to the caller. */
	assert(detect_internet_connect_errno_after_close(0, EIO) == 0);
}


static void
test_ap_mode_backend_failure_defers_snapshot_commit(void)
{
	int ap_mode = 7;

	assert(detect_internet_ap_mode_status(0, 0, &ap_mode) == 0);
	assert(ap_mode == 0);
	assert(detect_internet_ap_mode_status(0, 1, &ap_mode) == 0);
	assert(ap_mode == 1);

	assert(detect_internet_ap_mode_status(EACCES, 0, &ap_mode) == EACCES);
	assert(ap_mode == 1);
	assert(detect_internet_ap_mode_status(-1, 0, &ap_mode) == EIO);
	assert(ap_mode == 1);
	assert(detect_internet_ap_mode_status(0, 2, &ap_mode) == EINVAL);
	assert(ap_mode == 1);
	assert(detect_internet_ap_mode_status(0, 0, NULL) == EINVAL);
}
 
static void
test_invalid_policy_arguments_fail_closed(void)
{
	struct fake_nvram fake;
	char address[16];
	int port;

	memset(&fake, 0, sizeof(fake));
	assert(detect_internet_read_endpoint(NULL, &fake, "di_addr0",
					     "di_port0", address,
					     sizeof(address), &port) == EINVAL);
	assert(detect_internet_read_endpoint(fake_nvram_get, &fake, "di_addr0",
					     "di_port0", NULL, 16,
					     &port) == EINVAL);
	assert(detect_internet_read_int_setting(fake_nvram_get, &fake,
						"di_poll_mode", 0, 1, 0,
						NULL) == EINVAL);
	assert(fake.calls == 0);
}


struct fake_probe_transaction {
	int active;
	int begin_calls;
	int end_calls;
	int get_calls;
	int generation;
	int fail_get_call;
	int begin_errno;
	int end_errno;
	int malformed_port_index;
	int poll_mode_value;
	int ap_mode_value;
	int ap_mode_missing;
	char cache[128];
};

static int
fake_probe_begin(void *context)
{
	struct fake_probe_transaction *fake =
		(struct fake_probe_transaction *)context;

	assert(fake != NULL);
	fake->begin_calls++;
	if (fake->begin_errno != 0) {
		errno = fake->begin_errno;
		return -1;
	}
	fake->active = 1;
	fake->generation++;
	return 0;
}

static int
fake_probe_get(void *context, const char *param_name, char **value)
{
	struct fake_probe_transaction *fake =
		(struct fake_probe_transaction *)context;
	int index, call;

	assert(fake != NULL);
	assert(param_name != NULL);
	assert(value != NULL);
	assert(fake->active);
	call = fake->get_calls++;
	if (call == fake->fail_get_call) {
		errno = EIO;
		*value = NULL;
		return -1;
	}

	if (sscanf(param_name, "di_addr%d", &index) == 1 &&
	    index >= 0 && index < 6) {
		snprintf(fake->cache, sizeof(fake->cache), "192.0.2.%d",
			 fake->generation * 10 + index);
	} else if (sscanf(param_name, "di_port%d", &index) == 1 &&
		   index >= 0 && index < 6) {
		if (index == fake->malformed_port_index)
			snprintf(fake->cache, sizeof(fake->cache), "not-a-port");
		else
			snprintf(fake->cache, sizeof(fake->cache), "%d",
				 5000 + fake->generation * 10 + index);
	} else if (strcmp(param_name, "di_poll_mode") == 0) {
		snprintf(fake->cache, sizeof(fake->cache), "%d",
			 fake->poll_mode_value);
	} else if (strcmp(param_name, "wan_route_x") == 0) {
		if (fake->ap_mode_missing) {
			errno = ENOENT;
			*value = NULL;
			return 0;
		}
		snprintf(fake->cache, sizeof(fake->cache), "%s",
			 fake->ap_mode_value ? "IP_Bridged" : "IP_Routed");
	} else {
		errno = ENOENT;
		*value = NULL;
		return 0;
	}

	*value = fake->cache;
	return 1;
}

static int
fake_probe_end(void *context)
{
	struct fake_probe_transaction *fake =
		(struct fake_probe_transaction *)context;

	assert(fake != NULL);
	fake->end_calls++;
	fake->active = 0;
	if (fake->end_errno != 0) {
		errno = fake->end_errno;
		return -1;
	}
	return 0;
}

static void
fake_probe_reset(struct fake_probe_transaction *fake)
{
	memset(fake, 0, sizeof(*fake));
	fake->fail_get_call = -1;
	fake->malformed_port_index = -1;
	fake->poll_mode_value = 1;
	fake->ap_mode_value = 0;
}

static void
build_probe_keys(char address_keys[6][16], char port_keys[6][16],
		 const char *address_ptrs[6], const char *port_ptrs[6])
{
	unsigned int i;

	for (i = 0; i < 6U; ++i) {
		snprintf(address_keys[i], 16, "di_addr%u", i);
		snprintf(port_keys[i], 16, "di_port%u", i);
		address_ptrs[i] = address_keys[i];
		port_ptrs[i] = port_keys[i];
	}
}

static void
test_probe_settings_share_one_generation_across_all_hosts_poll_mode_and_ap_mode(void)
{
	struct fake_probe_transaction fake;
	char address_keys[6][16], port_keys[6][16];
	const char *address_ptrs[6], *port_ptrs[6];
	char addresses[6][16];
	int ports[6], poll_mode, ap_mode;
	unsigned int i;

	fake_probe_reset(&fake);
	fake.ap_mode_value = 1;
	build_probe_keys(address_keys, port_keys, address_ptrs, port_ptrs);
	assert(detect_internet_read_probe_settings(
		fake_probe_get, fake_probe_begin, fake_probe_end, &fake,
		address_ptrs, port_ptrs, 6U, "di_poll_mode", "wan_route_x",
		addresses, ports, &poll_mode, &ap_mode) == 0);
	assert(fake.begin_calls == 1);
	assert(fake.end_calls == 1);
	assert(fake.get_calls == 14);
	assert(!fake.active);
	assert(poll_mode == 1);
	assert(ap_mode == 1);
	for (i = 0; i < 6U; ++i) {
		char expected_address[16];
		snprintf(expected_address, sizeof(expected_address),
			 "192.0.2.%u", 10U + i);
		assert(strcmp(addresses[i], expected_address) == 0);
		assert(ports[i] == 5010 + (int)i);
	}
}

static void
test_probe_settings_keep_legacy_port_and_poll_fallbacks(void)
{
	struct fake_probe_transaction fake;
	char address_keys[6][16], port_keys[6][16];
	const char *address_ptrs[6], *port_ptrs[6];
	char addresses[6][16];
	int ports[6], poll_mode, ap_mode;

	fake_probe_reset(&fake);
	fake.malformed_port_index = 2;
	fake.poll_mode_value = 9;
	build_probe_keys(address_keys, port_keys, address_ptrs, port_ptrs);
	assert(detect_internet_read_probe_settings(
		fake_probe_get, fake_probe_begin, fake_probe_end, &fake,
		address_ptrs, port_ptrs, 6U, "di_poll_mode", "wan_route_x",
		addresses, ports, &poll_mode, &ap_mode) == 0);
	assert(ports[2] == 53);
	assert(poll_mode == 0);
}

static void
test_probe_snapshot_ap_mode_failure_closes_and_invalidates_all_hosts(void)
{
	struct fake_probe_transaction fake;
	char address_keys[6][16], port_keys[6][16];
	const char *address_ptrs[6], *port_ptrs[6];
	char addresses[6][16];
	int ports[6], poll_mode, ap_mode;
	unsigned int i;

	fake_probe_reset(&fake);
	fake.fail_get_call = 13; /* wan_route_x follows endpoints and poll mode. */
	build_probe_keys(address_keys, port_keys, address_ptrs, port_ptrs);
	memset(addresses, 'x', sizeof(addresses));
	memset(ports, 0x7f, sizeof(ports));
	poll_mode = 1;
	ap_mode = 1;
	assert(detect_internet_read_probe_settings(
		fake_probe_get, fake_probe_begin, fake_probe_end, &fake,
		address_ptrs, port_ptrs, 6U, "di_poll_mode", "wan_route_x",
		addresses, ports, &poll_mode, &ap_mode) == EIO);
	assert(fake.begin_calls == 1 && fake.end_calls == 1);
	assert(fake.get_calls == 14 && !fake.active);
	assert(poll_mode == 0 && ap_mode == 0);
	for (i = 0; i < 6U; ++i) {
		assert(addresses[i][0] == '\0');
		assert(ports[i] == 0);
	}
}

static void
test_probe_snapshot_missing_ap_mode_preserves_router_default(void)
{
	struct fake_probe_transaction fake;
	char address_keys[6][16], port_keys[6][16];
	const char *address_ptrs[6], *port_ptrs[6];
	char addresses[6][16];
	int ports[6], poll_mode, ap_mode;

	fake_probe_reset(&fake);
	fake.ap_mode_missing = 1;
	build_probe_keys(address_keys, port_keys, address_ptrs, port_ptrs);
	assert(detect_internet_read_probe_settings(
		fake_probe_get, fake_probe_begin, fake_probe_end, &fake,
		address_ptrs, port_ptrs, 6U, "di_poll_mode", "wan_route_x",
		addresses, ports, &poll_mode, &ap_mode) == 0);
	assert(fake.begin_calls == 1 && fake.end_calls == 1);
	assert(fake.get_calls == 14 && !fake.active);
	assert(ap_mode == 0);
}

static void
test_probe_snapshot_read_failure_closes_and_invalidates_all_hosts(void)
{
	struct fake_probe_transaction fake;
	char address_keys[6][16], port_keys[6][16];
	const char *address_ptrs[6], *port_ptrs[6];
	char addresses[6][16];
	int ports[6], poll_mode, ap_mode;
	unsigned int i;

	fake_probe_reset(&fake);
	fake.fail_get_call = 3;
	build_probe_keys(address_keys, port_keys, address_ptrs, port_ptrs);
	memset(addresses, 'x', sizeof(addresses));
	memset(ports, 0x7f, sizeof(ports));
	poll_mode = 1;
	assert(detect_internet_read_probe_settings(
		fake_probe_get, fake_probe_begin, fake_probe_end, &fake,
		address_ptrs, port_ptrs, 6U, "di_poll_mode", "wan_route_x",
		addresses, ports, &poll_mode, &ap_mode) == EIO);
	assert(fake.begin_calls == 1);
	assert(fake.end_calls == 1);
	assert(fake.get_calls == 4);
	assert(!fake.active);
	assert(poll_mode == 0);
	for (i = 0; i < 6U; ++i) {
		assert(addresses[i][0] == '\0');
		assert(ports[i] == 0);
	}
}

static void
test_probe_snapshot_close_failure_invalidates_complete_candidate(void)
{
	struct fake_probe_transaction fake;
	char address_keys[6][16], port_keys[6][16];
	const char *address_ptrs[6], *port_ptrs[6];
	char addresses[6][16];
	int ports[6], poll_mode, ap_mode;
	unsigned int i;

	fake_probe_reset(&fake);
	fake.end_errno = EBUSY;
	build_probe_keys(address_keys, port_keys, address_ptrs, port_ptrs);
	assert(detect_internet_read_probe_settings(
		fake_probe_get, fake_probe_begin, fake_probe_end, &fake,
		address_ptrs, port_ptrs, 6U, "di_poll_mode", "wan_route_x",
		addresses, ports, &poll_mode, &ap_mode) == EBUSY);
	assert(fake.begin_calls == 1);
	assert(fake.end_calls == 1);
	assert(fake.get_calls == 14);
	assert(poll_mode == 0);
	assert(ap_mode == 0);
	for (i = 0; i < 6U; ++i) {
		assert(addresses[i][0] == '\0');
		assert(ports[i] == 0);
	}
}

static void
test_probe_snapshot_begin_failure_performs_no_reads(void)
{
	struct fake_probe_transaction fake;
	char address_keys[6][16], port_keys[6][16];
	const char *address_ptrs[6], *port_ptrs[6];
	char addresses[6][16];
	int ports[6], poll_mode, ap_mode;

	fake_probe_reset(&fake);
	fake.begin_errno = EACCES;
	build_probe_keys(address_keys, port_keys, address_ptrs, port_ptrs);
	assert(detect_internet_read_probe_settings(
		fake_probe_get, fake_probe_begin, fake_probe_end, &fake,
		address_ptrs, port_ptrs, 6U, "di_poll_mode", "wan_route_x",
		addresses, ports, &poll_mode, &ap_mode) == EACCES);
	assert(fake.begin_calls == 1);
	assert(fake.end_calls == 0);
	assert(fake.get_calls == 0);
	assert(poll_mode == 0);
	assert(ap_mode == 0);
}

static void
test_probe_snapshot_invalid_key_clears_every_output(void)
{
	struct fake_probe_transaction fake;
	char address_keys[6][16], port_keys[6][16];
	const char *address_ptrs[6], *port_ptrs[6];
	char addresses[6][16];
	int ports[6], poll_mode, ap_mode;
	unsigned int i;

	fake_probe_reset(&fake);
	build_probe_keys(address_keys, port_keys, address_ptrs, port_ptrs);
	address_ptrs[2] = NULL;
	memset(addresses, 'x', sizeof(addresses));
	memset(ports, 0x7f, sizeof(ports));
	poll_mode = 1;
	ap_mode = 1;
	assert(detect_internet_read_probe_settings(
		fake_probe_get, fake_probe_begin, fake_probe_end, &fake,
		address_ptrs, port_ptrs, 6U, "di_poll_mode", "wan_route_x",
		addresses, ports, &poll_mode, &ap_mode) == EINVAL);
	assert(fake.begin_calls == 0);
	assert(fake.end_calls == 0);
	assert(fake.get_calls == 0);
	assert(poll_mode == 0);
	assert(ap_mode == 0);
	for (i = 0; i < 6U; ++i) {
		assert(addresses[i][0] == '\0');
		assert(ports[i] == 0);
	}
}

int
main(void)
{
	test_endpoint_address_survives_port_cache_reuse();
	test_missing_endpoint_uses_legacy_empty_address_and_default_port();
	test_invalid_or_out_of_range_port_uses_legacy_default();
	test_address_backend_error_is_not_treated_as_missing_host();
	test_port_backend_error_invalidates_entire_endpoint();
	test_oversized_address_fails_without_truncation();
	test_runtime_integer_backend_error_is_not_replaced_by_default();
	test_poll_mode_uses_legacy_range_fallback();
	test_select_fdset_bounds_before_fd_set();
	test_select_retries_only_non_pause_interruptions();
	test_connect_eintr_restarts_on_fresh_socket_with_budget();
	test_connect_failure_errno_survives_socket_close();
	test_ap_mode_backend_failure_defers_snapshot_commit();
	test_invalid_policy_arguments_fail_closed();
	test_probe_settings_share_one_generation_across_all_hosts_poll_mode_and_ap_mode();
	test_probe_settings_keep_legacy_port_and_poll_fallbacks();
	test_probe_snapshot_ap_mode_failure_closes_and_invalidates_all_hosts();
	test_probe_snapshot_missing_ap_mode_preserves_router_default();
	test_probe_snapshot_read_failure_closes_and_invalidates_all_hosts();
	test_probe_snapshot_close_failure_invalidates_complete_candidate();
	test_probe_snapshot_begin_failure_performs_no_reads();
	test_probe_snapshot_invalid_key_clears_every_output();
	puts("detect_internet checked endpoint and transactional snapshot policy: PASS");
	return 0;
}
