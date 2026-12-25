#ifndef VPN_CLIENT_NVRAM_POLICY_H
#define VPN_CLIENT_NVRAM_POLICY_H

#include <ctype.h>
#include <errno.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>

static inline int
vpn_client_nvram_write_status(int api_result, int saved_errno)
{
    if (api_result == 0)
        return 0;
    return saved_errno > 0 ? saved_errno : EIO;
}

static inline int
vpn_client_nvram_read_status(int api_result, int saved_errno,
                             int value_present)
{
    if ((api_result == 0 && !value_present) ||
        (api_result == 1 && value_present))
        return 0;
    if (api_result < 0)
        return saved_errno > 0 ? saved_errno : EIO;
    return EIO;
}

static inline int
vpn_client_nvram_match_status(int api_result, int saved_errno,
                              const char *value, const char *expected,
                              int default_match, int *matches)
{
    int status;

    if (!expected || !matches ||
        (default_match != 0 && default_match != 1))
        return EINVAL;
    status = vpn_client_nvram_read_status(
        api_result, saved_errno, api_result == 1 && value != NULL);
    if (status != 0)
        return status;
    *matches = api_result == 1 ? strcmp(value, expected) == 0 :
               default_match;
    return 0;
}

static inline int
vpn_client_nvram_read_int_status(int api_result, int saved_errno,
                                 const char *value, int default_value,
                                 int minimum, int maximum, int *result)
{
    const unsigned char *cursor;
    char *end;
    long parsed;

    if (!result || minimum > maximum ||
        default_value < minimum || default_value > maximum)
        return EINVAL;
    if (api_result < 0)
        return saved_errno > 0 ? saved_errno : EIO;
    if (api_result == 0) {
        *result = default_value;
        return 0;
    }
    if (api_result != 1 || !value)
        return EIO;

    cursor = (const unsigned char *)value;
    while (*cursor && isspace(*cursor))
        ++cursor;
    if (!*cursor) {
        *result = default_value;
        return 0;
    }
    if (!isdigit(*cursor))
        return EINVAL;
    while (isdigit(*cursor))
        ++cursor;
    while (*cursor && isspace(*cursor))
        ++cursor;
    if (*cursor)
        return EINVAL;

    errno = 0;
    parsed = strtol(value, &end, 10);
    if (errno == ERANGE)
        return ERANGE;
    if (end == value || parsed < minimum || parsed > maximum)
        return EINVAL;

    *result = (int)parsed;
    return 0;
}

/*
 * A resolver rebuild is safe only when the DNS marker was read successfully
 * and, when present, was cleared. Empty/absent markers still require a
 * rebuild because an earlier clear may have succeeded while publication
 * failed, leaving stale VPN upstreams in the last-known-good resolver file.
 */
static inline int
vpn_client_dns_restore_refresh_required(int snapshot_read_status,
					int snapshot_clear_status)
{
	return snapshot_read_status == 0 && snapshot_clear_status == 0;
}


enum vpn_client_dns_policy {
    VPN_CLIENT_DNS_POLICY_DISABLED = 0,
    VPN_CLIENT_DNS_POLICY_ADD_TO_CURRENT = 1,
    VPN_CLIENT_DNS_POLICY_REPLACE_CURRENT = 2
};

static inline int
vpn_client_nvram_read_dns_policy_status(int api_result, int saved_errno,
                                        const char *value, int *result)
{
    return vpn_client_nvram_read_int_status(
        api_result, saved_errno, value,
        VPN_CLIENT_DNS_POLICY_DISABLED,
        VPN_CLIENT_DNS_POLICY_DISABLED,
        VPN_CLIENT_DNS_POLICY_REPLACE_CURRENT, result);
}

