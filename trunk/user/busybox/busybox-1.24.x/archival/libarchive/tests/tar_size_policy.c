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
test_octal_field_parser_accepts_padding_and_full_unsigned_range(void)
{
	const char padded[] = { ' ', ' ', '1', '2', '3', ' ', '\0', '\0' };
	const char empty[] = { ' ', '\0', ' ' };
	const char maximum[] = "1777777777777777777777";
	char adjacent[] = { '0', '0', '1', '\0', 'Z' };
	unsigned long long value = 99;

	assert(bb_tar_octal_field_to_ull(padded, sizeof(padded), &value) == 0);
	assert(value == 0123ULL);
	assert(bb_tar_octal_field_to_ull(empty, sizeof(empty), &value) == 0);
	assert(value == 0ULL);
	assert(bb_tar_octal_field_to_ull(maximum, sizeof(maximum) - 1, &value) == 0);
	assert(value == ULLONG_MAX);
	assert(bb_tar_octal_field_to_ull(adjacent, sizeof(adjacent) - 1, &value) == 0);
	assert(value == 1ULL && adjacent[4] == 'Z');
}

static void
test_octal_field_parser_rejects_signs_junk_and_overflow(void)
{
	const char negative[] = "-1      ";
	const char positive[] = "+1      ";
	const char after_space[] = { '1', ' ', '7', ' ', '\0' };
	const char after_nul[] = { '1', '\0', '7', '\0' };
	const char invalid_digit[] = { '8', '\0' };
	const char overflow[] = "2000000000000000000000";
	unsigned long long value = 17;

	errno = 0;
	assert(bb_tar_octal_field_to_ull(negative, sizeof(negative) - 1, &value) == -1);
	assert(errno == EINVAL && value == 17);
	errno = 0;
	assert(bb_tar_octal_field_to_ull(positive, sizeof(positive) - 1, &value) == -1);
	assert(errno == EINVAL && value == 17);
	errno = 0;
	assert(bb_tar_octal_field_to_ull(after_space, sizeof(after_space), &value) == -1);
	assert(errno == EINVAL && value == 17);
	errno = 0;
	assert(bb_tar_octal_field_to_ull(after_nul, sizeof(after_nul), &value) == -1);
	assert(errno == EINVAL && value == 17);
	errno = 0;
	assert(bb_tar_octal_field_to_ull(invalid_digit, sizeof(invalid_digit), &value) == -1);
	assert(errno == EINVAL && value == 17);
	errno = 0;
	assert(bb_tar_octal_field_to_ull(overflow, sizeof(overflow) - 1, &value) == -1);
	assert(errno == EOVERFLOW && value == 17);
	assert(bb_tar_octal_field_to_ull(NULL, 1, &value) == -1);
	assert(bb_tar_octal_field_to_ull("1", 1, NULL) == -1);
}

static void
test_tar_mtime_conversion_preserves_negative_and_rejects_narrowing(void)
{
	time_t mtime = (time_t)17;
	unsigned long long signed_min_bits = (unsigned long long)LLONG_MIN;

	if ((time_t)-1 < (time_t)0) {
		assert(bb_tar_mtime_value_to_time_t(ULLONG_MAX, &mtime) == 0);
		assert(mtime == (time_t)-1);
	} else {
		errno = 0;
		assert(bb_tar_mtime_value_to_time_t(ULLONG_MAX, &mtime) == -1);
		assert(errno == EOVERFLOW && mtime == (time_t)17);
	}

	if (sizeof(time_t) >= sizeof(long long) && (time_t)-1 < (time_t)0) {
		assert(bb_tar_mtime_value_to_time_t(signed_min_bits, &mtime) == 0);
		assert(mtime == (time_t)LLONG_MIN);
		assert(bb_tar_mtime_value_to_time_t((unsigned long long)LLONG_MAX,
						    &mtime) == 0);
		assert(mtime == (time_t)LLONG_MAX);
	} else {
		errno = 0;
		assert(bb_tar_mtime_value_to_time_t(signed_min_bits, &mtime) == -1);
		assert(errno == EOVERFLOW && mtime == (time_t)17);
		errno = 0;
		assert(bb_tar_mtime_value_to_time_t((unsigned long long)LLONG_MAX,
						    &mtime) == -1);
		assert(errno == EOVERFLOW && mtime == (time_t)17);
	}
	assert(bb_tar_mtime_value_to_time_t(0ULL, NULL) == -1);
}

