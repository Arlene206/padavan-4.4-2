#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
#include "passwd_temp_file_policy.h"
#include "router_account_nvram_policy.h"

static int rename_calls;
static int fail_rename_first;
static int fail_rename_second;

static int
injected_rename(const char *old_path, const char *new_path)
{
	rename_calls++;
	if (rename_calls == fail_rename_first ||
	    rename_calls == fail_rename_second) {
		errno = EIO;
		return -1;
	}
	return rename(old_path, new_path);
}

static void
write_text_file(const char *path, const char *contents)
{
	FILE *stream = fopen(path, "w");
	assert(stream != NULL);
	assert(fputs(contents, stream) >= 0);
	assert(fclose(stream) == 0);
}

static void
assert_text_file(const char *path, const char *expected)
{
	char buffer[128];
	FILE *stream = fopen(path, "r");
	assert(stream != NULL);
	assert(fgets(buffer, sizeof(buffer), stream) != NULL);
	assert(strcmp(buffer, expected) == 0);
	assert(fclose(stream) == 0);
}

struct passwd_transaction_fixture {
	char directory[256];
	char staged_passwd[320];
	char staged_group[320];
	char staged_shadow[320];
	char live_passwd[320];
	char live_group[320];
	char live_shadow[320];
	char backup_passwd[320];
	char backup_group[320];
	char backup_shadow[320];
	passwd_file_update_t updates[3];
};

static void
fixture_init(struct passwd_transaction_fixture *fixture)
{
	char directory_template[] = "/tmp/.padavan-passwd-transaction.XXXXXX";
	char *directory;
	int had_original;

	directory = mkdtemp(directory_template);
	assert(directory != NULL);
	assert(strlen(directory) < sizeof(fixture->directory));
	strcpy(fixture->directory, directory);
	assert(snprintf(fixture->staged_passwd, sizeof(fixture->staged_passwd),
			"%s/passwd.new", fixture->directory) > 0);
	assert(snprintf(fixture->staged_group, sizeof(fixture->staged_group),
			"%s/group.new", fixture->directory) > 0);
	assert(snprintf(fixture->live_passwd, sizeof(fixture->live_passwd),
			"%s/passwd", fixture->directory) > 0);
	assert(snprintf(fixture->live_group, sizeof(fixture->live_group),
			"%s/group", fixture->directory) > 0);
	assert(snprintf(fixture->backup_passwd, sizeof(fixture->backup_passwd),
			"%s/.passwd.backup.XXXXXX", fixture->directory) > 0);
	assert(snprintf(fixture->backup_group, sizeof(fixture->backup_group),
			"%s/.group.backup.XXXXXX", fixture->directory) > 0);
	assert(snprintf(fixture->staged_shadow, sizeof(fixture->staged_shadow),
			"%s/shadow.new", fixture->directory) > 0);
	assert(snprintf(fixture->live_shadow, sizeof(fixture->live_shadow),
			"%s/shadow", fixture->directory) > 0);
	assert(snprintf(fixture->backup_shadow, sizeof(fixture->backup_shadow),
			"%s/.shadow.backup.XXXXXX", fixture->directory) > 0);

	write_text_file(fixture->live_passwd, "old-passwd\n");
	write_text_file(fixture->live_group, "old-group\n");
	write_text_file(fixture->live_shadow, "old-shadow\n");
	write_text_file(fixture->staged_passwd, "new-passwd\n");
	write_text_file(fixture->staged_group, "new-group\n");
	write_text_file(fixture->staged_shadow, "new-shadow\n");
	assert(passwd_temp_file_backup_create(fixture->live_passwd,
		fixture->backup_passwd, &had_original) == 0);
	assert(had_original == 1);
	assert(passwd_temp_file_backup_create(fixture->live_group,
		fixture->backup_group, &had_original) == 0);
	assert(had_original == 1);
	assert(passwd_temp_file_backup_create(fixture->live_shadow,
		fixture->backup_shadow, &had_original) == 0);
	assert(had_original == 1);

	fixture->updates[0].staged_path = fixture->staged_passwd;
	fixture->updates[0].destination_path = fixture->live_passwd;
	fixture->updates[0].backup_path = fixture->backup_passwd;
	fixture->updates[0].had_original = 1;
	fixture->updates[1].staged_path = fixture->staged_group;
	fixture->updates[1].destination_path = fixture->live_group;
	fixture->updates[1].backup_path = fixture->backup_group;
	fixture->updates[1].had_original = 1;
	fixture->updates[2].staged_path = fixture->staged_shadow;
	fixture->updates[2].destination_path = fixture->live_shadow;
	fixture->updates[2].backup_path = fixture->backup_shadow;
	fixture->updates[2].had_original = 1;
}

