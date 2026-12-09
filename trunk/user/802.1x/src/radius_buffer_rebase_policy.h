#ifndef RADIUS_BUFFER_REBASE_POLICY_H
#define RADIUS_BUFFER_REBASE_POLICY_H

#include <stddef.h>

/*
 * The pointer passed to radius_buffer_pointer_offset() must refer to an
 * object inside the same allocated buffer. Capture its offset before realloc,
 * then rebuild the pointer from the returned allocation.
 */
static inline int
radius_buffer_pointer_offset(const unsigned char *buffer, size_t used,
                             const unsigned char *pointer, size_t object_size,
                             size_t *offset)
{
	ptrdiff_t displacement;

	if (buffer == NULL || pointer == NULL || offset == NULL ||
	    object_size == 0 || used < object_size)
		return 0;

	displacement = pointer - buffer;
	if (displacement < 0 || (size_t)displacement > used - object_size)
		return 0;

	*offset = (size_t)displacement;
	return 1;
}

static inline unsigned char *
radius_buffer_pointer_rebase(unsigned char *buffer, size_t offset)
{
	return buffer + offset;
}

#endif /* RADIUS_BUFFER_REBASE_POLICY_H */
