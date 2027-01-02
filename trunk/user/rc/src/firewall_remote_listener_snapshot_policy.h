#ifndef PADAVAN_FIREWALL_REMOTE_LISTENER_SNAPSHOT_POLICY_H
#define PADAVAN_FIREWALL_REMOTE_LISTENER_SNAPSHOT_POLICY_H

#include <ctype.h>
#include <errno.h>
#include <limits.h>
#include <stdlib.h>
#include <string.h>

typedef int (*firewall_remote_listener_transaction_fn)(void *context);
typedef int (*firewall_remote_listener_get_fn)(void *context,
                                               const char *name,
                                               char **value);

static inline int
firewall_remote_listener_read_status(int api_result, int saved_errno,
                                     const char *value)
{
    if (api_result < 0)
        return saved_errno > 0 ? saved_errno : EIO;
    if (api_result == 0)
        return value ? EIO : 0;
    if (api_result != 1 || !value)
        return EIO;
    return 0;
}

static inline int
firewall_remote_listener_write_status(int api_result, int saved_errno)
{
    if (api_result == 0)
        return 0;
    return saved_errno > 0 ? saved_errno : EIO;
}

struct firewall_remote_listener_snapshot {
    int firewall_enabled;
    int http_proto;
    int misc_http_enabled;
    int misc_http_port;
    int http_lan_port;
    int https_wopen;
    int https_wport;
    int https_lport;
    int sshd_enabled;
    int sshd_wopen;
    int sshd_wport;
    int ftpd_enabled;
    int ftpd_wopen;
    int ftpd_wport;
    int udpxy_enabled;
    int udpxy_wopen;
    int udpxy_port;
    int udpxy_wport;
};

static inline int
firewall_remote_listener_read_enabled(
    firewall_remote_listener_get_fn get_value, void *context,
    const char *name, int *enabled)
{
    char *value = NULL;
    int api_result, saved_errno, status;

    errno = 0;
    api_result = get_value(context, name, &value);
    saved_errno = errno;
    status = firewall_remote_listener_read_status(
        api_result, saved_errno, value);

    if (status != 0)
        return status;
    *enabled = api_result == 1 && strcmp(value, "1") == 0;
    return 0;
}

static inline int
firewall_remote_listener_read_not_zero(
    firewall_remote_listener_get_fn get_value, void *context,
    const char *name, int missing_enabled, int *enabled)
{
    char *value = NULL;
    int api_result, saved_errno, status;

    errno = 0;
    api_result = get_value(context, name, &value);
    saved_errno = errno;
    status = firewall_remote_listener_read_status(
        api_result, saved_errno, value);

    if (status != 0)
        return status;
    *enabled = api_result == 0 ? (missing_enabled != 0) :
        (strcmp(value, "0") != 0);
    return 0;
}

/*
 * sshd_enable is a mode selector (0=off, 1=Dropbear, 2=OpenSSH), not a
 * generic nonzero flag. Preserve the firewall's legacy missing-key default,
 * but reject malformed explicit values instead of opening an SSH rule for a
 * mode that the daemon lifecycle itself refuses to start.
 */
static inline int
firewall_remote_listener_read_sshd_enabled(
    firewall_remote_listener_get_fn get_value, void *context,
    const char *name, int *enabled)
{
    char *value = NULL;
    char *end;
    const char *cursor;
    long mode;
    int api_result, saved_errno, status;

    if (!enabled)
        return EINVAL;

    errno = 0;
    api_result = get_value(context, name, &value);
    saved_errno = errno;
    status = firewall_remote_listener_read_status(
        api_result, saved_errno, value);
    if (status != 0)
        return status;

    /* Existing firmware configurations may not have this selector yet. */
    if (api_result == 0) {
        *enabled = 1;
        return 0;
    }

    cursor = value;
    while (*cursor && isspace((unsigned char)*cursor))
        ++cursor;
    if (!*cursor) {
        *enabled = 0;
        return 0;
    }

    errno = 0;
    mode = strtol(cursor, &end, 10);
    if (end == cursor)
        return EINVAL;
    if (errno == ERANGE)
        return ERANGE;
    if (errno != 0)
        return errno;
    while (*end && isspace((unsigned char)*end))
        ++end;
    if (*end || mode < 0 || mode > 2)
        return EINVAL;

    *enabled = mode != 0;
    return 0;
}

static inline int
firewall_remote_listener_read_integer(
    firewall_remote_listener_get_fn get_value, void *context,
    const char *name, int missing_value, int *number)
{
    char *value = NULL;
    char *end;
    long parsed;
    int api_result, saved_errno, status;

    errno = 0;
    api_result = get_value(context, name, &value);
    saved_errno = errno;
    status = firewall_remote_listener_read_status(
        api_result, saved_errno, value);

    if (!number)
        return EINVAL;
    if (status != 0)
        return status;
    if (api_result == 0) {
        *number = missing_value;
        return 0;
    }
    if (!value[0])
        return EIO;
    errno = 0;
    parsed = strtol(value, &end, 10);
    if (errno == ERANGE || parsed < INT_MIN || parsed > INT_MAX)
        return ERANGE;
    if (errno != 0)
        return errno;
    if (end == value || *end != '\0')
        return EINVAL;
    *number = (int)parsed;
    return 0;
}

