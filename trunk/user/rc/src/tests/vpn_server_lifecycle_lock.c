#include <assert.h>
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>
#include "rc_io_retry_policy.h"

static unsigned int test_lifecycle_open_eintr_remaining;
static unsigned int test_lifecycle_open_calls;

static int
test_lifecycle_lock_open(const char *path, int flags, mode_t mode,
                         void *context)
{
	(void)context;
	assert(path != NULL && path[0] != '\0');
	assert(flags == (O_RDWR | O_CREAT | O_NOFOLLOW | O_CLOEXEC));
	assert(mode == (mode_t)(S_IRUSR | S_IWUSR));
	++test_lifecycle_open_calls;
	if (test_lifecycle_open_eintr_remaining > 0) {
		--test_lifecycle_open_eintr_remaining;
		errno = EINTR;
		return -1;
	}
	return open(path, flags, mode);
}

static int test_lifecycle_release_fd = -1;
static unsigned int test_lifecycle_unlock_eintr_remaining;
static unsigned int test_lifecycle_unlock_calls;
static unsigned int test_lifecycle_close_calls;
static int test_lifecycle_unlock_failure_errno;
static int test_lifecycle_close_failure_errno;

static int
test_lifecycle_lock_fcntl(int fd, int command, struct flock *lock)
{
	if (fd == test_lifecycle_release_fd && command == F_SETLK &&
	    lock != NULL && lock->l_type == F_UNLCK) {
		++test_lifecycle_unlock_calls;
		if (test_lifecycle_unlock_eintr_remaining > 0U) {
			--test_lifecycle_unlock_eintr_remaining;
			errno = EINTR;
			return -1;
		}
		if (test_lifecycle_unlock_failure_errno != 0) {
			errno = test_lifecycle_unlock_failure_errno;
			return -1;
		}
	}
	return fcntl(fd, command, lock);
}

static int
test_lifecycle_lock_close(int fd)
{
	if (fd == test_lifecycle_release_fd) {
		++test_lifecycle_close_calls;
		if (test_lifecycle_close_failure_errno != 0) {
			errno = test_lifecycle_close_failure_errno;
			return -1;
		}
	}
	return close(fd);
}

#define VPN_SERVER_LIFECYCLE_LOCK_OPEN test_lifecycle_lock_open
#define VPN_SERVER_LIFECYCLE_LOCK_FCNTL test_lifecycle_lock_fcntl
#define VPN_SERVER_LIFECYCLE_LOCK_CLOSE test_lifecycle_lock_close
#include "vpn_server_lifecycle_lock.h"

