#define _GNU_SOURCE

#include <assert.h>
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

/* One injected EINTR verifies every transaction durability boundary. */
static int transaction_fsync_interrupt_call = -1;
static int transaction_fsync_fail_call = -1;
static int transaction_fsync_call_count;

static unsigned int transaction_unlink_eintr_remaining;
static unsigned int transaction_unlink_call_count;
static int transaction_unlink_error;

static int
samba_transaction_test_unlink(const char *path)
{
	transaction_unlink_call_count++;
	if (transaction_unlink_eintr_remaining != 0U) {
		transaction_unlink_eintr_remaining--;
		errno = EINTR;
		return -1;
	}
	if (transaction_unlink_error != 0) {
		errno = transaction_unlink_error;
		return -1;
	}
	return unlink(path);
}

static int
samba_transaction_test_fsync(int fd)
{
	transaction_fsync_call_count++;
	if (transaction_fsync_call_count == transaction_fsync_fail_call) {
		errno = EIO;
		return -1;
	}
	if (transaction_fsync_call_count == transaction_fsync_interrupt_call) {
		errno = EINTR;
		return -1;
	}
	return fsync(fd);
}


#define TRANSACTION_TEST_IO_SCRIPT_MAX 64
#define TRANSACTION_TEST_IO_PASS 0
#define TRANSACTION_TEST_IO_EINTR 1
#define TRANSACTION_TEST_IO_SHORT 2

struct transaction_test_io_step {
	int action;
	size_t amount;
};

static struct transaction_test_io_step transaction_read_script[TRANSACTION_TEST_IO_SCRIPT_MAX];
static struct transaction_test_io_step transaction_write_script[TRANSACTION_TEST_IO_SCRIPT_MAX];
static size_t transaction_read_script_length;
static size_t transaction_read_script_position;
static size_t transaction_write_script_length;
static size_t transaction_write_script_position;
static unsigned int transaction_read_call_count;
static unsigned int transaction_write_call_count;
static unsigned int transaction_lock_eintr_remaining;
static unsigned int transaction_lock_call_count;

static void
transaction_script_reset(struct transaction_test_io_step *script,
                         size_t *length, size_t *position)
{
	(void)script;
	*length = 0;
	*position = 0;
}

static void
transaction_script_add(struct transaction_test_io_step *script,
                       size_t *length, int action, size_t amount)
{
	assert(*length < TRANSACTION_TEST_IO_SCRIPT_MAX);
	script[*length].action = action;
	script[*length].amount = amount;
	++*length;
}

static void
transaction_script_add_eintr(struct transaction_test_io_step *script,
                             size_t *length, unsigned int count)
{
	unsigned int i;
	for (i = 0; i < count; ++i)
		transaction_script_add(script, length, TRANSACTION_TEST_IO_EINTR, 0);
}

static ssize_t
samba_transaction_test_read(int fd, void *buffer, size_t size)
{
	++transaction_read_call_count;
	if (transaction_read_script_position < transaction_read_script_length) {
		struct transaction_test_io_step step =
			transaction_read_script[transaction_read_script_position++];
		if (step.action == TRANSACTION_TEST_IO_EINTR) {
			errno = EINTR;
			return -1;
		}
		if (step.action == TRANSACTION_TEST_IO_SHORT) {
			size_t amount = step.amount < size ? step.amount : size;
			return read(fd, buffer, amount);
		}
	}
	return read(fd, buffer, size);
}

static ssize_t
samba_transaction_test_write(int fd, const void *buffer, size_t size)
{
	++transaction_write_call_count;
	if (transaction_write_script_position < transaction_write_script_length) {
		struct transaction_test_io_step step =
			transaction_write_script[transaction_write_script_position++];
		if (step.action == TRANSACTION_TEST_IO_EINTR) {
			errno = EINTR;
			return -1;
		}
		if (step.action == TRANSACTION_TEST_IO_SHORT) {
			size_t amount = step.amount < size ? step.amount : size;
			return write(fd, buffer, amount);
		}
	}
	return write(fd, buffer, size);
}

static int
samba_transaction_test_fcntl(int fd, int command, struct flock *lock)
{
	if (command == F_SETLKW) {
		++transaction_lock_call_count;
		if (transaction_lock_eintr_remaining != 0U) {
			--transaction_lock_eintr_remaining;
			errno = EINTR;
			return -1;
		}
	}
	return fcntl(fd, command, lock);
}

#define SAMBA_CONFIG_TRANSACTION_READ(fd, buffer, size) \
	samba_transaction_test_read((fd), (buffer), (size))
#define SAMBA_CONFIG_TRANSACTION_WRITE(fd, buffer, size) \
	samba_transaction_test_write((fd), (buffer), (size))
#define SAMBA_CONFIG_TRANSACTION_FCNTL(fd, command, argument) \
	samba_transaction_test_fcntl((fd), (command), (argument))

#define CONFIG_FILE_SYNC_FSYNC(fd) samba_transaction_test_fsync(fd)
#define CONFIG_FILE_SYNC_UNLINK(path) samba_transaction_test_unlink(path)
#include "samba_config_transaction.h"

static void
write_text(const char *path, const char *text, mode_t mode)
{
	FILE *fp = fopen(path, "w");

	assert(fp != NULL);
	assert(fputs(text, fp) >= 0);
	assert(fclose(fp) == 0);
	assert(chmod(path, mode) == 0);
}

static void
replace_text(const char *path, const char *temporary,
             const char *text, mode_t mode)
{
	write_text(temporary, text, mode);
	assert(rename(temporary, path) == 0);
}

static void
assert_text(const char *path, const char *expected)
{
	char buffer[256];
	FILE *fp = fopen(path, "r");

	assert(fp != NULL);
	assert(fgets(buffer, sizeof(buffer), fp) != NULL);
	assert(fclose(fp) == 0);
	assert(strcmp(buffer, expected) == 0);
}

