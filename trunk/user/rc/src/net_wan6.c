/*
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License as
 * published by the Free Software Foundation; either version 2 of
 * the License, or (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 59 Temple Place, Suite 330, Boston,
 * MA 02111-1307 USA
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <arpa/inet.h>
#include <errno.h>
#include <time.h>
#include <unistd.h>
#include <signal.h>
#include <netinet/in.h>
#include <net/route.h>
#include <net/ethernet.h>
#include <net/if.h>

#include "rc.h"
#include "service_start_status.h"
#include "route_status_policy.h"
#include "wan6_teardown_policy.h"
#include "wan_ipv6_service_policy.h"
#include "wan6_startup_snapshot_policy.h"
#include "wan6_identity_policy.h"
#include "lan6_host_address_text_policy.h"
#include "wan_ipv4_endpoint_policy.h"
#include "wan6_native_route_policy.h"
#include "wan_nvram_status_policy.h"
#include "dhcp_lease_policy.h"
#include <dhcp6c_duid_file_policy.h>
#include "dhcp6c_config_file.h"
#include "wan6_dns_policy.h"
#include "wan6_address_policy.h"
#include "wan_ifname_policy.h"
#include "wan6_sixrd_prefix_policy.h"
#include "wan6_sixrd_option_policy.h"
#include "wan6_sixrd_renew_policy.h"
#include "wan6_dhcp_flags_policy.h"
#include "wan6_dhcp_callback_snapshot_policy.h"
#include "dhcp6c_callback_generation_policy.h"
#include "detached_daemon_start_policy.h"
#include <process_inventory.h>
#include "service_wait_policy.h"

#if defined (USE_IPV6)

/*
 * Convert eval()'s child wait status into an errno-style operation result.
 * Positive child exit codes are not errno values; only a captured syscall
 * errno is retained, otherwise use EIO.
 */
static int
wan6_eval_result_status(int status)
{
	return rc_service_eval_failure_errno(status, errno);
}

#define WAN6_EVAL_STATUS(operation) (errno = 0, wan6_eval_result_status(operation))

#define DHCP6C_CALLBACK_STATE_FILE "/tmp/dhcp6c-callback.state"
#define DHCP6C_CALLBACK_GENERATION_ENV "DHCP6C_CALLBACK_GENERATION"
#define DHCP6C_CALLBACK_IFNAME_ENV "DHCP6C_CALLBACK_IFNAME"

/* Set while a generation transition is unconfirmed and callbacks must be rejected. */
static int dhcp6c_callback_session_poisoned;
static int dhcp6c_callback_session_retained_fd = -1;
static unsigned long dhcp6c_callback_session_retained_generation;

static int
wan6_snapshot_transaction_begin(void *context)
{
	return nvram_transaction_begin((struct nvram_transaction *)context);
}

static int
wan6_snapshot_transaction_get(void *context, const char *param_name,
			      char **value)
{
	if (!context || !param_name || !value) {
		errno = EINVAL;
		return -1;
	}
	return nvram_transaction_get((struct nvram_transaction *)context,
				     param_name, value);
}

static int
wan6_snapshot_transaction_end(void *context)
{
	return nvram_transaction_end((struct nvram_transaction *)context);
}

/*
 * The exported DHCPv6 start API uses the same transaction boundary as
 * wan6_up(): the service flags, exact DNS selector and DUID/IAID MAC must
 * belong to one NVRAM generation. Always close the transaction and discard
 * the candidate if either the read or close fails.
 */
static int
wan6_read_dhcp_startup_values_snapshot(
	struct wan6_dhcp_startup_values *snapshot)
{
	struct nvram_transaction transaction;
	int api_result, saved_errno, status, end_status;

	if (!snapshot)
		return EINVAL;
	memset(snapshot, 0, sizeof(*snapshot));
	errno = 0;
	api_result = wan6_snapshot_transaction_begin(&transaction);
	saved_errno = errno;
	status = rc_wan_nvram_write_status(api_result, saved_errno);
	if (status != 0)
		return status;

	status = wan6_dhcp_startup_values_read_with(
		wan6_snapshot_transaction_get, &transaction, snapshot);
	errno = 0;
	api_result = wan6_snapshot_transaction_end(&transaction);
	saved_errno = errno;
	end_status = rc_wan_nvram_write_status(api_result, saved_errno);
	if (status == 0)
		status = end_status;
	if (status != 0)
		memset(snapshot, 0, sizeof(*snapshot));
	return status;
}

static int
wan6_read_dhcp_callback_snapshot(
	struct wan6_dhcp_callback_snapshot *snapshot,
	int include_dns_settings)
{
	static const char *const service_names[] = {
		"static", "dhcp6", "6in4", "6to4", "6rd"
	};
	struct nvram_transaction transaction;

	return wan6_dhcp_callback_snapshot_read_with(
		service_names,
		(unsigned int)(sizeof(service_names) / sizeof(service_names[0])),
		IPV6_DISABLED, IPV6_NATIVE_STATIC, IPV6_NATIVE_DHCP6,
		include_dns_settings, wan6_snapshot_transaction_begin, wan6_snapshot_transaction_get,
		wan6_snapshot_transaction_end, &transaction, snapshot);
}

static int
dhcp6c_callback_session_advance(int fd, unsigned long *generation,
				int *retain_lock)
{
	int status, operation_errno, marker_errno;

	if (fd < 0 || !generation || !retain_lock) {
		errno = EINVAL;
		return -1;
	}
	*retain_lock = 0;

	/*
	 * Fence queued callbacks before attempting the new token. If this
	 * process exits during/after a failed write, the persistent marker still
	 * prevents callbacks from validating the previous generation.
	 */
	if (dhcp6c_callback_session_lock_mark_poisoned(fd, 1) != 0) {
		marker_errno = errno > 0 ? errno : EIO;
		logmessage("DHCPv6 WAN Client",
			   "cannot persist callback poison marker before generation change (errno=%d); holding lock until retry succeeds",
			   marker_errno);
		while (dhcp6c_callback_session_lock_mark_poisoned(fd, 1) != 0)
			sleep(1);
	}

	status = dhcp6c_callback_session_advance_with(
		DHCP6C_CALLBACK_STATE_FILE, fd, generation,
		dhcp6c_callback_session_write, retain_lock);
	operation_errno = status != 0 ? (errno > 0 ? errno : EIO) : 0;

	if (status == 0 &&
	    dhcp6c_callback_session_lock_mark_poisoned(fd, 0) != 0) {
		operation_errno = errno > 0 ? errno : EIO;
		status = -1;
		*retain_lock = 1;
	}

	if (*retain_lock) {
		/*
		 * A failed transition keeps both the prior token and this marker.
		 * Retry the marker write while retaining the stable lock; an
		 * unconfirmed poison state must never be exposed to queued callbacks.
		 */
		if (dhcp6c_callback_session_lock_mark_poisoned(fd, 1) != 0) {
			marker_errno = errno > 0 ? errno : EIO;
			logmessage("DHCPv6 WAN Client",
				   "cannot persist callback poison marker (errno=%d); holding lock until retry succeeds",
				   marker_errno);
			while (dhcp6c_callback_session_lock_mark_poisoned(fd, 1) != 0)
				sleep(1);
		}
		dhcp6c_callback_session_poisoned = 1;
		dhcp6c_callback_session_retained_fd = fd;
		dhcp6c_callback_session_retained_generation = *generation;
	} else {
		dhcp6c_callback_session_poisoned = 0;
		if (fd == dhcp6c_callback_session_retained_fd)
			dhcp6c_callback_session_retained_generation = *generation;
	}
	if (status != 0)
		errno = operation_errno;
	else
		errno = 0;
	return status;
}

/*
 * Reuse the owner descriptor while a failed generation transition has poisoned the
 * session. Opening and closing another descriptor for the same inode can
 * release all process-associated fcntl locks, even when the original owner
 * descriptor is still open.
 */
static int
dhcp6c_callback_session_lock_owner(unsigned long *generation, int allow_empty)
{
	return dhcp6c_callback_session_owner_lock_with(
		dhcp6c_callback_session_retained_fd,
		dhcp6c_callback_session_retained_generation,
		dhcp6c_callback_session_poisoned, DHCP6C_CALLBACK_STATE_FILE,
		generation, allow_empty, dhcp6c_callback_session_lock);
}

static int
dhcp6c_callback_session_unlock_safe(int fd)
{
	/*
	 * fcntl record locks are process-associated. A callback handled in this
	 * same RC process could otherwise reacquire its own retained lock and
	 * accept the old token. Keep refusing local release until a later
	 * successful generation publication clears the poison.
	 */
	int status;

	if (dhcp6c_callback_session_poisoned) {
		errno = EBUSY;
		return -1;
	}
	status = dhcp6c_callback_session_unlock(fd);
	if (fd == dhcp6c_callback_session_retained_fd) {
		dhcp6c_callback_session_retained_fd = -1;
		dhcp6c_callback_session_retained_generation = 0UL;
	}
	return status;
}

/*
 * Read all values that select and configure this WAN IPv6 activation under
 * one NVRAM transaction, before any service state is changed.
 */
static int
wan6_read_startup_snapshot(int unit, struct wan6_startup_snapshot *snapshot)
{
	static const char *const service_names[] = {
		"static", "dhcp6", "6in4", "6to4", "6rd"
	};
	struct nvram_transaction transaction;
	return wan6_startup_snapshot_read_with(
		unit, service_names,
		(unsigned int)(sizeof(service_names) / sizeof(service_names[0])),
		IPV6_DISABLED, IPV6_NATIVE_STATIC,
		IPV6_NATIVE_STATIC, IPV6_NATIVE_DHCP6,
		IPV6_6IN4, IPV6_6TO4, IPV6_6RD,
		wan6_snapshot_transaction_begin, wan6_snapshot_transaction_get,
		wan6_snapshot_transaction_end, &transaction, snapshot);
}

static int
format_ipv4_literal(const char *input, char *output, size_t output_size)
{
	struct in_addr addr;

	if (!input || !*input || !output || output_size < INET_ADDRSTRLEN ||
	    inet_pton(AF_INET, input, &addr) != 1 ||
	    !wan_ipv4_address_is_usable_unicast(&addr))
		return -1;

	return inet_ntop(AF_INET, &addr, output, output_size) ? 0 : -1;
}

static int
wan6_sixrd_ipv4_literal_is_valid(const char *candidate)
{
	char normalized[INET_ADDRSTRLEN];

	return format_ipv4_literal(candidate, normalized, sizeof(normalized)) == 0;
}

static int
format_ipv6_literal(const char *input, char *output, size_t output_size,
		    int allow_prefix)
{
	struct in6_addr addr;
	char addr_text[INET6_ADDRSTRLEN];
	const char *slash;
	int prefix_len, written;

	if (!input || !*input || !output || output_size == 0)
		return -1;

	slash = strchr(input, '/');
	if (slash && !allow_prefix)
		return -1;

	prefix_len = ipv6_from_string(input, &addr);
	if (prefix_len < 0 ||
	    !wan6_address_is_usable_unicast(&addr) ||
	    !inet_ntop(AF_INET6, &addr, addr_text, sizeof(addr_text)))
		return -1;

	if (slash)
		written = snprintf(output, output_size, "%s/%d", addr_text, prefix_len);
	else
		written = snprintf(output, output_size, "%s", addr_text);

	return (written < 0 || (size_t)written >= output_size) ? -1 : 0;
}

static int
build_dns6_value(const struct wan6_startup_snapshot *snapshot,
		 char *dns6s, size_t dns6_size)
{
	int status, written;
	unsigned int i;

	if (!snapshot || !dns6s || dns6_size == 0)
		return EINVAL;
	dns6s[0] = '\0';
	if (snapshot->dns_static != 1)
		return 0;

	for (i = 0; i < WAN6_STARTUP_DNS_VALUE_COUNT; ++i) {
		status = wan6_dns_validate_static_server(snapshot->dns_servers[i]);
		if (status != 0)
			return status;
	}

	written = snprintf(dns6s, dns6_size, "%s %s %s",
			   snapshot->dns_servers[0], snapshot->dns_servers[1],
			   snapshot->dns_servers[2]);
	if (written < 0 || (size_t)written >= dns6_size) {
		dns6s[0] = '\0';
		return ENAMETOOLONG;
	}
	trim_r(dns6s);
	return 0;
}

static int
publish_dns6_var_status(const struct wan6_startup_snapshot *snapshot)
{
	char dns6s[INET6_ADDRSTRLEN * 3 + 4];
	int status;

	status = build_dns6_value(snapshot, dns6s, sizeof(dns6s));
	if (status != 0)
		return status;
	return set_wan_unit_value_status(0, "dns6", dns6s);
}

static int
wan6_set_runtime_value_status(void *context, const char *param_name,
			      const char *value)
{
	(void)context;
	return set_wan_unit_value_status(0, param_name, value);
}

static int
wan6_sit_route4_delete(void *context, const char *ifname,
		       const char *endpoint, const char *gateway)
{
	(void)context;
	return route_del((char *)ifname, 0, (char *)endpoint,
			 (char *)wan6_sit_route4_gateway_argument(gateway),
			 "255.255.255.255");
}

static int
wan6_sit_route4_clear_record(void *context, int unit)
{
	(void)context;
	return set_wan_unit_value_status(unit, "sit_route4", "");
}

static int
wan6_sit_route4_cleanup(int unit)
{
	char record[WAN6_SIT_ROUTE4_RECORD_SIZE] = {0};
	int status;

	errno = 0;
	status = get_wan_unit_value_copy_status(
		unit, "sit_route4", record, sizeof(record));
	if (status != 0) {
		errno = status > 0 ? status : (errno > 0 ? errno : EIO);
		return status;
	}
	errno = 0;
	return wan6_sit_route4_cleanup_record(
		unit, record, wan6_sit_route4_delete,
		wan6_sit_route4_clear_record, NULL);
}

static int
wan6_sit_route4_publish(int unit, const char *ifname,
			const char *endpoint, const char *gateway)
{
	char record[WAN6_SIT_ROUTE4_RECORD_SIZE];
	int status;

	status = wan6_sit_route4_record_format(
		ifname, endpoint, gateway, record, sizeof(record));
	if (status != 0)
		return status;
	return set_wan_unit_value_status(unit, "sit_route4", record);
}

int reset_wan6_vars_status(void)
{
	struct in6_addr addr6;
	char addr6s[INET6_ADDRSTRLEN + 5] = {0};
	char dns6s[INET6_ADDRSTRLEN * 3 + 4] = {0};
	static const char *const service_names[] = {
		"static", "dhcp6", "6in4", "6to4", "6rd"
	};
	struct wan6_runtime_reset_snapshot snapshot;
	struct nvram_transaction transaction;
	struct rc_wan_nvram_value reset_values[7];
	unsigned int i;
	int status, written;

	status = wan6_sit_route4_cleanup(0);
	if (status != 0)
		return status;

	status = wan6_runtime_reset_snapshot_read_with(
		service_names,
		(unsigned int)(sizeof(service_names) / sizeof(service_names[0])),
		IPV6_DISABLED, IPV6_NATIVE_STATIC,
		IPV6_NATIVE_STATIC, IPV6_NATIVE_DHCP6,
		IPV6_6IN4, IPV6_6TO4, IPV6_6RD,
		wan6_snapshot_transaction_begin, wan6_snapshot_transaction_get,
		wan6_snapshot_transaction_end, &transaction, &snapshot);
	if (status != 0)
		return status;

	if (snapshot.address_static == 1 &&
	    snapshot.wan_size6 >= 0 && snapshot.wan_size6 <= 128 &&
	    snapshot.wan_addr6[0]) {
		memset(&addr6, 0, sizeof(addr6));
		if (ipv6_from_string(snapshot.wan_addr6, &addr6) >= 0 &&
		    inet_ntop(AF_INET6, &addr6, addr6s, INET6_ADDRSTRLEN) &&
		    snapshot.wan_size6 > 0 && snapshot.wan_size6 < 128) {
			snprintf(addr6s + strlen(addr6s),
				 sizeof(addr6s) - strlen(addr6s), "/%d",
				 snapshot.wan_size6);
		}
	}

	if (snapshot.dns_static == 1) {
		for (i = 0; i < WAN6_DNS_CONFIG_VALUE_COUNT; ++i) {
			status = wan6_dns_validate_static_server(
				snapshot.dns_servers[i]);
			if (status != 0)
				return status;
		}

		written = snprintf(dns6s, sizeof(dns6s), "%s %s %s",
				   snapshot.dns_servers[0],
				   snapshot.dns_servers[1],
				   snapshot.dns_servers[2]);
		if (written < 0 || (size_t)written >= sizeof(dns6s))
			return ENAMETOOLONG;
		trim_r(dns6s);
	}

	/*
	 * Clear the old interface identity last. All configuration published
	 * below is now derived from one checked NVRAM generation.
	 */
	reset_values[0].param_name = "addr6";
	reset_values[0].value = addr6s;
	reset_values[1].param_name = "gate6";
	reset_values[1].value = snapshot.wan_gate6;
	reset_values[2].param_name = "6rd_relay";
	reset_values[2].value = snapshot.relay6;
	reset_values[3].param_name = "6rd_size";
	reset_values[3].value = snapshot.size6;
	reset_values[4].param_name = "dns6";
	reset_values[4].value = dns6s;
	reset_values[5].param_name = "ifname6";
	reset_values[5].value = "";
	reset_values[6].param_name = "sit_route4";
	reset_values[6].value = "";

	return rc_wan_nvram_set_required_values(
		reset_values, 7, wan6_set_runtime_value_status, NULL);
}

