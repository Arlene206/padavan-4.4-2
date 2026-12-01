#include <errno.h>
#include <stdio.h>

#include "../ralink_config_mode_policy.h"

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

int
main(void)
{
    CHECK(test_ap_mode_omits_mii_router_vlan() == 0);
    CHECK(test_router_mode_enables_mii_vlan() == 0);
    CHECK(test_unknown_mode_fails_closed_and_clears_output() == 0);
    CHECK(test_null_output_is_rejected() == 0);
    puts("Ralink MII checked router-mode VLAN policy: PASS");
    return 0;
}
