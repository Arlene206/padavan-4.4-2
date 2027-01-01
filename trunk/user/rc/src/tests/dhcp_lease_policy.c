#include <assert.h>
#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <string.h>

#include "dhcp_lease_policy.h"
#include "route_status_policy.h"
#include "dnsmasq_domain_policy.h"


struct dhcp_bound_fake {
	int delete_old_status;
	int delete_new_status;
	int add_old_status;
	int add_new_status;
	int clear_status;
	int clear_errno;
	int set_old_status;
	int set_new_status;
	int set_old_errno;
	int set_new_errno;
	int publish_status;
	const char *old_gateway;
	char events[32];
	size_t event_count;
};

static void
dhcp_bound_fake_event(struct dhcp_bound_fake *fake, char event)
{
	if (fake->event_count + 1 < sizeof(fake->events)) {
		fake->events[fake->event_count++] = event;
		fake->events[fake->event_count] = '\0';
	}
}

static int
dhcp_bound_fake_delete(void *context, const char *gateway)
{
	struct dhcp_bound_fake *fake = (struct dhcp_bound_fake *)context;

	if (strcmp(gateway, fake->old_gateway ? fake->old_gateway : "192.0.2.1") == 0) {
		dhcp_bound_fake_event(fake, 'd');
		return fake->delete_old_status;
	}
	dhcp_bound_fake_event(fake, 'D');
	return fake->delete_new_status;
}

static int
dhcp_bound_fake_clear(void *context)
{
	struct dhcp_bound_fake *fake = (struct dhcp_bound_fake *)context;

	dhcp_bound_fake_event(fake, 'C');
	if (fake->clear_errno)
		errno = fake->clear_errno;
	return fake->clear_status;
}

static int
dhcp_bound_fake_set(void *context, const char *ipaddr, const char *netmask)
{
	struct dhcp_bound_fake *fake = (struct dhcp_bound_fake *)context;

	(void)netmask;
	if (strcmp(ipaddr, "192.0.2.10") == 0) {
		dhcp_bound_fake_event(fake, 's');
		if (fake->set_old_errno)
			errno = fake->set_old_errno;
		return fake->set_old_status;
	}
	dhcp_bound_fake_event(fake, 'S');
	if (fake->set_new_errno)
		errno = fake->set_new_errno;
	return fake->set_new_status;
}

static int
dhcp_bound_fake_add(void *context, const char *gateway)
{
	struct dhcp_bound_fake *fake = (struct dhcp_bound_fake *)context;

	if (strcmp(gateway, fake->old_gateway ? fake->old_gateway : "192.0.2.1") == 0) {
		dhcp_bound_fake_event(fake, 'a');
		return fake->add_old_status;
	}
	dhcp_bound_fake_event(fake, 'A');
	return fake->add_new_status;
}

static int
dhcp_bound_fake_publish(void *context)
{
	struct dhcp_bound_fake *fake = (struct dhcp_bound_fake *)context;

	dhcp_bound_fake_event(fake, 'P');
	return fake->publish_status;
}

static const struct dhcp_lease_bound_ops dhcp_bound_fake_ops = {
	dhcp_bound_fake_delete,
	dhcp_bound_fake_clear,
	dhcp_bound_fake_set,
	dhcp_bound_fake_add,
	dhcp_bound_fake_publish
};


struct dhcp_nvram_fake {
	const char *names[3];
	const char *old_values[3];
	const char *new_values[3];
	char current[3][32];
	int fail_get_enabled;
	int fail_get_index;
	int fail_get_status;
	int fail_new_index;
	int fail_new_status;
	int fail_new_after_write;
	int fail_restore_index;
	int fail_restore_status;
	int fail_restore_after_write;
	char events[32];
	size_t event_count;
};

static void
dhcp_nvram_fake_event(struct dhcp_nvram_fake *fake, char event)
{
	if (fake->event_count + 1 < sizeof(fake->events)) {
		fake->events[fake->event_count++] = event;
		fake->events[fake->event_count] = '\0';
	}
}

static int
dhcp_nvram_fake_set(void *context, const char *name, const char *value)
{
	struct dhcp_nvram_fake *fake = (struct dhcp_nvram_fake *)context;
	int i;

	for (i = 0; i < 3; ++i) {
		if (strcmp(name, fake->names[i]) != 0)
			continue;
		if (strcmp(value, fake->new_values[i]) == 0) {
			dhcp_nvram_fake_event(fake, (char)('A' + i));
			if (i == fake->fail_new_index) {
				if (fake->fail_new_after_write)
					snprintf(fake->current[i], sizeof(fake->current[i]),
						 "%s", value);
				return fake->fail_new_status;
			}
		} else if (strcmp(value, fake->old_values[i]) == 0) {
			dhcp_nvram_fake_event(fake, (char)('a' + i));
			if (i == fake->fail_restore_index) {
				if (fake->fail_restore_after_write)
					snprintf(fake->current[i], sizeof(fake->current[i]),
						 "%s", value);
				return fake->fail_restore_status;
			}
		} else {
			return EINVAL;
		}
		snprintf(fake->current[i], sizeof(fake->current[i]), "%s", value);
		return 0;
	}

	return ENOENT;
}

static int
dhcp_nvram_fake_get(void *context, const char *name,
                    const char **value)
{
	struct dhcp_nvram_fake *fake = (struct dhcp_nvram_fake *)context;
	int i;

	for (i = 0; i < 3; ++i) {
		if (strcmp(name, fake->names[i]) != 0)
			continue;
		dhcp_nvram_fake_event(fake, 'r');
		if (fake->fail_get_enabled && i == fake->fail_get_index)
			return fake->fail_get_status;
		*value = fake->current[i][0] ? fake->current[i] : NULL;
		return 0;
	}
	return ENOENT;
}


static void
test_lan_dhcp_nvram_publish_compensates_partial_updates(void)
{
	struct dhcp_nvram_fake fake;
	struct dhcp_lease_nvram_value values[3];
	int rollback_status, i;

	memset(&fake, 0, sizeof(fake));
	fake.names[0] = "lan_ipaddr_t";
	fake.names[1] = "lan_netmask_t";
	fake.names[2] = "lan_gateway_t";
	fake.old_values[0] = "old-a";
	fake.old_values[1] = "old-b";
	fake.old_values[2] = "old-c";
	fake.new_values[0] = "new-a";
	fake.new_values[1] = "new-b";
	fake.new_values[2] = "new-c";
	values[0].name = fake.names[0];
	values[1].name = fake.names[1];
	values[2].name = fake.names[2];
	values[0].value = fake.new_values[0];
	values[1].value = fake.new_values[1];
	values[2].value = fake.new_values[2];
	values[0].previous_value = fake.old_values[0];
	values[1].previous_value = fake.old_values[1];
	values[2].previous_value = fake.old_values[2];
	fake.fail_new_index = -1;
	fake.fail_restore_index = -1;
	for (i = 0; i < 3; ++i)
		snprintf(fake.current[i], sizeof(fake.current[i]), "%s",
			 fake.old_values[i]);

	assert(dhcp_lease_nvram_publish(values, 3, dhcp_nvram_fake_set,
					&fake, &rollback_status) == 0);
	assert(rollback_status == 0);
	assert(strcmp(fake.events, "ABC") == 0);
	for (i = 0; i < 3; ++i)
		assert(strcmp(fake.current[i], fake.new_values[i]) == 0);

	memset(fake.events, 0, sizeof(fake.events));
	fake.event_count = 0;
	fake.fail_new_index = 2;
	fake.fail_new_status = ENOSPC;
	fake.fail_new_after_write = 0;
	assert(dhcp_lease_nvram_publish(values, 3, dhcp_nvram_fake_set,
					&fake, &rollback_status) == ENOSPC);
	assert(rollback_status == 0);
	assert(strcmp(fake.events, "ABCcba") == 0);
	for (i = 0; i < 3; ++i)
		assert(strcmp(fake.current[i], fake.old_values[i]) == 0);

	/* Simulate a successful ioctl followed by a close error, then a failed
	 * restore of that just-written key. Earlier keys must still be restored. */
	memset(fake.events, 0, sizeof(fake.events));
	fake.event_count = 0;
	fake.fail_new_after_write = 1;
	fake.fail_restore_index = 2;
	fake.fail_restore_status = EIO;
	assert(dhcp_lease_nvram_publish(values, 3, dhcp_nvram_fake_set,
					&fake, &rollback_status) == ENOSPC);
	assert(rollback_status == EIO);
	assert(strcmp(fake.events, "ABCcba") == 0);
	assert(strcmp(fake.current[0], "old-a") == 0);
	assert(strcmp(fake.current[1], "old-b") == 0);
	assert(strcmp(fake.current[2], "new-c") == 0);

	/*
	 * Recovery after a partial rollback must not stop at the first error or
	 * compensate an applied restore back to the failed candidate lease.
	 */
	for (i = 0; i < 3; ++i)
		snprintf(fake.current[i], sizeof(fake.current[i]), "%s",
			 fake.new_values[i]);
	memset(fake.events, 0, sizeof(fake.events));
	fake.event_count = 0;
	fake.fail_restore_index = 1;
	fake.fail_restore_status = EIO;
	fake.fail_restore_after_write = 0;
	assert(dhcp_lease_nvram_restore(values, 3, dhcp_nvram_fake_set,
					&fake, &rollback_status) == EIO);
	assert(rollback_status == EIO);
	assert(strcmp(fake.events, "cba") == 0);
	assert(strcmp(fake.current[0], "old-a") == 0);
	assert(strcmp(fake.current[1], "new-b") == 0);
	assert(strcmp(fake.current[2], "old-c") == 0);

	/* A close error can follow a successful ioctl. Keep that old value and
	 * continue restoring the rest rather than undoing the applied restore. */
	for (i = 0; i < 3; ++i)
		snprintf(fake.current[i], sizeof(fake.current[i]), "%s",
			 fake.new_values[i]);
	memset(fake.events, 0, sizeof(fake.events));
	fake.event_count = 0;
	fake.fail_restore_index = 2;
	fake.fail_restore_status = EIO;
	fake.fail_restore_after_write = 1;
	assert(dhcp_lease_nvram_restore(values, 3, dhcp_nvram_fake_set,
					&fake, &rollback_status) == EIO);
	assert(rollback_status == EIO);
	assert(strcmp(fake.events, "cba") == 0);
	for (i = 0; i < 3; ++i)
		assert(strcmp(fake.current[i], fake.old_values[i]) == 0);
}

