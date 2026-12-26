#ifndef AUTH_PREFIX_NAME_POLICY_H
#define AUTH_PREFIX_NAME_POLICY_H

/*
 * Interface prefixes use ASCII decimal suffixes (ra0, rai0, ...).
 * Compare the byte explicitly instead of passing a possibly signed char
 * to isdigit(), whose argument must be EOF or representable as unsigned char.
 */
static inline int
auth_prefix_last_byte_is_ascii_digit(int value)
{
	return value >= '0' && value <= '9';
}

#endif
