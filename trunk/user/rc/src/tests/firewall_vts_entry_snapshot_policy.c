#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include <string.h>

#include "firewall_vts_entry_snapshot_policy.h"

#define MAX_SETTINGS 64
#define MAX_READS 64

struct setting {
    const char *name;
    const char *value;
};

struct fake_nvram {
    struct setting generation[2][MAX_SETTINGS];
    int setting_count[2];
    int current_generation;
    int active_generation;
    int active;
    int begin_calls;
    int end_calls;
    int read_calls;
    int fail_read_at;
    int begin_errno;
    int end_errno;
    int read_errno;
    char names[MAX_READS][64];
};

static void
fake_set(struct fake_nvram *fake, int generation,
         const char *name, const char *value)
{
    int count = fake->setting_count[generation];

    assert(count < MAX_SETTINGS);
    fake->generation[generation][count].name = name;
    fake->generation[generation][count].value = value;
    fake->setting_count[generation]++;
}

static int
fake_begin(void *context)
{
    struct fake_nvram *fake = (struct fake_nvram *)context;

    fake->begin_calls++;
    if (fake->begin_errno) {
        errno = fake->begin_errno;
        return -1;
    }
    assert(!fake->active);
    fake->active = 1;
    fake->active_generation = fake->current_generation;
    return 0;
}

static int
fake_get(void *context, const char *name, char **value)
{
    struct fake_nvram *fake = (struct fake_nvram *)context;
    int i;
    int read_number = fake->read_calls++;

    assert(fake->active);
    assert(read_number < MAX_READS);
    snprintf(fake->names[read_number], sizeof(fake->names[read_number]),
             "%s", name);

    if (read_number == fake->fail_read_at) {
        *value = NULL;
        errno = fake->read_errno ? fake->read_errno : EIO;
        return -1;
    }

    for (i = 0; i < fake->setting_count[fake->active_generation]; ++i) {
        if (strcmp(fake->generation[fake->active_generation][i].name,
                   name) == 0) {
            *value = (char *)fake->generation[fake->active_generation][i].value;
            if (read_number == 0)
                fake->current_generation = 1;
            return *value ? 1 : 0;
        }
    }

    if (read_number == 0)
        fake->current_generation = 1;
    *value = NULL;
    return 0;
}

static int
fake_end(void *context)
{
    struct fake_nvram *fake = (struct fake_nvram *)context;

    fake->end_calls++;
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

    fake_set(fake, 0, "vts_enable_x", "1");
    fake_set(fake, 0, "vts_num_x", "1");
    fake_set(fake, 0, "vts_ipaddr_x0", "192.168.1.20");
    fake_set(fake, 0, "vts_srcip_x0", "192.168.1.*");
    fake_set(fake, 0, "vts_proto_x0", "Both");
    fake_set(fake, 0, "vts_port_x0", "80:90");
    fake_set(fake, 0, "vts_lport_x0", "8080");

    /* The live values change during the read; the transaction stays pinned. */
    fake_set(fake, 1, "vts_enable_x", "0");
    fake_set(fake, 1, "vts_num_x", "0");
    fake_set(fake, 1, "vts_ipaddr_x0", "203.0.113.44");
    fake_set(fake, 1, "vts_srcip_x0", "");
    fake_set(fake, 1, "vts_proto_x0", "UDP");
    fake_set(fake, 1, "vts_port_x0", "53");
    fake_set(fake, 1, "vts_lport_x0", "");
}

static int
read_snapshot(struct fake_nvram *fake, int settings_available,
              int expected_enabled, int count,
              struct firewall_vts_entry_snapshot *snapshot)
{
    return firewall_vts_entry_snapshot_read(
        fake_begin, fake_get, fake_end, fake,
        settings_available, expected_enabled, count, snapshot);
}

