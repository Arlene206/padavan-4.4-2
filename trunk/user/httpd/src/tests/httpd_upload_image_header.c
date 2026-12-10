#include <assert.h>
#include <errno.h>
#include <stdint.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>

#include "image.h"
#include "httpd_upload_image_header.h"
#include "httpd_upload_nvram_header.h"

#define TEST_IMAGE_HEADER_SIZE 64U
#define TEST_IMAGE_MAGIC 0x27051956U

static void
test_consumer_image_layout_matches_mkimage_wire_format(void)
{
	assert(MAX_STRING == HTTPD_UPLOAD_IMAGE_PRODUCT_ID_MAX);
	assert(sizeof(image_header_t) == TEST_IMAGE_HEADER_SIZE);
	assert(offsetof(image_header_t, tail.productid) ==
	       HTTPD_UPLOAD_IMAGE_PRODUCT_ID_OFFSET);
	assert(sizeof(((image_header_t *)0)->tail.productid) ==
	       HTTPD_UPLOAD_IMAGE_PRODUCT_ID_MAX);
	assert(offsetof(image_header_t, tail.sub_fs) ==
	       HTTPD_UPLOAD_IMAGE_PRODUCT_ID_OFFSET +
	       HTTPD_UPLOAD_IMAGE_PRODUCT_ID_MAX);
	assert(offsetof(image_header_t, ih_ksz) == TEST_IMAGE_HEADER_SIZE - 4U);
}

static void
write_be32(unsigned char *bytes, uint32_t value)
{
	bytes[0] = (unsigned char)(value >> 24);
	bytes[1] = (unsigned char)(value >> 16);
	bytes[2] = (unsigned char)(value >> 8);
	bytes[3] = (unsigned char)value;
}

static void
test_image_header_parser_accepts_unaligned_buffer(void)
{
	unsigned char storage[TEST_IMAGE_HEADER_SIZE + 8U];
	unsigned char *header = storage;
	long file_length = -1;

	/* Force the same byte alignment as the upload parser's char buffer. */
	while (((uintptr_t)header & 3U) == 0U)
		++header;
	assert(((uintptr_t)header & 3U) != 0U);

	memset(header, 0, TEST_IMAGE_HEADER_SIZE);
	write_be32(header, TEST_IMAGE_MAGIC);
	write_be32(header + HTTPD_UPLOAD_IMAGE_SIZE_OFFSET, 0x1234U);
	memcpy(header + HTTPD_UPLOAD_IMAGE_PRODUCT_ID_OFFSET, "XY-C1", 5U);

	assert(httpd_upload_image_header_check(
		header, TEST_IMAGE_HEADER_SIZE, TEST_IMAGE_MAGIC,
		"XY-C1", &file_length) == 0);
	assert(file_length == (long)TEST_IMAGE_HEADER_SIZE + 0x1234L);

	/* A mismatched board id must not publish a file length. */
	file_length = -1;
	assert(httpd_upload_image_header_check(
		header, TEST_IMAGE_HEADER_SIZE, TEST_IMAGE_MAGIC,
		"OTHER", &file_length) == HTTPD_UPLOAD_IMAGE_PRODUCT_MISMATCH);
	assert(file_length == -1);

	/* Reject a truncated header before reading fixed-offset fields. */
	assert(httpd_upload_image_header_check(
		header, HTTPD_UPLOAD_IMAGE_PRODUCT_ID_OFFSET +
		HTTPD_UPLOAD_IMAGE_PRODUCT_ID_MAX - 1U,
		TEST_IMAGE_MAGIC, "XY-C1", &file_length) == -1);

	/* An invalid wire magic is rejected without touching the output. */
	write_be32(header, 0U);
	assert(httpd_upload_image_header_check(
		header, TEST_IMAGE_HEADER_SIZE, TEST_IMAGE_MAGIC,
		"XY-C1", &file_length) == -1);
	assert(file_length == -1);
}

