#ifndef RADIUS_MESSAGE_FINISH_POLICY_H
#define RADIUS_MESSAGE_FINISH_POLICY_H

#include <stddef.h>

/* A RADIUS packet length is a 16-bit wire value. Validate both the current
 * bytes and any final attribute before narrowing the length or signing it. */
static inline int
radius_message_finish_length_valid(size_t used, size_t additional,
                                   size_t maximum)
{
	return used <= maximum && additional <= maximum - used;
}

#endif /* RADIUS_MESSAGE_FINISH_POLICY_H */
