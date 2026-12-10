#include <assert.h>
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#include "lprng_checkpc_mkdir_policy.h"

static int simulate_create_race;
static unsigned int forbidden_mkdir_calls;

static int
stat_permission_denied(const char *path, struct stat *status)
{
	(void)path;
	(void)status;
	errno = EACCES;
	return -1;
}

static int
mkdir_must_not_run(const char *path, mode_t mode)
{
	(void)path;
	(void)mode;
	++forbidden_mkdir_calls;
	errno = EPERM;
	return -1;
}

static int
mkdir_create_race(const char *path, mode_t mode)
{
	if (simulate_create_race) {
		simulate_create_race = 0;
		assert(mkdir(path, mode) == 0);
		errno = EEXIST;
		return -1;
	}
	return mkdir(path, mode);
}

static void
join_path(char *dst, size_t size, const char *dir, const char *name)
{
	int length = snprintf(dst, size, "%s/%s", dir, name);
	assert(length > 0 && (size_t)length < size);
}

static void
assert_directory(const char *path)
{
	struct stat status;
	assert(stat(path, &status) == 0);
	assert(S_ISDIR(status.st_mode));
}

static void
test_recursive_creation_and_idempotence(const char *root)
{
	char first[512], second[512], third[512];
	join_path(first, sizeof(first), root, "created");
	join_path(second, sizeof(second), first, "nested");
	join_path(third, sizeof(third), second, "leaf");

	assert(lprng_checkpc_mkdir_path(third) == 0);
	assert_directory(first);
	assert_directory(second);
	assert_directory(third);
	assert(lprng_checkpc_mkdir_path(third) == 0);
}

static void
test_non_directory_components_are_rejected(const char *root)
{
	char regular[512], child[512], original_child[512];
	int fd;
	join_path(regular, sizeof(regular), root, "regular-file");
	join_path(child, sizeof(child), regular, "child");
	assert(snprintf(original_child, sizeof(original_child), "%s", child) > 0);
	fd = open(regular, O_CREAT | O_EXCL | O_WRONLY, 0600);
	assert(fd >= 0);
	assert(close(fd) == 0);

	errno = 0;
	assert(lprng_checkpc_mkdir_path(regular) == -1);
	assert(errno == ENOTDIR);
	errno = 0;
	assert(lprng_checkpc_mkdir_path(child) == -1);
	assert(errno == ENOTDIR);
	assert(strcmp(child, original_child) == 0);
	assert(access(regular, F_OK) == 0);
	errno = 0;
	assert(access(child, F_OK) == -1 && errno == ENOTDIR);
}

static void
test_directory_symlinks_remain_compatible(const char *root)
{
	char target[512], alias[512];
	join_path(target, sizeof(target), root, "target-directory");
	join_path(alias, sizeof(alias), root, "directory-alias");
	assert(mkdir(target, 0755) == 0);
	assert(symlink(target, alias) == 0);
	assert(lprng_checkpc_mkdir_path(alias) == 0);
	assert_directory(target);
}

static void
test_concurrent_creator_eexist_is_accepted(const char *root)
{
	char path[512];
	join_path(path, sizeof(path), root, "raced-directory");
	simulate_create_race = 1;
	assert(lprng_checkpc_mkdir_path_with(
		path, stat, mkdir_create_race) == 0);
	assert(simulate_create_race == 0);
	assert_directory(path);
}

static void
test_stat_errors_do_not_trigger_directory_creation(void)
{
	char path[] = "/tmp/lprng-checkpc-permission-denied";
	char original[sizeof(path)];

	memcpy(original, path, sizeof(path));
	forbidden_mkdir_calls = 0;
	errno = 0;
	assert(lprng_checkpc_mkdir_path_with(
		path, stat_permission_denied, mkdir_must_not_run) == -1);
	assert(errno == EACCES);
	assert(forbidden_mkdir_calls == 0);
	assert(strcmp(path, original) == 0);
}

static int
mkdir_create_file_race(const char *path, mode_t mode)
{
	int fd;
	(void)mode;
	fd = open(path, O_CREAT | O_EXCL | O_WRONLY, 0600);
	assert(fd >= 0);
	assert(close(fd) == 0);
	errno = EEXIST;
	return -1;
}

static void
test_eexist_race_rejects_non_directory(const char *path)
{
	char mutable_path[512];
	int length = snprintf(mutable_path, sizeof(mutable_path), "%s", path);
	assert(length > 0 && (size_t)length < sizeof(mutable_path));
	errno = 0;
	assert(lprng_checkpc_mkdir_path_with(
		mutable_path, stat, mkdir_create_file_race) == -1);
	assert(errno == ENOTDIR);
	assert(access(path, F_OK) == 0);
	assert(unlink(path) == 0);
}

static void
test_invalid_inputs_fail_with_einval(void)
{
	char empty[] = "";
	char root[] = "/tmp";

	errno = 0;
	assert(lprng_checkpc_mkdir_path(NULL) == -1);
	assert(errno == EINVAL);
	errno = 0;
	assert(lprng_checkpc_mkdir_path(empty) == -1);
	assert(errno == EINVAL);
	errno = 0;
	assert(lprng_checkpc_mkdir_path_with(root, NULL, mkdir) == -1);
	assert(errno == EINVAL);
}

int
main(void)
{
	char template[] = "/tmp/lprng-checkpc-mkdir-XXXXXX";
	char *root = mkdtemp(template);
	char regular[512], target[512], alias[512], raced[512], nested[512];

	assert(root != NULL);
	test_invalid_inputs_fail_with_einval();
	test_recursive_creation_and_idempotence(root);
	test_non_directory_components_are_rejected(root);
	test_directory_symlinks_remain_compatible(root);
	test_concurrent_creator_eexist_is_accepted(root);
	test_stat_errors_do_not_trigger_directory_creation();
	join_path(raced, sizeof(raced), root, "raced-file");
	test_eexist_race_rejects_non_directory(raced);

	join_path(regular, sizeof(regular), root, "regular-file");
	join_path(target, sizeof(target), root, "target-directory");
	join_path(alias, sizeof(alias), root, "directory-alias");
	join_path(raced, sizeof(raced), root, "raced-directory");
	join_path(nested, sizeof(nested), root, "created");
	assert(unlink(alias) == 0);
	assert(rmdir(target) == 0);
	assert(unlink(regular) == 0);
	assert(rmdir(raced) == 0);
	{
		char second[512], third[512];
		join_path(second, sizeof(second), nested, "nested");
		join_path(third, sizeof(third), second, "leaf");
		assert(rmdir(third) == 0);
		assert(rmdir(second) == 0);
		assert(rmdir(nested) == 0);
	}
	assert(rmdir(root) == 0);

	puts("LPRng checkpc recursive lockfile-directory creation and race regression: PASS");
	return 0;
}
