#ifndef SWITCH_STATUS_POLICY_H
#define SWITCH_STATUS_POLICY_H

#include <errno.h>
#include <limits.h>
#include <stdint.h>
#include <stddef.h>

/*
 * The switch ABI packs a command in the low command_bits and an argument
 * above it. Reject values that would be silently truncated by the shift.
 */
static inline int
switch_status_pack_ioctl_command(unsigned int command, unsigned int parameter,
                                 unsigned int command_bits,
                                 unsigned int *packed_command)
{
    unsigned int command_mask;

    if (!packed_command || command_bits == 0 ||
        command_bits >= sizeof(unsigned int) * CHAR_BIT)
        return EINVAL;
    if (parameter > (UINT_MAX >> command_bits))
        return ERANGE;

    command_mask = (1U << command_bits) - 1U;
    *packed_command = (command & command_mask) |
                      (parameter << command_bits);
    return 0;
}

/*
 * Switch ioctl wrappers use zero for success and positive errno values for
 * open/ioctl/close failures. The rstats caller uses the usual negative-error
 * convention, so normalize errors before returning and publish counters only
 * after a completely successful request.
 */
static inline int
switch_status_publish_port_bytes(int ioctl_result, uint64_t received,
                                 uint64_t transmitted, uint64_t *rx,
                                 uint64_t *tx)
{
    if (!rx || !tx)
        return -EINVAL;

    if (ioctl_result != 0)
        return (ioctl_result > 0) ? -ioctl_result : ioctl_result;

    *rx = received;
    *tx = transmitted;
    return 0;
}

/*
 * The public WAN-PVID getter returns the VLAN ID on success and a negative
 * errno on device/open/ioctl/close failure. Do not turn a failed read into
 * the caller's plausible default VLAN ID.
 */
static inline int
switch_status_read_vlan_pvid(int ioctl_result, unsigned int pvid)
{
    if (ioctl_result != 0)
        return (ioctl_result > 0) ? -ioctl_result : ioctl_result;

    return (int)pvid;
}


/*
 * Link-change notifications are a hint to refresh the sampled WAN/LAN state.
 * A failed notification read must trigger a refresh, and any failed sample
 * keeps the refresh pending so a transient switch ioctl error cannot leave
 * detect_link with stale state until some unrelated future link transition.
 */
/* Resolve an explicit VLAN ID or a validated switch PVID fallback. */
static inline int
switch_status_resolve_vlan_vid(int configured_vid, int configured_valid,
                               int pvid_result, int pvid_valid,
                               int *resolved_vid)
{
    if (!resolved_vid)
        return -EINVAL;
    if (configured_valid) {
        *resolved_vid = configured_vid;
        return 0;
    }
    if (pvid_result < 0)
        return pvid_result;
    if (!pvid_valid)
        return -EINVAL;
    *resolved_vid = pvid_result;
    return 0;
}

/* A failed PVID sample is not a VLAN change and must not trigger a WAN restart. */
static inline int
switch_status_vlan_pvid_changed(int previous_result, int current_result)
{
    return (previous_result >= 0 && current_result >= 0 &&
            previous_result != current_result);
}

/* After VLAN mutation, unknown PVID state requires conservative WAN reconciliation. */
static inline int
switch_status_vlan_pvid_restart_required(int previous_result, int current_result)
{
    return (previous_result < 0 || current_result < 0 ||
            switch_status_vlan_pvid_changed(previous_result, current_result));
}

/* Return the first failed sample from a WAN-PVID comparison. */
static inline int
switch_status_vlan_pvid_read_error(int previous_result, int current_result)
{
    if (previous_result < 0)
        return previous_result;
    if (current_result < 0)
        return current_result;
    return 0;
}


static inline int
switch_status_link_refresh_required(int initialized, int retry_pending,
                                    int changed_result,
                                    unsigned int link_changed)
{
    return (!initialized || retry_pending ||
            changed_result != 0 || link_changed != 0);
}

static inline int
switch_status_link_refresh_failed(int changed_result, int wan_result,
                                  int lan_result)
{
    return (changed_result != 0 || wan_result < 0 || lan_result != 0);
}

/*
 * Do not send caller-controlled port identifiers to switch ioctl handlers
 * until they have been matched against the backend's supported UAPI ports.
 */
static inline int
switch_status_port_id_is_supported(unsigned int port_id,
                                   const unsigned int *supported_ports,
                                   size_t supported_port_count)
{
    size_t i;

    if (!supported_ports || supported_port_count == 0U)
        return 0;
    for (i = 0; i < supported_port_count; ++i) {
        if (supported_ports[i] == port_id)
            return 1;
    }
    return 0;
}


/*
 * Build the static IGMP router-port mask for a backend with a bounded port
 * index range. -1 explicitly disables the static port; invalid configuration
 * must not silently clear the hardware mask and report success.
 */
static inline int
switch_status_igmp_static_port_mask(int static_port, unsigned int max_port,
                                    unsigned int *ports_mask)
{
    const unsigned int word_bits =
        (unsigned int)(sizeof(unsigned int) * CHAR_BIT);

    if (!ports_mask || max_port >= word_bits)
        return EINVAL;
    if (static_port == -1) {
        *ports_mask = 0;
        return 0;
    }
    if (static_port < 0)
        return EINVAL;
    if ((unsigned int)static_port > max_port)
        return ERANGE;

    *ports_mask = 1U << (unsigned int)static_port;
    return 0;
}


#endif /* SWITCH_STATUS_POLICY_H */
