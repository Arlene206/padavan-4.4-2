#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include <string.h>

#include "wan6_identity_policy.h"

struct fake_identity_backend {
	int set_status[4];
	int set_errno[4];
	int set_calls;
	int stop_status;
	int stop_calls;
	int unit[4];
	char names[4][16];
	char values[4][32];
};

static int
fake_set_value(void *opaque, int unit, const char *param_name,
		const char *value)
{
	struct fake_identity_backend *fake = (struct fake_identity_backend *)opaque;
	int call = fake->set_calls++;

	assert(call >= 0 && call < 4);
	fake->unit[call] = unit;
	snprintf(fake->names[call], sizeof(fake->names[call]), "%s", param_name);
	snprintf(fake->values[call], sizeof(fake->values[call]), "%s", value);
	if (fake->set_errno[call] > 0)
		errno = fake->set_errno[call];
	return fake->set_status[call];
}

static int
fake_stop_sit(void *opaque)
{
	struct fake_identity_backend *fake = (struct fake_identity_backend *)opaque;

	++fake->stop_calls;
	return fake->stop_status;
}


struct fake_wan6_addr_lookup {
	int status;
	int found;
	int calls;
	const char *address;
	char ifname[16];
};

static int
fake_wan6_get_addr6(void *opaque, const char *ifname, char *address,
		    int *found)
{
	struct fake_wan6_addr_lookup *fake =
		(struct fake_wan6_addr_lookup *)opaque;

	++fake->calls;
	snprintf(fake->ifname, sizeof(fake->ifname), "%s", ifname);
	if (fake->address)
		snprintf(address, 64, "%s", fake->address);
	*found = fake->found;
	return fake->status;
}

static void
test_wan6_address_host_read_error_fails_closed(void)
{
	struct fake_wan6_addr_lookup fake;
	char address[64] = "stale";
	const char *host = "stale";

	memset(&fake, 0, sizeof(fake));
	fake.found = 1;
	fake.address = "2001:db8::1/64";
	assert(wan6_identity_resolve_addr6_host(
		EACCES, "ppp0", address, &host,
		fake_wan6_get_addr6, &fake) == EACCES);
	assert(host == NULL && address[0] == '\0');
	assert(fake.calls == 0);
}

static void
test_wan6_address_host_missing_interface_keeps_fallback_eligible(void)
{
	struct fake_wan6_addr_lookup fake;
	char address[64] = "stale";
	const char *host = "stale";

	memset(&fake, 0, sizeof(fake));
	assert(wan6_identity_resolve_addr6_host(
		0, "", address, &host,
		fake_wan6_get_addr6, &fake) == 0);
	assert(host == NULL && address[0] == '\0');
	assert(fake.calls == 0);
}

static void
test_wan6_address_host_extracts_prefix_free_public_address(void)
{
	struct fake_wan6_addr_lookup fake;
	char address[64] = "";
	const char *host = NULL;

	memset(&fake, 0, sizeof(fake));
	fake.found = 1;
	fake.address = "2001:db8::1/64";
	assert(wan6_identity_resolve_addr6_host(
		0, "ppp0", address, &host,
		fake_wan6_get_addr6, &fake) == 0);
	assert(fake.calls == 1 && strcmp(fake.ifname, "ppp0") == 0);
	assert(host == address && strcmp(host, "2001:db8::1") == 0);
}

static void
test_wan6_address_host_does_not_hide_address_enumeration_error(void)
{
	struct fake_wan6_addr_lookup fake;
	char address[64] = "stale";
	const char *host = "stale";

	memset(&fake, 0, sizeof(fake));
	fake.status = EIO;
	assert(wan6_identity_resolve_addr6_host(
		0, "ppp0", address, &host,
		fake_wan6_get_addr6, &fake) == EIO);
	assert(fake.calls == 1);
	assert(host == NULL && address[0] == '\0');
}

static void
test_wan6_address_host_no_address_is_a_non_error(void)
{
	struct fake_wan6_addr_lookup fake;
	char address[64] = "stale";
	const char *host = "stale";

	memset(&fake, 0, sizeof(fake));
	assert(wan6_identity_resolve_addr6_host(
		0, "ppp0", address, &host,
		fake_wan6_get_addr6, &fake) == 0);
	assert(fake.calls == 1 && host == NULL);
}

static void
test_wan6_address_host_rejects_invalid_arguments(void)
{
	struct fake_wan6_addr_lookup fake;
	char address[64];
	const char *host = NULL;

	memset(&fake, 0, sizeof(fake));
	assert(wan6_identity_resolve_addr6_host(
		0, NULL, address, &host,
		fake_wan6_get_addr6, &fake) == EINVAL);
	assert(wan6_identity_resolve_addr6_host(
		0, "ppp0", NULL, &host,
		fake_wan6_get_addr6, &fake) == EINVAL);
	assert(fake.calls == 0);
}


struct fake_lan_addr6_backend {
	int lookup_status;
	int found;
	int publish_status;
	int lookup_calls;
	int publish_calls;
	const char *address;
	char published[64];
};

static int
fake_lan_addr6_lookup(void *opaque, char *address, size_t address_size,
		      int *found)
{
	struct fake_lan_addr6_backend *fake =
		(struct fake_lan_addr6_backend *)opaque;

	++fake->lookup_calls;
	if (fake->lookup_status != 0)
		return fake->lookup_status;
	*found = fake->found;
	if (fake->found && fake->address) {
		if (strlen(fake->address) >= address_size)
			return ENAMETOOLONG;
		snprintf(address, address_size, "%s", fake->address);
	}
	return 0;
}

static int
fake_lan_addr6_publish(void *opaque, const char *address)
{
	struct fake_lan_addr6_backend *fake =
		(struct fake_lan_addr6_backend *)opaque;

	++fake->publish_calls;
	snprintf(fake->published, sizeof(fake->published), "%s", address);
	return fake->publish_status;
}

static void
test_dhcp_lan_addr6_publication_requires_active_automatic_mode(void)
{
	assert(wan6_lan_addr6_dhcp_update_allowed(2, 2, 1) == 1);
	assert(wan6_lan_addr6_dhcp_update_allowed(2, 2, 0) == 0);
	assert(wan6_lan_addr6_dhcp_update_allowed(1, 2, 1) == 0);
	assert(wan6_lan_addr6_dhcp_update_allowed(0, 2, 1) == 0);
	assert(wan6_lan_addr6_dhcp_update_allowed(2, 2, 2) == 0);
}

static void
test_lan_addr6_read_error_is_not_a_successful_noop(void)
{
	struct fake_lan_addr6_backend fake;
	char address[64] = "stale";

	memset(&fake, 0, sizeof(fake));
	fake.lookup_status = EIO;
	fake.found = 1;
	fake.address = "2001:db8::10/64";
	assert(wan6_identity_publish_lan_addr6(
		fake_lan_addr6_lookup, fake_lan_addr6_publish,
		&fake, address, sizeof(address)) == EIO);
	assert(fake.lookup_calls == 1 && fake.publish_calls == 0);
	assert(address[0] == '\0');
}

static void
test_lan_addr6_clean_miss_clears_withdrawn_address(void)
{
	struct fake_lan_addr6_backend fake;
	char address[64] = "stale";

	memset(&fake, 0, sizeof(fake));
	assert(wan6_identity_publish_lan_addr6(
		fake_lan_addr6_lookup, fake_lan_addr6_publish,
		&fake, address, sizeof(address)) == 0);
	assert(fake.lookup_calls == 1 && fake.publish_calls == 1);
	assert(fake.published[0] == '\0');
	assert(address[0] == '\0');
}