static void
test_dhcp_lease_nvram_restore_if_current_protects_newer_writer(void)
{
	struct dhcp_nvram_fake fake;
	struct dhcp_lease_nvram_value values[3];
	char observed_storage[3][32];
	const char *observed_values[3];
	int restore_attempted, restore_status, status, i;

	memset(&fake, 0, sizeof(fake));
	fake.names[0] = "wan0_ipaddr";
	fake.names[1] = "wan0_gateway";
	fake.names[2] = "wan0_dns";
	fake.old_values[0] = "192.0.2.10";
	fake.old_values[1] = "192.0.2.1";
	fake.old_values[2] = "";
	fake.new_values[0] = "198.51.100.10";
	fake.new_values[1] = "198.51.100.1";
	fake.new_values[2] = "203.0.113.53";
	fake.fail_new_index = -1;
	fake.fail_restore_index = -1;
	for (i = 0; i < 3; ++i) {
		values[i].name = fake.names[i];
		values[i].value = fake.new_values[i];
		values[i].previous_value = fake.old_values[i];
		snprintf(fake.current[i], sizeof(fake.current[i]), "%s",
			 fake.new_values[i]);
	}

	/* A fully-published failed candidate is recoverable from its snapshot. */
	status = dhcp_lease_nvram_snapshot_copy(
		values, 3, dhcp_nvram_fake_get, &fake,
		&observed_storage[0][0], sizeof(observed_storage[0]),
		observed_values);
	assert(status == 0);
	{
		const char *candidate_value = values[0].value;

		values[0].value = NULL;
		restore_attempted = 1;
		status = dhcp_lease_nvram_restore_if_current(
			values, 3, observed_values, dhcp_nvram_fake_get,
			dhcp_nvram_fake_set, &fake,
			&restore_attempted, &restore_status);
		assert(status == EINVAL);
		assert(restore_attempted == 0 && restore_status == 0);
		values[0].value = candidate_value;
	}
	status = dhcp_lease_nvram_restore_if_current(
		values, 3, observed_values, dhcp_nvram_fake_get,
		dhcp_nvram_fake_set, &fake, &restore_attempted, &restore_status);
	assert(status == 0);
	assert(restore_attempted == 1 && restore_status == 0);
	for (i = 0; i < 3; ++i)
		assert(strcmp(fake.current[i], fake.old_values[i]) == 0);

	/* Capture and repair a genuine partial compensation. */
	for (i = 0; i < 3; ++i)
		snprintf(fake.current[i], sizeof(fake.current[i]), "%s",
			 fake.new_values[i]);
	snprintf(fake.current[0], sizeof(fake.current[0]), "%s",
		 fake.old_values[0]);
	status = dhcp_lease_nvram_snapshot_copy(
		values, 3, dhcp_nvram_fake_get, &fake,
		&observed_storage[0][0], sizeof(observed_storage[0]),
		observed_values);
	assert(status == 0);
	memset(fake.events, 0, sizeof(fake.events));
	fake.event_count = 0;
	status = dhcp_lease_nvram_restore_if_current(
		values, 3, observed_values, dhcp_nvram_fake_get,
		dhcp_nvram_fake_set, &fake, &restore_attempted, &restore_status);
	assert(status == 0);
	assert(restore_attempted == 1 && restore_status == 0);
	for (i = 0; i < 3; ++i)
		assert(strcmp(fake.current[i], fake.old_values[i]) == 0);

	/*
	 * A newer valid lease can overlap the failed candidate/previous values:
	 * only one field may change, while all other values remain identical.
	 * The exact pre-unlock snapshot must detect this even though a per-field
	 * candidate/prior allowlist would incorrectly authorize stale rollback.
	 */
	for (i = 0; i < 3; ++i)
		snprintf(fake.current[i], sizeof(fake.current[i]), "%s",
			 fake.new_values[i]);
	status = dhcp_lease_nvram_snapshot_copy(
		values, 3, dhcp_nvram_fake_get, &fake,
		&observed_storage[0][0], sizeof(observed_storage[0]),
		observed_values);
	assert(status == 0);
	snprintf(fake.current[0], sizeof(fake.current[0]), "%s",
		 fake.old_values[0]);
	memset(fake.events, 0, sizeof(fake.events));
	fake.event_count = 0;
	status = dhcp_lease_nvram_restore_if_current(
		values, 3, observed_values, dhcp_nvram_fake_get,
		dhcp_nvram_fake_set, &fake, &restore_attempted, &restore_status);
	assert(status == EAGAIN);
	assert(restore_attempted == 0 && restore_status == 0);
	assert(strcmp(fake.current[0], fake.old_values[0]) == 0);
	assert(strcmp(fake.current[1], fake.new_values[1]) == 0);
	assert(strcmp(fake.current[2], fake.new_values[2]) == 0);

	/* A distinct newer value also blocks stale recovery. */
	for (i = 0; i < 3; ++i)
		snprintf(fake.current[i], sizeof(fake.current[i]), "%s",
			 fake.new_values[i]);
	status = dhcp_lease_nvram_snapshot_copy(
		values, 3, dhcp_nvram_fake_get, &fake,
		&observed_storage[0][0], sizeof(observed_storage[0]),
		observed_values);
	assert(status == 0);
	snprintf(fake.current[1], sizeof(fake.current[1]), "%s", "newer-gateway");
	memset(fake.events, 0, sizeof(fake.events));
	fake.event_count = 0;
	status = dhcp_lease_nvram_restore_if_current(
		values, 3, observed_values, dhcp_nvram_fake_get,
		dhcp_nvram_fake_set, &fake, &restore_attempted, &restore_status);
	assert(status == EAGAIN);
	assert(restore_attempted == 0 && restore_status == 0);
	assert(strcmp(fake.current[0], fake.new_values[0]) == 0);
	assert(strcmp(fake.current[1], "newer-gateway") == 0);
	assert(strcmp(fake.current[2], fake.new_values[2]) == 0);

	/* Snapshot read errors prevent recovery before any setter is called. */
	fake.fail_get_enabled = 1;
	fake.fail_get_index = 2;
	fake.fail_get_status = EIO;
	memset(fake.events, 0, sizeof(fake.events));
	fake.event_count = 0;
	status = dhcp_lease_nvram_snapshot_copy(
		values, 3, dhcp_nvram_fake_get, &fake,
		&observed_storage[0][0], sizeof(observed_storage[0]),
		observed_values);
	assert(status == EIO);
	assert(observed_values[0] == NULL && observed_values[1] == NULL &&
	       observed_values[2] == NULL);
	assert(strcmp(fake.events, "rrr") == 0);
}

static void
test_dhcp_lease_nvram_publish_rejects_stale_snapshot(void)
{
	struct dhcp_nvram_fake fake;
	struct dhcp_lease_nvram_value values[3], restore_values[3];
	int publish_attempted, rollback_status, status, i;

	memset(&fake, 0, sizeof(fake));
	fake.names[0] = "wan0_ipaddr";
	fake.names[1] = "wan0_gateway";
	fake.names[2] = "wan0_dns";
	fake.old_values[0] = "192.0.2.10";
	fake.old_values[1] = "192.0.2.1";
	fake.old_values[2] = "";
	fake.new_values[0] = "198.51.100.10";
	fake.new_values[1] = "198.51.100.1";
	fake.new_values[2] = "203.0.113.53";
	fake.fail_new_index = -1;
	fake.fail_restore_index = -1;
	for (i = 0; i < 3; ++i) {
		values[i].name = fake.names[i];
		values[i].value = fake.new_values[i];
		values[i].previous_value = fake.old_values[i];
		snprintf(fake.current[i], sizeof(fake.current[i]), "%s",
			 fake.old_values[i]);
	}

	/* The expected tuple is current: verify all fields before any write. */
	status = dhcp_lease_nvram_publish_if_current(
		values, 3, dhcp_nvram_fake_get, dhcp_nvram_fake_set, &fake,
		&publish_attempted, &rollback_status);
	assert(status == 0);
	assert(publish_attempted == 1 && rollback_status == 0);
	assert(strcmp(fake.events, "rrrABC") == 0);
	for (i = 0; i < 3; ++i)
		assert(strcmp(fake.current[i], fake.new_values[i]) == 0);

	/* Reverse publication restores this tuple only while it remains current. */
	for (i = 0; i < 3; ++i) {
		restore_values[i].name = values[i].name;
		restore_values[i].value = values[i].previous_value;
		restore_values[i].previous_value = values[i].value;
	}
	memset(fake.events, 0, sizeof(fake.events));
	fake.event_count = 0;
	status = dhcp_lease_nvram_publish_if_current(
		restore_values, 3, dhcp_nvram_fake_get, dhcp_nvram_fake_set, &fake,
		&publish_attempted, &rollback_status);
	assert(status == 0);
	assert(publish_attempted == 1 && rollback_status == 0);
	assert(strcmp(fake.events, "rrrabc") == 0);
	for (i = 0; i < 3; ++i)
		assert(strcmp(fake.current[i], fake.old_values[i]) == 0);

	/* A newer callback's different tuple blocks this stale restoration. */
	for (i = 0; i < 3; ++i)
		snprintf(fake.current[i], sizeof(fake.current[i]), "%s",
			 fake.new_values[i]);
	snprintf(fake.current[1], sizeof(fake.current[1]), "%s", "newer-gateway");
	memset(fake.events, 0, sizeof(fake.events));
	fake.event_count = 0;
	status = dhcp_lease_nvram_publish_if_current(
		restore_values, 3, dhcp_nvram_fake_get, dhcp_nvram_fake_set, &fake,
		&publish_attempted, &rollback_status);
	assert(status == EAGAIN);
	assert(publish_attempted == 0 && rollback_status == 0);
	assert(strcmp(fake.events, "rr") == 0);
	assert(strcmp(fake.current[0], fake.new_values[0]) == 0);
	assert(strcmp(fake.current[1], "newer-gateway") == 0);
	assert(strcmp(fake.current[2], fake.new_values[2]) == 0);

	/* A newer callback committed between snapshot and publish. Refuse the
	 * stale lease and never compensate over the newer value. */
	memset(fake.events, 0, sizeof(fake.events));
	fake.event_count = 0;
	for (i = 0; i < 3; ++i)
		snprintf(fake.current[i], sizeof(fake.current[i]), "%s",
			 fake.old_values[i]);
	snprintf(fake.current[1], sizeof(fake.current[1]), "%s", "newer-gateway");
	status = dhcp_lease_nvram_publish_if_current(
		values, 3, dhcp_nvram_fake_get, dhcp_nvram_fake_set, &fake,
		&publish_attempted, &rollback_status);
	assert(status == EAGAIN);
	assert(publish_attempted == 0 && rollback_status == 0);
	assert(strcmp(fake.events, "rr") == 0);
	assert(strcmp(fake.current[0], fake.old_values[0]) == 0);
	assert(strcmp(fake.current[1], "newer-gateway") == 0);
	assert(strcmp(fake.current[2], fake.old_values[2]) == 0);

	/* A read failure also precedes all writes and must not trigger rollback. */
	memset(fake.events, 0, sizeof(fake.events));
	fake.event_count = 0;
	for (i = 0; i < 3; ++i)
		snprintf(fake.current[i], sizeof(fake.current[i]), "%s",
			 fake.old_values[i]);
	fake.fail_get_enabled = 1;
	fake.fail_get_index = 2;
	fake.fail_get_status = EIO;
	status = dhcp_lease_nvram_publish_if_current(
		values, 3, dhcp_nvram_fake_get, dhcp_nvram_fake_set, &fake,
		&publish_attempted, &rollback_status);
	assert(status == EIO);
	assert(publish_attempted == 0 && rollback_status == 0);
	assert(strcmp(fake.events, "rrr") == 0);
	for (i = 0; i < 3; ++i)
		assert(strcmp(fake.current[i], fake.old_values[i]) == 0);

	/* A missing NVRAM key is equivalent to the captured empty default. */
	fake.fail_get_enabled = 0;
	memset(fake.events, 0, sizeof(fake.events));
	fake.event_count = 0;
	status = dhcp_lease_nvram_publish_if_current(
		values, 3, dhcp_nvram_fake_get, dhcp_nvram_fake_set, &fake,
		&publish_attempted, &rollback_status);
	assert(status == 0);
	assert(publish_attempted == 1);
	assert(strcmp(fake.events, "rrrABC") == 0);
	assert(strcmp(fake.current[2], fake.new_values[2]) == 0);
}


static void
test_dhcp_lease_nvram_publish_attempts_all_and_restores_all(void)
{
	struct dhcp_nvram_fake fake;
	struct dhcp_lease_nvram_value values[3];
	int rollback_status, i;

	memset(&fake, 0, sizeof(fake));
	fake.names[0] = "wan0_dns";
	fake.names[1] = "wan0_domain";
	fake.names[2] = "wan0_wins";
	fake.old_values[0] = "old-dns";
	fake.old_values[1] = "old-domain";
	fake.old_values[2] = "old-wins";
	fake.new_values[0] = "new-dns";
	fake.new_values[1] = "new-domain";
	fake.new_values[2] = "new-wins";
	fake.fail_new_index = -1;
	fake.fail_restore_index = -1;
	for (i = 0; i < 3; ++i) {
		values[i].name = fake.names[i];
		values[i].value = fake.new_values[i];
		values[i].previous_value = fake.old_values[i];
		snprintf(fake.current[i], sizeof(fake.current[i]), "%s",
			 fake.old_values[i]);
	}

	/* Reject a malformed tail entry before any setter is called. */
	values[2].name = NULL;
	assert(dhcp_lease_nvram_publish(values, 3, dhcp_nvram_fake_set,
					&fake, &rollback_status) == EINVAL);
	assert(fake.event_count == 0);
	values[2].name = fake.names[2];

	/* A first-field error after write must still attempt later fields and
	 * restore the entire previous tuple in reverse order. */
	fake.fail_new_index = 0;
	fake.fail_new_status = ENOSPC;
	fake.fail_new_after_write = 1;
	assert(dhcp_lease_nvram_publish(values, 3, dhcp_nvram_fake_set,
					&fake, &rollback_status) == ENOSPC);
	assert(rollback_status == 0);
	assert(strcmp(fake.events, "ABCcba") == 0);
	for (i = 0; i < 3; ++i)
		assert(strcmp(fake.current[i], fake.old_values[i]) == 0);
}

/* A withdrawn IPTV lease stays deconfigured only when every required
 * operation succeeds. */
struct dhcp_viptv_deconfig_fake {
	int clear_status;
	int clear_errno;
	int route_status;
	int route_errno;
	int published;
	int publish_status;
	int publish_errno;
	char events[16];
	size_t event_count;
};

static void
test_dhcp_lease_6rd_snapshot_failure_restores_entire_tuple(void)
{
	struct dhcp_nvram_fake fake;
	struct dhcp_lease_nvram_value values[3];
	int rollback_status, i;

	memset(&fake, 0, sizeof(fake));
	fake.names[0] = "wan0_addr6";
	fake.names[1] = "wan0_6rd_size";
	fake.names[2] = "wan0_6rd_relay";
	fake.old_values[0] = "2001:db8:1::/64";
	fake.old_values[1] = "24";
	fake.old_values[2] = "192.0.2.1";
	fake.new_values[0] = "2001:db8:2::/64";
	fake.new_values[1] = "32";
	fake.new_values[2] = "198.51.100.1";
	fake.fail_new_index = 1;
	fake.fail_new_status = ENOSPC;
	fake.fail_new_after_write = 1;
	fake.fail_restore_index = -1;

	for (i = 0; i < 3; ++i) {
		values[i].name = fake.names[i];
		values[i].value = fake.new_values[i];
		values[i].previous_value = fake.old_values[i];
		snprintf(fake.current[i], sizeof(fake.current[i]), "%s",
			 fake.old_values[i]);
	}

	/* A failed close may still have applied; compensate all fields in reverse. */
	assert(dhcp_lease_nvram_publish(values, 3, dhcp_nvram_fake_set,
					&fake, &rollback_status) == ENOSPC);
	assert(rollback_status == 0);
	assert(strcmp(fake.events, "ABCcba") == 0);
	for (i = 0; i < 3; ++i)
		assert(strcmp(fake.current[i], fake.old_values[i]) == 0);
}