int
reset_wan6_vars(void)
{
	int status = reset_wan6_vars_status();

	if (status != 0)
		logmessage("WAN IPv6",
			   "failed to reset IPv6 runtime configuration (status=%d)",
			   status);
	return status;
}

static int
wan6_read_nvram_match_status(const char *param_name, const char *expected,
			     int *matches)
{
	char *value = NULL;
	int api_result, saved_errno, status;

	if (!param_name || !param_name[0] || !expected || !matches)
		return EINVAL;
	*matches = 0;

	errno = 0;
	api_result = nvram_get_checked(param_name, &value);
	saved_errno = errno;
	status = rc_wan_nvram_read_status(api_result, saved_errno);
	if (status != 0)
		return status;
	if (api_result == 0)
		value = "";

	return rc_wan_nvram_match_status(0, value, expected, matches);
}

static int
wan6_read_service_flag_snapshot(
	int flag_service_type, const char *flag_name,
	struct wan6_service_flag_snapshot *snapshot)
{
	static const char *const service_names[] = {
		"static", "dhcp6", "6in4", "6to4", "6rd"
	};
	struct nvram_transaction transaction;

	return wan6_service_flag_snapshot_read_with(
		service_names,
		(unsigned int)(sizeof(service_names) / sizeof(service_names[0])),
		IPV6_DISABLED, IPV6_NATIVE_STATIC, flag_service_type,
		flag_name, "0", wan6_snapshot_transaction_begin,
		wan6_snapshot_transaction_get, wan6_snapshot_transaction_end,
		&transaction, snapshot);
}

int
is_wan_addr6_static_status(int *is_static)
{
	struct wan6_service_flag_snapshot snapshot;
	int status;

	if (!is_static)
		return EINVAL;
	*is_static = -1;
	status = wan6_read_service_flag_snapshot(
		IPV6_6RD, "ip6_6rd_dhcp", &snapshot);
	return wan_ipv6_service_addr_static_status(
		status, snapshot.ipv6_type, IPV6_DISABLED, IPV6_NATIVE_STATIC,
		IPV6_NATIVE_DHCP6, IPV6_6IN4, IPV6_6TO4, IPV6_6RD,
		status, snapshot.flag_matches, is_static);
}

int
is_wan_dns6_static_status(int *is_static)
{
	struct wan6_service_flag_snapshot snapshot;
	int status;

	if (!is_static)
		return EINVAL;
	*is_static = -1;
	status = wan6_read_service_flag_snapshot(
		IPV6_NATIVE_DHCP6, "ip6_dns_auto", &snapshot);
	return wan_ipv6_service_dns_static_status(
		status, snapshot.ipv6_type, IPV6_DISABLED, IPV6_NATIVE_STATIC,
		IPV6_NATIVE_DHCP6, IPV6_6IN4, IPV6_6TO4, IPV6_6RD,
		status, snapshot.flag_matches, is_static);
}

int
is_wan_ipv6_type_sit_status(int *is_sit)
{
	int ipv6_type, status;

	if (!is_sit)
		return EINVAL;
	*is_sit = -1;
	status = get_ipv6_type_status(&ipv6_type);
	return wan_ipv6_service_is_sit_status(
		status, ipv6_type, IPV6_DISABLED, IPV6_6IN4,
		IPV6_6TO4, IPV6_6RD, is_sit);
}

/* Compatibility wrappers: state-changing callers use the status APIs above. */
int
is_wan_addr6_static(void)
{
	int is_static = -1;
	int status = is_wan_addr6_static_status(&is_static);

	if (status != 0) {
		errno = status;
		return -1;
	}
	return is_static;
}

int
is_wan_dns6_static(void)
{
	int is_static = -1;
	int status = is_wan_dns6_static_status(&is_static);

	if (status != 0) {
		errno = status;
		return -1;
	}
	return is_static;
}

int
is_wan_ipv6_type_sit(void)
{
	int is_sit = -1;
	int status = is_wan_ipv6_type_sit_status(&is_sit);

	if (status != 0) {
		errno = status;
		return -1;
	}
	return is_sit;
}

int
is_wan_ipv6_if_ppp_status(int *is_ppp)
{
	char *value = NULL;
	int api_result, saved_errno;

	if (!is_ppp)
		return EINVAL;
	*is_ppp = -1;
	errno = 0;
	api_result = nvram_get_checked("ip6_wan_if", &value);
	saved_errno = errno;
	return rc_wan_nvram_ipv6_if_ppp_status(
		api_result, saved_errno, value, is_ppp);
}

/* Compatibility wrapper: unknown interface identity is treated as PPP. */
int is_wan_ipv6_if_ppp(void)
{
	int is_ppp = 1;
	int status = is_wan_ipv6_if_ppp_status(&is_ppp);

	if (status != 0) {
		errno = status;
		return 1;
	}
	return is_ppp;
}

#define WAN6_6RD_SNAPSHOT_COUNT 3
#define WAN6_6RD_SNAPSHOT_VALUE_MAX 128

static int
wan6_dhcp_nvram_transaction_set(void *context, const char *name,
				const char *value)
{
	struct nvram_transaction *transaction =
		(struct nvram_transaction *)context;
	int result, saved_errno;

	if (!transaction || !name || !value)
		return EINVAL;
	errno = 0;
	result = nvram_transaction_set(transaction, name, (char *)value, 1);
	saved_errno = errno;
	return rc_wan_nvram_write_status(result, saved_errno);
}

static int
wan6_dhcp_nvram_transaction_get_value(void *context, const char *name,
				      const char **value)
{
	struct nvram_transaction *transaction =
		(struct nvram_transaction *)context;
	char *stored_value = NULL;
	int api_result, saved_errno;

	if (!transaction || !name || !name[0] || !value)
		return EINVAL;
	*value = NULL;
	errno = 0;
	api_result = nvram_transaction_get(transaction, name, &stored_value);
	saved_errno = errno;
	if (api_result < 0)
		return saved_errno > 0 ? saved_errno : EIO;
	if (api_result == 0) {
		*value = "";
		return 0;
	}
	if (api_result != 1 || !stored_value)
		return EIO;
	*value = stored_value;
	return 0;
}

static int
wan6_restore_6rd_values(
	const struct dhcp_lease_nvram_value *values,
	const char *const *expected_current_values, int *rollback_status)
{
	struct nvram_transaction transaction;
	int status, end_status, restore_attempted = 0, restore_status = 0;

	if (rollback_status)
		*rollback_status = 0;
	if (!values || !expected_current_values)
		return EINVAL;
	errno = 0;
	if (nvram_transaction_begin(&transaction) != 0) {
		status = errno ? errno : EIO;
		if (rollback_status)
			*rollback_status = status;
		return status;
	}

	/* Do not overwrite a newer 6rd DHCP tuple committed after publication. */
	status = dhcp_lease_nvram_restore_if_current(
		values, WAN6_6RD_SNAPSHOT_COUNT, expected_current_values,
		wan6_dhcp_nvram_transaction_get_value,
		wan6_dhcp_nvram_transaction_set, &transaction,
		&restore_attempted, &restore_status);
	if (status != 0 && restore_status == 0)
		restore_status = status;
	errno = 0;
	if (nvram_transaction_end(&transaction) != 0) {
		end_status = errno ? errno : EIO;
		if (status == 0)
			status = end_status;
		if (restore_status == 0)
			restore_status = end_status;
	}
	if (rollback_status)
		*rollback_status = restore_status;
	return status;
}

/*
 * Snapshot and publish all DHCP-provided 6rd fields under one NVRAM lock.
 * If any setter or the transaction close fails, restore the complete old
 * tuple under a fresh lock before returning the original publication error.
 */
static int
wan6_publish_6rd_snapshot(const char *prefix, const char *addr6,
			  const char *size4, const char *relay4,
			  int *rollback_status)
{
	static const char *const service_names[] = {
		"static", "dhcp6", "6in4", "6to4", "6rd"
	};
	static const char *const suffixes[WAN6_6RD_SNAPSHOT_COUNT] = {
		"addr6", "6rd_size", "6rd_relay"
	};
	const char *new_values[WAN6_6RD_SNAPSHOT_COUNT];
	char names[WAN6_6RD_SNAPSHOT_COUNT][64];
	char previous_values[WAN6_6RD_SNAPSHOT_COUNT]
		[WAN6_6RD_SNAPSHOT_VALUE_MAX];
	char current_text[WAN6_6RD_SNAPSHOT_COUNT]
		[WAN6_6RD_SNAPSHOT_VALUE_MAX];
	const char *current_values[WAN6_6RD_SNAPSHOT_COUNT];
	struct dhcp_lease_nvram_value values[WAN6_6RD_SNAPSHOT_COUNT];
	struct nvram_transaction transaction;
	const char *service_value = NULL, *sixrd_dhcp_value = NULL;
	char *previous_value;
	size_t i;
	int ipv6_type = IPV6_DISABLED, sixrd_dhcp_disabled = 0;
	int length, read_result, saved_errno;
	int status = 0, end_status, publish_attempted = 0;
	int transaction_rollback_status = 0, snapshot_status = 0;
	int recovery_status, recovery_detail = 0;

	if (rollback_status)
		*rollback_status = 0;
	if (!prefix || !prefix[0] || !addr6 || !size4 || !relay4)
		return EINVAL;

	new_values[0] = addr6;
	new_values[1] = size4;
	new_values[2] = relay4;
	for (i = 0; i < WAN6_6RD_SNAPSHOT_COUNT; ++i) {
		length = snprintf(names[i], sizeof(names[i]), "%s%s",
				  prefix, suffixes[i]);
		if (length < 0)
			return errno ? errno : EIO;
		if ((size_t)length >= sizeof(names[i]))
			return ENAMETOOLONG;
		values[i].name = names[i];
		values[i].value = new_values[i];
		values[i].previous_value = previous_values[i];
	}

	/*
	 * The active IPv6 service and its automatic-6rd selector must be checked
	 * under the same transaction as the 6rd tuple publication. A callback
	 * captured before a service-mode change must not repopulate stale 6rd data.
	 */
	errno = 0;
	if (nvram_transaction_begin(&transaction) != 0)
		return errno ? errno : EIO;

	status = wan6_dhcp_nvram_transaction_get_value(
		&transaction, "ip6_service", &service_value);
	if (status == 0)
		status = ipv6_service_type_parse_status(
			1, 0, service_value, service_names,
			(unsigned int)(sizeof(service_names) / sizeof(service_names[0])),
			IPV6_DISABLED, IPV6_NATIVE_STATIC, &ipv6_type);
	if (status == 0 && ipv6_type == IPV6_6RD) {
		status = wan6_dhcp_nvram_transaction_get_value(
			&transaction, "ip6_6rd_dhcp", &sixrd_dhcp_value);
		if (status == 0)
			status = rc_wan_nvram_match_status(
				0, sixrd_dhcp_value, "0", &sixrd_dhcp_disabled);
	}
	if (status != 0 ||
	    !wan6_sixrd_dhcp_update_allowed(
		    ipv6_type, IPV6_6RD, sixrd_dhcp_disabled))
		goto close_transaction;

	for (i = 0; i < WAN6_6RD_SNAPSHOT_COUNT; ++i) {
		previous_value = NULL;
		errno = 0;
		read_result = nvram_transaction_get(
			&transaction, names[i], &previous_value);
		saved_errno = errno;
		status = rc_wan_nvram_read_status(read_result, saved_errno);
		if (status != 0)
			break;
		if (read_result == 0 || !previous_value)
			previous_value = "";
		status = rc_wan_nvram_copy_text(
			previous_value, previous_values[i],
			sizeof(previous_values[i]));
		if (status != 0)
			break;
	}

	if (status == 0) {
		publish_attempted = 1;
		status = dhcp_lease_nvram_publish(
			values, WAN6_6RD_SNAPSHOT_COUNT,
			wan6_dhcp_nvram_transaction_set, &transaction,
			&transaction_rollback_status);
	}
	if (publish_attempted) {
		/* Capture the exact post-compensation tuple before releasing the NVRAM lock. */
		snapshot_status = dhcp_lease_nvram_snapshot_copy(
			values, WAN6_6RD_SNAPSHOT_COUNT,
			wan6_dhcp_nvram_transaction_get_value, &transaction,
			&current_text[0][0], sizeof(current_text[0]), current_values);
	}

close_transaction:
	errno = 0;
	if (nvram_transaction_end(&transaction) != 0) {
		end_status = errno ? errno : EIO;
		if (status == 0)
			status = end_status;
		else if (transaction_rollback_status == 0)
			transaction_rollback_status = end_status;
	}

	if (publish_attempted && status != 0) {
		if (snapshot_status != 0) {
			recovery_status = snapshot_status;
			recovery_detail = transaction_rollback_status;
			logmessage("WAN IPv6",
				   "cannot snapshot failed 6rd NVRAM tuple for guarded recovery (status=%d)",
				   snapshot_status);
		} else {
			/* Restore only if the observed post-compensation tuple is unchanged. */
			recovery_status = wan6_restore_6rd_values(
				values, current_values, &recovery_detail);
		}
		transaction_rollback_status = recovery_status != 0 ?
			(recovery_detail != 0 ? recovery_detail : recovery_status) : 0;
	}
	if (rollback_status)
		*rollback_status = transaction_rollback_status;
	return status;
}

static int
wan6_read_6rd_dhcp_config_snapshot(const char *prefix,
				   char *addr6, size_t addr6_size,
				   char *size4, size_t size4_size,
				   char *relay4, size_t relay4_size)
{
	static const char *const suffixes[WAN6_6RD_SNAPSHOT_COUNT] = {
		"addr6", "6rd_size", "6rd_relay"
	};
	char names[WAN6_6RD_SNAPSHOT_COUNT][64];
	char *destinations[WAN6_6RD_SNAPSHOT_COUNT];
	size_t destination_sizes[WAN6_6RD_SNAPSHOT_COUNT];
	struct rc_wan_nvram_snapshot_field fields[WAN6_6RD_SNAPSHOT_COUNT];
	struct nvram_transaction transaction;
	unsigned int i;
	int length;

	if (!prefix || !prefix[0] || !addr6 || !addr6_size ||
	    !size4 || !size4_size || !relay4 || !relay4_size)
		return EINVAL;
	addr6[0] = '\0';
	size4[0] = '\0';
	relay4[0] = '\0';
	destinations[0] = addr6;
	destinations[1] = size4;
	destinations[2] = relay4;
	destination_sizes[0] = addr6_size;
	destination_sizes[1] = size4_size;
	destination_sizes[2] = relay4_size;

	for (i = 0; i < WAN6_6RD_SNAPSHOT_COUNT; ++i) {
		length = snprintf(names[i], sizeof(names[i]), "%s%s",
				  prefix, suffixes[i]);
		if (length < 0)
			return errno ? errno : EIO;
		if ((size_t)length >= sizeof(names[i]))
			return ENAMETOOLONG;
		fields[i].param_name = names[i];
		fields[i].destination = destinations[i];
		fields[i].destination_size = destination_sizes[i];
	}

	return rc_wan_nvram_copy_snapshot(
		fields, WAN6_6RD_SNAPSHOT_COUNT,
		wan6_snapshot_transaction_begin, wan6_snapshot_transaction_get,
		wan6_snapshot_transaction_end, &transaction);
}

