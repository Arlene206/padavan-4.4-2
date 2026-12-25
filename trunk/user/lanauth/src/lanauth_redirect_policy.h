#ifndef LANAUTH_REDIRECT_POLICY_H
#define LANAUTH_REDIRECT_POLICY_H

#include <arpa/inet.h>
#include <errno.h>
#include <stddef.h>
#include <string.h>

/*
 * A remote gateway redirect is untrusted network input. Apply it atomically
 * only when it is exactly the length received, fits the legacy gateway
 * buffer, and is accepted by the same IPv4 parser used by opensock().
 */
static inline int
lanauth_redirect_gateway_replace(char *current_gateway, size_t current_size,
                                 const char *candidate, size_t candidate_size)
{
    char parsed_gateway[16];

    if (!current_gateway || current_size == 0 || !candidate ||
        candidate_size < 7 || candidate_size > 15 ||
        candidate_size >= current_size ||
        memchr(candidate, '\0', candidate_size) != NULL) {
        errno = EINVAL;
        return EINVAL;
    }

    memcpy(parsed_gateway, candidate, candidate_size);
    parsed_gateway[candidate_size] = '\0';
    if (inet_addr(parsed_gateway) == INADDR_NONE) {
        errno = EINVAL;
        return EINVAL;
    }

    memcpy(current_gateway, parsed_gateway, candidate_size + 1);
    return 0;
}

#endif
