#ifndef RADIUS_BUFFER_REBASE_POLICY_H
#define RADIUS_BUFFER_REBASE_POLICY_H

#include <stddef.h>
#include <stdint.h>

/*
 * Capture an attribute's address offset before realloc, then rebuild its
 * pointer from the returned allocation. Integer address comparisons avoid
 * subtracting pointers unless they are known to belong to the same object.
 */
static inline int
radius_buffer_pointer_offset(const unsigned char *buffer, size_t used,
                             const unsigned char *pointer, size_t object_size,
                             size_t *offset)
{
	uintptr_t buffer_address, pointer_address;
	size_t displacement;

	if (buffer == NULL || pointer == NULL || offset == NULL ||
	    object_size == 0 || used < object_size)
		return 0;

	buffer_address = (uintptr_t)buffer;
	pointer_address = (uintptr_t)pointer;
	if (pointer_address < buffer_address)
		return 0;

	if (pointer_address - buffer_address > used - object_size)
		return 0;

	displacement = (size_t)(pointer_address - buffer_address);
	*offset = displacement;
	return 1;
}

static inline unsigned char *
radius_buffer_pointer_rebase(unsigned char *buffer, size_t offset)
{
	return buffer + offset;
}

#endif /* RADIUS_BUFFER_REBASE_POLICY_H */