static void write_byte(int fd, char byte)
{
	ssize_t n;
	do { n = write(fd, &byte, 1); } while (n < 0 && errno == EINTR);
	assert(n == 1);
}
static char read_byte(int fd)
{
	char byte;
	ssize_t n;
	do { n = read(fd, &byte, 1); } while (n < 0 && errno == EINTR);
	assert(n == 1);
	return byte;
}
static void
test_lifecycle_lock_release_error_paths(const char *path)
{
	int fd, probe;

	/* A transient unlock EINTR must be retried before the descriptor closes. */
	fd = vpn_server_lifecycle_lock_acquire_path(path, 0);
	assert(fd >= 0);
	test_lifecycle_release_fd = fd;
	test_lifecycle_unlock_eintr_remaining = 2U;
	test_lifecycle_unlock_calls = 0U;
	test_lifecycle_close_calls = 0U;
	test_lifecycle_unlock_failure_errno = 0;
	test_lifecycle_close_failure_errno = 0;
	assert(vpn_server_lifecycle_lock_release(fd) == 0);
	assert(test_lifecycle_unlock_calls == 3U);
	assert(test_lifecycle_close_calls == 1U);
	test_lifecycle_release_fd = -1;

	/* Retry exhaustion must still close the descriptor and return EINTR. */
	fd = vpn_server_lifecycle_lock_acquire_path(path, 0);
	assert(fd >= 0);
	test_lifecycle_release_fd = fd;
	test_lifecycle_unlock_eintr_remaining =
		RC_LIFECYCLE_LOCK_MAX_INTERRUPTS + 1U;
	test_lifecycle_unlock_calls = 0U;
	test_lifecycle_close_calls = 0U;
	errno = 0;
	assert(vpn_server_lifecycle_lock_release(fd) == -1 && errno == EINTR);
	assert(test_lifecycle_unlock_calls ==
	       RC_LIFECYCLE_LOCK_MAX_INTERRUPTS + 1U);
	assert(test_lifecycle_close_calls == 1U);
	test_lifecycle_release_fd = -1;
	probe = vpn_server_lifecycle_lock_acquire_path(path, 0);
	assert(probe >= 0 && vpn_server_lifecycle_lock_release(probe) == 0);

	/* The first unlock error remains primary if descriptor close also fails. */
	fd = vpn_server_lifecycle_lock_acquire_path(path, 0);
	assert(fd >= 0);
	test_lifecycle_release_fd = fd;
	test_lifecycle_unlock_eintr_remaining = 0U;
	test_lifecycle_unlock_calls = 0U;
	test_lifecycle_close_calls = 0U;
	test_lifecycle_unlock_failure_errno = EIO;
	test_lifecycle_close_failure_errno = EBADF;
	errno = 0;
	assert(vpn_server_lifecycle_lock_release(fd) == -1 && errno == EIO);
	assert(test_lifecycle_unlock_calls == 1U);
	assert(test_lifecycle_close_calls == 1U);
	test_lifecycle_release_fd = -1;
	assert(close(fd) == 0);

	/* A close-only failure is reported even after the unlock succeeded. */
	fd = vpn_server_lifecycle_lock_acquire_path(path, 0);
	assert(fd >= 0);
	test_lifecycle_release_fd = fd;
	test_lifecycle_unlock_calls = 0U;
	test_lifecycle_close_calls = 0U;
	test_lifecycle_unlock_failure_errno = 0;
	test_lifecycle_close_failure_errno = EIO;
	errno = 0;
	assert(vpn_server_lifecycle_lock_release(fd) == -1 && errno == EIO);
	assert(test_lifecycle_unlock_calls == 1U);
	assert(test_lifecycle_close_calls == 1U);
	test_lifecycle_release_fd = -1;
	assert(close(fd) == 0);
	test_lifecycle_close_failure_errno = 0;
	probe = vpn_server_lifecycle_lock_acquire_path(path, 0);
	assert(probe >= 0 && vpn_server_lifecycle_lock_release(probe) == 0);
}

static void
test_lifecycle_tmp_directory_policy(void)
{
	struct stat tmp_stat;

	tmp_stat.st_mode = S_IFDIR | S_ISVTX | 0777;
	tmp_stat.st_uid = (uid_t)0;
	assert(vpn_server_lifecycle_lock_tmp_directory_is_trusted(&tmp_stat) == 0);

	tmp_stat.st_mode = S_IFDIR | 0777;
	errno = 0;
	assert(vpn_server_lifecycle_lock_tmp_directory_is_trusted(&tmp_stat) == -1);
	assert(errno == EPERM);

	tmp_stat.st_mode = S_IFDIR | S_ISVTX | 0777;
	tmp_stat.st_uid = (uid_t)1000;
	errno = 0;
	assert(vpn_server_lifecycle_lock_tmp_directory_is_trusted(&tmp_stat) == -1);
	assert(errno == EPERM);

	tmp_stat.st_mode = S_IFREG | S_ISVTX | 0777;
	tmp_stat.st_uid = (uid_t)0;
	errno = 0;
	assert(vpn_server_lifecycle_lock_tmp_directory_is_trusted(&tmp_stat) == -1);
	assert(errno == EPERM);

	errno = 0;
	assert(vpn_server_lifecycle_lock_tmp_directory_is_trusted(NULL) == -1);
	assert(errno == EPERM);
}