static int
wan6_parse_6rd_dhcp_option(const char *env_value,
			   char *addr6, size_t addr6_size,
			   char *size4, size_t size4_size,
			   char *relay4, size_t relay4_size)
{
	int i, written;
	long ipv4_mask_len, ipv6_prefix_len;
	char ip6rd[WAN6_SIXRD_OPTION_VALUE_MAX];
	char ipv6_text[INET6_ADDRSTRLEN];
	char *value, *values[3], *end;
	struct in6_addr prefix6;

	if (!env_value || !addr6 || !addr6_size ||
	    !size4 || !size4_size || !relay4 || !relay4_size)
		return EINVAL;
	addr6[0] = '\0';
	size4[0] = '\0';
	relay4[0] = '\0';
	if (strlen(env_value) >= sizeof(ip6rd))
		return EOVERFLOW;

	snprintf(ip6rd, sizeof(ip6rd), "%s", env_value);
	value = ip6rd;
	for (i = 0; i < 3; ++i) {
		values[i] = strtok_r(i == 0 ? value : NULL,
				    " \t\r\n", &value);
		if (!values[i])
			return EINVAL;
	}
	if (!wan6_sixrd_relay_list_first_valid(
		    value, relay4, relay4_size, wan6_sixrd_ipv4_literal_is_valid))
		return EINVAL;

	for (end = values[0]; *end; ++end)
		if (*end < '0' || *end > '9')
			return EINVAL;
	errno = 0;
	ipv4_mask_len = strtol(values[0], &end, 10);
	if (errno == ERANGE || *end || ipv4_mask_len < 0 ||
	    ipv4_mask_len > 32)
		return EINVAL;

	for (end = values[1]; *end; ++end)
		if (*end < '0' || *end > '9')
			return EINVAL;
	errno = 0;
	ipv6_prefix_len = strtol(values[1], &end, 10);
	if (errno == ERANGE || *end || ipv6_prefix_len < 0 ||
	    ipv6_prefix_len > 128)
		return EINVAL;
	if (!wan6_sixrd_prefix_mapping_is_valid(
		    (int)ipv4_mask_len, (int)ipv6_prefix_len))
		return EINVAL;
	if (inet_pton(AF_INET6, values[2], &prefix6) != 1 ||
	    !wan6_sixrd_prefix_normalize_usable(
		    &prefix6, (int)ipv6_prefix_len))
		return EINVAL;
	if (!inet_ntop(AF_INET6, &prefix6, ipv6_text, sizeof(ipv6_text)))
		return errno ? errno : EIO;

	written = snprintf(addr6, addr6_size, "%s/%ld",
			   ipv6_text, ipv6_prefix_len);
	if (written < 0)
		return errno ? errno : EIO;
	if ((size_t)written >= addr6_size)
		return ENAMETOOLONG;
	written = snprintf(size4, size4_size, "%ld", ipv4_mask_len);
	if (written < 0)
		return errno ? errno : EIO;
	if ((size_t)written >= size4_size)
		return ENAMETOOLONG;

	return 0;
}

int
wan6_sixrd_dhcp_option_changed_status(const char *env_value,
				      const char *prefix, int *changed)
{
	char new_addr6[INET6_ADDRSTRLEN + 5];
	char new_size4[16];
	char new_relay4[WAN6_SIXRD_IPV4_TEXT_SIZE];
	char old_addr6[INET6_ADDRSTRLEN + 5];
	char old_size4[16];
	char old_relay4[WAN6_SIXRD_IPV4_TEXT_SIZE];
	struct wan6_service_flag_snapshot mode_snapshot;
	int status;

	if (!changed || !prefix || !prefix[0])
		return EINVAL;
	*changed = 0;
	/* The option is optional; an absent or malformed value preserves state. */
	if (!env_value || !env_value[0])
		return 0;

	status = wan6_parse_6rd_dhcp_option(
		env_value, new_addr6, sizeof(new_addr6),
		new_size4, sizeof(new_size4),
		new_relay4, sizeof(new_relay4));
	if (status == EINVAL || status == EOVERFLOW)
		return 0;
	if (status != 0)
		return status;

	status = wan6_read_service_flag_snapshot(
		IPV6_6RD, "ip6_6rd_dhcp", &mode_snapshot);
	if (status != 0)
		return status;
	if (!wan6_sixrd_dhcp_update_allowed(
		    mode_snapshot.ipv6_type, IPV6_6RD, mode_snapshot.flag_matches))
		return 0;

	status = wan6_read_6rd_dhcp_config_snapshot(
		prefix, old_addr6, sizeof(old_addr6),
		old_size4, sizeof(old_size4),
		old_relay4, sizeof(old_relay4));
	if (status != 0)
		return status;

	return wan6_sixrd_dhcp_option_changed(
		new_addr6, new_size4, new_relay4,
		old_addr6, old_size4, old_relay4, changed);
}

int
store_ip6rd_from_dhcp_status(const char *env_value, const char *prefix)
{
	char addr6[INET6_ADDRSTRLEN + 5];
	char size4[16];
	char relay4[WAN6_SIXRD_IPV4_TEXT_SIZE];
	int status, rollback_status = 0;

	/* Malformed or absent optional options remain a no-op. */
	if (!env_value || !prefix || !*prefix)
		return 0;
	status = wan6_parse_6rd_dhcp_option(
		env_value, addr6, sizeof(addr6),
		size4, sizeof(size4), relay4, sizeof(relay4));
	if (status == EINVAL || status == EOVERFLOW)
		return 0;
	if (status != 0)
		return status;

	/* The publisher rechecks service type and selector under its write lock. */
	status = wan6_publish_6rd_snapshot(
		prefix, addr6, size4, relay4, &rollback_status);
	if (status != 0)
		logmessage("WAN IPv6",
			   "failed to publish DHCP 6rd configuration (status=%d, rollback=%d)",
			   status, rollback_status);
	return status;
}

void
store_ip6rd_from_dhcp(const char *env_value, const char *prefix)
{
	(void)store_ip6rd_from_dhcp_status(env_value, prefix);
}

static int
wan6_publish_dhcp_dns_snapshot(const char *dns_value)
{
	static const char *const service_names[] = {
		"static", "dhcp6", "6in4", "6to4", "6rd"
	};
	struct nvram_transaction transaction;
	const char *service_value = NULL, *dns_auto_value = NULL;
	const char *current_dns_value = NULL;
	char dns_auto_text[WAN6_STARTUP_INTEGER_TEXT_SIZE];
	int ipv6_type = IPV6_DISABLED, dns_auto_enabled = 0;
	int status = 0, end_status, updated = 0;

	if (!dns_value)
		return -EINVAL;

	errno = 0;
	if (nvram_transaction_begin(&transaction) != 0)
		return -(errno ? errno : EIO);

	status = wan6_dhcp_nvram_transaction_get_value(
		&transaction, "ip6_service", &service_value);
	if (status == 0)
		status = ipv6_service_type_parse_status(
			1, 0, service_value, service_names,
			(unsigned int)(sizeof(service_names) / sizeof(service_names[0])),
			IPV6_DISABLED, IPV6_NATIVE_STATIC, &ipv6_type);

	if (status == 0 && ipv6_type == IPV6_NATIVE_DHCP6) {
		status = wan6_dhcp_nvram_transaction_get_value(
			&transaction, "ip6_dns_auto", &dns_auto_value);
		if (status == 0)
			status = rc_wan_nvram_copy_text(
				dns_auto_value, dns_auto_text, sizeof(dns_auto_text));
		if (status == 0)
			status = rc_wan_nvram_parse_int_value(
				dns_auto_text, &dns_auto_enabled);
		if (status == 0)
			status = wan6_dhcp_flags_validate(&dns_auto_enabled, 1U);
	}

	if (status == 0 &&
	    wan6_dns_dhcp_update_allowed(
		    ipv6_type, IPV6_NATIVE_DHCP6, dns_auto_enabled)) {
		/* Use the explicit WAN0-prefixed key targeted by the unit-0 helper. */
		status = wan6_dhcp_nvram_transaction_get_value(
			&transaction, "wan0_dns6", &current_dns_value);
		if (status == 0 &&
		    wan6_dns_update_required(current_dns_value, dns_value)) {
			status = wan6_dhcp_nvram_transaction_set(
				&transaction, "wan0_dns6", dns_value);
			if (status == 0)
				updated = 1;
		}
	}

	errno = 0;
	if (nvram_transaction_end(&transaction) != 0) {
		end_status = errno ? errno : EIO;
		if (status == 0)
			status = end_status;
	}

	return status != 0 ? -status : updated;
}

int store_wan_dns6(char *dns6_new)
{
	char dns6s[INET6_ADDRSTRLEN*3+8] = {0};
	size_t dns6_len = dns6_new ? strlen(dns6_new) : 0;
	int status;

	/* A missing option means the server withdrew its automatic DNS list. */
	if (dns6_len >= sizeof(dns6s)) {
		errno = EOVERFLOW;
		return -1;
	}
	if (dns6_len)
		memcpy(dns6s, dns6_new, dns6_len);
	status = wan6_dns_validate_server_list(dns6s);
	if (status != 0) {
		errno = status;
		logmessage("WAN IPv6",
			   "rejected malformed DHCPv6 DNS server list");
		rc_service_lifecycle_restore_errno(status);
		return -1;
	}
	trim_r(dns6s);

	status = wan6_publish_dhcp_dns_snapshot(dns6s);
	if (status < 0) {
		errno = -status;
		logmessage("WAN IPv6",
			   "failed to publish DHCPv6 DNS state (status=%d)",
			   status);
		rc_service_lifecycle_restore_errno(-status);
		return -1;
	}

	return status;
}


static int
wan6_lookup_ifaddr6_status(void *context, const char *ifname,
			   char *address, int *found)
{
	char *result;

	(void)context;
	if (!ifname || !address || !found)
		return EINVAL;

	*found = 0;
	errno = 0;
	result = get_ifaddr6(ifname, 0, address);
	if (!result)
		return errno ? errno : 0;

	*found = 1;
	return 0;
}

int
get_wan_addr6_host_status(char *p_addr6s, const char **p_host)
{
	char wan6_ifname[IFNAMSIZ] = {0};
	int status;

	if (!p_addr6s || !p_host)
		return EINVAL;
	*p_host = NULL;
	status = get_wan_unit_value_copy_status(
		0, "ifname6", wan6_ifname, sizeof(wan6_ifname));
	return wan6_identity_resolve_addr6_host(
		status, wan6_ifname, p_addr6s, p_host,
		wan6_lookup_ifaddr6_status, NULL);
}

char *get_wan_addr6_host(char *p_addr6s)
{
	const char *host = NULL;
	int status;

	status = get_wan_addr6_host_status(p_addr6s, &host);
	if (status != 0) {
		errno = status;
		return NULL;
	}
	return (char *)host;
}

static int
wan6_checked_nvram_get_callback(void *context, const char *param_name,
				char **value)
{
	(void)context;
	return nvram_get_checked(param_name, value);
}

static int
wan6_read_nvram_copy_status(const char *param_name, char *destination,
			    size_t destination_size)
{
	return rc_wan_nvram_copy_value(wan6_checked_nvram_get_callback, NULL,
				       param_name, destination,
				       destination_size);
}


static int
wan6_sit_clear_lan_addr6(void *context)
{
	(void)context;
	return clear_if_addr6(IFNAME_BR);
}

static int
wan6_sit_add_lan_addr6(void *context, const char *address)
{
	char *address_arg = (char *)address;

	(void)context;
	if (!address || !address[0]) {
		errno = EINVAL;
		return -1;
	}
	return WAN6_EVAL_STATUS(eval("ip", "-6", "addr", "add", address_arg, "dev", IFNAME_BR));
}

static int
wan6_sit_publish_lan_addr6(void *context, const char *address)
{
	int status;

	(void)context;
	if (!address) {
		errno = EINVAL;
		return EINVAL;
	}
	status = store_lan_addr6((char *)address);
	return status < 0 ? (errno ? errno : EIO) : 0;
}

static int
wan6_interface_presence_read(const char *ifname, int *present)
{
	int ifindex, probe_errno;

	if (!ifname || !ifname[0] || !present)
		return EINVAL;

	errno = 0;
	ifindex = get_interface_index(ifname);
	probe_errno = errno;
	return wan6_interface_presence_status(ifindex, probe_errno, present);
}

#define WAN6_SIT_READ_CHECK(operation, description) do { \
	errno = 0; \
	status = (operation); \
	if (status != 0) { \
		failure_errno = status > 0 ? status : (errno > 0 ? errno : EIO); \
		failure = (description); \
		goto failed; \
	} \
} while (0)

#define WAN6_SIT_CHECK(operation, description) do { \
	errno = 0; \
	status = (operation); \
	if (status != 0) { \
		failure_errno = status > 0 ? status : (errno > 0 ? errno : EIO); \
		failure = (description); \
		goto failed; \
	} \
} while (0)

/* eval() wait statuses must never be promoted to errno. */
#define WAN6_SIT_EVAL_CHECK(operation, description) do { \
	status = WAN6_EVAL_STATUS(operation); \
	if (status != 0) { \
		failure_errno = status; \
		failure = (description); \
		goto failed; \
	} \
} while (0)

static int
wan6_identity_set_value(void *context, int unit,
			const char *param_name, const char *value);