static void
test_lan_addr6_clean_miss_clear_failure_is_reported(void)
{
	struct fake_lan_addr6_backend fake;
	char address[64] = "stale";

	memset(&fake, 0, sizeof(fake));
	fake.publish_status = EIO;
	assert(wan6_identity_publish_lan_addr6(
		fake_lan_addr6_lookup, fake_lan_addr6_publish,
		&fake, address, sizeof(address)) == EIO);
	assert(fake.lookup_calls == 1 && fake.publish_calls == 1);
	assert(fake.published[0] == '\0');
	assert(address[0] == '\0');
}

static void
test_lan_addr6_success_publishes_one_complete_address(void)
{
	struct fake_lan_addr6_backend fake;
	char address[64] = "";

	memset(&fake, 0, sizeof(fake));
	fake.found = 1;
	fake.address = "2001:db8::10/64";
	assert(wan6_identity_publish_lan_addr6(
		fake_lan_addr6_lookup, fake_lan_addr6_publish,
		&fake, address, sizeof(address)) == 0);
	assert(fake.lookup_calls == 1 && fake.publish_calls == 1);
	assert(strcmp(fake.published, "2001:db8::10/64") == 0);
}

static void
test_lan_addr6_publish_error_is_propagated(void)
{
	struct fake_lan_addr6_backend fake;
	char address[64] = "";

	memset(&fake, 0, sizeof(fake));
	fake.found = 1;
	fake.address = "2001:db8::10/64";
	fake.publish_status = EACCES;
	assert(wan6_identity_publish_lan_addr6(
		fake_lan_addr6_lookup, fake_lan_addr6_publish,
		&fake, address, sizeof(address)) == EACCES);
	assert(fake.publish_calls == 1);
}

static void
test_lan_addr6_policy_rejects_invalid_arguments(void)
{
	struct fake_lan_addr6_backend fake;
	char address[64];

	memset(&fake, 0, sizeof(fake));
	assert(wan6_identity_publish_lan_addr6(
		NULL, fake_lan_addr6_publish, &fake, address,
		sizeof(address)) == EINVAL);
	assert(wan6_identity_publish_lan_addr6(
		fake_lan_addr6_lookup, NULL, &fake, address,
		sizeof(address)) == EINVAL);
	assert(wan6_identity_publish_lan_addr6(
		fake_lan_addr6_lookup, fake_lan_addr6_publish,
		&fake, NULL, sizeof(address)) == EINVAL);
	assert(fake.lookup_calls == 0 && fake.publish_calls == 0);
}

static void
test_sit_identity_cleanup_decision(void)
{
	assert(wan6_sit_identity_cleanup_should_clear(1, 0));
	assert(wan6_sit_identity_cleanup_should_clear(0, 1));
	assert(wan6_sit_identity_cleanup_should_clear(1, 1));
	assert(!wan6_sit_identity_cleanup_should_clear(0, 0));
}

static void
test_sit_cleanup_failure_publishes_recovery_identity_before_first_commit(void)
{
	struct fake_identity_backend fake;

	memset(&fake, 0, sizeof(fake));
	assert(wan6_sit_identity_retain_after_cleanup_failure(
		fake_set_value, &fake, 2, "sit1", 0, 0, EBUSY) == 0);
	assert(fake.set_calls == 1);
	assert(fake.unit[0] == 2);
	assert(strcmp(fake.names[0], "ifname6") == 0);
	assert(strcmp(fake.values[0], "sit1") == 0);
}

static void
test_sit_cleanup_failure_keeps_existing_identity_without_rewrite(void)
{
	struct fake_identity_backend fake;

	memset(&fake, 0, sizeof(fake));
	assert(wan6_sit_identity_retain_after_cleanup_failure(
		fake_set_value, &fake, 1, "sit1", 1, 0, EBUSY) == 0);
	assert(fake.set_calls == 0);
}

static void
test_sit_cleanup_failure_repairs_identity_after_partial_publication(void)
{
	struct fake_identity_backend fake;

	memset(&fake, 0, sizeof(fake));
	assert(wan6_sit_identity_retain_after_cleanup_failure(
		fake_set_value, &fake, 3, "sit1", 1, 1, EIO) == 0);
	assert(fake.set_calls == 1);
	assert(fake.unit[0] == 3);
	assert(strcmp(fake.values[0], "sit1") == 0);

	memset(&fake, 0, sizeof(fake));
	fake.set_status[0] = ENOSPC;
	assert(wan6_sit_identity_retain_after_cleanup_failure(
		fake_set_value, &fake, 3, "sit1", 0, 1, EIO) == ENOSPC);
	assert(fake.set_calls == 1);
}

static void
test_sit_cleanup_success_does_not_publish_recovery_identity(void)
{
	struct fake_identity_backend fake;

	memset(&fake, 0, sizeof(fake));
	assert(wan6_sit_identity_retain_after_cleanup_failure(
		fake_set_value, &fake, 1, "sit1", 0, 0, 0) == 0);
	assert(fake.set_calls == 0);
}

static void
test_sit_cleanup_recovery_identity_rejects_invalid_arguments(void)
{
	struct fake_identity_backend fake;

	memset(&fake, 0, sizeof(fake));
	assert(wan6_sit_identity_retain_after_cleanup_failure(
		NULL, &fake, 1, "sit1", 0, 0, EBUSY) == EINVAL);
	assert(wan6_sit_identity_retain_after_cleanup_failure(
		fake_set_value, &fake, -1, "sit1", 0, 0, EBUSY) == EINVAL);
	assert(wan6_sit_identity_retain_after_cleanup_failure(
		fake_set_value, &fake, 1, "", 0, 0, EBUSY) == EINVAL);
	assert(wan6_sit_identity_retain_after_cleanup_failure(
		fake_set_value, &fake, 1, "sit1", 2, 0, EBUSY) == EINVAL);
	assert(wan6_sit_identity_retain_after_cleanup_failure(
		fake_set_value, &fake, 1, "sit1", 0, 2, EBUSY) == EINVAL);
	assert(fake.set_calls == 0);
}

static void
test_sit_identity_commit_success(void)
{
	struct fake_identity_backend fake;
	int rollback_status = -1;

	memset(&fake, 0, sizeof(fake));
	assert(wan6_publish_sit_identity(fake_set_value, fake_stop_sit,
		&fake, 2, "sit0", &rollback_status) == 0);
	assert(rollback_status == 0);
	assert(fake.set_calls == 1 && fake.stop_calls == 0);
	assert(fake.unit[0] == 2);
	assert(strcmp(fake.names[0], "ifname6") == 0);
	assert(strcmp(fake.values[0], "sit0") == 0);
}

static void
test_sit_identity_failure_removes_tunnel_and_clears_partial_identity(void)
{
	struct fake_identity_backend fake;
	int rollback_status = 0;

	memset(&fake, 0, sizeof(fake));
	fake.set_status[0] = EIO;
	assert(wan6_publish_sit_identity(fake_set_value, fake_stop_sit,
		&fake, 1, "sit0", &rollback_status) == EIO);
	assert(rollback_status == 0);
	assert(fake.set_calls == 2 && fake.stop_calls == 1);
	assert(strcmp(fake.names[1], "ifname6") == 0);
	assert(strcmp(fake.values[1], "") == 0);
}