static void
dhcp_viptv_deconfig_event(struct dhcp_viptv_deconfig_fake *fake, char event)
{
	if (fake->event_count + 1 < sizeof(fake->events)) {
		fake->events[fake->event_count++] = event;
		fake->events[fake->event_count] = 0;
	}
}

static int
dhcp_viptv_deconfig_clear(void *context)
{
	struct dhcp_viptv_deconfig_fake *fake = (struct dhcp_viptv_deconfig_fake *)context;
	dhcp_viptv_deconfig_event(fake, 'C');
	errno = fake->clear_errno;
	return fake->clear_status;
}

static int
dhcp_viptv_deconfig_routes(void *context)
{
	struct dhcp_viptv_deconfig_fake *fake = (struct dhcp_viptv_deconfig_fake *)context;
	dhcp_viptv_deconfig_event(fake, 'R');
	errno = fake->route_errno;
	return fake->route_status;
}

static int
dhcp_viptv_deconfig_publish(void *context)
{
	struct dhcp_viptv_deconfig_fake *fake = (struct dhcp_viptv_deconfig_fake *)context;
	fake->published++;
	dhcp_viptv_deconfig_event(fake, 'P');
	errno = fake->publish_errno;
	return fake->publish_status;
}

static const struct dhcp_lease_viptv_deconfig_ops dhcp_viptv_deconfig_fake_ops = {
	dhcp_viptv_deconfig_clear,
	dhcp_viptv_deconfig_routes,
	dhcp_viptv_deconfig_publish
};



static void
test_dhcp_viptv_deconfig_preserves_returned_raw_errno(void)
{
	struct dhcp_viptv_deconfig_fake fake;
	int status;

	/* Route cleanup still runs, but a successful route callback must not
	 * replace the raw ifconfig() errno from the address clear. */
	memset(&fake, 0, sizeof(fake));
	fake.clear_status = -1;
	fake.clear_errno = ENODEV;
	fake.route_errno = EBUSY;
	errno = 0;
	status = dhcp_lease_viptv_deconfig_apply(
		&dhcp_viptv_deconfig_fake_ops, &fake);
	assert(status == -1);
	assert(errno == ENODEV);
	assert(strcmp(fake.events, "CR") == 0);
	assert(fake.published == 0);

	/* A non-idempotent raw route failure takes precedence over the clear
	 * status, so its own errno—not the earlier clear errno—must be returned. */
	memset(&fake, 0, sizeof(fake));
	fake.clear_status = -1;
	fake.clear_errno = ENODEV;
	fake.route_status = -1;
	fake.route_errno = EHOSTUNREACH;
	errno = 0;
	status = dhcp_lease_viptv_deconfig_apply(
		&dhcp_viptv_deconfig_fake_ops, &fake);
	assert(status == -1);
	assert(errno == EHOSTUNREACH);
	assert(strcmp(fake.events, "CR") == 0);
	assert(fake.published == 0);

	/* When the earlier address clear succeeds, preserve route errno despite
	 * a distinct errno left by a successful clear callback. */
	memset(&fake, 0, sizeof(fake));
	fake.clear_errno = EBUSY;
	fake.route_status = -1;
	fake.route_errno = EHOSTUNREACH;
	errno = 0;
	status = dhcp_lease_viptv_deconfig_apply(
		&dhcp_viptv_deconfig_fake_ops, &fake);
	assert(status == -1);
	assert(errno == EHOSTUNREACH);
	assert(strcmp(fake.events, "CR") == 0);
	assert(fake.published == 0);

	/* If a failing callback provides no errno, do not leak errno left by
	 * a later successful callback or misattribute an earlier callback's errno. */
	memset(&fake, 0, sizeof(fake));
	fake.clear_status = -1;
	fake.route_errno = EBUSY;
	errno = EINVAL;
	status = dhcp_lease_viptv_deconfig_apply(
		&dhcp_viptv_deconfig_fake_ops, &fake);
	assert(status == -1);
	assert(errno == 0);
	assert(strcmp(fake.events, "CR") == 0);

	memset(&fake, 0, sizeof(fake));
	fake.clear_status = -1;
	fake.clear_errno = ENODEV;
	fake.route_status = -1;
	errno = EINVAL;
	status = dhcp_lease_viptv_deconfig_apply(
		&dhcp_viptv_deconfig_fake_ops, &fake);
	assert(status == -1);
	assert(errno == 0);
	assert(strcmp(fake.events, "CR") == 0);

	/* The metadata publisher is returned directly, with its own raw errno. */
	memset(&fake, 0, sizeof(fake));
	fake.publish_status = -1;
	fake.publish_errno = ENOSPC;
	errno = 0;
	status = dhcp_lease_viptv_deconfig_apply(
		&dhcp_viptv_deconfig_fake_ops, &fake);
	assert(status == -1);
	assert(errno == ENOSPC);
	assert(strcmp(fake.events, "CRP") == 0);
	assert(fake.published == 1);
}


static void
test_dhcp_lease_text_fits_buffer(void)
{
	char old_address[16];

	assert(dhcp_lease_text_fits_buffer("", sizeof(old_address)));
	assert(dhcp_lease_text_fits_buffer("255.255.255.255", sizeof(old_address)));
	assert(!dhcp_lease_text_fits_buffer("255.255.255.255x", sizeof(old_address)));
	assert(!dhcp_lease_text_fits_buffer(NULL, sizeof(old_address)));
	assert(!dhcp_lease_text_fits_buffer("1.2.3.4", 0));
}


static void
test_dhcp_lease_required_option_is_missing_or_changed(void)
{
	assert(!dhcp_lease_required_option_is_missing_or_changed(
		"255.255.255.0", "255.255.255.0"));
	assert(dhcp_lease_required_option_is_missing_or_changed(
		"255.255.255.0", "255.255.254.0"));
	assert(dhcp_lease_required_option_is_missing_or_changed(
		"255.255.255.0", NULL));
	assert(!dhcp_lease_required_option_is_missing_or_changed(NULL, ""));
	assert(dhcp_lease_required_option_is_missing_or_changed(
		"", "192.0.2.10"));
}


struct dhcp_viptv_nvram_fake {
	const char *names[5];
	const char *old_values[5];
	const char *new_values[5];
	char current[5][48];
	int fail_new_index;
	int fail_restore_index;
	int fail_restore_status;
	int fail_new_after_write;
	char events[32];
	size_t event_count;
};

static void
dhcp_viptv_nvram_event(struct dhcp_viptv_nvram_fake *fake, char event)
{
	if (fake->event_count + 1 < sizeof(fake->events)) {
		fake->events[fake->event_count++] = event;
		fake->events[fake->event_count] = '\0';
	}
}

static int
dhcp_viptv_nvram_set(void *context, const char *name, const char *value)
{
	struct dhcp_viptv_nvram_fake *fake = (struct dhcp_viptv_nvram_fake *)context;
	size_t i;

	for (i = 0; i < 5; ++i) {
		if (strcmp(name, fake->names[i]) != 0)
			continue;
		if (strcmp(value, fake->new_values[i]) == 0) {
			dhcp_viptv_nvram_event(fake, (char)('A' + i));
			if ((int)i == fake->fail_new_index) {
				if (fake->fail_new_after_write)
					snprintf(fake->current[i], sizeof(fake->current[i]), "%s", value);
				return ENOSPC;
			}
		} else if (strcmp(value, fake->old_values[i]) == 0) {
			dhcp_viptv_nvram_event(fake, (char)('a' + i));
			if ((int)i == fake->fail_restore_index)
				return fake->fail_restore_status;
		} else {
			return EINVAL;
		}
		snprintf(fake->current[i], sizeof(fake->current[i]), "%s", value);
		return 0;
	}
	return ENOENT;
}

static void
test_dhcp_viptv_deconfig_metadata_clear_rolls_back_as_one_tuple(void)
{
	static const char *const names[5] = {
		"manv_ipaddr", "manv_gateway", "manv_routes",
		"manv_routes_ms", "manv_routes_rfc"
	};
	static const char *const old_values[5] = {
		"192.0.2.20", "192.0.2.1", "192.0.2.0/24 198.51.100.1",
		"198.51.100.0/24 192.0.2.1", "203.0.113.0/24 192.0.2.1"
	};
	static const char *const clear_values[5] = {
		"0.0.0.0", "", "", "", ""
	};
	struct dhcp_viptv_nvram_fake fake;
	struct dhcp_lease_nvram_value values[5];
	int rollback_status, i;

	memset(&fake, 0, sizeof(fake));
	fake.fail_new_index = -1;
	fake.fail_restore_index = -1;
	for (i = 0; i < 5; ++i) {
		fake.names[i] = names[i];
		fake.old_values[i] = old_values[i];
		fake.new_values[i] = clear_values[i];
		values[i].name = names[i];
		values[i].value = clear_values[i];
		values[i].previous_value = old_values[i];
		snprintf(fake.current[i], sizeof(fake.current[i]), "%s", old_values[i]);
	}

	/* All five lease fields become visible as one successful publication. */
	assert(dhcp_lease_nvram_publish(values, 5, dhcp_viptv_nvram_set,
					&fake, &rollback_status) == 0);
	assert(rollback_status == 0);
	assert(strcmp(fake.events, "ABCDE") == 0);
	for (i = 0; i < 5; ++i)
		assert(strcmp(fake.current[i], clear_values[i]) == 0);

	/* A partial write must restore the entire old tuple in reverse order. */
	memset(fake.events, 0, sizeof(fake.events));
	fake.event_count = 0;
	fake.fail_new_index = 2;
	fake.fail_new_after_write = 1;
	for (i = 0; i < 5; ++i)
		snprintf(fake.current[i], sizeof(fake.current[i]), "%s", old_values[i]);
	assert(dhcp_lease_nvram_publish(values, 5, dhcp_viptv_nvram_set,
					&fake, &rollback_status) == ENOSPC);
	assert(rollback_status == 0);
	assert(strcmp(fake.events, "ABCDEedcba") == 0);
	for (i = 0; i < 5; ++i)
		assert(strcmp(fake.current[i], old_values[i]) == 0);

	/* A failed compensating write is reported without skipping later fields. */
	memset(fake.events, 0, sizeof(fake.events));
	fake.event_count = 0;
	fake.fail_restore_index = 1;
	fake.fail_restore_status = EIO;
	for (i = 0; i < 5; ++i)
		snprintf(fake.current[i], sizeof(fake.current[i]), "%s", old_values[i]);
	assert(dhcp_lease_nvram_publish(values, 5, dhcp_viptv_nvram_set,
					&fake, &rollback_status) == ENOSPC);
	assert(rollback_status == EIO);
	assert(strcmp(fake.events, "ABCDEedcba") == 0);
	assert(strcmp(fake.current[0], old_values[0]) == 0);
	assert(strcmp(fake.current[1], clear_values[1]) == 0);
	assert(strcmp(fake.current[2], old_values[2]) == 0);
	assert(strcmp(fake.current[3], old_values[3]) == 0);
	assert(strcmp(fake.current[4], old_values[4]) == 0);
}

struct dhcp_nvram_tuple_fake {
	const char *names[12];
	const char *old_values[12];
	const char *new_values[12];
	char current[12][16];
	int fail_new_index;
	char events[32];
	size_t event_count;
};

static void
dhcp_nvram_tuple_event(struct dhcp_nvram_tuple_fake *fake, char event)
{
	if (fake->event_count + 1 < sizeof(fake->events)) {
		fake->events[fake->event_count++] = event;
		fake->events[fake->event_count] = '\0';
	}
}

static int
dhcp_nvram_tuple_set(void *context, const char *name, const char *value)
{
	struct dhcp_nvram_tuple_fake *fake = (struct dhcp_nvram_tuple_fake *)context;
	size_t i;

	for (i = 0; i < 12; ++i) {
		if (!fake->names[i])
			continue;
		if (strcmp(name, fake->names[i]) != 0)
			continue;
		if (strcmp(value, fake->new_values[i]) == 0) {
			dhcp_nvram_tuple_event(fake, (char)('A' + i));
			snprintf(fake->current[i], sizeof(fake->current[i]), "%s", value);
			if ((int)i == fake->fail_new_index)
				return ENOSPC;
			return 0;
		}
		if (strcmp(value, fake->old_values[i]) == 0) {
			dhcp_nvram_tuple_event(fake, (char)('a' + i));
			snprintf(fake->current[i], sizeof(fake->current[i]), "%s", value);
			return 0;
		}
		return EINVAL;
	}
	return ENOENT;
}