static int
start_sit_tunnel_with_snapshot(
	int ipv6_type, char *wan_ifname, char *wan_addr4, char *wan_gate4,
	char *wan_addr6, int unit,
	const struct wan6_startup_snapshot *snapshot)
{
	int sit_ttl, sit_mtu, size4, size6, status, cleanup_status, sit_if_exists;
	int tunnel_created, wan_route_added, route_recorded, record_status, written;
	int lan_address_touched, lan_rollback_status, lan_rollback_errno;
	int identity_publish_attempted, previous_identity_is_sit;
	int identity_status, tunnel_cleanup_required, wan_gate4_has_gateway;
	int cleanup_error_errno, record_error_errno, identity_error_errno;
	int failure_errno = 0;
	char *sit_remote, *sit_relay, *sit_ep, *wan_gate6;
	const char *route_gateway;
	char wan_gate4_normalized[WAN6_SIT_ROUTE4_IPV4_SIZE];
	char wan_addr4_text[INET_ADDRSTRLEN];
	char sit_remote_text[INET_ADDRSTRLEN];
	char sit_relay_text[INET_ADDRSTRLEN];
	char wan_gate6_text[INET6_ADDRSTRLEN];
	char generated_gate6_text[INET6_ADDRSTRLEN];
	char addr6s[INET6_ADDRSTRLEN + 5];
	char previous_lan_addr6[INET6_ADDRSTRLEN + 5];
	char previous_ifname6[IFNAMSIZ];
	char lan_addr6s[INET6_ADDRSTRLEN + 5];
	char sit_6rd_prefix[INET6_ADDRSTRLEN + 5];
	char sit_6rd_relay_prefix[32];
	char sit_mtu_text[12], sit_ttl_text[4];
	struct in_addr addr4, net4;
	struct in6_addr addr6, net6, lan_addr6;
	const char *failure = "invalid parameters";

	status = -1;
	tunnel_created = 0;
	wan_route_added = 0;
	route_recorded = 0;
	lan_address_touched = 0;
	lan_rollback_status = 0;
	identity_publish_attempted = 0;
	previous_identity_is_sit = 0;
	tunnel_cleanup_required = 0;
	previous_lan_addr6[0] = '\0';
	previous_ifname6[0] = '\0';
	sit_ep = NULL;
	sit_relay = "";
	sit_remote = "any";
	wan_gate6 = "";
	route_gateway = NULL;
	wan_gate4_has_gateway = 0;
	wan_gate4_normalized[0] = '\0';
	generated_gate6_text[0] = '\0';
	lan_addr6s[0] = '\0';
	sit_6rd_prefix[0] = '\0';
	sit_6rd_relay_prefix[0] = '\0';

	if (!snapshot || snapshot->ipv6_type != ipv6_type ||
	    unit < 0 || !wan_ifname || !*wan_ifname ||
	    format_ipv4_literal(wan_addr4, wan_addr4_text,
				 sizeof(wan_addr4_text)) < 0 ||
	    inet_pton(AF_INET, wan_addr4_text, &addr4) != 1) {
		failure_errno = EINVAL;
		logmessage("WAN IPv6", "invalid IPv4 endpoint for SIT tunnel");
		errno = failure_errno;
		return -1;
	}

	/*
	 * route_manip() uses inet_aton(), which accepts abbreviated and
	 * hexadecimal IPv4 aliases. Normalize the optional gateway before it is
	 * passed to route_add/route_del or persisted as route ownership metadata.
	 */
	errno = 0;
	status = wan6_sit_route4_gateway_normalize(
		wan_gate4, wan_gate4_normalized, sizeof(wan_gate4_normalized),
		&wan_gate4_has_gateway);
	if (status != 0) {
		failure_errno = status > 0 ? status : (errno > 0 ? errno : EIO);
		logmessage("WAN IPv6",
			   "invalid IPv4 gateway for SIT endpoint route (status=%d)",
			   status);
		errno = failure_errno;
		return -1;
	}
	route_gateway = wan_gate4_has_gateway ? wan_gate4_normalized : NULL;

	memset(&addr6, 0, sizeof(addr6));
	size6 = ipv6_from_string(wan_addr6, &addr6);
	size4 = 0;

	if (ipv6_type == IPV6_6IN4) {
		if (!wan_addr6 || !*wan_addr6 || size6 < 0 ||
		    !wan6_address_is_usable_unicast(&addr6) ||
		    format_ipv4_literal(snapshot->sit_remote, sit_remote_text,
				       sizeof(sit_remote_text)) < 0) {
			errno = EINVAL;
			return -1;
		}
		sit_remote = sit_remote_text;
		sit_ep = sit_remote_text;
		wan_gate6 = (char *)snapshot->wan_gate6;
		if (*wan_gate6) {
			if (format_ipv6_literal(wan_gate6, wan_gate6_text,
						sizeof(wan_gate6_text), 0) < 0) {
				errno = EINVAL;
				return -1;
			}
			wan_gate6 = wan_gate6_text;
		}
	} else if (ipv6_type == IPV6_6TO4) {
		if (format_ipv4_literal(snapshot->sit_relay, sit_relay_text,
				       sizeof(sit_relay_text)) < 0) {
			errno = EINVAL;
			return -1;
		}
		sit_relay = sit_relay_text;
		sit_ep = sit_relay_text;
		size6 = 16;
		memset(&addr6, 0, sizeof(addr6));
		addr6.s6_addr16[0] = htons(0x2002);
		if (ipv6_to_ipv4_map(&addr6, size6, &addr4, 0) <= 0) {
			errno = EINVAL;
			return -1;
		}
		addr6.s6_addr16[7] = htons(0x0001);
		written = snprintf(generated_gate6_text, sizeof(generated_gate6_text),
				   "::%s", sit_relay);
		if (written < 0 || (size_t)written >= sizeof(generated_gate6_text)) {
			errno = ENAMETOOLONG;
			return -1;
		}
		wan_gate6 = generated_gate6_text;

		memset(&lan_addr6, 0, sizeof(lan_addr6));
		lan_addr6.s6_addr16[0] = htons(0x2002);
		if (ipv6_to_ipv4_map(&lan_addr6, 16, &addr4, 0) <= 0) {
			errno = EINVAL;
			return -1;
		}
		lan_addr6.s6_addr16[3] = htons(0x0001);
		lan_addr6.s6_addr16[7] = htons(0x0001);
		errno = 0;
		if (!inet_ntop(AF_INET6, &lan_addr6, lan_addr6s, INET6_ADDRSTRLEN)) {
			if (errno == 0)
				errno = EIO;
			return -1;
		}
		{
			size_t used = strlen(lan_addr6s);
			size_t available = sizeof(lan_addr6s) - used;
			written = snprintf(lan_addr6s + used, available, "/64");
			if (written < 0 || (size_t)written >= available) {
				errno = ENAMETOOLONG;
				return -1;
			}
		}
	} else if (ipv6_type == IPV6_6RD) {
		if (!wan_addr6 || !*wan_addr6 || size6 < 0) {
			errno = EINVAL;
			return -1;
		}
		size4 = snapshot->sixrd_size4;
		if (size4 < 0 || size4 > 32 ||
		    size6 + 32 - size4 > 128 ||
		    format_ipv4_literal(snapshot->sit_relay, sit_relay_text,
			       sizeof(sit_relay_text)) < 0) {
			errno = EINVAL;
			return -1;
		}
		/* Ignore any non-zero suffix bits in legacy or static NVRAM values. */
		if (!wan6_sixrd_prefix_normalize_usable(&addr6, size6)) {
			errno = EINVAL;
			return -1;
		}
		sit_relay = sit_relay_text;
		sit_ep = sit_relay_text;

		memcpy(&net6, &addr6, sizeof(net6));
		ipv6_to_net(&net6, size6);
		errno = 0;
		if (!inet_ntop(AF_INET6, &net6, sit_6rd_prefix, INET6_ADDRSTRLEN)) {
			if (errno == 0)
				errno = EIO;
			return -1;
		}
		{
			size_t used = strlen(sit_6rd_prefix);
			size_t available = sizeof(sit_6rd_prefix) - used;
			written = snprintf(sit_6rd_prefix + used, available, "/%d", size6);
			if (written < 0 || (size_t)written >= available) {
				errno = ENAMETOOLONG;
				return -1;
			}
		}
		strcpy(sit_6rd_relay_prefix, "0.0.0.0/0");
		if (size4 > 0) {
			net4.s_addr = addr4.s_addr & htonl(0xffffffffUL << (32 - size4));
			snprintf(sit_6rd_relay_prefix, sizeof(sit_6rd_relay_prefix),
				 "%s/%d", inet_ntoa(net4), size4);
		}

		memcpy(&lan_addr6, &addr6, sizeof(lan_addr6));
		if (ipv6_to_ipv4_map(&lan_addr6, size6, &addr4, size4) <= 0) {
			errno = EINVAL;
			return -1;
		}
		lan_addr6.s6_addr16[7] = htons(0x0001);
		errno = 0;
		if (!inet_ntop(AF_INET6, &lan_addr6, lan_addr6s, INET6_ADDRSTRLEN)) {
			if (errno == 0)
				errno = EIO;
			return -1;
		}
		{
			size_t used = strlen(lan_addr6s);
			size_t available = sizeof(lan_addr6s) - used;
			written = snprintf(lan_addr6s + used, available, "/64");
			if (written < 0 || (size_t)written >= available) {
				errno = ENAMETOOLONG;
				return -1;
			}
		}
		written = snprintf(generated_gate6_text, sizeof(generated_gate6_text),
				   "::%s", sit_relay);
		if (written < 0 || (size_t)written >= sizeof(generated_gate6_text)) {
			errno = ENAMETOOLONG;
			return -1;
		}
		wan_gate6 = generated_gate6_text;
	} else {
		errno = EINVAL;
		return -1;
	}

	sit_mtu = snapshot->sit_mtu;
	sit_ttl = snapshot->sit_ttl;
	if (sit_mtu < 1280)
		sit_mtu = 1280;
	if (sit_ttl < 1)
		sit_ttl = 1;
	if (sit_ttl > 255)
		sit_ttl = 255;

	written = snprintf(sit_mtu_text, sizeof(sit_mtu_text), "%d", sit_mtu);
	if (written < 0 || (size_t)written >= sizeof(sit_mtu_text)) {
		errno = EOVERFLOW;
		return -1;
	}
	written = snprintf(sit_ttl_text, sizeof(sit_ttl_text), "%d", sit_ttl);
	if (written < 0 || (size_t)written >= sizeof(sit_ttl_text)) {
		errno = EOVERFLOW;
		return -1;
	}

	/* Do not replace a tunnel while its presence probe is indeterminate. */
	WAN6_SIT_READ_CHECK(wan6_interface_presence_read(IFNAME_SIT,
							 &sit_if_exists),
			    "inspect previous SIT tunnel");
	WAN6_SIT_READ_CHECK(get_wan_unit_value_copy_status(
		unit, "ifname6", previous_ifname6, sizeof(previous_ifname6)),
			    "snapshot previous SIT interface identity");
	previous_identity_is_sit =
		strcmp(previous_ifname6, IFNAME_SIT) == 0;

	if (sit_if_exists) {
		WAN6_SIT_EVAL_CHECK(eval("ip", "tunnel", "del", IFNAME_SIT),
			       "remove previous SIT tunnel");
		/* On later failure, stop any partial replacement and clear stale SIT identity. */
		tunnel_cleanup_required = 1;
	}

	/*
	 * Keep the previous endpoint route and its ownership record intact until
	 * the old tunnel is successfully removed. If tunnel deletion fails, the
	 * existing SIT path remains usable and the next teardown can still retry
	 * the exact route cleanup. When no tunnel exists, clean an orphaned route.
	 */
	WAN6_SIT_READ_CHECK(wan6_sit_route4_cleanup(unit),
			    "remove previous owned SIT endpoint route");

	/* A stale ifname6=sit1 must also be cleared if creation now fails. */
	if (previous_identity_is_sit)
		tunnel_cleanup_required = 1;
	tunnel_cleanup_required = 1;
	WAN6_SIT_EVAL_CHECK(eval("ip", "tunnel", "add", IFNAME_SIT, "mode", "sit", "remote", sit_remote, "local", wan_addr4_text, "ttl", sit_ttl_text),
		       "create SIT tunnel");
	tunnel_created = 1;

	if (ipv6_type == IPV6_6RD)
		WAN6_SIT_EVAL_CHECK(eval("ip", "tunnel", "6rd", "dev", IFNAME_SIT, "6rd-prefix", sit_6rd_prefix, "6rd-relay_prefix", sit_6rd_relay_prefix),
			       "configure 6rd tunnel");

	/* Route the IPv4 tunnel endpoint through the physical WAN first. */
	errno = 0;
	status = wan6_sit_endpoint_route_add_status(
		route_add(wan_ifname, 0, sit_ep,
			(char *)wan6_sit_route4_gateway_argument(route_gateway),
			"255.255.255.255"),
		&wan_route_added);
	if (status != 0) {
		failure_errno = status > 0 ? status : (errno > 0 ? errno : EIO);
		failure = "route SIT IPv4 endpoint";
		goto failed;
	}
	if (wan_route_added) {
		errno = 0;
		status = wan6_sit_route4_publish(
			unit, wan_ifname, sit_ep, route_gateway);
		if (status != 0) {
			failure_errno = status > 0 ? status : (errno > 0 ? errno : EIO);
			failure = "publish owned SIT endpoint route identity";
			goto failed;
		}
		route_recorded = 1;
	}

	errno = 0;
	if (!inet_ntop(AF_INET6, &addr6, addr6s, INET6_ADDRSTRLEN)) {
		status = -1;
		failure_errno = errno > 0 ? errno : EIO;
		failure = "format SIT WAN IPv6 address";
		goto failed;
	}
	if (size6 > 0) {
		size_t used = strlen(addr6s);
		size_t available = sizeof(addr6s) - used;
		written = snprintf(addr6s + used, available, "/%d", size6);
		if (written < 0 || (size_t)written >= available) {
			status = -1;
			errno = ENAMETOOLONG;
			failure = "format SIT WAN IPv6 prefix";
			goto failed;
		}
	}

	WAN6_SIT_CHECK(control_if_ipv6_radv(IFNAME_SIT, 0),
		       "disable SIT router advertisements");
	WAN6_SIT_EVAL_CHECK(eval("ip", "link", "set", "mtu", sit_mtu_text, "dev", IFNAME_SIT, "up"),
		       "bring SIT interface up");
	WAN6_SIT_CHECK(control_if_ipv6(IFNAME_SIT, 1),
		       "enable IPv6 on SIT interface");
	WAN6_SIT_CHECK(clear_if_addr6(IFNAME_SIT),
		       "clear stale SIT IPv6 addresses");
	WAN6_SIT_EVAL_CHECK(eval("ip", "-6", "addr", "add", addr6s, "dev", IFNAME_SIT),
		       "add SIT WAN IPv6 address");

	if (ipv6_type == IPV6_6TO4 || ipv6_type == IPV6_6RD)
		WAN6_SIT_EVAL_CHECK(eval("ip", "-6", "route", "add", "default", "dev", IFNAME_SIT, "metric", "2048"), "add SIT fallback default route");

	if (*wan_gate6)
		WAN6_SIT_EVAL_CHECK(eval("ip", "-6", "route", "add", "default", "via", wan_gate6, "dev", IFNAME_SIT, "metric", "1"), "add SIT IPv6 default gateway");

	/* Publish a derived LAN address only after tunnel and routes are ready. */
	if (*lan_addr6s) {
		WAN6_SIT_READ_CHECK(wan6_read_nvram_copy_status(
			"lan_addr6", previous_lan_addr6, sizeof(previous_lan_addr6)),
			"snapshot previous LAN IPv6 address before replacement");
		lan_address_touched = 1;
		WAN6_SIT_CHECK(clear_if_addr6(IFNAME_BR),
			       "clear previous LAN IPv6 address");
		WAN6_SIT_EVAL_CHECK(eval("ip", "-6", "addr", "add", lan_addr6s, "dev", IFNAME_BR),
			       "add derived LAN IPv6 address");
		errno = 0;
		if (store_lan_addr6(lan_addr6s) < 0) {
			failure_errno = errno > 0 ? errno : EIO;
			status = failure_errno;
			failure = "publish derived LAN IPv6 address";
			goto failed;
		}
	}

	/*
	 * Commit the runtime interface identity only after tunnel, endpoint route
	 * and derived LAN state are all ready. A commit error must flow through
	 * this function's full rollback while the previous LAN snapshot is local.
	 */
	identity_publish_attempted = 1;
	errno = 0;
	status = set_wan_unit_value_status(unit, "ifname6", IFNAME_SIT);
	if (status != 0) {
		failure_errno = status > 0 ? status : (errno > 0 ? errno : EIO);
		failure = "publish SIT interface identity";
		goto failed;
	}

	set_vpn_balancing(IFNAME_SIT, 0);
	return 0;

failed:
	if (failure_errno == 0)
		failure_errno = status > 0 ? status : (errno > 0 ? errno : EIO);
	if (lan_address_touched) {
		cleanup_status = wan6_sit_restore_lan_addr6(
			lan_address_touched, previous_lan_addr6,
			wan6_sit_clear_lan_addr6, wan6_sit_add_lan_addr6,
			wan6_sit_publish_lan_addr6, NULL, &lan_rollback_status);
		if (cleanup_status != 0) {
			lan_rollback_errno = cleanup_status > 0 ? cleanup_status :
				(errno > 0 ? errno : EIO);
			logmessage("WAN IPv6",
				   "failed to restore previous LAN IPv6 address after SIT startup failure (status=%d, errno=%d)",
				   lan_rollback_status, lan_rollback_errno);
		}
	}
	if (wan_route_added) {
		if (route_recorded) {
			errno = 0;
			cleanup_status = wan6_sit_route4_cleanup(unit);
			cleanup_error_errno = cleanup_status != 0 ?
				(cleanup_status > 0 ? cleanup_status :
				 (errno > 0 ? errno : EIO)) : 0;
		} else {
			errno = 0;
			cleanup_status = route_del(
			wan_ifname, 0, sit_ep,
			(char *)wan6_sit_route4_gateway_argument(route_gateway),
			"255.255.255.255");
			cleanup_error_errno = cleanup_status != 0 ?
				(cleanup_status > 0 ? cleanup_status :
				 (errno > 0 ? errno : EIO)) : 0;
			if (cleanup_status == ESRCH || cleanup_status == ENODEV) {
				cleanup_status = 0;
				cleanup_error_errno = 0;
			}
			if (cleanup_status == 0) {
				errno = 0;
				record_status = wan6_sit_route4_clear_record(NULL, unit);
				cleanup_error_errno = record_status != 0 ?
					(record_status > 0 ? record_status :
					 (errno > 0 ? errno : EIO)) : 0;
				cleanup_status = record_status;
			} else {
				errno = 0;
				record_status = wan6_sit_route4_publish(
					unit, wan_ifname, sit_ep, route_gateway);
				record_error_errno = record_status != 0 ?
					(record_status > 0 ? record_status :
					 (errno > 0 ? errno : EIO)) : 0;
				if (record_status != 0)
					logmessage("WAN IPv6",
						   "failed to preserve SIT endpoint route recovery identity (status=%d, errno=%d)",
						   record_status, record_error_errno);
			}
		}
		if (cleanup_status != 0)
			logmessage("WAN IPv6",
				   "failed to roll back SIT endpoint route (status=%d, errno=%d)",
				   cleanup_status, cleanup_error_errno);
	}
	if (tunnel_created) {
		errno = 0;
		cleanup_status = WAN6_EVAL_STATUS(eval("ip", "link", "set", "dev", IFNAME_SIT, "down"));
		cleanup_error_errno = cleanup_status != 0 ?
			(cleanup_status > 0 ? cleanup_status :
			 (errno > 0 ? errno : EIO)) : 0;
		if (cleanup_status != 0)
			logmessage("WAN IPv6",
				   "failed to lower incomplete SIT tunnel (status=%d, errno=%d)",
				   cleanup_status, cleanup_error_errno);
		errno = 0;
		cleanup_status = clear_if_route6(IFNAME_SIT);
		cleanup_error_errno = cleanup_status != 0 ?
			(cleanup_status > 0 ? cleanup_status :
			 (errno > 0 ? errno : EIO)) : 0;
		if (cleanup_status != 0)
			logmessage("WAN IPv6",
				   "failed to clear incomplete SIT routes (status=%d, errno=%d)",
				   cleanup_status, cleanup_error_errno);
		errno = 0;
		cleanup_status = clear_if_addr6(IFNAME_SIT);
		cleanup_error_errno = cleanup_status != 0 ?
			(cleanup_status > 0 ? cleanup_status :
			 (errno > 0 ? errno : EIO)) : 0;
		if (cleanup_status != 0)
			logmessage("WAN IPv6",
				   "failed to clear incomplete SIT addresses (status=%d, errno=%d)",
				   cleanup_status, cleanup_error_errno);
	}
	/*
	 * ip tunnel add can fail after removing the previous interface, and can
	 * leave a partially-created device. Probe/remove it even when add returned
	 * failure; only erase metadata after absence is confirmed.
	 */
	if (tunnel_cleanup_required) {
		cleanup_status = stop_sit_tunnel();
		if (cleanup_status != 0) {
			cleanup_error_errno = cleanup_status > 0 ? cleanup_status :
				(errno > 0 ? errno : EIO);
			errno = 0;
			identity_status = wan6_sit_identity_retain_after_cleanup_failure(
				wan6_identity_set_value, NULL, unit, IFNAME_SIT,
				previous_identity_is_sit, identity_publish_attempted,
				cleanup_status);
			identity_error_errno = identity_status != 0 ?
				(identity_status > 0 ? identity_status :
				 (errno > 0 ? errno : EIO)) : 0;
			if (identity_status != 0)
				logmessage("WAN IPv6",
					   "failed to publish SIT recovery interface identity after tunnel cleanup failure (status=%d, errno=%d)",
					   identity_status, identity_error_errno);
			logmessage("WAN IPv6",
				   "failed to remove incomplete SIT tunnel (status=%d, errno=%d)",
				   cleanup_status, cleanup_error_errno);
		} else if (wan6_sit_identity_cleanup_should_clear(
				   previous_identity_is_sit, identity_publish_attempted)) {
			errno = 0;
			cleanup_status = set_wan_unit_value_status(unit, "ifname6", "");
			identity_error_errno = cleanup_status != 0 ?
				(cleanup_status > 0 ? cleanup_status :
				 (errno > 0 ? errno : EIO)) : 0;
			if (cleanup_status != 0)
				logmessage("WAN IPv6",
					   "failed to clear SIT interface identity after rollback (status=%d, errno=%d)",
					   cleanup_status, identity_error_errno);
		}
	}
	logmessage("WAN IPv6", "SIT startup failed at %s (status=%d)",
		   failure, status);
	errno = failure_errno > 0 ? failure_errno : EIO;
	return status ? status : -1;
}
#undef WAN6_SIT_CHECK
#undef WAN6_SIT_READ_CHECK
int stop_sit_tunnel(void)
{
	int status, interface_present = 0, failure_errno;

	errno = 0;
	status = wan6_interface_presence_read(IFNAME_SIT, &interface_present);
	if (status != 0) {
		failure_errno = status > 0 ? status : (errno > 0 ? errno : EIO);
		logmessage("WAN IPv6",
			   "cannot determine SIT tunnel presence before removal (status=%d)",
			   status);
		errno = failure_errno;
		return -1;
	}
	if (!interface_present)
		return 0;
	errno = 0;
	return WAN6_EVAL_STATUS(eval("ip", "tunnel", "del", IFNAME_SIT));
}

