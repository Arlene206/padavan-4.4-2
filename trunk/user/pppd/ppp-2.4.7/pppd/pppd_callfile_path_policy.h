#ifndef PPPD_CALLFILE_PATH_POLICY_H
#define PPPD_CALLFILE_PATH_POLICY_H

#include <errno.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>

/* Compute prefix + peer + NUL without wrapping size_t. */
static inline int
pppd_callfile_path_size(size_t prefix_length, size_t peer_length,
                        size_t *required_length)
{
    if (required_length == NULL || prefix_length == 0 || peer_length == 0) {
        errno = EINVAL;
        return -1;
    }

    if (peer_length == (size_t)-1 ||
        prefix_length > (size_t)-1 - peer_length - 1) {
        errno = EOVERFLOW;
        return -1;
    }

    *required_length = prefix_length + peer_length + 1;
    return 0;
}

/*
 * Keep nested peer names compatible, but reject every exact ".." path
 * component just as pppd's original call-file policy did.
 */
static inline int
pppd_callfile_peer_name_valid(const char *peer_name)
{
    const char *component;

    if (peer_name == NULL || peer_name[0] == '\0' || peer_name[0] == '/')
        return 0;

    component = peer_name;
    while (*component != '\0') {
        if (component[0] == '.' && component[1] == '.' &&
            (component[2] == '/' || component[2] == '\0'))
            return 0;

        while (*component != '\0' && *component != '/')
            ++component;
        if (*component == '/')
            ++component;
    }

    return 1;
}

/* Return an allocated, NUL-terminated options path or fail closed. */
static inline int
pppd_callfile_path_create(const char *prefix, const char *peer_name,
                          char **path_out)
{
    size_t prefix_length, peer_length, required_length;
    char *path;

    if (path_out == NULL) {
        errno = EINVAL;
        return -1;
    }
    *path_out = NULL;

    if (prefix == NULL || prefix[0] == '\0' ||
        !pppd_callfile_peer_name_valid(peer_name)) {
        errno = EINVAL;
        return -1;
    }

    prefix_length = strlen(prefix);
    peer_length = strlen(peer_name);
    if (pppd_callfile_path_size(prefix_length, peer_length,
                                &required_length) != 0)
        return -1;

    path = (char *)malloc(required_length);
    if (path == NULL)
        return -1;

    memcpy(path, prefix, prefix_length);
    memcpy(path + prefix_length, peer_name, peer_length);
    path[required_length - 1] = '\0';

    *path_out = path;
    return 0;
}

#endif /* PPPD_CALLFILE_PATH_POLICY_H */
