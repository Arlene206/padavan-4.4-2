#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include <string.h>

#include "httpd_auth_nvram_policy.h"

struct fake_nvram {
	const char *username;
	const char *password;
	int fail_read_at;
	int failure_errno;
	int begin_status;
	int end_status;
	int end_errno;
	int reads;
	int begins;
	int ends;
	char cache[128];
};

static int
fake_begin(void *opaque)
{
	struct fake_nvram *fake = (struct fake_nvram *)opaque;
	++fake->begins;
	if (fake->begin_status != 0) {
		errno = fake->failure_errno;
		return -1;
	}
	return 0;
}

static int
fake_get(void *opaque, const char *name, char **value)
{
	struct fake_nvram *fake = (struct fake_nvram *)opaque;
	const char *source;
	int index = fake->reads++;

	assert(index < 2);
	if (index == fake->fail_read_at) {
		errno = fake->failure_errno;
		return -1;
	}
	if (strcmp(name, "http_username") == 0)
		source = fake->username;
	else {
		assert(strcmp(name, "http_passwd") == 0);
		source = fake->password;
	}
	if (source == NULL) {
		*value = NULL;
		return 0;
	}
	assert(strlen(source) < sizeof(fake->cache));
	snprintf(fake->cache, sizeof(fake->cache), "%s", source);
	*value = fake->cache;
	return 1;
}

static int
fake_end(void *opaque)
{
	struct fake_nvram *fake = (struct fake_nvram *)opaque;
	++fake->ends;
	if (fake->end_status != 0) {
		errno = fake->end_errno;
		return -1;
	}
	return 0;
}

static int
snapshot(struct fake_nvram *fake, char *username, size_t username_size,
         char *password, size_t password_size)
{
	return httpd_auth_nvram_snapshot_credentials(
		"http_username", "http_passwd", username, username_size,
		password, password_size, fake_begin, fake_get, fake_end, fake);
}

static void
test_credentials_are_copied_before_cache_reuse(void)
{
	struct fake_nvram fake;
	char username[32], password[32];

	memset(&fake, 0, sizeof(fake));
	fake.fail_read_at = -1;
	fake.username = "admin";
	fake.password = "secret";
	assert(snapshot(&fake, username, sizeof(username),
			password, sizeof(password)) == 0);
	assert(strcmp(username, "admin") == 0);
	assert(strcmp(password, "secret") == 0);
	assert(fake.begins == 1 && fake.reads == 2 && fake.ends == 1);
}

static void
test_missing_keys_keep_legacy_empty_defaults(void)
{
	struct fake_nvram fake;
	char username[32] = "stale-user", password[32] = "stale-pass";

	memset(&fake, 0, sizeof(fake));
	fake.fail_read_at = -1;
	assert(snapshot(&fake, username, sizeof(username),
			password, sizeof(password)) == 0);
	assert(username[0] == '\0' && password[0] == '\0');
	assert(fake.reads == 2 && fake.ends == 1);
}

static void
test_username_read_error_invalidates_pair(void)
{
	struct fake_nvram fake;
	char username[32] = "stale-user", password[32] = "stale-pass";

	memset(&fake, 0, sizeof(fake));
	fake.fail_read_at = 0;
	fake.failure_errno = EACCES;
	fake.username = "admin";
	fake.password = "secret";
	assert(snapshot(&fake, username, sizeof(username),
			password, sizeof(password)) == EACCES);
	assert(username[0] == '\0' && password[0] == '\0');
	assert(fake.reads == 1 && fake.ends == 1);
}

static void
test_password_read_error_discards_username_snapshot(void)
{
	struct fake_nvram fake;
	char username[32] = "stale-user", password[32] = "stale-pass";

	memset(&fake, 0, sizeof(fake));
	fake.fail_read_at = 1;
	fake.failure_errno = EIO;
	fake.username = "admin";
	fake.password = "secret";
	assert(snapshot(&fake, username, sizeof(username),
			password, sizeof(password)) == EIO);
	assert(username[0] == '\0' && password[0] == '\0');
	assert(fake.reads == 2 && fake.ends == 1);
}

static void
test_missing_errno_and_unknown_read_status_fail_closed(void)
{
	struct fake_nvram fake;
	char username[32], password[32];

	memset(&fake, 0, sizeof(fake));
	fake.fail_read_at = 0;
	fake.failure_errno = 0;
	assert(snapshot(&fake, username, sizeof(username),
			password, sizeof(password)) == EIO);
	assert(username[0] == '\0' && password[0] == '\0');
	assert(httpd_auth_nvram_read_status(2, 0) == EIO);
}