static int
wan6_identity_set_value(void *context, int unit,
			const char *param_name, const char *value)
{
	(void)context;
	return set_wan_unit_value_status(unit, param_name, value);
}

struct wan6_native_route_delete_context {
	/*
	 * Both values reference mutable caller-owned arrays for the lifetime of
	 * the synchronous rollback callback. eval() builds a char * argv vector.
	 */
	char *ifname;
	char *gateway;
};

/*
 * Delete only the exact route that this startup attempt installed. A broad
 * per-interface flush would also remove routes learned from RA or owned by
 * another network component when a later startup step fails.
 */
static int
wan6_native_route_delete(void *opaque, enum wan6_native_route_kind kind)
{
	struct wan6_native_route_delete_context *context =
		(struct wan6_native_route_delete_context *)opaque;
	int status;

	if (!context || !context->ifname || !context->ifname[0]) {
		errno = EINVAL;
		return EINVAL;
	}

	switch (kind) {
	case WAN6_NATIVE_ROUTE_STATIC_GATEWAY:
		if (!context->gateway || !context->gateway[0]) {
			errno = EINVAL;
			return EINVAL;
		}
		status = WAN6_EVAL_STATUS(eval("ip", "-6", "route", "del",
			      context->gateway, "dev", context->ifname));
		break;
	case WAN6_NATIVE_ROUTE_STATIC_DEFAULT:
		if (!context->gateway || !context->gateway[0]) {
			errno = EINVAL;
			return EINVAL;
		}
		status = WAN6_EVAL_STATUS(eval("ip", "-6", "route", "del", "default",
			      "via", context->gateway, "dev",
			      context->ifname, "metric", "1"));
		break;
	case WAN6_NATIVE_ROUTE_DHCP_FALLBACK:
		status = WAN6_EVAL_STATUS(eval("ip", "-6", "route", "del", "default",
			      "dev", context->ifname, "metric", "2048"));
		break;
	default:
		errno = EINVAL;
		return EINVAL;
	}

	if (status != 0)
		logmessage("WAN IPv6",
			   "failed to remove newly installed native route kind %d on %s (status=%d)",
			   (int)kind, context->ifname, status);
	return status;
}

#define WAN6_NATIVE_CHECK(operation, description) do { \
	errno = 0; \
	status = (operation); \
	if (status != 0) { \
		failure_errno = status > 0 ? status : (errno > 0 ? errno : EIO); \
		failure = (description); \
		goto native_failed; \
	} \
} while (0)

/* Keep the exported API while resolving its dependent values coherently. */
int
start_sit_tunnel(int ipv6_type, char *wan_ifname, char *wan_addr4,
		 char *wan_gate4, char *wan_addr6, int unit)
{
	struct wan6_startup_snapshot snapshot;
	int status;
	status = wan6_read_startup_snapshot(unit, &snapshot);
	if (status != 0) {
		errno = status;
		return status;
	}
	if (snapshot.ipv6_type != ipv6_type) {
		errno = EAGAIN;
		return EAGAIN;
	}
	return start_sit_tunnel_with_snapshot(
		ipv6_type, wan_ifname, wan_addr4, wan_gate4, wan_addr6,
		unit, &snapshot);
}

static int start_dhcp6c_with_settings(
	char *wan_ifname, int *client_started,
	int wan6_dhcp, int dns6_auto, int lan6_auto,
	const char *wan_hwaddr_snapshot);

int wan6_up(char *wan_ifname, int unit)
{
	int ipv6_type, allow_ra = 0, privacy_enabled = 0, status, operation_status;
	int preflight_prefix_len;
	int address_added, radv_touched;
	int autoconf_touched, privacy_touched, dhcp6_client_started;
	int identity_publish_failed, identity_status, stop_errno, rollback_status;
	int failure_errno;
	struct wan6_native_route_state native_routes;
	struct wan6_native_route_delete_context route_delete_context;
	struct wan6_startup_snapshot startup_snapshot;
	char wan_addr4_text[INET_ADDRSTRLEN];
	char wan_gate4_text[INET_ADDRSTRLEN];
	int wan_gate4_has_value;
	struct in6_addr preflight_addr6;
	char *wan_addr6, *wan_gate6, *wan_addr4, *wan_gate4;
	char addr6_text[INET6_ADDRSTRLEN + 5];
	char gate6_text[INET6_ADDRSTRLEN] = {0};
	const char *failure = "invalid parameters";

	if (!wan_ifname || !*wan_ifname || unit < 0) {
		errno = EINVAL;
		return -1;
	}

	errno = 0;
	status = wan6_read_startup_snapshot(unit, &startup_snapshot);
	if (status != 0) {
		failure_errno = status > 0 ? status : (errno > 0 ? errno : EIO);
		logmessage("WAN IPv6",
			   "refusing startup because complete WAN configuration cannot be read (status=%d)",
			   status);
		errno = failure_errno;
		return status;
	}
	ipv6_type = startup_snapshot.ipv6_type;
	allow_ra = startup_snapshot.allow_ra;
	privacy_enabled = startup_snapshot.privacy_enabled;
	wan_addr4 = startup_snapshot.wan_addr4;
	wan_gate4 = startup_snapshot.wan_gate4;
	wan_addr6 = startup_snapshot.wan_addr6;
	wan_gate6 = startup_snapshot.wan_gate6;
	/* Disabled mode still fences residual DHCPv6/interface state. */
	if (ipv6_type == IPV6_DISABLED)
		return wan6_down(wan_ifname, unit);

	if (ipv6_type == IPV6_6IN4 || ipv6_type == IPV6_6TO4 ||
	    ipv6_type == IPV6_6RD) {
		if (format_ipv4_literal(wan_addr4, wan_addr4_text,
					 sizeof(wan_addr4_text)) < 0) {
			failure_errno = EINVAL;
			logmessage("WAN IPv6", "invalid WAN IPv4 address for unit %d", unit);
			errno = failure_errno;
			return EINVAL;
		}
		errno = 0;
		status = wan6_sit_route4_gateway_normalize(
			wan_gate4, wan_gate4_text, sizeof(wan_gate4_text),
			&wan_gate4_has_value);
		if (status != 0) {
			failure_errno = status > 0 ? status : (errno > 0 ? errno : EIO);
			logmessage("WAN IPv6",
				   "invalid or ambiguous SIT IPv4 gateway for unit %d (status=%d)",
				   unit, status);
			errno = failure_errno;
			return status;
		}
		wan_gate4 = wan_gate4_has_value ? wan_gate4_text : NULL;
		if (ipv6_type == IPV6_6IN4 || ipv6_type == IPV6_6RD) {
			preflight_prefix_len = ipv6_from_string(wan_addr6, &preflight_addr6);
			if (!wan_addr6[0] || preflight_prefix_len < 0 ||
			    (ipv6_type == IPV6_6RD ?
		     !wan6_sixrd_prefix_normalize_usable(
			     &preflight_addr6, preflight_prefix_len) :
		     !wan6_address_is_usable_unicast(&preflight_addr6))) {
				failure_errno = EINVAL;
				logmessage("WAN IPv6", "invalid WAN IPv6 unicast prefix address for unit %d", unit);
				errno = failure_errno;
				return EINVAL;
			}
		}
	} else if (ipv6_type == IPV6_NATIVE_STATIC) {
		if (!wan_addr6[0] ||
		    format_ipv6_literal(wan_addr6, addr6_text,
					 sizeof(addr6_text), 1) < 0) {
			failure_errno = EINVAL;
			logmessage("WAN IPv6", "invalid native static IPv6 address for unit %d", unit);
			errno = failure_errno;
			return EINVAL;
		}
		if (wan_gate6[0] &&
		    format_ipv6_literal(wan_gate6, gate6_text,
					 sizeof(gate6_text), 0) < 0) {
			failure_errno = EINVAL;
			logmessage("WAN IPv6", "invalid native static IPv6 gateway for unit %d", unit);
			errno = failure_errno;
			return EINVAL;
		}
	}

	status = stop_dhcp6c();
	if (status != 0) {
		stop_errno = dhcp6c_callback_negative_status_errno(status, errno);
		logmessage("WAN IPv6", "failed to stop previous DHCPv6 client on %s (status=%d)",
			   wan_ifname, status);
		if (status < 0)
			errno = stop_errno;
		return status;
	}
	if (ipv6_type == IPV6_DISABLED)
		return 0;

	errno = 0;
	status = publish_dns6_var_status(&startup_snapshot);
	if (status != 0) {
		failure_errno = status > 0 ? status : (errno > 0 ? errno : EIO);
		logmessage("WAN IPv6",
			   "failed to publish configured DNS state before startup (status=%d)",
			   status);
		errno = failure_errno;
		return status;
	}

	errno = 0;
	status = control_if_ipv6_dad(IFNAME_BR, 1);
	if (status != 0) {
		failure_errno = status > 0 ? status : (errno > 0 ? errno : EIO);
		logmessage("WAN IPv6", "failed to configure bridge DAD on %s (status=%d)",
			   IFNAME_BR, status);
		errno = failure_errno;
		return status;
	}

	if (ipv6_type == IPV6_6IN4 || ipv6_type == IPV6_6TO4 ||
	    ipv6_type == IPV6_6RD) {
		status = start_sit_tunnel_with_snapshot(
			ipv6_type, wan_ifname, wan_addr4, wan_gate4, wan_addr6,
			unit, &startup_snapshot);
		if (status != 0) {
			failure_errno = status > 0 ? status : (errno > 0 ? errno : EIO);
			logmessage("WAN IPv6", "SIT setup incomplete on %s (status=%d)",
				   wan_ifname, status);
			errno = failure_errno;
			return status;
		}
		/* start_sit_tunnel commits ifname6 only after the full transaction succeeds. */
		return 0;
	}

	errno = 0;
	status = control_if_ipv6_dad(wan_ifname, 1);
	if (status != 0) {
		failure_errno = status > 0 ? status : (errno > 0 ? errno : EIO);
		logmessage("WAN IPv6", "failed to configure DAD on %s (status=%d)",
			   wan_ifname, status);
		errno = failure_errno;
		return status;
	}

	memset(&native_routes, 0, sizeof(native_routes));
	route_delete_context.ifname = wan_ifname;
	route_delete_context.gateway = gate6_text;
	address_added = 0;
	radv_touched = 0;
	autoconf_touched = 0;
	privacy_touched = 0;
	dhcp6_client_started = 0;
	identity_publish_failed = 0;
	rollback_status = 0;

	if (ipv6_type == IPV6_NATIVE_STATIC) {
		privacy_touched = 1;
		WAN6_NATIVE_CHECK(control_if_ipv6_privacy(wan_ifname, 0),
				  "disable native static privacy addresses");
		radv_touched = 1;
		WAN6_NATIVE_CHECK(control_if_ipv6_radv(wan_ifname, 0),
				  "disable native static router advertisements");

		WAN6_NATIVE_CHECK(clear_if_addr6(wan_ifname),
				  "clear previous native static IPv6 addresses");
		errno = 0;
		status = WAN6_EVAL_STATUS(eval("ip", "-6", "addr", "add", addr6_text, "dev", wan_ifname));
		if (status == 0)
			address_added = 1;
		if (status != 0) {
			failure_errno = status > 0 ? status : (errno > 0 ? errno : EIO);
			failure = "add native static IPv6 address";
			goto native_failed;
		}

		if (*wan_gate6) {
			WAN6_NATIVE_CHECK(wan6_native_route_note_add(
					  &native_routes,
					  WAN6_NATIVE_ROUTE_STATIC_GATEWAY,
					  WAN6_EVAL_STATUS(eval("ip", "-6", "route", "add",
					       gate6_text, "dev", wan_ifname))),
					  "add native static on-link gateway route");
			WAN6_NATIVE_CHECK(wan6_native_route_note_add(
					  &native_routes,
					  WAN6_NATIVE_ROUTE_STATIC_DEFAULT,
					  WAN6_EVAL_STATUS(eval("ip", "-6", "route", "add", "default",
					       "via", gate6_text, "dev", wan_ifname,
					       "metric", "1"))),
					  "add native static default route");
		}
	} else if (ipv6_type == IPV6_NATIVE_DHCP6) {
		WAN6_NATIVE_CHECK(wan6_native_route_note_add(
				  &native_routes,
				  WAN6_NATIVE_ROUTE_DHCP_FALLBACK,
				  WAN6_EVAL_STATUS(eval("ip", "-6", "route", "add", "default",
				       "dev", wan_ifname, "metric", "2048"))),
				  "add native DHCPv6 fallback default route");
		privacy_touched = 1;
		WAN6_NATIVE_CHECK(control_if_ipv6_privacy(wan_ifname, privacy_enabled),
				  "configure native DHCPv6 privacy addresses");
		autoconf_touched = 1;
		WAN6_NATIVE_CHECK(control_if_ipv6_autoconf(wan_ifname, allow_ra),
				  "configure native DHCPv6 autoconfiguration");
		radv_touched = 1;
		WAN6_NATIVE_CHECK(control_if_ipv6_radv(wan_ifname, 1),
				  "enable native DHCPv6 router advertisements");

		/* Complete the full readiness interval even when a signal interrupts it. */
		errno = 0;
		if (service_wait_seconds(2) != 0) {
			status = errno > 0 ? errno : EIO;
			failure_errno = status;
			errno = status;
			failure = "wait for native DHCPv6 interface readiness";
			goto native_failed;
		}
		WAN6_NATIVE_CHECK(start_dhcp6c_with_settings(
				  wan_ifname, &dhcp6_client_started,
				  startup_snapshot.wan_dhcp_enabled,
				  startup_snapshot.dns6_auto,
				  startup_snapshot.lan6_auto,
				  startup_snapshot.wan_hwaddr),
				  "start native DHCPv6 client");
	} else {
		errno = EINVAL;
		status = -1;
		failure_errno = EINVAL;
		failure = "unsupported IPv6 WAN type";
		goto native_failed;
	}

	errno = 0;
	status = set_wan_unit_value_status(unit, "ifname6", wan_ifname);
	if (status != 0) {
		identity_publish_failed = 1;
		failure = "publish native IPv6 WAN interface identity";
		goto native_failed;
	}
	return 0;

native_failed:
	if (failure_errno == 0)
		failure_errno = status > 0 ? status : (errno > 0 ? errno : EIO);
	if (dhcp6_client_started) {
		errno = 0;
		operation_status = stop_dhcp6c();
		if (operation_status != 0) {
			/*
			 * The client may still run callbacks; retain kernel state and
			 * publish the interface as a recovery handle for the next teardown.
			 */
			stop_errno = operation_status > 0 ? operation_status : (errno > 0 ? errno : EIO);
			identity_status = wan6_native_identity_retain(
				wan6_identity_set_value, NULL, unit, wan_ifname);
			if (identity_status != 0)
				logmessage("WAN IPv6",
					   "failed to publish recovery interface identity for retained native state (status=%d)",
					   identity_status);
			logmessage("WAN IPv6",
				   "failed to stop partially started DHCPv6 client; retaining native state (status=%d)",
				   operation_status);
			errno = stop_errno;
			return operation_status;
		}
	}
	if (radv_touched) {
		operation_status = control_if_ipv6_radv(wan_ifname, 0);
		rollback_status = route_status_accumulate(rollback_status, operation_status);
		if (operation_status != 0)
			logmessage("WAN IPv6", "failed to roll back router advertisement setting (status=%d)",
				   operation_status);
	}
	if (autoconf_touched) {
		operation_status = control_if_ipv6_autoconf(wan_ifname, 0);
		rollback_status = route_status_accumulate(rollback_status, operation_status);
		if (operation_status != 0)
			logmessage("WAN IPv6", "failed to roll back autoconfiguration setting (status=%d)",
				   operation_status);
	}
	if (privacy_touched) {
		operation_status = control_if_ipv6_privacy(wan_ifname, 0);
		rollback_status = route_status_accumulate(rollback_status, operation_status);
		if (operation_status != 0)
			logmessage("WAN IPv6", "failed to roll back privacy setting (status=%d)",
				   operation_status);
	}
	operation_status = wan6_native_route_rollback(
		&native_routes, wan6_native_route_delete, &route_delete_context,
		NULL);
	rollback_status = route_status_accumulate(rollback_status, operation_status);
	if (operation_status != 0)
		logmessage("WAN IPv6",
			   "native route rollback incomplete on %s (status=%d)",
			   wan_ifname, operation_status);
	if (address_added) {
		operation_status = WAN6_EVAL_STATUS(eval("ip", "-6", "addr", "del",
					addr6_text, "dev", wan_ifname));
		rollback_status = route_status_accumulate(rollback_status, operation_status);
		if (operation_status != 0)
			logmessage("WAN IPv6",
				   "failed to remove native address installed by this startup attempt on %s (status=%d)",
				   wan_ifname, operation_status);
	}
	operation_status = wan6_native_identity_reconcile_startup_failure(
		wan6_identity_set_value, NULL, unit, wan_ifname,
		identity_publish_failed, rollback_status);
	if (rollback_status != 0) {
		if (operation_status != 0)
			logmessage("WAN IPv6",
				   "failed to publish recovery interface identity for incomplete native rollback on %s (status=%d)",
				   wan_ifname, operation_status);
		else
			logmessage("WAN IPv6",
				   "retained native IPv6 interface identity for incomplete rollback on %s (status=%d)",
				   wan_ifname, rollback_status);
	} else if (identity_publish_failed && operation_status != 0) {
		logmessage("WAN IPv6",
			   "failed to clear native IPv6 interface identity after complete startup rollback (status=%d)",
			   operation_status);
	}
	logmessage("WAN IPv6", "native startup failed at %s on %s (status=%d)",
		   failure, wan_ifname, status);
	errno = failure_errno > 0 ? failure_errno : EIO;
	return status ? status : -1;
}
#undef WAN6_NATIVE_CHECK