static void
test_sit_identity_failure_retains_state_when_tunnel_removal_fails(void)
{
	struct fake_identity_backend fake;
	int rollback_status = 0;

	memset(&fake, 0, sizeof(fake));
	fake.set_status[0] = ENOSPC;
	fake.stop_status = EBUSY;
	assert(wan6_publish_sit_identity(fake_set_value, fake_stop_sit,
		&fake, 1, "sit0", &rollback_status) == ENOSPC);
	assert(rollback_status == EBUSY);
	assert(fake.set_calls == 1 && fake.stop_calls == 1);
}

static void
test_sit_identity_failure_reports_metadata_clear_failure(void)
{
	struct fake_identity_backend fake;
	int rollback_status = 0;

	memset(&fake, 0, sizeof(fake));
	fake.set_status[0] = EIO;
	fake.set_status[1] = EPERM;
	assert(wan6_publish_sit_identity(fake_set_value, fake_stop_sit,
		&fake, 1, "sit0", &rollback_status) == EIO);
	assert(rollback_status == EPERM);
	assert(fake.set_calls == 2 && fake.stop_calls == 1);
}

static void
test_native_identity_is_published_when_dhcp6c_cannot_be_stopped(void)
{
	struct fake_identity_backend fake;

	memset(&fake, 0, sizeof(fake));
	assert(wan6_native_identity_retain(
		fake_set_value, &fake, 2, "ppp0") == 0);
	assert(fake.set_calls == 1);
	assert(fake.unit[0] == 2);
	assert(strcmp(fake.names[0], "ifname6") == 0);
	assert(strcmp(fake.values[0], "ppp0") == 0);
}

static void
test_native_identity_retain_reports_nvram_failure(void)
{
	struct fake_identity_backend fake;

	memset(&fake, 0, sizeof(fake));
	fake.set_status[0] = ENOSPC;
	assert(wan6_native_identity_retain(
		fake_set_value, &fake, 1, "eth2") == ENOSPC);
	assert(fake.set_calls == 1);
	assert(strcmp(fake.names[0], "ifname6") == 0);
	assert(strcmp(fake.values[0], "eth2") == 0);
}

static void
test_native_identity_is_retained_when_kernel_rollback_incomplete(void)
{
	struct fake_identity_backend fake;

	memset(&fake, 0, sizeof(fake));
	assert(wan6_clear_native_identity_after_rollback(
		fake_set_value, &fake, 2, EBUSY) == EBUSY);
	assert(fake.set_calls == 0);
}

static void
test_native_identity_is_cleared_after_complete_kernel_rollback(void)
{
	struct fake_identity_backend fake;

	memset(&fake, 0, sizeof(fake));
	assert(wan6_clear_native_identity_after_rollback(
		fake_set_value, &fake, 1, 0) == 0);
	assert(fake.set_calls == 1);
	assert(fake.unit[0] == 1);
	assert(strcmp(fake.names[0], "ifname6") == 0);
	assert(strcmp(fake.values[0], "") == 0);
}

static void
test_native_identity_clear_failure_is_reported(void)
{
	struct fake_identity_backend fake;

	memset(&fake, 0, sizeof(fake));
	fake.set_status[0] = ENOSPC;
	assert(wan6_clear_native_identity_after_rollback(
		fake_set_value, &fake, 1, 0) == ENOSPC);
	assert(fake.set_calls == 1);
	assert(strcmp(fake.names[0], "ifname6") == 0);
}

static void
test_startup_failure_publishes_identity_when_rollback_is_incomplete(void)
{
	struct fake_identity_backend fake;

	memset(&fake, 0, sizeof(fake));
	assert(wan6_native_identity_reconcile_startup_failure(
		fake_set_value, &fake, 2, "ppp0", 0, EIO) == 0);
	assert(fake.set_calls == 1);
	assert(fake.unit[0] == 2);
	assert(strcmp(fake.names[0], "ifname6") == 0);
	assert(strcmp(fake.values[0], "ppp0") == 0);

	memset(&fake, 0, sizeof(fake));
	assert(wan6_native_identity_reconcile_startup_failure(
		fake_set_value, &fake, 3, "eth2", 1, EBUSY) == 0);
	assert(fake.set_calls == 1);
	assert(fake.unit[0] == 3);
	assert(strcmp(fake.names[0], "ifname6") == 0);
	assert(strcmp(fake.values[0], "eth2") == 0);
}

static void
test_startup_failure_clears_only_an_uncommitted_identity_after_full_rollback(void)
{
	struct fake_identity_backend fake;

	memset(&fake, 0, sizeof(fake));
	assert(wan6_native_identity_reconcile_startup_failure(
		fake_set_value, &fake, 1, "eth2", 1, 0) == 0);
	assert(fake.set_calls == 1);
	assert(strcmp(fake.names[0], "ifname6") == 0);
	assert(strcmp(fake.values[0], "") == 0);

	memset(&fake, 0, sizeof(fake));
	assert(wan6_native_identity_reconcile_startup_failure(
		fake_set_value, &fake, 1, "eth2", 0, 0) == 0);
	assert(fake.set_calls == 0);
}

static void
test_startup_failure_identity_reconciliation_rejects_invalid_flags(void)
{
	struct fake_identity_backend fake;

	memset(&fake, 0, sizeof(fake));
	assert(wan6_native_identity_reconcile_startup_failure(
		fake_set_value, &fake, 1, "eth2", 2, EIO) == EINVAL);
	assert(wan6_native_identity_reconcile_startup_failure(
		fake_set_value, &fake, 1, "", 0, EIO) == EINVAL);
	assert(fake.set_calls == 0);
}

static void
test_metadata_clear_attempts_both_fields_and_preserves_first_error(void)
{
	struct fake_identity_backend fake;

	memset(&fake, 0, sizeof(fake));
	fake.set_status[0] = EACCES;
	assert(wan6_clear_runtime_metadata(fake_set_value, &fake, 3, 1) == EACCES);
	assert(fake.set_calls == 2);
	assert(strcmp(fake.names[0], "dns6") == 0);
	assert(strcmp(fake.values[0], "") == 0);
	assert(strcmp(fake.names[1], "ifname6") == 0);
	assert(strcmp(fake.values[1], "") == 0);
}

static void
test_metadata_clear_preserves_first_negative_errno_across_second_clear(void)
{
	struct fake_identity_backend fake;

	memset(&fake, 0, sizeof(fake));
	fake.set_status[0] = -1;
	fake.set_errno[0] = EACCES;
	fake.set_status[1] = 0;
	fake.set_errno[1] = ENOSPC;
	errno = ERANGE;

	assert(wan6_clear_runtime_metadata(fake_set_value, &fake, 3, 1) == -1);
	assert(errno == EACCES);
	assert(fake.set_calls == 2);
}

static void
test_metadata_clear_positive_first_status_wins_over_later_failure(void)
{
	struct fake_identity_backend fake;

	memset(&fake, 0, sizeof(fake));
	fake.set_status[0] = EBUSY;
	fake.set_errno[0] = ERANGE;
	fake.set_status[1] = -1;
	fake.set_errno[1] = ENOSPC;

	assert(wan6_clear_runtime_metadata(fake_set_value, &fake, 3, 1) == EBUSY);
	assert(errno == EBUSY);
	assert(fake.set_calls == 2);
}

