#include <assert.h>
#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <sys/types.h>

#include "../tar_size_policy.h"

static void
test_base256_first_byte_sign_extension_is_defined(void)
{
	assert(bb_tar_base256_first_byte_value(0x80U) == 0);
	assert(bb_tar_base256_first_byte_value(0xbfU) == 63);
	assert(bb_tar_base256_first_byte_value(0xc0U) == -64);
	assert(bb_tar_base256_first_byte_value(0xffU) == -1);
	assert(bb_tar_base256_first_byte_value(0xa5U) == 37);
	assert(bb_tar_base256_first_byte_value(0xd5U) == -43);
}

static void
test_base256_byte_accumulation_rejects_signed_and_unsigned_overflow(void)
{
	unsigned long long unsigned_value = ULLONG_MAX / 256ULL;
	long long signed_value;

	assert(bb_tar_base256_append_unsigned_byte(
		&unsigned_value, (unsigned char)(ULLONG_MAX % 256ULL)) == 0);
	assert(unsigned_value == ULLONG_MAX);

	unsigned_value = ULLONG_MAX / 256ULL + 1ULL;
	errno = 0;
	assert(bb_tar_base256_append_unsigned_byte(&unsigned_value, 0) == -1);
	assert(errno == EOVERFLOW);
	assert(unsigned_value == ULLONG_MAX / 256ULL + 1ULL);
	assert(bb_tar_base256_append_unsigned_byte(NULL, 0) == -1);

	signed_value = LLONG_MAX / 256LL;
	assert(bb_tar_base256_append_signed_byte(
		&signed_value, (unsigned char)(LLONG_MAX % 256LL)) == 0);
	assert(signed_value == LLONG_MAX);

	signed_value = LLONG_MAX / 256LL + 1LL;
	errno = 0;
	assert(bb_tar_base256_append_signed_byte(&signed_value, 0) == -1);
	assert(errno == EOVERFLOW);
	assert(signed_value == LLONG_MAX / 256LL + 1LL);

	signed_value = LLONG_MIN / 256LL;
	assert(bb_tar_base256_append_signed_byte(&signed_value, 0) == 0);
	assert(signed_value == LLONG_MIN);

	signed_value = LLONG_MIN / 256LL - 1LL;
	errno = 0;
	assert(bb_tar_base256_append_signed_byte(&signed_value, 0) == -1);
	assert(errno == EOVERFLOW);
	assert(signed_value == LLONG_MIN / 256LL - 1LL);
	assert(bb_tar_base256_append_signed_byte(NULL, 0) == -1);
}

static void
test_accepts_zero_and_representable_sizes(void)
{
	off_t size = (off_t)-1;

	assert(bb_tar_size_to_off_t(0ULL, (off_t)INT_MAX, &size) == 0);
	assert(size == 0);
	assert(bb_tar_size_to_off_t((unsigned long long)INT_MAX,
				    (off_t)INT_MAX, &size) == 0);
	assert(size == (off_t)INT_MAX);
}

static void
test_rejects_values_outside_a_32_bit_off_t(void)
{
	off_t size = 17;

	errno = 0;
	assert(bb_tar_size_to_off_t(0x80000000ULL, (off_t)INT_MAX, &size) == -1);
	assert(errno == EOVERFLOW);
	assert(size == 17);

	errno = 0;
	assert(bb_tar_size_to_off_t(ULLONG_MAX, (off_t)INT_MAX, &size) == -1);
	assert(errno == EOVERFLOW);
	assert(size == 17);
}

static void
test_rejects_invalid_output_and_limit(void)
{
	off_t size = 23;

	errno = 0;
	assert(bb_tar_size_to_off_t(1ULL, (off_t)INT_MAX, NULL) == -1);
	assert(errno == EINVAL);

	errno = 0;
	assert(bb_tar_size_to_off_t(0ULL, (off_t)-1, &size) == -1);
	assert(errno == EINVAL);
	assert(size == 23);
}

static void
test_pax_record_length_is_bounded_before_cursor_advance(void)
{
	assert(!bb_tar_pax_record_length_is_bounded(0U, 512U));
	assert(bb_tar_pax_record_length_is_bounded(1U, 512U));
	assert(bb_tar_pax_record_length_is_bounded(24U, 24U));
	assert(!bb_tar_pax_record_length_is_bounded(25U, 24U));
	assert(!bb_tar_pax_record_length_is_bounded(UINT_MAX, 24U));
	assert(!bb_tar_pax_record_length_is_bounded(1U, 0U));
}

static void
test_pax_record_length_covers_length_prefix(void)
{
	assert(!bb_tar_pax_record_length_covers_prefix(0U, 0U));
	assert(!bb_tar_pax_record_length_covers_prefix(2U, 2U));
	assert(!bb_tar_pax_record_length_covers_prefix(1U, 2U));
	assert(bb_tar_pax_record_length_covers_prefix(3U, 2U));
	assert(bb_tar_pax_record_length_covers_prefix(15U, 2U));
}

