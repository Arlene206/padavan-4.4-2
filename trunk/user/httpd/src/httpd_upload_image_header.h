#ifndef HTTPD_UPLOAD_IMAGE_HEADER_H
#define HTTPD_UPLOAD_IMAGE_HEADER_H

#include <errno.h>
#include <limits.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

/*
 * U-Boot image headers arrive in the multipart receive buffer, whose data
 * pointer is offset by HTTPD_UPLOAD_BOUNDARY_LOOKBEHIND and is not guaranteed
 * to satisfy image_header_t alignment. Decode the wire fields byte-wise so
 * MIPS and other strict-alignment targets never dereference an unaligned
 * image_header_t pointer.
 */
#define HTTPD_UPLOAD_IMAGE_SIZE_OFFSET 12U
#define HTTPD_UPLOAD_IMAGE_PRODUCT_ID_OFFSET 36U
#define HTTPD_UPLOAD_IMAGE_PRODUCT_ID_MAX 23U
#define HTTPD_UPLOAD_IMAGE_PRODUCT_MISMATCH (-2)

static inline uint32_t
httpd_upload_read_be32(const unsigned char *bytes)
{
	return ((uint32_t)bytes[0] << 24) |
	       ((uint32_t)bytes[1] << 16) |
	       ((uint32_t)bytes[2] << 8) |
	       (uint32_t)bytes[3];
}

static inline int
httpd_upload_image_header_check(const void *buffer, size_t header_size,
				uint32_t expected_magic, const char *product_id,
				long *file_length)
{
	const unsigned char *bytes = (const unsigned char *)buffer;
	unsigned char expected_product_id[HTTPD_UPLOAD_IMAGE_PRODUCT_ID_MAX];
	size_t product_id_length;
	uint32_t payload_size;

	if (!bytes || !product_id || !file_length ||
	    header_size < HTTPD_UPLOAD_IMAGE_PRODUCT_ID_OFFSET +
			  HTTPD_UPLOAD_IMAGE_PRODUCT_ID_MAX ||
	    (unsigned long)header_size > (unsigned long)LONG_MAX) {
		errno = EINVAL;
		return -1;
	}
	if (httpd_upload_read_be32(bytes) != expected_magic) {
		errno = EINVAL;
		return -1;
	}

	product_id_length = strlen(product_id);
	if (product_id_length == 0U) {
		errno = EINVAL;
		return -1;
	}
	if (product_id_length > HTTPD_UPLOAD_IMAGE_PRODUCT_ID_MAX) {
		errno = EACCES;
		return HTTPD_UPLOAD_IMAGE_PRODUCT_MISMATCH;
	}

	/*
	 * mkimage stores a fixed-width, zero-padded product ID. Compare the
	 * complete field so a matching prefix (or nonzero bytes after a NUL)
	 * cannot authorize firmware for another board.
	 */
	memset(expected_product_id, 0, sizeof(expected_product_id));
	memcpy(expected_product_id, product_id, product_id_length);
	if (memcmp(bytes + HTTPD_UPLOAD_IMAGE_PRODUCT_ID_OFFSET,
		   expected_product_id, sizeof(expected_product_id)) != 0) {
		errno = EACCES;
		return HTTPD_UPLOAD_IMAGE_PRODUCT_MISMATCH;
	}

	payload_size = httpd_upload_read_be32(bytes + HTTPD_UPLOAD_IMAGE_SIZE_OFFSET);
	if ((unsigned long)payload_size >
	    (unsigned long)LONG_MAX - (unsigned long)header_size) {
		errno = EOVERFLOW;
		return -1;
	}

	*file_length = (long)payload_size + (long)header_size;
	return 0;
}

#endif /* HTTPD_UPLOAD_IMAGE_HEADER_H */