static void
test_metadata_clear_second_failure_errno_is_returned_when_first_succeeds(void)
{
	struct fake_identity_backend fake;

	memset(&fake, 0, sizeof(fake));
	fake.set_errno[0] = ERANGE;
	fake.set_status[1] = -1;
	fake.set_errno[1] = ENOSPC;

	assert(wan6_clear_runtime_metadata(fake_set_value, &fake, 3, 1) == -1);
	assert(errno == ENOSPC);
	assert(fake.set_calls == 2);
}

static void
test_metadata_clear_success_clears_callback_errno(void)
{
	struct fake_identity_backend fake;

	memset(&fake, 0, sizeof(fake));
	fake.set_errno[0] = ERANGE;
	fake.set_errno[1] = ENOSPC;
	errno = EDOM;

	assert(wan6_clear_runtime_metadata(
		fake_set_value, &fake, 3, 1) == 0);
	assert(errno == 0);
	assert(fake.set_calls == 2);
}

static void
test_metadata_clear_can_preserve_dns_when_requested(void)
{
	struct fake_identity_backend fake;

	memset(&fake, 0, sizeof(fake));
	assert(wan6_clear_runtime_metadata(fake_set_value, &fake, 0, 0) == 0);
	assert(fake.set_calls == 1);
	assert(strcmp(fake.names[0], "ifname6") == 0);
}

static void
test_metadata_clear_rejects_invalid_arguments_before_side_effects(void)
{
	struct fake_identity_backend fake;

	memset(&fake, 0, sizeof(fake));
	assert(wan6_clear_runtime_metadata(NULL, &fake, 0, 1) == EINVAL);
	assert(wan6_clear_runtime_metadata(fake_set_value, &fake, -1, 1) == EINVAL);
	assert(wan6_publish_sit_identity(NULL, fake_stop_sit, &fake,
		0, "sit0", NULL) == EINVAL);
	assert(wan6_publish_sit_identity(fake_set_value, NULL, &fake,
		0, "sit0", NULL) == EINVAL);
	assert(wan6_publish_sit_identity(fake_set_value, fake_stop_sit, &fake,
		0, "", NULL) == EINVAL);
	assert(fake.set_calls == 0 && fake.stop_calls == 0);
}


struct fake_sit_lan_addr6_backend {
	int clear_status;
	int add_status;
	int publish_status;
	int clear_errno;
	int add_errno;
	int publish_errno;
	int clear_calls;
	int add_calls;
	int publish_calls;
	char restored_address[64];
	char published_address[64];
};

static int
fake_sit_lan_addr6_clear(void *opaque)
{
	struct fake_sit_lan_addr6_backend *fake =
		(struct fake_sit_lan_addr6_backend *)opaque;

	++fake->clear_calls;
	errno = fake->clear_errno;
	return fake->clear_status;
}

static int
fake_sit_lan_addr6_add(void *opaque, const char *address)
{
	struct fake_sit_lan_addr6_backend *fake =
		(struct fake_sit_lan_addr6_backend *)opaque;

	++fake->add_calls;
	snprintf(fake->restored_address, sizeof(fake->restored_address),
		 "%s", address);
	errno = fake->add_errno;
	return fake->add_status;
}

static int
fake_sit_lan_addr6_publish(void *opaque, const char *address)
{
	struct fake_sit_lan_addr6_backend *fake =
		(struct fake_sit_lan_addr6_backend *)opaque;

	++fake->publish_calls;
	snprintf(fake->published_address, sizeof(fake->published_address),
		 "%s", address);
	errno = fake->publish_errno;
	return fake->publish_status;
}

static void
test_sit_lan_addr6_failure_restores_previous_address(void)
{
	struct fake_sit_lan_addr6_backend fake;
	int rollback_status = -1;

	memset(&fake, 0, sizeof(fake));
	assert(wan6_sit_restore_lan_addr6(
		1, "2001:db8:1::1/64", fake_sit_lan_addr6_clear,
		fake_sit_lan_addr6_add, fake_sit_lan_addr6_publish,
		&fake, &rollback_status) == 0);
	assert(rollback_status == 0);
	assert(fake.clear_calls == 1 && fake.add_calls == 1);
	assert(fake.publish_calls == 1);
	assert(strcmp(fake.restored_address, "2001:db8:1::1/64") == 0);
	assert(strcmp(fake.published_address, "2001:db8:1::1/64") == 0);
}

static void
test_sit_lan_addr6_empty_snapshot_only_clears_partial_address(void)
{
	struct fake_sit_lan_addr6_backend fake;
	int rollback_status = -1;

	memset(&fake, 0, sizeof(fake));
	assert(wan6_sit_restore_lan_addr6(
		1, "", fake_sit_lan_addr6_clear,
		fake_sit_lan_addr6_add, fake_sit_lan_addr6_publish,
		&fake, &rollback_status) == 0);
	assert(rollback_status == 0);
	assert(fake.clear_calls == 1 && fake.add_calls == 0);
	assert(fake.publish_calls == 1 && fake.published_address[0] == '\0');
}

static void
test_sit_lan_addr6_restore_attempts_add_after_clear_failure(void)
{
	struct fake_sit_lan_addr6_backend fake;
	int rollback_status = 0;

	memset(&fake, 0, sizeof(fake));
	fake.clear_status = EBUSY;
	fake.add_status = EIO;
	assert(wan6_sit_restore_lan_addr6(
		1, "2001:db8:1::1/64", fake_sit_lan_addr6_clear,
		fake_sit_lan_addr6_add, fake_sit_lan_addr6_publish,
		&fake, &rollback_status) == EBUSY);
	assert(rollback_status == EBUSY);
	assert(fake.clear_calls == 1 && fake.add_calls == 1);
	assert(fake.publish_calls == 1);
	assert(strcmp(fake.restored_address, "2001:db8:1::1/64") == 0);
	assert(strcmp(fake.published_address, "2001:db8:1::1/64") == 0);
}

static void
test_sit_lan_addr6_restore_preserves_first_negative_errno(void)
{
	struct fake_sit_lan_addr6_backend fake;
	int rollback_status = 0;

	memset(&fake, 0, sizeof(fake));
	fake.clear_status = -1;
	fake.clear_errno = ENOSPC;
	fake.add_status = -1;
	fake.add_errno = ERANGE;
	fake.publish_status = -1;
	fake.publish_errno = EACCES;
	errno = EDOM;

	assert(wan6_sit_restore_lan_addr6(
		1, "2001:db8:1::1/64", fake_sit_lan_addr6_clear,
		fake_sit_lan_addr6_add, fake_sit_lan_addr6_publish,
		&fake, &rollback_status) == -1);
	assert(rollback_status == -1);
	assert(errno == ENOSPC);
	assert(fake.clear_calls == 1 && fake.add_calls == 1);
	assert(fake.publish_calls == 1);
}

static void
test_sit_lan_addr6_restore_positive_status_controls_errno(void)
{
	struct fake_sit_lan_addr6_backend fake;
	int rollback_status = 0;

	memset(&fake, 0, sizeof(fake));
	fake.clear_status = EBUSY;
	fake.clear_errno = ERANGE;
	fake.add_status = -1;
	fake.add_errno = EACCES;
	fake.publish_status = -1;
	fake.publish_errno = ENOSPC;

	assert(wan6_sit_restore_lan_addr6(
		1, "2001:db8:1::1/64", fake_sit_lan_addr6_clear,
		fake_sit_lan_addr6_add, fake_sit_lan_addr6_publish,
		&fake, &rollback_status) == EBUSY);
	assert(rollback_status == EBUSY);
	assert(errno == EBUSY);
	assert(fake.clear_calls == 1 && fake.add_calls == 1);
	assert(fake.publish_calls == 1);
}

