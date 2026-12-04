#include <errno.h>
#include <stdio.h>

#include "../ralink_config_mode_policy.h"
#include "../ralink_config_file.h"

#define CHECK(condition) do { \
    if (!(condition)) { \
        fprintf(stderr, "%s:%d: check failed: %s\n", __FILE__, __LINE__, #condition); \
        return 1; \
    } \
} while (0)

static int
test_ap_mode_omits_mii_router_vlan(void)
{
    int vlan_enabled = 1;

    CHECK(ralink_config_mii_vlan_enabled_status(0, 1, &vlan_enabled) == 0);
    CHECK(vlan_enabled == 0);
    return 0;
}

static int
test_router_mode_enables_mii_vlan(void)
{
    int vlan_enabled = 0;

    CHECK(ralink_config_mii_vlan_enabled_status(0, 0, &vlan_enabled) == 0);
    CHECK(vlan_enabled == 1);
    return 0;
}

static int
test_unknown_mode_fails_closed_and_clears_output(void)
{
    int vlan_enabled = 1;

    CHECK(ralink_config_mii_vlan_enabled_status(EIO, 0, &vlan_enabled) == EIO);
    CHECK(vlan_enabled == 0);
    vlan_enabled = 1;
    CHECK(ralink_config_mii_vlan_enabled_status(EACCES, 1, &vlan_enabled) == EACCES);
    CHECK(vlan_enabled == 0);
    return 0;
}

static int
test_null_output_is_rejected(void)
{
    CHECK(ralink_config_mii_vlan_enabled_status(0, 0, NULL) == EINVAL);
    return 0;
}


static int
test_wep_key_type_resolve_detects_ascii_and_hex_lengths(void)
{
    int should_update = 0, key_type = -1;

    CHECK(ralink_config_wep_key_type_resolve(
        1, 0, "abcde", &should_update, &key_type) == 0);
    CHECK(should_update == 1 && key_type == 1);
    CHECK(ralink_config_wep_key_type_resolve(
        1, 0, "abcdefghijklm", &should_update, &key_type) == 0);
    CHECK(should_update == 1 && key_type == 1);
    CHECK(ralink_config_wep_key_type_resolve(
        1, 0, "0123456789", &should_update, &key_type) == 0);
    CHECK(should_update == 1 && key_type == 0);
    CHECK(ralink_config_wep_key_type_resolve(
        1, 0, "01234567890123456789012345", &should_update, &key_type) == 0);
    CHECK(should_update == 1 && key_type == 0);
    return 0;
}

static int
test_wep_key_type_resolve_preserves_absent_and_legacy_lengths(void)
{
    int should_update = 1, key_type = 1;

    CHECK(ralink_config_wep_key_type_resolve(
        0, 0, NULL, &should_update, &key_type) == 0);
    CHECK(should_update == 0 && key_type == 0);
    CHECK(ralink_config_wep_key_type_resolve(
        1, 0, "12345678", &should_update, &key_type) == 0);
    CHECK(should_update == 0 && key_type == 0);
    return 0;
}

static int
test_wep_key_type_resolve_fails_closed_on_backend_errors(void)
{
    int should_update = 1, key_type = 1;

    CHECK(ralink_config_wep_key_type_resolve(
        -1, EACCES, "abcde", &should_update, &key_type) == EACCES);
    CHECK(should_update == 0 && key_type == 0);
    CHECK(ralink_config_wep_key_type_resolve(
        -1, 0, NULL, &should_update, &key_type) == EIO);
    CHECK(should_update == 0 && key_type == 0);
    CHECK(ralink_config_wep_key_type_resolve(
        1, 0, NULL, &should_update, &key_type) == EIO);
    CHECK(should_update == 0 && key_type == 0);
    CHECK(ralink_config_wep_key_type_resolve(
        2, 0, "abcde", &should_update, &key_type) == EIO);
    CHECK(should_update == 0 && key_type == 0);
    CHECK(ralink_config_wep_key_type_resolve(
        1, 0, "abcde", NULL, &key_type) == EINVAL);
    CHECK(ralink_config_wep_key_type_resolve(
        1, 0, "abcde", &should_update, NULL) == EINVAL);
    return 0;
}


static int
test_nvram_read_status_distinguishes_absence_from_backend_failure(void)
{
    CHECK(ralink_config_nvram_read_status(0, 0, NULL) == 0);
    CHECK(ralink_config_nvram_read_status(1, 0, "configured") == 0);
    CHECK(ralink_config_nvram_read_status(-1, EACCES, NULL) == EACCES);
    CHECK(ralink_config_nvram_read_status(-1, 0, NULL) == EIO);
    CHECK(ralink_config_nvram_read_status(1, 0, NULL) == EIO);
    CHECK(ralink_config_nvram_read_status(2, 0, "invalid") == EIO);
    return 0;
}

int
main(void)
{
    CHECK(test_ap_mode_omits_mii_router_vlan() == 0);
    CHECK(test_router_mode_enables_mii_vlan() == 0);
    CHECK(test_unknown_mode_fails_closed_and_clears_output() == 0);
    CHECK(test_null_output_is_rejected() == 0);
    CHECK(test_wep_key_type_resolve_detects_ascii_and_hex_lengths() == 0);
    CHECK(test_wep_key_type_resolve_preserves_absent_and_legacy_lengths() == 0);
    CHECK(test_wep_key_type_resolve_fails_closed_on_backend_errors() == 0);
    CHECK(test_nvram_read_status_distinguishes_absence_from_backend_failure() == 0);
    puts("Ralink checked auth selectors and WEP key-type policy: PASS");
    return 0;
}
