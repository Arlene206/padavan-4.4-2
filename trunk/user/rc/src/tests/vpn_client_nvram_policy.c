#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include <string.h>

#include "vpn_client_nvram_policy.h"

struct fake_nvram {
    unsigned int calls;
    int fail_at;
    int failure_status;
    int statuses[3];
    char names[3][32];
    char values[3][8];
};

static int
fake_set(void *opaque, const char *name, const char *value)
{
    struct fake_nvram *fake = (struct fake_nvram *)opaque;
    unsigned int call = fake->calls++;

    assert(call < 3);
    snprintf(fake->names[call], sizeof(fake->names[call]), "%s", name);
    snprintf(fake->values[call], sizeof(fake->values[call]), "%s", value);
    if (fake->statuses[call] != 0)
        return fake->statuses[call];
    return ((int)call == fake->fail_at) ? fake->failure_status : 0;
}

static void
reset_fake(struct fake_nvram *fake)
{
    memset(fake, 0, sizeof(*fake));
    fake->fail_at = -1;
    fake->failure_status = EACCES;
}

static void
test_integer_read_status_preserves_defaults_and_checks_bounds(void)
{
    int result = 77;

    assert(vpn_client_nvram_read_int_status(0, 0, NULL, 1, 0, 2,
                                            &result) == 0);
    assert(result == 1);
    result = 77;
    assert(vpn_client_nvram_read_int_status(1, 0, "", 0, 0, 2,
                                            &result) == 0);
    assert(result == 0);
    result = 77;
    assert(vpn_client_nvram_read_int_status(1, 0, " 2 \t", 0, 0, 2,
                                            &result) == 0);
    assert(result == 2);
    result = 77;
    assert(vpn_client_nvram_read_int_status(-1, EACCES, NULL, 0, 0, 2,
                                            &result) == EACCES);
    assert(result == 77);
    assert(vpn_client_nvram_read_int_status(-1, 0, NULL, 0, 0, 2,
                                            &result) == EIO);
    assert(vpn_client_nvram_read_int_status(2, 0, "1", 0, 0, 2,
                                            &result) == EIO);
    assert(vpn_client_nvram_read_int_status(1, 0, NULL, 0, 0, 2,
                                            &result) == EIO);
    assert(vpn_client_nvram_read_int_status(1, 0, "3", 0, 0, 2,
                                            &result) == EINVAL);
    assert(vpn_client_nvram_read_int_status(1, 0, "-1", 0, 0, 2,
                                            &result) == EINVAL);
    assert(vpn_client_nvram_read_int_status(1, 0, "+1", 0, 0, 2,
                                            &result) == EINVAL);
    assert(vpn_client_nvram_read_int_status(1, 0, "1x", 0, 0, 2,
                                            &result) == EINVAL);
    assert(vpn_client_nvram_read_int_status(
               1, 0, "999999999999999999999999", 0, 0, 2,
               &result) == ERANGE);
    assert(vpn_client_nvram_read_int_status(0, 0, NULL, 3, 0, 2,
                                            &result) == EINVAL);
    assert(vpn_client_nvram_read_int_status(0, 0, NULL, 0, 3, 2,
                                            &result) == EINVAL);
    assert(vpn_client_nvram_read_int_status(1, 0, "1", 0, 0, 2,
                                            NULL) == EINVAL);
}

static void
test_dns_restore_retries_resolver_rebuild_after_marker_clear(void)
{
	/* Missing/empty marker still needs idempotent resolver reconciliation. */
	assert(vpn_client_dns_restore_refresh_required(0, 0) == 1);
	/* A present marker must be cleared before rebuilding would be safe. */
	assert(vpn_client_dns_restore_refresh_required(0, EACCES) == 0);
	/* An unreadable marker cannot safely select a resolver snapshot. */
	assert(vpn_client_dns_restore_refresh_required(EIO, 0) == 0);
	assert(vpn_client_dns_restore_refresh_required(-1, 0) == 0);
}