static void
test_transaction_begin_failure_does_not_read_or_end(void)
{
	struct fake_nvram fake;
	char username[32] = "stale-user", password[32] = "stale-pass";

	memset(&fake, 0, sizeof(fake));
	fake.begin_status = -1;
	fake.failure_errno = EBUSY;
	assert(snapshot(&fake, username, sizeof(username),
			password, sizeof(password)) == EBUSY);
	assert(username[0] == '\0' && password[0] == '\0');
	assert(fake.begins == 1 && fake.reads == 0 && fake.ends == 0);
}

static void
test_transaction_end_failure_invalidates_pair(void)
{
	struct fake_nvram fake;
	char username[32], password[32];

	memset(&fake, 0, sizeof(fake));
	fake.fail_read_at = -1;
	fake.username = "admin";
	fake.password = "secret";
	fake.end_status = -1;
	fake.end_errno = EIO;
	assert(snapshot(&fake, username, sizeof(username),
			password, sizeof(password)) == EIO);
	assert(username[0] == '\0' && password[0] == '\0');
	assert(fake.begins == 1 && fake.reads == 2 && fake.ends == 1);
}

static void
test_primary_read_error_wins_over_end_error(void)
{
	struct fake_nvram fake;
	char username[32], password[32];

	memset(&fake, 0, sizeof(fake));
	fake.fail_read_at = 0;
	fake.failure_errno = EACCES;
	fake.end_status = -1;
	fake.end_errno = EIO;
	assert(snapshot(&fake, username, sizeof(username),
			password, sizeof(password)) == EACCES);
	assert(username[0] == '\0' && password[0] == '\0');
	assert(fake.ends == 1);
}

static void
test_oversized_credential_invalidates_pair(void)
{
	struct fake_nvram fake;
	char username[5], password[32];

	memset(&fake, 0, sizeof(fake));
	fake.fail_read_at = -1;
	fake.username = "admin";
	fake.password = "secret";
	assert(snapshot(&fake, username, sizeof(username),
			password, sizeof(password)) == ENAMETOOLONG);
	assert(username[0] == '\0' && password[0] == '\0');
	assert(fake.ends == 1);
}

static void
test_invalid_arguments_fail_closed(void)
{
	struct fake_nvram fake;
	char username[32] = "stale-user", password[32] = "stale-pass";

	memset(&fake, 0, sizeof(fake));
	assert(httpd_auth_nvram_snapshot_credentials(
		NULL, "http_passwd", username, sizeof(username),
		password, sizeof(password), fake_begin, fake_get, fake_end, &fake) == EINVAL);
	assert(username[0] == '\0' && password[0] == '\0');
	assert(fake.begins == 0 && fake.reads == 0 && fake.ends == 0);
}

static void
test_account_update_status_preserves_operation_errors(void)
{
	assert(httpd_auth_account_update_status(0, 0) == 0);
	assert(httpd_auth_account_update_status(EACCES, 0) == EACCES);
	assert(httpd_auth_account_update_status(-1, ENOSPC) == ENOSPC);
	assert(httpd_auth_account_update_status(-1, 0) == EIO);
}


struct fake_pair_nvram {
	char mode[16];
	char user[64];
	char gateway[64];
	char password[64];
	char ppp_username[64];
	char ppp_password[64];
	char cache[64];
	int have_mode;
	int have_user;
	int have_gateway;
	int have_password;
	int have_ppp_username;
	int have_ppp_password;
	int active;
	int fail_read_at;
	int fail_write_at;
	int fail_rollback_at;
	int end_status;
	int begin_status;
	int reads;
	int writes;
	int begins;
	int ends;
};

static void
pair_fixture_init(struct fake_pair_nvram *fake)
{
	memset(fake, 0, sizeof(*fake));
	snprintf(fake->mode, sizeof(fake->mode), "%s", "1");
	snprintf(fake->user, sizeof(fake->user), "%s", "old-user");
	snprintf(fake->gateway, sizeof(fake->gateway), "%s", "192.0.2.1");
	snprintf(fake->password, sizeof(fake->password), "%s", "old-secret");
	snprintf(fake->ppp_username, sizeof(fake->ppp_username), "%s", "old-ppp-user");
	snprintf(fake->ppp_password, sizeof(fake->ppp_password), "%s", "old-ppp-secret");
	fake->have_mode = 1;
	fake->have_user = 1;
	fake->have_gateway = 1;
	fake->have_password = 1;
	fake->have_ppp_username = 1;
	fake->have_ppp_password = 1;
	fake->fail_read_at = -1;
	fake->fail_write_at = -1;
	fake->fail_rollback_at = -1;
}

