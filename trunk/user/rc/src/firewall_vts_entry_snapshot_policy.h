#ifndef PADAVAN_FIREWALL_VTS_ENTRY_SNAPSHOT_POLICY_H
#define PADAVAN_FIREWALL_VTS_ENTRY_SNAPSHOT_POLICY_H
#include <arpa/inet.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include "firewall_remote_listener_snapshot_policy.h"
#include "firewall_vts_lport_policy.h"
#define FIREWALL_VTS_ENTRY_MAX 64
#define FIREWALL_VTS_ENTRY_IP_SIZE 16
#define FIREWALL_VTS_ENTRY_SOURCE_SIZE 20
#define FIREWALL_VTS_ENTRY_PORT_SIZE 32
#define FIREWALL_VTS_ENTRY_NUMBER_SIZE 16
enum firewall_vts_entry_protocol {
    FIREWALL_VTS_ENTRY_TCP = 0,
    FIREWALL_VTS_ENTRY_UDP,
    FIREWALL_VTS_ENTRY_BOTH,
    FIREWALL_VTS_ENTRY_OTHER
};
struct firewall_vts_entry {
    int active;
    int protocol;
    int has_translation_port;
    char destination[FIREWALL_VTS_ENTRY_IP_SIZE];
    char source_range[FIREWALL_VTS_ENTRY_SOURCE_SIZE];
    char external_port[FIREWALL_VTS_ENTRY_PORT_SIZE];
    char ip_protocol[FIREWALL_VTS_ENTRY_NUMBER_SIZE];
    char translated_port[FIREWALL_VTS_ENTRY_NUMBER_SIZE];
};
struct firewall_vts_entry_snapshot {
    int entry_count;
    struct firewall_vts_entry entries[FIREWALL_VTS_ENTRY_MAX];
};

