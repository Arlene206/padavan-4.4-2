#ifndef BB_TAR_SIZE_POLICY_H
#define BB_TAR_SIZE_POLICY_H

#include <errno.h>
#include <limits.h>
#include <stddef.h>
#include <sys/types.h>

/*
 * Decode the low seven bits of a GNU base-256 first byte as a signed 7-bit
 * value, without left-shifting a negative signed integer (which is undefined).
 */
static inline int
bb_tar_base256_first_byte_value(unsigned char marker)
{
	int value = (int)(marker & 0x7fU);
	return (value & 0x40) ? value - 0x80 : value;
}

/*
 * Append one byte to a nonnegative base-256 value without losing high bits.
 * Keep the unsigned range available to uid/gid fields; member sizes are later
 * restricted to off_t by bb_tar_size_to_off_t().
 */
static inline int
bb_tar_base256_append_unsigned_byte(unsigned long long *value,
                                    unsigned char byte)
{
	if (!value) {
		errno = EINVAL;
		return -1;
	}
	if (*value > (ULLONG_MAX - (unsigned long long)byte) / 256ULL) {
		errno = EOVERFLOW;
		return -1;
	}
	*value = (*value * 256ULL) + (unsigned long long)byte;
	return 0;
}

/* Append one byte to a signed negative base-256 value without underflow. */
static inline int
bb_tar_base256_append_signed_byte(long long *value, unsigned char byte)
{
	if (!value) {
		errno = EINVAL;
		return -1;
	}
	if (*value > (LLONG_MAX - (long long)byte) / 256LL
	 || *value < LLONG_MIN / 256LL) {
		errno = EOVERFLOW;
		return -1;
	}
	*value = (*value * 256LL) + (long long)byte;
	return 0;
}

/*
 * Parse a fixed-width tar octal field without changing adjacent header bytes.
 * Leading spaces are permitted; after the first digit, only octal digits and
 * trailing NUL/space padding are valid. Reject any digit or junk after padding.
 */
static inline int
bb_tar_octal_field_to_ull(const char *field, size_t length,
                          unsigned long long *result)
{
	unsigned long long parsed = 0;
	size_t i;
	int saw_digit = 0;
	int padding = 0;

	if (!field || !result || length == 0) {
		errno = EINVAL;
		return -1;
	}
	for (i = 0; i < length; i++) {
		unsigned char ch = (unsigned char)field[i];
		unsigned digit;

		if (ch >= '0' && ch <= '7') {
			if (padding) {
				errno = EINVAL;
				return -1;
			}
			digit = (unsigned)(ch - '0');
			if (parsed > (ULLONG_MAX - (unsigned long long)digit) / 8ULL) {
				errno = EOVERFLOW;
				return -1;
			}
			parsed = parsed * 8ULL + (unsigned long long)digit;
			saw_digit = 1;
		} else if (ch == '\0') {
			padding = 1;
		} else if (ch == ' ') {
			if (saw_digit)
				padding = 1;
		} else {
			errno = EINVAL;
			return -1;
		}
	}
	*result = parsed;
	return 0;
}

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

/*
 * PAX size values are decimal byte counts. Parse the complete length-delimited
 * value instead of accepting signs, whitespace, suffixes or wrapped numbers.
 */
static inline int
bb_tar_pax_size_to_off_t(const char *value, size_t length,
                         off_t maximum, off_t *result)
{
	unsigned long long parsed = 0;
	unsigned long long limit;
	size_t i;

	if (!value || !result || maximum < 0 || length == 0) {
		errno = EINVAL;
		return -1;
	}
	limit = (unsigned long long)maximum;
	for (i = 0; i < length; i++) {
		unsigned digit;
		if (value[i] < '0' || value[i] > '9') {
			errno = EINVAL;
			return -1;
		}
		digit = (unsigned)(value[i] - '0');
		if (parsed > limit / 10ULL
		 || (parsed == limit / 10ULL && digit > limit % 10ULL)) {
			errno = EOVERFLOW;
			return -1;
		}
		parsed = parsed * 10ULL + digit;
	}
	*result = (off_t)parsed;
	return 0;
}

/*
 * The tar mtime field is parsed into an unsigned container so negative GNU
 * base-256 timestamps retain their two's-complement bit pattern. Convert that
 * value to time_t only when it is representable on this target (notably 32-bit
 * router builds), otherwise the timestamp could silently wrap.
 */
