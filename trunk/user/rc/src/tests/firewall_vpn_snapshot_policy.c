#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include <string.h>

#include "firewall_vpn_snapshot_policy.h"

#define MAX_SETTINGS 32
#define MAX_READS 32

struct setting {
    const char *name;
    const char *value;
};

struct fake_nvram {
    struct setting values[2][MAX_SETTINGS];
    int count[2];
    int generation;
    int active_generation;
    int active;
    int begin_calls;
    int end_calls;
    int read_calls;
    int fail_read_at;
    int begin_errno;
    int end_errno;
    int read_errno;
    char names[MAX_READS][32];
};

static void
fake_set(struct fake_nvram *fake, int generation,
         const char *name, const char *value)
{
    int index = fake->count[generation]++;

    assert(index < MAX_SETTINGS);
    fake->values[generation][index].name = name;
    fake->values[generation][index].value = value;
}

static int
fake_begin(void *opaque)
{
    struct fake_nvram *fake = (struct fake_nvram *)opaque;

    ++fake->begin_calls;
    if (fake->begin_errno) {
        errno = fake->begin_errno;
        return -1;
    }
    assert(!fake->active);
    fake->active = 1;
    fake->active_generation = fake->generation;
    return 0;
}

static int
fake_get(void *opaque, const char *name, char **value)
{
    struct fake_nvram *fake = (struct fake_nvram *)opaque;
    int index = fake->read_calls++;
    int i;

    assert(fake->active);
    assert(index < MAX_READS);
    snprintf(fake->names[index], sizeof(fake->names[index]), "%s", name);
    if (index == fake->fail_read_at) {
        *value = NULL;
        errno = fake->read_errno ? fake->read_errno : EIO;
        return -1;
    }
    for (i = 0; i < fake->count[fake->active_generation]; ++i) {
        if (strcmp(fake->values[fake->active_generation][i].name, name) == 0) {
            *value = (char *)fake->values[fake->active_generation][i].value;
            if (index == 0)
                fake->generation = 1;
            return *value ? 1 : 0;
        }
    }
    if (index == 0)
        fake->generation = 1;
    *value = NULL;
    return 0;
}

static int
fake_end(void *opaque)
{
    struct fake_nvram *fake = (struct fake_nvram *)opaque;

    ++fake->end_calls;
    assert(fake->active);
    fake->active = 0;
    if (fake->end_errno) {
        errno = fake->end_errno;
        return -1;
    }
    return 0;
}

static void
fake_init(struct fake_nvram *fake)
{
    memset(fake, 0, sizeof(*fake));
    fake->fail_read_at = -1;
    fake_set(fake, 0, "vpns_enable", "1");
    fake_set(fake, 0, "vpns_type", "2");
    fake_set(fake, 0, "vpns_actl", "2");
    fake_set(fake, 0, "vpnc_enable", "1");
    fake_set(fake, 0, "vpnc_type", "2");
    fake_set(fake, 0, "vpnc_sfw", "3");
    fake_set(fake, 0, "vpns_ov_mode", "1");
    fake_set(fake, 0, "vpns_ov_prot", "1");
    fake_set(fake, 0, "vpns_ov_port", "443");
    fake_set(fake, 0, "vpnc_ov_mode", "1");
    fake_set(fake, 0, "vpnc_ov_cnat", "1");
    fake_set(fake, 0, "vpnc_ov_prot", "0");
    fake_set(fake, 0, "vpnc_ov_port", "1194");
    fake_set(fake, 0, "vpns_vuse", "1");
    fake_set(fake, 0, "vpns_vnet", "10.8.0.1");

    /* A competing NVRAM generation disables the server and changes all modes. */
    fake_set(fake, 1, "vpns_enable", "0");
    fake_set(fake, 1, "vpns_type", "0");
    fake_set(fake, 1, "vpns_actl", "0");
    fake_set(fake, 1, "vpnc_enable", "0");
    fake_set(fake, 1, "vpnc_type", "0");
    fake_set(fake, 1, "vpnc_sfw", "0");
    fake_set(fake, 1, "vpns_ov_mode", "0");
    fake_set(fake, 1, "vpns_ov_prot", "0");
    fake_set(fake, 1, "vpns_ov_port", "1194");
    fake_set(fake, 1, "vpnc_ov_mode", "0");
    fake_set(fake, 1, "vpnc_ov_cnat", "0");
    fake_set(fake, 1, "vpnc_ov_prot", "0");
    fake_set(fake, 1, "vpnc_ov_port", "1194");
    fake_set(fake, 1, "vpns_vuse", "0");
    fake_set(fake, 1, "vpns_vnet", "10.9.0.1");
}