static void
test_sit_lan_addr6_restore_captures_first_later_negative_errno(void)
{
	struct fake_sit_lan_addr6_backend fake;
	int rollback_status = 0;

	memset(&fake, 0, sizeof(fake));
	fake.clear_errno = EDOM;
	fake.add_status = -1;
	fake.add_errno = EIO;
	fake.publish_status = -1;
	fake.publish_errno = EACCES;

	assert(wan6_sit_restore_lan_addr6(
		1, "2001:db8:1::1/64", fake_sit_lan_addr6_clear,
		fake_sit_lan_addr6_add, fake_sit_lan_addr6_publish,
		&fake, &rollback_status) == -1);
	assert(rollback_status == -1);
	assert(errno == EIO);
	assert(fake.clear_calls == 1 && fake.add_calls == 1);
	assert(fake.publish_calls == 1);
}

static void
test_sit_lan_addr6_restore_negative_without_errno_uses_eio(void)
{
	struct fake_sit_lan_addr6_backend fake;
	int rollback_status = 0;

	memset(&fake, 0, sizeof(fake));
	fake.clear_status = -1;

	assert(wan6_sit_restore_lan_addr6(
		1, "", fake_sit_lan_addr6_clear, fake_sit_lan_addr6_add,
		fake_sit_lan_addr6_publish, &fake, &rollback_status) == -1);
	assert(rollback_status == -1);
	assert(errno == EIO);
	assert(fake.clear_calls == 1 && fake.add_calls == 0);
	assert(fake.publish_calls == 1);
}

static void
test_sit_lan_addr6_publish_failure_is_reported(void)
{
	struct fake_sit_lan_addr6_backend fake;
	int rollback_status = 0;

	memset(&fake, 0, sizeof(fake));
	fake.publish_status = ENOSPC;
	assert(wan6_sit_restore_lan_addr6(
		1, "", fake_sit_lan_addr6_clear, fake_sit_lan_addr6_add,
		fake_sit_lan_addr6_publish, &fake, &rollback_status) == ENOSPC);
	assert(rollback_status == ENOSPC);
	assert(fake.clear_calls == 1 && fake.add_calls == 0);
	assert(fake.publish_calls == 1 && fake.published_address[0] == '\0');
}

static void
test_sit_lan_addr6_no_mutation_skips_compensation(void)
{
	struct fake_sit_lan_addr6_backend fake;
	int rollback_status = -1;

	memset(&fake, 0, sizeof(fake));
	assert(wan6_sit_restore_lan_addr6(
		0, NULL, NULL, NULL, NULL, &fake, &rollback_status) == 0);
	assert(rollback_status == 0);
	assert(fake.clear_calls == 0 && fake.add_calls == 0);
}

static void
test_sit_lan_addr6_restore_rejects_missing_callbacks(void)
{
	struct fake_sit_lan_addr6_backend fake;

	memset(&fake, 0, sizeof(fake));
	assert(wan6_sit_restore_lan_addr6(
		1, "2001:db8:1::1/64", NULL,
		fake_sit_lan_addr6_add, fake_sit_lan_addr6_publish, &fake, NULL) == EINVAL);
	assert(fake.clear_calls == 0 && fake.add_calls == 0);
}


static void
test_sit_endpoint_route_new_add_is_owned(void)
{
	int route_added = -1;

	assert(wan6_sit_endpoint_route_add_status(0, &route_added) == 0);
	assert(route_added == 1);
}

static void
test_sit_endpoint_route_duplicate_is_accepted_without_ownership(void)
{
	int route_added = -1;

	assert(wan6_sit_endpoint_route_add_status(EEXIST, &route_added) == 0);
	assert(route_added == 0);
}

static void
test_sit_endpoint_route_failure_is_not_hidden(void)
{
	int route_added = -1;

	assert(wan6_sit_endpoint_route_add_status(ENETUNREACH,
						  &route_added) == ENETUNREACH);
	assert(route_added == 0);
}

static void
test_sit_endpoint_route_requires_ownership_output(void)
{
	assert(wan6_sit_endpoint_route_add_status(0, NULL) == EINVAL);
}


struct fake_sit_route4_state {
	int delete_status;
	int clear_status;
	int delete_errno;
	int clear_errno;
	int delete_calls;
	int clear_calls;
	int clear_unit;
	char ifname[WAN6_SIT_ROUTE4_IFNAME_SIZE];
	char endpoint[WAN6_SIT_ROUTE4_IPV4_SIZE];
	char gateway[WAN6_SIT_ROUTE4_IPV4_SIZE];
};

static int
fake_sit_route4_delete(void *context, const char *ifname,
		       const char *endpoint, const char *gateway)
{
	struct fake_sit_route4_state *state =
		(struct fake_sit_route4_state *)context;

	state->delete_calls++;
	snprintf(state->ifname, sizeof(state->ifname), "%s", ifname);
	snprintf(state->endpoint, sizeof(state->endpoint), "%s", endpoint);
	snprintf(state->gateway, sizeof(state->gateway), "%s", gateway);
	errno = state->delete_errno;
	return state->delete_status;
}

static int
fake_sit_route4_clear(void *context, int unit)
{
	struct fake_sit_route4_state *state =
		(struct fake_sit_route4_state *)context;

	state->clear_calls++;
	state->clear_unit = unit;
	errno = state->clear_errno;
	return state->clear_status;
}

static void
test_sit_route4_empty_gateway_maps_to_null_kernel_argument(void)
{
	assert(wan6_sit_route4_gateway_argument(NULL) == NULL);
	assert(wan6_sit_route4_gateway_argument("") == NULL);
}

static void
test_sit_route4_nonempty_gateway_is_preserved(void)
{
	const char *gateway = "192.0.2.254";

	assert(wan6_sit_route4_gateway_argument(gateway) == gateway);
}

static void
test_ipv4_endpoint_policy_accepts_private_and_link_local_unicast(void)
{
	assert(wan_ipv4_literal_is_usable_unicast("192.0.2.1"));
	assert(wan_ipv4_literal_is_usable_unicast("10.0.0.1"));
	assert(wan_ipv4_literal_is_usable_unicast("169.254.1.1"));
	assert(wan_ipv4_literal_is_usable_unicast("198.51.100.2"));
}

static void
test_ipv4_endpoint_policy_rejects_nonunicast_classes(void)
{
	assert(!wan_ipv4_literal_is_usable_unicast("0.0.0.0"));
	assert(!wan_ipv4_literal_is_usable_unicast("0.1.2.3"));
	assert(!wan_ipv4_literal_is_usable_unicast("127.0.0.1"));
	assert(!wan_ipv4_literal_is_usable_unicast("224.0.0.1"));
	assert(!wan_ipv4_literal_is_usable_unicast("239.1.2.3"));
	assert(!wan_ipv4_literal_is_usable_unicast("240.0.0.1"));
	assert(!wan_ipv4_literal_is_usable_unicast("255.255.255.255"));
	assert(!wan_ipv4_literal_is_usable_unicast("not-an-ipv4-address"));
}

