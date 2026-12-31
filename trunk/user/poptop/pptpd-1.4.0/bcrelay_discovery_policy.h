#ifndef BCRELAY_DISCOVERY_POLICY_H
#define BCRELAY_DISCOVERY_POLICY_H

#include <arpa/inet.h>
#include <errno.h>
#include <net/if.h>
#include <netinet/in.h>
#include <stddef.h>
#include <string.h>

#define BCRELAY_DISCOVERY_MAX_INTERFACES 255

/*
 * Parse the documented ipsecN:a.b.c.255 form without permissive regex dots
 * or a nullable DNS hostent. The endpoint is returned in network byte order.
 */
static inline int bcrelay_parse_ipsec_option(const char *option,
                                              char *interface_name,
                                              size_t interface_name_size,
                                              struct in_addr *broadcast)
{
    const char *colon;
    const char *digit;
    size_t name_length;
    struct in_addr parsed;

    if (option == NULL || interface_name == NULL || broadcast == NULL)
        return 0;
    if (strncmp(option, "ipsec", 5) != 0)
        return 0;

    colon = strchr(option, ':');
    if (colon == NULL)
        return 0;
    name_length = (size_t)(colon - option);
    if (name_length <= 5 || name_length >= IFNAMSIZ ||
        name_length >= interface_name_size)
        return 0;

    for (digit = option + 5; digit < colon; ++digit) {
        if (*digit < '0' || *digit > '9')
            return 0;
    }

    if (inet_pton(AF_INET, colon + 1, &parsed) != 1)
        return 0;
    if ((ntohl(parsed.s_addr) & 0xffU) != 255U)
        return 0;

    memcpy(interface_name, option, name_length);
    interface_name[name_length] = '\0';
    *broadcast = parsed;
    return 1;
}

/*
 * Bounded EINTR retry budget for interface discovery operations. Eight retries
 * allow normal signal delivery without making a broken driver loop forever.
 */
#define BCRELAY_DISCOVERY_MAX_EINTR_RETRIES 8U

/*
 * A failed interface bind leaves a deliberate -1 socket sentinel. File
 * descriptor zero is valid and must not be mistaken for an inactive socket.
 */
static inline int
bcrelay_packet_socket_is_active(int socket_fd)
{
    return socket_fd >= 0;
}


static inline int
bcrelay_discovery_should_retry_eintr(int error_number, unsigned int retries)
{
    return error_number == EINTR &&
           retries < BCRELAY_DISCOVERY_MAX_EINTR_RETRIES;
}

/*
 * Interface enumeration races with network-manager/PPP state changes. Treat
 * disappearance, link-down and not-yet-configured IPv4 addresses as a retry
 * on the next discovery cycle; unexpected ioctl failures remain fatal.
 */
static inline int
bcrelay_discovery_ioctl_error_is_transient(int error_number)
{
    return error_number == ENODEV || error_number == ENXIO ||
           error_number == ENETDOWN || error_number == EADDRNOTAVAIL;
}

/*
 * The explicit IPsec endpoint's broadcast overrides the general interface
 * regex, even when the caller's outgoing pattern also matches that device.
 */
static inline int
bcrelay_is_explicit_ipsec_interface(const char *candidate,
                                    const char *configured_name)
{
    return candidate != NULL && configured_name != NULL &&
           configured_name[0] != '\0' &&
           strcmp(candidate, configured_name) == 0;
}

/* SIOCGIFCONF reports the captured byte count in ifc_len. */
static inline int bcrelay_ifconf_result_valid(int ioctl_result,
                                               int returned_length,
                                               size_t capacity,
                                               size_t entry_size)
{
    if (ioctl_result < 0 || returned_length < 0 || entry_size == 0)
        return 0;
    if ((size_t)returned_length > capacity)
        return 0;
    if ((size_t)returned_length % entry_size != 0)
        return 0;
    return 1;
}

/*
 * SIOCGIFCONF may silently truncate a full result buffer. Callers reserve one
 * guard ifreq beyond the supported inventory and reject that extra record.
 */
static inline int
bcrelay_ifconf_result_within_limit(int returned_length, size_t entry_size)
{
    size_t entry_count;

    if (returned_length < 0 || entry_size == 0 ||
        (size_t)returned_length % entry_size != 0)
        return 0;
    entry_count = (size_t)returned_length / entry_size;
    return entry_count <= (size_t)BCRELAY_DISCOVERY_MAX_INTERFACES;
}

#endif