static void
make_path(char *path, size_t size, const char *directory, const char *leaf)
{
	int length = snprintf(path, size, "%s/%s", directory, leaf);

	assert(length > 0 && (size_t)length < size);
}

static void
test_config_file_unlink_retries_and_preserves_failed_path(void)
{
	char root[] = "/tmp/samba-config-unlink.XXXXXX";
	char path[256];
	struct stat st;

	assert(mkdtemp(root) != NULL);
	make_path(path, sizeof(path), root, "secret.tmp");
	write_text(path, "plaintext credential\n", 0600);

	transaction_unlink_call_count = 0U;
	transaction_unlink_eintr_remaining = 1U;
	assert(config_file_unlink_staged(path) == 0);
	assert(transaction_unlink_call_count == 2U);
	assert(access(path, F_OK) != 0 && errno == ENOENT);

	write_text(path, "plaintext credential\n", 0600);
	transaction_unlink_call_count = 0U;
	transaction_unlink_eintr_remaining =
		CONFIG_FILE_SYNC_MAX_UNLINK_EINTR_RETRIES + 1U;
	errno = 0;
	assert(config_file_unlink_staged(path) == -1);
	assert(errno == EINTR);
	assert(transaction_unlink_call_count ==
	       CONFIG_FILE_SYNC_MAX_UNLINK_EINTR_RETRIES + 1U);
	assert(stat(path, &st) == 0 && S_ISREG(st.st_mode));

	transaction_unlink_eintr_remaining = 0U;
	assert(config_file_unlink_staged(path) == 0);
	assert(access(path, F_OK) != 0 && errno == ENOENT);
	assert(rmdir(root) == 0);
}

static void
test_transaction_restore_retries_unlink_eintr(void)
{
	char root[] = "/tmp/samba-transaction-rollback-unlink.XXXXXX";
	char target[256], unused[256];
	struct stat st;

	assert(mkdtemp(root) != NULL);
	make_path(target, sizeof(target), root, "first-run-passdb");
	make_path(unused, sizeof(unused), root, "unused-snapshot");

	/* The production first-run rollback must retry a transient interruption. */
	write_text(target, "newly published passdb\n", 0600);
	transaction_unlink_call_count = 0U;
	transaction_unlink_eintr_remaining = 2U;
	transaction_unlink_error = 0;
	transaction_fsync_interrupt_call = -1;
	transaction_fsync_call_count = 0;
	assert(samba_config_transaction_restore_file(
		target, unused, unused, 0) == 0);
	assert(transaction_unlink_call_count == 3U);
	assert(access(target, F_OK) != 0 && errno == ENOENT);

	/* Exhaustion is bounded and must leave the target available for recovery. */
	write_text(target, "newly published passdb\n", 0600);
	transaction_unlink_call_count = 0U;
	transaction_unlink_eintr_remaining =
		CONFIG_FILE_SYNC_MAX_UNLINK_EINTR_RETRIES + 1U;
	errno = 0;
	assert(samba_config_transaction_restore_file(
		target, unused, unused, 0) == -1);
	assert(errno == EINTR);
	assert(transaction_unlink_call_count ==
	       CONFIG_FILE_SYNC_MAX_UNLINK_EINTR_RETRIES + 1U);
	assert(stat(target, &st) == 0 && S_ISREG(st.st_mode));

	/* Non-EINTR errors are not retried and do not remove the passdb. */
	transaction_unlink_eintr_remaining = 0U;
	transaction_unlink_error = EACCES;
	transaction_unlink_call_count = 0U;
	errno = 0;
	assert(samba_config_transaction_restore_file(
		target, unused, unused, 0) == -1);
	assert(errno == EACCES);
	assert(transaction_unlink_call_count == 1U);
	assert(stat(target, &st) == 0 && S_ISREG(st.st_mode));

	transaction_unlink_error = 0;
	assert(samba_config_transaction_restore_file(
		target, unused, unused, 0) == 0);
	assert(access(target, F_OK) != 0 && errno == ENOENT);
	assert(rmdir(root) == 0);
}

static void
test_transaction_sync_retries_eintr(void)
{
	char root[] = "/tmp/samba-config-eintr.XXXXXX";
	char directory[256], passdb[256], state[256];

	assert(mkdtemp(root) != NULL);
	make_path(directory, sizeof(directory), root, "transaction");
	make_path(passdb, sizeof(passdb), root, "smbpasswd");
	make_path(state, sizeof(state), directory, "state");
	assert(mkdir(directory, 0700) == 0);
	write_text(passdb, "private hashes\n", 0600);

	transaction_fsync_call_count = 0;
	transaction_fsync_interrupt_call = 1;
	assert(samba_config_transaction_sync_directory(directory) == 0);
	transaction_fsync_interrupt_call = -1;
	assert(transaction_fsync_call_count == 2);

	transaction_fsync_call_count = 0;
	transaction_fsync_interrupt_call = 1;
	assert(samba_config_transaction_sync_file(passdb) == 0);
	transaction_fsync_interrupt_call = -1;
	assert(transaction_fsync_call_count == 2);

	transaction_fsync_call_count = 0;
	transaction_fsync_interrupt_call = 1;
	assert(samba_config_transaction_prepare_parent_directory(directory) == 0);
	transaction_fsync_interrupt_call = -1;
	assert(transaction_fsync_call_count == 2);

	transaction_fsync_call_count = 0;
	transaction_fsync_interrupt_call = 1;
	assert(samba_config_transaction_write_state(directory, 1, 1, "PREPARED") == 0);
	transaction_fsync_interrupt_call = -1;
	assert(transaction_fsync_call_count == 3);
	assert(access(state, F_OK) == 0);

	assert(unlink(state) == 0);
	assert(unlink(passdb) == 0);
	assert(rmdir(directory) == 0);
	assert(rmdir(root) == 0);
}