static void
test_sit_route4_gateway_normalization_is_strict_and_preserves_optional_default(void)
{
	char normalized[WAN6_SIT_ROUTE4_IPV4_SIZE];
	int has_gateway = -1;

	assert(wan6_sit_route4_gateway_normalize(
		NULL, normalized, sizeof(normalized), &has_gateway) == 0);
	assert(!has_gateway && normalized[0] == '\0');
	assert(wan6_sit_route4_gateway_normalize(
		"", normalized, sizeof(normalized), &has_gateway) == 0);
	assert(!has_gateway && normalized[0] == '\0');
	assert(wan6_sit_route4_gateway_normalize(
		"0.0.0.0", normalized, sizeof(normalized), &has_gateway) == 0);
	assert(!has_gateway && normalized[0] == '\0');

	assert(wan6_sit_route4_gateway_normalize(
		"192.0.2.254", normalized, sizeof(normalized), &has_gateway) == 0);
	assert(has_gateway);
	assert(strcmp(normalized, "192.0.2.254") == 0);

	assert(wan6_sit_route4_gateway_normalize(
		"127.1", normalized, sizeof(normalized), &has_gateway) == EINVAL);
	assert(!has_gateway && normalized[0] == '\0');
	assert(wan6_sit_route4_gateway_normalize(
		"0xC00002FE", normalized, sizeof(normalized), &has_gateway) == EINVAL);
	assert(!has_gateway && normalized[0] == '\0');
	assert(wan6_sit_route4_gateway_normalize(
		"192.0.2.256", normalized, sizeof(normalized), &has_gateway) == EINVAL);
	assert(!has_gateway && normalized[0] == '\0');
	assert(wan6_sit_route4_gateway_normalize(
		"127.0.0.1", normalized, sizeof(normalized), &has_gateway) == EINVAL);
	assert(wan6_sit_route4_gateway_normalize(
		"224.0.0.1", normalized, sizeof(normalized), &has_gateway) == EINVAL);
	assert(wan6_sit_route4_gateway_normalize(
		"255.255.255.255", normalized, sizeof(normalized), &has_gateway) == EINVAL);
	assert(!has_gateway && normalized[0] == '\0');
}

static void
test_sit_route4_record_format_and_parse_round_trip(void)
{
	char record[WAN6_SIT_ROUTE4_RECORD_SIZE];
	char ifname[WAN6_SIT_ROUTE4_IFNAME_SIZE];
	char endpoint[WAN6_SIT_ROUTE4_IPV4_SIZE];
	char gateway[WAN6_SIT_ROUTE4_IPV4_SIZE];

	assert(wan6_sit_route4_record_format(
		"eth2", "192.0.2.1", "192.0.2.254",
		record, sizeof(record)) == 0);
	assert(strcmp(record, "eth2|192.0.2.1|192.0.2.254") == 0);
	assert(wan6_sit_route4_record_parse(
		record, ifname, sizeof(ifname), endpoint, sizeof(endpoint),
		gateway, sizeof(gateway)) == 0);
	assert(strcmp(ifname, "eth2") == 0);
	assert(strcmp(endpoint, "192.0.2.1") == 0);
	assert(strcmp(gateway, "192.0.2.254") == 0);
}

static void
test_sit_route4_record_format_enforces_parser_interface_name_bound(void)
{
	char record[WAN6_SIT_ROUTE4_RECORD_SIZE];
	char ifname[WAN6_SIT_ROUTE4_IFNAME_SIZE];
	char endpoint[WAN6_SIT_ROUTE4_IPV4_SIZE];
	char gateway[WAN6_SIT_ROUTE4_IPV4_SIZE];

	assert(wan6_sit_route4_record_format(
		"123456789012345", "192.0.2.1", "192.0.2.254",
		record, sizeof(record)) == 0);
	assert(wan6_sit_route4_record_parse(
		record, ifname, sizeof(ifname), endpoint, sizeof(endpoint),
		gateway, sizeof(gateway)) == 0);
	assert(strcmp(ifname, "123456789012345") == 0);

	assert(wan6_sit_route4_record_format(
		"1234567890123456", "192.0.2.1", "192.0.2.254",
		record, sizeof(record)) == ENAMETOOLONG);
}

static void
test_sit_route4_record_format_rejects_unsafe_ifname_tokens(void)
{
	char record[WAN6_SIT_ROUTE4_RECORD_SIZE];
	const char *invalid_ifnames[] = {
		"eth0/1", "eth0:1", "eth 0", ".", ".."
	};
	size_t i;

	for (i = 0; i < sizeof(invalid_ifnames) / sizeof(invalid_ifnames[0]); ++i) {
		assert(wan6_sit_route4_record_format(
			invalid_ifnames[i], "192.0.2.1", "192.0.2.254",
			record, sizeof(record)) == EINVAL);
	}
}

static void
test_sit_route4_record_format_rejects_nonliteral_ipv4_fields(void)
{
	char record[WAN6_SIT_ROUTE4_RECORD_SIZE];

	assert(wan6_sit_route4_record_format(
		"eth2", "127.1", "192.0.2.254",
		record, sizeof(record)) == EINVAL);
	assert(wan6_sit_route4_record_format(
		"eth2", "192.0.2.1", "0xC00002FE",
		record, sizeof(record)) == EINVAL);
	assert(wan6_sit_route4_record_format(
		"eth2", "224.0.0.1", "192.0.2.254",
		record, sizeof(record)) == EINVAL);
	assert(wan6_sit_route4_record_format(
		"eth2", "192.0.2.1", "127.0.0.1",
		record, sizeof(record)) == EINVAL);
	assert(wan6_sit_route4_record_format(
		"eth2", "255.255.255.255", "",
		record, sizeof(record)) == EINVAL);
	assert(wan6_sit_route4_record_format(
		"eth2", "192.0.2.1", "",
		record, sizeof(record)) == 0);
}

static void
test_sit_route4_record_parse_rejects_nonliteral_ipv4_fields(void)
{
	char ifname[WAN6_SIT_ROUTE4_IFNAME_SIZE] = "stale";
	char endpoint[WAN6_SIT_ROUTE4_IPV4_SIZE] = "stale";
	char gateway[WAN6_SIT_ROUTE4_IPV4_SIZE] = "stale";

	assert(wan6_sit_route4_record_parse(
		"eth2|127.1|192.0.2.254",
		ifname, sizeof(ifname), endpoint, sizeof(endpoint),
		gateway, sizeof(gateway)) == EINVAL);
	assert(ifname[0] == '\0' && endpoint[0] == '\0' &&
	       gateway[0] == '\0');

	strcpy(ifname, "stale");
	strcpy(endpoint, "stale");
	strcpy(gateway, "stale");
	assert(wan6_sit_route4_record_parse(
		"eth2|192.0.2.1|2130706433",
		ifname, sizeof(ifname), endpoint, sizeof(endpoint),
		gateway, sizeof(gateway)) == EINVAL);
	assert(ifname[0] == '\0' && endpoint[0] == '\0' &&
	       gateway[0] == '\0');
}

static void
test_sit_route4_record_rejects_nonunicast_ipv4_fields(void)
{
	char ifname[WAN6_SIT_ROUTE4_IFNAME_SIZE] = "stale";
	char endpoint[WAN6_SIT_ROUTE4_IPV4_SIZE] = "stale";
	char gateway[WAN6_SIT_ROUTE4_IPV4_SIZE] = "stale";
	const char *invalid_records[] = {
		"eth2|0.0.0.0|192.0.2.254",
		"eth2|127.0.0.1|192.0.2.254",
		"eth2|224.0.0.1|192.0.2.254",
		"eth2|192.0.2.1|224.0.0.1",
		"eth2|192.0.2.1|255.255.255.255",
		"eth2|192.0.2.1|127.0.0.1"
	};
	size_t i;

	for (i = 0; i < sizeof(invalid_records) / sizeof(invalid_records[0]); ++i) {
		strcpy(ifname, "stale");
		strcpy(endpoint, "stale");
		strcpy(gateway, "stale");
		assert(wan6_sit_route4_record_parse(
			invalid_records[i], ifname, sizeof(ifname),
			endpoint, sizeof(endpoint), gateway, sizeof(gateway)) == EINVAL);
		assert(ifname[0] == '\0' && endpoint[0] == '\0' &&
		       gateway[0] == '\0');
	}
}

