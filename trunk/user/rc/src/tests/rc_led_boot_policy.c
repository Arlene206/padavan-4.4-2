#include <assert.h>
#include <errno.h>
#include <stdio.h>

#include "../rc_led_boot_policy.h"

enum { TEST_LED_WIFI = 1, TEST_LED_POWER = 2, TEST_LED_ON = 1 };

struct fake_led_control {
	int calls;
	int led[2];
	int flag[2];
	int status[2];
	int operation_errno[2];
};

static int
fake_led_control(void *opaque, int gpio_led, int flag)
{
	struct fake_led_control *fake = (struct fake_led_control *)opaque;
	int index = fake->calls++;

	assert(index < 2);
	fake->led[index] = gpio_led;
	fake->flag[index] = flag;
	errno = fake->operation_errno[index];
	return fake->status[index];
}

static void
assert_both_leds_attempted(const struct fake_led_control *fake)
{
	assert(fake->calls == 2);
	assert(fake->led[0] == TEST_LED_WIFI);
	assert(fake->led[1] == TEST_LED_POWER);
	assert(fake->flag[0] == TEST_LED_ON);
	assert(fake->flag[1] == TEST_LED_ON);
}

static void
test_first_failure_is_preserved_and_second_led_is_attempted(void)
{
	struct fake_led_control fake = { 0 };
	int status;

	fake.status[0] = -1;
	fake.operation_errno[0] = EACCES;
	fake.status[1] = EPERM;
	fake.operation_errno[1] = EPERM;
	status = rc_led_boot_initialize_status(
		fake_led_control, &fake, TEST_LED_WIFI, TEST_LED_POWER, TEST_LED_ON);

	assert(status == EACCES);
	assert(errno == EACCES);
	assert_both_leds_attempted(&fake);
}

static void
test_power_indicator_failure_is_reported(void)
{
	struct fake_led_control fake = { 0 };
	int status;

	fake.status[1] = -1;
	fake.operation_errno[1] = ENODEV;
	status = rc_led_boot_initialize_status(
		fake_led_control, &fake, TEST_LED_WIFI, TEST_LED_POWER, TEST_LED_ON);

	assert(status == ENODEV);
	assert(errno == ENODEV);
	assert_both_leds_attempted(&fake);
}

static void
test_missing_errno_on_negative_failure_becomes_eio(void)
{
	struct fake_led_control fake = { 0 };
	int status;

	fake.status[0] = -1;
	status = rc_led_boot_initialize_status(
		fake_led_control, &fake, TEST_LED_WIFI, TEST_LED_POWER, TEST_LED_ON);

	assert(status == EIO);
	assert(errno == EIO);
	assert_both_leds_attempted(&fake);
}

static void
test_positive_status_remains_authoritative(void)
{
	struct fake_led_control fake = { 0 };
	int status;

	fake.status[0] = 23;
	fake.operation_errno[0] = EACCES;
	status = rc_led_boot_initialize_status(
		fake_led_control, &fake, TEST_LED_WIFI, TEST_LED_POWER, TEST_LED_ON);

	assert(status == 23);
	assert(errno == 23);
	assert_both_leds_attempted(&fake);
}

static void
test_success_preserves_incoming_errno(void)
{
	struct fake_led_control fake = { 0 };

	errno = EBUSY;
	assert(rc_led_boot_initialize_status(
		fake_led_control, &fake, TEST_LED_WIFI, TEST_LED_POWER, TEST_LED_ON) == 0);
	assert(errno == EBUSY);
	assert_both_leds_attempted(&fake);
}

static void
test_null_control_is_rejected(void)
{
	errno = 0;
	assert(rc_led_boot_initialize_status(
		NULL, NULL, TEST_LED_WIFI, TEST_LED_POWER, TEST_LED_ON) == EINVAL);
	assert(errno == EINVAL);
}

int
main(void)
{
	test_first_failure_is_preserved_and_second_led_is_attempted();
	test_power_indicator_failure_is_reported();
	test_missing_errno_on_negative_failure_becomes_eio();
	test_positive_status_remains_authoritative();
	test_success_preserves_incoming_errno();
	test_null_control_is_rejected();
	puts("PID 1 boot LED attempt and status propagation policy: PASS");
	return 0;
}
