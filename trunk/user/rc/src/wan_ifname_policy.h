#ifndef WAN_IFNAME_POLICY_H
#define WAN_IFNAME_POLICY_H

#include <errno.h>
#include <stddef.h>
#include <string.h>

/*
 * Copy an NVRAM-backed network interface name only after checking both the
 * kernel-sized destination bound and the token alphabet used by config files.
 * On failure, leave a valid destination empty.
 */
static inline int
wan_ifname_copy(char *destination, size_t destination_size,
                const char *source)
{
        size_t length;
        unsigned char c;

        if (destination == NULL || destination_size == 0)
                return EINVAL;
        destination[0] = '\0';
        if (source == NULL)
                return EINVAL;

        for (length = 0; length < destination_size; ++length) {
                c = (unsigned char)source[length];
                if (c == '\0')
                        break;
                if (!((c >= 'a' && c <= 'z') ||
                      (c >= 'A' && c <= 'Z') ||
                      (c >= '0' && c <= '9') ||
                      c == '_' || c == '-' || c == '.'))
                        return EINVAL;
        }
        if (length == destination_size)
                return ENAMETOOLONG;
        /*
         * "all" and "default" are virtual sysctl selector directories, not
         * concrete interfaces. Accepting them here would route a WAN-specific
         * update into global/future-interface configuration instead.
         */
        if (strcmp(source, "all") == 0 || strcmp(source, "default") == 0)
                return EINVAL;
        if (length == 0 ||
            (length == 1 && source[0] == '.') ||
            (length == 2 && source[0] == '.' && source[1] == '.'))
                return EINVAL;

        memcpy(destination, source, length + 1);
        return 0;
}


enum wan_ifname_source {
        WAN_IFNAME_SOURCE_MANUAL = 0,
        WAN_IFNAME_SOURCE_CONFIGURED = 1,
        WAN_IFNAME_SOURCE_RAS = 2,
        WAN_IFNAME_SOURCE_PPP = 3
};

/* Resolve a WAN interface source from one coherent configuration generation. */
static inline int
wan_ifname_source_resolve(int is_usb_modem, int modem_type_status,
                          int is_ndis_modem, int is_usbnet,
                          int configured_ppp_index, int ras_ppp_unit,
                          int wan_ppp_unit, int protocol_status, int wan_proto,
                          int pppoe_proto, int pptp_proto, int l2tp_proto,
                          int *source)
{
        if (!source || (is_usb_modem != 0 && is_usb_modem != 1) ||
            (is_ndis_modem != 0 && is_ndis_modem != 1) ||
            (is_usbnet != 0 && is_usbnet != 1) ||
            ras_ppp_unit <= 0 || wan_ppp_unit <= 0)
                return EINVAL;

        *source = WAN_IFNAME_SOURCE_MANUAL;
        if (is_usb_modem) {
                if (modem_type_status != 0)
                        return modem_type_status > 0 ? modem_type_status : EIO;
                if (is_ndis_modem) {
                        if (is_usbnet)
                                *source = WAN_IFNAME_SOURCE_CONFIGURED;
                } else if (configured_ppp_index >= ras_ppp_unit) {
                        *source = WAN_IFNAME_SOURCE_CONFIGURED;
                } else {
                        *source = WAN_IFNAME_SOURCE_RAS;
                }
                return 0;
        }

        if (protocol_status != 0)
                return protocol_status > 0 ? protocol_status : EIO;
        if (wan_proto == pppoe_proto || wan_proto == pptp_proto ||
            wan_proto == l2tp_proto) {
                *source = configured_ppp_index >= wan_ppp_unit ?
                        WAN_IFNAME_SOURCE_CONFIGURED : WAN_IFNAME_SOURCE_PPP;
        }
        return 0;
}

/* Preserve read/close errors before validating a copied interface token. */
static inline int
wan_ifname_snapshot_status(int read_status, const char *value,
                           char *destination, size_t destination_size)
{
        if (destination == NULL || destination_size == 0)
                return EINVAL;
        destination[0] = '\0';
        if (read_status != 0)
                return read_status > 0 ? read_status : EIO;
        return wan_ifname_copy(destination, destination_size, value);
}

#endif /* WAN_IFNAME_POLICY_H */