static inline int
vpn_client_nvram_read_bool_status(int api_result, int saved_errno,
                                  const char *value, int default_value,
                                  int *result)
{
    const unsigned char *cursor;
    char *end;
    long parsed;

    if (!result || (default_value != 0 && default_value != 1))
        return EINVAL;
    if (api_result < 0)
        return saved_errno > 0 ? saved_errno : EIO;
    if (api_result == 0) {
        *result = default_value;
        return 0;
    }
    if (api_result != 1 || !value)
        return EIO;

    cursor = (const unsigned char *)value;
    while (*cursor && isspace(*cursor))
        ++cursor;
    if (!*cursor) {
        *result = default_value;
        return 0;
    }
    if (!isdigit(*cursor))
        return EINVAL;
    while (isdigit(*cursor))
        ++cursor;
    while (*cursor && isspace(*cursor))
        ++cursor;
    if (*cursor)
        return EINVAL;

    errno = 0;
    parsed = strtol(value, &end, 10);
    if (errno == ERANGE)
        return ERANGE;
    if (end == value || parsed < 0 || parsed > 1)
        return EINVAL;

    *result = (int)parsed;
    return 0;
}

/* NVRAM getter results are cache-backed; copy before subsequent reads. */
static inline int
vpn_client_nvram_copy_text(const char *source, char *destination,
                           size_t destination_size)
{
    size_t length;

    if (!destination || destination_size == 0)
        return EINVAL;
    if (!source)
        source = "";
    length = strlen(source);
    if (length >= destination_size) {
        destination[0] = '\0';
        return ENAMETOOLONG;
    }
    memmove(destination, source, length + 1);
    return 0;
}

/* Copy transactional text only after distinguishing absence from read error. */
static inline int
vpn_client_nvram_copy_status(int api_result, int saved_errno,
                             const char *value, char *destination,
                             size_t destination_size)
{
    int status;

    if (!destination || destination_size == 0)
        return EINVAL;
    destination[0] = '\0';
    status = vpn_client_nvram_read_status(
        api_result, saved_errno, api_result == 1 && value != NULL);
    if (status != 0)
        return status;
    return vpn_client_nvram_copy_text(
        api_result == 1 ? value : "", destination, destination_size);
}

/* Preserve safe_get_int clamping while surfacing transactional read errors. */
static inline int
vpn_client_nvram_read_clamped_int_status(int api_result, int saved_errno,
                                         const char *value, int default_value,
                                         int minimum, int maximum, int *result)
{
    const unsigned char *cursor;
    char *end;
    long parsed;

    if (!result || minimum > maximum ||
        default_value < minimum || default_value > maximum)
        return EINVAL;
    if (api_result < 0)
        return saved_errno > 0 ? saved_errno : EIO;
    if (api_result == 0) {
        *result = default_value;
        return 0;
    }
    if (api_result != 1 || !value)
        return EIO;

    cursor = (const unsigned char *)value;
    while (*cursor && isspace(*cursor))
        ++cursor;
    if (!*cursor) {
        *result = default_value;
        return 0;
    }

    errno = 0;
    parsed = strtol(value, &end, 10);
    if (errno == ERANGE)
        return ERANGE;
    if (end == value)
        return EINVAL;
    while (*end && isspace((unsigned char)*end))
        ++end;
    if (*end)
        return EINVAL;
    if (parsed < minimum)
        parsed = minimum;
    else if (parsed > maximum)
        parsed = maximum;
    *result = (int)parsed;
    return 0;
}

typedef int (*vpn_client_nvram_set_fn)(void *context, const char *name,
                                       const char *value);

struct vpn_client_nvram_value {
    const char *name;
    const char *value;
};

static inline int
vpn_client_nvram_set_required_values(
    const struct vpn_client_nvram_value *values, unsigned int count,
    vpn_client_nvram_set_fn set_value, void *context)
{
    unsigned int i;
    int status;

    if ((!values && count != 0) || !set_value)
        return EINVAL;
    for (i = 0; i < count; ++i) {
        if (!values[i].name || !values[i].name[0] || !values[i].value)
            return EINVAL;
    }
    for (i = 0; i < count; ++i) {
        status = set_value(context, values[i].name, values[i].value);
        if (status != 0)
            return status;
    }
    return 0;
}