static int
read_snapshot(struct fake_nvram *fake, int nat_enabled,
              struct firewall_vpn_snapshot *snapshot)
{
    return firewall_vpn_snapshot_read(
        fake_begin, fake_get, fake_end, fake, nat_enabled, snapshot);
}

static void
test_nat_and_filter_share_one_vpn_generation(void)
{
    struct fake_nvram fake;
    struct firewall_vpn_snapshot snapshot;

    fake_init(&fake);
    assert(read_snapshot(&fake, 1, &snapshot) == 0);
    assert(fake.begin_calls == 1 && fake.end_calls == 1);
    assert(fake.read_calls == 15 && !fake.active);
    assert(fake.generation == 1);
    assert(snapshot.vpns_enable == 1 && snapshot.vpns_enabled_flag == 1);
    assert(snapshot.vpns_type == 2);
    assert(snapshot.vpns_actl == 2 && snapshot.vpns_vuse == 1);
    assert(strcmp(snapshot.vpns_vnet, "10.8.0.1") == 0);
    assert(snapshot.vpnc_enable == 1 && snapshot.vpnc_type == 2);
    assert(snapshot.vpnc_sfw == 3);
    assert(snapshot.vpns_ov_mode == 1);
    assert(snapshot.vpns_ov_prot == 1 && snapshot.vpns_ov_port == 443);
    assert(snapshot.vpnc_ov_mode == 1 && snapshot.vpnc_ov_cnat == 1);
    assert(snapshot.vpnc_ov_prot == 0 && snapshot.vpnc_ov_port == 1194);
    assert(strcmp(fake.names[0], "vpns_enable") == 0);
    assert(strcmp(fake.names[5], "vpnc_sfw") == 0);
    assert(strcmp(fake.names[14], "vpns_vnet") == 0);
}

static void
test_nat_disabled_skips_nat_only_settings(void)
{
    struct fake_nvram fake;
    struct firewall_vpn_snapshot snapshot;

    fake_init(&fake);
    assert(read_snapshot(&fake, 0, &snapshot) == 0);
    assert(fake.read_calls == 11);
    assert(snapshot.vpns_enable == 1 && snapshot.vpnc_enable == 1);
    assert(snapshot.vpns_ov_prot == 1 && snapshot.vpns_ov_port == 443);
    assert(snapshot.vpnc_ov_mode == 1 && snapshot.vpnc_ov_cnat == 1);
    assert(snapshot.vpnc_ov_prot == 0 && snapshot.vpnc_ov_port == 0);
    assert(snapshot.vpns_vuse == 0 && !snapshot.vpns_vnet[0]);
}

static void
test_ipv6_exact_toggle_semantics_share_integer_read(void)
{
    struct fake_nvram fake;
    struct firewall_vpn_snapshot snapshot;

    fake_init(&fake);
    fake.values[0][0].value = "01";
    assert(read_snapshot(&fake, 0, &snapshot) == 0);
    /* IPv4 uses integer truthiness while IPv6 uses exact nvram_match("1"). */
    assert(snapshot.vpns_enable == 1);
    assert(snapshot.vpns_enabled_flag == 0);
    assert(fake.read_calls == 11);
}