static void
test_dhcp_lease_nvram_publish_restores_full_wan_bound_tuple(void)
{
	static const char *const names[12] = {
		"wan0_ipaddr", "wan0_netmask", "wan0_dns", "wan0_wins",
		"wan0_mtu", "wan0_routes", "wan0_routes_ms", "wan0_routes_rfc",
		"wan0_domain", "wan0_lease", "wan0_gateway", "wan0_dltime"
	};
	static const char *const old_values[12] = {
		"old-ip", "old-mask", "old-dns", "old-wins", "old-mtu",
		"old-routes", "old-routes-ms", "old-routes-rfc", "old-domain",
		"old-lease", "old-gateway", "old-dltime"
	};
	static const char *const new_values[12] = {
		"new-ip", "new-mask", "new-dns", "new-wins", "new-mtu",
		"new-routes", "new-routes-ms", "new-routes-rfc", "new-domain",
		"new-lease", "new-gateway", "new-dltime"
	};
	struct dhcp_nvram_tuple_fake fake;
	struct dhcp_lease_nvram_value values[12];
	int rollback_status, i;

	memset(&fake, 0, sizeof(fake));
	fake.fail_new_index = 4;
	for (i = 0; i < 12; ++i) {
		fake.names[i] = names[i];
		fake.old_values[i] = old_values[i];
		fake.new_values[i] = new_values[i];
		values[i].name = names[i];
		values[i].value = new_values[i];
		values[i].previous_value = old_values[i];
		snprintf(fake.current[i], sizeof(fake.current[i]), "%s", old_values[i]);
	}
	assert(dhcp_lease_nvram_publish(values, 12, dhcp_nvram_tuple_set,
					&fake, &rollback_status) == ENOSPC);
	assert(rollback_status == 0);
	assert(strcmp(fake.events, "ABCDEFGHIJKLlkjihgfedcba") == 0);
	for (i = 0; i < 12; ++i)
		assert(strcmp(fake.current[i], old_values[i]) == 0);
}


static void
test_dhcp_lease_fast_renew_publishes_dltime_as_one_checked_value(void)
{
	struct dhcp_nvram_tuple_fake fake;
	struct dhcp_lease_nvram_value value;
	int rollback_status;

	memset(&fake, 0, sizeof(fake));
	fake.names[0] = "wan0_dltime";
	fake.old_values[0] = "123";
	fake.new_values[0] = "456";
	fake.fail_new_index = -1;
	snprintf(fake.current[0], sizeof(fake.current[0]), "%s",
		 fake.old_values[0]);

	value.name = fake.names[0];
	value.value = fake.new_values[0];
	value.previous_value = fake.old_values[0];
	assert(dhcp_lease_nvram_publish(&value, 1, dhcp_nvram_tuple_set,
					&fake, &rollback_status) == 0);
	assert(rollback_status == 0);
	assert(strcmp(fake.events, "A") == 0);
	assert(strcmp(fake.current[0], "456") == 0);
}

static void
test_dhcp_lease_nvram_reverse_snapshot_validates_complete_tuple(void)
{
	struct dhcp_lease_nvram_value values[3], reversed[3];
	const char *const names[3] = {
		"wan0_ipaddr", "wan0_gateway", "wan0_dns"
	};
	const char *const candidates[3] = {
		"198.51.100.10", "198.51.100.1", "203.0.113.53"
	};
	const char *const previous[3] = {
		"192.0.2.10", "192.0.2.1", ""
	};
	size_t i;

	memset(reversed, 0, sizeof(reversed));
	for (i = 0; i < 3; ++i) {
		values[i].name = names[i];
		values[i].value = candidates[i];
		values[i].previous_value = previous[i];
	}
	assert(dhcp_lease_nvram_reverse_snapshot(values, 3, reversed) == 0);
	for (i = 0; i < 3; ++i) {
		assert(reversed[i].name == values[i].name);
		assert(reversed[i].value == values[i].previous_value);
		assert(reversed[i].previous_value == values[i].value);
	}

	/* Validate the entire input before modifying any destination entry. */
	memset(reversed, 0, sizeof(reversed));
	values[2].previous_value = NULL;
	assert(dhcp_lease_nvram_reverse_snapshot(values, 3, reversed) == EINVAL);
	for (i = 0; i < 3; ++i) {
		assert(reversed[i].name == NULL);
		assert(reversed[i].value == NULL);
		assert(reversed[i].previous_value == NULL);
	}
	values[2].previous_value = previous[2];
	assert(dhcp_lease_nvram_reverse_snapshot(values, 0, reversed) == EINVAL);
	assert(dhcp_lease_nvram_reverse_snapshot(values, 3, NULL) == EINVAL);
	assert(dhcp_lease_nvram_reverse_snapshot(values, 3, values) == EINVAL);
}


static void
test_dhcp_lease_optional_value_select_preserves_valid_previous(void)
{
	const char *selected;

	selected = dhcp_lease_optional_value_select(
		"8.8.8.8", "1.1.1.1", 1, 1);
	assert(strcmp(selected, "8.8.8.8") == 0);

	/* Malformed non-empty options must not erase the last valid values. */
	selected = dhcp_lease_optional_value_select(
		"8.8.8.8;reboot", "1.1.1.1", 0, 1);
	assert(strcmp(selected, "1.1.1.1") == 0);

	/* Never carry forward a corrupt previous value. */
	selected = dhcp_lease_optional_value_select(
		"bad-option", "bad-previous", 0, 0);
	assert(strcmp(selected, "") == 0);

	/* Empty and absent options remain explicit withdrawals. */
	selected = dhcp_lease_optional_value_select("", "1.1.1.1", 1, 1);
	assert(strcmp(selected, "") == 0);
	selected = dhcp_lease_optional_value_select(NULL, "1.1.1.1", 0, 1);
	assert(strcmp(selected, "") == 0);
	selected = dhcp_lease_optional_value_select("bad-option", NULL, 0, 0);
	assert(strcmp(selected, "") == 0);
}

static void
test_lan_dhcp_optional_values_keep_last_valid_when_malformed(void)
{
	const char *candidate, *previous, *selected;

	/* A malformed DNS/WINS list keeps the validated value already in NVRAM. */
	candidate = "8.8.8.8;reboot";
	previous = "1.1.1.1";
	selected = dhcp_lease_optional_value_select(
		candidate, previous,
		dhcp_lease_ipv4_list_is_valid(candidate, 255, 16, 1),
		dhcp_lease_ipv4_list_is_valid(previous, 255, 16, 1));
	assert(strcmp(selected, previous) == 0);

	candidate = "192.0.2.53;192.0.2.999";
	previous = "192.0.2.10";
	selected = dhcp_lease_optional_value_select(
		candidate, previous,
		dhcp_lease_ipv4_list_is_valid(candidate, 255, 16, 1),
		dhcp_lease_ipv4_list_is_valid(previous, 255, 16, 1));
	assert(strcmp(selected, previous) == 0);

	/* A valid replacement is accepted; a valid empty option is a withdrawal. */
	candidate = "8.8.4.4";
	selected = dhcp_lease_optional_value_select(
		candidate, previous,
		dhcp_lease_ipv4_list_is_valid(candidate, 255, 16, 1),
		dhcp_lease_ipv4_list_is_valid(previous, 255, 16, 1));
	assert(strcmp(selected, candidate) == 0);
	candidate = "";
	selected = dhcp_lease_optional_value_select(
		candidate, previous,
		dhcp_lease_ipv4_list_is_valid(candidate, 255, 16, 1),
		dhcp_lease_ipv4_list_is_valid(previous, 255, 16, 1));
	assert(strcmp(selected, "") == 0);

	/* The domain option uses the same rule with its dedicated grammar. */
	candidate = "lan.example/reboot";
	previous = "lan.example";
	selected = dhcp_lease_optional_value_select(
		candidate, previous,
		!*candidate || dnsmasq_valid_server_domain(candidate),
		!*previous || dnsmasq_valid_server_domain(previous));
	assert(strcmp(selected, previous) == 0);
	candidate = "";
	selected = dhcp_lease_optional_value_select(
		candidate, previous,
		!*candidate || dnsmasq_valid_server_domain(candidate),
		!*previous || dnsmasq_valid_server_domain(previous));
	assert(strcmp(selected, "") == 0);

	/* A malformed value must not resurrect a corrupt previous snapshot. */
	candidate = "bad-option";
	previous = "also-bad";
	selected = dhcp_lease_optional_value_select(
		candidate, previous,
		dhcp_lease_ipv4_list_is_valid(candidate, 255, 16, 1),
		dhcp_lease_ipv4_list_is_valid(previous, 255, 16, 1));
	assert(strcmp(selected, "") == 0);
}
static void
test_dhcp_lease_mtu_option_withdrawal_restores_default(void)
{
	int mtu = 0, supported = 0, reapply = 0;

	assert(dhcp_lease_mtu_option_value(NULL, &mtu, &supported) == 0);
	assert(supported == 1 && mtu == DHCP_LEASE_DEFAULT_MTU);

	assert(dhcp_lease_mtu_option_value("1400", &mtu, &supported) == 0);
	assert(supported == 1 && mtu == 1400);
	assert(dhcp_lease_mtu_option_value("576", &mtu, &supported) == 0);
	assert(supported == 1 && mtu == 576);
	assert(dhcp_lease_mtu_option_value("1500", &mtu, &supported) == 0);
	assert(supported == 1 && mtu == 1500);

	assert(dhcp_lease_mtu_option_value("575", &mtu, &supported) == 0);
	assert(supported == 0 && mtu == 0);
	assert(dhcp_lease_mtu_option_value("1501", &mtu, &supported) == 0);
	assert(supported == 0 && mtu == 0);
	assert(dhcp_lease_mtu_option_value("1400;reboot", &mtu, &supported) == 0);
	assert(supported == 0 && mtu == 0);
	assert(dhcp_lease_mtu_option_value(NULL, NULL, &supported) == EINVAL);
	assert(dhcp_lease_mtu_option_value(NULL, &mtu, NULL) == EINVAL);

	/* Withdrawal resets a recorded 1400-byte lease to 1500. */
	assert(dhcp_lease_mtu_should_reapply(1400, 1, 1500, &reapply) == 0);
	assert(reapply == 1);
	assert(dhcp_lease_mtu_should_reapply(1500, 1, 1500, &reapply) == 0);
	assert(reapply == 0);
	/* An empty previous snapshot already means the startup default. */
	assert(dhcp_lease_mtu_should_reapply(0, 0, 1500, &reapply) == 0);
	assert(reapply == 0);
	assert(dhcp_lease_mtu_should_reapply(1500, 1, 1400, &reapply) == 0);
	assert(reapply == 1);
	assert(dhcp_lease_mtu_should_reapply(1500, 2, 1500, &reapply) == EINVAL);
	assert(dhcp_lease_mtu_should_reapply(1500, 1, 1500, NULL) == EINVAL);
}

static void
test_invalid_lan_router_option_is_not_treated_as_withdrawal(void)
{
	char gateway[INET_ADDRSTRLEN];
	int has_gateway = 1;

	assert(dhcp_lease_router_option_parse("192.0.2.1 999.1.1.1",
		gateway, sizeof(gateway), &has_gateway) == EINVAL);
	assert(gateway[0] == '\0');
	assert(has_gateway == 0);

	has_gateway = 1;
	assert(dhcp_lease_router_option_parse("192.0.2.1;reboot",
		gateway, sizeof(gateway), &has_gateway) == EINVAL);
	assert(gateway[0] == '\0');
	assert(has_gateway == 0);

	/* Absent and empty Router options are valid route withdrawals. */
	assert(dhcp_lease_router_option_parse(NULL, gateway,
		sizeof(gateway), &has_gateway) == 0);
	assert(gateway[0] == '\0' && has_gateway == 0);
	assert(dhcp_lease_router_option_parse(" \t ", gateway,
		sizeof(gateway), &has_gateway) == 0);
	assert(gateway[0] == '\0' && has_gateway == 0);
}