static void
test_transaction_journal_write_eintr_is_bounded(void)
{
	char root[] = "/tmp/samba-config-write-eintr.XXXXXX";
	char directory[256], state_path[256], next_path[256];
	unsigned int budget = RC_IO_MAX_EINTR_RETRIES;

	assert(mkdtemp(root) != NULL);
	make_path(directory, sizeof(directory), root, "transaction");
	make_path(state_path, sizeof(state_path), directory, "state");
	make_path(next_path, sizeof(next_path), directory, "state.new");
	assert(mkdir(directory, 0700) == 0);

	transaction_script_reset(transaction_write_script,
		&transaction_write_script_length, &transaction_write_script_position);
	transaction_write_call_count = 0;
	transaction_script_add_eintr(transaction_write_script,
		&transaction_write_script_length, budget + 1U);
	errno = 0;
	assert(samba_config_transaction_write_state(directory, 1, 1, "PREPARED") == -1);
	assert(errno == EINTR);
	assert(transaction_write_call_count == budget + 1U);
	assert(access(next_path, F_OK) != 0 && errno == ENOENT);

	transaction_script_reset(transaction_write_script,
		&transaction_write_script_length, &transaction_write_script_position);
	transaction_write_call_count = 0;
	transaction_script_add_eintr(transaction_write_script,
		&transaction_write_script_length, budget + 1U);
	errno = 0;
	assert(samba_config_transaction_write_state_with_accounts(
		directory, 1, 1, 1, 1, "PREPARED") == -1);
	assert(errno == EINTR);
	assert(transaction_write_call_count == budget + 1U);
	assert(access(next_path, F_OK) != 0 && errno == ENOENT);

	transaction_script_reset(transaction_write_script,
		&transaction_write_script_length, &transaction_write_script_position);
	transaction_write_call_count = 0;
	transaction_script_add_eintr(transaction_write_script,
		&transaction_write_script_length, budget);
	transaction_script_add(transaction_write_script, &transaction_write_script_length,
		TRANSACTION_TEST_IO_SHORT, 1);
	transaction_script_add_eintr(transaction_write_script,
		&transaction_write_script_length, budget);
	assert(samba_config_transaction_write_state(directory, 1, 1, "PREPARED") == 0);
	assert(transaction_write_call_count == (budget * 2U) + 2U);
	assert(unlink(state_path) == 0);

	transaction_script_reset(transaction_write_script,
		&transaction_write_script_length, &transaction_write_script_position);
	transaction_write_call_count = 0;
	transaction_script_add_eintr(transaction_write_script,
		&transaction_write_script_length, budget);
	transaction_script_add(transaction_write_script, &transaction_write_script_length,
		TRANSACTION_TEST_IO_SHORT, 1);
	transaction_script_add_eintr(transaction_write_script,
		&transaction_write_script_length, budget);
	assert(samba_config_transaction_write_state_with_accounts(
		directory, 1, 1, 1, 1, "PREPARED") == 0);
	assert(transaction_write_call_count == (budget * 2U) + 2U);
	assert(unlink(state_path) == 0);

	assert(rmdir(directory) == 0);
	assert(rmdir(root) == 0);
}

static void
test_transaction_journal_read_eintr_is_bounded(void)
{
	char root[] = "/tmp/samba-config-read-eintr.XXXXXX";
	char directory[256], state_path[256];
	char oversized_v1[128], oversized_v2[160];
	int fd, passdb, config, passwd, group, tracks_accounts, committed;
	unsigned int budget = RC_IO_MAX_EINTR_RETRIES;

	assert(mkdtemp(root) != NULL);
	make_path(directory, sizeof(directory), root, "transaction");
	make_path(state_path, sizeof(state_path), directory, "state");
	assert(mkdir(directory, 0700) == 0);

	assert(samba_config_transaction_write_state(directory, 1, 1, "PREPARED") == 0);
	transaction_script_reset(transaction_read_script,
		&transaction_read_script_length, &transaction_read_script_position);
	transaction_read_call_count = 0;
	transaction_script_add_eintr(transaction_read_script,
		&transaction_read_script_length, budget + 1U);
	errno = 0;
	assert(samba_config_transaction_read_state(directory, &passdb, &config, &committed) == -1);
	assert(errno == EINTR);
	assert(transaction_read_call_count == budget + 1U);

	transaction_script_reset(transaction_read_script,
		&transaction_read_script_length, &transaction_read_script_position);
	transaction_read_call_count = 0;
	transaction_script_add_eintr(transaction_read_script,
		&transaction_read_script_length, budget);
	transaction_script_add(transaction_read_script, &transaction_read_script_length,
		TRANSACTION_TEST_IO_SHORT, 1);
	transaction_script_add_eintr(transaction_read_script,
		&transaction_read_script_length, budget);
	assert(samba_config_transaction_read_state(directory, &passdb, &config, &committed) == 1);
	assert(transaction_read_call_count >= (budget * 2U) + 2U);
	assert(unlink(state_path) == 0);

	assert(samba_config_transaction_write_state_with_accounts(
		directory, 1, 1, 1, 1, "PREPARED") == 0);
	transaction_script_reset(transaction_read_script,
		&transaction_read_script_length, &transaction_read_script_position);
	transaction_read_call_count = 0;
	transaction_script_add_eintr(transaction_read_script,
		&transaction_read_script_length, budget + 1U);
	errno = 0;
	assert(samba_config_transaction_read_state_with_accounts(
		directory, &passdb, &config, &passwd, &group,
		&tracks_accounts, &committed) == -1);
	assert(errno == EINTR);
	assert(transaction_read_call_count == budget + 1U);

	transaction_script_reset(transaction_read_script,
		&transaction_read_script_length, &transaction_read_script_position);
	transaction_read_call_count = 0;
	transaction_script_add_eintr(transaction_read_script,
		&transaction_read_script_length, budget);
	transaction_script_add(transaction_read_script, &transaction_read_script_length,
		TRANSACTION_TEST_IO_SHORT, 1);
	transaction_script_add_eintr(transaction_read_script,
		&transaction_read_script_length, budget);
	assert(samba_config_transaction_read_state_with_accounts(
		directory, &passdb, &config, &passwd, &group,
		&tracks_accounts, &committed) == 1);
	assert(transaction_read_call_count >= (budget * 2U) + 2U);
	assert(unlink(state_path) == 0);

	memset(oversized_v1, 'x', sizeof(oversized_v1));
	fd = open(state_path, O_WRONLY | O_CREAT | O_TRUNC, 0600);
	assert(fd >= 0);
	assert(write(fd, oversized_v1, sizeof(oversized_v1)) == (ssize_t)sizeof(oversized_v1));
	assert(close(fd) == 0);
	transaction_script_reset(transaction_read_script,
		&transaction_read_script_length, &transaction_read_script_position);
	transaction_read_call_count = 0;
	transaction_script_add(transaction_read_script, &transaction_read_script_length,
		TRANSACTION_TEST_IO_PASS, 0);
	transaction_script_add_eintr(transaction_read_script,
		&transaction_read_script_length, budget + 1U);
	errno = 0;
	assert(samba_config_transaction_read_state(directory, &passdb, &config, &committed) == -1);
	assert(errno == EINTR);

	memset(oversized_v2, 'x', sizeof(oversized_v2));
	assert(unlink(state_path) == 0);
	fd = open(state_path, O_WRONLY | O_CREAT | O_TRUNC, 0600);
	assert(fd >= 0);
	assert(write(fd, oversized_v2, sizeof(oversized_v2)) == (ssize_t)sizeof(oversized_v2));
	assert(close(fd) == 0);
	transaction_script_reset(transaction_read_script,
		&transaction_read_script_length, &transaction_read_script_position);
	transaction_read_call_count = 0;
	transaction_script_add(transaction_read_script, &transaction_read_script_length,
		TRANSACTION_TEST_IO_PASS, 0);
	transaction_script_add_eintr(transaction_read_script,
		&transaction_read_script_length, budget + 1U);
	errno = 0;
	assert(samba_config_transaction_read_state_with_accounts(
		directory, &passdb, &config, &passwd, &group,
		&tracks_accounts, &committed) == -1);
	assert(errno == EINTR);

	assert(unlink(state_path) == 0);
	assert(rmdir(directory) == 0);
	assert(rmdir(root) == 0);
}