static int
pair_begin(void *opaque)
{
	struct fake_pair_nvram *fake = (struct fake_pair_nvram *)opaque;

	fake->begins++;
	if (fake->begin_status != 0)
		return fake->begin_status;
	if (fake->active)
		return EBUSY;
	fake->active = 1;
	return 0;
}

static int
pair_get(void *opaque, const char *name, char **value)
{
	struct fake_pair_nvram *fake = (struct fake_pair_nvram *)opaque;
	const char *stored = NULL;
	int present = 0;
	int index = fake->reads++;

	assert(fake->active);
	if (index == fake->fail_read_at) {
		errno = EIO;
		return -1;
	}
	if (strcmp(name, "wan_auth_mode") == 0) {
		stored = fake->mode;
		present = fake->have_mode;
	} else if (strcmp(name, "wan_auth_user") == 0) {
		stored = fake->user;
		present = fake->have_user;
	} else if (strcmp(name, "wan_auth_host") == 0) {
		stored = fake->gateway;
		present = fake->have_gateway;
	} else if (strcmp(name, "wan_auth_pass") == 0) {
		stored = fake->password;
		present = fake->have_password;
	} else if (strcmp(name, "wan_pppoe_username") == 0) {
		stored = fake->ppp_username;
		present = fake->have_ppp_username;
	} else {
		assert(strcmp(name, "wan_pppoe_passwd") == 0);
		stored = fake->ppp_password;
		present = fake->have_ppp_password;
	}
	if (!present) {
		*value = NULL;
		return 0;
	}
	snprintf(fake->cache, sizeof(fake->cache), "%s", stored);
	*value = fake->cache;
	return 1;
}

static int
pair_set(void *opaque, const char *name, const char *value)
{
	struct fake_pair_nvram *fake = (struct fake_pair_nvram *)opaque;
	int index = fake->writes++;

	assert(fake->active);
	if (index == fake->fail_write_at) {
		errno = EACCES;
		return -1;
	}
	if (index == fake->fail_rollback_at) {
		errno = EIO;
		return -1;
	}
	if (strcmp(name, "wan_auth_mode") == 0) {
		if (!value) {
			fake->have_mode = 0;
			fake->mode[0] = '\0';
		} else {
			snprintf(fake->mode, sizeof(fake->mode), "%s", value);
			fake->have_mode = 1;
		}
	} else if (strcmp(name, "wan_auth_user") == 0) {
		if (!value) {
			fake->have_user = 0;
			fake->user[0] = '\0';
		} else {
			snprintf(fake->user, sizeof(fake->user), "%s", value);
			fake->have_user = 1;
		}
	} else if (strcmp(name, "wan_auth_host") == 0) {
		if (!value) {
			fake->have_gateway = 0;
			fake->gateway[0] = '\0';
		} else {
			snprintf(fake->gateway, sizeof(fake->gateway), "%s", value);
			fake->have_gateway = 1;
		}
	} else if (strcmp(name, "wan_auth_pass") == 0) {
		if (!value) {
			fake->have_password = 0;
			fake->password[0] = '\0';
		} else {
			snprintf(fake->password, sizeof(fake->password), "%s", value);
			fake->have_password = 1;
		}
	} else if (strcmp(name, "wan_pppoe_username") == 0) {
		if (!value) {
			fake->have_ppp_username = 0;
			fake->ppp_username[0] = '\0';
		} else {
			snprintf(fake->ppp_username, sizeof(fake->ppp_username), "%s", value);
			fake->have_ppp_username = 1;
		}
	} else {
		assert(strcmp(name, "wan_pppoe_passwd") == 0);
		if (!value) {
			fake->have_ppp_password = 0;
			fake->ppp_password[0] = '\0';
		} else {
			snprintf(fake->ppp_password, sizeof(fake->ppp_password), "%s", value);
			fake->have_ppp_password = 1;
		}
	}
	return 0;
}