static void
test_dhcp_gateway_options_require_unicast_next_hops(void)
{
	char gateway[INET_ADDRSTRLEN];
	int has_gateway = 1;
	static const char *const invalid_router_options[] = {
		"127.0.0.1", "0.0.0.1", "224.0.0.1", "240.0.0.1",
		"255.255.255.255", "192.0.2.1 224.0.0.1"
	};
	size_t i;

	assert(dhcp_lease_ipv4_gateway_is_valid("192.168.1.1"));
	assert(dhcp_lease_ipv4_gateway_is_valid("169.254.10.1"));
	assert(dhcp_lease_ipv4_gateway_is_valid("192.0.2.1"));
	assert(!dhcp_lease_ipv4_gateway_is_valid("0.0.0.0"));
	assert(!dhcp_lease_ipv4_gateway_is_valid("0.0.0.1"));
	assert(!dhcp_lease_ipv4_gateway_is_valid("127.0.0.1"));
	assert(!dhcp_lease_ipv4_gateway_is_valid("224.0.0.1"));
	assert(!dhcp_lease_ipv4_gateway_is_valid("240.0.0.1"));
	assert(!dhcp_lease_ipv4_gateway_is_valid("255.255.255.255"));
	assert(!dhcp_lease_ipv4_gateway_is_valid("192.0.2.1junk"));
	assert(!dhcp_lease_ipv4_gateway_is_valid("127.1"));

	for (i = 0; i < sizeof(invalid_router_options) /
			 sizeof(invalid_router_options[0]); ++i) {
		has_gateway = 1;
		assert(dhcp_lease_router_option_parse(invalid_router_options[i],
			gateway, sizeof(gateway), &has_gateway) == EINVAL);
		assert(gateway[0] == '\0' && has_gateway == 0);
	}
	assert(dhcp_lease_router_option_parse("169.254.10.1 192.168.1.1",
		gateway, sizeof(gateway), &has_gateway) == 0);
	assert(has_gateway == 1 && strcmp(gateway, "169.254.10.1") == 0);
	assert(!dhcp_lease_ipv4_gateway_list_is_valid(
		"192.0.2.1 127.0.0.1", 255, 16, 1));

	assert(!dhcp_lease_legacy_route_list_is_valid(
		"192.0.2.0/24/127.0.0.1", 128U, 1));
	assert(!dhcp_lease_legacy_route_list_is_valid(
		"192.0.2.0/24/224.0.0.1", 128U, 1));
	assert(!dhcp_lease_classless_route_list_is_valid(
		"0.0.0.0/0 127.0.0.1", 128U, 1));
	assert(!dhcp_lease_classless_route_list_is_valid(
		"192.0.2.0/24 224.0.0.1", 128U, 1));
	assert(dhcp_lease_classless_route_list_is_valid(
		"0.0.0.0/0 169.254.10.1", 128U, 1));
	/* RFC3442 permits a zero next hop for directly connected subnets. */
	assert(dhcp_lease_classless_route_list_is_valid(
		"192.0.2.0/24 0.0.0.0", 128U, 1));
	assert(dhcp_lease_classless_route_list_is_valid(
		"10.0.0.0/8 0.0.0.0", 128U, 1));
	assert(dhcp_lease_classless_route_list_is_valid(
		"0.0.0.0/0 0.0.0.0", 128U, 1));
	assert(!dhcp_lease_legacy_route_list_is_valid(
		"192.0.2.0/24 0.0.0.0", 128U, 1));

	strcpy(gateway, "192.0.2.99");
	assert(dhcp_lease_classless_default_gateway(
		"0.0.0.0/0 127.0.0.1", gateway, sizeof(gateway)) == EINVAL);
	assert(gateway[0] == '\0');
	strcpy(gateway, "192.0.2.99");
	assert(dhcp_lease_gateway_option_select(
		"192.0.2.1", "0.0.0.0/0 224.0.0.1", NULL,
		gateway, sizeof(gateway)) == EINVAL);
	assert(gateway[0] == '\0');
	strcpy(gateway, "192.0.2.99");
	assert(dhcp_lease_gateway_option_select(
		"127.0.0.1", NULL, NULL, gateway, sizeof(gateway)) == EINVAL);
	assert(gateway[0] == '\0');
	assert(dhcp_lease_router_is_changed("127.0.0.1", "127.0.0.1",
		gateway, sizeof(gateway)));
	assert(gateway[0] == '\0');
}

static void
test_dhcp_lease_duration_defaults_and_rejects_invalid_callback_values(void)
{
	unsigned int seconds = 0;

	/* Match BusyBox's effective option-51 value when the option is absent. */
	assert(dhcp_lease_effective_duration_seconds(NULL, &seconds) == 0);
	assert(seconds == DHCP_LEASE_DEFAULT_DURATION_SECONDS);
	assert(dhcp_lease_effective_duration_seconds("16", &seconds) == 0);
	assert(seconds == 16U);
	assert(dhcp_lease_effective_duration_seconds("3600", &seconds) == 0);
	assert(seconds == 3600U);
	assert(dhcp_lease_effective_duration_seconds("268435455", &seconds) == 0);
	assert(seconds == DHCP_LEASE_MAX_DURATION_SECONDS);

	/* Empty or malformed present values must never be committed as zero. */
	assert(dhcp_lease_effective_duration_seconds("", &seconds) == EINVAL);
	assert(seconds == DHCP_LEASE_DEFAULT_DURATION_SECONDS);
	assert(dhcp_lease_effective_duration_seconds("0", &seconds) == EINVAL);
	assert(dhcp_lease_effective_duration_seconds("15", &seconds) == EINVAL);
	assert(dhcp_lease_effective_duration_seconds("268435456", &seconds) == EINVAL);
	assert(dhcp_lease_effective_duration_seconds("4294967295", &seconds) == EINVAL);
	assert(dhcp_lease_effective_duration_seconds("3600 7200", &seconds) == EINVAL);
	assert(dhcp_lease_effective_duration_seconds("15x", &seconds) == EINVAL);
	assert(dhcp_lease_effective_duration_seconds("-1", &seconds) == EINVAL);
	assert(dhcp_lease_effective_duration_seconds(NULL, NULL) == EINVAL);
}

static void
test_dhcp_route_destination_normalization(void)
{
	char destination[INET_ADDRSTRLEN];
	char alias[INET_ADDRSTRLEN] = "192.0.2.129";
	char small[8] = "stale";

	assert(dhcp_lease_route_destination_normalize(
		"192.0.2.129", 24U, destination, sizeof(destination)) == 0);
	assert(strcmp(destination, "192.0.2.0") == 0);
	assert(dhcp_lease_route_destination_normalize(
		"10.20.30.129", 25U, destination, sizeof(destination)) == 0);
	assert(strcmp(destination, "10.20.30.128") == 0);
	assert(dhcp_lease_route_destination_normalize(
		"10.20.30.129", 32U, destination, sizeof(destination)) == 0);
	assert(strcmp(destination, "10.20.30.129") == 0);
	assert(dhcp_lease_route_destination_normalize(
		"0.0.0.0", 0U, destination, sizeof(destination)) == 0);
	assert(strcmp(destination, "0.0.0.0") == 0);

	/* Parse first so the input and output buffers may safely alias. */
	assert(dhcp_lease_route_destination_normalize(
		alias, 24U, alias, sizeof(alias)) == 0);
	assert(strcmp(alias, "192.0.2.0") == 0);

	strcpy(destination, "192.0.2.1");
	assert(dhcp_lease_route_destination_normalize(
		"192.0.2.1", 0U, destination, sizeof(destination)) == EINVAL);
	assert(destination[0] == '\0');
	strcpy(destination, "192.0.2.1");
	assert(dhcp_lease_route_destination_normalize(
		"192.0.2.1", 33U, destination, sizeof(destination)) == EINVAL);
	assert(destination[0] == '\0');

	assert(dhcp_lease_route_destination_normalize(
		"192.0.2.129", 24U, small, sizeof(small)) != 0);
	assert(small[0] == '\0');
	assert(dhcp_lease_route_destination_normalize(
		"192.0.2.129", 24U, NULL, sizeof(destination)) == EINVAL);
	assert(dhcp_lease_route_destination_normalize(
		"192.0.2.129", 24U, destination, 0U) == EINVAL);
}

static void
test_dhcp_classless_default_route_ownership(void)
{
	assert(dhcp_lease_classless_route_is_lan_default(
		"lanv_", 0U, "192.0.2.1"));
	assert(!dhcp_lease_classless_route_is_lan_default(
		"lanv_", 0U, "0.0.0.0"));
	assert(!dhcp_lease_classless_route_is_lan_default(
		"lanv_", 24U, "192.0.2.1"));
	assert(!dhcp_lease_classless_route_is_lan_default(
		"wanx_", 0U, "192.0.2.1"));
	assert(!dhcp_lease_classless_route_is_lan_default(
		NULL, 0U, "192.0.2.1"));
}

static void
test_dhcp_lease_resolver_refresh_retries_unchanged_lease(void)
{
	/* Changed and unchanged lease snapshots both reconcile after success. */
	assert(dhcp_lease_resolver_refresh_required(0, 0) == 1);
	/* Never publish a resolver snapshot after read or NVRAM commit failure. */
	assert(dhcp_lease_resolver_refresh_required(EIO, 0) == 0);
	assert(dhcp_lease_resolver_refresh_required(0, ENOSPC) == 0);
	assert(dhcp_lease_resolver_refresh_required(EIO, ENOSPC) == 0);
}

static void
test_dhcp_bound_apply_reconciles_unchanged_default_gateway(void)
{
	struct dhcp_bound_fake fake;
	int rollback_status, status;

	memset(&fake, 0, sizeof(fake));
	fake.old_gateway = "192.0.2.1";
	errno = EACCES;
	status = dhcp_lease_bound_apply(
		"192.0.2.10", "255.255.255.0", fake.old_gateway,
		"192.0.2.10", "255.255.255.0", fake.old_gateway,
		0, 0, 1, &dhcp_bound_fake_ops, &fake, &rollback_status);
	assert(status == 0);
	assert(rollback_status == 0);
	assert(errno == EACCES);
	assert(strcmp(fake.events, "aP") == 0);

	/* An already-present default route is an idempotent EEXIST success. */
	memset(&fake, 0, sizeof(fake));
	fake.old_gateway = "192.0.2.1";
	fake.add_old_status = EEXIST;
	status = dhcp_lease_bound_apply(
		"192.0.2.10", "255.255.255.0", fake.old_gateway,
		"192.0.2.10", "255.255.255.0", fake.old_gateway,
		0, 0, 1, &dhcp_bound_fake_ops, &fake, &rollback_status);
	assert(status == 0);
	assert(rollback_status == 0);
	assert(strcmp(fake.events, "aP") == 0);

	/* A failed resolver publication rolls back only the route it just added. */
	memset(&fake, 0, sizeof(fake));
	fake.old_gateway = "192.0.2.1";
	fake.publish_status = ENOSPC;
	status = dhcp_lease_bound_apply(
		"192.0.2.10", "255.255.255.0", fake.old_gateway,
		"192.0.2.10", "255.255.255.0", fake.old_gateway,
		0, 0, 1, &dhcp_bound_fake_ops, &fake, &rollback_status);
	assert(status == ENOSPC);
	assert(rollback_status == 0);
	assert(strcmp(fake.events, "aPd") == 0);
}


static void
test_dhcp_lease_bound_apply_preserves_primary_errno(void)
{
	struct dhcp_bound_fake fake;
	int rollback_status, transaction_status;

	/* ifconfig() may return raw -1 with errno. Successful compensation must
	 * not replace the first failure with its own errno side channel. */
	memset(&fake, 0, sizeof(fake));
	fake.set_new_status = -1;
	fake.set_new_errno = EHOSTUNREACH;
	fake.set_old_errno = EBUSY;
	errno = 0;
	transaction_status = dhcp_lease_bound_apply(
		"192.0.2.10", "255.255.255.0", "192.0.2.1",
		"198.51.100.20", "255.255.255.128", "198.51.100.1",
		1, 1, 1, &dhcp_bound_fake_ops, &fake, &rollback_status);
	assert(transaction_status == -1);
	assert(rollback_status == 0);
	assert(errno == EHOSTUNREACH);
	assert(strcmp(fake.events, "dCSsa") == 0);

	/* Positive errno statuses override a conflicting errno side channel. */
	memset(&fake, 0, sizeof(fake));
	fake.set_new_status = ENOSPC;
	fake.set_new_errno = EIO;
	fake.set_old_errno = EBUSY;
	errno = 0;
	transaction_status = dhcp_lease_bound_apply(
		"192.0.2.10", "255.255.255.0", "192.0.2.1",
		"198.51.100.20", "255.255.255.128", "198.51.100.1",
		1, 1, 1, &dhcp_bound_fake_ops, &fake, &rollback_status);
	assert(transaction_status == ENOSPC);
	assert(rollback_status == 0);
	assert(errno == ENOSPC);
	assert(strcmp(fake.events, "dCSsa") == 0);

	/* Clear-address failures keep their errno through successful rollback. */
	memset(&fake, 0, sizeof(fake));
	fake.clear_status = -1;
	fake.clear_errno = EHOSTUNREACH;
	fake.set_old_errno = EBUSY;
	errno = EACCES;
	transaction_status = dhcp_lease_bound_apply(
		"192.0.2.10", "255.255.255.0", "192.0.2.1",
		"198.51.100.20", "255.255.255.128", "198.51.100.1",
		1, 1, 1, &dhcp_bound_fake_ops, &fake, &rollback_status);
	assert(transaction_status == -1);
	assert(rollback_status == 0);
	assert(errno == EHOSTUNREACH);
	assert(strcmp(fake.events, "dCsa") == 0);

	/* Raw -1 without a fresh errno must not inherit the caller's stale errno. */
	memset(&fake, 0, sizeof(fake));
	fake.set_new_status = -1;
	fake.set_old_errno = EBUSY;
	errno = EACCES;
	transaction_status = dhcp_lease_bound_apply(
		"192.0.2.10", "255.255.255.0", "192.0.2.1",
		"198.51.100.20", "255.255.255.128", "198.51.100.1",
		1, 1, 1, &dhcp_bound_fake_ops, &fake, &rollback_status);
	assert(transaction_status == -1);
	assert(rollback_status == 0);
	assert(errno == EIO);
	assert(strcmp(fake.events, "dCSsa") == 0);

	/* Callback errno resets must not leak into an otherwise successful call. */
	memset(&fake, 0, sizeof(fake));
	errno = EACCES;
	transaction_status = dhcp_lease_bound_apply(
		"192.0.2.10", "255.255.255.0", "192.0.2.1",
		"198.51.100.20", "255.255.255.128", "198.51.100.1",
		1, 1, 1, &dhcp_bound_fake_ops, &fake, &rollback_status);
	assert(transaction_status == 0);
	assert(rollback_status == 0);
	assert(errno == EACCES);
	assert(strcmp(fake.events, "dCSAP") == 0);
}