static void
test_transaction_lock_rejects_nonregular_path_with_einval(void)
{
	char root[] = "/tmp/samba-config-lock-type.XXXXXX";
	char lock_path[256];

	assert(mkdtemp(root) != NULL);
	make_path(lock_path, sizeof(lock_path), root, "lock.fifo");
	assert(mkfifo(lock_path, 0600) == 0);

	/* A successful open/fstat must not leak this caller-owned stale errno. */
	errno = EINTR;
	assert(samba_config_transaction_lock_acquire(lock_path) == -1);
	assert(errno == EINVAL);

	assert(unlink(lock_path) == 0);
	assert(rmdir(root) == 0);
}

static void
test_transaction_lock_rejects_hard_link_without_chmod(void)
{
	char root[] = "/tmp/samba-config-lock-hardlink.XXXXXX";
	char protected_path[256], lock_path[256];
	struct stat st;
	int fd;

	assert(mkdtemp(root) != NULL);
	make_path(protected_path, sizeof(protected_path), root, "protected");
	make_path(lock_path, sizeof(lock_path), root, "lock");
	fd = open(protected_path, O_WRONLY | O_CREAT | O_EXCL, 0600);
	assert(fd >= 0);
	assert(fchmod(fd, 0644) == 0);
	assert(close(fd) == 0);
	assert(link(protected_path, lock_path) == 0);

	assert(lstat(protected_path, &st) == 0);
	assert(st.st_nlink == 2);
	assert((st.st_mode & 07777) == 0644);

	/* Reject the alias before fchmod can mutate the other name's inode. */
	errno = 0;
	assert(samba_config_transaction_lock_acquire(lock_path) == -1);
	assert(errno == EINVAL);
	assert(lstat(protected_path, &st) == 0);
	assert(st.st_nlink == 2);
	assert((st.st_mode & 07777) == 0644);

	assert(unlink(lock_path) == 0);
	assert(unlink(protected_path) == 0);
	assert(rmdir(root) == 0);
}

static void
test_transaction_journal_rejects_nonregular_state_with_einval(void)
{
	char root[] = "/tmp/samba-config-state-type.XXXXXX";
	char directory[256], state_path[256];
	int passdb = 0, config = 0, passwd = 0, group = 0;
	int tracks_accounts = 0, committed = 0;

	assert(mkdtemp(root) != NULL);
	make_path(directory, sizeof(directory), root, "transaction");
	make_path(state_path, sizeof(state_path), directory, "state");
	assert(mkdir(directory, 0700) == 0);
	assert(mkdir(state_path, 0700) == 0);

	/* Both journal readers must reject non-regular state with stable errno. */
	errno = EINTR;
	assert(samba_config_transaction_read_state(
		directory, &passdb, &config, &committed) == -1);
	assert(errno == EINVAL);

	errno = EINTR;
	assert(samba_config_transaction_read_state_with_accounts(
		directory, &passdb, &config, &passwd, &group,
		&tracks_accounts, &committed) == -1);
	assert(errno == EINVAL);

	assert(rmdir(state_path) == 0);
	assert(rmdir(directory) == 0);
	assert(rmdir(root) == 0);
}

