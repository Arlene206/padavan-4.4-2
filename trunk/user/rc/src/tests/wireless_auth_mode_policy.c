#include <assert.h>
#include <errno.h>
#include <stdio.h>

#include "wireless_auth_mode_policy.h"

static void
test_supported_enterprise_modes_require_authenticator(void)
{
	static const char *const modes[] = { "wpa", "wpa2", "radius" };
	int required;
	unsigned int i;

	for (i = 0; i < sizeof(modes) / sizeof(modes[0]); ++i) {
		required = 0;
		assert(wireless_auth_mode_resolve_status(0, modes[i], &required) == 0);
		assert(required == 1);
	}
}

static void
test_non_enterprise_and_missing_modes_keep_legacy_behavior(void)
{
	static const char *const modes[] = { "", "open", "psk", "wep", "wpa3" };
	int required = 1;
	unsigned int i;

	for (i = 0; i < sizeof(modes) / sizeof(modes[0]); ++i) {
		required = 1;
		assert(wireless_auth_mode_resolve_status(0, modes[i], &required) == 0);
		assert(required == 0);
	}
}

static void
test_nvram_errors_and_null_snapshots_fail_closed(void)
{
	static const int errors[] = { -1, EIO, EACCES, ENODEV, ETIMEDOUT };
	unsigned int i;
	int required;

	for (i = 0; i < sizeof(errors) / sizeof(errors[0]); ++i) {
		required = 1;
		assert(wireless_auth_mode_resolve_status(errors[i], "wpa", &required) ==
		       errors[i]);
		assert(required == 0);
	}

	required = 1;
	assert(wireless_auth_mode_resolve_status(0, NULL, &required) == EIO);
	assert(required == 0);
	assert(wireless_auth_mode_resolve_status(EIO, NULL, &required) == EIO);
	assert(wireless_auth_mode_resolve_status(0, "wpa", NULL) == EINVAL);
}

int
main(void)
{
	test_supported_enterprise_modes_require_authenticator();
	test_non_enterprise_and_missing_modes_keep_legacy_behavior();
	test_nvram_errors_and_null_snapshots_fail_closed();
	puts("Wireless 802.1X authentication-selector checked-read policy: PASS");
	return 0;
}