static void
test_dhcp_legacy_gateway_cleanup_preserves_compatibility(void)
{
	assert(dhcp_lease_legacy_gateway_is_valid_for_cleanup("192.0.2.1"));
	assert(dhcp_lease_legacy_gateway_is_valid_for_cleanup("192.0.2"));
	assert(dhcp_lease_legacy_gateway_is_valid_for_cleanup(
		"0300.0000.0002.0001"));

	/* inet_aton aliases for INADDR_ANY are not gateway routes. */
	assert(!dhcp_lease_legacy_gateway_is_valid_for_cleanup("0"));
	assert(!dhcp_lease_legacy_gateway_is_valid_for_cleanup("0.0"));
	assert(!dhcp_lease_legacy_gateway_is_valid_for_cleanup("0.0.0.0"));
	assert(!dhcp_lease_legacy_gateway_is_valid_for_cleanup("invalid"));
	assert(!dhcp_lease_legacy_gateway_is_valid_for_cleanup(""));
	assert(!dhcp_lease_legacy_gateway_is_valid_for_cleanup(NULL));
}


static void
test_dhcp_bound_apply_cleans_legacy_gateway_alias(void)
{
	struct dhcp_bound_fake fake;
	int rollback_status, transaction_status;

	/* A gateway saved by old firmware is parsed by route_del() with inet_aton. */
	memset(&fake, 0, sizeof(fake));
	fake.old_gateway = "192.0.2";
	transaction_status = dhcp_lease_bound_apply(
		"192.0.2.10", "255.255.255.0", fake.old_gateway,
		"192.0.2.10", "255.255.255.0", "198.51.100.1",
		0, 0, 1, &dhcp_bound_fake_ops, &fake, &rollback_status);
	assert(transaction_status == 0 && rollback_status == 0);
	assert(strcmp(fake.events, "dAP") == 0);

	/* A failed publication must restore the exact legacy route spelling. */
	memset(&fake, 0, sizeof(fake));
	fake.old_gateway = "192.0.2";
	fake.publish_status = ENOSPC;
	transaction_status = dhcp_lease_bound_apply(
		"192.0.2.10", "255.255.255.0", fake.old_gateway,
		"192.0.2.10", "255.255.255.0", "198.51.100.1",
		0, 0, 1, &dhcp_bound_fake_ops, &fake, &rollback_status);
	assert(transaction_status == ENOSPC && rollback_status == 0);
	assert(strcmp(fake.events, "dAPDa") == 0);

	/* Even permissive legacy cleanup must not delete an on-link /0 route. */
	memset(&fake, 0, sizeof(fake));
	fake.old_gateway = "0";
	transaction_status = dhcp_lease_bound_apply(
		"192.0.2.10", "255.255.255.0", fake.old_gateway,
		"192.0.2.10", "255.255.255.0", "198.51.100.1",
		0, 0, 1, &dhcp_bound_fake_ops, &fake, &rollback_status);
	assert(transaction_status == 0 && rollback_status == 0);
	assert(strcmp(fake.events, "AP") == 0);
}


static void
test_dhcp_lease_ipv4_host_validation_rejects_network_and_broadcast(void)
{
	assert(dhcp_lease_ipv4_host_is_valid(
		"192.0.2.10", "255.255.255.0"));
	assert(!dhcp_lease_ipv4_host_is_valid(
		"192.0.2.0", "255.255.255.0"));
	assert(!dhcp_lease_ipv4_host_is_valid(
		"192.0.2.255", "255.255.255.0"));
	assert(!dhcp_lease_ipv4_host_is_valid(
		"255.255.255.255", "255.255.255.0"));

	/* A syntactically valid literal must still be usable unicast. */
	assert(!dhcp_lease_ipv4_host_is_valid(
		"0.1.2.3", "255.255.255.0"));
	assert(!dhcp_lease_ipv4_host_is_valid(
		"127.0.0.1", "255.255.255.0"));
	assert(!dhcp_lease_ipv4_host_is_valid(
		"224.0.0.1", "255.255.255.0"));
	assert(!dhcp_lease_ipv4_host_is_valid(
		"240.0.0.1", "255.255.255.0"));
	assert(dhcp_lease_ipv4_host_is_valid(
		"169.254.1.2", "255.255.255.0"));

	/* RFC 3021 reserves neither /31 endpoint as network/broadcast. */
	assert(dhcp_lease_ipv4_host_is_valid(
		"192.0.2.0", "255.255.255.254"));
	assert(dhcp_lease_ipv4_host_is_valid(
		"192.0.2.1", "255.255.255.254"));

	/* A /32 is a single host route; the limited broadcast is still invalid. */
	assert(dhcp_lease_ipv4_host_is_valid(
		"192.0.2.255", "255.255.255.255"));
	assert(!dhcp_lease_ipv4_host_is_valid(
		"255.255.255.255", "255.255.255.255"));
	assert(!dhcp_lease_ipv4_host_is_valid(
		"192.0.2.1", "255.0.255.0"));
	assert(!dhcp_lease_ipv4_host_is_valid(NULL, "255.255.255.0"));
	assert(!dhcp_lease_ipv4_host_is_valid(
		"192.0.2.1", NULL));
}

static void
test_dhcp_lease_status_errno_prefers_positive_status(void)
{
	assert(dhcp_lease_status_errno(-1, EHOSTUNREACH) == EHOSTUNREACH);
	assert(dhcp_lease_status_errno(ENOSPC, EIO) == ENOSPC);
	assert(dhcp_lease_status_errno(-1, 0) == EIO);
}