static void
test_image_header_parser_matches_exact_mkimage_product_id(void)
{
	unsigned char header[TEST_IMAGE_HEADER_SIZE];
	long file_length = -1;
	const char max_product_id[] = "12345678901234567890123";
	const char overlong_product_id[] = "123456789012345678901234";
	const char tx1801_product_id[] = "H3C TX1801 Plus";

	memset(header, 0, sizeof(header));
	write_be32(header, TEST_IMAGE_MAGIC);
	write_be32(header + HTTPD_UPLOAD_IMAGE_SIZE_OFFSET, 0x4321U);

	/* Board IDs longer than the old 12-byte limit remain installable. */
	memcpy(header + HTTPD_UPLOAD_IMAGE_PRODUCT_ID_OFFSET,
	       "NETGEAR-R7450", sizeof("NETGEAR-R7450") - 1U);
	assert(httpd_upload_image_header_check(
		header, sizeof(header), TEST_IMAGE_MAGIC,
		"NETGEAR-R7450", &file_length) == 0);
	assert(file_length == (long)sizeof(header) + 0x4321L);

	/* The multi-word TX1801 board ID must round-trip through the wire field. */
	memset(header + HTTPD_UPLOAD_IMAGE_PRODUCT_ID_OFFSET, 0,
	       HTTPD_UPLOAD_IMAGE_PRODUCT_ID_MAX);
	memcpy(header + HTTPD_UPLOAD_IMAGE_PRODUCT_ID_OFFSET, tx1801_product_id,
	       sizeof(tx1801_product_id) - 1U);
	file_length = -1;
	assert(httpd_upload_image_header_check(
		header, sizeof(header), TEST_IMAGE_MAGIC,
		tx1801_product_id, &file_length) == 0);
	assert(file_length == (long)sizeof(header) + 0x4321L);

	/* Reject the former parser's truncated first word as a different board. */
	errno = 0;
	file_length = -1;
	assert(httpd_upload_image_header_check(
		header, sizeof(header), TEST_IMAGE_MAGIC,
		"H3C", &file_length) == HTTPD_UPLOAD_IMAGE_PRODUCT_MISMATCH);
	assert(errno == EACCES);
	assert(file_length == -1);

	/* A valid prefix must not authorize a different product ID. */
	memset(header + HTTPD_UPLOAD_IMAGE_PRODUCT_ID_OFFSET, 0,
	       HTTPD_UPLOAD_IMAGE_PRODUCT_ID_MAX);
	memcpy(header + HTTPD_UPLOAD_IMAGE_PRODUCT_ID_OFFSET, "XY-C1evil", 9U);
	file_length = -1;
	errno = 0;
	assert(httpd_upload_image_header_check(
		header, sizeof(header), TEST_IMAGE_MAGIC,
		"XY-C1", &file_length) == HTTPD_UPLOAD_IMAGE_PRODUCT_MISMATCH);
	assert(errno == EACCES);
	assert(file_length == -1);

	/* Nonzero data after an embedded NUL is not a canonical mkimage ID. */
	memset(header + HTTPD_UPLOAD_IMAGE_PRODUCT_ID_OFFSET, 0,
	       HTTPD_UPLOAD_IMAGE_PRODUCT_ID_MAX);
	memcpy(header + HTTPD_UPLOAD_IMAGE_PRODUCT_ID_OFFSET, "XY-C1", 5U);
	header[HTTPD_UPLOAD_IMAGE_PRODUCT_ID_OFFSET + 6U] = (unsigned char)'x';
	file_length = -1;
	errno = 0;
	assert(httpd_upload_image_header_check(
		header, sizeof(header), TEST_IMAGE_MAGIC,
		"XY-C1", &file_length) == HTTPD_UPLOAD_IMAGE_PRODUCT_MISMATCH);
	assert(errno == EACCES);
	assert(file_length == -1);

	/* mkimage supports a full 23-byte identifier without a trailing NUL. */
	memset(header + HTTPD_UPLOAD_IMAGE_PRODUCT_ID_OFFSET, 0,
	       HTTPD_UPLOAD_IMAGE_PRODUCT_ID_MAX);
	memcpy(header + HTTPD_UPLOAD_IMAGE_PRODUCT_ID_OFFSET,
	       max_product_id, HTTPD_UPLOAD_IMAGE_PRODUCT_ID_MAX);
	file_length = -1;
	assert(httpd_upload_image_header_check(
		header, sizeof(header), TEST_IMAGE_MAGIC,
		max_product_id, &file_length) == 0);
	assert(file_length == (long)sizeof(header) + 0x4321L);

	/* The maker's field limit is authoritative, never silently truncated. */
	errno = 0;
	file_length = -1;
	assert(httpd_upload_image_header_check(
		header, sizeof(header), TEST_IMAGE_MAGIC,
		overlong_product_id, &file_length) == HTTPD_UPLOAD_IMAGE_PRODUCT_MISMATCH);
	assert(errno == EACCES);
	assert(file_length == -1);

	/* An empty configured board ID is invalid, not a wildcard. */
	errno = 0;
	assert(httpd_upload_image_header_check(
		header, sizeof(header), TEST_IMAGE_MAGIC, "", &file_length) == -1);
	assert(errno == EINVAL);
	assert(file_length == -1);
}

static void
test_nvram_profile_length_must_fit_signed_long(void)
{
	long file_length = 17L;
	const uint64_t simulated_mips_long_max = 0x7fffffffULL;

	assert(httpd_upload_nvram_length_from_header(
		0x7fffffffU, 0, simulated_mips_long_max, &file_length) == 0);
	assert(file_length == 2147483647L);

	file_length = 17L;
	errno = 0;
	assert(httpd_upload_nvram_length_from_header(
		0x80000000U, 0, simulated_mips_long_max, &file_length) == -1);
	assert(errno == EOVERFLOW);
	assert(file_length == 17L);

	/* HDR2 deliberately masks the 32-bit field down to its 24-bit length. */
	assert(httpd_upload_nvram_length_from_header(
		0xff123456U, 1, simulated_mips_long_max, &file_length) == 0);
	assert(file_length == 0x123456L);

	errno = 0;
	assert(httpd_upload_nvram_length_from_header(
		1U, 2, simulated_mips_long_max, &file_length) == -1);
	assert(errno == EINVAL);
	assert(httpd_upload_nvram_length_from_header(
		1U, 0, simulated_mips_long_max, NULL) == -1);
	assert(errno == EINVAL);
}


int
main(void)
{
	test_consumer_image_layout_matches_mkimage_wire_format();
	test_image_header_parser_accepts_unaligned_buffer();
	test_image_header_parser_matches_exact_mkimage_product_id();
	test_nvram_profile_length_must_fit_signed_long();
	puts("HTTPD firmware image product ID regression: OK");
	return 0;
}
