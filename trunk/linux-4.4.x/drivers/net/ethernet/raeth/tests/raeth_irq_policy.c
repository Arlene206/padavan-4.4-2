#include <assert.h>
#include <errno.h>
#include <stdio.h>

#include "../raeth_irq_policy.h"

static void test_valid_irq_numbers_are_preserved(void)
{
	unsigned int resolved = 0xfeedU;

	assert(raeth_irq_resolve_status(0, &resolved) == 0);
	assert(resolved == 0U);

	resolved = 0xfeedU;
	assert(raeth_irq_resolve_status(37, &resolved) == 0);
	assert(resolved == 37U);
}

static void test_platform_irq_errors_are_propagated_without_wrapping(void)
{
	unsigned int resolved = 0xfeedU;

	assert(raeth_irq_resolve_status(-EAGAIN, &resolved) == -EAGAIN);
	assert(resolved == 0xfeedU);

	assert(raeth_irq_resolve_status(-ENXIO, &resolved) == -ENXIO);
	assert(resolved == 0xfeedU);

	assert(raeth_irq_resolve_status(-EIO, &resolved) == -EIO);
	assert(resolved == 0xfeedU);

	/* EPROBE_DEFER is 517 in Linux and must not wrap into an IRQ number. */
	assert(raeth_irq_resolve_status(-517, &resolved) == -517);
	assert(resolved == 0xfeedU);
}

static void test_irq3_tracking_matches_request_branch(void)
{
	/* Only the active RX-only RSS branch needs the third IRQ. */
	assert(raeth_irq3_is_required(1, 1, 0, 1, 1));
	assert(raeth_irq3_was_requested(1, 1, 0, 1, 1, 0));

	/* fe_int_enable() prefers TX/RX even when RX-only is also set. */
	assert(!raeth_irq3_is_required(1, 1, 1, 1, 1));
	assert(!raeth_irq3_is_required(1, 0, 0, 1, 1));
	assert(!raeth_irq3_is_required(0, 1, 0, 1, 1));
	assert(!raeth_irq3_is_required(1, 1, 0, 0, 1));
	assert(!raeth_irq3_is_required(1, 1, 0, 1, 0));
	assert(!raeth_irq3_was_requested(1, 1, 0, 1, 1, -EIO));
}

static void test_null_output_is_rejected(void)
{
	unsigned int resolved = 0xfeedU;

	assert(raeth_irq_resolve_status(5, NULL) == -EINVAL);
	assert(resolved == 0xfeedU);
}

int main(void)
{
	test_valid_irq_numbers_are_preserved();
	test_platform_irq_errors_are_propagated_without_wrapping();
	test_irq3_tracking_matches_request_branch();
	test_null_output_is_rejected();
	puts("RAETH platform IRQ errors propagate before unsigned conversion: PASS");
	return 0;
}
