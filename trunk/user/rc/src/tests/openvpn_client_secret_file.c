#include <assert.h>
#include <dirent.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

/* Inject bounded fsync and staged-unlink interruptions without linker wrapping. */
static unsigned int openvpn_secret_fsync_calls;
static unsigned int openvpn_secret_fsync_eintr_remaining;
static unsigned int openvpn_secret_fsync_fail_on_call;
static int openvpn_secret_fsync_fail_errno;
static unsigned int openvpn_secret_unlink_calls;
static unsigned int openvpn_secret_unlink_eintr_remaining;
static unsigned int openvpn_secret_unlink_eacces_remaining;
static unsigned int openvpn_secret_unlinkat_calls;
static unsigned int openvpn_secret_unlinkat_eintr_remaining;
static unsigned int openvpn_secret_unlinkat_eacces_remaining;

static int
openvpn_secret_test_unlinkat(int directory_fd, const char *name, int flags)
{
	openvpn_secret_unlinkat_calls++;
	if (openvpn_secret_unlinkat_eintr_remaining != 0) {
		openvpn_secret_unlinkat_eintr_remaining--;
		errno = EINTR;
		return -1;
	}
	if (openvpn_secret_unlinkat_eacces_remaining != 0) {
		openvpn_secret_unlinkat_eacces_remaining--;
		errno = EACCES;
		return -1;
	}
	return unlinkat(directory_fd, name, flags);
}

static int
openvpn_secret_test_unlink(const char *path)
{
	openvpn_secret_unlink_calls++;
	if (openvpn_secret_unlink_eintr_remaining != 0) {
		openvpn_secret_unlink_eintr_remaining--;
		errno = EINTR;
		return -1;
	}
	if (openvpn_secret_unlink_eacces_remaining != 0) {
		openvpn_secret_unlink_eacces_remaining--;
		errno = EACCES;
		return -1;
	}
	return unlink(path);
}

static int
openvpn_secret_test_fsync(int fd)
{
	openvpn_secret_fsync_calls++;
	if (openvpn_secret_fsync_fail_on_call > 0U &&
	    openvpn_secret_fsync_calls == openvpn_secret_fsync_fail_on_call) {
		errno = openvpn_secret_fsync_fail_errno ?
			openvpn_secret_fsync_fail_errno : EIO;
		return -1;
	}
	if (openvpn_secret_fsync_eintr_remaining != 0) {
		openvpn_secret_fsync_eintr_remaining--;
		errno = EINTR;
		return -1;
	}
	return fsync(fd);
}
static const char *openvpn_secret_mkstemp_failure_path;
static int openvpn_secret_mkstemp_fail;

static int
openvpn_secret_test_mkstemp(char *template)
{
	if (openvpn_secret_mkstemp_fail) {
		strcpy(template, openvpn_secret_mkstemp_failure_path);
		openvpn_secret_mkstemp_fail = 0;
		errno = EEXIST;
		return -1;
	}
	return mkstemp(template);
}

#define CONFIG_FILE_SYNC_FSYNC(fd) openvpn_secret_test_fsync(fd)
#define CONFIG_FILE_SYNC_UNLINKAT(directory_fd, name, flags) \
	openvpn_secret_test_unlinkat((directory_fd), (name), (flags))
#define OPENVPN_CLIENT_SECRET_UNLINK(path) openvpn_secret_test_unlink(path)
#define OPENVPN_CLIENT_SECRET_MKSTEMP(path) openvpn_secret_test_mkstemp(path)
#include "openvpn_client_secret_file.h"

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


static void
write_stage_file(const char *path, mode_t mode)
{
	FILE *fp = fopen(path, "w");

	assert(fp != NULL);
	assert(fputs("staged-credential\n", fp) >= 0);
	assert(fclose(fp) == 0);
	assert(chmod(path, mode) == 0);
}