static void
test_transaction_lock_acquire_eintr_is_bounded(void)
{
	char root[] = "/tmp/samba-config-lock-eintr.XXXXXX";
	char lock_path[256];
	int fd;
	unsigned int budget = RC_IO_MAX_EINTR_RETRIES;

	assert(mkdtemp(root) != NULL);
	make_path(lock_path, sizeof(lock_path), root, "lock");
	transaction_lock_eintr_remaining = budget;
	transaction_lock_call_count = 0;
	fd = samba_config_transaction_lock_acquire(lock_path);
	assert(fd >= 0);
	assert(transaction_lock_call_count == budget + 1U);
	assert(samba_config_transaction_lock_release(fd) == 0);

	transaction_lock_eintr_remaining = budget + 1U;
	transaction_lock_call_count = 0;
	errno = 0;
	assert(samba_config_transaction_lock_acquire(lock_path) == -1);
	assert(errno == EINTR);
	assert(transaction_lock_call_count == budget + 1U);
	assert(unlink(lock_path) == 0);
	assert(rmdir(root) == 0);
}

static void
test_private_file_sync_helpers(void)
{
	char root[] = "/tmp/samba-config-file-sync.XXXXXX";
	char passdb[256], directory[256], public_file[256], link_path[256];
	char missing_path[256];

	assert(mkdtemp(root) != NULL);
	make_path(passdb, sizeof(passdb), root, "smbpasswd");
	make_path(directory, sizeof(directory), root, "directory");
	make_path(public_file, sizeof(public_file), root, "public-file");
	make_path(link_path, sizeof(link_path), root, "passdb-link");
	make_path(missing_path, sizeof(missing_path), root, "missing");
	assert(mkdir(directory, 0700) == 0);

	write_text(passdb, "private credential hashes\n", 0600);
	assert(samba_config_transaction_sync_file(passdb) == 0);

	/* Only a private regular file may be synchronized as passdb state. */
	errno = 0;
	assert(samba_config_transaction_sync_file(directory) == -1);
	assert(errno == EISDIR || errno == EACCES);
	write_text(public_file, "not private\n", 0644);
	errno = 0;
	assert(samba_config_transaction_sync_file(public_file) == -1);
	assert(errno == EACCES);
	/* Special permission bits are not part of the private 0600 contract. */
	assert(chmod(public_file, 04600) == 0);
	errno = 0;
	assert(samba_config_transaction_sync_file(public_file) == -1);
	assert(errno == EACCES);
	assert(symlink(passdb, link_path) == 0);
	errno = 0;
	assert(samba_config_transaction_sync_file(link_path) == -1);
	assert(errno == ELOOP || errno == ENOTSUP);
	errno = 0;
	assert(samba_config_transaction_sync_file(missing_path) == -1);
	assert(errno == ENOENT);

	assert(unlink(link_path) == 0);
	assert(unlink(public_file) == 0);
	assert(unlink(passdb) == 0);
	assert(rmdir(directory) == 0);
	assert(rmdir(root) == 0);
}


static void
test_directory_sync_helpers(void)
{
	char root[] = "/tmp/samba-config-sync.XXXXXX";
	char directory[256], regular_file[256], directory_link[256];
	char linked_child[256], missing_child[256];
	FILE *fp;

	assert(mkdtemp(root) != NULL);
	make_path(directory, sizeof(directory), root, "private");
	make_path(regular_file, sizeof(regular_file), root, "state-file");
	make_path(directory_link, sizeof(directory_link), root, "directory-link");
	assert(mkdir(directory, 0700) == 0);
	assert(samba_config_transaction_sync_directory(root) == 0);
	assert(samba_config_transaction_sync_directory(directory) == 0);
	assert(samba_config_transaction_sync_parent(directory) == 0);

	fp = fopen(regular_file, "w");
	assert(fp != NULL);
	assert(fputs("durable parent\n", fp) >= 0);
	assert(fclose(fp) == 0);
	assert(samba_config_transaction_sync_parent(regular_file) == 0);
	errno = 0;
	assert(samba_config_transaction_sync_directory(regular_file) == -1);
	assert(errno == ENOTDIR || errno == EINVAL);

	assert(symlink(directory, directory_link) == 0);
	errno = 0;
	assert(samba_config_transaction_sync_directory(directory_link) == -1);
	make_path(linked_child, sizeof(linked_child), directory_link, "state");
	make_path(missing_child, sizeof(missing_child), root, "missing/state");
	errno = 0;
	assert(samba_config_transaction_sync_parent(linked_child) == -1);
	assert(errno == ELOOP || errno == ENOTDIR);
	assert(samba_config_transaction_sync_parent(missing_child) == -1);
	assert(errno == ENOENT);

	assert(unlink(directory_link) == 0);
	assert(unlink(regular_file) == 0);
	assert(rmdir(directory) == 0);
	assert(rmdir(root) == 0);
}

static void
test_parent_directory_permissions(void)
{
	char root[] = "/tmp/samba-config-parent.XXXXXX";
	char directory[256], regular_file[256], link_path[256];
	struct stat st;
	mode_t old_umask;

	assert(mkdtemp(root) != NULL);
	make_path(directory, sizeof(directory), root, "samba");
	make_path(regular_file, sizeof(regular_file), root, "not-a-directory");
	make_path(link_path, sizeof(link_path), root, "directory-link");

	/* PID 1 uses a permissive umask; private state parents must still be 0700. */
	old_umask = umask(0000);
	assert(samba_config_transaction_prepare_parent_directory(directory) == 0);
	umask(old_umask);
	assert(lstat(directory, &st) == 0);
	assert(S_ISDIR(st.st_mode));
	assert(st.st_uid == geteuid());
	assert((st.st_mode & 07777) == 0700);

	/* Repair an existing legacy 0777 directory without broadening access. */
	assert(chmod(directory, 0777) == 0);
	assert(samba_config_transaction_prepare_parent_directory(directory) == 0);
	assert(lstat(directory, &st) == 0);
	assert((st.st_mode & 07777) == 0700);

	/* Remove even execute-only access to private passdb/recovery state. */
	assert(chmod(directory, 0711) == 0);
	assert(samba_config_transaction_prepare_parent_directory(directory) == 0);
	assert(lstat(directory, &st) == 0);
	assert((st.st_mode & 07777) == 0700);

	write_text(regular_file, "not a directory\n", 0600);
	assert(samba_config_transaction_prepare_parent_directory(regular_file) == -1);
	assert(symlink(directory, link_path) == 0);
	assert(samba_config_transaction_prepare_parent_directory(link_path) == -1);

	assert(unlink(link_path) == 0);
	assert(unlink(regular_file) == 0);
	assert(rmdir(directory) == 0);
	assert(rmdir(root) == 0);
}


