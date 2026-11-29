#define _GNU_SOURCE 1
#include <assert.h>
#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>

#include "networkmap_pid_file_policy.h"

static void
write_file(const char *path, const char *content)
{
	int fd = open(path, O_CREAT | O_WRONLY | O_TRUNC, 0600);
	size_t length = strlen(content), written = 0;

	assert(fd >= 0);
	while (written < length) {
		ssize_t count = write(fd, content + written, length - written);
		assert(count > 0);
		written += (size_t)count;
	}
	assert(close(fd) == 0);
}

static void
assert_file_contents(const char *path, const char *expected)
{
	char content[64];
	int fd = open(path, O_RDONLY);
	ssize_t count;

	assert(fd >= 0);
	count = read(fd, content, sizeof(content) - 1);
	assert(count >= 0);
	content[count] = '\0';
	assert(close(fd) == 0);
	assert(strcmp(content, expected) == 0);
}

int
main(void)
{
	char directory[] = "/tmp/networkmap-pid-policy.XXXXXX";
	char *dir;
	char path[PATH_MAX], target[PATH_MAX], lock_path[PATH_MAX];
	char blocked_path[PATH_MAX], blocked_lock[PATH_MAX], replacement[PATH_MAX];
	struct networkmap_pid_file_identity old_identity, new_identity, failed_identity;
	struct stat st;

	dir = mkdtemp(directory);
	assert(dir != NULL);
	assert(snprintf(path, sizeof(path), "%s/networkmap.pid", dir) > 0);
	assert(snprintf(target, sizeof(target), "%s/target", dir) > 0);
	assert(snprintf(lock_path, sizeof(lock_path), "%s.lock", path) > 0);
	assert(snprintf(blocked_path, sizeof(blocked_path), "%s/blocked.pid", dir) > 0);
	assert(snprintf(blocked_lock, sizeof(blocked_lock), "%s.lock", blocked_path) > 0);
	assert(snprintf(replacement, sizeof(replacement), "%s/replacement", dir) > 0);
	memset(&old_identity, 0, sizeof(old_identity));
	memset(&new_identity, 0, sizeof(new_identity));
	memset(&failed_identity, 0, sizeof(failed_identity));
	assert(networkmap_pid_file_publish_error(EACCES) == EACCES);
	assert(networkmap_pid_file_publish_error(0) == EIO);
	assert(networkmap_pid_file_publish_error(-1) == EIO);

	/* Existing destination symlinks are replaced, never followed/truncated. */
	write_file(target, "target must remain unchanged\n");
	assert(symlink(target, path) == 0);
	assert(networkmap_pid_file_publish(path, 101, &old_identity) == 0);
	assert(old_identity.valid);
	assert(lstat(path, &st) == 0 && S_ISREG(st.st_mode));
	assert((st.st_mode & 0777) == 0644);
	assert_file_contents(path, "101\n");
	assert_file_contents(target, "target must remain unchanged\n");

	/* A new daemon's publication must survive cleanup by the old daemon. */
	assert(networkmap_pid_file_publish(path, 202, &new_identity) == 0);
	assert(new_identity.valid);
	assert(old_identity.device != new_identity.device ||
	       old_identity.inode != new_identity.inode);
	assert(networkmap_pid_file_remove(path, &old_identity) == 0);
	assert(!old_identity.valid);
	assert_file_contents(path, "202\n");
	assert(networkmap_pid_file_remove(path, &new_identity) == 0);
	assert(!new_identity.valid);
	assert(access(path, F_OK) != 0 && errno == ENOENT);

	/* Cleanup must also leave a later unrelated replacement untouched. */
	assert(networkmap_pid_file_publish(path, 303, &old_identity) == 0);
	write_file(replacement, "external replacement\n");
	assert(rename(replacement, path) == 0);
	assert(networkmap_pid_file_remove(path, &old_identity) == 0);
	assert(!old_identity.valid);
	assert_file_contents(path, "external replacement\n");

	/* A failed republish must retain the caller's previous inode identity. */
	assert(networkmap_pid_file_publish(path, 404, &old_identity) == 0);
	write_file(target, "lock target must remain unchanged\n");
	assert(symlink(target, blocked_lock) == 0);
	errno = 0;
	assert(networkmap_pid_file_publish(blocked_path, 505, &old_identity) == -1);
	assert(networkmap_pid_file_publish_error(errno) != 0);
	assert(old_identity.valid);
	errno = 0;
	assert(networkmap_pid_file_publish(blocked_path, 506, &failed_identity) == -1);
	assert(!failed_identity.valid);
	assert(networkmap_pid_file_publish_error(errno) != 0);
	assert_file_contents(path, "404\n");
	assert_file_contents(target, "lock target must remain unchanged\n");
	assert(access(blocked_path, F_OK) != 0 && errno == ENOENT);
	assert(networkmap_pid_file_remove(path, &old_identity) == 0);
	assert(access(path, F_OK) != 0 && errno == ENOENT);

	assert(unlink(lock_path) == 0);
	assert(unlink(target) == 0);
	assert(unlink(blocked_lock) == 0);
	assert(rmdir(dir) == 0);

	puts("networkmap PID file atomic publish, symlink rejection and inode-owned cleanup: PASS");
	return 0;
}
