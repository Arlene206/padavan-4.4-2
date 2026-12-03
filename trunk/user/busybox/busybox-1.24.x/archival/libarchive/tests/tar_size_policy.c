#include <assert.h>
#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <sys/types.h>

#include "../tar_size_policy.h"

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
test_extended_header_size_limit(void)
{
	assert(bb_tar_extended_header_size_is_bounded(0));
	assert(bb_tar_extended_header_size_is_bounded(
		(off_t)BB_TAR_EXTENDED_HEADER_MAX_SIZE));
	assert(!bb_tar_extended_header_size_is_bounded(
		(off_t)BB_TAR_EXTENDED_HEADER_MAX_SIZE + 1));
	assert(!bb_tar_extended_header_size_is_bounded((off_t)-1));
}

int
main(void)
{
	test_accepts_zero_and_representable_sizes();
	test_rejects_values_outside_a_32_bit_off_t();
	test_rejects_invalid_output_and_limit();
	test_pax_record_length_is_bounded_before_cursor_advance();
	test_extended_header_size_limit();
	puts("BusyBox tar size and extended-header policy regression: PASS");
	return 0;
}
