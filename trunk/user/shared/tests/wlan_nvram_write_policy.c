#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include <string.h>

#include "wlan_nvram_write_policy.h"
#include "wlan_nvram_read_policy.h"

struct fake_nvram {
	int calls;
	int result;
	int failure_errno;
	char name[64];
	char value[32];
};

static int
fake_set(void *opaque, const char *name, const char *value)
{
	struct fake_nvram *fake = (struct fake_nvram *)opaque;

	fake->calls++;
	snprintf(fake->name, sizeof(fake->name), "%s", name);
	snprintf(fake->value, sizeof(fake->value), "%s", value);
	if (fake->result != 0)
		errno = fake->failure_errno;
	return fake->result;
}

static void
reset_fake(struct fake_nvram *fake)
{
	memset(fake, 0, sizeof(*fake));
}

static void
test_radio_band_names_and_values(void)
{
	struct fake_nvram fake;

	reset_fake(&fake);
	assert(wlan_nvram_write_value_status(0, "ssid", "router",
					     fake_set, &fake) == 0);
	assert(fake.calls == 1);
	assert(strcmp(fake.name, "rt_ssid") == 0);
	assert(strcmp(fake.value, "router") == 0);

	assert(wlan_nvram_write_value_status(1, "ssid", "fast-router",
					     fake_set, &fake) == 0);
	assert(fake.calls == 2);
	assert(strcmp(fake.name, "wl_ssid") == 0);
	assert(strcmp(fake.value, "fast-router") == 0);
}

static void
test_integer_values_use_checked_string_write(void)
{
	struct fake_nvram fake;

	reset_fake(&fake);
	assert(wlan_nvram_write_int_status(0, "stream_tx", -42,
					   fake_set, &fake) == 0);
	assert(fake.calls == 1);
	assert(strcmp(fake.name, "rt_stream_tx") == 0);
	assert(strcmp(fake.value, "-42") == 0);
}

static void
test_backend_errno_is_preserved(void)
{
	struct fake_nvram fake;

	reset_fake(&fake);
	fake.result = -1;
	fake.failure_errno = ENOSPC;
	assert(wlan_nvram_write_value_status(1, "ssid2", "encoded",
					     fake_set, &fake) == ENOSPC);
	assert(errno == ENOSPC);
	assert(fake.calls == 1);
}

static void
test_missing_errno_and_unexpected_positive_result_fail_closed(void)
{
	struct fake_nvram fake;

	reset_fake(&fake);
	fake.result = -1;
	fake.failure_errno = 0;
	assert(wlan_nvram_write_value_status(0, "gmode", "2",
					     fake_set, &fake) == EIO);
	assert(errno == EIO);

	reset_fake(&fake);
	fake.result = 1;
	fake.failure_errno = 0;
	assert(wlan_nvram_write_value_status(0, "gmode", "2",
					     fake_set, &fake) == EIO);
}

static void
test_invalid_arguments_do_not_touch_backend(void)
{
	struct fake_nvram fake;
	char long_name[70];

	reset_fake(&fake);
	assert(wlan_nvram_write_value_status(0, "ssid", "x", NULL, &fake) == EINVAL);
	assert(wlan_nvram_write_value_status(0, "ssid", NULL, fake_set, &fake) == EINVAL);
	assert(wlan_nvram_write_value_status(0, NULL, "x", fake_set, &fake) == EINVAL);
	assert(wlan_nvram_write_value_status(0, "", "x", fake_set, &fake) == EINVAL);

	memset(long_name, 'x', sizeof(long_name));
	long_name[sizeof(long_name) - 1] = '\0';
	assert(wlan_nvram_write_value_status(1, long_name, "x",
					     fake_set, &fake) == ENAMETOOLONG);
	assert(fake.calls == 0);
}

struct fake_nvram_reader {
	int calls;
	int result;
	int failure_errno;
	const char *value;
	char name[64];
};

static int
fake_get(void *opaque, const char *name, char **value)
{
	struct fake_nvram_reader *fake = (struct fake_nvram_reader *)opaque;

	fake->calls++;
	snprintf(fake->name, sizeof(fake->name), "%s", name);
	if (fake->result == 1)
		*value = (char *)fake->value;
	if (fake->result < 0)
		errno = fake->failure_errno;
	return fake->result;
}

static void
test_checked_read_preserves_band_and_tristate(void)
{
	struct fake_nvram_reader fake;
	char *value = NULL;
	char name[64];

	memset(&fake, 0, sizeof(fake));
	fake.result = 1;
	fake.value = "router-ssid";
	assert(wlan_nvram_param_name(0, "ssid", name, sizeof(name)) == 0);
	assert(wlan_nvram_read_value_status(name, &value, fake_get, &fake) == 1);
	assert(strcmp(fake.name, "rt_ssid") == 0);
	assert(value && strcmp(value, "router-ssid") == 0);

	memset(&fake, 0, sizeof(fake));
	fake.result = 0;
	value = (char *)1;
	assert(wlan_nvram_param_name(1, "gmode", name, sizeof(name)) == 0);
	assert(wlan_nvram_read_value_status(name, &value, fake_get, &fake) == 0);
	assert(strcmp(fake.name, "wl_gmode") == 0);
	assert(value == NULL);
}

static void
test_checked_read_errors_fail_closed(void)
{
	struct fake_nvram_reader fake;
	char *value = NULL;

	memset(&fake, 0, sizeof(fake));
	fake.result = -1;
	fake.failure_errno = EIO;
	assert(wlan_nvram_read_value_status("rt_ssid", &value,
					    fake_get, &fake) == -1);
	assert(errno == EIO && value == NULL);

	memset(&fake, 0, sizeof(fake));
	fake.result = -1;
	fake.failure_errno = 0;
	assert(wlan_nvram_read_value_status("rt_ssid", &value,
					    fake_get, &fake) == -1);
	assert(errno == EIO && value == NULL);

	memset(&fake, 0, sizeof(fake));
	fake.result = 2;
	assert(wlan_nvram_read_value_status("rt_ssid", &value,
					    fake_get, &fake) == -1);
	assert(errno == EIO && value == NULL);
}

static void
test_checked_read_invalid_arguments_fail_closed(void)
{
	struct fake_nvram_reader fake;
	char *value = NULL;

	memset(&fake, 0, sizeof(fake));
	assert(wlan_nvram_read_value_status(NULL, &value, fake_get, &fake) == -1);
	assert(errno == EINVAL);
	assert(wlan_nvram_read_value_status("rt_ssid", NULL, fake_get, &fake) == -1);
	assert(errno == EINVAL);
	assert(wlan_nvram_read_value_status("rt_ssid", &value, NULL, &fake) == -1);
	assert(errno == EINVAL);
	assert(fake.calls == 0);
}

int
main(void)
{
	test_radio_band_names_and_values();
	test_integer_values_use_checked_string_write();
	test_backend_errno_is_preserved();
	test_missing_errno_and_unexpected_positive_result_fail_closed();
	test_invalid_arguments_do_not_touch_backend();
	test_checked_read_preserves_band_and_tristate();
	test_checked_read_errors_fail_closed();
	test_checked_read_invalid_arguments_fail_closed();
	puts("WLAN NVRAM checked read/write policy regression: PASS");
	return 0;
}
