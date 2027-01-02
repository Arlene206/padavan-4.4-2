#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include <string.h>

#include "firewall_filter_shared_snapshot_policy.h"

#define MAX_SETTINGS 20
#define MAX_READS 16

struct setting { const char *name; const char *value; };
struct fake_nvram {
    struct setting values[2][MAX_SETTINGS];
    int count[2], generation, pinned, active;
    int begin_calls, end_calls, reads, fail_at;
    int begin_errno, end_errno, read_errno;
    char names[MAX_READS][32];
};

static void
set_value(struct fake_nvram *f, int generation, const char *name,
          const char *value)
{
    int n = f->count[generation]++;
    assert(n < MAX_SETTINGS);
    f->values[generation][n].name = name;
    f->values[generation][n].value = value;
}

static int
begin_tx(void *context)
{
    struct fake_nvram *f = (struct fake_nvram *)context;
    ++f->begin_calls;
    if (f->begin_errno) {
        errno = f->begin_errno;
        return -1;
    }
    assert(!f->active);
    f->active = 1;
    f->pinned = f->generation;
    return 0;
}

static int
get_value(void *context, const char *name, char **value)
{
    struct fake_nvram *f = (struct fake_nvram *)context;
    int n = f->reads++, i;

    assert(f->active && n < MAX_READS);
    snprintf(f->names[n], sizeof(f->names[n]), "%s", name);
    if (n == f->fail_at) {
        *value = NULL;
        errno = f->read_errno ? f->read_errno : EIO;
        return -1;
    }
    for (i = 0; i < f->count[f->pinned]; ++i) {
        if (!strcmp(f->values[f->pinned][i].name, name)) {
            *value = (char *)f->values[f->pinned][i].value;
            if (n == 0)
                f->generation = 1;
            return *value ? 1 : 0;
        }
    }
    if (n == 0)
        f->generation = 1;
    *value = NULL;
    return 0;
}

static int
end_tx(void *context)
{
    struct fake_nvram *f = (struct fake_nvram *)context;
    ++f->end_calls;
    assert(f->active);
    f->active = 0;
    if (f->end_errno) {
        errno = f->end_errno;
        return -1;
    }
    return 0;
}

static void
init_fake(struct fake_nvram *f)
{
    memset(f, 0, sizeof(*f));
    f->fail_at = -1;
    set_value(f, 0, "url_enable_x", "1");
    set_value(f, 0, "url_num_x", "7");
    set_value(f, 0, "url_inv_x", "1");
    set_value(f, 0, "macfilter_enable_x", "2");
    set_value(f, 0, "fw_mac_drop", "1");
    set_value(f, 0, "macfilter_num_x", "5");
    set_value(f, 0, "misc_ping_x", "0");
    set_value(f, 0, "upnp_enable_x", "0");
    set_value(f, 0, "mr_enable_x", "1");
    set_value(f, 0, "xupnpd_enable_x", "0");
    set_value(f, 1, "url_enable_x", "0");
    set_value(f, 1, "macfilter_enable_x", "0");
    set_value(f, 1, "misc_ping_x", "1");
    set_value(f, 1, "upnp_enable_x", "1");
    set_value(f, 1, "mr_enable_x", "0");
    set_value(f, 1, "xupnpd_enable_x", "1");
}

static int
read_snapshot(struct fake_nvram *f, int nat_enabled, int firewall_enabled,
              struct firewall_filter_shared_snapshot *snapshot)
{
    return firewall_filter_shared_snapshot_read(
        begin_tx, get_value, end_tx, f, nat_enabled, firewall_enabled,
        snapshot);
}

static void
test_all_tables_share_one_generation(void)
{
    struct fake_nvram f;
    struct firewall_filter_shared_snapshot s;
    init_fake(&f);
    assert(read_snapshot(&f, 1, 1, &s) == 0);
    assert(f.begin_calls == 1 && f.end_calls == 1 && !f.active);
    assert(f.reads == 10 && f.generation == 1);
    assert(s.url_enabled == 1 && s.url_entry_count == 7 && s.url_inverse == 1);
    assert(s.mac_filter_mode == 2 && s.mac_filter_drop == 1);
    assert(s.mac_filter_entry_count == 5);
    assert(s.ping_enabled == 0 && s.upnp_enabled == 0);
    assert(s.multicast_enabled == 1 && s.xupnpd_enabled == 0);
    assert(!strcmp(f.names[0], "url_enable_x"));
    assert(!strcmp(f.names[3], "macfilter_enable_x"));
    assert(!strcmp(f.names[6], "misc_ping_x"));
    assert(!strcmp(f.names[9], "xupnpd_enable_x"));
}