static void
test_account_files_share_the_passdb_config_transaction(void)
{
	char root[] = "/tmp/samba-config-accounts.XXXXXX";
	char transaction[256], passdb[256], config[256];
	char passwd[256], group[256], passdb_next[256], config_next[256];
	char passwd_next[256], group_next[256];

	assert(mkdtemp(root) != NULL);
	make_path(transaction, sizeof(transaction), root, ".transaction");
	make_path(passdb, sizeof(passdb), root, "smbpasswd");
	make_path(config, sizeof(config), root, "smb.conf");
	make_path(passwd, sizeof(passwd), root, "passwd");
	make_path(group, sizeof(group), root, "group");
	make_path(passdb_next, sizeof(passdb_next), root, "smbpasswd.next");
	make_path(config_next, sizeof(config_next), root, "smb.conf.next");
	make_path(passwd_next, sizeof(passwd_next), root, "passwd.next");
	make_path(group_next, sizeof(group_next), root, "group.next");

	write_text(passdb, "old passdb\n", 0600);
	write_text(config, "old config\n", 0644);
	write_text(passwd, "old passwd\n", 0644);
	write_text(group, "old group\n", 0644);

	/* A failure after all four replacements rolls every store back. */
	assert(samba_config_transaction_begin_with_accounts(
		transaction, passdb, config, passwd, group) == 0);
	replace_text(passdb, passdb_next, "new passdb\n", 0600);
	replace_text(config, config_next, "new config\n", 0644);
	replace_text(passwd, passwd_next, "new passwd\n", 0644);
	replace_text(group, group_next, "new group\n", 0644);
	assert(samba_config_transaction_abort_with_accounts(
		transaction, passdb, config, passwd, group) == 0);
	assert_text(passdb, "old passdb\n");
	assert_text(config, "old config\n");
	assert_text(passwd, "old passwd\n");
	assert_text(group, "old group\n");
	assert(access(transaction, F_OK) != 0);

	/* COMMITTED makes all four newly published files authoritative. */
	assert(samba_config_transaction_begin_with_accounts(
		transaction, passdb, config, passwd, group) == 0);
	replace_text(passdb, passdb_next, "committed passdb\n", 0600);
	replace_text(config, config_next, "committed config\n", 0644);
	replace_text(passwd, passwd_next, "committed passwd\n", 0644);
	replace_text(group, group_next, "committed group\n", 0644);
	assert(samba_config_transaction_commit_with_accounts(
		transaction, passdb, config, passwd, group) == 0);
	assert_text(passdb, "committed passdb\n");
	assert_text(config, "committed config\n");
	assert_text(passwd, "committed passwd\n");
	assert_text(group, "committed group\n");
	assert(samba_config_transaction_recover_with_accounts(
		transaction, passdb, config, passwd, group) == 0);

	/* A visible COMMITTED marker survives a crash before snapshot cleanup. */
	assert(samba_config_transaction_begin_with_accounts(
		transaction, passdb, config, passwd, group) == 0);
	replace_text(passdb, passdb_next, "marker passdb\n", 0600);
	replace_text(config, config_next, "marker config\n", 0644);
	replace_text(passwd, passwd_next, "marker passwd\n", 0644);
	replace_text(group, group_next, "marker group\n", 0644);
	assert(samba_config_transaction_write_state_with_accounts(
		transaction, 1, 1, 1, 1, "COMMITTED") == 0);
	assert(samba_config_transaction_recover_with_accounts(
		transaction, passdb, config, passwd, group) == 0);
	assert_text(passdb, "marker passdb\n");
	assert_text(config, "marker config\n");
	assert_text(passwd, "marker passwd\n");
	assert_text(group, "marker group\n");

	/* Missing original Unix files are removed on an interrupted first boot. */
	assert(unlink(group) == 0);
	assert(samba_config_transaction_begin_with_accounts(
		transaction, passdb, config, passwd, group) == 0);
	replace_text(passdb, passdb_next, "uncommitted passdb\n", 0600);
	replace_text(config, config_next, "uncommitted config\n", 0644);
	replace_text(passwd, passwd_next, "uncommitted passwd\n", 0644);
	write_text(group, "new first-boot group\n", 0644);
	assert(samba_config_transaction_recover_with_accounts(
		transaction, passdb, config, passwd, group) == 0);
	assert_text(passdb, "marker passdb\n");
	assert_text(config, "marker config\n");
	assert_text(passwd, "marker passwd\n");
	assert(access(group, F_OK) != 0);

	/* The new entry point must still recover an interrupted legacy V1 pair. */
	assert(samba_config_transaction_begin(
		transaction, passdb, config) == 0);
	replace_text(passdb, passdb_next, "legacy uncommitted passdb\n", 0600);
	replace_text(config, config_next, "legacy uncommitted config\n", 0644);
	assert(samba_config_transaction_recover_with_accounts(
		transaction, passdb, config, passwd, group) == 0);
	assert_text(passdb, "marker passdb\n");
	assert_text(config, "marker config\n");

	assert(unlink(passdb) == 0);
	assert(unlink(config) == 0);
	assert(unlink(passwd) == 0);
	assert(rmdir(root) == 0);
}