static int
wan6_down_internal(char *wan_ifname, int unit,
			  const char *callback_ifname)
{
	struct wan6_teardown_config_snapshot teardown_snapshot;
	struct nvram_transaction transaction;
	int ipv6_type, stop_status, stop_errno, status, operation_status;
	int failure_errno = 0;
	int snapshot_ready = 0;
	int clear_status, previous_if_exists, sit_if_exists, ipv6_sit;
	int presence_status;
	char *previous_ifname, *wan6_ifname;

	if (callback_ifname) {
		if (!callback_ifname[0]) {
			errno = EINVAL;
			return EINVAL;
		}
		/*
		 * PPPoE-MWAN callbacks identify individual PPP links, while the WAN
		 * owns one shared DHCPv6 client. Read the saved owner before touching
		 * that global client; a stale peer-link callback is a no-op.
		 */
		errno = 0;
		status = wan6_teardown_config_snapshot_read_with(
			unit, IPV6_DISABLED, IPV6_NATIVE_STATIC, &teardown_snapshot,
			wan6_snapshot_transaction_begin, wan6_snapshot_transaction_get,
			wan6_snapshot_transaction_end, &transaction);
		if (status != 0) {
			failure_errno = status > 0 ? status : (errno > 0 ? errno : EIO);
			logmessage("WAN IPv6",
				   "refusing PPP IPv6 teardown because saved DHCPv6 owner cannot be read for unit %d (status=%d)",
				   unit, status);
			errno = failure_errno;
			return status;
		}
		if (!wan6_teardown_callback_owner_matches(
			    teardown_snapshot.previous_ifname, callback_ifname)) {
			logmessage("WAN IPv6",
				   "ignoring stale PPP IPv6-down callback for %s; saved DHCPv6 owner is %s",
				   callback_ifname,
				   teardown_snapshot.previous_ifname[0] ?
				   teardown_snapshot.previous_ifname : "(none)");
			errno = 0;
			return 0;
		}
		snapshot_ready = 1;
	}

	errno = 0;
	stop_status = stop_dhcp6c();
	if (stop_status != 0) {
		stop_errno = stop_status > 0 ? stop_status : (errno > 0 ? errno : EIO);
		logmessage("WAN IPv6", "refusing IPv6 teardown while DHCPv6 client/callback remains active on %s (status=%d)",
			   wan_ifname ? wan_ifname : "(unknown)", stop_status);
		errno = stop_errno;
		return stop_status;
	}
	if (!snapshot_ready) {
		errno = 0;
		status = wan6_teardown_config_snapshot_read_with(
			unit, IPV6_DISABLED, IPV6_NATIVE_STATIC, &teardown_snapshot,
			wan6_snapshot_transaction_begin, wan6_snapshot_transaction_get,
			wan6_snapshot_transaction_end, &transaction);
		if (status != 0) {
			failure_errno = status > 0 ? status : (errno > 0 ? errno : EIO);
			logmessage("WAN IPv6",
				   "refusing IPv6 teardown because coherent service/interface identity cannot be read for unit %d (status=%d)",
				   unit, status);
			errno = failure_errno;
			return status;
		}
	}
	ipv6_type = teardown_snapshot.ipv6_type;
	previous_ifname = teardown_snapshot.previous_ifname;
	previous_if_exists = 0;
	if (previous_ifname[0]) {
		errno = 0;
		presence_status = wan6_interface_presence_read(
			previous_ifname, &previous_if_exists);
		if (presence_status != 0) {
			failure_errno = presence_status > 0 ? presence_status : (errno > 0 ? errno : EIO);
			logmessage("WAN IPv6",
				   "cannot determine whether previous IPv6 interface %s still exists (status=%d); retaining runtime identity",
				   previous_ifname, presence_status);
			errno = failure_errno;
			return presence_status;
		}
	}
	errno = 0;
	presence_status = wan6_interface_presence_read(IFNAME_SIT,
						     &sit_if_exists);
	if (presence_status != 0) {
		failure_errno = presence_status > 0 ? presence_status : (errno > 0 ? errno : EIO);
		logmessage("WAN IPv6",
			   "cannot determine SIT interface presence during teardown (status=%d); retaining runtime identity",
			   presence_status);
		errno = failure_errno;
		return presence_status;
	}
	ipv6_sit = ipv6_type == IPV6_6IN4 || ipv6_type == IPV6_6TO4 ||
		ipv6_type == IPV6_6RD;
	wan6_ifname = wan6_teardown_select_ifname(
		previous_ifname, previous_if_exists,
		ipv6_type == IPV6_DISABLED, ipv6_sit, sit_if_exists,
		wan_ifname, IFNAME_SIT);
	if (!wan6_ifname) {
		/* A vanished PPP/device interface has already lost IPv6 state. Reconcile
		 * any owned IPv4 SIT endpoint route before clearing interface identity. */
		errno = 0;
		status = wan6_sit_route4_cleanup(unit);
		if (status != 0)
			failure_errno = status > 0 ? status : (errno > 0 ? errno : EIO);
		errno = 0;
		clear_status = wan6_clear_runtime_metadata(
			wan6_identity_set_value, NULL, unit, 1);
		if (status == 0 && clear_status != 0)
			failure_errno = clear_status > 0 ? clear_status : (errno > 0 ? errno : EIO);
		status = route_status_accumulate(status, clear_status);
		if (status != 0) {
			logmessage("WAN IPv6",
				   "failed to clear metadata after IPv6 interface disappearance (status=%d)",
				   status);
			errno = failure_errno > 0 ? failure_errno : EIO;
		}
		return status;
	}

	status = 0;
	failure_errno = 0;

	if (wan_ifname && wan_ifname[0]) {
		errno = 0;
	operation_status = control_if_ipv6_radv(wan_ifname, 0);
	if (status == 0 && operation_status != 0)
		failure_errno = operation_status > 0 ? operation_status : (errno > 0 ? errno : EIO);

		status = route_status_accumulate(status, operation_status);
		if (operation_status != 0)
			logmessage("WAN IPv6", "failed to disable router advertisements on %s (status=%d)",
				   wan_ifname, operation_status);

		errno = 0;
	operation_status = control_if_ipv6_autoconf(wan_ifname, 0);
	if (status == 0 && operation_status != 0)
		failure_errno = operation_status > 0 ? operation_status : (errno > 0 ? errno : EIO);
		status = route_status_accumulate(status, operation_status);
		if (operation_status != 0)
			logmessage("WAN IPv6", "failed to disable address autoconfiguration on %s (status=%d)",
				   wan_ifname, operation_status);

		if (wan6_teardown_needs_native_privacy_cleanup(wan_ifname, IFNAME_SIT)) {
			errno = 0;
			operation_status = control_if_ipv6_privacy(wan_ifname, 0);
			if (status == 0 && operation_status != 0)
				failure_errno = operation_status > 0 ? operation_status : (errno > 0 ? errno : EIO);
			status = route_status_accumulate(status, operation_status);
			if (operation_status != 0)
				logmessage("WAN IPv6", "failed to disable temporary IPv6 address privacy on %s (status=%d)",
					   wan_ifname, operation_status);
		}
	}

	/*
	 * wan_ifname is optional during teardown. The saved live interface can
	 * still be selected when the request name is NULL, so never strcmp it
	 * directly without the null-safe policy check.
	 */
	if (wan6_teardown_needs_previous_interface_cleanup(
		    wan6_ifname, wan_ifname, IFNAME_SIT)) {
		errno = 0;
	operation_status = control_if_ipv6_radv(wan6_ifname, 0);
	if (status == 0 && operation_status != 0)
		failure_errno = operation_status > 0 ? operation_status : (errno > 0 ? errno : EIO);
		status = route_status_accumulate(status, operation_status);
		if (operation_status != 0)
			logmessage("WAN IPv6", "failed to disable router advertisements on previous interface %s (status=%d)",
				   wan6_ifname, operation_status);

		errno = 0;
	operation_status = control_if_ipv6_autoconf(wan6_ifname, 0);
	if (status == 0 && operation_status != 0)
		failure_errno = operation_status > 0 ? operation_status : (errno > 0 ? errno : EIO);
		status = route_status_accumulate(status, operation_status);
		if (operation_status != 0)
			logmessage("WAN IPv6", "failed to disable address autoconfiguration on previous interface %s (status=%d)",
				   wan6_ifname, operation_status);

		if (wan6_teardown_needs_native_privacy_cleanup(wan6_ifname, IFNAME_SIT)) {
			errno = 0;
			operation_status = control_if_ipv6_privacy(wan6_ifname, 0);
			if (status == 0 && operation_status != 0)
				failure_errno = operation_status > 0 ? operation_status : (errno > 0 ? errno : EIO);
			status = route_status_accumulate(status, operation_status);
			if (operation_status != 0)
				logmessage("WAN IPv6", "failed to disable temporary IPv6 address privacy on previous interface %s (status=%d)",
					   wan6_ifname, operation_status);
		}
	}

	if (strcmp(wan6_ifname, IFNAME_SIT) == 0 && sit_if_exists) {
		errno = 0;
	operation_status = WAN6_EVAL_STATUS(eval("ip", "link", "set", "dev", IFNAME_SIT, "down"));
	if (status == 0 && operation_status != 0)
		failure_errno = operation_status > 0 ? operation_status : (errno > 0 ? errno : EIO);
		status = route_status_accumulate(status, operation_status);
		if (operation_status != 0)
			logmessage("WAN IPv6", "failed to bring SIT interface down (status=%d)",
				   operation_status);
	}

	errno = 0;
	operation_status = clear_if_route6(wan6_ifname);
	if (status == 0 && operation_status != 0)
		failure_errno = operation_status > 0 ? operation_status : (errno > 0 ? errno : EIO);
	status = route_status_accumulate(status, operation_status);
	if (operation_status != 0)
		logmessage("WAN IPv6", "failed to clear routes on %s (status=%d)",
			   wan6_ifname, operation_status);

	errno = 0;
	operation_status = clear_if_neigh6(wan6_ifname);
	if (status == 0 && operation_status != 0)
		failure_errno = operation_status > 0 ? operation_status : (errno > 0 ? errno : EIO);
	status = route_status_accumulate(status, operation_status);
	if (operation_status != 0)
		logmessage("WAN IPv6", "failed to clear neighbour entries on %s (status=%d)",
			   wan6_ifname, operation_status);

	errno = 0;
	operation_status = clear_if_addr6(wan6_ifname);
	if (status == 0 && operation_status != 0)
		failure_errno = operation_status > 0 ? operation_status : (errno > 0 ? errno : EIO);
	status = route_status_accumulate(status, operation_status);
	if (operation_status != 0)
		logmessage("WAN IPv6", "failed to clear addresses on %s (status=%d)",
			   wan6_ifname, operation_status);

	errno = 0;
	operation_status = stop_sit_tunnel();
	if (status == 0 && operation_status != 0)
		failure_errno = operation_status > 0 ? operation_status : (errno > 0 ? errno : EIO);
	status = route_status_accumulate(status, operation_status);
	if (operation_status != 0)
		logmessage("WAN IPv6", "failed to remove SIT tunnel (status=%d)",
			   operation_status);
	else {
		errno = 0;
		operation_status = wan6_sit_route4_cleanup(unit);
		if (status == 0 && operation_status != 0)
			failure_errno = operation_status > 0 ? operation_status : (errno > 0 ? errno : EIO);
		status = route_status_accumulate(status, operation_status);
		if (operation_status != 0)
			logmessage("WAN IPv6",
				   "failed to remove owned SIT endpoint route (status=%d)",
				   operation_status);
	}

	if (status == 0) {
		errno = 0;
		operation_status = wan6_clear_runtime_metadata(
			wan6_identity_set_value, NULL, unit, 1);
		if (status == 0 && operation_status != 0)
			failure_errno = operation_status > 0 ? operation_status : (errno > 0 ? errno : EIO);
		status = route_status_accumulate(status, operation_status);
		if (operation_status != 0)
			logmessage("WAN IPv6",
				   "failed to clear IPv6 metadata after teardown (status=%d)",
				   operation_status);
	}
	if (status != 0) {
		logmessage("WAN IPv6", "retaining IPv6 metadata after incomplete teardown (status=%d)",
			   status);
		errno = failure_errno > 0 ? failure_errno : EIO;
	}

	return status;
}

int
wan6_down(char *wan_ifname, int unit)
{
	return wan6_down_internal(wan_ifname, unit, NULL);
}

int
wan6_down_for_ppp_callback(char *ppp_ifname, int unit)
{
	if (!ppp_ifname || !ppp_ifname[0]) {
		errno = EINVAL;
		return EINVAL;
	}
	return wan6_down_internal(ppp_ifname, unit, ppp_ifname);
}



static int
wan6_lookup_lan_addr6_status(void *context, char *address,
			     size_t address_size, int *found)
{
	char *result;

	(void)context;
	if (!address || !found || address_size < INET6_ADDRSTRLEN + 5)
		return EINVAL;
	address[0] = '\0';
	*found = 0;
	errno = 0;
	result = get_ifaddr6(IFNAME_BR, 0, address);
	if (!result)
		return errno ? errno : 0;
	*found = 1;
	return 0;
}