static void
test_dns_policy_read_status_accepts_all_ui_modes(void)
{
    int result = 77;

    assert(vpn_client_nvram_read_dns_policy_status(0, 0, NULL, &result) == 0);
    assert(result == VPN_CLIENT_DNS_POLICY_DISABLED);
    result = 77;
    assert(vpn_client_nvram_read_dns_policy_status(1, 0, "0", &result) == 0);
    assert(result == VPN_CLIENT_DNS_POLICY_DISABLED);
    result = 77;
    assert(vpn_client_nvram_read_dns_policy_status(1, 0, "1", &result) == 0);
    assert(result == VPN_CLIENT_DNS_POLICY_ADD_TO_CURRENT);
    result = 77;
    assert(vpn_client_nvram_read_dns_policy_status(1, 0, "2", &result) == 0);
    assert(result == VPN_CLIENT_DNS_POLICY_REPLACE_CURRENT);

    result = 77;
    assert(vpn_client_nvram_read_dns_policy_status(-1, EACCES, "2", &result) == EACCES);
    assert(result == 77);
    assert(vpn_client_nvram_read_dns_policy_status(-1, 0, "2", &result) == EIO);
    assert(vpn_client_nvram_read_dns_policy_status(2, 0, "2", &result) == EIO);
    assert(vpn_client_nvram_read_dns_policy_status(1, 0, NULL, &result) == EIO);
    assert(vpn_client_nvram_read_dns_policy_status(1, 0, "3", &result) == EINVAL);
    assert(result == 77);
    assert(vpn_client_nvram_read_dns_policy_status(1, 0, "-1", &result) == EINVAL);
    assert(vpn_client_nvram_read_dns_policy_status(1, 0, "2x", &result) == EINVAL);
}

static void
test_match_status_preserves_exact_match_and_missing_defaults(void)
{
    int matches = 77;

    assert(vpn_client_nvram_match_status(1, 0, "1", "1", 0, &matches) == 0);
    assert(matches == 1);
    assert(vpn_client_nvram_match_status(1, 0, "01", "1", 0, &matches) == 0);
    assert(matches == 0);
    assert(vpn_client_nvram_match_status(1, 0, "", "1", 0, &matches) == 0);
    assert(matches == 0);
    assert(vpn_client_nvram_match_status(0, 0, NULL, "1", 0, &matches) == 0);
    assert(matches == 0);
    assert(vpn_client_nvram_match_status(0, 0, NULL, "1", 1, &matches) == 0);
    assert(matches == 1);

    matches = 77;
    assert(vpn_client_nvram_match_status(-1, EACCES, NULL, "1", 0,
                                         &matches) == EACCES);
    assert(matches == 77);
    assert(vpn_client_nvram_match_status(-1, 0, NULL, "1", 0,
                                         &matches) == EIO);
    assert(matches == 77);
    assert(vpn_client_nvram_match_status(2, 0, "1", "1", 0,
                                         &matches) == EIO);
    assert(matches == 77);
    assert(vpn_client_nvram_match_status(1, 0, NULL, "1", 0,
                                         &matches) == EIO);
    assert(matches == 77);
    assert(vpn_client_nvram_match_status(0, 0, NULL, NULL, 0,
                                         &matches) == EINVAL);
    assert(vpn_client_nvram_match_status(0, 0, NULL, "1", 0, NULL) ==
           EINVAL);
    assert(vpn_client_nvram_match_status(0, 0, NULL, "1", 2,
                                         &matches) == EINVAL);
    assert(matches == 77);
}

