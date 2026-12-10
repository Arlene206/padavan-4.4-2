#include <assert.h>
#include <dirent.h>
#include <errno.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/resource.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <unistd.h>

static unsigned int config_file_test_fsync_calls;
static unsigned int config_file_test_fsync_eintr_remaining;
static int config_file_test_fsync_always_eintr;
static unsigned int config_file_test_fsync_fail_from_call;
static unsigned int config_file_test_fsync_fail_on_call;
static int config_file_test_fsync_fail_errno;

static int
config_file_test_fsync(int fd)
{
	++config_file_test_fsync_calls;
	if (config_file_test_fsync_fail_on_call > 0U &&
	    config_file_test_fsync_calls == config_file_test_fsync_fail_on_call) {
		errno = config_file_test_fsync_fail_errno ?
			config_file_test_fsync_fail_errno : EIO;
		return -1;
	}
	if (config_file_test_fsync_always_eintr ||
	    (config_file_test_fsync_fail_from_call > 0U &&
	     config_file_test_fsync_calls >= config_file_test_fsync_fail_from_call) ||
	    config_file_test_fsync_eintr_remaining > 0U) {
		if (config_file_test_fsync_eintr_remaining > 0U)
			--config_file_test_fsync_eintr_remaining;
		errno = EINTR;
		return -1;
	}
	return fsync(fd);
}
static const char *config_file_test_mkstemp_failure_path;
static int config_file_test_mkstemp_fail;

static int
config_file_test_mkstemp(char *template)
{
	if (config_file_test_mkstemp_fail) {
		strcpy(template, config_file_test_mkstemp_failure_path);
		config_file_test_mkstemp_fail = 0;
		errno = EEXIST;
		return -1;
	}
	return mkstemp(template);
}

#define CONFIG_FILE_SYNC_FSYNC(fd) config_file_test_fsync(fd)
#define OPENVPN_CONFIG_FILE_MKSTEMP(path) config_file_test_mkstemp(path)
#include "openvpn_config_file.h"

static void
read_exact(const char *path, const char *expected)
{
	char buffer[256];
	FILE *fp = fopen(path, "r");
	size_t length;

	assert(fp != NULL);
	length = fread(buffer, 1, sizeof(buffer) - 1, fp);
	buffer[length] = '\0';
	assert(strcmp(buffer, expected) == 0);
	assert(fclose(fp) == 0);
}

static int
count_staged_files(const char *directory, const char *prefix)
{
	DIR *dir = opendir(directory);
	struct dirent *entry;
	int count = 0;
	size_t prefix_len = strlen(prefix);

	assert(dir != NULL);
	while ((entry = readdir(dir)) != NULL) {
		if (strncmp(entry->d_name, prefix, prefix_len) == 0)
			count++;
	}
	assert(closedir(dir) == 0);
	return count;
}

static FILE *
begin_config(const char *path, char *staged, size_t staged_size,
             int *directory_fd)
{
	return openvpn_config_file_open(path, staged, staged_size, directory_fd);
}