static void
fixture_cleanup(struct passwd_transaction_fixture *fixture)
{
	if (fixture->backup_passwd[0])
		(void)unlink(fixture->backup_passwd);
	if (fixture->backup_group[0])
		(void)unlink(fixture->backup_group);
	if (fixture->backup_shadow[0])
		(void)unlink(fixture->backup_shadow);
	(void)unlink(fixture->staged_passwd);
	(void)unlink(fixture->staged_group);
	(void)unlink(fixture->staged_shadow);
	(void)unlink(fixture->live_passwd);
	(void)unlink(fixture->live_group);
	(void)unlink(fixture->live_shadow);
	assert(rmdir(fixture->directory) == 0);
}

static void
test_temp_file_is_exclusive_and_private(void)
{
	char first_path[] = "/tmp/.padavan-passwd-test.XXXXXX";
	char second_path[] = "/tmp/.padavan-passwd-test.XXXXXX";
	struct stat st;
	int first_fd, second_fd;
	first_fd = passwd_temp_file_open(first_path, 0600);
	assert(first_fd >= 0);
	assert(fstat(first_fd, &st) == 0);
	assert(S_ISREG(st.st_mode));
	assert((st.st_mode & 0777) == 0600);
	assert(st.st_nlink == 1);
	assert(close(first_fd) == 0);
	second_fd = passwd_temp_file_open(second_path, 0600);
	assert(second_fd >= 0);
	assert(strcmp(first_path, second_path) != 0);
	assert(fstat(second_fd, &st) == 0);
	assert((st.st_mode & 0777) == 0600);
	assert(close(second_fd) == 0);
	assert(unlink(first_path) == 0);
	assert(unlink(second_path) == 0);
}

static void
test_invalid_template_fails_closed(void)
{
	errno = 0;
	assert(passwd_temp_file_open(NULL, 0600) == -1);
	assert(errno == EINVAL);
}

static void
test_requested_mode_is_applied(void)
{
	char path[] = "/tmp/.padavan-passwd-test-mode.XXXXXX";
	struct stat st;
	int fd = passwd_temp_file_open(path, 0640);
	assert(fd >= 0);
	assert(fstat(fd, &st) == 0);
	assert((st.st_mode & 0777) == 0640);
	assert(close(fd) == 0);
	assert(unlink(path) == 0);
}

static void
test_publish_success_removes_backups(void)
{
	struct passwd_transaction_fixture fixture;
	int rollback_failed = 0;

	fixture_init(&fixture);
	rename_calls = 0;
	fail_rename_first = 0;
	fail_rename_second = 0;
	assert(passwd_file_publish_transaction(fixture.updates, 2,
		injected_rename, unlink, &rollback_failed) == 0);
	assert(rollback_failed == 0);
	assert_text_file(fixture.live_passwd, "new-passwd\n");
	assert_text_file(fixture.live_group, "new-group\n");
	assert(fixture.backup_passwd[0] == '\0');
	assert(fixture.backup_group[0] == '\0');
	assert(access(fixture.staged_passwd, F_OK) != 0);
	assert(access(fixture.staged_group, F_OK) != 0);
	fixture_cleanup(&fixture);
}

static void
test_second_rename_failure_restores_first_file(void)
{
	struct passwd_transaction_fixture fixture;
	int rollback_failed = 0;

	fixture_init(&fixture);
	rename_calls = 0;
	fail_rename_first = 2;
	fail_rename_second = 0;
	errno = 0;
	assert(passwd_file_publish_transaction(fixture.updates, 2,
		injected_rename, unlink, &rollback_failed) == -1);
	assert(errno == EIO);
	assert(rollback_failed == 0);
	assert_text_file(fixture.live_passwd, "old-passwd\n");
	assert_text_file(fixture.live_group, "old-group\n");
	assert(fixture.backup_passwd[0] == '\0');
	assert(fixture.backup_group[0] == '\0');
	assert(access(fixture.staged_group, F_OK) == 0);
	fixture_cleanup(&fixture);
}