static void
test_rows_and_count_share_one_nvram_generation(void)
{
    static const char *expected[] = {
        "vts_enable_x", "vts_num_x", "vts_ipaddr_x0", "vts_srcip_x0",
        "vts_proto_x0", "vts_port_x0", "vts_lport_x0"
    };
    struct fake_nvram fake;
    struct firewall_vts_entry_snapshot snapshot;
    int i;

    fake_init(&fake);
    assert(read_snapshot(&fake, 1, 1, 1, &snapshot) == 0);
    assert(fake.begin_calls == 1 && fake.end_calls == 1 && !fake.active);
    assert(fake.read_calls == 7 && fake.current_generation == 1);
    for (i = 0; i < 7; ++i)
        assert(strcmp(fake.names[i], expected[i]) == 0);

    assert(snapshot.entry_count == 1 && snapshot.entries[0].active);
    assert(strcmp(snapshot.entries[0].destination, "192.168.1.20") == 0);
    assert(strcmp(snapshot.entries[0].source_range, "192.168.1.0/24") == 0);
    assert(snapshot.entries[0].protocol == FIREWALL_VTS_ENTRY_BOTH);
    assert(strcmp(snapshot.entries[0].external_port, "80:90") == 0);
    assert(snapshot.entries[0].has_translation_port);
    assert(strcmp(snapshot.entries[0].translated_port, "8080") == 0);
}

static void
test_enable_and_count_must_match_the_row_generation(void)
{
    struct fake_nvram fake;
    struct firewall_vts_entry_snapshot snapshot;

    fake_init(&fake);
    fake.current_generation = 1;
    assert(read_snapshot(&fake, 1, 1, 1, &snapshot) == EAGAIN);
    assert(fake.read_calls == 1 && fake.end_calls == 1);
    assert(snapshot.entry_count == 0 && !snapshot.entries[0].active);

    fake_init(&fake);
    fake.generation[0][1].value = "2";
    assert(read_snapshot(&fake, 1, 1, 1, &snapshot) == EAGAIN);
    assert(fake.read_calls == 2 && fake.end_calls == 1);
    assert(snapshot.entry_count == 0 && !snapshot.entries[0].active);

    fake_init(&fake);
    assert(read_snapshot(&fake, 1, 0, 0, &snapshot) == EAGAIN);
    assert(fake.read_calls == 1 && fake.end_calls == 1);
    assert(snapshot.entry_count == 0);
}

static void
test_source_wildcards_and_empty_source_compatibility(void)
{
    char range[FIREWALL_VTS_ENTRY_SOURCE_SIZE];

    assert(firewall_vts_entry_source_range_parse(
        "192.168.*.*", range, sizeof(range)));
    assert(strcmp(range, "192.168.0.0/16") == 0);
    assert(firewall_vts_entry_source_range_parse(
        "192.168.1.5", range, sizeof(range)));
    assert(strcmp(range, "192.168.1.5") == 0);
    assert(firewall_vts_entry_source_range_parse(
        "", range, sizeof(range)));
    assert(range[0] == '\0');
    assert(!firewall_vts_entry_source_range_parse(
        "192.168.1.*/24", range, sizeof(range)));
    assert(!firewall_vts_entry_source_range_parse(
        "192.168.1.999", range, sizeof(range)));
}

static void
test_invalid_destination_and_source_preserve_row_skip(void)
{
    struct fake_nvram fake;
    struct firewall_vts_entry_snapshot snapshot;

    fake_init(&fake);
    fake.generation[0][2].value = "not-an-ip";
    assert(read_snapshot(&fake, 1, 1, 1, &snapshot) == 0);
    assert(fake.read_calls == 3 && !snapshot.entries[0].active);

    fake_init(&fake);
    fake.generation[0][3].value = "192.168.1.*junk";
    assert(read_snapshot(&fake, 1, 1, 1, &snapshot) == 0);
    assert(fake.read_calls == 4 && !snapshot.entries[0].active);
}