static int
wan6_publish_dhcp_lan_addr6_snapshot(const char *address)
{
	static const char *const service_names[] = {
		"static", "dhcp6", "6in4", "6to4", "6rd"
	};
	struct nvram_transaction transaction;
	const char *service_value = NULL, *lan_auto_value = NULL;
	const char *current_address = NULL;
	char lan_auto_text[WAN6_STARTUP_INTEGER_TEXT_SIZE];
	int ipv6_type = IPV6_DISABLED, lan_auto_enabled = 0;
	int status = 0, end_status;

	if (!address)
		return EINVAL;
	/* An empty address is the explicit withdrawal sentinel for DHCPv6 LAN PD. */
	if (address[0]) {
		status = lan6_host_address_text_status(address);
		if (status != 0)
			return status;
	}

	errno = 0;
	if (nvram_transaction_begin(&transaction) != 0)
		return errno ? errno : EIO;

	status = wan6_dhcp_nvram_transaction_get_value(
		&transaction, "ip6_service", &service_value);
	if (status == 0)
		status = ipv6_service_type_parse_status(
			1, 0, service_value, service_names,
			(unsigned int)(sizeof(service_names) / sizeof(service_names[0])),
			IPV6_DISABLED, IPV6_NATIVE_STATIC, &ipv6_type);

	if (status == 0 && ipv6_type == IPV6_NATIVE_DHCP6) {
		status = wan6_dhcp_nvram_transaction_get_value(
			&transaction, "ip6_lan_auto", &lan_auto_value);
		if (status == 0)
			status = rc_wan_nvram_copy_text(
				lan_auto_value, lan_auto_text, sizeof(lan_auto_text));
		if (status == 0)
			status = rc_wan_nvram_parse_int_value(
				lan_auto_text, &lan_auto_enabled);
		if (status == 0)
			status = wan6_dhcp_flags_validate(&lan_auto_enabled, 1U);
	}

	if (status == 0 &&
	    wan6_lan_addr6_dhcp_update_allowed(
		    ipv6_type, IPV6_NATIVE_DHCP6, lan_auto_enabled)) {
		status = wan6_dhcp_nvram_transaction_get_value(
			&transaction, "lan_addr6", &current_address);
		if (status == 0 && strcmp(current_address, address) != 0)
			status = wan6_dhcp_nvram_transaction_set(
				&transaction, "lan_addr6", address);
	}

	errno = 0;
	if (nvram_transaction_end(&transaction) != 0) {
		end_status = errno ? errno : EIO;
		if (status == 0)
			status = end_status;
	}
	return status;
}

static int
wan6_publish_lan_addr6_status(void *context, const char *address)
{
	(void)context;
	return wan6_publish_dhcp_lan_addr6_snapshot(address);
}

int dhcp6c_main(int argc, char **argv)
{
	struct wan6_dhcp_callback_snapshot callback_snapshot;
	int ipv6_type, dns6_auto, lan6_auto;
	int callback_fd, unlock_status, callback_status = 0, saved_errno = 0;
	int dns_status, dns_errno, settings_status, lan_addr_status, unlock_errno;
	int callback_lock_poisoned;
	int dns_refresh_pending = 0;
	unsigned long generation;
	char *dns6_new;
	char addr6s[INET6_ADDRSTRLEN + 5];
	const char *callback_generation, *expected_ifname, *callback_ifname;
	const char *callback_reason;

	(void)argc;
	(void)argv;
	if (dhcp6c_callback_session_poisoned) {
		logmessage("DHCPv6 WAN Client",
			   "ignoring callback while previous generation transition remains unconfirmed");
		return 0;
	}
	callback_generation = getenv(DHCP6C_CALLBACK_GENERATION_ENV);
	expected_ifname = getenv(DHCP6C_CALLBACK_IFNAME_ENV);
	callback_ifname = getenv("interface");

	callback_fd = dhcp6c_callback_session_lock(DHCP6C_CALLBACK_STATE_FILE,
						    &generation, 0);
	if (callback_fd < 0) {
		logmessage("DHCPv6 WAN Client",
			   "refusing callback: session lock unavailable (errno=%d)",
			   errno ? errno : EIO);
		return -1;
	}
	if (dhcp6c_callback_session_lock_is_poisoned(
		    callback_fd, &callback_lock_poisoned) != 0) {
		saved_errno = errno > 0 ? errno : EIO;
		unlock_status = dhcp6c_callback_session_unlock(callback_fd);
		unlock_errno = unlock_status != 0 ? (errno > 0 ? errno : EIO) : 0;
		logmessage("DHCPv6 WAN Client",
			   "refusing callback because persistent lock state cannot be read (status=%d, unlock_errno=%d)",
			   saved_errno, unlock_errno);
		errno = dhcp6c_callback_primary_errno(saved_errno, unlock_errno);
		return -1;
	}
	if (callback_lock_poisoned) {
		logmessage("DHCPv6 WAN Client",
			   "ignoring callback while persistent generation poison marker is set");
		unlock_status = dhcp6c_callback_session_unlock(callback_fd);
		if (unlock_status != 0) {
			unlock_errno = errno > 0 ? errno : EIO;
			logmessage("DHCPv6 WAN Client",
				   "cannot release callback session lock after persistent poison check (errno=%d)",
				   unlock_errno);
			errno = unlock_errno;
			return -1;
		}
		return 0;
	}
	if (!dhcp6c_callback_generation_matches(callback_generation, generation,
						expected_ifname, callback_ifname)) {
		logmessage("DHCPv6 WAN Client", "ignoring stale callback on %s",
			   callback_ifname ? callback_ifname : "(unknown)");
		unlock_status = dhcp6c_callback_session_unlock(callback_fd);
		unlock_errno = unlock_status != 0 ? (errno > 0 ? errno : EIO) : 0;
		if (unlock_status != 0) {
			logmessage("DHCPv6 WAN Client",
				   "cannot release callback session lock after rejecting stale callback (unlock_errno=%d)",
				   unlock_errno);
			errno = dhcp6c_callback_primary_errno(0, unlock_errno);
			return -1;
		}
		return 0;
	}

	callback_reason = getenv("REASON");
	settings_status = wan6_read_dhcp_callback_snapshot(
		&callback_snapshot,
		!(callback_reason != NULL &&
		  strcmp(callback_reason, "LAN_PD_EXPIRE") == 0));
	if (settings_status != 0) {
		saved_errno = settings_status;
		logmessage("DHCPv6 WAN Client",
			   "refusing callback because coherent IPv6 and DHCP settings cannot be read (status=%d)",
			   settings_status);
		unlock_status = dhcp6c_callback_session_unlock(callback_fd);
		unlock_errno = unlock_status != 0 ? (errno > 0 ? errno : EIO) : 0;
		if (unlock_status != 0)
			logmessage("DHCPv6 WAN Client",
				   "cannot release callback session lock after settings snapshot failure (status=%d, unlock_errno=%d)",
				   settings_status, unlock_errno);
		errno = dhcp6c_callback_primary_errno(saved_errno, unlock_errno);
		return -1;
	}
	ipv6_type = callback_snapshot.ipv6_type;
	if (ipv6_type != IPV6_NATIVE_DHCP6) {
		unlock_status = dhcp6c_callback_session_unlock(callback_fd);
		unlock_errno = unlock_status != 0 ? (errno > 0 ? errno : EIO) : 0;
		if (unlock_status != 0) {
			logmessage("DHCPv6 WAN Client",
				   "cannot release callback session lock for non-DHCPv6 callback (ipv6_type=%d, unlock_errno=%d)",
				   ipv6_type, unlock_errno);
			errno = dhcp6c_callback_primary_errno(0, unlock_errno);
			return -1;
		}
		return 0;
	}
	lan6_auto = callback_snapshot.lan6_auto;
	/* A natural PD expiry carries no replacement DNS lease. */
	dns6_auto = (callback_reason != NULL &&
		     strcmp(callback_reason, "LAN_PD_EXPIRE") == 0) ?
			0 : callback_snapshot.dns6_auto;

	if (lan6_auto) {
		lan_addr_status = wan6_identity_publish_lan_addr6(
			wan6_lookup_lan_addr6_status,
			wan6_publish_lan_addr6_status,
			NULL, addr6s, sizeof(addr6s));
		if (lan_addr_status != 0) {
			saved_errno = lan_addr_status;
			callback_status = -1;
			logmessage("DHCPv6 WAN Client",
				   "cannot read or publish automatic LAN address state (status=%d)",
				   lan_addr_status);
		}
	}

	if (dns6_auto) {
		dns6_new = getenv("new_domain_name_servers");
		dns_status = store_wan_dns6(dns6_new);
		dns_refresh_pending = wan6_dns_refresh_required(dns_status);
		if (!dns_refresh_pending && dns_status < 0) {
			dns_errno = errno ? errno : EIO;
			if (callback_status == 0) {
				callback_status = dns_status;
				saved_errno = dns_errno;
			}
			logmessage("DHCPv6 WAN Client",
				   "rejecting invalid DHCPv6 DNS server list (errno=%d)",
				   dns_errno);
		}
	}

	unlock_status = dhcp6c_callback_session_unlock(callback_fd);
	unlock_errno = unlock_status != 0 ? (errno > 0 ? errno : EIO) : 0;

	/*
	 * The IPv6 restart path owns the DNSMasq lifecycle lock before stopping
	 * dhcp6c. Never wait for that lock while holding the callback-session
	 * lock: release the callback fence first, then reconcile resolver state.
	 */
	if (wan6_dhcp_callback_refresh_dns_after_unlock(
		dns_refresh_pending, unlock_status)) {
		refresh_resolvconf_nonfatal("DHCPv6 DNS reconciliation", 0);
	} else if (dns_refresh_pending) {
		logmessage("DHCPv6 WAN Client",
			   "skipping DNS reconciliation because callback-session unlock was not confirmed (status=%d)",
			   unlock_status);
	}
	if (callback_status < 0) {
		if (unlock_status != 0)
			logmessage("DHCPv6 WAN Client",
				   "callback operation and session lock release failed (status=%d, callback_errno=%d, unlock_errno=%d)",
				   callback_status, saved_errno, unlock_errno);
		errno = dhcp6c_callback_primary_errno(saved_errno, unlock_errno);
		return callback_status;
	}
	if (unlock_status != 0) {
		logmessage("DHCPv6 WAN Client",
			   "cannot release callback session lock after successful callback (errno=%d)",
			   unlock_errno);
		errno = dhcp6c_callback_primary_errno(0, unlock_errno);
		return -1;
	}
	return 0;
}


/*
 * dhcp6c daemonizes before its child validates configuration, DUID state and
 * interface-bound sockets. A successful eval() confirms only the launcher.
 */
static enum process_presence
dhcp6c_start_process_scan(void *context, int *scan_error)
{
	struct process_snapshot snapshot;
	enum process_presence presence;
	int saved_error;

	(void)context;
	presence = process_inventory_scan("dhcp6c", &snapshot);
	saved_error = snapshot.error > 0 ? snapshot.error : EIO;
	if (presence != PROCESS_PRESENCE_RUNNING &&
	    presence != PROCESS_PRESENCE_ABSENT)
		presence = PROCESS_PRESENCE_UNKNOWN;
	process_snapshot_release(&snapshot);
	if (scan_error)
		*scan_error = presence == PROCESS_PRESENCE_UNKNOWN ? saved_error : 0;
	if (presence == PROCESS_PRESENCE_UNKNOWN)
		errno = saved_error;
	return presence;
}

static int
dhcp6c_start_wait(void *context, unsigned int seconds)
{
	(void)context;
	return service_wait_seconds(seconds);
}

static int
dhcp6c_start_rollback_stop(void *context)
{
	char *service_names[] = { "dhcp6c", NULL };

	(void)context;
	return kill_services(service_names, 16, 0);
}

static int
dhcp6c_start_postcondition(void)
{
	int status;

	status = detached_daemon_start_postcondition_with_ops(
		0, dhcp6c_start_process_scan, dhcp6c_start_wait, NULL,
		PROCESS_PRESENCE_START_INITIAL_WAIT_SECONDS,
		PROCESS_PRESENCE_START_RETRY_WAIT_SECONDS,
		PROCESS_PRESENCE_START_PROBE_ATTEMPTS);
	if (status != 0) {
		if (status < 0)
			status = errno > 0 ? errno : EIO;
		errno = status;
		logmessage("DHCPv6 WAN Client",
			   "dhcp6c launcher succeeded but daemon readiness was not confirmed (status=%d)",
			   status);
	}
	return status;
}

static int
dhcp6c_start_failure_recover(int start_status, int start_errno,
			     enum process_presence *final_state_out)
{
	int stop_status = 0, stop_errno = 0, scan_error = 0;
	int saved_errno, result;
	enum process_presence final_state = PROCESS_PRESENCE_UNKNOWN;

	result = detached_daemon_start_rollback_with_grace_ops_and_errno(
		start_status, start_errno, dhcp6c_start_rollback_stop,
		dhcp6c_start_process_scan, dhcp6c_start_wait, NULL,
		PROCESS_PRESENCE_START_RETRY_WAIT_SECONDS, 3U,
		&stop_status, &stop_errno, &final_state, &scan_error);
	saved_errno = errno > 0 ? errno : EIO;
	if (final_state == PROCESS_PRESENCE_ABSENT)
		logmessage("DHCPv6 WAN Client",
			   "startup rollback confirmed dhcp6c absent (stop_status=%d, stop_errno=%d)",
			   stop_status, stop_errno);
	else
		logmessage("DHCPv6 WAN Client",
			   "startup rollback incomplete (primary_status=%d, stop_status=%d, stop_errno=%d, process_state=%d, scan_error=%d)",
			   start_status, stop_status, stop_errno, final_state, scan_error);
	if (final_state_out)
		*final_state_out = final_state;
	errno = saved_errno;
	return result;
}