/* Match legacy iprange_ex_conv(), including trailing-octet wildcard syntax. */
static inline int
firewall_vts_entry_source_range_parse(const char *value,
                                      char *range, size_t range_size)
{
    char start_ip[16];
    struct in_addr address;
    size_t length;
    int i, output = 0, mask = 32, wildcard_seen = 0, valid = 1;
    if (!value || !range || range_size == 0)
        return 0;
    range[0] = '\0';
    length = strlen(value);
    if (length == 0)
        return 1;
    if (length >= sizeof(start_ip))
        return 0;
    for (i = 0; i < (int)length; ++i) {
        char c = value[i];
        if (c == '*') {
            if ((i > 0 && value[i - 1] != '.') ||
                (i + 1 < (int)length && value[i + 1] != '.')) {
                valid = 0;
                break;
            }
            wildcard_seen = 1;
            mask -= 8;
            start_ip[output++] = '0';
        } else if (c == '.') {
            start_ip[output++] = c;
        } else if (c >= '0' && c <= '9' && !wildcard_seen) {
            start_ip[output++] = c;
        } else {
            valid = 0;
            break;
        }
    }
    start_ip[output] = '\0';
    if (!valid || mask < 0 || inet_pton(AF_INET, start_ip, &address) != 1)
        return 0;
    if (mask == 32) {
        size_t n = strlen(start_ip);
        if (n >= range_size)
            return 0;
        memcpy(range, start_ip, n + 1);
    } else if (mask > 0) {
        int n = snprintf(range, range_size, "%s/%d", start_ip, mask);
        if (n < 0 || (size_t)n >= range_size) {
            range[0] = '\0';
            return 0;
        }
    }
    /* Four wildcards historically produce an empty source qualifier. */
    return 1;
}
static inline int
firewall_vts_entry_ipv4_is_safe(const char *value)
{
    struct in_addr address;
    return value && inet_pton(AF_INET, value, &address) == 1;
}
static inline int
firewall_vts_entry_decimal_is_safe(const char *value,
                                   unsigned int minimum,
                                   unsigned int maximum)
{
    const unsigned char *p = (const unsigned char *)value;
    unsigned int number = 0;
    if (!p || !*p)
        return 0;
    for (; *p; ++p) {
        unsigned int digit;
        if (*p < '0' || *p > '9')
            return 0;
        digit = (unsigned int)(*p - '0');
        if (digit > maximum || number > (maximum - digit) / 10U)
            return 0;
        number = number * 10U + digit;
    }
    return number >= minimum;
}
static inline int
firewall_vts_entry_port_number_is_safe(const char *value)
{
    return firewall_vts_entry_decimal_is_safe(value, 1U, 65535U);
}
static inline int
firewall_vts_entry_ip_protocol_is_safe(const char *value)
{
    return firewall_vts_entry_decimal_is_safe(value, 0U, 255U);
}
static inline int
firewall_vts_entry_port_range_is_safe(const char *value)
{
    const char *separator;
    unsigned int first, last;
    char first_port[FIREWALL_VTS_ENTRY_PORT_SIZE];
    size_t first_length;
    if (!value || !value[0])
        return 0;
    separator = strchr(value, ':');
    if (!separator)
        return firewall_vts_entry_port_number_is_safe(value);
    if (strchr(separator + 1, ':'))
        return 0;
    first_length = (size_t)(separator - value);
    if (first_length == 0 || first_length >= sizeof(first_port))
        return 0;
    memcpy(first_port, value, first_length);
    first_port[first_length] = '\0';
    if (!firewall_vts_entry_port_number_is_safe(first_port) ||
        !firewall_vts_entry_port_number_is_safe(separator + 1))
        return 0;
    first = (unsigned int)strtoul(first_port, NULL, 10);
    last = (unsigned int)strtoul(separator + 1, NULL, 10);
    return first <= last;
}
static inline int
firewall_vts_entry_protocol_parse(const char *value)
{
    if (value && !strcasecmp(value, "Both"))
        return FIREWALL_VTS_ENTRY_BOTH;
    if (value && !strcasecmp(value, "UDP"))
        return FIREWALL_VTS_ENTRY_UDP;
    if (value && !strcasecmp(value, "OTHER"))
        return FIREWALL_VTS_ENTRY_OTHER;
    /* Missing and unrecognized legacy protocol values default to TCP. */
    return FIREWALL_VTS_ENTRY_TCP;
}
static inline int
firewall_vts_entry_read_indexed_value(
    firewall_remote_listener_get_fn get_value, void *context,
    const char *prefix, int index, const char **value, int *present)
{
    char key[64];
    char *raw_value = NULL;
    int written, api_result, saved_errno, status;
    if (!get_value || !prefix || !prefix[0] || index < 0 || !value)
        return EINVAL;
    written = snprintf(key, sizeof(key), "%s%d", prefix, index);
    if (written < 0 || (size_t)written >= sizeof(key))
        return ERANGE;
    errno = 0;
    api_result = get_value(context, key, &raw_value);
    saved_errno = errno;
    status = firewall_remote_listener_read_status(api_result, saved_errno, raw_value);
    if (status != 0)
        return status;
    if (present)
        *present = (api_result == 1);
    *value = api_result == 0 ? "" : raw_value;
    return 0;
}
static inline int
firewall_vts_entry_snapshot_read(
    firewall_remote_listener_transaction_fn begin_transaction,
    firewall_remote_listener_get_fn get_value,
    firewall_remote_listener_transaction_fn end_transaction,
    void *context, int settings_available, int expected_enabled, int entry_count,
    struct firewall_vts_entry_snapshot *snapshot)
{
    struct firewall_vts_entry_snapshot candidate;
    int api_result, saved_errno, status, end_status, i;
    if (!snapshot)
        return EINVAL;
    memset(snapshot, 0, sizeof(*snapshot));
    if (!begin_transaction || !get_value || !end_transaction ||
        (settings_available != 0 && settings_available != 1) ||
        (expected_enabled != 0 && expected_enabled != 1) ||
        entry_count < 0 || entry_count > FIREWALL_VTS_ENTRY_MAX ||
        (!settings_available && (expected_enabled || entry_count != 0)) ||
        (!expected_enabled && entry_count != 0))
        return EINVAL;

    memset(&candidate, 0, sizeof(candidate));
    /* VTS is not consumed when NAT is disabled; do not read dormant keys. */
    if (!settings_available)
        return 0;

    errno = 0;
    api_result = begin_transaction(context);
    saved_errno = errno;
    status = firewall_remote_listener_write_status(api_result, saved_errno);
    if (status != 0) {
        errno = status;
        return status;
    }