int
main(void)
{
	int has_gateway = 0;
	char first[INET_ADDRSTRLEN];
	char no_capacity[1] = { 'x' };
	unsigned int number = 0;
	struct dhcp_bound_fake fake;
	struct dhcp_viptv_deconfig_fake viptv_fake;
	int rollback_status, transaction_status;

	test_dhcp_lease_required_option_is_missing_or_changed();
	test_invalid_lan_router_option_is_not_treated_as_withdrawal();
	test_dhcp_gateway_options_require_unicast_next_hops();
	test_dhcp_route_destination_normalization();
	test_dhcp_classless_default_route_ownership();
	test_dhcp_bound_apply_reconciles_unchanged_default_gateway();
	test_dhcp_lease_bound_apply_preserves_primary_errno();
	test_dhcp_legacy_gateway_cleanup_preserves_compatibility();
	test_dhcp_bound_apply_cleans_legacy_gateway_alias();
	test_dhcp_lease_ipv4_host_validation_rejects_network_and_broadcast();
	test_dhcp_lease_status_errno_prefers_positive_status();
	assert(dhcp_lease_ipv4_is_valid("192.0.2.1"));
	assert(!dhcp_lease_ipv4_is_valid("0.0.0.0"));
	assert(!dhcp_lease_ipv4_list_is_valid("0.0.0.0 192.0.2.1", 255, 16, 1));
	assert(dhcp_lease_route_destination_is_valid("0.0.0.0", 0));
	assert(!dhcp_lease_route_destination_is_valid("192.0.2.1", 0));
	assert(!dhcp_lease_route_destination_is_valid("0.0.0.0", 24));
	assert(dhcp_lease_route_destination_is_valid("192.0.2.0", 24));
	assert(dhcp_lease_route_delete_is_ok(0));
	assert(dhcp_lease_route_delete_is_ok(ESRCH));
	assert(!dhcp_lease_route_delete_is_ok(EIO));
	assert(route_status_idempotent_add(EEXIST) == 0);
	assert(route_status_idempotent_add(EHOSTUNREACH) == EHOSTUNREACH);
	assert(dhcp_lease_deconfig_address_ready(0, 0));
	assert(dhcp_lease_deconfig_address_ready(ESRCH, 0));
	assert(!dhcp_lease_deconfig_address_ready(EIO, 0));
	assert(!dhcp_lease_deconfig_address_ready(0, EIO));
	assert(dhcp_lease_deconfig_status(0, 0, 0, 0) == 0);
	assert(dhcp_lease_deconfig_status(ESRCH, 0, 0, 0) == 0);
	assert(dhcp_lease_deconfig_status(EIO, 0, 0, 0) == EIO);
	assert(dhcp_lease_deconfig_status(0, EIO, 0, 0) == EIO);
	assert(dhcp_lease_deconfig_status(0, -1, 0, 0) == -1);
	assert(dhcp_lease_deconfig_status(0, 0, 0, ENOSPC) == ENOSPC);
	assert(dhcp_lease_deconfig_status(EIO, EIO, EACCES, ENOSPC) == EIO);
	assert(dhcp_lease_deconfig_status(0, 0, EHOSTUNREACH, 0) == EHOSTUNREACH);
	assert(dhcp_lease_deconfig_status(0, 0, EHOSTUNREACH, ENOSPC) == EHOSTUNREACH);
	assert(dhcp_lease_deconfig_status(0, 0, 0, ENOSPC) == ENOSPC);
	assert(dhcp_lease_static_resolver_uses_gateway(1, 0, 1));
	assert(!dhcp_lease_static_resolver_uses_gateway(1, 1, 1));
	assert(!dhcp_lease_static_resolver_uses_gateway(1, 2, 1));
	assert(dhcp_lease_static_resolver_uses_gateway(0, 0, 1));
	assert(dhcp_lease_static_resolver_uses_gateway(0, 1, 1));
	assert(!dhcp_lease_static_resolver_uses_gateway(0, 0, 0));
	assert(!dhcp_lease_static_resolver_uses_gateway(1, 0, 0));

	/* lan_dns_x is exposed as a binary Yes/No UI selector. Numeric
	 * corruption must not silently switch between static and DHCP DNS. */
	assert(dhcp_lease_binary_selector_is_valid(0));
	assert(dhcp_lease_binary_selector_is_valid(1));
	assert(!dhcp_lease_binary_selector_is_valid(-1));
	assert(!dhcp_lease_binary_selector_is_valid(2));
	assert(!dhcp_lease_binary_selector_is_valid(INT_MIN));
	assert(!dhcp_lease_binary_selector_is_valid(INT_MAX));
	assert(!dhcp_lease_route_destination_is_valid("192.0.2.0", 33));
	assert(!dhcp_lease_ipv4_is_valid("192.0.2.1;reboot"));
	assert(!dhcp_lease_ipv4_is_valid("192.0.2.1\n"));
	assert(!dhcp_lease_ipv4_is_valid("999.0.2.1"));
	assert(dhcp_lease_netmask_is_valid("255.255.255.0"));
	assert(dhcp_lease_netmask_is_valid("255.255.255.255"));
	assert(!dhcp_lease_netmask_is_valid("255.0.255.0"));
	assert(!dhcp_lease_netmask_is_valid("0.0.0.0"));

	assert(dnsmasq_valid_server_domain("example.com"));
	assert(dnsmasq_valid_server_domain("router.lan."));
	assert(!dnsmasq_valid_server_domain(""));
	assert(!dnsmasq_valid_server_domain("example.com\n127.0.0.1 injected"));
	assert(!dnsmasq_valid_server_domain("example.com/8.8.8.8"));
	assert(!dnsmasq_valid_server_domain("-bad.example"));
	assert(!dnsmasq_valid_server_domain("bad-.example"));

	assert(dhcp_lease_ipv4_list_is_valid("192.0.2.1 198.51.100.2", 255, 16, 0));
	assert(dhcp_lease_ipv4_list_is_valid("", 255, 16, 1));
	assert(dhcp_lease_ipv4_list_is_valid(NULL, 255, 16, 1));
	assert(!dhcp_lease_ipv4_list_is_valid("192.0.2.1 198.51.100.2;reboot", 255, 16, 1));
	assert(!dhcp_lease_ipv4_list_is_valid("192.0.2.1\r198.51.100.2", 255, 16, 1));
	assert(!dhcp_lease_ipv4_list_is_valid("192.0.2.1 999.1.1.1", 255, 16, 1));
	assert(!dhcp_lease_ipv4_list_is_valid("192.0.2.1", 3, 16, 1));
	assert(dhcp_lease_ipv4_list_first(" 192.0.2.1 198.51.100.2", first, sizeof(first)) == 1);
	assert(strcmp(first, "192.0.2.1") == 0);
	assert(dhcp_lease_ipv4_list_first("", first, sizeof(first)) == 0);
	assert(dhcp_lease_ipv4_list_first("192.0.2.1,198.51.100.2", first, sizeof(first)) == -1);

	assert(!dhcp_lease_router_is_changed("192.0.2.1",
		"192.0.2.1 198.51.100.2", first, sizeof(first)));
	assert(dhcp_lease_router_is_changed("192.0.2.1", NULL,
		first, sizeof(first)));
	assert(first[0] == '\0');
	assert(!dhcp_lease_router_is_changed("", NULL, first, sizeof(first)));
	assert(dhcp_lease_router_is_changed("192.0.2.1", "",
		first, sizeof(first)));
	assert(first[0] == '\0');
	assert(dhcp_lease_router_is_changed("192.0.2.1", "198.51.100.1",
		first, sizeof(first)));
	assert(strcmp(first, "198.51.100.1") == 0);
	assert(dhcp_lease_router_is_changed("192.0.2.1", "invalid",
		first, sizeof(first)));
	assert(first[0] == '\0');
	/* A malformed Router option is not a withdrawal when no gateway is stored. */
	assert(dhcp_lease_router_is_changed("", "invalid",
		first, sizeof(first)));
	assert(first[0] == '\0');

	/* Invalid output storage must not be dereferenced or written. */
	assert(dhcp_lease_router_is_changed("192.0.2.1", NULL,
		NULL, sizeof(first)));
	assert(dhcp_lease_router_is_changed("192.0.2.1", NULL,
		no_capacity, 0));
	assert(no_capacity[0] == 'x');

	/* Invalid Router options must be rejected before any live route changes. */
	assert(dhcp_lease_router_option_parse("192.0.2.1 198.51.100.1",
		first, sizeof(first), &has_gateway) == 0);
	assert(has_gateway == 1 && strcmp(first, "192.0.2.1") == 0);
	assert(dhcp_lease_router_option_parse(NULL, first, sizeof(first),
		&has_gateway) == 0);
	assert(has_gateway == 0 && first[0] == '\0');
	assert(dhcp_lease_router_option_parse(" \t ", first, sizeof(first),
		&has_gateway) == 0);
	assert(has_gateway == 0 && first[0] == '\0');
	assert(dhcp_lease_router_option_parse("192.0.2.1 999.1.1.1",
		first, sizeof(first), &has_gateway) == EINVAL);
	assert(has_gateway == 0 && first[0] == '\0');
	assert(dhcp_lease_router_option_parse("192.0.2.1;reboot",
		first, sizeof(first), &has_gateway) == EINVAL);
	assert(has_gateway == 0 && first[0] == '\0');
	assert(dhcp_lease_router_option_parse("192.0.2.1", first, 4,
		&has_gateway) == EINVAL);
	assert(has_gateway == 0 && first[0] == '\0');
	assert(dhcp_lease_router_option_parse("192.0.2.1", first,
		sizeof(first), NULL) == EINVAL);
	assert(dhcp_lease_router_option_parse("192.0.2.1", NULL,
		sizeof(first), &has_gateway) == EINVAL);

	/* An on-link classless default route must suppress Router option 3. */
	assert(dhcp_lease_gateway_option_select(
		"203.0.113.1", "0.0.0.0/0 0.0.0.0", NULL,
		first, sizeof(first)) == 0);
	assert(strcmp(first, "0.0.0.0") == 0);
	/* Standard RFC3442 option 121 overrides the legacy Router option 3. */
	assert(dhcp_lease_gateway_option_select(
		"203.0.113.1", "0.0.0.0/0 198.51.100.2",
		"0.0.0.0/0 198.51.100.3", first, sizeof(first)) == 0);
	assert(strcmp(first, "198.51.100.2") == 0);
	/* A present option 121 with no default route suppresses both fallbacks. */
	assert(dhcp_lease_gateway_option_select(
		"203.0.113.1", "192.0.2.0/24 198.51.100.2",
		"0.0.0.0/0 198.51.100.3", first, sizeof(first)) == 0);
	assert(first[0] == '\0');
	/* A present-but-empty option 121 is still authoritative. */
	assert(dhcp_lease_gateway_option_select(
		"203.0.113.1", "", "0.0.0.0/0 198.51.100.4",
		first, sizeof(first)) == 0);
	assert(first[0] == '\0');
	/* Option 249 is used only when standard option 121 is absent. */
	assert(dhcp_lease_gateway_option_select(
		"203.0.113.1", NULL, "0.0.0.0/0 198.51.100.5",
		first, sizeof(first)) == 0);
	assert(strcmp(first, "198.51.100.5") == 0);
	assert(dhcp_lease_gateway_option_select(
		"203.0.113.1", NULL, "192.0.2.0/24 198.51.100.6",
		first, sizeof(first)) == 0);
	assert(first[0] == '\0');
	/* Ignore malformed option 3 when the authoritative classless list exists. */
	assert(dhcp_lease_gateway_option_select(
		"invalid-router", "0.0.0.0/0 198.51.100.7", NULL,
		first, sizeof(first)) == 0);
	assert(strcmp(first, "198.51.100.7") == 0);
	/* Legacy clients still use Router option 3 when no classless list exists. */
	assert(dhcp_lease_gateway_option_select(
		"198.51.100.8 198.51.100.9", NULL, NULL,
		first, sizeof(first)) == 0);
	assert(strcmp(first, "198.51.100.8") == 0);
	assert(dhcp_lease_gateway_option_select(
		"192.0.2.1", "192.0.2.0/24 malformed", NULL,
		first, sizeof(first)) == EINVAL);
	assert(first[0] == '\0');

	/* RENEW compares the canonical route snapshot, not harmless trailing spaces. */
	assert(dhcp_lease_route_text_snapshot_matches(
		"192.0.2.0/24 198.51.100.1", "192.0.2.0/24 198.51.100.1"));
	assert(dhcp_lease_route_text_snapshot_matches(
		"192.0.2.0/24 198.51.100.1", "192.0.2.0/24 198.51.100.1 "));
	assert(dhcp_lease_route_text_snapshot_matches(
		"192.0.2.0/24 198.51.100.1 ", "192.0.2.0/24 198.51.100.1"));
	assert(dhcp_lease_route_text_snapshot_matches("", ""));
	assert(!dhcp_lease_route_text_snapshot_matches(
		"192.0.2.0/24 198.51.100.1", "192.0.2.0/24 198.51.100.2"));
	assert(!dhcp_lease_route_text_snapshot_matches(NULL, ""));
	assert(!dhcp_lease_route_text_snapshot_matches("", NULL));

	/* Route installation must not fall back to option 249 when 121 exists. */
	assert(strcmp(dhcp_lease_effective_ms_route_list(
		1, "0.0.0.0/0 198.51.100.10"), "") == 0);
	assert(strcmp(dhcp_lease_effective_ms_route_list(
		1, "malformed ignored option 249"), "") == 0);
	assert(strcmp(dhcp_lease_effective_ms_route_list(
		0, "0.0.0.0/0 198.51.100.11"),
		"0.0.0.0/0 198.51.100.11") == 0);
	assert(strcmp(dhcp_lease_effective_ms_route_list(0, NULL), "") == 0);

	/* Option 121 overrides option 33, including malformed legacy input. */
	assert(strcmp(dhcp_lease_effective_legacy_route_list(
		1, "192.0.2.0/198.51.100.20"), "") == 0);
	assert(strcmp(dhcp_lease_effective_legacy_route_list(
		1, "malformed ignored option 33"), "") == 0);
	/* With option 121 absent, a valid option 249 suppresses option 33. */
	{
		char option_249[] = "192.0.2.0/24 198.51.100.1";
		char *effective_249 = dhcp_lease_effective_ms_route_list(
			0, option_249);

		assert(effective_249 == option_249);
		assert(strcmp(dhcp_lease_effective_legacy_route_list(
			effective_249 != NULL,
			"malformed option 33 ignored by option 249"), "") == 0);
		/* RFC3442 remains authoritative when both classless options exist. */
		assert(strcmp(dhcp_lease_effective_ms_route_list(
			1, option_249), "") == 0);
	}
	assert(dhcp_lease_legacy_route_list_is_valid(
		dhcp_lease_effective_legacy_route_list(
			1, "malformed ignored option 33"), 128U, 1));
	assert(strcmp(dhcp_lease_effective_legacy_route_list(
		0, "192.0.2.0/198.51.100.21"),
		"192.0.2.0/198.51.100.21") == 0);
	assert(!dhcp_lease_legacy_route_list_is_valid(
		dhcp_lease_effective_legacy_route_list(
			0, "malformed option 33"), 128U, 1));
	assert(strcmp(dhcp_lease_effective_legacy_route_list(0, NULL), "") == 0);

	assert(dhcp_lease_decimal_is_valid("1500", 576, 1500, &number) && number == 1500);
	assert(dhcp_lease_decimal_is_valid("0", 0, INT_MAX, &number) && number == 0);
	assert(!dhcp_lease_decimal_is_valid("-1", 0, INT_MAX, &number));
	assert(!dhcp_lease_decimal_is_valid("1501", 576, 1500, &number));
	assert(!dhcp_lease_decimal_is_valid("12x", 0, INT_MAX, &number));
	assert(!dhcp_lease_decimal_is_valid("999999999999999999999", 0, INT_MAX, &number));
	test_dhcp_lease_mtu_option_withdrawal_restores_default();

	assert(dhcp_lease_route_text_is_safe(""));
	assert(dhcp_lease_route_text_is_safe("192.0.2.0/24 198.51.100.1 0.0.0.0/0 198.51.100.1"));
	assert(!dhcp_lease_route_text_is_safe("192.0.2.0/24;reboot"));
	assert(!dhcp_lease_route_text_is_safe("192.0.2.0/24\nCOMMIT"));
	assert(!dhcp_lease_route_text_is_safe("192.0.2.0/24 198.51.100.1 extra"));

	assert(dhcp_lease_legacy_route_list_is_valid("", 64, 1));
	assert(dhcp_lease_legacy_route_list_is_valid(
		"192.0.2.0/198.51.100.1 192.0.3.0/198.51.100.2", 64, 1));
	assert(dhcp_lease_legacy_route_list_is_valid(
		"192.0.2.0/198.51.100.1 ", 64, 1));
	assert(!dhcp_lease_legacy_route_list_is_valid(
		"0.0.0.0/198.51.100.1", 64, 1));
	assert(!dhcp_lease_legacy_route_list_is_valid(
		"192.0.2.0/198.51.100.1  192.0.3.0/198.51.100.2", 64, 1));
	assert(!dhcp_lease_legacy_route_list_is_valid(
		" 192.0.2.0/198.51.100.1", 64, 1));
	assert(!dhcp_lease_legacy_route_list_is_valid(
		"192.0.2.0/198.51.100.1\t192.0.3.0/198.51.100.2", 64, 1));
	assert(!dhcp_lease_legacy_route_list_is_valid(
		"192.0.2.0/198.51.100.1", 0, 1));
	assert(!dhcp_lease_legacy_route_list_is_valid(
		"192.0.2.0/198.51.100.1 malformed", 64, 1));
	assert(!dhcp_lease_legacy_route_list_is_valid(
		"192.0.2.0/999.1.1.1", 64, 1));
	assert(!dhcp_lease_legacy_route_list_is_valid(
		"192.0.2.0/198.51.100.1/extra", 64, 1));
	assert(!dhcp_lease_legacy_route_list_is_valid(
		"192.0.2.0/", 64, 1));

	assert(dhcp_lease_classless_route_list_is_valid("", 64, 1));
	assert(dhcp_lease_classless_route_list_is_valid(
		"192.0.2.0/24 198.51.100.1 0.0.0.0/0 198.51.100.2", 64, 1));
	assert(!dhcp_lease_classless_route_list_is_valid(
		"192.0.2.0/24 198.51.100.1 broken", 64, 1));
	assert(!dhcp_lease_classless_route_list_is_valid(
		"192.0.2.0/33 198.51.100.1", 64, 1));
	/* 32-bit unsigned prefix accumulation must not wrap invalid values back
	 * into /0 or /1 when a DHCP server supplies more than 32. */
	assert(!dhcp_lease_classless_route_list_is_valid(
		"0.0.0.0/4294967296 198.51.100.1", 64, 1));
	assert(!dhcp_lease_classless_route_list_is_valid(
		"1.0.0.0/4294967297 198.51.100.1", 64, 1));
	assert(!dhcp_lease_classless_route_list_is_valid(
		"192.0.2.0/24 999.1.1.1", 64, 1));
	assert(!dhcp_lease_classless_route_list_is_valid(
		"192.0.2.0/ 198.51.100.1", 64, 1));
	assert(!dhcp_lease_classless_route_list_is_valid(
		"192.0.2.0/24", 64, 1));
	assert(!dhcp_lease_classless_route_list_is_valid(
		"192.0.2.0/24  198.51.100.1", 64, 1));
	assert(!dhcp_lease_classless_route_list_is_valid(
		"192.0.2.0/24\t198.51.100.1", 64, 1));
	assert(!dhcp_lease_classless_route_list_is_valid(
		"192.0.2.0/24 198.51.100.1 192.0.3.0/24 198.51.100.2", 1, 1));


	assert(dhcp_lease_route_add_is_ok(0));
	assert(dhcp_lease_route_add_is_ok(EEXIST));
	assert(!dhcp_lease_route_add_is_ok(EIO));

	memset(&fake, 0, sizeof(fake));
	rollback_status = EIO;
	transaction_status = dhcp_lease_bound_apply(
		"192.0.2.10", "255.255.255.0", "192.0.2.1",
		"198.51.100.20", "255.255.255.128", "127.0.0.1",
		1, 1, 1, &dhcp_bound_fake_ops, &fake, &rollback_status);
	assert(transaction_status == EINVAL && rollback_status == 0);
	assert(fake.events[0] == '\0');

	memset(&fake, 0, sizeof(fake));
	transaction_status = dhcp_lease_bound_apply(
		"192.0.2.10", "255.255.255.0", "192.0.2.1",
		"198.51.100.20", "255.255.255.128", "198.51.100.1",
		1, 1, 1, &dhcp_bound_fake_ops, &fake, &rollback_status);
	assert(transaction_status == 0 && rollback_status == 0);
	assert(strcmp(fake.events, "dCSAP") == 0);

	memset(&fake, 0, sizeof(fake));
	fake.delete_old_status = EIO;
	transaction_status = dhcp_lease_bound_apply(
		"192.0.2.10", "255.255.255.0", "192.0.2.1",
		"198.51.100.20", "255.255.255.128", "198.51.100.1",
		1, 1, 1, &dhcp_bound_fake_ops, &fake, &rollback_status);
	assert(transaction_status == EIO && rollback_status == 0);
	assert(strcmp(fake.events, "d") == 0);

	memset(&fake, 0, sizeof(fake));
	fake.clear_status = EIO;
	transaction_status = dhcp_lease_bound_apply(
		"192.0.2.10", "255.255.255.0", "192.0.2.1",
		"198.51.100.20", "255.255.255.128", "198.51.100.1",
		1, 1, 1, &dhcp_bound_fake_ops, &fake, &rollback_status);
	assert(transaction_status == EIO && rollback_status == 0);
	assert(strcmp(fake.events, "dCsa") == 0);

	memset(&fake, 0, sizeof(fake));
	fake.set_new_status = EIO;
	transaction_status = dhcp_lease_bound_apply(
		"192.0.2.10", "255.255.255.0", "192.0.2.1",
		"198.51.100.20", "255.255.255.128", "198.51.100.1",
		1, 1, 1, &dhcp_bound_fake_ops, &fake, &rollback_status);
	assert(transaction_status == EIO && rollback_status == 0);
	assert(strcmp(fake.events, "dCSsa") == 0);

	memset(&fake, 0, sizeof(fake));
	fake.add_new_status = EIO;
	transaction_status = dhcp_lease_bound_apply(
		"192.0.2.10", "255.255.255.0", "192.0.2.1",
		"198.51.100.20", "255.255.255.128", "198.51.100.1",
		1, 1, 1, &dhcp_bound_fake_ops, &fake, &rollback_status);
	assert(transaction_status == EIO && rollback_status == 0);
	assert(strcmp(fake.events, "dCSAsa") == 0);

	memset(&fake, 0, sizeof(fake));
	fake.publish_status = ENOSPC;
	transaction_status = dhcp_lease_bound_apply(
		"192.0.2.10", "255.255.255.0", "192.0.2.1",
		"198.51.100.20", "255.255.255.128", "198.51.100.1",
		1, 1, 1, &dhcp_bound_fake_ops, &fake, &rollback_status);
	assert(transaction_status == ENOSPC && rollback_status == 0);
	assert(strcmp(fake.events, "dCSAPDsa") == 0);

	memset(&fake, 0, sizeof(fake));
	fake.add_new_status = EEXIST;
	fake.publish_status = ENOSPC;
	transaction_status = dhcp_lease_bound_apply(
		"192.0.2.10", "255.255.255.0", "192.0.2.1",
		"198.51.100.20", "255.255.255.128", "198.51.100.1",
		1, 1, 1, &dhcp_bound_fake_ops, &fake, &rollback_status);
	assert(transaction_status == ENOSPC && rollback_status == 0);
	assert(strcmp(fake.events, "dCSAPsa") == 0);

	memset(&fake, 0, sizeof(fake));
	fake.publish_status = ENOSPC;
	fake.delete_new_status = EIO;
	fake.set_old_status = EIO;
	fake.add_old_status = EIO;
	transaction_status = dhcp_lease_bound_apply(
		"192.0.2.10", "255.255.255.0", "192.0.2.1",
		"198.51.100.20", "255.255.255.128", "198.51.100.1",
		1, 1, 1, &dhcp_bound_fake_ops, &fake, &rollback_status);
	assert(transaction_status == ENOSPC && rollback_status == EIO);
	assert(strcmp(fake.events, "dCSAPDsa") == 0);

	memset(&fake, 0, sizeof(fake));
	fake.delete_old_status = ESRCH;
	transaction_status = dhcp_lease_bound_apply(
		"192.0.2.10", "255.255.255.0", "192.0.2.1",
		"192.0.2.10", "255.255.255.0", "198.51.100.1",
		0, 0, 1, &dhcp_bound_fake_ops, &fake, &rollback_status);
	assert(transaction_status == 0 && rollback_status == 0);
	assert(strcmp(fake.events, "dAP") == 0);

	/* test_dhcp_lease_bound_missing_old_gateway_does_not_resurrect */
	/* ESRCH means the old route was already absent; a later publication
	 * failure must not make rollback recreate that missing route. */
	memset(&fake, 0, sizeof(fake));
	fake.delete_old_status = ESRCH;
	fake.publish_status = ENOSPC;
	transaction_status = dhcp_lease_bound_apply(
		"192.0.2.10", "255.255.255.0", "192.0.2.1",
		"192.0.2.10", "255.255.255.0", "198.51.100.1",
		0, 0, 1, &dhcp_bound_fake_ops, &fake, &rollback_status);
	assert(transaction_status == ENOSPC && rollback_status == 0);
	assert(strcmp(fake.events, "dAPD") == 0);

	memset(&fake, 0, sizeof(fake));
	transaction_status = dhcp_lease_bound_apply(
		"192.0.2.10", "255.255.255.0", "192.0.2.1",
		"192.0.2.10", "255.255.255.0", "",
		0, 0, 1, &dhcp_bound_fake_ops, &fake, &rollback_status);
	assert(transaction_status == 0 && rollback_status == 0);
	assert(strcmp(fake.events, "dP") == 0);

	/* Classless 0.0.0.0/0 withdraws the old gateway route without
	 * trying to install 0.0.0.0 as a Router-option next hop. The LAN route
	 * owner installs the resulting direct default route separately. */
	memset(&fake, 0, sizeof(fake));
	transaction_status = dhcp_lease_bound_apply(
		"192.0.2.10", "255.255.255.0", "192.0.2.1",
		"192.0.2.10", "255.255.255.0", "0.0.0.0",
		0, 0, 1, &dhcp_bound_fake_ops, &fake, &rollback_status);
	assert(transaction_status == 0 && rollback_status == 0);
	assert(strcmp(fake.events, "dP") == 0);

	/* The bound helper adds the replacement unicast gateway. The old
	 * 0.0.0.0 direct default is withdrawn by the LAN route-owner manifest
	 * cleanup, not by the Router-option gateway helper. */
	memset(&fake, 0, sizeof(fake));
	transaction_status = dhcp_lease_bound_apply(
		"192.0.2.10", "255.255.255.0", "0.0.0.0",
		"192.0.2.10", "255.255.255.0", "192.0.2.1",
		0, 0, 1, &dhcp_bound_fake_ops, &fake, &rollback_status);
	assert(transaction_status == 0 && rollback_status == 0);
	assert(strcmp(fake.events, "aP") == 0);

	memset(&fake, 0, sizeof(fake));
	fake.add_old_status = EEXIST;
	transaction_status = dhcp_lease_bound_apply(
		"192.0.2.10", "255.255.255.0", "192.0.2.1",
		"192.0.2.10", "255.255.255.0", "192.0.2.1",
		0, 0, 1, &dhcp_bound_fake_ops, &fake, &rollback_status);
	assert(transaction_status == 0 && rollback_status == 0);
	assert(strcmp(fake.events, "aP") == 0);


	/* A withdrawn IPTV lease stays deconfigured when route cleanup fails.
	 * The route inventory remains available for BusyBox's callback retry. */
	memset(&viptv_fake, 0, sizeof(viptv_fake));
	transaction_status = dhcp_lease_viptv_deconfig_apply(
		&dhcp_viptv_deconfig_fake_ops, &viptv_fake);
	assert(transaction_status == 0);
	assert(strcmp(viptv_fake.events, "CRP") == 0);
	assert(viptv_fake.published == 1);

	memset(&viptv_fake, 0, sizeof(viptv_fake));
	viptv_fake.clear_status = EIO;
	transaction_status = dhcp_lease_viptv_deconfig_apply(
		&dhcp_viptv_deconfig_fake_ops, &viptv_fake);
	assert(transaction_status == EIO);
	assert(strcmp(viptv_fake.events, "CR") == 0);
	assert(viptv_fake.published == 0);

	memset(&viptv_fake, 0, sizeof(viptv_fake));
	viptv_fake.clear_status = EBUSY;
	viptv_fake.route_status = ENOSPC;
	transaction_status = dhcp_lease_viptv_deconfig_apply(
		&dhcp_viptv_deconfig_fake_ops, &viptv_fake);
	assert(transaction_status == ENOSPC);
	assert(strcmp(viptv_fake.events, "CR") == 0);
	assert(viptv_fake.published == 0);

	memset(&viptv_fake, 0, sizeof(viptv_fake));
	viptv_fake.route_status = EIO;
	transaction_status = dhcp_lease_viptv_deconfig_apply(
		&dhcp_viptv_deconfig_fake_ops, &viptv_fake);
	assert(transaction_status == EIO);
	assert(strcmp(viptv_fake.events, "CR") == 0);
	assert(viptv_fake.published == 0);
	/* DECONFIG_PENDING retry: clear is idempotent, then route cleanup can
	 * complete and only then is the old lease identity withdrawn. */
	viptv_fake.route_status = 0;
	transaction_status = dhcp_lease_viptv_deconfig_apply(
		&dhcp_viptv_deconfig_fake_ops, &viptv_fake);
	assert(transaction_status == 0);
	assert(strcmp(viptv_fake.events, "CRCRP") == 0);
	assert(viptv_fake.published == 1);

	/* A failed publication is propagated; the deconfig retry may complete it. */
	memset(&viptv_fake, 0, sizeof(viptv_fake));
	viptv_fake.publish_status = ENOSPC;
	transaction_status = dhcp_lease_viptv_deconfig_apply(
		&dhcp_viptv_deconfig_fake_ops, &viptv_fake);
	assert(transaction_status == ENOSPC);
	assert(strcmp(viptv_fake.events, "CRP") == 0);
	viptv_fake.publish_status = 0;
	transaction_status = dhcp_lease_viptv_deconfig_apply(
		&dhcp_viptv_deconfig_fake_ops, &viptv_fake);
	assert(transaction_status == 0);
	assert(strcmp(viptv_fake.events, "CRPCRP") == 0);
	assert(viptv_fake.published == 2);

	test_dhcp_viptv_deconfig_metadata_clear_rolls_back_as_one_tuple();
	test_lan_dhcp_nvram_publish_compensates_partial_updates();
	test_dhcp_lease_nvram_publish_rejects_stale_snapshot();
	test_dhcp_lease_nvram_restore_if_current_protects_newer_writer();
	test_dhcp_lease_nvram_publish_attempts_all_and_restores_all();
	test_dhcp_lease_6rd_snapshot_failure_restores_entire_tuple();
	test_dhcp_lease_nvram_reverse_snapshot_validates_complete_tuple();
	test_dhcp_viptv_deconfig_preserves_returned_raw_errno();
	test_dhcp_lease_text_fits_buffer();
	test_dhcp_lease_duration_defaults_and_rejects_invalid_callback_values();
	test_dhcp_lease_optional_value_select_preserves_valid_previous();
	test_lan_dhcp_optional_values_keep_last_valid_when_malformed();
	test_dhcp_lease_nvram_publish_restores_full_wan_bound_tuple();
	test_dhcp_lease_fast_renew_publishes_dltime_as_one_checked_value();
	test_dhcp_lease_resolver_refresh_retries_unchanged_lease();
	puts("DHCP lease input policy regression: OK");
	return 0;
}
