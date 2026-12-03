#ifndef BB_TAR_SIZE_POLICY_H
#define BB_TAR_SIZE_POLICY_H

#include <errno.h>
#include <sys/types.h>

/*
 * TAR size fields are unsigned archive values, but BusyBox stores member
 * lengths in signed off_t. Never let a negative/base-256 or oversized value
 * wrap during that conversion: negative off_t lengths have special meaning
 * to the shared copy helpers.
 */
static int
bb_tar_size_to_off_t(unsigned long long value, off_t maximum, off_t *result)
{
	if (!result || maximum < 0) {
		errno = EINVAL;
		return -1;
	}
	if (value > (unsigned long long)maximum) {
		errno = EOVERFLOW;
		return -1;
	}
	*result = (off_t)value;
	return 0;
}

#define BB_TAR_EXTENDED_HEADER_MAX_SIZE 0xfffffU

/*
 * PAX and GNU extension payloads are metadata, not regular file contents.
 * Bound all of them before allocating memory based on an archive size.
 */
static inline int
bb_tar_extended_header_size_is_bounded(off_t size)
{
	return size >= 0
	    && (unsigned long long)size <= BB_TAR_EXTENDED_HEADER_MAX_SIZE;
}

/*
 * A PAX record's declared length is untrusted. Check it against the remaining
 * bytes before using it to advance a pointer into the allocated header.
 */
static inline int
bb_tar_pax_record_length_is_bounded(unsigned int record_length,
                                    unsigned int remaining)
{
	return record_length != 0U && record_length <= remaining;
}

#endif /* BB_TAR_SIZE_POLICY_H */
