#ifndef HTTPD_UPLOAD_NVRAM_HEADER_H
#define HTTPD_UPLOAD_NVRAM_HEADER_H

#include <errno.h>
#include <limits.h>
#include <stdint.h>

/*
 * Legacy HDR1 stores a full 32-bit length while HTTPD consumers use signed
 * long. Reject values that cannot be represented on 32-bit router builds
 * before conversion; HDR2 intentionally stores only the low 24 bits.
 *
 * max_signed_long is injectable so host tests can exercise the 32-bit target
 * boundary even when the CI host uses a 64-bit long.
 */
static inline int
httpd_upload_nvram_length_from_header(uint32_t raw_length, int extended_format,
                                      uint64_t max_signed_long,
                                      long *file_length)
{
	uint64_t decoded_length;

	if (!file_length || (extended_format != 0 && extended_format != 1)) {
		errno = EINVAL;
		return -1;
	}

	decoded_length = extended_format ?
		(uint64_t)(raw_length & 0x00ffffffU) : (uint64_t)raw_length;
	if (decoded_length > max_signed_long ||
	    decoded_length > (uint64_t)LONG_MAX) {
		errno = EOVERFLOW;
		return -1;
	}

	*file_length = (long)decoded_length;
	return 0;
}

#endif /* HTTPD_UPLOAD_NVRAM_HEADER_H */
