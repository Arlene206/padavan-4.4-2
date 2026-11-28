#ifndef UQMI_RESPONSE_ARENA_POLICY_H
#define UQMI_RESPONSE_ARENA_POLICY_H
#include <stddef.h>

/* Reserve a byte range without overflowing used + length. */
static inline int
uqmi_qmi_response_arena_reserve(size_t capacity, size_t used, size_t length,
                                size_t *offset, size_t *next_used)
{
        if (!offset || !next_used || used > capacity || length > capacity - used)
                return -1;
        *offset = used;
        *next_used = used + length;
        return 0;
}

/* Validate count * element_size against remaining capacity before multiplying. */
static inline int
uqmi_qmi_response_arena_reserve_array(size_t capacity, size_t used,
                                      size_t count, size_t element_size,
                                      size_t *offset, size_t *next_used)
{
        if (used > capacity || (!element_size && count))
                return -1;
        if (element_size && count > (capacity - used) / element_size)
                return -1;
        return uqmi_qmi_response_arena_reserve(capacity, used,
                                                count * element_size,
                                                offset, next_used);
}
#endif /* UQMI_RESPONSE_ARENA_POLICY_H */
