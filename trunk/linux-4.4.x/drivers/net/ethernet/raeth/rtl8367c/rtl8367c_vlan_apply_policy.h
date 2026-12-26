#ifndef RTL8367C_VLAN_APPLY_POLICY_H
#define RTL8367C_VLAN_APPLY_POLICY_H

typedef int (*rtl8367c_vlan_clear_fn)(void *context, unsigned int vid);
typedef int (*rtl8367c_vlan_pvid_fn)(void *context, unsigned int port,
                                    unsigned int vid);
typedef int (*rtl8367c_vlan_publish_fn)(void *context, unsigned int vid);

/*
 * Apply clear -> selected-port PVID updates -> final membership publication.
 * Stop on the first failed hardware operation and return its exact status.
 */
static inline int
rtl8367c_vlan_apply_status(unsigned int vid, unsigned int port_map,
                           unsigned int external_port0, void *context,
                           rtl8367c_vlan_clear_fn clear_vlan,
                           rtl8367c_vlan_pvid_fn set_pvid,
                           rtl8367c_vlan_publish_fn publish_vlan)
{
    unsigned int logical_port;
    unsigned int physical_port;
    int status;

    if (!clear_vlan || !set_pvid || !publish_vlan)
        return -1;

    status = clear_vlan(context, vid);
    if (status != 0)
        return status;

    for (logical_port = 0; logical_port < 7U; ++logical_port) {
        if (!(port_map & (1U << logical_port)))
            continue;
        if (logical_port < 5U)
            physical_port = logical_port;
        else
            physical_port = external_port0 + logical_port - 5U;

        status = set_pvid(context, physical_port, vid);
        if (status != 0)
            return status;
    }

    return publish_vlan(context, vid);
}

#endif /* RTL8367C_VLAN_APPLY_POLICY_H */