int main(void)
{
	char dir[] = "/tmp/vpns-lock-test.XXXXXX";
	char path[256], hard[256], sym[256], target[256], failed_open[256];
	struct stat before, after;
	int p2c[2], c2p[2], lockfd, childfd, status;
	pid_t child;

	assert(vpn_server_lifecycle_lock_acquire_path(NULL, 0) == -1 && errno == EINVAL);
	assert(vpn_server_lifecycle_lock_acquire_path("", 0) == -1 && errno == EINVAL);
	assert(vpn_server_lifecycle_lock_release(-1) == -1 && errno == EBADF);
	test_lifecycle_tmp_directory_policy();
	assert(mkdtemp(dir) != NULL);
	assert(snprintf(path,sizeof(path),"%s/lock",dir)>0);
	assert(snprintf(hard,sizeof(hard),"%s/hard",dir)>0);
	assert(snprintf(sym,sizeof(sym),"%s/sym",dir)>0);
	assert(snprintf(target,sizeof(target),"%s/target",dir)>0);
	assert(snprintf(failed_open,sizeof(failed_open),"%s/failed-open",dir)>0);

	test_lifecycle_open_eintr_remaining = 3;
	test_lifecycle_open_calls = 0;
	lockfd=vpn_server_lifecycle_lock_acquire_path(path,0);
	assert(lockfd>=0 && fstat(lockfd,&before)==0);
	assert(test_lifecycle_open_calls == 4);

	test_lifecycle_open_eintr_remaining = RC_IO_MAX_EINTR_RETRIES + 1U;
	test_lifecycle_open_calls = 0;
	errno = 0;
	assert(vpn_server_lifecycle_lock_acquire_path(failed_open,0)==-1 && errno==EINTR);
	assert(test_lifecycle_open_calls == RC_IO_MAX_EINTR_RETRIES + 1U);
	assert(access(failed_open,F_OK)==-1 && errno==ENOENT);
	test_lifecycle_open_eintr_remaining = 0;
	assert(S_ISREG(before.st_mode) && before.st_uid==geteuid());
	assert(before.st_nlink==1 && (before.st_mode&0777)==0600);
	assert(vpn_server_lifecycle_lock_release(lockfd)==0);
	assert(stat(path,&after)==0 && before.st_dev==after.st_dev && before.st_ino==after.st_ino);
	test_lifecycle_lock_release_error_paths(path);

	assert(pipe(p2c)==0 && pipe(c2p)==0);
	child=fork();
	assert(child>=0);
	if(child==0) {
		close(p2c[1]); close(c2p[0]);
		childfd=vpn_server_lifecycle_lock_acquire_path(path,0);
		if(childfd<0) _exit(10);
		write_byte(c2p[1],'L');
		if(read_byte(p2c[0])!='R') _exit(11);
		if(vpn_server_lifecycle_lock_release(childfd)!=0) _exit(12);
		_exit(0);
	}
	close(p2c[0]); close(c2p[1]);
	assert(read_byte(c2p[0])=='L');
	assert(vpn_server_lifecycle_lock_acquire_path(path,0)==-1 && errno==EBUSY);
	write_byte(p2c[1],'R'); close(p2c[1]);
	assert(waitpid(child,&status,0)==child && WIFEXITED(status) && WEXITSTATUS(status)==0);
	lockfd=vpn_server_lifecycle_lock_acquire_path(path,0);
	assert(lockfd>=0 && vpn_server_lifecycle_lock_release(lockfd)==0);
	close(c2p[0]);

	assert(chmod(path,0644)==0);
	assert(vpn_server_lifecycle_lock_acquire_path(path,0)==-1 && errno==EPERM);
	assert(chmod(path,0600)==0);
	assert(link(path,hard)==0);
	assert(vpn_server_lifecycle_lock_acquire_path(path,0)==-1 && errno==EPERM);
	assert(unlink(hard)==0);
	childfd=open(target,O_WRONLY|O_CREAT|O_EXCL,0600);
	assert(childfd>=0 && close(childfd)==0);
	assert(unlink(path)==0 && symlink(target,sym)==0);
	assert(vpn_server_lifecycle_lock_acquire_path(sym,0)==-1 && errno==ELOOP);
	assert(unlink(sym)==0 && unlink(target)==0);
	assert(vpn_server_lifecycle_lock_acquire_path(dir,0)==-1);
	assert(rmdir(dir)==0);
	puts("VPN server lifecycle lock policy: PASS");
	return 0;
}
