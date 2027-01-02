#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include <string.h>

#include "firewall_remote_listener_snapshot_policy.h"

#define MAX_SETTINGS 24
#define MAX_READS 24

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
    char names[MAX_READS][32];
};

static void
fake_set(struct fake_nvram *fake, int generation,
         const char *name, const char *value)
{
    int index = fake->setting_count[generation]++;

    assert(index < MAX_SETTINGS);
    fake->generation[generation][index].name = name;
    fake->generation[generation][index].value = value;
}

static void
fake_replace(struct fake_nvram *fake, int generation,
             const char *name, const char *value)
{
    int i;

    for (i = 0; i < fake->setting_count[generation]; ++i) {
        if (strcmp(fake->generation[generation][i].name, name) == 0) {
            fake->generation[generation][i].value = value;
            return;
        }
    }
    assert(0 && "setting to replace was not found");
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
    fake->active_generation = fake->current_generation;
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
    for (i = 0; i < fake->setting_count[fake->active_generation]; ++i) {
        if (strcmp(fake->generation[fake->active_generation][i].name,
                   name) == 0) {
            *value = (char *)fake->generation[fake->active_generation][i].value;
            /* Publish a competing update while this transaction stays pinned. */
            if (index == 0)
                fake->current_generation = 1;
            return *value ? 1 : 0;
        }
    }
    if (index == 0)
        fake->current_generation = 1;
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
    fake_set(fake, 0, "fw_enable_x", "1");
    fake_set(fake, 0, "http_proto", "2");
    fake_set(fake, 0, "misc_http_x", "1");
    fake_set(fake, 0, "misc_httpport_x", "8080");
    fake_set(fake, 0, "http_lanport", "80");
    fake_set(fake, 0, "https_wopen", "1");
    fake_set(fake, 0, "https_wport", "8443");
    fake_set(fake, 0, "https_lport", "443");
    fake_set(fake, 0, "sshd_enable", "1");
    fake_set(fake, 0, "sshd_wopen", "1");
    fake_set(fake, 0, "sshd_wport", "2222");
    fake_set(fake, 0, "enable_ftp", "1");
    fake_set(fake, 0, "ftpd_wopen", "1");
    fake_set(fake, 0, "ftpd_wport", "2121");
    fake_set(fake, 0, "udpxy_enable_x", "5000");
    fake_set(fake, 0, "udpxy_wopen", "1");
    fake_set(fake, 0, "udpxy_wport", "8081");

    /* Every changed generation disagrees with the old listener ruleset. */
    fake_set(fake, 1, "fw_enable_x", "0");
    fake_set(fake, 1, "http_proto", "0");
    fake_set(fake, 1, "misc_http_x", "0");
    fake_set(fake, 1, "https_wopen", "0");
    fake_set(fake, 1, "sshd_enable", "0");
    fake_set(fake, 1, "enable_ftp", "0");
    fake_set(fake, 1, "udpxy_enable_x", "0");
}

static int
read_snapshot(struct fake_nvram *fake,
              struct firewall_remote_listener_snapshot *snapshot)
{
    return firewall_remote_listener_snapshot_read(
        fake_begin, fake_get, fake_end, fake, snapshot);
}

static void
test_all_listener_rules_share_one_generation(void)
{
    struct fake_nvram fake;
    struct firewall_remote_listener_snapshot snapshot;

    fake_init(&fake);
    assert(read_snapshot(&fake, &snapshot) == 0);
    assert(fake.begin_calls == 1 && fake.end_calls == 1);
    assert(fake.read_calls == 18 && !fake.active);
    assert(fake.current_generation == 1);
    assert(snapshot.firewall_enabled == 1);
    assert(snapshot.http_proto == 2);
    assert(snapshot.misc_http_enabled == 1);
    assert(snapshot.misc_http_port == 8080 && snapshot.http_lan_port == 80);
    assert(snapshot.https_wopen == 1);
    assert(snapshot.https_wport == 8443 && snapshot.https_lport == 443);
    assert(snapshot.sshd_enabled == 1 && snapshot.sshd_wopen == 1);
    assert(snapshot.sshd_wport == 2222);
    assert(snapshot.ftpd_enabled == 1 && snapshot.ftpd_wopen == 1);
    assert(snapshot.ftpd_wport == 2121);
    assert(snapshot.udpxy_enabled == 1 && snapshot.udpxy_wopen == 1);
    assert(snapshot.udpxy_port == 5000 && snapshot.udpxy_wport == 8081);
    assert(strcmp(fake.names[0], "fw_enable_x") == 0);
    assert(strcmp(fake.names[1], "sshd_enable") == 0);
    assert(strcmp(fake.names[2], "enable_ftp") == 0);
    assert(strcmp(fake.names[3], "udpxy_enable_x") == 0);
}

static void
test_disabled_firewall_keeps_legacy_missing_defaults(void)
{
    struct fake_nvram fake;
    struct firewall_remote_listener_snapshot snapshot;

    fake_init(&fake);
    fake.generation[0][0].value = "0";
    memset(fake.generation[0] + 1, 0,
           sizeof(fake.generation[0]) - sizeof(fake.generation[0][0]));
    fake.setting_count[0] = 1;
    assert(read_snapshot(&fake, &snapshot) == 0);
    assert(fake.read_calls == 4 && fake.end_calls == 1);
    assert(snapshot.firewall_enabled == 0);
    assert(snapshot.sshd_enabled == 1 && snapshot.ftpd_enabled == 1);
    assert(snapshot.udpxy_enabled == 1);
    assert(snapshot.http_proto == 0 && snapshot.misc_http_enabled == 0);
    assert(snapshot.sshd_wopen == 0 && snapshot.ftpd_wopen == 0);
    assert(snapshot.udpxy_wopen == 0);
}

