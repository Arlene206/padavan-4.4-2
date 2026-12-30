#include <assert.h>
#include <dirent.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
static int test_rule_file_unlink(const char *path);
static int test_rule_file_mkstemp(char *path);
static int test_rule_file_fchmod(int fd, mode_t mode);
#define FIREWALL_RULE_FILE_UNLINK test_rule_file_unlink
#define FIREWALL_RULE_FILE_MKSTEMP test_rule_file_mkstemp
#define FIREWALL_RULE_FILE_FCHMOD test_rule_file_fchmod
#include "../firewall_rule_file.h"

static unsigned int mkstemp_eintr_remaining, mkstemp_eintr_seen;
static int mkstemp_verify_template, mkstemp_template_captured;
static char mkstemp_original_template[512];
static unsigned int fchmod_eintr_remaining, fchmod_eintr_seen;
static int fchmod_fail_errno;
static int unlink_failures;
static unsigned int unlink_eintr_remaining;
static unsigned int unlink_calls;
static int
test_rule_file_mkstemp(char *path)
{
	size_t length;

	if (mkstemp_verify_template) {
		if (!mkstemp_template_captured) {
			length = strlen(path);
			assert(length < sizeof(mkstemp_original_template));
			memcpy(mkstemp_original_template, path, length + 1);
			mkstemp_template_captured = 1;
		} else {
			assert(strcmp(path, mkstemp_original_template) == 0);
		}
	}
	if (mkstemp_eintr_remaining) {
		--mkstemp_eintr_remaining;
		++mkstemp_eintr_seen;
		length = strlen(path);
		assert(length >= 6);
		path[length - 1] = 'Z';
		errno = EINTR;
		return -1;
	}
	if (mkstemp_verify_template)
		assert(strcmp(path, mkstemp_original_template) == 0);
	return mkstemp(path);
}

static int
test_rule_file_fchmod(int fd, mode_t mode)
{
	++fchmod_eintr_seen;
	if (fchmod_eintr_remaining) {
		--fchmod_eintr_remaining;
		errno = EINTR;
		return -1;
	}
	if (fchmod_fail_errno) {
		errno = fchmod_fail_errno;
		return -1;
	}
	return fchmod(fd, mode);
}

static int
test_rule_file_unlink(const char *path)
{
	++unlink_calls;
	if (unlink_eintr_remaining > 0) {
		--unlink_eintr_remaining;
		errno = EINTR;
		return -1;
	}
	if (unlink_failures > 0) {
		--unlink_failures;
		errno = EACCES;
		return -1;
	}
	return unlink(path);
}

static unsigned int
test_directory_entry_count(const char *path)
{
	DIR *directory;
	struct dirent *entry;
	unsigned int count = 0;

	directory = opendir(path);
	assert(directory != NULL);
	while ((entry = readdir(directory)) != NULL)
		if (strcmp(entry->d_name, ".") != 0 &&
		    strcmp(entry->d_name, "..") != 0)
			++count;
	assert(closedir(directory) == 0);
	return count;
}