static void
test_boolean_read_status_preserves_legacy_defaults_and_rejects_invalid_values(void)
{
    int result;

    result = 77;
    assert(vpn_client_nvram_read_bool_status(0, 0, NULL, 0, &result) == 0);
    assert(result == 0);
    result = 77;
    assert(vpn_client_nvram_read_bool_status(0, 0, NULL, 1, &result) == 0);
    assert(result == 1);

    result = 77;
    assert(vpn_client_nvram_read_bool_status(1, 0, "0", 0, &result) == 0);
    assert(result == 0);
    result = 77;
    assert(vpn_client_nvram_read_bool_status(1, 0, " 01 \t", 0, &result) == 0);
    assert(result == 1);
    result = 77;
    assert(vpn_client_nvram_read_bool_status(1, 0, "", 0, &result) == 0);
    assert(result == 0);
    result = 77;
    assert(vpn_client_nvram_read_bool_status(1, 0, "   ", 0, &result) == 0);
    assert(result == 0);

    result = 77;
    assert(vpn_client_nvram_read_bool_status(-1, EACCES, "1", 0, &result) == EACCES);
    assert(result == 77);
    assert(vpn_client_nvram_read_bool_status(-1, 0, "1", 0, &result) == EIO);
    assert(vpn_client_nvram_read_bool_status(1, 0, NULL, 0, &result) == EIO);
    assert(vpn_client_nvram_read_bool_status(2, 0, "1", 0, &result) == EIO);
    assert(vpn_client_nvram_read_bool_status(1, 0, "-1", 0, &result) == EINVAL);
    assert(vpn_client_nvram_read_bool_status(1, 0, "2", 0, &result) == EINVAL);
    assert(vpn_client_nvram_read_bool_status(1, 0, "1x", 0, &result) == EINVAL);
    assert(vpn_client_nvram_read_bool_status(1, 0, "+1", 0, &result) == EINVAL);
    assert(vpn_client_nvram_read_bool_status(1, 0, "1", 2, &result) == EINVAL);
    assert(vpn_client_nvram_read_bool_status(1, 0, "1", 0, NULL) == EINVAL);
    assert(result == 77);
}

static void
test_cache_backed_text_is_copied_without_truncation(void)
{
    char destination[16];
    char short_destination[8];

    assert(vpn_client_nvram_copy_text("peer.example", short_destination,
                                      sizeof(short_destination)) == ENAMETOOLONG);
    assert(short_destination[0] == '\0');
    assert(vpn_client_nvram_copy_text("peer.example", destination,
                                      sizeof(destination)) == 0);
    assert(strcmp(destination, "peer.example") == 0);
    assert(vpn_client_nvram_copy_text("peer", destination,
                                      sizeof(destination)) == 0);
    assert(strcmp(destination, "peer") == 0);
    assert(vpn_client_nvram_copy_text(NULL, destination,
                                      sizeof(destination)) == 0);
    assert(destination[0] == '\0');
    assert(vpn_client_nvram_copy_text("peer", NULL, sizeof(destination)) ==
           EINVAL);
    assert(vpn_client_nvram_copy_text("peer", destination, 0) == EINVAL);

    assert(vpn_client_nvram_copy_status(1, 0, "peer.example",
                                        destination, sizeof(destination)) == 0);
    assert(strcmp(destination, "peer.example") == 0);
    assert(vpn_client_nvram_copy_status(0, 0, NULL,
                                        destination, sizeof(destination)) == 0);
    assert(destination[0] == '\0');
    strcpy(destination, "stale");
    assert(vpn_client_nvram_copy_status(-1, EACCES, NULL,
                                        destination, sizeof(destination)) == EACCES);
    assert(destination[0] == '\0');
    assert(vpn_client_nvram_copy_status(1, 0, NULL,
                                        destination, sizeof(destination)) == EIO);
    assert(destination[0] == '\0');
    assert(vpn_client_nvram_copy_status(1, 0, "this-peer-identifier-is-longer-than-the-buffer",
                                        destination, sizeof(destination)) == ENAMETOOLONG);
    assert(destination[0] == '\0');

    {
        int mtu = -1;
        assert(vpn_client_nvram_read_clamped_int_status(
            0, 0, NULL, 1450, 1000, 1460, &mtu) == 0);
        assert(mtu == 1450);
        assert(vpn_client_nvram_read_clamped_int_status(
            1, 0, "999", 1450, 1000, 1460, &mtu) == 0);
        assert(mtu == 1000);
        assert(vpn_client_nvram_read_clamped_int_status(
            1, 0, "1500", 1450, 1000, 1460, &mtu) == 0);
        assert(mtu == 1460);
        assert(vpn_client_nvram_read_clamped_int_status(
            1, 0, "  +1200  ", 1450, 1000, 1460, &mtu) == 0);
        assert(mtu == 1200);
        assert(vpn_client_nvram_read_clamped_int_status(
            -1, EACCES, NULL, 1450, 1000, 1460, &mtu) == EACCES);
        assert(vpn_client_nvram_read_clamped_int_status(
            1, 0, "1450junk", 1450, 1000, 1460, &mtu) == EINVAL);
        assert(vpn_client_nvram_read_clamped_int_status(
            1, 0, "999999999999999999999999", 1450, 1000, 1460, &mtu) == ERANGE);
    }
}