static void
test_wins_only_config_recovery_restores_the_published_candidate(void)
{
	char root[] = "/tmp/samba-wins-config-transaction.XXXXXX";
	char transaction[256], passdb[256], config[256], config_next[256];

	assert(mkdtemp(root) != NULL);
	make_path(transaction, sizeof(transaction), root, ".transaction");
	make_path(passdb, sizeof(passdb), root, "smbpasswd");
	make_path(config, sizeof(config), root, "smb.conf");
	make_path(config_next, sizeof(config_next), root, "smb.conf.next");
	write_text(passdb, "unchanged passdb\n", 0600);
	write_text(config, "last good WINS config\n", 0644);

	/*
	 * start_wins() publishes only smb.conf, but the paired journal must still
	 * restore that file after a crash between rename and COMMITTED.
	 */
	assert(samba_config_transaction_begin(transaction, passdb, config) == 0);
	replace_text(config, config_next, "new WINS-only config\n", 0644);
	assert_text(config, "new WINS-only config\n");
	assert(samba_config_transaction_recover(transaction, passdb, config) == 0);
	assert_text(passdb, "unchanged passdb\n");
	assert_text(config, "last good WINS config\n");
	assert(access(transaction, F_OK) != 0 && errno == ENOENT);

	assert(unlink(passdb) == 0);
	assert(unlink(config) == 0);
	assert(rmdir(root) == 0);
}


static void
test_config_only_commit_sync_failure_rolls_back_published_config(void)
{
	char root[] = "/tmp/samba-config-only-rollback.XXXXXX";
	char transaction[256], passdb[256], config[256], config_next[256];

	assert(mkdtemp(root) != NULL);
	make_path(transaction, sizeof(transaction), root, ".transaction");
	make_path(passdb, sizeof(passdb), root, "smbpasswd");
	make_path(config, sizeof(config), root, "smb.conf");
	make_path(config_next, sizeof(config_next), root, "smb.conf.next");
	write_text(passdb, "unchanged passdb\n", 0600);
	write_text(config, "last good configuration\n", 0644);

	/* A config-only caller still journals the unchanged passdb/config pair. */
	assert(samba_config_transaction_begin(transaction, passdb, config) == 0);
	replace_text(config, config_next, "new configuration\n", 0644);
	assert_text(config, "new configuration\n");

	/*
	 * COMMIT syncs the passdb parent first, then the config parent. Fail the
	 * second fsync, after the candidate rename but before COMMITTED is durable.
	 */
	transaction_fsync_call_count = 0;
	transaction_fsync_fail_call = 2;
	errno = 0;
	assert(samba_config_transaction_commit(transaction, passdb, config) == -1);
	assert(errno == EIO);
	transaction_fsync_fail_call = -1;

	assert(samba_config_transaction_abort(transaction, passdb, config) == 0);
	assert_text(passdb, "unchanged passdb\n");
	assert_text(config, "last good configuration\n");
	assert(access(transaction, F_OK) != 0 && errno == ENOENT);

	assert(unlink(passdb) == 0);
	assert(unlink(config) == 0);
	assert(rmdir(root) == 0);
}


static void
test_cleanup_status_preserves_first_error(void)
{
	int result_errno = -1;

	/* A lock-close error must not replace the operation's primary errno. */
	assert(samba_config_transaction_merge_cleanup_status(
		-1, EACCES, -1, EIO, &result_errno) == -1);
	assert(result_errno == EACCES);

	/* Missing errno from the original operation is normalized to EIO. */
	assert(samba_config_transaction_merge_cleanup_status(
		-1, 0, -1, EBADF, &result_errno) == -1);
	assert(result_errno == EIO);

	/* A cleanup failure is reported when the operation itself succeeded. */
	assert(samba_config_transaction_merge_cleanup_status(
		0, 0, -1, EBADF, &result_errno) == -1);
	assert(result_errno == EBADF);

	assert(samba_config_transaction_merge_cleanup_status(
		0, 0, 0, 0, &result_errno) == 0);
	assert(result_errno == 0);

	errno = 0;
	assert(samba_config_transaction_merge_cleanup_status(
		0, 0, -1, 0, NULL) == -1);
	assert(errno == EINVAL);
}

