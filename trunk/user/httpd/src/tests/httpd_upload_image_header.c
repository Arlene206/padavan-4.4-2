#include <assert.h>
#include <errno.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "httpd_upload_image_header.h"
#include "httpd_upload_nvram_header.h"

#define TEST_IMAGE_HEADER_SIZE 64U
#define TEST_IMAGE_MAGIC 0x27051956U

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
	test_image_header_parser_accepts_unaligned_buffer();
	test_nvram_profile_length_must_fit_signed_long();
	puts("HTTPD unaligned firmware image header regression: OK");
	return 0;
}