static int
pair_end(void *opaque)
{
	struct fake_pair_nvram *fake = (struct fake_pair_nvram *)opaque;

	fake->ends++;
	if (!fake->active)
		return EINVAL;
	fake->active = 0;
	return fake->end_status;
}

static int
run_pair_update(struct fake_pair_nvram *fake,
                const char *gateway, const char *password, int *changed)
{
	return httpd_auth_nvram_update_pair(
		"wan_auth_host", gateway, "wan_auth_pass", password,
		pair_begin, pair_get, pair_set, pair_end, fake, changed);
}

static void
test_pair_begin_failure_does_not_read_or_end(void)
{
	struct fake_pair_nvram fake;
	int changed = 1;

	pair_fixture_init(&fake);
	fake.begin_status = EBUSY;
	assert(run_pair_update(&fake, "198.51.100.12", "new-secret", &changed) == EBUSY);
	assert(changed == 0 && fake.begins == 1 && fake.reads == 0);
	assert(fake.writes == 0 && fake.ends == 0 && !fake.active);
}

static void
test_pair_update_writes_both_keys_under_one_transaction(void)
{
	struct fake_pair_nvram fake;
	int changed = 0;

	pair_fixture_init(&fake);
	assert(run_pair_update(&fake, "198.51.100.7", "new-secret", &changed) == 0);
	assert(changed == 1);
	assert(strcmp(fake.gateway, "198.51.100.7") == 0);
	assert(strcmp(fake.password, "new-secret") == 0);
	assert(fake.begins == 1 && fake.reads == 2 && fake.writes == 2);
	assert(fake.ends == 1 && !fake.active);
}

static void
test_pair_update_unchanged_values_do_not_write(void)
{
	struct fake_pair_nvram fake;
	int changed = 1;

	pair_fixture_init(&fake);
	assert(run_pair_update(&fake, "192.0.2.1", "old-secret", &changed) == 0);
	assert(changed == 0 && fake.writes == 0);
	assert(fake.begins == 1 && fake.reads == 2 && fake.ends == 1);
}

static void
test_second_pair_write_failure_rolls_back_both_values(void)
{
	struct fake_pair_nvram fake;
	int changed = 1;

	pair_fixture_init(&fake);
	fake.fail_write_at = 1;
	assert(run_pair_update(&fake, "198.51.100.8", "new-secret", &changed) == EACCES);
	assert(changed == 0);
	assert(strcmp(fake.gateway, "192.0.2.1") == 0);
	assert(strcmp(fake.password, "old-secret") == 0);
	assert(fake.writes == 4 && fake.ends == 1 && !fake.active);
}

static void
test_pair_read_failure_prevents_all_writes(void)
{
	struct fake_pair_nvram fake;
	int changed = 1;

	pair_fixture_init(&fake);
	fake.fail_read_at = 1;
	assert(run_pair_update(&fake, "198.51.100.9", "new-secret", &changed) == EIO);
	assert(changed == 0 && fake.writes == 0);
	assert(fake.reads == 2 && fake.ends == 1 && !fake.active);
	assert(strcmp(fake.gateway, "192.0.2.1") == 0);
	assert(strcmp(fake.password, "old-secret") == 0);
}

static void
test_pair_rollback_failure_reports_possible_partial_change(void)
{
	struct fake_pair_nvram fake;
	int changed = 0;

	pair_fixture_init(&fake);
	fake.fail_write_at = 1;
	fake.fail_rollback_at = 3;
	assert(run_pair_update(&fake, "198.51.100.10", "new-secret", &changed) == EIO);
	assert(changed == 1);
	assert(strcmp(fake.gateway, "198.51.100.10") == 0);
	assert(strcmp(fake.password, "old-secret") == 0);
	assert(fake.ends == 1 && !fake.active);
}

static void
test_pair_end_failure_reports_committed_runtime_change(void)
{
	struct fake_pair_nvram fake;
	int changed = 0;

	pair_fixture_init(&fake);
	fake.end_status = EIO;
	assert(run_pair_update(&fake, "198.51.100.11", "new-secret", &changed) == EIO);
	assert(changed == 1);
	assert(strcmp(fake.gateway, "198.51.100.11") == 0);
	assert(strcmp(fake.password, "new-secret") == 0);
	assert(fake.ends == 1 && !fake.active);
}