static void
test_independent_runtime_writes_attempt_all_and_keep_first_error(void)
{
    struct fake_nvram fake;
    const struct vpn_client_nvram_value values[] = {
        { "vpnc_state_t", "1" },
        { "vpnc_dom_t", "example.test" },
        { "vpnc_dns_t", "1.1.1.1" }
    };

    reset_fake(&fake);
    fake.statuses[0] = EACCES;
    fake.statuses[1] = ENOSPC;
    assert(vpn_client_nvram_set_all_values(values, 3, fake_set, &fake) ==
           EACCES);
    assert(fake.calls == 3);
    assert(strcmp(fake.names[0], "vpnc_state_t") == 0);
    assert(strcmp(fake.names[1], "vpnc_dom_t") == 0);
    assert(strcmp(fake.names[2], "vpnc_dns_t") == 0);
}

static void
test_write_status_preserves_errno(void)
{
    assert(vpn_client_nvram_write_status(0, 0) == 0);
    assert(vpn_client_nvram_write_status(-1, ENOSPC) == ENOSPC);
    assert(vpn_client_nvram_write_status(-1, 0) == EIO);
    assert(vpn_client_nvram_write_status(1, EBUSY) == EBUSY);
}

static void
test_read_status_distinguishes_absence_from_failure(void)
{
    assert(vpn_client_nvram_read_status(0, 0, 0) == 0);
    assert(vpn_client_nvram_read_status(1, 0, 1) == 0);
    assert(vpn_client_nvram_read_status(-1, EACCES, 0) == EACCES);
    assert(vpn_client_nvram_read_status(-1, 0, 0) == EIO);
    assert(vpn_client_nvram_read_status(1, 0, 0) == EIO);
    assert(vpn_client_nvram_read_status(0, 0, 1) == EIO);
    assert(vpn_client_nvram_read_status(2, 0, 1) == EIO);
}

static void
test_runtime_clear_publishes_dns_domain_and_state_in_order(void)
{
    struct fake_nvram fake;

    reset_fake(&fake);
    assert(vpn_client_nvram_clear_runtime_state(fake_set, &fake) == 0);
    assert(fake.calls == 3);
    assert(strcmp(fake.names[0], "vpnc_dns_t") == 0);
    assert(strcmp(fake.values[0], "") == 0);
    assert(strcmp(fake.names[1], "vpnc_dom_t") == 0);
    assert(strcmp(fake.values[1], "") == 0);
    assert(strcmp(fake.names[2], "vpnc_state_t") == 0);
    assert(strcmp(fake.values[2], "0") == 0);
}

static void
test_domain_snapshot_clear_publishes_empty_value_and_reports_failure(void)
{
    struct fake_nvram fake;

    reset_fake(&fake);
    assert(vpn_client_nvram_clear_domain_snapshot(fake_set, &fake) == 0);
    assert(fake.calls == 1);
    assert(strcmp(fake.names[0], "vpnc_dom_t") == 0);
    assert(strcmp(fake.values[0], "") == 0);

    reset_fake(&fake);
    fake.fail_at = 0;
    fake.failure_status = ENOSPC;
    assert(vpn_client_nvram_clear_domain_snapshot(fake_set, &fake) ==
           ENOSPC);
    assert(fake.calls == 1);
}