static int
start_dhcp6c_with_settings(
	char *wan_ifname, int *client_started,
	int wan6_dhcp, int dns6_auto, int lan6_auto,
	const char *wan_hwaddr_snapshot)
{
	FILE *fp;
	int duid_fd, session_fd, start_status, unlock_status;
	int client_stop_required;
	int launch_status;
	int dhcp_flags[3], settings_status;
	int sla_id, sla_len;
	int duid_error, saved_errno, start_errno, cleanup_errno;
	int generation_active, env_cleanup_status;
	int callback_lock_retained = 0;
	int process_scan_error, presence_status, unlock_errno;
	struct process_snapshot process_snapshot;
	enum process_presence client_presence;
	enum process_presence client_final_presence = PROCESS_PRESENCE_UNKNOWN;
	unsigned int ia_id;
	unsigned long generation;
	unsigned char ea[ETHER_ADDR_LEN];
	char validated_ifname[IFNAMSIZ];
	int ifname_status;
	const char *conf_file = "/etc/dhcp6c.conf";
	const char *duid_file = "/tmp/dhcp6c_duid";
	char staged_path[] = "/etc/.dhcp6c.conf.XXXXXX";
	char generation_text[sizeof(unsigned long) * CHAR_BIT + 2];

	if (!client_started) {
		errno = EINVAL;
		return -1;
	}
	*client_started = 0;
	if (!wan_ifname || !wan_ifname[0]) {
		errno = EINVAL;
		return -1;
	}

	/*
	 * The interface name is emitted as a bare token in dhcp6c.conf. Validate
	 * it at this writer boundary instead of relying solely on upstream callers.
	 */
	ifname_status = wan_ifname_copy(validated_ifname,
					 sizeof(validated_ifname), wan_ifname);
	if (ifname_status != 0) {
		saved_errno = ifname_status > 0 ? ifname_status : EIO;
		errno = saved_errno;
		logmessage("DHCPv6 WAN Client",
			   "refusing client startup for invalid interface token (status=%d)",
			   ifname_status);
		errno = saved_errno;
		return -1;
	}
	wan_ifname = validated_ifname;

	dhcp_flags[0] = wan6_dhcp;
	dhcp_flags[1] = dns6_auto;
	dhcp_flags[2] = lan6_auto;
	settings_status = wan6_dhcp_flags_validate(dhcp_flags, 3U);
	if (settings_status != 0) {
		saved_errno = settings_status > 0 ? settings_status : EIO;
		errno = saved_errno;
		logmessage("DHCPv6 WAN Client",
			   "refusing startup with invalid DHCPv6 configuration snapshot (status=%d)",
			   settings_status);
		errno = saved_errno;
		return -1;
	}
	wan6_dhcp = dhcp_flags[0];
	dns6_auto = dhcp_flags[1];
	lan6_auto = dhcp_flags[2];

	if (!wan6_dhcp && !dns6_auto && !lan6_auto)
		return 0; /* No DHCPv6 client work is configured. */

	if (!wan_hwaddr_snapshot) {
		errno = EINVAL;
		return EINVAL;
	}

	
	errno = 0;
	session_fd = dhcp6c_callback_session_lock_owner(&generation, 1);
	if (session_fd < 0) {
		saved_errno = dhcp6c_callback_negative_status_errno(-1, errno);
		logmessage("DHCPv6 WAN Client",
			   "cannot lock callback session before startup (errno=%d)",
			   saved_errno);
		errno = saved_errno;
		return -1;
	}

	/*
	 * The callback lock serializes start/stop generations, but it does not
	 * itself prove that the previous dhcp6c process exited. A second start
	 * could otherwise launch another client after acquiring the lock.
	 */
	client_presence = process_inventory_scan("dhcp6c", &process_snapshot);
	process_scan_error = process_snapshot.error;
	process_snapshot_release(&process_snapshot);
	presence_status = dhcp6c_start_presence_status(
		client_presence == PROCESS_PRESENCE_ABSENT,
		client_presence == PROCESS_PRESENCE_RUNNING,
		process_scan_error);
	if (presence_status != 0) {
		saved_errno = presence_status;
		if (client_presence == PROCESS_PRESENCE_RUNNING)
			logmessage("DHCPv6 WAN Client",
				   "refusing duplicate client start while dhcp6c is already running");
		else
			logmessage("DHCPv6 WAN Client",
				   "refusing client start because process inventory is unknown (scan_error=%d)",
				   process_scan_error);
		unlock_status = dhcp6c_callback_session_unlock_safe(session_fd);
		unlock_errno = unlock_status != 0 ? (errno ? errno : EIO) : 0;
		if (unlock_status != 0)
			logmessage("DHCPv6 WAN Client",
				   "cannot release callback session lock after start preflight failure (errno=%d)",
				   unlock_errno);
		errno = dhcp6c_callback_primary_errno(saved_errno, unlock_errno);
		return -1;
	}

	generation_active = 0;
	if (dhcp6c_callback_session_advance(session_fd, &generation, &callback_lock_retained) != 0)
		goto session_failed;
	generation_active = 1;
	if (dhcp6c_callback_generation_format(generation, generation_text,
					      sizeof(generation_text)) != 0)
		goto session_failed;

	ia_id = 0;
	sla_id = 1;
	sla_len = 0; /* auto prefix always /64 */

	/*
	 * BusyBox get_duid() trusts an existing DUID_FILE and reuses it without
	 * comparing it to the current WAN hardware identity. Clear the previous
	 * client identity even when no usable WAN MAC override exists; in that
	 * case get_duid() must generate a fresh DUID from current hardware.
	 * Keep /tmp cleanup bounded and do not follow a raced-in symlink.
	 */
	if (config_file_unlink_staged(duid_file) != 0) {
		duid_error = errno ? errno : EIO;
		logmessage("DHCPv6 WAN Client",
			   "cannot remove stale DUID file (errno=%d)", duid_error);
		errno = duid_error;
		goto session_failed;
	}

	if (ether_atoe(wan_hwaddr_snapshot, ea)) {
		uint16_t duid_len;
		struct {
			uint16_t type;
			uint16_t hwtype;
		} __attribute__ ((__packed__)) duid3;
		int duid_write_status, duid_write_errno;
		int duid_close_status, duid_close_errno;
		int duid_unlink_status, duid_unlink_errno;

		/* generate IAID from the last 20 bits of WAN MAC */
		ia_id = ((unsigned int)(ea[3] & 0x0f) << 16) |
			((unsigned int)(ea[4]) << 8) |
			((unsigned int)(ea[5]));

		/* create DUID from WAN MAC */
		duid_len = sizeof(duid3) + ETHER_ADDR_LEN;
		duid3.type = htons(3);	/* DUID-LL */
		duid3.hwtype = htons(1);	/* Ethernet */


		duid_fd = dhcp6c_duid_open_create(duid_file);
		if (duid_fd < 0) {
			duid_error = errno ? errno : EIO;
			logmessage("DHCPv6 WAN Client",
				   "cannot safely create DUID file (errno=%d)", duid_error);
			errno = duid_error;
			goto session_failed;
		}

		fp = fdopen(duid_fd, "wb");
		if (!fp) {
			duid_error = errno ? errno : EIO;
			duid_close_status = close(duid_fd);
			duid_close_errno = duid_close_status != 0 ? (errno ? errno : EIO) : 0;
			duid_unlink_status = config_file_unlink_staged(duid_file);
			duid_unlink_errno = duid_unlink_status != 0 ? (errno ? errno : EIO) : 0;
			if (duid_close_status != 0)
				logmessage("DHCPv6 WAN Client",
					   "cannot close DUID descriptor after stream setup failure (errno=%d)",
					   duid_close_errno);
			if (duid_unlink_status != 0 && duid_unlink_errno != ENOENT)
				logmessage("DHCPv6 WAN Client",
					   "cannot remove incomplete DUID after stream setup failure (errno=%d)",
					   duid_unlink_errno);
			duid_error = dhcp6c_duid_failure_errno(
				duid_error, duid_close_status, duid_close_errno,
				duid_unlink_status, duid_unlink_errno);
			logmessage("DHCPv6 WAN Client",
				   "cannot open DUID stream (errno=%d)", duid_error);
			errno = duid_error;
			goto session_failed;
		}

		duid_write_status = 0;
		duid_write_errno = 0;
		errno = 0;
		if (fwrite(&duid_len, sizeof(duid_len), 1, fp) != 1) {
			duid_write_status = -1;
			duid_write_errno = errno ? errno : EIO;
		}
		if (duid_write_status == 0) {
			errno = 0;
			if (fwrite(&duid3, sizeof(duid3), 1, fp) != 1) {
				duid_write_status = -1;
				duid_write_errno = errno ? errno : EIO;
			}
		}
		if (duid_write_status == 0) {
			errno = 0;
			if (fwrite(&ea, ETHER_ADDR_LEN, 1, fp) != 1) {
				duid_write_status = -1;
				duid_write_errno = errno ? errno : EIO;
			}
		}
		errno = 0;
		duid_close_status = fclose(fp);
		duid_close_errno = errno;
		duid_error = dhcp6c_duid_file_write_status(
			duid_write_status, duid_write_errno,
			duid_close_status, duid_close_errno);
		if (duid_error != 0) {
			duid_unlink_status = config_file_unlink_staged(duid_file);
			duid_unlink_errno = duid_unlink_status != 0 ? (errno ? errno : EIO) : 0;
			if (duid_unlink_status != 0 && duid_unlink_errno != ENOENT)
				logmessage("DHCPv6 WAN Client",
					   "cannot remove incomplete DUID after write failure (errno=%d)",
					   duid_unlink_errno);
			duid_error = dhcp6c_duid_failure_errno(
				duid_error, 0, 0, duid_unlink_status, duid_unlink_errno);
			logmessage("DHCPv6 WAN Client",
				   "incomplete DUID file write (errno=%d)", duid_error);
			errno = duid_error;
			goto session_failed;
		}
	}

	if (dhcp6c_config_file_open_staged(staged_path, &fp) != 0) {
		saved_errno = errno ? errno : EIO;
		logmessage("DHCPv6 WAN Client",
			   "cannot safely stage client configuration (errno=%d)", saved_errno);
		errno = saved_errno;
		goto session_failed;
	}

	fprintf(fp, "interface %s {\n", wan_ifname);
	if (wan6_dhcp)
		fprintf(fp, " send ia-na %d;\n", ia_id);
	if (lan6_auto)
		fprintf(fp, " send ia-pd %d;\n", ia_id);
	if (wan6_dhcp || lan6_auto)
		fprintf(fp, " send rapid-commit;\n");
	else
		fprintf(fp, " information-only ;\n"); /* space needed for dhcp6c port in busybox */
	if (dns6_auto)
		fprintf(fp, " request domain-name-servers;\n");
	fprintf(fp,
		" script \"%s\";\n"
		"};\n",
		SCRIPT_DHCP6C_WAN
	);
	if (wan6_dhcp)
		fprintf(fp, "id-assoc na %d { };\n", ia_id);
	if (lan6_auto)
		fprintf(fp,
			"id-assoc pd %d {\n"
			" prefix-interface %s {\n"
			"  sla-id %d;\n"
			"  sla-len %d;\n"
			" };\n"
			"};\n",
			ia_id,
			IFNAME_BR,
			sla_id,
			sla_len
		);

	if (dhcp6c_config_file_publish(fp, staged_path, conf_file) != 0) {
		saved_errno = errno ? errno : EIO;
		logmessage("DHCPv6 WAN Client",
			   "cannot publish complete client configuration (errno=%d)", saved_errno);
		errno = saved_errno;
		goto session_failed;
	}

	if (setenv(DHCP6C_CALLBACK_GENERATION_ENV, generation_text, 1) != 0)
		goto session_failed;
	if (setenv(DHCP6C_CALLBACK_IFNAME_ENV, wan_ifname, 1) != 0)
		goto session_failed;

	logmessage("DHCPv6 WAN Client", "starting on wan (%s) ...", wan_ifname);
	errno = 0;
	launch_status = eval("/sbin/dhcp6c", "-D", "LL", wan_ifname);
	start_errno = rc_service_eval_failure_errno(launch_status, errno);
	start_status = launch_status == 0 ? 0 : start_errno;
	env_cleanup_status = dhcp6c_callback_environment_clear(
		DHCP6C_CALLBACK_IFNAME_ENV, DHCP6C_CALLBACK_GENERATION_ENV, unsetenv);
	cleanup_errno = env_cleanup_status != 0 ? (errno ? errno : EIO) : 0;
	saved_errno = dhcp6c_callback_start_errno(start_status, start_errno,
							 env_cleanup_status, cleanup_errno);
	client_stop_required = dhcp6c_callback_start_requires_stop(
		launch_status, env_cleanup_status);
	if (env_cleanup_status != 0) {
		if (client_stop_required)
			start_status = -1;
		logmessage("DHCPv6 WAN Client",
			   "cannot clear temporary callback environment after client start (errno=%d)",
			   cleanup_errno);
	}
	if (start_status == 0) {
		start_status = dhcp6c_start_postcondition();
		if (start_status != 0) {
			saved_errno = errno > 0 ? errno :
				(start_status > 0 ? start_status : EIO);
			client_stop_required = 1;
		}
	}
	if (start_status != 0) {
		if (dhcp6c_callback_session_advance(session_fd, &generation, &callback_lock_retained) != 0)
			logmessage("DHCPv6 WAN Client",
				   "cannot advance callback generation after client start failure (errno=%d)", errno ? errno : EIO);
		if (client_stop_required) {
			(void)dhcp6c_start_failure_recover(
				start_status, saved_errno, &client_final_presence);
			*client_started =
				client_final_presence != PROCESS_PRESENCE_ABSENT;
		} else {
			*client_started = dhcp6c_callback_start_owns_client(
				launch_status, 0, 0);
		}
		if (callback_lock_retained) {
			logmessage("DHCPv6 WAN Client",
				   "retaining callback session lock: callback generation transition failed after start failure");
		} else {
			unlock_status = dhcp6c_callback_session_unlock_safe(session_fd);
			if (unlock_status != 0)
				logmessage("DHCPv6 WAN Client",
					   "cannot release callback session lock after start failure (errno=%d)",
					   errno ? errno : EIO);
		}
		if (saved_errno)
			errno = saved_errno;
		return start_status;
	}

	*client_started = dhcp6c_callback_start_owns_client(
		launch_status, 0, 0);
	errno = 0;
	unlock_status = dhcp6c_callback_session_unlock_safe(session_fd);
	if (unlock_status != 0) {
		saved_errno = dhcp6c_callback_negative_status_errno(-1, errno);
		logmessage("DHCPv6 WAN Client",
			   "cannot release callback session lock after client start (errno=%d)",
			   saved_errno);
		errno = saved_errno;
		return -1;
	}
	return 0;

session_failed:
	saved_errno = errno ? errno : EIO;
	if (dhcp6c_callback_environment_clear(
		DHCP6C_CALLBACK_IFNAME_ENV, DHCP6C_CALLBACK_GENERATION_ENV, unsetenv) != 0)
		logmessage("DHCPv6 WAN Client",
			   "cannot clear temporary callback environment during startup rollback (errno=%d)",
			   errno ? errno : EIO);
	if (generation_active &&
	    dhcp6c_callback_session_advance(session_fd, &generation, &callback_lock_retained) != 0)
		logmessage("DHCPv6 WAN Client",
			   "cannot advance callback generation after startup failure (errno=%d)", errno ? errno : EIO);
	if (callback_lock_retained) {
		logmessage("DHCPv6 WAN Client",
			   "retaining callback session lock: callback generation transition failed during startup rollback");
	} else {
		unlock_status = dhcp6c_callback_session_unlock_safe(session_fd);
		if (unlock_status != 0)
			logmessage("DHCPv6 WAN Client",
				   "cannot release callback session lock after startup failure (errno=%d)",
				   errno ? errno : EIO);
	}
	errno = saved_errno;
	return -1;
}

int start_dhcp6c(char *wan_ifname, int *client_started)
{
	struct wan6_dhcp_startup_values settings_snapshot;
	char validated_ifname[IFNAMSIZ];
	int settings_status, ifname_status, saved_errno;

	if (!client_started) {
		errno = EINVAL;
		return -1;
	}
	*client_started = 0;
	if (!wan_ifname || !wan_ifname[0]) {
		errno = EINVAL;
		return -1;
	}
	ifname_status = wan_ifname_copy(validated_ifname,
					 sizeof(validated_ifname), wan_ifname);
	if (ifname_status != 0) {
		saved_errno = ifname_status > 0 ? ifname_status : EIO;
		errno = saved_errno;
		logmessage("DHCPv6 WAN Client",
			   "refusing client startup for invalid interface token (status=%d)",
			   ifname_status);
		errno = saved_errno;
		return -1;
	}
	settings_status = wan6_read_dhcp_startup_values_snapshot(
		&settings_snapshot);
	if (settings_status != 0) {
		saved_errno = settings_status > 0 ? settings_status : EIO;
		errno = saved_errno;
		logmessage("DHCPv6 WAN Client",
			   "cannot read DHCPv6 client configuration flags; refusing startup (status=%d)",
			   settings_status);
		errno = saved_errno;
		return -1;
	}
	return start_dhcp6c_with_settings(
		validated_ifname, client_started,
		settings_snapshot.wan_dhcp_enabled,
		settings_snapshot.dns6_auto, settings_snapshot.lan6_auto,
		settings_snapshot.wan_hwaddr);
}

int stop_dhcp6c(void)
{
	char *svcs[] = { "dhcp6c", NULL };
	unsigned long generation;
	int session_fd, stop_status, stop_errno, unlock_status, saved_errno;
	int unlock_errno = 0;
	int callback_lock_retained = 0;

	errno = 0;
	session_fd = dhcp6c_callback_session_lock_owner(&generation, 1);
	if (session_fd < 0) {
		saved_errno = dhcp6c_callback_negative_status_errno(-1, errno);
		logmessage("DHCPv6 WAN Client",
			   "cannot lock callback session before stop (errno=%d)",
			   saved_errno);
		errno = saved_errno;
		return -1;
	}

	/*
	 * Keep the old callback token valid if dhcp6c could not be stopped.
	 * Children waiting on this lock must still be able to finish the active
	 * lease transition when the stop operation fails.
	 */
	errno = 0;
	stop_status = kill_services(svcs, 16, 0);
	stop_errno = dhcp6c_callback_negative_status_errno(stop_status, errno);
	if (stop_status == 0 &&
	    dhcp6c_callback_session_advance(session_fd, &generation, &callback_lock_retained) != 0) {
		saved_errno = errno ? errno : EIO;
		unlock_errno = 0;
		if (callback_lock_retained) {
			logmessage("DHCPv6 WAN Client",
				   "retaining callback session lock: callback generation could not be advanced after client stop");
		} else {
			unlock_status = dhcp6c_callback_session_unlock_safe(session_fd);
			if (unlock_status != 0) {
				unlock_errno = errno ? errno : EIO;
				logmessage("DHCPv6 WAN Client",
					   "cannot release callback session lock after successful client stop (errno=%d)",
					   unlock_errno);
			}
		}
		logmessage("DHCPv6 WAN Client",
			   "client stopped but callback generation advance failed (errno=%d)",
			   saved_errno);
		errno = dhcp6c_callback_primary_errno(saved_errno, unlock_errno);
		return -1;
	}

	/* Fence waiting callbacks only after the old client stopped successfully. */
	unlock_status = dhcp6c_callback_session_unlock_safe(session_fd);
	if (unlock_status != 0) {
		unlock_errno = errno ? errno : EIO;
		logmessage("DHCPv6 WAN Client",
			   "cannot release callback session lock after client stop (errno=%d)",
			   unlock_errno);
		if (stop_status == 0)
			stop_status = unlock_errno;
	}
	if (stop_status != 0)
		logmessage("DHCPv6 WAN Client",
			   "client stop or callback-lock release incomplete (status=%d, stop_errno=%d, unlock_errno=%d)",
			   stop_status, stop_errno, unlock_errno);
	if (stop_status < 0)
		errno = stop_errno;
	return stop_status;
}

#endif