int
main(void)
{
	char directory[] = "/tmp/firewall-rule-file-test.XXXXXX";
	char legacy_path[256], sentinel_path[256], template_path[256];
	char actual_path[256], contents[64];
	char failure_template[] = "/tmp/firewall-rule-file-fail.XXXXXX";
	char failure_path[256];
	char retry_failure_template[] = "/tmp/firewall-rule-file-close-retry.XXXXXX";
	char retry_failure_path[256];
	FILE *fp, *failure_fp, *retry_failure_fp;
	struct stat st;
	int finish_result, finish_errno;

	assert(mkdtemp(directory) != NULL);
	assert(snprintf(legacy_path, sizeof(legacy_path), "%s/ipt_filter.rules", directory) > 0);
	assert(snprintf(sentinel_path, sizeof(sentinel_path), "%s/sentinel", directory) > 0);
	assert(snprintf(template_path, sizeof(template_path), "%s/ipt_filter.XXXXXX", directory) > 0);
	fp = fopen(sentinel_path, "w");
	assert(fp != NULL);
	assert(fputs("preserve-me\n", fp) >= 0);
	assert(fclose(fp) == 0);

	/* A legacy fixed name may already be a symlink to another file. */
	assert(symlink(sentinel_path, legacy_path) == 0);
	fp = firewall_rule_file_open(template_path);
	assert(fp != NULL);
	assert(snprintf(actual_path, sizeof(actual_path), "%s", template_path) > 0);
	assert(strcmp(actual_path, legacy_path) != 0);
	assert(lstat(legacy_path, &st) == 0 && S_ISLNK(st.st_mode));
	assert(stat(actual_path, &st) == 0);
	assert((st.st_mode & 0777) == 0600);
	assert(fputs("*filter\nCOMMIT\n", fp) >= 0);
	assert(firewall_rule_file_finish(fp, template_path) == 0);
	assert(strcmp(template_path, actual_path) == 0);

	fp = fopen(actual_path, "r");
	assert(fp != NULL);
	assert(fgets(contents, sizeof(contents), fp) != NULL);
	assert(strcmp(contents, "*filter\n") == 0);
	assert(fclose(fp) == 0);
	firewall_rule_file_remove(template_path);
	assert(template_path[0] == '\0');
	assert(access(actual_path, F_OK) != 0 && errno == ENOENT);
	assert(lstat(legacy_path, &st) == 0 && S_ISLNK(st.st_mode));

	fp = fopen(sentinel_path, "r");
	assert(fp != NULL);
	assert(fgets(contents, sizeof(contents), fp) != NULL);
	assert(strcmp(contents, "preserve-me\n") == 0);
	assert(fclose(fp) == 0);
	assert(unlink(legacy_path) == 0);
	assert(unlink(sentinel_path) == 0);
	/* A write/close failure must remove the incomplete rules and preserve errno. */
	failure_fp = firewall_rule_file_open(failure_template);
	assert(failure_fp != NULL);
	assert(snprintf(failure_path, sizeof(failure_path), "%s", failure_template) > 0);
	assert(fputs("incomplete rules\n", failure_fp) >= 0);
	assert(close(fileno(failure_fp)) == 0);
	errno = 0;
	finish_result = firewall_rule_file_finish(failure_fp, failure_template);
	finish_errno = errno;
	assert(finish_result == -1);
	assert(finish_errno != 0);
	assert(failure_template[0] == '\0');
	assert(access(failure_path, F_OK) != 0 && errno == ENOENT);

	/*
	 * If closing an incomplete rule file fails and its first unlink also
	 * fails, preserve the owned pathname so the firewall transaction can
	 * queue it and retry cleanup instead of losing the leftover file.
	 */
	retry_failure_fp = firewall_rule_file_open(retry_failure_template);
	assert(retry_failure_fp != NULL);
	assert(snprintf(retry_failure_path, sizeof(retry_failure_path), "%s",
		retry_failure_template) > 0);
	assert(fputs("incomplete retryable rules\n", retry_failure_fp) >= 0);
	assert(close(fileno(retry_failure_fp)) == 0);
	unlink_failures = 1;
	errno = 0;
	finish_result = firewall_rule_file_finish(
		retry_failure_fp, retry_failure_template);
	finish_errno = errno;
	assert(finish_result == -1 && finish_errno != 0);
	assert(strcmp(retry_failure_template, retry_failure_path) == 0);
	assert(access(retry_failure_path, F_OK) == 0);
	assert(firewall_rule_file_remove(retry_failure_template) == 0);
	assert(retry_failure_template[0] == '\0');
	assert(access(retry_failure_path, F_OK) != 0 && errno == ENOENT);

	/* Failed unlink keeps the pathname alive for a subsequent transaction retry. */
	{
		char retry_template[] = "/tmp/firewall-rule-file-retry.XXXXXX";
		char retry_path[256];
		FILE *retry_fp = firewall_rule_file_open(retry_template);
		assert(retry_fp != NULL);
		assert(fputs("retryable\n", retry_fp) >= 0);
		assert(firewall_rule_file_finish(retry_fp, retry_template) == 0);
		assert(snprintf(retry_path, sizeof(retry_path), "%s", retry_template) > 0);
		unlink_failures = 1;
		assert(firewall_rule_file_remove_with(retry_template,
			test_rule_file_unlink) == -1);
		assert(errno == EACCES);
		assert(strcmp(retry_template, retry_path) == 0);
		assert(access(retry_path, F_OK) == 0);
		assert(firewall_rule_file_remove(retry_template) == 0);
		assert(retry_template[0] == '\0');
		assert(access(retry_path, F_OK) != 0 && errno == ENOENT);
	}

		/*
	 * Temporary firewall rules are cleanup-owned objects too. Recover a
	 * bounded burst of signals rather than fail a ruleset build on one EINTR.
	 */
	{
		char retry_eintr_template[] = "/tmp/firewall-rule-file-eintr.XXXXXX";
		char retry_eintr_path[256];
		FILE *retry_eintr_fp = firewall_rule_file_open(retry_eintr_template);

		assert(retry_eintr_fp != NULL);
		assert(fputs("retry EINTR\n", retry_eintr_fp) >= 0);
		assert(firewall_rule_file_finish(retry_eintr_fp, retry_eintr_template) == 0);
		assert(snprintf(retry_eintr_path, sizeof(retry_eintr_path), "%s",
			retry_eintr_template) > 0);
		unlink_calls = 0;
		unlink_eintr_remaining = 2;
		assert(firewall_rule_file_remove_with(
			retry_eintr_template, test_rule_file_unlink) == 0);
		assert(unlink_calls == 3);
		assert(retry_eintr_template[0] == '\0');
		assert(access(retry_eintr_path, F_OK) != 0 && errno == ENOENT);
	}
	{
		char persistent_template[] = "/tmp/firewall-rule-file-eintr-bound.XXXXXX";
		char persistent_path[256];
		FILE *persistent_fp = firewall_rule_file_open(persistent_template);

		assert(persistent_fp != NULL);
		assert(fputs("persistent EINTR\n", persistent_fp) >= 0);
		assert(firewall_rule_file_finish(persistent_fp, persistent_template) == 0);
		assert(snprintf(persistent_path, sizeof(persistent_path), "%s",
			persistent_template) > 0);
		unlink_calls = 0;
		unlink_eintr_remaining = RC_IO_MAX_EINTR_RETRIES + 1U;
		errno = 0;
		assert(firewall_rule_file_remove_with(
			persistent_template, test_rule_file_unlink) == -1);
		assert(errno == EINTR);
		assert(unlink_calls == RC_IO_MAX_EINTR_RETRIES + 1U);
		assert(strcmp(persistent_template, persistent_path) == 0);
		assert(access(persistent_path, F_OK) == 0);
		unlink_eintr_remaining = 0;
		assert(firewall_rule_file_remove(persistent_template) == 0);
		assert(persistent_template[0] == '\0');
	}
	/*
	 * Creating the private rules file is part of the firewall transaction.
	 * A bounded burst of EINTR must not abort a rebuild, and exhausting the
	 * retry budget must preserve EINTR without leaving a staged file behind.
	 */
	{
		char retry_mkstemp_template[256];
		char retry_mkstemp_path[256];
		FILE *retry_mkstemp_fp;

		assert(snprintf(retry_mkstemp_template, sizeof(retry_mkstemp_template),
			"%s/ipt_filter-retry.XXXXXX", directory) > 0);
		mkstemp_eintr_remaining = RC_IO_MAX_EINTR_RETRIES;
		mkstemp_eintr_seen = 0;
		mkstemp_template_captured = 0;
		mkstemp_verify_template = 1;
		retry_mkstemp_fp = firewall_rule_file_open(retry_mkstemp_template);
		assert(retry_mkstemp_fp != NULL);
		assert(mkstemp_eintr_seen == RC_IO_MAX_EINTR_RETRIES);
		mkstemp_verify_template = 0;
		assert(fputs("retryable rules", retry_mkstemp_fp) >= 0);
		assert(firewall_rule_file_finish(
			retry_mkstemp_fp, retry_mkstemp_template) == 0);
		assert(snprintf(retry_mkstemp_path, sizeof(retry_mkstemp_path),
			"%s", retry_mkstemp_template) > 0);
		assert(firewall_rule_file_remove(retry_mkstemp_template) == 0);

		assert(snprintf(retry_mkstemp_template, sizeof(retry_mkstemp_template),
			"%s/ipt_filter-exhaust.XXXXXX", directory) > 0);
		mkstemp_eintr_remaining = RC_IO_MAX_EINTR_RETRIES + 1U;
		mkstemp_eintr_seen = 0;
		mkstemp_template_captured = 0;
		mkstemp_verify_template = 1;
		errno = 0;
		assert(firewall_rule_file_open(retry_mkstemp_template) == NULL);
		assert(errno == EINTR);
		assert(mkstemp_eintr_seen == RC_IO_MAX_EINTR_RETRIES + 1U);
		assert(retry_mkstemp_template[0] == '\0');
		mkstemp_verify_template = 0;
		mkstemp_eintr_remaining = 0;
		assert(test_directory_entry_count(directory) == 0);
	}

	{
		char fchmod_retry_template[256];
		FILE *fchmod_retry_fp;

		assert(snprintf(fchmod_retry_template, sizeof(fchmod_retry_template),
			"%s/ipt_filter-fchmod-retry.XXXXXX", directory) > 0);
		fchmod_eintr_remaining = RC_IO_MAX_EINTR_RETRIES;
		fchmod_eintr_seen = 0;
		fchmod_fail_errno = 0;
		fchmod_retry_fp = firewall_rule_file_open(fchmod_retry_template);
		assert(fchmod_retry_fp != NULL);
		assert(fchmod_eintr_seen == RC_IO_MAX_EINTR_RETRIES + 1U);
		assert(fputs("retryable mode", fchmod_retry_fp) >= 0);
		assert(firewall_rule_file_finish(fchmod_retry_fp, fchmod_retry_template) == 0);
		assert(firewall_rule_file_remove(fchmod_retry_template) == 0);
		assert(test_directory_entry_count(directory) == 0);

		assert(snprintf(fchmod_retry_template, sizeof(fchmod_retry_template),
			"%s/ipt_filter-fchmod-exhaust.XXXXXX", directory) > 0);
		fchmod_eintr_remaining = RC_IO_MAX_EINTR_RETRIES + 1U;
		fchmod_eintr_seen = 0;
		errno = 0;
		assert(firewall_rule_file_open(fchmod_retry_template) == NULL);
		assert(errno == EINTR);
		assert(fchmod_eintr_seen == RC_IO_MAX_EINTR_RETRIES + 1U);
		assert(fchmod_retry_template[0] == '\0');
		fchmod_eintr_remaining = 0;
		assert(test_directory_entry_count(directory) == 0);

		assert(snprintf(fchmod_retry_template, sizeof(fchmod_retry_template),
			"%s/ipt_filter-fchmod-error.XXXXXX", directory) > 0);
		fchmod_eintr_seen = 0;
		fchmod_fail_errno = EACCES;
		errno = 0;
		assert(firewall_rule_file_open(fchmod_retry_template) == NULL);
		assert(errno == EACCES && fchmod_eintr_seen == 1);
		assert(fchmod_retry_template[0] == '\0');
		fchmod_fail_errno = 0;
		assert(test_directory_entry_count(directory) == 0);
	}

	assert(rmdir(directory) == 0);
	return 0;
}