static void
test_runtime_clear_stops_at_first_failed_write(void)
{
    struct fake_nvram fake;
    int fail_at;

    for (fail_at = 0; fail_at < 3; ++fail_at) {
        reset_fake(&fake);
        fake.fail_at = fail_at;
        assert(vpn_client_nvram_clear_runtime_state(fake_set, &fake) ==
               EACCES);
        assert(fake.calls == (unsigned int)(fail_at + 1));
    }
}

static void
test_invalid_sequence_does_not_write(void)
{
    struct fake_nvram fake;

    reset_fake(&fake);
    assert(vpn_client_nvram_clear_runtime_state(NULL, &fake) == EINVAL);
    assert(fake.calls == 0);
    assert(vpn_client_nvram_set_required_values(NULL, 1, fake_set,
                                                &fake) == EINVAL);
    assert(fake.calls == 0);
}


#define SNAPSHOT_FIELD_COUNT 3

struct snapshot_fake {
    char backing[SNAPSHOT_FIELD_COUNT][32];
    char captured[SNAPSHOT_FIELD_COUNT][32];
    char cache[32];
    const char *names[SNAPSHOT_FIELD_COUNT];
    int present[SNAPSHOT_FIELD_COUNT];
    int begin_error;
    int read_error_index;
    int read_error;
    int end_error;
    int mutate_after_first_read;
    int begin_calls;
    int end_calls;
    int get_calls;
    int locked;
};

static void
reset_snapshot_fake(struct snapshot_fake *fake)
{
    memset(fake, 0, sizeof(*fake));
    fake->names[0] = "vpnc_dgw";
    fake->names[1] = "vpnc_rnet";
    fake->names[2] = "lan_ipaddr";
    strcpy(fake->backing[0], "1");
    strcpy(fake->backing[1], "10.20.0.0");
    strcpy(fake->backing[2], "192.168.1.1");
    fake->present[0] = 1;
    fake->present[1] = 1;
    fake->present[2] = 1;
    fake->read_error_index = -1;
    fake->read_error = EACCES;
}

static int
snapshot_begin(void *context)
{
    struct snapshot_fake *fake = (struct snapshot_fake *)context;
    unsigned int i;

    ++fake->begin_calls;
    if (fake->begin_error != 0) {
        errno = fake->begin_error;
        return -1;
    }
    for (i = 0; i < SNAPSHOT_FIELD_COUNT; ++i)
        snprintf(fake->captured[i], sizeof(fake->captured[i]), "%s",
                 fake->backing[i]);
    fake->locked = 1;
    return 0;
}

static int
snapshot_get(void *context, const char *name, char **value)
{
    struct snapshot_fake *fake = (struct snapshot_fake *)context;
    int i;

    assert(fake->locked);
    assert(value != NULL);
    ++fake->get_calls;
    for (i = 0; i < SNAPSHOT_FIELD_COUNT; ++i)
        if (strcmp(name, fake->names[i]) == 0)
            break;
    assert(i < SNAPSHOT_FIELD_COUNT);

    if (i == fake->read_error_index) {
        *value = NULL;
        errno = fake->read_error;
        return -1;
    }
    if (!fake->present[i]) {
        *value = NULL;
        return 0;
    }

    snprintf(fake->cache, sizeof(fake->cache), "%s", fake->captured[i]);
    *value = fake->cache;

    /* Simulate a writer changing every backing value during this read set. */
    if (fake->mutate_after_first_read && fake->get_calls == 1) {
        strcpy(fake->backing[0], "0");
        strcpy(fake->backing[1], "198.51.100.0");
        strcpy(fake->backing[2], "10.0.0.1");
    }
    return 1;
}

static int
snapshot_end(void *context)
{
    struct snapshot_fake *fake = (struct snapshot_fake *)context;

    ++fake->end_calls;
    fake->locked = 0;
    if (fake->end_error != 0) {
        errno = fake->end_error;
        return -1;
    }
    return 0;
}