static void
test_failed_rollback_preserves_recovery_link(void)
{
	struct passwd_transaction_fixture fixture;
	int rollback_failed = 0;

	fixture_init(&fixture);
	rename_calls = 0;
	fail_rename_first = 2;
	fail_rename_second = 3;
	errno = 0;
	assert(passwd_file_publish_transaction(fixture.updates, 2,
		injected_rename, unlink, &rollback_failed) == -1);
	assert(errno == EIO);
	assert(rollback_failed == 1);
	assert_text_file(fixture.live_passwd, "new-passwd\n");
	assert_text_file(fixture.backup_passwd, "old-passwd\n");
	assert_text_file(fixture.live_group, "old-group\n");
	assert(fixture.backup_group[0] == '\0');

	/* Simulate the documented manual recovery from the retained hard link. */
	assert(rename(fixture.backup_passwd, fixture.live_passwd) == 0);
	fixture.backup_passwd[0] = '\0';
	assert_text_file(fixture.live_passwd, "old-passwd\n");
	fixture_cleanup(&fixture);
}

static void
test_third_rename_failure_restores_passwd_and_group(void)
{
	struct passwd_transaction_fixture fixture;
	int rollback_failed = 0;

	fixture_init(&fixture);
	rename_calls = 0;
	fail_rename_first = 3;
	fail_rename_second = 0;
	errno = 0;
	assert(passwd_file_publish_transaction(fixture.updates, 3,
		injected_rename, unlink, &rollback_failed) == -1);
	assert(errno == EIO);
	assert(rollback_failed == 0);
	assert_text_file(fixture.live_passwd, "old-passwd\n");
	assert_text_file(fixture.live_group, "old-group\n");
	assert_text_file(fixture.live_shadow, "old-shadow\n");
	assert(fixture.backup_passwd[0] == '\0');
	assert(fixture.backup_group[0] == '\0');
	assert(fixture.backup_shadow[0] == '\0');
	assert(access(fixture.staged_passwd, F_OK) != 0);
	assert(access(fixture.staged_group, F_OK) != 0);
	assert(access(fixture.staged_shadow, F_OK) == 0);
	fixture_cleanup(&fixture);
}

static void
test_missing_original_is_removed_on_rollback(void)
{
	struct passwd_transaction_fixture fixture;
	int rollback_failed = 0, had_original;

	fixture_init(&fixture);
	/* Drop fixture_init's original hard link before simulating a missing file. */
	assert(unlink(fixture.backup_passwd) == 0);
	fixture.backup_passwd[0] = '\0';
	assert(snprintf(fixture.backup_passwd, sizeof(fixture.backup_passwd),
			"%s/.passwd-missing.XXXXXX", fixture.directory) > 0);
	assert(unlink(fixture.live_passwd) == 0);
	assert(passwd_temp_file_backup_create(fixture.live_passwd,
		fixture.backup_passwd, &had_original) == 0);
	assert(had_original == 0);
	assert(fixture.backup_passwd[0] == '\0');
	fixture.updates[0].had_original = had_original;
	rename_calls = 0;
	fail_rename_first = 2;
	fail_rename_second = 0;
	errno = 0;
	assert(passwd_file_publish_transaction(fixture.updates, 2,
		injected_rename, unlink, &rollback_failed) == -1);
	assert(errno == EIO);
	assert(rollback_failed == 0);
	assert(rename_calls == 2);
	assert(access(fixture.live_passwd, F_OK) != 0);
	assert(access(fixture.staged_passwd, F_OK) != 0);
	assert(access(fixture.staged_group, F_OK) == 0);
	assert_text_file(fixture.live_group, "old-group\n");
	fixture_cleanup(&fixture);
}


static void
test_post_publish_rollback_restores_previous_files(void)
{
    struct passwd_transaction_fixture fixture;
    int rollback_failed = 0;

    fixture_init(&fixture);
    assert(passwd_file_publish_transaction_retain(
        fixture.updates, 3, rename, unlink, &rollback_failed) == 0);
    assert(rollback_failed == 0);
    assert_text_file(fixture.live_passwd, "new-passwd\n");
    assert_text_file(fixture.live_group, "new-group\n");
    assert_text_file(fixture.live_shadow, "new-shadow\n");
    assert(fixture.backup_passwd[0] != '\0');
    assert(fixture.backup_group[0] != '\0');
    assert(fixture.backup_shadow[0] != '\0');

    assert(passwd_file_rollback_transaction(
        fixture.updates, 3, rename, unlink, &rollback_failed) == 0);
    assert(rollback_failed == 0);
    assert_text_file(fixture.live_passwd, "old-passwd\n");
    assert_text_file(fixture.live_group, "old-group\n");
    assert_text_file(fixture.live_shadow, "old-shadow\n");
    assert(fixture.backup_passwd[0] == '\0');
    assert(fixture.backup_group[0] == '\0');
    assert(fixture.backup_shadow[0] == '\0');
    fixture_cleanup(&fixture);
}