int
main(void)
{
	char directory[] = "/tmp/openvpn-config-test.XXXXXX";
	char config[256], victim[256], symlink_path[256], published_config[256];
	char mkstemp_collision[256];
	char blocked[256], sentinel[256], staged[512], short_staged[8];
	char missing_parent[256], linked_parent[256], linked_config[256];
	struct stat before, after, staged_stat;
	struct rlimit old_limit, zero_limit;
	mode_t old_umask;
	FILE *fp;
	void (*old_signal)(int);
	int write_errno, directory_fd, stage_directory_fd = -1;
	int published = 0;

	assert(mkdtemp(directory) != NULL);
	assert(snprintf(config, sizeof(config), "%s/client.conf", directory) > 0);
	assert(snprintf(mkstemp_collision, sizeof(mkstemp_collision),
			"%s/mkstemp-collision", directory) > 0);
	assert(snprintf(published_config, sizeof(published_config),
			"%s/published.conf", directory) > 0);
	assert(snprintf(victim, sizeof(victim), "%s/victim", directory) > 0);
	assert(snprintf(symlink_path, sizeof(symlink_path), "%s/linked.conf", directory) > 0);
	assert(snprintf(blocked, sizeof(blocked), "%s/blocked", directory) > 0);
	assert(snprintf(sentinel, sizeof(sentinel), "%s/blocked/sentinel", directory) > 0);

	/* A failed mkstemp template is not an owned stage path. */
	fp = fopen(mkstemp_collision, "w");
	assert(fp != NULL);
	assert(fputs("keep-collision-target\n", fp) >= 0);
	assert(fclose(fp) == 0);
	config_file_test_mkstemp_failure_path = mkstemp_collision;
	config_file_test_mkstemp_fail = 1;
	errno = 0;
	assert(begin_config(config, staged, sizeof(staged), &stage_directory_fd) == NULL);
	assert(errno == EEXIST);
	assert(staged[0] == '\0');
	assert(stage_directory_fd == -1);
	read_exact(mkstemp_collision, "keep-collision-target\n");

	/* A signal storm must not pin a process forever in fsync(). */
	directory_fd = open(directory, O_RDONLY | O_DIRECTORY);
	assert(directory_fd >= 0);
	config_file_test_fsync_eintr_remaining = 3U;
	config_file_test_fsync_calls = 0U;
	assert(config_file_sync_fd(directory_fd) == 0);
	assert(config_file_test_fsync_calls == 4U);
	config_file_test_fsync_always_eintr = 1;
	config_file_test_fsync_calls = 0U;
	errno = 0;
	assert(config_file_sync_fd(directory_fd) == -1);
	assert(errno == EINTR);
	assert(config_file_test_fsync_calls ==
	       CONFIG_FILE_SYNC_MAX_EINTR_RETRIES + 1U);
	config_file_test_fsync_always_eintr = 0;
	assert(close(directory_fd) == 0);

	old_umask = umask(0000);
	fp = fopen(config, "w");
	assert(fp != NULL);
	assert(fputs("last-good-config\n", fp) >= 0);
	assert(fclose(fp) == 0);
	assert(stat(config, &before) == 0);

	/* Staging is private and leaves the live file intact until rename. */
	fp = begin_config(config, staged, sizeof(staged), &stage_directory_fd);
	assert(fp != NULL);
	assert(fstat(fileno(fp), &staged_stat) == 0);
	assert((staged_stat.st_mode & 0777) == 0600);
	assert((fcntl(fileno(fp), F_GETFD) & FD_CLOEXEC) != 0);
	assert((fcntl(stage_directory_fd, F_GETFD) & FD_CLOEXEC) != 0);
	assert(fputs("new-config\n", fp) >= 0);
	read_exact(config, "last-good-config\n");
	/* The two staged-file syncs and the post-rename directory sync all retry. */
	config_file_test_fsync_eintr_remaining = 3U;
	config_file_test_fsync_calls = 0U;
	assert(openvpn_config_file_publish(&fp, staged, config, 0644, &stage_directory_fd) == 0);
	assert(config_file_test_fsync_calls == 6U);
	assert(fp == NULL);
	assert(stage_directory_fd == -1);
	assert(stat(config, &after) == 0);
	assert((after.st_mode & 0777) == 0644);
	assert(after.st_nlink == 1);
	assert(before.st_ino != after.st_ino);
	read_exact(config, "new-config\n");

	/* The post-fchmod data sync must also stop after bounded persistent EINTR. */
	fp = begin_config(config, staged, sizeof(staged), &stage_directory_fd);
	assert(fp != NULL);
	assert(fputs("must-not-publish-after-mode-sync\n", fp) >= 0);
	config_file_test_fsync_calls = 0U;
	config_file_test_fsync_fail_from_call = 2U;
	errno = 0;
	published = 1;
	assert(openvpn_config_file_publish_ex(
		&fp, staged, config, 0644, &stage_directory_fd, &published) == -1);
	assert(errno == EINTR);
	assert(published == 0);
	assert(config_file_test_fsync_calls ==
	       CONFIG_FILE_SYNC_MAX_EINTR_RETRIES + 2U);
	config_file_test_fsync_fail_from_call = 0U;
	assert(fp == NULL);
	assert(count_staged_files(directory, "client.conf.tmp.") == 0);
	read_exact(config, "new-config\n");

	/* A failed parent sync happens after rename and must report a visible target. */
	fp = fopen(published_config, "w");
	assert(fp != NULL);
	assert(fputs("before\n", fp) >= 0);
	assert(fclose(fp) == 0);
	fp = begin_config(published_config, staged, sizeof(staged), &stage_directory_fd);
	assert(fp != NULL);
	assert(fputs("visible-after-sync-failure\n", fp) >= 0);
	config_file_test_fsync_calls = 0U;
	config_file_test_fsync_fail_on_call = 3U;
	config_file_test_fsync_fail_errno = EIO;
	published = 0;
	errno = 0;
	assert(openvpn_config_file_publish_ex(
		&fp, staged, published_config, 0644, &stage_directory_fd,
		&published) == -1);
	assert(errno == EIO);
	assert(published == 1);
	assert(config_file_test_fsync_calls == 3U);
	config_file_test_fsync_fail_on_call = 0U;
	assert(fp == NULL && stage_directory_fd == -1);
	read_exact(published_config, "visible-after-sync-failure\n");

	assert(config_file_sync_parent(config) == 0);
	assert(snprintf(missing_parent, sizeof(missing_parent),
			"%s/missing/client.conf", directory) > 0);
	errno = 0;
	assert(config_file_sync_parent(missing_parent) != 0);
	assert(errno == ENOENT);
	assert(snprintf(linked_parent, sizeof(linked_parent),
			"%s/linked-parent", directory) > 0);
	assert(symlink(directory, linked_parent) == 0);
	assert(snprintf(linked_config, sizeof(linked_config),
			"%s/client.conf", linked_parent) > 0);
	/* Reject symlinked parent components before staging or publication. */
	errno = 0;
	assert(begin_config(linked_config, staged, sizeof(staged),
			    &stage_directory_fd) == NULL);
	assert(errno == ELOOP || errno == ENOTDIR);
	assert(stage_directory_fd == -1);
	assert(count_staged_files(directory, "client.conf.tmp.") == 0);
	read_exact(config, "new-config\n");
	errno = 0;
	assert(config_file_sync_parent(linked_config) != 0);
	assert(unlink(linked_parent) == 0);

	/* A failed flush must not replace the previous usable configuration. */
	assert(getrlimit(RLIMIT_FSIZE, &old_limit) == 0);
	fp = begin_config(config, staged, sizeof(staged), &stage_directory_fd);
	assert(fp != NULL);
	assert(fputs("must-not-publish\n", fp) >= 0);
	old_signal = signal(SIGXFSZ, SIG_IGN);
	assert(old_signal != SIG_ERR);
	zero_limit = old_limit;
	zero_limit.rlim_cur = 0;
	assert(setrlimit(RLIMIT_FSIZE, &zero_limit) == 0);
	errno = 0;
	assert(openvpn_config_file_publish(&fp, staged, config, 0644, &stage_directory_fd) == -1);
	write_errno = errno;
	assert(setrlimit(RLIMIT_FSIZE, &old_limit) == 0);
	assert(signal(SIGXFSZ, old_signal) != SIG_ERR);
	assert(write_errno == EFBIG);
	assert(fp == NULL);
	read_exact(config, "new-config\n");
	assert(count_staged_files(directory, "client.conf.tmp.") == 0);

	/* Replacing a symlink must replace the link itself, not its victim. */
	fp = fopen(victim, "w");
	assert(fp != NULL);
	assert(fputs("preserve-victim\n", fp) >= 0);
	assert(fclose(fp) == 0);
	assert(symlink(victim, symlink_path) == 0);
	fp = begin_config(symlink_path, staged, sizeof(staged), &stage_directory_fd);
	assert(fp != NULL);
	assert(fputs("replacement\n", fp) >= 0);
	assert(openvpn_config_file_publish(&fp, staged, symlink_path, 0644, &stage_directory_fd) == 0);
	assert(lstat(symlink_path, &after) == 0 && S_ISREG(after.st_mode));
	read_exact(victim, "preserve-victim\n");
	read_exact(symlink_path, "replacement\n");

	/* Rename failure must preserve the destination and remove the stage. */
	assert(mkdir(blocked, 0700) == 0);
	fp = fopen(sentinel, "w");
	assert(fp != NULL);
	assert(fputs("keep\n", fp) >= 0);
	assert(fclose(fp) == 0);
	fp = begin_config(blocked, staged, sizeof(staged), &stage_directory_fd);
	assert(fp != NULL);
	assert(fputs("unused\n", fp) >= 0);
	errno = 0;
	assert(openvpn_config_file_publish(&fp, staged, blocked, 0644, &stage_directory_fd) == -1);
	assert(errno != 0);
	read_exact(sentinel, "keep\n");
	assert(count_staged_files(directory, "blocked.tmp.") == 0);

	/* Invalid and undersized path arguments fail before creating a stage. */
	errno = 0;
	assert(openvpn_config_file_open(NULL, staged, sizeof(staged), &stage_directory_fd) == NULL);
	assert(errno == EINVAL);
	errno = 0;
	assert(openvpn_config_file_open(config, short_staged, sizeof(short_staged), &stage_directory_fd) == NULL);
	assert(errno == ENAMETOOLONG);

	assert(umask(old_umask) == 0000);
	assert(unlink(config) == 0);
	assert(unlink(published_config) == 0);
	assert(unlink(mkstemp_collision) == 0);
	assert(unlink(victim) == 0);
	assert(unlink(symlink_path) == 0);
	assert(unlink(sentinel) == 0);
	assert(rmdir(blocked) == 0);
	assert(rmdir(directory) == 0);

	puts("OpenVPN config atomic publication and failure preservation: PASS");
	return 0;
}
