/* GNU89 regression tests for bounded MTK TRGMII calibration. */
#include <assert.h>
#include <stdio.h>

#include "raeth_trgmii_calibration_policy.h"

static void
test_full_calibration_budget(void)
{
	unsigned int attempts = 0;
	unsigned int i;

	for (i = 0; i < RAETH_TRGMII_CALIBRATION_MAX_ATTEMPTS; ++i) {
		assert(raeth_trgmii_calibration_attempt_begin(&attempts) == 1);
		assert(attempts == i + 1);
	}
	assert(attempts == RAETH_TRGMII_CALIBRATION_MAX_ATTEMPTS);
}

static void
test_exhaustion_is_stable(void)
{
	unsigned int attempts = RAETH_TRGMII_CALIBRATION_MAX_ATTEMPTS;

	assert(raeth_trgmii_calibration_attempt_begin(&attempts) == 0);
	assert(attempts == RAETH_TRGMII_CALIBRATION_MAX_ATTEMPTS);
}

static void
test_null_counter_fails_closed(void)
{
	assert(raeth_trgmii_calibration_attempt_begin(NULL) == 0);
}

static void
test_one_attempt_from_partial_budget(void)
{
	unsigned int attempts = RAETH_TRGMII_CALIBRATION_MAX_ATTEMPTS - 1;

	assert(raeth_trgmii_calibration_attempt_begin(&attempts) == 1);
	assert(attempts == RAETH_TRGMII_CALIBRATION_MAX_ATTEMPTS);
	assert(raeth_trgmii_calibration_attempt_begin(&attempts) == 0);
	assert(attempts == RAETH_TRGMII_CALIBRATION_MAX_ATTEMPTS);
}

int
main(void)
{
	test_full_calibration_budget();
	test_exhaustion_is_stable();
	test_null_counter_fails_closed();
	test_one_attempt_from_partial_budget();
	puts("RAETH TRGMII bounded calibration policy: PASS");
	return 0;
}
