#ifndef UDPXY_PACKET_REGISTRY_POLICY_H
#define UDPXY_PACKET_REGISTRY_POLICY_H

#include <errno.h>
#include <stddef.h>

/*
 * Calculate safe capacity for a full scattered RTP packet registry. The
 * production field is signed int32_t, and element_size protects allocation
 * multiplication on both 32-bit and 64-bit targets.
 */
static inline int
udpxy_packet_registry_next_capacity(size_t current_capacity,
                                    size_t packet_count,
                                    size_t element_size,
                                    size_t max_capacity,
                                    size_t *next_capacity)
{
    size_t required;
    size_t candidate;

    if( !next_capacity || !current_capacity || !element_size ||
        !max_capacity || current_capacity > max_capacity ||
        packet_count < current_capacity ) {
        errno = EINVAL;
        return 0;
    }

    if( packet_count >= max_capacity ||
        packet_count == (size_t)-1 ) {
        errno = EOVERFLOW;
        return 0;
    }

    required = packet_count + 1U;
    if( current_capacity > max_capacity / 2U )
        candidate = max_capacity;
    else
        candidate = current_capacity * 2U;

    if( candidate < required )
        candidate = required;

    if( candidate <= current_capacity || candidate > max_capacity ||
        candidate > ((size_t)-1) / element_size ) {
        errno = EOVERFLOW;
        return 0;
    }

    *next_capacity = candidate;
    return 1;
}

#endif /* UDPXY_PACKET_REGISTRY_POLICY_H */