int
main(void)
{
	char directory[] = "/tmp/openvpn-secret-test.XXXXXX";
	char secret[256], post_rename_secret[256], victim[256], symlink_path[256];
	char blocked[256], sentinel[256];
	char missing_parent[256], linked_parent[256], linked_secret[256];
	char stale_stage[256], other_stage[256], unsafe_stage[256], stale_link[256];
	char mkstemp_collision[256];
	struct stat before, after;
	struct openvpn_client_secret_cleanup cleanup;
	mode_t old_umask;
	int published = 0;
	FILE *fp;

	assert(mkdtemp(directory) != NULL);
	assert(snprintf(secret, sizeof(secret), "%s/secret", directory) > 0);
	assert(snprintf(post_rename_secret, sizeof(post_rename_secret),
			"%s/post-rename-secret", directory) > 0);
	assert(snprintf(mkstemp_collision, sizeof(mkstemp_collision),
			"%s/mkstemp-collision", directory) > 0);
	assert(snprintf(victim, sizeof(victim), "%s/victim", directory) > 0);
	assert(snprintf(symlink_path, sizeof(symlink_path), "%s/symlink", directory) > 0);
	assert(snprintf(blocked, sizeof(blocked), "%s/blocked", directory) > 0);
	assert(snprintf(sentinel, sizeof(sentinel), "%s/blocked/sentinel", directory) > 0);

	/* A failed mkstemp may mutate its template; cleanup must not unlink it. */
	fp = fopen(mkstemp_collision, "w");
	assert(fp != NULL);
	assert(fputs("keep-collision-target\n", fp) >= 0);
	assert(fclose(fp) == 0);
	openvpn_secret_mkstemp_failure_path = mkstemp_collision;
	openvpn_secret_mkstemp_fail = 1;
	errno = 0;
	assert(openvpn_client_secret_publish(
		secret, "failed-user", "failed-password", &cleanup) == -1);
	assert(errno == EEXIST);
	assert(cleanup.directory_fd == -1);
	assert(cleanup.staged_path[0] == '\0');
	read_exact(mkstemp_collision, "keep-collision-target\n");
	assert(count_staged_files(directory, "secret.tmp.") == 0);

	old_umask = umask(0000);

	/* Reproduce the former fopen-then-chmod exposure under PID 1's umask. */
	fp = fopen(secret, "w+");
	assert(fp != NULL);
	assert(fputs("old-user\nold-password\n", fp) >= 0);
	assert(fclose(fp) == 0);
	assert(stat(secret, &before) == 0);
	assert((before.st_mode & 0777) == 0666);

	/* Replacement must publish a new owner-only inode, even at umask 0000. */
	assert(openvpn_client_secret_publish(secret, "vpn-user", "vpn-password", &cleanup) == 0);
	assert(stat(secret, &after) == 0);
	assert((after.st_mode & 0777) == 0600);
	assert(after.st_nlink == 1);
	assert(before.st_ino != after.st_ino);
	read_exact(secret, "vpn-user\nvpn-password\n");

	/*
	 * A parent fsync error is reported after rename: the caller must still
	 * know the new credential is visible so startup rollback can remove it.
	 */
	openvpn_secret_fsync_calls = 0;
	openvpn_secret_fsync_fail_on_call = 2U;
	openvpn_secret_fsync_fail_errno = EIO;
	published = 0;
	errno = 0;
	assert(openvpn_client_secret_publish_ex(
		post_rename_secret, "visible-user", "visible-password",
		&cleanup, &published) == -1);
	assert(errno == EIO);
	assert(published == 1);
	assert(openvpn_secret_fsync_calls == 3U);
	assert(cleanup.directory_fd == -1);
	assert(cleanup.staged_path[0] == '\0');
	openvpn_secret_fsync_fail_on_call = 0U;
	read_exact(post_rename_secret, "visible-user\nvisible-password\n");
	assert(count_staged_files(directory, "post-rename-secret.tmp.") == 0);
	assert(openvpn_client_secret_remove(post_rename_secret) == 0);

	/* Eight transient EINTRs are retried, then fsync completes successfully. */
	openvpn_secret_fsync_calls = 0;
	openvpn_secret_fsync_eintr_remaining = CONFIG_FILE_SYNC_MAX_EINTR_RETRIES;
	assert(openvpn_client_secret_publish(
		secret, "retry-user", "retry-password", &cleanup) == 0);
	assert(openvpn_secret_fsync_calls ==
	       CONFIG_FILE_SYNC_MAX_EINTR_RETRIES + 2U);
	read_exact(secret, "retry-user\nretry-password\n");

	/* The ninth consecutive EINTR is returned; publication must stay atomic. */
	openvpn_secret_fsync_calls = 0;
	openvpn_secret_fsync_eintr_remaining =
		CONFIG_FILE_SYNC_MAX_EINTR_RETRIES + 1U;
	openvpn_secret_unlink_calls = 0;
	openvpn_secret_unlink_eintr_remaining = 1;
	errno = 0;
	published = 1;
	assert(openvpn_client_secret_publish_ex(
		secret, "must-not-publish", "not-published", &cleanup,
		&published) == -1);
	assert(errno == EINTR);
	assert(published == 0);
	assert(openvpn_secret_unlink_calls == 2U);
	openvpn_secret_unlink_eintr_remaining = 0;
	/* Failed stage removal now also fsyncs the pinned parent directory. */
	assert(openvpn_secret_fsync_calls ==
	       CONFIG_FILE_SYNC_MAX_EINTR_RETRIES + 2U);
	openvpn_secret_fsync_eintr_remaining = 0;
	read_exact(secret, "retry-user\nretry-password\n");
	assert(count_staged_files(directory, "secret.tmp.") == 0);

	/* A non-EINTR unlink error transfers the pinned stage owner to the caller. */
	openvpn_secret_fsync_calls = 0;
	openvpn_secret_fsync_eintr_remaining =
		CONFIG_FILE_SYNC_MAX_EINTR_RETRIES + 1U;
	openvpn_secret_unlink_eacces_remaining = 2U;
	errno = 0;
	assert(openvpn_client_secret_publish(
		secret, "orphaned-stage", "must-be-retried", &cleanup) == -1);
	assert(errno == EINTR);
	assert(cleanup.directory_fd >= 0);
	assert(cleanup.staged_path[0] != '\0');
	assert(access(cleanup.staged_path, F_OK) == 0);
	assert(count_staged_files(directory, "secret.tmp.") == 1);

	/* A second unlink failure must keep both the path and descriptor live. */
	assert(openvpn_client_secret_cleanup_staged(&cleanup) == -1);
	assert(errno == EACCES);
	assert(cleanup.directory_fd >= 0);
	assert(cleanup.staged_path[0] != '\0');
	assert(access(cleanup.staged_path, F_OK) == 0);

	/* The next retry removes the orphan and durably syncs the parent. */
	openvpn_secret_fsync_eintr_remaining = 0;
	assert(openvpn_client_secret_cleanup_staged(&cleanup) == 0);
	assert(cleanup.directory_fd == -1);
	assert(cleanup.staged_path[0] == '\0');
	assert(count_staged_files(directory, "secret.tmp.") == 0);
	read_exact(secret, "retry-user\nretry-password\n");


	/* Next-start cleanup reaps only private temp names for this secret target. */
	assert(snprintf(stale_stage, sizeof(stale_stage),
			"%s/secret.tmp.A1b2C3", directory) > 0);
	assert(snprintf(other_stage, sizeof(other_stage),
			"%s/other.tmp.A1b2C3", directory) > 0);
	assert(snprintf(unsafe_stage, sizeof(unsafe_stage),
			"%s/secret.tmp.D4e5F6", directory) > 0);
	assert(snprintf(stale_link, sizeof(stale_link),
			"%s/secret.tmp.G7h8J9", directory) > 0);
	write_stage_file(stale_stage, S_IRUSR | S_IWUSR);
	write_stage_file(other_stage, S_IRUSR | S_IWUSR);
	openvpn_secret_fsync_calls = 0;
	assert(openvpn_client_secret_cleanup_stale(secret) == 0);
	errno = 0;
	assert(access(stale_stage, F_OK) != 0 && errno == ENOENT);
	assert(access(other_stage, F_OK) == 0);
	assert(openvpn_secret_fsync_calls == 1U);

	/* Never unlink a matching name if its mode is broader than 0600. */
	write_stage_file(unsafe_stage, S_IRUSR | S_IWUSR | S_IRGRP);
	errno = 0;
	assert(openvpn_client_secret_cleanup_stale(secret) == -1);
	assert(errno == EPERM);
	assert(access(unsafe_stage, F_OK) == 0);
	assert(chmod(unsafe_stage, S_IRUSR | S_IWUSR) == 0);
	assert(openvpn_client_secret_cleanup_stale(secret) == 0);
	errno = 0;
	assert(access(unsafe_stage, F_OK) != 0 && errno == ENOENT);

	/* fstatat uses AT_SYMLINK_NOFOLLOW: suspicious symlinks are left intact. */
	assert(symlink(victim, stale_link) == 0);
	errno = 0;
	assert(openvpn_client_secret_cleanup_stale(secret) == -1);
	assert(errno == EPERM);
	assert(lstat(stale_link, &after) == 0 && S_ISLNK(after.st_mode));
	assert(unlink(stale_link) == 0);
	assert(unlink(other_stage) == 0);
	assert(openvpn_client_secret_cleanup_stale(secret) == 0);

	assert(config_file_sync_parent(secret) == 0);
	assert(snprintf(missing_parent, sizeof(missing_parent),
			"%s/missing/secret", directory) > 0);
	errno = 0;
	assert(config_file_sync_parent(missing_parent) != 0);
	assert(errno == ENOENT);
	assert(snprintf(linked_parent, sizeof(linked_parent),
			"%s/linked-parent", directory) > 0);
	assert(symlink(directory, linked_parent) == 0);
	assert(snprintf(linked_secret, sizeof(linked_secret),
			"%s/secret", linked_parent) > 0);
	/* Parent symlinks must not redirect a privileged credential publication. */
	errno = 0;
	assert(openvpn_client_secret_publish(
		linked_secret, "redirected-user", "redirected-password", &cleanup) == -1);
	assert(errno == ELOOP || errno == ENOTDIR);
	read_exact(secret, "retry-user\nretry-password\n");
	assert(count_staged_files(directory, "secret.tmp.") == 0);
	errno = 0;
	assert(config_file_sync_parent(linked_secret) != 0);
	assert(unlink(linked_parent) == 0);

	/* Credentials are exactly two lines; CR/LF injection is rejected pre-stage. */
	errno = 0;
	assert(openvpn_client_secret_publish(secret, "bad\nuser", "unused", &cleanup) == -1);
	assert(errno == EINVAL);
	read_exact(secret, "retry-user\nretry-password\n");
	assert(count_staged_files(directory, "secret.tmp.") == 0);
	errno = 0;
	assert(openvpn_client_secret_publish(secret, "unused", "bad\rpassword", &cleanup) == -1);
	assert(errno == EINVAL);
	read_exact(secret, "retry-user\nretry-password\n");
	assert(count_staged_files(directory, "secret.tmp.") == 0);

	/* Atomic rename replaces a symlink itself; it must not overwrite target. */
	fp = fopen(victim, "w");
	assert(fp != NULL);
	assert(fputs("preserve-victim\n", fp) >= 0);
	assert(fclose(fp) == 0);
	assert(symlink(victim, symlink_path) == 0);
	assert(openvpn_client_secret_publish(symlink_path, "new-user", "new-pass", &cleanup) == 0);
	assert(lstat(symlink_path, &after) == 0 && S_ISREG(after.st_mode));
	assert((after.st_mode & 0777) == 0600);
	read_exact(victim, "preserve-victim\n");
	read_exact(symlink_path, "new-user\nnew-pass\n");

	/* Removing the final component must unlink a symlink, never its target. */
	assert(unlink(symlink_path) == 0);
	assert(symlink(victim, symlink_path) == 0);
	errno = 0;
	assert(openvpn_client_secret_remove(symlink_path) == 0);
	assert(lstat(symlink_path, &after) != 0 && errno == ENOENT);
	read_exact(victim, "preserve-victim\n");

	/* A published credential is removed durably, retrying transient EINTR. */
	openvpn_secret_unlinkat_calls = 0;
	openvpn_secret_unlinkat_eintr_remaining = 2;
	assert(openvpn_client_secret_remove(secret) == 0);
	assert(openvpn_secret_unlinkat_calls == 3U);
	errno = 0;
	assert(access(secret, F_OK) != 0 && errno == ENOENT);
	assert(openvpn_client_secret_remove(secret) == 0);

	/* Do not hide permission errors or report success while a secret remains. */
	assert(openvpn_client_secret_publish(secret, "remove-user", "remove-pass", &cleanup) == 0);
	openvpn_secret_unlinkat_eacces_remaining = 1;
	errno = 0;
	assert(openvpn_client_secret_remove(secret) == -1);
	assert(errno == EACCES);
	assert(access(secret, F_OK) == 0);
	assert(openvpn_client_secret_remove(secret) == 0);
	openvpn_secret_unlinkat_eacces_remaining = 0;
	errno = 0;
	assert(access(secret, F_OK) != 0 && errno == ENOENT);

	/* A failed rename leaves the old destination untouched and removes stage. */
	assert(mkdir(blocked, 0700) == 0);
	fp = fopen(sentinel, "w");
	assert(fp != NULL);
	assert(fputs("keep\n", fp) >= 0);
	assert(fclose(fp) == 0);
	errno = 0;
	assert(openvpn_client_secret_publish(blocked, "unused", "unused", &cleanup) == -1);
	assert(errno != 0);
	read_exact(sentinel, "keep\n");
	assert(count_staged_files(directory, "blocked.tmp.") == 0);

	errno = 0;
	assert(openvpn_client_secret_publish(NULL, "user", "pass", &cleanup) == -1);
	assert(errno == EINVAL);

	assert(umask(old_umask) == 0000);
	if (unlink(secret) != 0)
		assert(errno == ENOENT);
	assert(unlink(victim) == 0);
	assert(unlink(mkstemp_collision) == 0);
	if (unlink(symlink_path) != 0)
		assert(errno == ENOENT);
	assert(unlink(sentinel) == 0);
	assert(rmdir(blocked) == 0);
	assert(rmdir(directory) == 0);

	puts("OpenVPN client credential staging policy: PASS");
	return 0;
}
