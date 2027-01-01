#include <assert.h>
#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <string.h>

#include "../gpio_led_write_policy.h"

struct fake_writer {
	int calls;
	char path[160];
	char text_value[64];
	int value;
	int status;
	int operation_errno;
};

static int
fake_write_int(void *opaque, const char *path, int value)
{
	struct fake_writer *fake = (struct fake_writer *)opaque;

	++fake->calls;
	snprintf(fake->path, sizeof(fake->path), "%s", path);
	fake->value = value;
	errno = fake->operation_errno;
	return fake->status;
}


static int
fake_write_string(void *opaque, const char *path, const char *value)
{
	struct fake_writer *fake = (struct fake_writer *)opaque;

	++fake->calls;
	snprintf(fake->path, sizeof(fake->path), "%s", path);
	snprintf(fake->text_value, sizeof(fake->text_value), "%s", value);
	errno = fake->operation_errno;
	return fake->status;
}

static void
test_valid_path_writes_and_restores_errno(void)
{
	struct fake_writer fake = { 0 };

	errno = EBUSY;
	assert(gpio_led_write_status("wifi", 1, fake_write_int, &fake) == 0);
	assert(errno == EBUSY);
	assert(fake.calls == 1);
	assert(strcmp(fake.path, "/sys/class/leds/wifi/brightness") == 0);
	assert(fake.value == 1);
}

static void
test_invalid_mapping_does_not_write(void)
{
	struct fake_writer fake = { 0 };

	assert(gpio_led_write_status(NULL, 1, fake_write_int, &fake) == EINVAL);
	assert(errno == EINVAL);
	assert(fake.calls == 0);
}

static void
test_oversized_path_does_not_write(void)
{
	struct fake_writer fake = { 0 };
	char long_name[160];

	memset(long_name, 'x', sizeof(long_name));
	long_name[sizeof(long_name) - 1] = '\0';
	assert(gpio_led_write_status(
		long_name, 1, fake_write_int, &fake) == ENAMETOOLONG);
	assert(errno == ENAMETOOLONG);
	assert(fake.calls == 0);
}

static void
test_positive_writer_status_is_preserved(void)
{
	struct fake_writer fake = { 0 };

	fake.status = EACCES;
	assert(gpio_led_write_status("wifi", 0, fake_write_int, &fake) == EACCES);
	assert(errno == EACCES);
	assert(fake.calls == 1);
}

static void
test_negative_errno_writer_conventions_are_normalized(void)
{
	struct fake_writer fake = { 0 };

	fake.status = -1;
	fake.operation_errno = EACCES;
	assert(gpio_led_write_status("wifi", 0, fake_write_int, &fake) == EACCES);
	assert(errno == EACCES);
	fake.status = -1;
	fake.operation_errno = 0;
	assert(gpio_led_write_status("wifi", 0, fake_write_int, &fake) == EIO);
	assert(errno == EIO);
	fake.status = -ENOSPC;
	fake.operation_errno = 0;
	assert(gpio_led_write_status("wifi", 0, fake_write_int, &fake) == ENOSPC);
	assert(errno == ENOSPC);
}

static void
test_unrepresentable_negative_status_becomes_eio(void)
{
	struct fake_writer fake = { 0 };

	fake.status = INT_MIN;
	assert(gpio_led_write_status("wifi", 0, fake_write_int, &fake) == EIO);
	assert(errno == EIO);
}

static void
test_missing_writer_is_rejected(void)
{
	errno = 0;
	assert(gpio_led_write_status("wifi", 1, NULL, NULL) == EINVAL);
	assert(errno == EINVAL);
}


static void
test_trigger_write_uses_expected_path_and_restores_errno(void)
{
	struct fake_writer fake = { 0 };

	errno = EBUSY;
	assert(gpio_led_trigger_write_status(
		"usb", "usb-host", fake_write_string, &fake) == 0);
	assert(errno == EBUSY);
	assert(fake.calls == 1);
	assert(strcmp(fake.path, "/sys/class/leds/usb/trigger") == 0);
	assert(strcmp(fake.text_value, "usb-host") == 0);
}

static void
test_trigger_write_rejects_missing_name_or_value(void)
{
	struct fake_writer fake = { 0 };

	assert(gpio_led_trigger_write_status(
		NULL, "none", fake_write_string, &fake) == EINVAL);
	assert(errno == EINVAL);
	assert(fake.calls == 0);
	assert(gpio_led_trigger_write_status(
		"usb", NULL, fake_write_string, &fake) == EINVAL);
	assert(errno == EINVAL);
	assert(fake.calls == 0);
}

static void
test_trigger_write_failure_preserves_errno(void)
{
	struct fake_writer fake = { 0 };

	fake.status = -1;
	fake.operation_errno = EACCES;
	assert(gpio_led_trigger_write_status(
		"usb", "none", fake_write_string, &fake) == EACCES);
	assert(errno == EACCES);
	assert(fake.calls == 1);
}

int
main(void)
{
	test_valid_path_writes_and_restores_errno();
	test_invalid_mapping_does_not_write();
	test_oversized_path_does_not_write();
	test_positive_writer_status_is_preserved();
	test_negative_errno_writer_conventions_are_normalized();
	test_unrepresentable_negative_status_becomes_eio();
	test_missing_writer_is_rejected();
	test_trigger_write_uses_expected_path_and_restores_errno();
	test_trigger_write_rejects_missing_name_or_value();
	test_trigger_write_failure_preserves_errno();
	puts("GPIO LED sysfs write error propagation policy: PASS");
	return 0;
}