/*
 * HTTP, HTTPS, SSH, FTP and UDPXY each contribute both NAT DNAT and filter
 * INPUT rules. Capture their gates and ports together before either table is
 * staged so a settings update cannot split the two tables across generations.
 */
static inline int
firewall_remote_listener_snapshot_read(
    firewall_remote_listener_transaction_fn begin_transaction,
    firewall_remote_listener_get_fn get_value,
    firewall_remote_listener_transaction_fn end_transaction,
    void *context,
    struct firewall_remote_listener_snapshot *snapshot)
{
    struct firewall_remote_listener_snapshot candidate;
    int api_result, saved_errno, status, end_status;

    if (!snapshot)
        return EINVAL;
    memset(snapshot, 0, sizeof(*snapshot));
    if (!begin_transaction || !get_value || !end_transaction)
        return EINVAL;

    memset(&candidate, 0, sizeof(candidate));
    candidate.sshd_enabled = 1;
    candidate.ftpd_enabled = 1;

    errno = 0;
    api_result = begin_transaction(context);
    saved_errno = errno;
    status = firewall_remote_listener_write_status(api_result, saved_errno);
    if (status != 0) {
        errno = status;
        return status;
    }

    status = firewall_remote_listener_read_enabled(
        get_value, context, "fw_enable_x", &candidate.firewall_enabled);
#if defined (APP_SSHD)
    if (status == 0)
        status = firewall_remote_listener_read_sshd_enabled(
            get_value, context, "sshd_enable", &candidate.sshd_enabled);
#endif
#if defined (APP_FTPD)
    if (status == 0)
        status = firewall_remote_listener_read_not_zero(
            get_value, context, "enable_ftp", 1,
            &candidate.ftpd_enabled);
#endif
    /* The filter table and rp_filter policy both use nvram_invmatch("0"). */
    if (status == 0)
        status = firewall_remote_listener_read_not_zero(
            get_value, context, "udpxy_enable_x", 1,
            &candidate.udpxy_enabled);

    if (status == 0 && candidate.firewall_enabled) {
#if defined (SUPPORT_HTTPS)
        status = firewall_remote_listener_read_integer(
            get_value, context, "http_proto", 0,
            &candidate.http_proto);
#endif
        if (status == 0 &&
            (candidate.http_proto == 0 || candidate.http_proto == 2)) {
            status = firewall_remote_listener_read_enabled(
                get_value, context, "misc_http_x",
                &candidate.misc_http_enabled);
            if (status == 0 && candidate.misc_http_enabled)
                status = firewall_remote_listener_read_integer(
                    get_value, context, "misc_httpport_x", 0,
                    &candidate.misc_http_port);
            if (status == 0 && candidate.misc_http_enabled)
                status = firewall_remote_listener_read_integer(
                    get_value, context, "http_lanport", 0,
                    &candidate.http_lan_port);
        }
#if defined (SUPPORT_HTTPS)
        if (status == 0 &&
            (candidate.http_proto == 1 || candidate.http_proto == 2)) {
            status = firewall_remote_listener_read_enabled(
                get_value, context, "https_wopen",
                &candidate.https_wopen);
            if (status == 0 && candidate.https_wopen)
                status = firewall_remote_listener_read_integer(
                    get_value, context, "https_wport", 0,
                    &candidate.https_wport);
            if (status == 0 && candidate.https_wopen)
                status = firewall_remote_listener_read_integer(
                    get_value, context, "https_lport", 0,
                    &candidate.https_lport);
        }
#endif
#if defined (APP_SSHD)
        if (status == 0 && candidate.sshd_enabled) {
            status = firewall_remote_listener_read_enabled(
                get_value, context, "sshd_wopen",
                &candidate.sshd_wopen);
            if (status == 0 && candidate.sshd_wopen)
                status = firewall_remote_listener_read_integer(
                    get_value, context, "sshd_wport", 0,
                    &candidate.sshd_wport);
        }
#endif
#if defined (APP_FTPD)
        if (status == 0 && candidate.ftpd_enabled) {
            status = firewall_remote_listener_read_enabled(
                get_value, context, "ftpd_wopen",
                &candidate.ftpd_wopen);
            if (status == 0 && candidate.ftpd_wopen)
                status = firewall_remote_listener_read_integer(
                    get_value, context, "ftpd_wport", 0,
                    &candidate.ftpd_wport);
        }
#endif
        if (status == 0) {
            status = firewall_remote_listener_read_enabled(
                get_value, context, "udpxy_wopen",
                &candidate.udpxy_wopen);
        }
        if (status == 0 && candidate.udpxy_wopen) {
            status = firewall_remote_listener_read_integer(
                get_value, context, "udpxy_enable_x", 0,
                &candidate.udpxy_port);
            if (status == 0 && candidate.udpxy_port >= 1024 &&
                candidate.udpxy_port <= 65535)
                status = firewall_remote_listener_read_integer(
                    get_value, context, "udpxy_wport", 0,
                    &candidate.udpxy_wport);
        }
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

#endif /* PADAVAN_FIREWALL_REMOTE_LISTENER_SNAPSHOT_POLICY_H */