static void
test_missing_and_unknown_protocol_default_to_tcp(void)
{
    struct fake_nvram fake;
    struct firewall_vts_entry_snapshot snapshot;

    memset(&fake, 0, sizeof(fake));
    fake.fail_read_at = -1;
    fake_set(&fake, 0, "vts_enable_x", "1");
    fake_set(&fake, 0, "vts_num_x", "1");
    fake_set(&fake, 0, "vts_ipaddr_x0", "10.0.0.2");
    fake_set(&fake, 0, "vts_port_x0", "443");
    assert(read_snapshot(&fake, 1, 1, 1, &snapshot) == 0);
    assert(fake.read_calls == 7 && fake.end_calls == 1);
    assert(snapshot.entries[0].active);
    assert(snapshot.entries[0].protocol == FIREWALL_VTS_ENTRY_TCP);
    assert(!snapshot.entries[0].has_translation_port);

    fake_init(&fake);
    fake.generation[0][4].value = "unknown-legacy-token";
    fake.generation[0][6].value = "";
    assert(read_snapshot(&fake, 1, 1, 1, &snapshot) == 0);
    assert(snapshot.entries[0].active);
    assert(snapshot.entries[0].protocol == FIREWALL_VTS_ENTRY_TCP);
    assert(!snapshot.entries[0].has_translation_port);
}

static void
test_other_protocol_uses_protocol_number_without_port_validation(void)
{
    struct fake_nvram fake;
    struct firewall_vts_entry_snapshot snapshot;

    memset(&fake, 0, sizeof(fake));
    fake.fail_read_at = -1;
    fake_set(&fake, 0, "vts_enable_x", "1");
    fake_set(&fake, 0, "vts_num_x", "1");
    fake_set(&fake, 0, "vts_ipaddr_x0", "10.0.0.9");
    fake_set(&fake, 0, "vts_proto_x0", "OTHER");
    fake_set(&fake, 0, "vts_port_x0", "legacy-unused-value");
    fake_set(&fake, 0, "vts_protono_x0", "0");
    assert(read_snapshot(&fake, 1, 1, 1, &snapshot) == 0);
    assert(fake.read_calls == 7 && fake.end_calls == 1);
    assert(snapshot.entries[0].active);
    assert(snapshot.entries[0].protocol == FIREWALL_VTS_ENTRY_OTHER);
    assert(strcmp(snapshot.entries[0].ip_protocol, "0") == 0);
    assert(snapshot.entries[0].external_port[0] == '\0');

    memset(&fake, 0, sizeof(fake));
    fake.fail_read_at = -1;
    fake_set(&fake, 0, "vts_enable_x", "1");
    fake_set(&fake, 0, "vts_num_x", "1");
    fake_set(&fake, 0, "vts_ipaddr_x0", "10.0.0.9");
    fake_set(&fake, 0, "vts_proto_x0", "OTHER");
    fake_set(&fake, 0, "vts_protono_x0", "256");
    assert(read_snapshot(&fake, 1, 1, 1, &snapshot) == 0);
    assert(fake.read_calls == 7 && fake.end_calls == 1);
    assert(!snapshot.entries[0].active);
}

static void
test_missing_port_and_invalid_translation_skip_tcp_row(void)
{
    struct fake_nvram fake;
    struct firewall_vts_entry_snapshot snapshot;

    memset(&fake, 0, sizeof(fake));
    fake.fail_read_at = -1;
    fake_set(&fake, 0, "vts_enable_x", "1");
    fake_set(&fake, 0, "vts_num_x", "1");
    fake_set(&fake, 0, "vts_ipaddr_x0", "10.0.0.2");
    assert(read_snapshot(&fake, 1, 1, 1, &snapshot) == 0);
    assert(!snapshot.entries[0].active);

    fake_init(&fake);
    fake.generation[0][6].value = "70000";
    assert(read_snapshot(&fake, 1, 1, 1, &snapshot) == 0);
    assert(!snapshot.entries[0].active);

    fake_init(&fake);
    fake.generation[0][5].value = "invalid";
    assert(read_snapshot(&fake, 1, 1, 1, &snapshot) == 0);
    assert(!snapshot.entries[0].active);
}