static void
test_snapshot_copies_one_locked_generation_before_cache_reuse(void)
{
    struct snapshot_fake fake;
    struct vpn_client_nvram_snapshot_field fields[SNAPSHOT_FIELD_COUNT];
    char default_gateway[8], remote_network[16], lan_address[16];

    reset_snapshot_fake(&fake);
    fake.mutate_after_first_read = 1;
    fields[0].name = "vpnc_dgw";
    fields[0].destination = default_gateway;
    fields[0].destination_size = sizeof(default_gateway);
    fields[1].name = "vpnc_rnet";
    fields[1].destination = remote_network;
    fields[1].destination_size = sizeof(remote_network);
    fields[2].name = "lan_ipaddr";
    fields[2].destination = lan_address;
    fields[2].destination_size = sizeof(lan_address);

    assert(vpn_client_nvram_copy_snapshot(
        fields, SNAPSHOT_FIELD_COUNT, snapshot_begin,
        snapshot_get, snapshot_end, &fake) == 0);
    assert(fake.begin_calls == 1 && fake.get_calls == SNAPSHOT_FIELD_COUNT);
    assert(fake.end_calls == 1 && !fake.locked);
    assert(strcmp(default_gateway, "1") == 0);
    assert(strcmp(remote_network, "10.20.0.0") == 0);
    assert(strcmp(lan_address, "192.168.1.1") == 0);
    assert(strcmp(fake.backing[0], "0") == 0);
    assert(strcmp(fake.backing[1], "198.51.100.0") == 0);
    assert(strcmp(fake.backing[2], "10.0.0.1") == 0);
}

static void
test_snapshot_missing_keys_keep_empty_default(void)
{
    struct snapshot_fake fake;
    struct vpn_client_nvram_snapshot_field fields[SNAPSHOT_FIELD_COUNT];
    char first[8], second[16], third[16];

    reset_snapshot_fake(&fake);
    fake.present[1] = 0;
    fields[0].name = "vpnc_dgw";
    fields[0].destination = first;
    fields[0].destination_size = sizeof(first);
    fields[1].name = "vpnc_rnet";
    fields[1].destination = second;
    fields[1].destination_size = sizeof(second);
    fields[2].name = "lan_ipaddr";
    fields[2].destination = third;
    fields[2].destination_size = sizeof(third);

    assert(vpn_client_nvram_copy_snapshot(
        fields, SNAPSHOT_FIELD_COUNT, snapshot_begin,
        snapshot_get, snapshot_end, &fake) == 0);
    assert(strcmp(first, "1") == 0);
    assert(second[0] == '\0');
    assert(strcmp(third, "192.168.1.1") == 0);
    assert(fake.end_calls == 1);
}

static void
test_snapshot_read_failure_closes_and_invalidates_complete_tuple(void)
{
    struct snapshot_fake fake;
    struct vpn_client_nvram_snapshot_field fields[SNAPSHOT_FIELD_COUNT];
    char first[8] = "stale", second[16] = "stale", third[16] = "stale";

    reset_snapshot_fake(&fake);
    fake.read_error_index = 1;
    fields[0].name = "vpnc_dgw";
    fields[0].destination = first;
    fields[0].destination_size = sizeof(first);
    fields[1].name = "vpnc_rnet";
    fields[1].destination = second;
    fields[1].destination_size = sizeof(second);
    fields[2].name = "lan_ipaddr";
    fields[2].destination = third;
    fields[2].destination_size = sizeof(third);

    assert(vpn_client_nvram_copy_snapshot(
        fields, SNAPSHOT_FIELD_COUNT, snapshot_begin,
        snapshot_get, snapshot_end, &fake) == EACCES);
    assert(fake.begin_calls == 1 && fake.get_calls == 2);
    assert(fake.end_calls == 1 && !fake.locked);
    assert(first[0] == '\0' && second[0] == '\0' && third[0] == '\0');
}