static inline int
bb_tar_mtime_value_to_time_t(unsigned long long value, time_t *result)
{
	time_t converted;

	if (!result) {
		errno = EINVAL;
		return -1;
	}
	if (value > (unsigned long long)LLONG_MAX) {
		unsigned long long distance = ULLONG_MAX - value;
		long long signed_value;

		if (distance > (unsigned long long)LLONG_MAX
		 || (time_t)-1 >= (time_t)0) {
			errno = EOVERFLOW;
			return -1;
		}
		signed_value = -1LL - (long long)distance;
		converted = (time_t)signed_value;
		if ((long long)converted != signed_value) {
			errno = EOVERFLOW;
			return -1;
		}
	} else {
		converted = (time_t)value;
		if (((time_t)-1 < (time_t)0 && converted < (time_t)0)
		 || (unsigned long long)converted != value) {
			errno = EOVERFLOW;
			return -1;
		}
	}
	*result = converted;
	return 0;
}

/*
 * uid_t/gid_t and makedev() parameters are narrower than the archive's
 * unsigned base-256 domain on 32-bit router targets. Refuse values that would
 * otherwise silently wrap to a different owner or device number.
 */
static inline int
bb_tar_uid_value_to_uid_t(unsigned long long value, uid_t *result)
{
	uid_t converted;

	if (!result) {
		errno = EINVAL;
		return -1;
	}
	converted = (uid_t)value;
	if ((unsigned long long)converted != value) {
		errno = EOVERFLOW;
		return -1;
	}
	*result = converted;
	return 0;
}

static inline int
bb_tar_gid_value_to_gid_t(unsigned long long value, gid_t *result)
{
	gid_t converted;

	if (!result) {
		errno = EINVAL;
		return -1;
	}
	converted = (gid_t)value;
	if ((unsigned long long)converted != value) {
		errno = EOVERFLOW;
		return -1;
	}
	*result = converted;
	return 0;
}

static inline int
bb_tar_device_component_to_uint(unsigned long long value, unsigned int *result)
{
	if (!result) {
		errno = EINVAL;
		return -1;
	}
	if (value > UINT_MAX) {
		errno = EOVERFLOW;
		return -1;
	}
	*result = (unsigned int)value;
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
 * archive_handle->offset is an off_t used by data_align() only for its
 * modulo-512 position. Saturate once its numeric range is exhausted, keeping
 * the value block-aligned so subsequent tar header alignment remains correct.
 */
static inline off_t
bb_tar_archive_offset_advance_tar_block(off_t offset, off_t maximum)
{
	if (offset > maximum - 512)
		return maximum & ~(off_t)511;
	return offset + 512;
}

/*
 * Verify that the complete 512-byte padded member payload fits in the signed
 * archive offset domain. This also guarantees the later offset update and
 * data_align() padding addition cannot overflow.
 */
static inline int
bb_tar_archive_member_size_is_bounded(off_t offset, off_t size, off_t maximum)
{
	unsigned long long blocks;

	if (offset < 0 || size < 0 || maximum < 0 || offset > maximum)
		return 0;
	/*
	 * All tar member payloads start at a 512-byte boundary. Refuse an
	 * unaligned cursor rather than underestimating the final padding when
	 * validating an otherwise representable size.
	 */
	if (((unsigned long long)offset % 512ULL) != 0)
		return 0;
	blocks = ((unsigned long long)size + 511ULL) / 512ULL;
	return blocks <= (unsigned long long)(maximum - offset) / 512ULL;
}

/*
 * A PAX record's declared length is untrusted. Check it against the remaining
 * bytes before using it to advance a pointer into the allocated header.
 */
/*
 * PAX record lengths are unsigned decimal tokens, not strtoul-style signed
 * numbers. Reject signs and whitespace before calling the libc parser.
 */
static inline int
bb_tar_pax_record_length_starts_with_digit(unsigned char first)
{
	return first >= '0' && first <= '9';
}

static inline int
bb_tar_pax_record_length_is_bounded(unsigned long record_length,
                                    unsigned int remaining)
{
	return record_length != 0UL
	    && record_length <= (unsigned long)remaining;
}

static inline int
bb_tar_pax_record_length_covers_prefix(unsigned int record_length,
                                       unsigned int prefix_length)
{
	return record_length > prefix_length;
}

#endif /* BB_TAR_SIZE_POLICY_H */