static void
test_empty_sshd_mode_disables_listener(void)
{
    struct fake_nvram fake;
    struct firewall_remote_listener_snapshot snapshot;

    fake_init(&fake);
    fake_replace(&fake, 0, "sshd_enable", "  ");
    assert(read_snapshot(&fake, &snapshot) == 0);
    assert(fake.end_calls == 1 && !fake.active);
    assert(snapshot.sshd_enabled == 0);
    assert(snapshot.sshd_wopen == 0 && snapshot.sshd_wport == 0);
}

static void
test_invalid_sshd_mode_fails_closed(void)
{
    static const char *const invalid_modes[] = {
        "-1", "3", "1junk", "not-a-number"
    };
    unsigned int i;

    for (i = 0; i < sizeof(invalid_modes) / sizeof(invalid_modes[0]); ++i) {
        struct fake_nvram fake;
        struct firewall_remote_listener_snapshot snapshot;

        fake_init(&fake);
        fake_replace(&fake, 0, "sshd_enable", invalid_modes[i]);
        memset(&snapshot, 0x5a, sizeof(snapshot));
        assert(read_snapshot(&fake, &snapshot) == EINVAL);
        assert(fake.end_calls == 1 && !fake.active);
        assert(snapshot.firewall_enabled == 0);
        assert(snapshot.sshd_enabled == 0 && snapshot.sshd_wopen == 0);
    }
}

static void
test_open_ssh_backend_modes_remain_enabled(void)
{
    struct fake_nvram fake;
    struct firewall_remote_listener_snapshot snapshot;

    fake_init(&fake);
    fake_replace(&fake, 0, "sshd_enable", "2");
    assert(read_snapshot(&fake, &snapshot) == 0);
    assert(snapshot.sshd_enabled == 1 && snapshot.sshd_wopen == 1);
    assert(snapshot.sshd_wport == 2222);
}

static void
test_read_failures_close_transaction_and_clear_snapshot(void)
{
    int failure;

    for (failure = 0; failure < 18; ++failure) {
        struct fake_nvram fake;
        struct firewall_remote_listener_snapshot snapshot;

        fake_init(&fake);
        fake.fail_read_at = failure;
        fake.read_errno = EACCES;
        memset(&snapshot, 0x5a, sizeof(snapshot));
        assert(read_snapshot(&fake, &snapshot) == EACCES);
        assert(fake.end_calls == 1 && !fake.active);
        assert(snapshot.firewall_enabled == 0);
        assert(snapshot.sshd_enabled == 0 && snapshot.ftpd_enabled == 0);
        assert(snapshot.udpxy_enabled == 0);
        assert(snapshot.misc_http_port == 0 && snapshot.sshd_wport == 0);
    }
}

static void
test_begin_and_end_failures_do_not_publish(void)
{
    struct fake_nvram fake;
    struct firewall_remote_listener_snapshot snapshot;

    fake_init(&fake);
    fake.begin_errno = EBUSY;
    memset(&snapshot, 0x5a, sizeof(snapshot));
    assert(read_snapshot(&fake, &snapshot) == EBUSY);
    assert(fake.read_calls == 0 && fake.end_calls == 0);
    assert(snapshot.firewall_enabled == 0 && snapshot.sshd_enabled == 0);

    fake_init(&fake);
    fake.end_errno = EIO;
    memset(&snapshot, 0x5a, sizeof(snapshot));
    assert(read_snapshot(&fake, &snapshot) == EIO);
    assert(fake.read_calls == 18 && fake.end_calls == 1);
    assert(snapshot.firewall_enabled == 0 && snapshot.sshd_enabled == 0);
}

static void
test_first_read_error_survives_close_error(void)
{
    struct fake_nvram fake;
    struct firewall_remote_listener_snapshot snapshot;

    fake_init(&fake);
    fake.fail_read_at = 5;
    fake.read_errno = EACCES;
    fake.end_errno = EIO;
    assert(read_snapshot(&fake, &snapshot) == EACCES);
    assert(fake.end_calls == 1 && !fake.active);
    assert(snapshot.firewall_enabled == 0);
}

static void
test_invalid_arguments_do_not_open_transaction(void)
{
    struct fake_nvram fake;
    struct firewall_remote_listener_snapshot snapshot;

    fake_init(&fake);
    assert(firewall_remote_listener_snapshot_read(
        NULL, fake_get, fake_end, &fake, &snapshot) == EINVAL);
    assert(firewall_remote_listener_snapshot_read(
        fake_begin, fake_get, fake_end, &fake, NULL) == EINVAL);
    assert(fake.begin_calls == 0 && fake.read_calls == 0);
}

int
main(void)
{
    test_all_listener_rules_share_one_generation();
    test_disabled_firewall_keeps_legacy_missing_defaults();
    test_empty_sshd_mode_disables_listener();
    test_invalid_sshd_mode_fails_closed();
    test_open_ssh_backend_modes_remain_enabled();
    test_read_failures_close_transaction_and_clear_snapshot();
    test_begin_and_end_failures_do_not_publish();
    test_first_read_error_survives_close_error();
    test_invalid_arguments_do_not_open_transaction();
    puts("Firewall remote-listener NVRAM snapshot: PASS");
    return 0;
}
