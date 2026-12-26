#ifndef PADAVAN_SHUTILS_STDIO_RETRY_POLICY_H
#define PADAVAN_SHUTILS_STDIO_RETRY_POLICY_H

#include <stddef.h>

/*
 * fread()/fwrite() report complete elements, not partial bytes. If an
 * interrupted transfer has already consumed or produced part of an element,
 * retrying from the next reported element can lose input bytes or duplicate
 * output bytes. A byte-sized element makes the reported count an exact byte
 * offset, so only that case is safe to retry transparently.
 */
static inline int
shutils_stdio_retry_item_is_safe(size_t item_size)
{
	return item_size == 1U;
}

#endif /* PADAVAN_SHUTILS_STDIO_RETRY_POLICY_H */