static void
test_each_checked_read_failure_closes_and_discards(void)
{
    int i;

    for (i = 0; i < 7; ++i) {
        struct fake_nvram fake;
        struct firewall_vts_entry_snapshot snapshot;

        fake_init(&fake);
        fake.fail_read_at = i;
        fake.read_errno = EACCES;
        memset(&snapshot, 0x5a, sizeof(snapshot));
        assert(read_snapshot(&fake, 1, 1, 1, &snapshot) == EACCES);
        assert(fake.end_calls == 1 && !fake.active);
        assert(snapshot.entry_count == 0 && !snapshot.entries[0].active);
    }
}

static void
test_begin_close_and_first_error_precedence(void)
{
    struct fake_nvram fake;
    struct firewall_vts_entry_snapshot snapshot;

    fake_init(&fake);
    fake.begin_errno = EBUSY;
    assert(read_snapshot(&fake, 1, 1, 1, &snapshot) == EBUSY);
    assert(fake.read_calls == 0 && fake.end_calls == 0);

    fake_init(&fake);
    fake.end_errno = EIO;
    assert(read_snapshot(&fake, 1, 1, 1, &snapshot) == EIO);
    assert(fake.end_calls == 1 && snapshot.entry_count == 0);

    fake_init(&fake);
    fake.fail_read_at = 0;
    fake.read_errno = EACCES;
    fake.end_errno = EIO;
    assert(read_snapshot(&fake, 1, 1, 1, &snapshot) == EACCES);
    assert(fake.end_calls == 1 && snapshot.entry_count == 0);
}

static void
test_disabled_nat_skips_optional_vts_reads(void)
{
    struct fake_nvram fake;
    struct firewall_vts_entry_snapshot snapshot;

    memset(&fake, 0, sizeof(fake));
    fake.fail_read_at = 0;
    assert(read_snapshot(&fake, 0, 0, 0, &snapshot) == 0);
    assert(fake.begin_calls == 0 && fake.read_calls == 0 && fake.end_calls == 0);
    assert(snapshot.entry_count == 0);
}

static void
test_zero_and_out_of_range_entry_counts(void)
{
    struct fake_nvram fake;
    struct firewall_vts_entry_snapshot snapshot;

    fake_init(&fake);
    fake.generation[0][0].value = "0";
    assert(read_snapshot(&fake, 1, 0, 0, &snapshot) == 0);
    assert(fake.begin_calls == 1 && fake.read_calls == 1 && fake.end_calls == 1);
    assert(snapshot.entry_count == 0);

    fake_init(&fake);
    fake.generation[0][1].value = "0";
    assert(read_snapshot(&fake, 1, 1, 0, &snapshot) == 0);
    assert(fake.begin_calls == 1 && fake.read_calls == 2 && fake.end_calls == 1);
    assert(snapshot.entry_count == 0);

    assert(read_snapshot(&fake, 1, 1, 65, &snapshot) == EINVAL);
    assert(fake.begin_calls == 1 && fake.read_calls == 2);
}

int
main(void)
{
    test_rows_and_count_share_one_nvram_generation();
    test_enable_and_count_must_match_the_row_generation();
    test_source_wildcards_and_empty_source_compatibility();
    test_invalid_destination_and_source_preserve_row_skip();
    test_missing_and_unknown_protocol_default_to_tcp();
    test_other_protocol_uses_protocol_number_without_port_validation();
    test_missing_port_and_invalid_translation_skip_tcp_row();
    test_each_checked_read_failure_closes_and_discards();
    test_begin_close_and_first_error_precedence();
    test_disabled_nat_skips_optional_vts_reads();
    test_zero_and_out_of_range_entry_counts();

    puts("Firewall VTS per-entry NVRAM snapshot: PASS");
    return 0;
}