static void
test_post_publish_success_finalizes_recovery_links(void)
{
    struct passwd_transaction_fixture fixture;
    int rollback_failed = 0, cleanup_failed = 0;

    fixture_init(&fixture);
    assert(passwd_file_publish_transaction_retain(
        fixture.updates, 3, rename, unlink, &rollback_failed) == 0);
    assert(passwd_file_finalize_transaction(
        fixture.updates, 3, unlink, &cleanup_failed) == 0);
    assert(cleanup_failed == 0);
    assert_text_file(fixture.live_passwd, "new-passwd\n");
    assert_text_file(fixture.live_group, "new-group\n");
    assert_text_file(fixture.live_shadow, "new-shadow\n");
    assert(fixture.backup_passwd[0] == '\0');
    assert(fixture.backup_group[0] == '\0');
    assert(fixture.backup_shadow[0] == '\0');
    fixture_cleanup(&fixture);
}

static void
test_post_publish_rollback_failure_preserves_recovery_link(void)
{
    struct passwd_transaction_fixture fixture;
    int rollback_failed = 0;

    fixture_init(&fixture);
    assert(passwd_file_publish_transaction_retain(
        fixture.updates, 3, rename, unlink, &rollback_failed) == 0);
    rename_calls = 0;
    fail_rename_first = 2;
    fail_rename_second = 0;
    errno = 0;
    assert(passwd_file_rollback_transaction(
        fixture.updates, 3, injected_rename, unlink, &rollback_failed) == -1);
    assert(errno == EIO);
    assert(rollback_failed == 1);
    assert_text_file(fixture.live_passwd, "old-passwd\n");
    assert_text_file(fixture.live_group, "new-group\n");
    assert_text_file(fixture.backup_group, "old-group\n");
    assert_text_file(fixture.live_shadow, "old-shadow\n");
    assert(fixture.backup_passwd[0] == '\0');
    assert(fixture.backup_group[0] != '\0');
    assert(fixture.backup_shadow[0] == '\0');

    /* A retained hard link is sufficient to recover the failed member. */
    assert(rename(fixture.backup_group, fixture.live_group) == 0);
    fixture.backup_group[0] = '\0';
    assert_text_file(fixture.live_group, "old-group\n");
    fixture_cleanup(&fixture);
}