static void
test_extended_header_size_limit(void)
{
	assert(bb_tar_extended_header_size_is_bounded(0));
	assert(bb_tar_extended_header_size_is_bounded(
		(off_t)BB_TAR_EXTENDED_HEADER_MAX_SIZE));
	assert(!bb_tar_extended_header_size_is_bounded(
		(off_t)BB_TAR_EXTENDED_HEADER_MAX_SIZE + 1));
	assert(!bb_tar_extended_header_size_is_bounded((off_t)-1));
}

static void
test_pax_size_decimal_parser_rejects_ambiguous_and_overflow_values(void)
{
	off_t size = 17;

	assert(bb_tar_pax_size_to_off_t("0", 1, (off_t)INT_MAX, &size) == 0);
	assert(size == 0);
	assert(bb_tar_pax_size_to_off_t("2147483647", 10,
					(off_t)INT_MAX, &size) == 0);
	assert(size == (off_t)INT_MAX);

	size = 17;
	errno = 0;
	assert(bb_tar_pax_size_to_off_t("", 0, (off_t)INT_MAX, &size) == -1);
	assert(errno == EINVAL && size == 17);
	errno = 0;
	assert(bb_tar_pax_size_to_off_t("-1", 2, (off_t)INT_MAX, &size) == -1);
	assert(errno == EINVAL && size == 17);
	errno = 0;
	assert(bb_tar_pax_size_to_off_t("12x", 3, (off_t)INT_MAX, &size) == -1);
	assert(errno == EINVAL && size == 17);
	errno = 0;
	assert(bb_tar_pax_size_to_off_t("2147483648", 10,
					(off_t)INT_MAX, &size) == -1);
	assert(errno == EOVERFLOW && size == 17);
	assert(bb_tar_pax_size_to_off_t("1", 1, (off_t)INT_MAX, NULL) == -1);
}

static void
test_pax_size_decimal_parser_rejects_embedded_nul(void)
{
	const char value[] = { '1', 0, '2' };
	off_t size = 17;

	errno = 0;
	assert(bb_tar_pax_size_to_off_t(value, sizeof(value),
					(off_t)INT_MAX, &size) == -1);
	assert(errno == EINVAL && size == 17);
}

static void
test_member_extent_check_includes_tar_block_padding(void)
{
	off_t maximum = (off_t)INT_MAX;
	off_t last_aligned = maximum & ~(off_t)511;

	assert(bb_tar_archive_member_size_is_bounded(0, 0, maximum));
	assert(bb_tar_archive_member_size_is_bounded(0, 1, maximum));
	assert(bb_tar_archive_member_size_is_bounded(last_aligned - 512, 1, maximum));
	assert(bb_tar_archive_member_size_is_bounded(last_aligned - 512, 512, maximum));
	assert(!bb_tar_archive_member_size_is_bounded(last_aligned - 512, 513, maximum));
	assert(bb_tar_archive_member_size_is_bounded(last_aligned, 0, maximum));
	assert(!bb_tar_archive_member_size_is_bounded(last_aligned, 1, maximum));
	assert(!bb_tar_archive_member_size_is_bounded((off_t)-1, 0, maximum));
	assert(!bb_tar_archive_member_size_is_bounded(0, (off_t)-1, maximum));
	assert(!bb_tar_archive_member_size_is_bounded(1, 0, maximum));
}

static void
test_tar_block_offset_saturates_without_signed_overflow(void)
{
	off_t maximum = (off_t)INT_MAX;
	off_t last_aligned = maximum & ~(off_t)511;

	assert(bb_tar_archive_offset_advance_tar_block(0, maximum) == 512);
	assert(bb_tar_archive_offset_advance_tar_block(last_aligned - 512,
						       maximum) == last_aligned);
	assert(bb_tar_archive_offset_advance_tar_block(last_aligned,
						       maximum) == last_aligned);
}

int
main(void)
{
	test_base256_first_byte_sign_extension_is_defined();
	test_base256_byte_accumulation_rejects_signed_and_unsigned_overflow();
	test_accepts_zero_and_representable_sizes();
	test_rejects_values_outside_a_32_bit_off_t();
	test_rejects_invalid_output_and_limit();
	test_pax_record_length_is_bounded_before_cursor_advance();
	test_pax_record_length_covers_length_prefix();
	test_extended_header_size_limit();
	test_pax_size_decimal_parser_rejects_ambiguous_and_overflow_values();
	test_pax_size_decimal_parser_rejects_embedded_nul();
	test_member_extent_check_includes_tar_block_padding();
	test_tar_block_offset_saturates_without_signed_overflow();
	puts("BusyBox tar size, extended-header and offset policy regression: PASS");
	return 0;
}
