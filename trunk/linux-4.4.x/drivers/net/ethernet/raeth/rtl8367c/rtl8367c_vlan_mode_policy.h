#ifndef RTL8367C_VLAN_MODE_POLICY_H
#define RTL8367C_VLAN_MODE_POLICY_H

typedef int (*rtl8367c_vlan_mode_get_fn)(void *context, unsigned int vid);
typedef int (*rtl8367c_vlan_mode_set_fn)(void *context, unsigned int vid,
                                         unsigned int ivl_enable,
                                         unsigned int fid_msti);

/*
 * Read both VLAN entries before modifying either. Stop at the first failed
 * read/write so a failed read can never publish uninitialized stack data.
 * Mode 0 is IVL; mode 1 is SVL (VLAN 2 uses FID 1).
 */
static inline int
rtl8367c_vlan_mode_apply(unsigned int mode, void *context,
                         rtl8367c_vlan_mode_get_fn get_vlan,
                         rtl8367c_vlan_mode_set_fn set_vlan,
                         int invalid_status)
{
    unsigned int ivl_enable;
    unsigned int vlan2_fid;
    int status;

    if (mode > 1U || !get_vlan || !set_vlan)
        return invalid_status;

    ivl_enable = mode == 0U ? 1U : 0U;
    vlan2_fid = mode == 0U ? 0U : 1U;

    status = get_vlan(context, 1U);
    if (status != 0)
        return status;

    status = get_vlan(context, 2U);
    if (status != 0)
        return status;

    status = set_vlan(context, 1U, ivl_enable, 0U);
    if (status != 0)
        return status;

    return set_vlan(context, 2U, ivl_enable, vlan2_fid);
}

#endif /* RTL8367C_VLAN_MODE_POLICY_H */