struct account_nvram_fixture {
	const char *value;
	int result;
	int error;
	char cache[64];
};
static int
account_nvram_fixture_get(void *context, const char *name, char **value)
{
	struct account_nvram_fixture *fixture = (struct account_nvram_fixture *)context;
	(void)name;
	if (!fixture || !value) { errno = EINVAL; return -1; }
	if (fixture->result < 0) { errno = fixture->error; *value = NULL; return -1; }
	if (fixture->result == 0) { *value = NULL; return 0; }
	if (fixture->result != 1 || !fixture->value) { *value = NULL; return fixture->result; }
	if (strlen(fixture->value) >= sizeof(fixture->cache)) { errno = EOVERFLOW; return -1; }
	strcpy(fixture->cache, fixture->value);
	*value = fixture->cache;
	return 1;
}
static void
test_account_nvram_values_are_copied_before_cache_reuse(void)
{
	struct account_nvram_fixture fixture;
	char first[32], second[32];
	fixture.value = "first-user"; fixture.result = 1; fixture.error = 0;
	assert(router_account_nvram_read_copy(account_nvram_fixture_get, &fixture,
		"acc_username0", "", first, sizeof(first)) == 0);
	fixture.value = "different-user";
	assert(router_account_nvram_read_copy(account_nvram_fixture_get, &fixture,
		"acc_username1", "", second, sizeof(second)) == 0);
	assert(strcmp(first, "first-user") == 0);
	assert(strcmp(second, "different-user") == 0);
}
static void
test_account_nvram_missing_defaults_and_backend_errors(void)
{
	struct account_nvram_fixture fixture;
	char value[16];
	fixture.value = NULL; fixture.result = 0; fixture.error = 0;
	assert(router_account_nvram_read_copy(account_nvram_fixture_get, &fixture,
		"http_username", "admin", value, sizeof(value)) == 0);
	assert(strcmp(value, "admin") == 0);
	fixture.result = -1; fixture.error = EIO; errno = 0;
	assert(router_account_nvram_read_copy(account_nvram_fixture_get, &fixture,
		"http_passwd", "", value, sizeof(value)) == EIO);
	assert(errno == EIO);
}
static void
test_account_nvram_copy_rejects_invalid_and_overlong_values(void)
{
	struct account_nvram_fixture fixture;
	char value[6];
	fixture.value = "admin"; fixture.result = 1; fixture.error = 0;
	assert(router_account_nvram_read_copy(account_nvram_fixture_get, &fixture,
		"http_username", "", value, sizeof(value)) == 0);
	assert(strcmp(value, "admin") == 0);
	fixture.value = "longer-than-buffer";
	assert(router_account_nvram_read_copy(account_nvram_fixture_get, &fixture,
		"http_username", "", value, sizeof(value)) == ENAMETOOLONG);
	fixture.result = 2;
	assert(router_account_nvram_read_copy(account_nvram_fixture_get, &fixture,
		"http_username", "", value, sizeof(value)) == EIO);
	assert(router_account_nvram_read_copy(account_nvram_fixture_get, &fixture,
		"http_username", "", NULL, sizeof(value)) == EINVAL);
}
static void
test_account_nvram_count_is_strict_and_bounded(void)
{
	struct account_nvram_fixture fixture;
	int count = -1;
	fixture.value = "100"; fixture.result = 1; fixture.error = 0;
	assert(router_account_nvram_read_count(account_nvram_fixture_get, &fixture,
		"acc_num", 100, &count) == 0 && count == 100);
	fixture.result = 0; fixture.value = NULL;
	assert(router_account_nvram_read_count(account_nvram_fixture_get, &fixture,
		"acc_num", 100, &count) == 0 && count == 0);
	fixture.result = 1; fixture.value = "100x";
	assert(router_account_nvram_read_count(account_nvram_fixture_get, &fixture,
		"acc_num", 100, &count) == EINVAL);
	fixture.value = "101";
	assert(router_account_nvram_read_count(account_nvram_fixture_get, &fixture,
		"acc_num", 100, &count) == ERANGE);
	fixture.value = "999999999999999999";
	assert(router_account_nvram_read_count(account_nvram_fixture_get, &fixture,
		"acc_num", 100, &count) == ERANGE);
	assert(router_account_nvram_read_count(account_nvram_fixture_get, &fixture,
		"acc_num", 100, NULL) == EINVAL);
}
static void
test_password_command_wait_status_is_normalized(void)
{
	assert(passwd_temp_command_status(0, 0) == 0);
	assert(passwd_temp_command_status(0, EACCES) == 0);
	assert(passwd_temp_command_status(1 << 8, 0) == EIO);
	assert(passwd_temp_command_status(15, 0) == EIO);
	assert(passwd_temp_command_status(-1, EAGAIN) == EAGAIN);
	assert(passwd_temp_command_status(-1, 0) == EIO);
}

int
main(void)
{
	test_temp_file_is_exclusive_and_private();
	test_invalid_template_fails_closed();
	test_requested_mode_is_applied();
	test_publish_success_removes_backups();
	test_second_rename_failure_restores_first_file();
	test_failed_rollback_preserves_recovery_link();
	test_third_rename_failure_restores_passwd_and_group();
	test_missing_original_is_removed_on_rollback();
	test_post_publish_rollback_restores_previous_files();
	test_post_publish_success_finalizes_recovery_links();
	test_post_publish_rollback_failure_preserves_recovery_link();
	test_account_nvram_values_are_copied_before_cache_reuse();
	test_account_nvram_missing_defaults_and_backend_errors();
	test_account_nvram_copy_rejects_invalid_and_overlong_values();
	test_account_nvram_count_is_strict_and_bounded();
	test_password_command_wait_status_is_normalized();
	puts("Secure password temporary file and account replacement policy: PASS");
	return 0;
}