static void
test_sit_route4_record_parse_rejects_unsafe_ifname_tokens(void)
{
	char ifname[WAN6_SIT_ROUTE4_IFNAME_SIZE] = "stale";
	char endpoint[WAN6_SIT_ROUTE4_IPV4_SIZE] = "stale";
	char gateway[WAN6_SIT_ROUTE4_IPV4_SIZE] = "stale";
	const char *invalid_records[] = {
		"eth0/1|192.0.2.1|192.0.2.254",
		"eth0:1|192.0.2.1|192.0.2.254",
		"eth 0|192.0.2.1|192.0.2.254",
		".|192.0.2.1|192.0.2.254",
		"..|192.0.2.1|192.0.2.254"
	};
	size_t i;

	for (i = 0; i < sizeof(invalid_records) / sizeof(invalid_records[0]); ++i) {
		strcpy(ifname, "stale");
		strcpy(endpoint, "stale");
		strcpy(gateway, "stale");
		assert(wan6_sit_route4_record_parse(
			invalid_records[i], ifname, sizeof(ifname),
			endpoint, sizeof(endpoint), gateway, sizeof(gateway)) == EINVAL);
		assert(ifname[0] == '\0' && endpoint[0] == '\0' &&
		       gateway[0] == '\0');
	}
}

static void
test_sit_route4_record_allows_direct_endpoint_route(void)
{
	char ifname[WAN6_SIT_ROUTE4_IFNAME_SIZE];
	char endpoint[WAN6_SIT_ROUTE4_IPV4_SIZE];
	char gateway[WAN6_SIT_ROUTE4_IPV4_SIZE];

	assert(wan6_sit_route4_record_parse(
		"eth2|192.0.2.1|", ifname, sizeof(ifname),
		endpoint, sizeof(endpoint), gateway, sizeof(gateway)) == 0);
	assert(strcmp(gateway, "") == 0);
}

static void
test_sit_route4_record_rejects_ambiguous_delimiters(void)
{
	char record[WAN6_SIT_ROUTE4_RECORD_SIZE];
	char ifname[WAN6_SIT_ROUTE4_IFNAME_SIZE];
	char endpoint[WAN6_SIT_ROUTE4_IPV4_SIZE];
	char gateway[WAN6_SIT_ROUTE4_IPV4_SIZE];

	assert(wan6_sit_route4_record_format(
		"eth|2", "192.0.2.1", "192.0.2.254",
		record, sizeof(record)) == EINVAL);
	assert(wan6_sit_route4_record_parse(
		"eth2|192.0.2.1|192.0.2.254|extra",
		ifname, sizeof(ifname), endpoint, sizeof(endpoint),
		gateway, sizeof(gateway)) == EINVAL);
}

static void
test_sit_route4_cleanup_preserves_delete_errno(void)
{
	struct fake_sit_route4_state state = {0};

	state.delete_status = -1;
	state.delete_errno = ENOSPC;
	errno = EDOM;
	assert(wan6_sit_route4_cleanup_record(
		3, "eth2|192.0.2.1|192.0.2.254",
		fake_sit_route4_delete, fake_sit_route4_clear, &state) == -1);
	assert(errno == ENOSPC);
	assert(state.delete_calls == 1);
	assert(state.clear_calls == 0);
}

static void
test_sit_route4_cleanup_positive_delete_status_controls_errno(void)
{
	struct fake_sit_route4_state state = {0};

	state.delete_status = EBUSY;
	state.delete_errno = ERANGE;
	assert(wan6_sit_route4_cleanup_record(
		3, "eth2|192.0.2.1|192.0.2.254",
		fake_sit_route4_delete, fake_sit_route4_clear, &state) == EBUSY);
	assert(errno == EBUSY);
	assert(state.delete_calls == 1);
	assert(state.clear_calls == 0);
}

static void
test_sit_route4_cleanup_clear_errno_is_not_stale_from_delete(void)
{
	struct fake_sit_route4_state state = {0};

	state.delete_errno = EDOM;
	state.clear_status = -1;
	state.clear_errno = ENOSPC;
	assert(wan6_sit_route4_cleanup_record(
		3, "eth2|192.0.2.1|192.0.2.254",
		fake_sit_route4_delete, fake_sit_route4_clear, &state) == -1);
	assert(errno == ENOSPC);
	assert(state.delete_calls == 1);
	assert(state.clear_calls == 1);
}

static void
test_sit_route4_cleanup_success_clears_callback_errno(void)
{
	struct fake_sit_route4_state state = {0};

	state.delete_errno = ERANGE;
	state.clear_errno = ENOSPC;
	errno = EDOM;
	assert(wan6_sit_route4_cleanup_record(
		3, "eth2|192.0.2.1|192.0.2.254",
		fake_sit_route4_delete, fake_sit_route4_clear, &state) == 0);
	assert(errno == 0);
	assert(state.delete_calls == 1);
	assert(state.clear_calls == 1);
}

static void
test_sit_route4_cleanup_deletes_exact_owned_route_then_clears_record(void)
{
	struct fake_sit_route4_state state = {0};

	assert(wan6_sit_route4_cleanup_record(
		3, "eth2|192.0.2.1|192.0.2.254",
		fake_sit_route4_delete, fake_sit_route4_clear, &state) == 0);
	assert(state.delete_calls == 1);
	assert(state.clear_calls == 1);
	assert(state.clear_unit == 3);
	assert(strcmp(state.ifname, "eth2") == 0);
	assert(strcmp(state.endpoint, "192.0.2.1") == 0);
	assert(strcmp(state.gateway, "192.0.2.254") == 0);
}

static void
test_sit_route4_cleanup_preserves_record_when_route_delete_fails(void)
{
	struct fake_sit_route4_state state = {0};

	state.delete_status = EIO;
	assert(wan6_sit_route4_cleanup_record(
		0, "eth2|192.0.2.1|192.0.2.254",
		fake_sit_route4_delete, fake_sit_route4_clear, &state) == EIO);
	assert(state.delete_calls == 1);
	assert(state.clear_calls == 0);
}

static void
test_sit_route4_cleanup_clears_record_when_route_is_already_absent(void)
{
	struct fake_sit_route4_state state = {0};

	state.delete_status = ESRCH;
	assert(wan6_sit_route4_cleanup_record(
		0, "eth2|192.0.2.1|192.0.2.254",
		fake_sit_route4_delete, fake_sit_route4_clear, &state) == 0);
	assert(state.delete_calls == 1);
	assert(state.clear_calls == 1);
}

static void
test_sit_route4_cleanup_clears_record_when_interface_is_gone(void)
{
	struct fake_sit_route4_state state = {0};

	state.delete_status = ENODEV;
	assert(wan6_sit_route4_cleanup_record(
		0, "eth2|192.0.2.1|192.0.2.254",
		fake_sit_route4_delete, fake_sit_route4_clear, &state) == 0);
	assert(state.delete_calls == 1);
	assert(state.clear_calls == 1);
}

