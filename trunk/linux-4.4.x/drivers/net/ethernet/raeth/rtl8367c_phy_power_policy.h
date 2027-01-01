#ifndef RTL8367C_PHY_POWER_POLICY_H
#define RTL8367C_PHY_POWER_POLICY_H

/*
 * Enabling all RTL8367C PHYs is a multi-step operation: a bulk port-enable
 * write is followed by per-PHY register updates. A later MDIO error can
 * therefore leave earlier ports enabled. Retry a whole-switch power-off
 * before returning the original enable error.
 */
typedef int (*rtl8367c_phy_power_set_fn)(void *context, int power_on);

static inline int
rtl8367c_phy_power_enable_with_rollback(
    rtl8367c_phy_power_set_fn set_power, void *context,
    int *rollback_status)
{
    int status;
    int quiesce_status;

    if (rollback_status)
        *rollback_status = 0;
    if (!set_power)
        return -1;

    status = set_power(context, 1);
    if (status == 0)
        return 0;

    quiesce_status = set_power(context, 0);
    if (rollback_status)
        *rollback_status = quiesce_status;

    return status;
}

#endif /* RTL8367C_PHY_POWER_POLICY_H */