static void
test_tar_owner_and_device_values_reject_narrowing(void)
{
	uid_t uid = (uid_t)17;
	gid_t gid = (gid_t)19;
	unsigned int component = 23U;
	unsigned long long uid_max = (unsigned long long)(uid_t)-1;
	unsigned long long gid_max = (unsigned long long)(gid_t)-1;

	assert(bb_tar_uid_value_to_uid_t(uid_max, &uid) == 0);
	assert((unsigned long long)uid == uid_max);
	if (uid_max < ULLONG_MAX) {
		uid = (uid_t)17;
		errno = 0;
		assert(bb_tar_uid_value_to_uid_t(uid_max + 1ULL, &uid) == -1);
		assert(errno == EOVERFLOW && uid == (uid_t)17);
	}
	assert(bb_tar_gid_value_to_gid_t(gid_max, &gid) == 0);
	assert((unsigned long long)gid == gid_max);
	if (gid_max < ULLONG_MAX) {
		gid = (gid_t)19;
		errno = 0;
		assert(bb_tar_gid_value_to_gid_t(gid_max + 1ULL, &gid) == -1);
		assert(errno == EOVERFLOW && gid == (gid_t)19);
	}

	assert(bb_tar_device_component_to_uint(UINT_MAX, &component) == 0);
	assert(component == UINT_MAX);
	if ((unsigned long long)UINT_MAX < ULLONG_MAX) {
		component = 23U;
		errno = 0;
		assert(bb_tar_device_component_to_uint(
			(unsigned long long)UINT_MAX + 1ULL, &component) == -1);
		assert(errno == EOVERFLOW && component == 23U);
	}
	assert(bb_tar_uid_value_to_uid_t(1ULL, NULL) == -1);
	assert(bb_tar_gid_value_to_gid_t(1ULL, NULL) == -1);
	assert(bb_tar_device_component_to_uint(1ULL, NULL) == -1);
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
test_pax_record_length_requires_unsigned_decimal_prefix(void)
{
	assert(bb_tar_pax_record_length_starts_with_digit('0'));
	assert(bb_tar_pax_record_length_starts_with_digit('9'));
	assert(!bb_tar_pax_record_length_starts_with_digit('+'));
	assert(!bb_tar_pax_record_length_starts_with_digit('-'));
	assert(!bb_tar_pax_record_length_starts_with_digit(' '));
	assert(!bb_tar_pax_record_length_starts_with_digit('\0'));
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
test_pax_record_length_wider_than_remaining_is_rejected_before_narrowing(void)
{
#if ULONG_MAX > UINT_MAX
	unsigned long truncated_length = (unsigned long)UINT_MAX + 18UL;

	assert(truncated_length > UINT_MAX);
	/* A cast to unsigned would turn this malicious length into 18. */
	assert(!bb_tar_pax_record_length_is_bounded(truncated_length, 18U));
#endif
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
	test_octal_field_parser_accepts_padding_and_full_unsigned_range();
	test_octal_field_parser_rejects_signs_junk_and_overflow();
	test_tar_mtime_conversion_preserves_negative_and_rejects_narrowing();
	test_tar_owner_and_device_values_reject_narrowing();
	test_accepts_zero_and_representable_sizes();
	test_rejects_values_outside_a_32_bit_off_t();
	test_rejects_invalid_output_and_limit();
	test_pax_record_length_requires_unsigned_decimal_prefix();
	test_pax_record_length_is_bounded_before_cursor_advance();
	test_pax_record_length_wider_than_remaining_is_rejected_before_narrowing();
	test_pax_record_length_covers_length_prefix();
	test_extended_header_size_limit();
	test_pax_size_decimal_parser_rejects_ambiguous_and_overflow_values();
	test_pax_size_decimal_parser_rejects_embedded_nul();
	test_member_extent_check_includes_tar_block_padding();
	test_tar_block_offset_saturates_without_signed_overflow();
	puts("BusyBox tar size, extended-header and offset policy regression: PASS");
	return 0;
}