int
main(void)
{
	/* A sticky /tmp entry prevents unprivileged replacement of this lock. */
	assert(strcmp(SAMBA_CONFIG_TRANSACTION_LOCK_FILE, "/tmp/samba-config.lock") == 0);
	test_cleanup_status_preserves_first_error();
	test_config_file_unlink_retries_and_preserves_failed_path();
	test_transaction_restore_retries_unlink_eintr();
	test_transaction_sync_retries_eintr();
	test_transaction_journal_write_eintr_is_bounded();
	test_transaction_journal_read_eintr_is_bounded();
	test_transaction_lock_acquire_eintr_is_bounded();
	test_transaction_lock_rejects_nonregular_path_with_einval();
	test_transaction_lock_rejects_hard_link_without_chmod();
	test_transaction_journal_rejects_nonregular_state_with_einval();
	test_private_file_sync_helpers();
	test_directory_sync_helpers();
	test_parent_directory_permissions();
	test_account_files_share_the_passdb_config_transaction();
	test_wins_only_config_recovery_restores_the_published_candidate();
	test_config_only_commit_sync_failure_rolls_back_published_config();

	char root[] = "/tmp/samba-config-transaction.XXXXXX";
	char lock_path[256], transaction_dir[256], passdb[256], config[256];
	char passdb_next[256], config_next[256], passdb_link[256];
	char state_path[256], passdb_snapshot[256], config_snapshot[256];
	char passdb_restore[256], config_restore[256];
	int lock_fd;

	assert(mkdtemp(root) != NULL);
	make_path(lock_path, sizeof(lock_path), root, "lock");
	make_path(transaction_dir, sizeof(transaction_dir), root, ".transaction");
	make_path(passdb, sizeof(passdb), root, "smbpasswd");
	make_path(config, sizeof(config), root, "smb.conf");
	make_path(passdb_next, sizeof(passdb_next), root, "smbpasswd.next");
	make_path(config_next, sizeof(config_next), root, "smb.conf.next");
	make_path(passdb_link, sizeof(passdb_link), root, "passdb-link");
	make_path(state_path, sizeof(state_path), transaction_dir, "state");
	make_path(passdb_snapshot, sizeof(passdb_snapshot), transaction_dir, "passdb.old");
	make_path(config_snapshot, sizeof(config_snapshot), transaction_dir, "config.old");
	make_path(passdb_restore, sizeof(passdb_restore), transaction_dir, "passdb.restore");
	make_path(config_restore, sizeof(config_restore), transaction_dir, "config.restore");

	lock_fd = samba_config_transaction_lock_acquire(lock_path);
	assert(lock_fd >= 0);
	assert(samba_config_transaction_lock_release(lock_fd) == 0);

	/* Abrupt exit after passdb replacement: recover both original files. */
	write_text(passdb, "old passdb\n", 0600);
	write_text(config, "old config\n", 0644);
	assert(samba_config_transaction_begin(transaction_dir, passdb, config) == 0);
	replace_text(passdb, passdb_next, "new passdb\n", 0600);
	assert(samba_config_transaction_recover(transaction_dir, passdb, config) == 0);
	assert_text(passdb, "old passdb\n");
	assert_text(config, "old config\n");
	assert(access(transaction_dir, F_OK) != 0);

	/* Abrupt exit after both renames but before COMMITTED: roll back the pair. */
	assert(samba_config_transaction_begin(transaction_dir, passdb, config) == 0);
	replace_text(passdb, passdb_next, "new passdb\n", 0600);
	replace_text(config, config_next, "new config\n", 0644);
	assert(samba_config_transaction_recover(transaction_dir, passdb, config) == 0);
	assert_text(passdb, "old passdb\n");
	assert_text(config, "old config\n");

	/* A committed pair is retained; recovery only removes snapshots. */
	assert(samba_config_transaction_begin(transaction_dir, passdb, config) == 0);
	replace_text(passdb, passdb_next, "committed passdb\n", 0600);
	replace_text(config, config_next, "committed config\n", 0644);
	assert(samba_config_transaction_commit(transaction_dir, passdb, config) == 0);
	assert_text(passdb, "committed passdb\n");
	assert_text(config, "committed config\n");
	assert(samba_config_transaction_recover(transaction_dir, passdb, config) == 0);
	assert_text(passdb, "committed passdb\n");
	assert_text(config, "committed config\n");

	/* First passdb creation: recovery removes the new file and restores config. */
	assert(unlink(passdb) == 0);
	assert(samba_config_transaction_begin(transaction_dir, passdb, config) == 0);
	write_text(passdb, "new first-run passdb\n", 0600);
	replace_text(config, config_next, "uncommitted config\n", 0644);
	assert(samba_config_transaction_recover(transaction_dir, passdb, config) == 0);
	assert(access(passdb, F_OK) != 0);
	assert_text(config, "committed config\n");

	/*
	 * Simulate termination during cleanup after both original files have been
	 * restored and PREPARED is removed, but before any snapshot is deleted.
	 */
	write_text(passdb, "cleanup old passdb\n", 0600);
	write_text(config, "cleanup old config\n", 0644);
	assert(samba_config_transaction_begin(transaction_dir, passdb, config) == 0);
	replace_text(passdb, passdb_next, "cleanup new passdb\n", 0600);
	replace_text(config, config_next, "cleanup new config\n", 0644);
	assert(samba_config_transaction_restore_file(
		passdb, passdb_snapshot, passdb_restore, 1) == 0);
	assert(samba_config_transaction_restore_file(
		config, config_snapshot, config_restore, 1) == 0);
	assert(unlink(state_path) == 0);
	assert(samba_config_transaction_recover(transaction_dir, passdb, config) == 0);
	assert_text(passdb, "cleanup old passdb\n");
	assert_text(config, "cleanup old config\n");
	assert(access(transaction_dir, F_OK) != 0);

	/* A partial rollback can be retried because the snapshots are retained. */
	write_text(passdb, "retry old passdb\n", 0600);
	write_text(config, "retry old config\n", 0644);
	assert(samba_config_transaction_begin(transaction_dir, passdb, config) == 0);
	replace_text(passdb, passdb_next, "retry new passdb\n", 0600);
	replace_text(config, config_next, "retry new config\n", 0644);
	assert(unlink(config) == 0);
	assert(mkdir(config, 0700) == 0);
	assert(samba_config_transaction_recover(transaction_dir, passdb, config) == -1);
	assert_text(passdb, "retry old passdb\n");
	assert(rmdir(config) == 0);
	assert(samba_config_transaction_recover(transaction_dir, passdb, config) == 0);
	assert_text(passdb, "retry old passdb\n");
	assert_text(config, "retry old config\n");

	/* Refuse a symlink target rather than snapshotting its referent. */
	assert(symlink(passdb, passdb_link) == 0);
	assert(samba_config_transaction_begin(transaction_dir, passdb_link, config) == -1);
	assert(access(transaction_dir, F_OK) != 0);

	assert(unlink(passdb_link) == 0);
	assert(unlink(passdb) == 0);
	assert(unlink(config) == 0);
	assert(unlink(lock_path) == 0);
	assert(rmdir(root) == 0);

	puts("Samba four-file account/passdb/config crash-recovery transaction: PASS");
	return 0;
}
