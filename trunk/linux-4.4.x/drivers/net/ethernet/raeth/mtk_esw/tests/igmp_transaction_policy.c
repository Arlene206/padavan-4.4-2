#include <assert.h>
#include <errno.h>
#include <stdio.h>

#include "../igmp_transaction_policy.h"

struct mock_hardware {
	unsigned int *software_state;
	unsigned int hardware_state;
	unsigned int calls;
	unsigned int fail_calls_mask;
};

static int
mock_apply(void *context)
{
	struct mock_hardware *mock = context;
	unsigned int call_bit;

	mock->calls++;
	call_bit = 1U << (mock->calls - 1U);
	if (mock->fail_calls_mask & call_bit) {
		/* Model partial register writes before an MDIO failure. */
		mock->hardware_state = 0xFFFFFFFFU;
		return -EIO;
	}

	mock->hardware_state = *mock->software_state;
	return 0;
}

static void
test_unchanged_clean_state_skips_hardware(void)
{
	unsigned int state = 1U;
	int dirty = 0;
	struct mock_hardware mock = { &state, 1U, 0U, 0U };

	assert(mtk_esw_igmp_apply_transaction(&state, 1U, &dirty,
					      mock_apply, &mock) == 0);
	assert(state == 1U);
	assert(mock.hardware_state == 1U);
	assert(mock.calls == 0U);
	assert(dirty == 0);
}

static void
test_successful_update_commits_state(void)
{
	unsigned int state = 0U;
	int dirty = 0;
	struct mock_hardware mock = { &state, 0U, 0U, 0U };

	assert(mtk_esw_igmp_apply_transaction(&state, 1U, &dirty,
					      mock_apply, &mock) == 0);
	assert(state == 1U);
	assert(mock.hardware_state == 1U);
	assert(mock.calls == 1U);
	assert(dirty == 0);
}

static void
test_failed_update_reapplies_previous_state(void)
{
	unsigned int state = 0U;
	int dirty = 0;
	struct mock_hardware mock = { &state, 0U, 0U, 1U };

	assert(mtk_esw_igmp_apply_transaction(&state, 1U, &dirty,
					      mock_apply, &mock) == -EIO);
	assert(state == 0U);
	assert(mock.hardware_state == 0U);
	assert(mock.calls == 2U);
	assert(dirty == 0);
}

static void
test_failed_recovery_marks_state_dirty_and_same_value_retries(void)
{
	unsigned int state = 0U;
	int dirty = 0;
	struct mock_hardware mock = { &state, 0U, 0U, 3U };

	assert(mtk_esw_igmp_apply_transaction(&state, 1U, &dirty,
					      mock_apply, &mock) == -EIO);
	assert(state == 0U);
	assert(mock.hardware_state == 0xFFFFFFFFU);
	assert(mock.calls == 2U);
	assert(dirty == 1);

	/* The selector is unchanged, but dirty hardware must be reprogrammed. */
	mock.fail_calls_mask = 0U;
	assert(mtk_esw_igmp_apply_transaction(&state, 0U, &dirty,
					      mock_apply, &mock) == 0);
	assert(state == 0U);
	assert(mock.hardware_state == 0U);
	assert(mock.calls == 3U);
	assert(dirty == 0);
}

static void
test_invalid_callbacks_are_rejected(void)
{
	unsigned int state = 0U;
	int dirty = 0;

	assert(mtk_esw_igmp_apply_transaction(0, 1U, &dirty,
					      mock_apply, 0) == -EINVAL);
	assert(mtk_esw_igmp_apply_transaction(&state, 1U, 0,
					      mock_apply, 0) == -EINVAL);
	assert(mtk_esw_igmp_apply_transaction(&state, 1U, &dirty,
					      0, 0) == -EINVAL);
}

int
main(void)
{
	test_unchanged_clean_state_skips_hardware();
	test_successful_update_commits_state();
	test_failed_update_reapplies_previous_state();
	test_failed_recovery_marks_state_dirty_and_same_value_retries();
	test_invalid_callbacks_are_rejected();
	puts("MTK ESW IGMP/MLD hardware rollback transaction policy: PASS");
	return 0;
}