static void
test_snapshot_begin_and_close_failures_are_reported_and_invalidated(void)
{
    struct snapshot_fake fake;
    struct vpn_client_nvram_snapshot_field fields[SNAPSHOT_FIELD_COUNT];
    char first[8] = "stale", second[16] = "stale", third[16] = "stale";

    reset_snapshot_fake(&fake);
    fake.begin_error = EBUSY;
    fields[0].name = "vpnc_dgw";
    fields[0].destination = first;
    fields[0].destination_size = sizeof(first);
    fields[1].name = "vpnc_rnet";
    fields[1].destination = second;
    fields[1].destination_size = sizeof(second);
    fields[2].name = "lan_ipaddr";
    fields[2].destination = third;
    fields[2].destination_size = sizeof(third);
    assert(vpn_client_nvram_copy_snapshot(
        fields, SNAPSHOT_FIELD_COUNT, snapshot_begin,
        snapshot_get, snapshot_end, &fake) == EBUSY);
    assert(fake.begin_calls == 1 && fake.get_calls == 0 && fake.end_calls == 0);
    assert(first[0] == '\0' && second[0] == '\0' && third[0] == '\0');

    reset_snapshot_fake(&fake);
    fake.end_error = ENOSPC;
    assert(vpn_client_nvram_copy_snapshot(
        fields, SNAPSHOT_FIELD_COUNT, snapshot_begin,
        snapshot_get, snapshot_end, &fake) == ENOSPC);
    assert(fake.begin_calls == 1 && fake.get_calls == SNAPSHOT_FIELD_COUNT);
    assert(fake.end_calls == 1 && !fake.locked);
    assert(first[0] == '\0' && second[0] == '\0' && third[0] == '\0');
}

static void
test_snapshot_rejects_invalid_fields_before_locking(void)
{
    struct snapshot_fake fake;
    struct vpn_client_nvram_snapshot_field fields[SNAPSHOT_FIELD_COUNT];
    char first[8], third[16];

    reset_snapshot_fake(&fake);
    fields[0].name = "vpnc_dgw";
    fields[0].destination = first;
    fields[0].destination_size = sizeof(first);
    fields[1].name = "vpnc_rnet";
    fields[1].destination = NULL;
    fields[1].destination_size = 16;
    fields[2].name = "lan_ipaddr";
    fields[2].destination = third;
    fields[2].destination_size = sizeof(third);
    assert(vpn_client_nvram_copy_snapshot(
        fields, SNAPSHOT_FIELD_COUNT, snapshot_begin,
        snapshot_get, snapshot_end, &fake) == EINVAL);
    assert(fake.begin_calls == 0 && fake.get_calls == 0 && fake.end_calls == 0);
}

int
main(void)
{
    test_cache_backed_text_is_copied_without_truncation();
    test_integer_read_status_preserves_defaults_and_checks_bounds();
    test_dns_restore_retries_resolver_rebuild_after_marker_clear();
    test_dns_policy_read_status_accepts_all_ui_modes();
    test_independent_runtime_writes_attempt_all_and_keep_first_error();
    test_write_status_preserves_errno();
    test_read_status_distinguishes_absence_from_failure();
    test_match_status_preserves_exact_match_and_missing_defaults();
    test_boolean_read_status_preserves_legacy_defaults_and_rejects_invalid_values();
    test_runtime_clear_publishes_dns_domain_and_state_in_order();
    test_domain_snapshot_clear_publishes_empty_value_and_reports_failure();
    test_snapshot_copies_one_locked_generation_before_cache_reuse();
    test_snapshot_missing_keys_keep_empty_default();
    test_snapshot_read_failure_closes_and_invalidates_complete_tuple();
    test_snapshot_begin_and_close_failures_are_reported_and_invalidated();
    test_snapshot_rejects_invalid_fields_before_locking();
    test_runtime_clear_stops_at_first_failed_write();
    test_invalid_sequence_does_not_write();
    puts("VPN client runtime NVRAM fail-closed policy regression: PASS");
    return 0;
}