static void
test_legacy_defaults_and_conditional_reads(void)
{
    struct fake_nvram f;
    struct firewall_filter_shared_snapshot s;
    init_fake(&f);
    f.values[0][0].value = "0";
    f.values[0][3].value = "0";
    f.values[0][6].value = NULL;
    f.values[0][7].value = NULL;
    f.values[0][8].value = NULL;
    f.values[0][9].value = NULL;
    assert(read_snapshot(&f, 0, 1, &s) == 0);
    assert(f.reads == 6 && f.end_calls == 1);
    assert(!s.url_enabled && !s.url_inverse && s.url_entry_count == 0);
    assert(!s.mac_filter_mode && !s.mac_filter_drop && !s.mac_filter_entry_count);
    assert(s.ping_enabled == 1 && s.upnp_enabled == 1);
    assert(!s.multicast_enabled && s.xupnpd_enabled == 1);

    init_fake(&f);
    assert(read_snapshot(&f, 0, 0, &s) == 0);
    assert(f.reads == 9 && s.upnp_enabled == 0);
}

static void
test_invalid_counts_and_mode_are_rejected(void)
{
    struct fake_nvram f;
    struct firewall_filter_shared_snapshot s;
    init_fake(&f);
    f.values[0][1].value = "129";
    assert(read_snapshot(&f, 1, 1, &s) == ERANGE);
    assert(f.end_calls == 1 && !f.active && s.url_enabled == 0);

    init_fake(&f);
    f.values[0][3].value = "3";
    assert(read_snapshot(&f, 1, 1, &s) == ERANGE);
    assert(f.end_calls == 1 && s.mac_filter_mode == 0);

    init_fake(&f);
    f.values[0][5].value = "65";
    assert(read_snapshot(&f, 1, 1, &s) == ERANGE);
    assert(f.end_calls == 1 && s.mac_filter_mode == 0);
}

static void
test_all_read_failures_close_and_clear(void)
{
    int i;
    for (i = 0; i < 10; ++i) {
        struct fake_nvram f;
        struct firewall_filter_shared_snapshot s;
        init_fake(&f);
        f.fail_at = i;
        f.read_errno = EACCES;
        memset(&s, 0x5a, sizeof(s));
        assert(read_snapshot(&f, 1, 1, &s) == EACCES);
        assert(f.end_calls == 1 && !f.active);
        assert(!s.url_enabled && !s.mac_filter_mode && !s.ping_enabled);
        assert(!s.upnp_enabled && !s.multicast_enabled && !s.xupnpd_enabled);
    }
}

static void
test_begin_end_and_first_error_status(void)
{
    struct fake_nvram f;
    struct firewall_filter_shared_snapshot s;
    init_fake(&f);
    f.begin_errno = EBUSY;
    memset(&s, 0x5a, sizeof(s));
    assert(read_snapshot(&f, 1, 1, &s) == EBUSY);
    assert(f.reads == 0 && f.end_calls == 0 && !s.url_enabled);

    init_fake(&f);
    f.end_errno = EIO;
    assert(read_snapshot(&f, 1, 1, &s) == EIO);
    assert(f.reads == 10 && f.end_calls == 1 && !s.url_enabled);

    init_fake(&f);
    f.fail_at = 4;
    f.read_errno = EACCES;
    f.end_errno = EIO;
    assert(read_snapshot(&f, 1, 1, &s) == EACCES);
    assert(f.end_calls == 1 && !f.active);
}

static void
test_invalid_arguments_do_not_begin(void)
{
    struct fake_nvram f;
    struct firewall_filter_shared_snapshot s;
    init_fake(&f);
    assert(firewall_filter_shared_snapshot_read(
        NULL, get_value, end_tx, &f, 1, 1, &s) == EINVAL);
    assert(firewall_filter_shared_snapshot_read(
        begin_tx, get_value, end_tx, &f, 1, 1, NULL) == EINVAL);
    assert(f.begin_calls == 0 && f.reads == 0);
}

int
main(void)
{
    test_all_tables_share_one_generation();
    test_legacy_defaults_and_conditional_reads();
    test_invalid_counts_and_mode_are_rejected();
    test_all_read_failures_close_and_clear();
    test_begin_end_and_first_error_status();
    test_invalid_arguments_do_not_begin();
    puts("Firewall shared filter snapshot: PASS");
    return 0;
}