    /*
     * The enabled/count tuple was read immediately before this transaction.
     * Revalidate it here so all indexed rows and their count share one NVRAM
     * generation. A concurrent UI update aborts this firewall rebuild.
     */
    {
        int actual_enabled = 0;
        int actual_count = 0;

        status = firewall_remote_listener_read_enabled(
            get_value, context, "vts_enable_x", &actual_enabled);
        if (status == 0 && actual_enabled != expected_enabled)
            status = EAGAIN;
        if (status == 0 && actual_enabled) {
            status = firewall_remote_listener_read_integer(
                get_value, context, "vts_num_x", 0, &actual_count);
            if (status == 0 &&
                (actual_count < 0 || actual_count > FIREWALL_VTS_ENTRY_MAX))
                status = ERANGE;
            if (status == 0 && actual_count != entry_count)
                status = EAGAIN;
            if (status == 0)
                candidate.entry_count = actual_count;
        }
    }

    for (i = 0; i < candidate.entry_count && status == 0; ++i) {
        struct firewall_vts_entry *entry = &candidate.entries[i];
        const char *value = NULL;
        size_t length;
        int present = 0, has_translation = 0;
        int external_port_oversized = 0;

        /* Invalid/missing destination skips the row before dependent reads. */
        status = firewall_vts_entry_read_indexed_value(
            get_value, context, "vts_ipaddr_x", i, &value, NULL);
        if (status != 0)
            break;
        length = strlen(value);
        if (length >= sizeof(entry->destination) ||
            !firewall_vts_entry_ipv4_is_safe(value))
            continue;
        memcpy(entry->destination, value, length + 1);

        /* Malformed optional source ranges skip a row; NVRAM failures abort. */
        status = firewall_vts_entry_read_indexed_value(
            get_value, context, "vts_srcip_x", i, &value, NULL);
        if (status != 0)
            break;
        if (!firewall_vts_entry_source_range_parse(
                value, entry->source_range, sizeof(entry->source_range)))
            continue;

        status = firewall_vts_entry_read_indexed_value(
            get_value, context, "vts_proto_x", i, &value, NULL);
        if (status != 0)
            break;
        entry->protocol = firewall_vts_entry_protocol_parse(value);

        /* External port is always read; OTHER does not consume its content. */
        status = firewall_vts_entry_read_indexed_value(
            get_value, context, "vts_port_x", i, &value, NULL);
        if (status != 0)
            break;
        length = strlen(value);
        external_port_oversized = length >= sizeof(entry->external_port);

        if (entry->protocol == FIREWALL_VTS_ENTRY_OTHER) {
            status = firewall_vts_entry_read_indexed_value(
                get_value, context, "vts_protono_x", i, &value, NULL);
            if (status != 0)
                break;
            length = strlen(value);
            if (length >= sizeof(entry->ip_protocol))
                continue;
            memcpy(entry->ip_protocol, value, length + 1);
            if (!firewall_vts_entry_ip_protocol_is_safe(entry->ip_protocol))
                continue;
        } else {
            if (!external_port_oversized)
                memcpy(entry->external_port, value, length + 1);

            status = firewall_vts_entry_read_indexed_value(
                get_value, context, "vts_lport_x", i, &value, &present);
            if (status != 0)
                break;
            status = firewall_vts_lport_read_status(0, present, value, &has_translation);
            if (status != 0)
                break;
            if (has_translation) {
                length = strlen(value);
                if (length >= sizeof(entry->translated_port))
                    continue;
                memcpy(entry->translated_port, value, length + 1);
                if (!firewall_vts_entry_port_number_is_safe(entry->translated_port))
                    continue;
                entry->has_translation_port = 1;
            }
            if (external_port_oversized ||
                !firewall_vts_entry_port_range_is_safe(entry->external_port))
                continue;
        }
        entry->active = 1;
    }

    errno = 0;
    api_result = end_transaction(context);
    saved_errno = errno;
    end_status = firewall_remote_listener_write_status(api_result, saved_errno);
    if (status == 0)
        status = end_status;
    if (status != 0) {
        memset(snapshot, 0, sizeof(*snapshot));
        errno = status;
        return status;
    }
    *snapshot = candidate;
    return 0;
}
#endif