static void
test_missing_values_keep_defaults_and_bad_pool_is_rejected(void)
{
    struct fake_nvram fake;
    struct firewall_vpn_snapshot snapshot;

    fake_init(&fake);
    fake.values[0][0].value = NULL;
    fake.values[0][1].value = NULL;
    fake.values[0][2].value = NULL;
    fake.values[0][3].value = NULL;
    fake.values[0][4].value = NULL;
    fake.values[0][5].value = NULL;
    assert(read_snapshot(&fake, 0, &snapshot) == 0);
    assert(snapshot.vpns_enable == 0 && snapshot.vpns_enabled_flag == 0);
    assert(snapshot.vpns_type == 0);
    assert(snapshot.vpns_actl == 0 && snapshot.vpnc_enable == 0);
    assert(snapshot.vpnc_type == 0 && snapshot.vpnc_sfw == 0);

    fake_init(&fake);
    fake.values[0][14].value = "not-an-ipv4-subnet";
    memset(&snapshot, 0x5a, sizeof(snapshot));
    assert(read_snapshot(&fake, 1, &snapshot) == EINVAL);
    assert(fake.end_calls == 1 && !fake.active);
    assert(snapshot.vpns_enable == 0 && !snapshot.vpns_vnet[0]);
}

static void
test_each_read_failure_closes_and_discards_snapshot(void)
{
    int failure;

    for (failure = 0; failure < 15; ++failure) {
        struct fake_nvram fake;
        struct firewall_vpn_snapshot snapshot;

        fake_init(&fake);
        fake.fail_read_at = failure;
        fake.read_errno = EACCES;
        memset(&snapshot, 0x5a, sizeof(snapshot));
        assert(read_snapshot(&fake, 1, &snapshot) == EACCES);
        assert(fake.end_calls == 1 && !fake.active);
        assert(snapshot.vpns_enable == 0 && snapshot.vpnc_enable == 0);
        assert(snapshot.vpns_vnet[0] == '\0');
    }
}

static void
test_begin_end_and_first_error_status(void)
{
    struct fake_nvram fake;
    struct firewall_vpn_snapshot snapshot;

    fake_init(&fake);
    fake.begin_errno = EBUSY;
    memset(&snapshot, 0x5a, sizeof(snapshot));
    assert(read_snapshot(&fake, 1, &snapshot) == EBUSY);
    assert(fake.read_calls == 0 && fake.end_calls == 0);
    assert(snapshot.vpns_enable == 0 && !snapshot.vpns_vnet[0]);

    fake_init(&fake);
    fake.end_errno = EIO;
    memset(&snapshot, 0x5a, sizeof(snapshot));
    assert(read_snapshot(&fake, 1, &snapshot) == EIO);
    assert(fake.read_calls == 15 && fake.end_calls == 1);
    assert(snapshot.vpns_enable == 0 && !snapshot.vpns_vnet[0]);

    fake_init(&fake);
    fake.fail_read_at = 3;
    fake.read_errno = EACCES;
    fake.end_errno = EIO;
    assert(read_snapshot(&fake, 1, &snapshot) == EACCES);
    assert(fake.end_calls == 1 && !fake.active);
}

static void
test_invalid_arguments_do_not_begin_transaction(void)
{
    struct fake_nvram fake;
    struct firewall_vpn_snapshot snapshot;

    fake_init(&fake);
    assert(firewall_vpn_snapshot_read(
        NULL, fake_get, fake_end, &fake, 1, &snapshot) == EINVAL);
    assert(firewall_vpn_snapshot_read(
        fake_begin, fake_get, fake_end, &fake, 1, NULL) == EINVAL);
    assert(fake.begin_calls == 0 && fake.read_calls == 0);
}

int
main(void)
{
    test_nat_and_filter_share_one_vpn_generation();
    test_nat_disabled_skips_nat_only_settings();
    test_ipv6_exact_toggle_semantics_share_integer_read();
    test_missing_values_keep_defaults_and_bad_pool_is_rejected();
    test_each_read_failure_closes_and_discards_snapshot();
    test_begin_end_and_first_error_status();
    test_invalid_arguments_do_not_begin_transaction();
    puts("Firewall VPN NVRAM snapshot: PASS");
    return 0;
}