static void
test_sit_route4_cleanup_retains_record_when_clear_fails(void)
{
	struct fake_sit_route4_state state = {0};

	state.clear_status = EIO;
	assert(wan6_sit_route4_cleanup_record(
		1, "eth2|192.0.2.1|192.0.2.254",
		fake_sit_route4_delete, fake_sit_route4_clear, &state) == EIO);
	assert(state.delete_calls == 1);
	assert(state.clear_calls == 1);
}

static void
test_sit_route4_cleanup_rejects_malformed_record_without_mutation(void)
{
	struct fake_sit_route4_state state = {0};

	assert(wan6_sit_route4_cleanup_record(
		0, "eth2|bad",
		fake_sit_route4_delete, fake_sit_route4_clear, &state) == EINVAL);
	assert(state.delete_calls == 0);
	assert(state.clear_calls == 0);
}

static void
test_sit_route4_cleanup_rejects_unsafe_ifname_without_mutation(void)
{
	struct fake_sit_route4_state state = {0};

	assert(wan6_sit_route4_cleanup_record(
		0, "eth0/1|192.0.2.1|192.0.2.254",
		fake_sit_route4_delete, fake_sit_route4_clear, &state) == EINVAL);
	assert(state.delete_calls == 0);
	assert(state.clear_calls == 0);
}

static void
test_sit_route4_cleanup_empty_record_is_noop(void)
{
	struct fake_sit_route4_state state = {0};

	errno = EDOM;
	assert(wan6_sit_route4_cleanup_record(
		0, "", fake_sit_route4_delete, fake_sit_route4_clear,
		&state) == 0);
	assert(errno == 0);
	assert(state.delete_calls == 0);
	assert(state.clear_calls == 0);
}

int
main(void)
{
	test_ipv4_endpoint_policy_accepts_private_and_link_local_unicast();
	test_ipv4_endpoint_policy_rejects_nonunicast_classes();
	test_sit_endpoint_route_new_add_is_owned();
	test_sit_endpoint_route_duplicate_is_accepted_without_ownership();
	test_sit_endpoint_route_failure_is_not_hidden();
	test_sit_endpoint_route_requires_ownership_output();
	test_sit_route4_empty_gateway_maps_to_null_kernel_argument();
	test_sit_route4_nonempty_gateway_is_preserved();
	test_sit_route4_gateway_normalization_is_strict_and_preserves_optional_default();
	test_sit_route4_record_format_and_parse_round_trip();
	test_sit_route4_record_format_enforces_parser_interface_name_bound();
	test_sit_route4_record_format_rejects_nonliteral_ipv4_fields();
	test_sit_route4_record_format_rejects_unsafe_ifname_tokens();
	test_sit_route4_record_parse_rejects_nonliteral_ipv4_fields();
	test_sit_route4_record_rejects_nonunicast_ipv4_fields();
	test_sit_route4_record_parse_rejects_unsafe_ifname_tokens();
	test_sit_route4_record_allows_direct_endpoint_route();
	test_sit_route4_record_rejects_ambiguous_delimiters();
	test_sit_route4_cleanup_preserves_delete_errno();
	test_sit_route4_cleanup_positive_delete_status_controls_errno();
	test_sit_route4_cleanup_clear_errno_is_not_stale_from_delete();
	test_sit_route4_cleanup_success_clears_callback_errno();
	test_sit_route4_cleanup_deletes_exact_owned_route_then_clears_record();
	test_sit_route4_cleanup_preserves_record_when_route_delete_fails();
	test_sit_route4_cleanup_clears_record_when_route_is_already_absent();
	test_sit_route4_cleanup_clears_record_when_interface_is_gone();
	test_sit_route4_cleanup_retains_record_when_clear_fails();
	test_sit_route4_cleanup_rejects_malformed_record_without_mutation();
	test_sit_route4_cleanup_rejects_unsafe_ifname_without_mutation();
	test_sit_route4_cleanup_empty_record_is_noop();
	test_wan6_address_host_read_error_fails_closed();
	test_wan6_address_host_missing_interface_keeps_fallback_eligible();
	test_wan6_address_host_extracts_prefix_free_public_address();
	test_wan6_address_host_does_not_hide_address_enumeration_error();
	test_wan6_address_host_no_address_is_a_non_error();
	test_wan6_address_host_rejects_invalid_arguments();

	test_dhcp_lan_addr6_publication_requires_active_automatic_mode();
	test_lan_addr6_read_error_is_not_a_successful_noop();
	test_lan_addr6_clean_miss_clears_withdrawn_address();
	test_lan_addr6_clean_miss_clear_failure_is_reported();
	test_lan_addr6_success_publishes_one_complete_address();
	test_lan_addr6_publish_error_is_propagated();
	test_lan_addr6_policy_rejects_invalid_arguments();
	test_sit_identity_cleanup_decision();
	test_sit_cleanup_failure_publishes_recovery_identity_before_first_commit();
	test_sit_cleanup_failure_keeps_existing_identity_without_rewrite();
	test_sit_cleanup_failure_repairs_identity_after_partial_publication();
	test_sit_cleanup_success_does_not_publish_recovery_identity();
	test_sit_cleanup_recovery_identity_rejects_invalid_arguments();
	test_sit_identity_commit_success();
	test_sit_identity_failure_removes_tunnel_and_clears_partial_identity();
	test_sit_identity_failure_retains_state_when_tunnel_removal_fails();
	test_sit_identity_failure_reports_metadata_clear_failure();
	test_native_identity_is_published_when_dhcp6c_cannot_be_stopped();
	test_native_identity_retain_reports_nvram_failure();
	test_native_identity_is_retained_when_kernel_rollback_incomplete();
	test_native_identity_is_cleared_after_complete_kernel_rollback();
	test_native_identity_clear_failure_is_reported();
	test_startup_failure_publishes_identity_when_rollback_is_incomplete();
	test_startup_failure_clears_only_an_uncommitted_identity_after_full_rollback();
	test_startup_failure_identity_reconciliation_rejects_invalid_flags();
	test_metadata_clear_attempts_both_fields_and_preserves_first_error();
	test_metadata_clear_preserves_first_negative_errno_across_second_clear();
	test_metadata_clear_positive_first_status_wins_over_later_failure();
	test_metadata_clear_second_failure_errno_is_returned_when_first_succeeds();
	test_metadata_clear_success_clears_callback_errno();
	test_metadata_clear_can_preserve_dns_when_requested();
	test_metadata_clear_rejects_invalid_arguments_before_side_effects();
	test_sit_lan_addr6_failure_restores_previous_address();
	test_sit_lan_addr6_empty_snapshot_only_clears_partial_address();
	test_sit_lan_addr6_restore_attempts_add_after_clear_failure();
	test_sit_lan_addr6_restore_preserves_first_negative_errno();
	test_sit_lan_addr6_restore_positive_status_controls_errno();
	test_sit_lan_addr6_restore_captures_first_later_negative_errno();
	test_sit_lan_addr6_restore_negative_without_errno_uses_eio();
	test_sit_lan_addr6_publish_failure_is_reported();
	test_sit_lan_addr6_no_mutation_skips_compensation();
	test_sit_lan_addr6_restore_rejects_missing_callbacks();
	puts("WAN IPv6 identity publication policy: PASS");
	return 0;
}