static void
test_single_posted_pair_member_preserves_other_member(void)
{
	struct fake_pair_nvram fake;
	int changed = 0;

	pair_fixture_init(&fake);
	assert(run_pair_update(&fake, NULL, "replacement-secret", &changed) == 0);
	assert(changed == 1 && fake.writes == 1);
	assert(strcmp(fake.gateway, "192.0.2.1") == 0);
	assert(strcmp(fake.password, "replacement-secret") == 0);
}


static int
run_auth_group_update(struct fake_pair_nvram *fake,
                      const char *mode, const char *user,
                      const char *host, const char *password,
                      int *changed)
{
	const struct httpd_auth_nvram_update updates[4] = {
		{ "wan_auth_mode", mode },
		{ "wan_auth_user", user },
		{ "wan_auth_host", host },
		{ "wan_auth_pass", password }
	};

	return httpd_auth_nvram_update_group(
		updates, 4, pair_begin, pair_get, pair_set, pair_end, fake, changed);
}

static void
test_four_auth_fields_update_under_one_transaction(void)
{
	struct fake_pair_nvram fake;
	int changed = 0;

	pair_fixture_init(&fake);
	assert(run_auth_group_update(&fake, "2", "new-user", "198.51.100.5",
	                             "new-secret", &changed) == 0);
	assert(changed == 1);
	assert(strcmp(fake.mode, "2") == 0);
	assert(strcmp(fake.user, "new-user") == 0);
	assert(strcmp(fake.gateway, "198.51.100.5") == 0);
	assert(strcmp(fake.password, "new-secret") == 0);
	assert(fake.begins == 1 && fake.reads == 4 && fake.writes == 4);
	assert(fake.ends == 1 && !fake.active);
}

static void
test_four_auth_fields_second_or_later_write_failure_rolls_back_all(void)
{
	struct fake_pair_nvram fake;
	int changed = 1;

	pair_fixture_init(&fake);
	fake.fail_write_at = 2;
	assert(run_auth_group_update(&fake, "2", "new-user", "198.51.100.6",
	                             "new-secret", &changed) == EACCES);
	assert(changed == 0);
	assert(strcmp(fake.mode, "1") == 0);
	assert(strcmp(fake.user, "old-user") == 0);
	assert(strcmp(fake.gateway, "192.0.2.1") == 0);
	assert(strcmp(fake.password, "old-secret") == 0);
	assert(fake.writes == 6 && fake.ends == 1 && !fake.active);
}

static void
test_four_auth_fields_rollback_failure_reports_possible_partial_update(void)
{
	struct fake_pair_nvram fake;
	int changed = 0;

	pair_fixture_init(&fake);
	fake.fail_write_at = 2;
	fake.fail_rollback_at = 4;
	assert(run_auth_group_update(&fake, "2", "new-user", "198.51.100.7",
	                             "new-secret", &changed) == EIO);
	assert(changed == 1);
	assert(strcmp(fake.mode, "1") == 0);
	assert(strcmp(fake.user, "new-user") == 0);
	assert(strcmp(fake.gateway, "192.0.2.1") == 0);
	assert(strcmp(fake.password, "old-secret") == 0);
	assert(fake.ends == 1 && !fake.active);
}

static void
test_one_auth_field_submission_preserves_other_three(void)
{
	struct fake_pair_nvram fake;
	int changed = 0;

	pair_fixture_init(&fake);
	assert(run_auth_group_update(&fake, NULL, "replacement-user", NULL,
	                             NULL, &changed) == 0);
	assert(changed == 1 && fake.writes == 1);
	assert(strcmp(fake.mode, "1") == 0);
	assert(strcmp(fake.user, "replacement-user") == 0);
	assert(strcmp(fake.gateway, "192.0.2.1") == 0);
	assert(strcmp(fake.password, "old-secret") == 0);
	assert(fake.begins == 1 && fake.ends == 1 && !fake.active);
}


static int
run_full_wan_credential_group(struct fake_pair_nvram *fake,
                              const char *mode, const char *user,
                              const char *host, const char *password,
                              const char *ppp_username,
                              const char *ppp_password, int *changed)
{
	const struct httpd_auth_nvram_update updates[6] = {
		{ "wan_auth_mode", mode },
		{ "wan_auth_user", user },
		{ "wan_auth_host", host },
		{ "wan_auth_pass", password },
		{ "wan_pppoe_username", ppp_username },
		{ "wan_pppoe_passwd", ppp_password }
	};

	return httpd_auth_nvram_update_group(
		updates, 6, pair_begin, pair_get, pair_set, pair_end, fake, changed);
}