/* Attempt all independent writes and preserve the first failure. */
static inline int
vpn_client_nvram_set_all_values(const struct vpn_client_nvram_value *values,
                                unsigned int count,
                                vpn_client_nvram_set_fn set_value,
                                void *context)
{
    unsigned int i;
    int status, first_status = 0;

    if ((!values && count != 0) || !set_value)
        return EINVAL;
    for (i = 0; i < count; ++i) {
        if (!values[i].name || !values[i].name[0] || !values[i].value)
            return EINVAL;
    }
    for (i = 0; i < count; ++i) {
        status = set_value(context, values[i].name, values[i].value);
        if (first_status == 0 && status != 0)
            first_status = status;
    }
    return first_status;
}

static inline int
vpn_client_nvram_clear_domain_snapshot(vpn_client_nvram_set_fn set_value,
                                       void *context)
{
    static const struct vpn_client_nvram_value values[] = {
        { "vpnc_dom_t", "" }
    };

    return vpn_client_nvram_set_required_values(
        values, (unsigned int)(sizeof(values) / sizeof(values[0])),
        set_value, context);
}

static inline int
vpn_client_nvram_clear_runtime_state(vpn_client_nvram_set_fn set_value,
                                     void *context)
{
    static const struct vpn_client_nvram_value values[] = {
        { "vpnc_dns_t", "" },
        { "vpnc_dom_t", "" },
        { "vpnc_state_t", "0" }
    };

    return vpn_client_nvram_set_required_values(
        values, (unsigned int)(sizeof(values) / sizeof(values[0])),
        set_value, context);
}


typedef int (*vpn_client_nvram_transaction_fn)(void *context);
typedef int (*vpn_client_nvram_get_fn)(void *context,
                                       const char *name, char **value);

struct vpn_client_nvram_snapshot_field {
    const char *name;
    char *destination;
    size_t destination_size;
};

/*
 * Read related VPN routing settings under one NVRAM lock. Cache-backed values
 * are copied before the next get; any read or close failure invalidates the
 * complete tuple so callers cannot activate routes from a mixed generation.
 */
static inline int
vpn_client_nvram_copy_snapshot(
    const struct vpn_client_nvram_snapshot_field *fields,
    unsigned int count,
    vpn_client_nvram_transaction_fn begin_transaction,
    vpn_client_nvram_get_fn get_value,
    vpn_client_nvram_transaction_fn end_transaction,
    void *context)
{
    unsigned int i;
    int api_result, saved_errno, status, end_status;

    if (!fields || count == 0 || !begin_transaction || !get_value ||
        !end_transaction)
        return EINVAL;
    for (i = 0; i < count; ++i) {
        if (!fields[i].name || !fields[i].name[0] ||
            !fields[i].destination || fields[i].destination_size == 0)
            return EINVAL;
    }
    for (i = 0; i < count; ++i)
        fields[i].destination[0] = '\0';

    errno = 0;
    api_result = begin_transaction(context);
    saved_errno = errno;
    status = vpn_client_nvram_write_status(api_result, saved_errno);
    if (status != 0)
        goto failed;

    status = 0;
    for (i = 0; i < count; ++i) {
        char *value = NULL;

        errno = 0;
        api_result = get_value(context, fields[i].name, &value);
        saved_errno = errno;
        status = vpn_client_nvram_copy_status(
            api_result, saved_errno, value,
            fields[i].destination, fields[i].destination_size);
        if (status != 0)
            break;
    }

    errno = 0;
    api_result = end_transaction(context);
    saved_errno = errno;
    end_status = vpn_client_nvram_write_status(api_result, saved_errno);
    if (status == 0)
        status = end_status;
    if (status != 0)
        goto failed;

    return 0;

failed:
    for (i = 0; i < count; ++i)
        fields[i].destination[0] = '\0';
    errno = status > 0 ? status : EIO;
    return errno;
}

#endif /* VPN_CLIENT_NVRAM_POLICY_H */
