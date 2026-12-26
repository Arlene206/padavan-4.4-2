#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
static int test_rule_file_unlink(const char *path);
#define FIREWALL_RULE_FILE_UNLINK test_rule_file_unlink
#include "../firewall_rule_file.h"

static int unlink_failures;
static unsigned int unlink_eintr_remaining;
static unsigned int unlink_calls;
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
	assert(rmdir(directory) == 0);
	return 0;
}