static void
test_wan_auth_and_ppp_credentials_share_one_transaction(void)
{
	struct fake_pair_nvram fake;
	int changed = 0;

	pair_fixture_init(&fake);
	assert(run_full_wan_credential_group(
		&fake, "2", "new-user", "198.51.100.15", "new-secret",
		"new-ppp-user", "new-ppp-secret", &changed) == 0);
	assert(changed == 1);
	assert(strcmp(fake.mode, "2") == 0);
	assert(strcmp(fake.user, "new-user") == 0);
	assert(strcmp(fake.gateway, "198.51.100.15") == 0);
	assert(strcmp(fake.password, "new-secret") == 0);
	assert(strcmp(fake.ppp_username, "new-ppp-user") == 0);
	assert(strcmp(fake.ppp_password, "new-ppp-secret") == 0);
	assert(fake.begins == 1 && fake.reads == 6 && fake.writes == 6);
	assert(fake.ends == 1 && !fake.active);
}

static void
test_ppp_password_write_failure_rolls_back_all_wan_credentials(void)
{
	struct fake_pair_nvram fake;
	int changed = 1;

	pair_fixture_init(&fake);
	fake.fail_write_at = 5;
	assert(run_full_wan_credential_group(
		&fake, "2", "new-user", "198.51.100.16", "new-secret",
		"new-ppp-user", "new-ppp-secret", &changed) == EACCES);
	assert(changed == 0);
	assert(strcmp(fake.mode, "1") == 0);
	assert(strcmp(fake.user, "old-user") == 0);
	assert(strcmp(fake.gateway, "192.0.2.1") == 0);
	assert(strcmp(fake.password, "old-secret") == 0);
	assert(strcmp(fake.ppp_username, "old-ppp-user") == 0);
	assert(strcmp(fake.ppp_password, "old-ppp-secret") == 0);
	assert(fake.writes == 12 && fake.ends == 1 && !fake.active);
}

static void
test_ppp_username_submission_preserves_all_other_wan_credentials(void)
{
	struct fake_pair_nvram fake;
	int changed = 0;

	pair_fixture_init(&fake);
	assert(run_full_wan_credential_group(
		&fake, NULL, NULL, NULL, NULL, "replacement-ppp-user", NULL,
		&changed) == 0);
	assert(changed == 1 && fake.reads == 1 && fake.writes == 1);
	assert(strcmp(fake.mode, "1") == 0);
	assert(strcmp(fake.user, "old-user") == 0);
	assert(strcmp(fake.gateway, "192.0.2.1") == 0);
	assert(strcmp(fake.password, "old-secret") == 0);
	assert(strcmp(fake.ppp_username, "replacement-ppp-user") == 0);
	assert(strcmp(fake.ppp_password, "old-ppp-secret") == 0);
}


int
main(void)
{
	test_credentials_are_copied_before_cache_reuse();
	test_missing_keys_keep_legacy_empty_defaults();
	test_username_read_error_invalidates_pair();
	test_password_read_error_discards_username_snapshot();
	test_missing_errno_and_unknown_read_status_fail_closed();
	test_transaction_begin_failure_does_not_read_or_end();
	test_transaction_end_failure_invalidates_pair();
	test_primary_read_error_wins_over_end_error();
	test_oversized_credential_invalidates_pair();
	test_invalid_arguments_fail_closed();
	test_account_update_status_preserves_operation_errors();
	test_pair_begin_failure_does_not_read_or_end();
	test_wan_auth_and_ppp_credentials_share_one_transaction();
	test_ppp_password_write_failure_rolls_back_all_wan_credentials();
	test_ppp_username_submission_preserves_all_other_wan_credentials();
	test_four_auth_fields_update_under_one_transaction();
	test_four_auth_fields_second_or_later_write_failure_rolls_back_all();
	test_four_auth_fields_rollback_failure_reports_possible_partial_update();
	test_one_auth_field_submission_preserves_other_three();
	test_pair_update_writes_both_keys_under_one_transaction();
	test_pair_update_unchanged_values_do_not_write();
	test_second_pair_write_failure_rolls_back_both_values();
	test_pair_read_failure_prevents_all_writes();
	test_pair_rollback_failure_reports_possible_partial_change();
	test_pair_end_failure_reports_committed_runtime_change();
	test_single_posted_pair_member_preserves_other_member();
	puts("HTTPD checked credential snapshot regression: PASS");
	return 0;
}
