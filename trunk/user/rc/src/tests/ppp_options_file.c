#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/stat.h>
#include <unistd.h>
static int ppp_options_test_unlink(const char *path);
static unsigned int ppp_options_test_unlink_eintr_failures;
static unsigned int ppp_options_test_unlink_eacces_failures;
static unsigned int ppp_options_test_unlink_calls;
#define PPP_OPTIONS_FILE_UNLINK ppp_options_test_unlink
#include "ppp_options_file.h"

static int
ppp_options_test_unlink(const char *path)
{
	++ppp_options_test_unlink_calls;
	if (ppp_options_test_unlink_eintr_failures != 0U) {
		--ppp_options_test_unlink_eintr_failures;
		errno = EINTR;
		return -1;
	}
	if (ppp_options_test_unlink_eacces_failures != 0U) {
		--ppp_options_test_unlink_eacces_failures;
		errno = EACCES;
		return -1;
	}
	return unlink(path);
}

static void
read_exact(const char *path, const char *expected)
{
	char buf[128];
	FILE *fp = fopen(path, "r");
	assert(fp != NULL);
	assert(fgets(buf, sizeof(buf), fp) != NULL);
	assert(strcmp(buf, expected) == 0);
	assert(fclose(fp) == 0);
}

int
main(void)
{
	char directory[] = "/tmp/ppp-options-test.XXXXXX";
	char unsafe_directory[256], options[256], victim[256];
	char non_directory[256], directory_symlink[256];
	char symlink_path[256], hardlink_path[256], fifo_path[256], fail_path[256];
	char abort_close_path[256];
	char peers_directory[256], peer_path[256];
	char callback_path[256], wrong_callback_path[256], regular_callback_path[256];
	char link_value[64];
	ssize_t link_length;
	FILE *fp;
	struct stat st;
	mode_t original_umask;
	int saved_errno, close_errno;

	assert(mkdtemp(directory) != NULL);
	assert(ppp_options_directory_ready(directory) == 0);
	assert(snprintf(callback_path, sizeof(callback_path), "%s/ip-up.vpns", directory) > 0);
	assert(snprintf(wrong_callback_path, sizeof(wrong_callback_path), "%s/ip-down.vpns", directory) > 0);
	assert(snprintf(regular_callback_path, sizeof(regular_callback_path), "%s/regular-callback", directory) > 0);
	assert(ppp_options_symlink_ready(callback_path, "/sbin/rc") == 0);
	link_length = readlink(callback_path, link_value, sizeof(link_value));
	assert(link_length == (ssize_t)strlen("/sbin/rc"));
	assert(memcmp(link_value, "/sbin/rc", (size_t)link_length) == 0);
	assert(ppp_options_symlink_ready(callback_path, "/sbin/rc") == 0);
	assert(symlink("/bin/sh", wrong_callback_path) == 0);
	errno = 0;
	assert(ppp_options_symlink_ready(wrong_callback_path, "/sbin/rc") == -1);
	assert(errno == EPERM);
	fp = fopen(regular_callback_path, "w");
	assert(fp != NULL);
	assert(fclose(fp) == 0);
	errno = 0;
	assert(ppp_options_symlink_ready(regular_callback_path, "/sbin/rc") == -1);
	assert(errno == EPERM);

	/* Reproduce PID 1's umask(0000) and the former 0777/0666 RAS writer. */
	assert(snprintf(peers_directory, sizeof(peers_directory), "%s/peers", directory) > 0);
	assert(snprintf(peer_path, sizeof(peer_path), "%s/modem.wan0", peers_directory) > 0);
	original_umask = umask(0000);
	assert(mkdir(peers_directory, 0777) == 0);
	assert(lstat(peers_directory, &st) == 0 && (st.st_mode & 0777) == 0777);
	fp = fopen(peer_path, "w+");
	assert(fp != NULL);
	assert(fputs("password 'old-secret'\n", fp) >= 0);
	assert(fclose(fp) == 0);
	assert(stat(peer_path, &st) == 0 && (st.st_mode & 0777) == 0666);
	assert(ppp_options_directory_ready(peers_directory) == 0);
	assert(lstat(peers_directory, &st) == 0);
	assert((st.st_mode & (S_IWGRP | S_IWOTH)) == 0);
	fp = ppp_options_file_open(peer_path);
	assert(fp != NULL);
	assert(stat(peer_path, &st) == 0 && (st.st_mode & 0777) == 0600);
	assert(fputs("password 'new-secret'\n", fp) >= 0);
	assert(ppp_options_file_finish(fp, peer_path) == 0);
	assert(stat(peer_path, &st) == 0 && (st.st_mode & 0777) == 0600);
	assert(unlink(peer_path) == 0);
	assert(rmdir(peers_directory) == 0);
	assert(umask(original_umask) == 0000);

	assert(snprintf(unsafe_directory, sizeof(unsafe_directory), "%s/unsafe", directory) > 0);
	assert(mkdir(unsafe_directory, 0700) == 0);
	assert(chmod(unsafe_directory, 0777) == 0);
	assert(ppp_options_directory_ready(unsafe_directory) == 0);
	assert(stat(unsafe_directory, &st) == 0);
	assert((st.st_mode & (S_IWGRP | S_IWOTH)) == 0);
	assert(rmdir(unsafe_directory) == 0);

	assert(snprintf(non_directory, sizeof(non_directory), "%s/not-a-directory", directory) > 0);
	assert(snprintf(directory_symlink, sizeof(directory_symlink), "%s/directory-link", directory) > 0);
	fp = fopen(non_directory, "w");
	assert(fp != NULL);
	assert(fputs("preserve-this-file\n", fp) >= 0);
	assert(fclose(fp) == 0);
	errno = 0;
	assert(ppp_options_directory_ready(non_directory) == -1);
	assert(errno == EPERM);
	read_exact(non_directory, "preserve-this-file\n");
	assert(unlink(non_directory) == 0);

	assert(symlink(directory, directory_symlink) == 0);
	errno = 0;
	assert(ppp_options_directory_ready(directory_symlink) == -1);
	assert(errno == EPERM);
	assert(lstat(directory, &st) == 0 && S_ISDIR(st.st_mode));
	assert(unlink(directory_symlink) == 0);
	puts("PPP options directory readiness rejects symlink and non-directory paths: PASS");

	assert(snprintf(options, sizeof(options), "%s/options.wan0", directory) > 0);
	assert(snprintf(victim, sizeof(victim), "%s/victim", directory) > 0);
	assert(snprintf(symlink_path, sizeof(symlink_path), "%s/options.symlink", directory) > 0);
	assert(snprintf(hardlink_path, sizeof(hardlink_path), "%s/options.hardlink", directory) > 0);
	assert(snprintf(fifo_path, sizeof(fifo_path), "%s/options.fifo", directory) > 0);
	assert(snprintf(fail_path, sizeof(fail_path), "%s/options.fail", directory) > 0);

	/* A leftover readable credentials file is tightened before truncation. */
	fp = fopen(options, "w");
	assert(fp != NULL);
	assert(fputs("old-password\n", fp) >= 0);
	assert(fclose(fp) == 0);
	assert(chmod(options, 0644) == 0);
	fp = ppp_options_file_open(options);
	assert(fp != NULL);
	assert(stat(options, &st) == 0 && (st.st_mode & 0777) == 0600);
	assert(fputs("password 'new-secret'\n", fp) >= 0);
	assert(ppp_options_file_finish(fp, options) == 0);
	assert(stat(options, &st) == 0 && (st.st_mode & 0777) == 0600);
	read_exact(options, "password 'new-secret'\n");

	fp = fopen(victim, "w");
	assert(fp != NULL);
	assert(fputs("preserve-me\n", fp) >= 0);
	assert(fclose(fp) == 0);
	assert(chmod(victim, 0644) == 0);

	/* Refuse a symlink and leave the victim untouched. */
	assert(symlink(victim, symlink_path) == 0);
	assert(ppp_options_file_open(symlink_path) == NULL);
	read_exact(victim, "preserve-me\n");

	/* Refuse hardlinks before truncating, protecting their target. */
	assert(link(victim, hardlink_path) == 0);
	assert(ppp_options_file_open(hardlink_path) == NULL);
	read_exact(victim, "preserve-me\n");

	/* Reject a FIFO before open so no writer can block on a reader. */
	assert(mkfifo(fifo_path, 0600) == 0);
	assert(ppp_options_file_open(fifo_path) == NULL);
	assert(lstat(fifo_path, &st) == 0 && S_ISFIFO(st.st_mode));

	/* Failed flush/close retains the path when the first unlink is denied. */
	fp = ppp_options_file_open(fail_path);
	assert(fp != NULL);
	assert(fputs("partial-secret\n", fp) >= 0);
	assert(close(fileno(fp)) == 0);
	ppp_options_test_unlink_eacces_failures = 1U;
	errno = 0;
	assert(ppp_options_file_finish(fp, fail_path) == -1);
	saved_errno = errno;
	assert(saved_errno != 0);
	assert(access(fail_path, F_OK) == 0);

	/* A failed abort-close is reported separately without replacing the parser error. */
	assert(snprintf(abort_close_path, sizeof(abort_close_path),
			"%s/options.abort-close", directory) > 0);
	fp = ppp_options_file_open(abort_close_path);
	assert(fp != NULL);
	assert(fputs("invalid-option-fragment\n", fp) >= 0);
	assert(close(fileno(fp)) == 0);
	saved_errno = EINVAL;
	close_errno = 0;
	errno = EBUSY;
	assert(ppp_options_file_abort_close(&fp, saved_errno, &close_errno) != 0);
	assert(fp == NULL);
	assert(close_errno == EBADF);
	assert(errno == saved_errno);
	assert(access(abort_close_path, F_OK) == 0);
	assert(ppp_options_file_remove(abort_close_path) == 0);

	/* A successful abort-close still restores the caller's primary errno. */
	fp = ppp_options_file_open(abort_close_path);
	assert(fp != NULL);
	close_errno = -1;
	errno = EBUSY;
	assert(ppp_options_file_abort_close(&fp, EACCES, &close_errno) == 0);
	assert(fp == NULL);
	assert(close_errno == 0);
	assert(errno == EACCES);
	assert(ppp_options_file_remove(abort_close_path) == 0);

	/* A bounded EINTR storm also leaves the caller-owned pathname intact. */
	ppp_options_test_unlink_calls = 0;
	ppp_options_test_unlink_eintr_failures =
		PPP_OPTIONS_FILE_MAX_UNLINK_EINTR_RETRIES + 2U;
	errno = 0;
	assert(ppp_options_file_remove(fail_path) == -1);
	assert(errno == EINTR);
	assert(ppp_options_test_unlink_calls ==
	       PPP_OPTIONS_FILE_MAX_UNLINK_EINTR_RETRIES + 1U);
	assert(access(fail_path, F_OK) == 0);

	/* The caller's retry removes the file; removal is idempotent after ENOENT. */
	ppp_options_test_unlink_eintr_failures = 0U;
	assert(ppp_options_file_remove(fail_path) == 0);
	assert(access(fail_path, F_OK) != 0 && errno == ENOENT);
	assert(ppp_options_file_remove(fail_path) == 0);

	assert(unlink(callback_path) == 0);
	assert(unlink(wrong_callback_path) == 0);
	assert(unlink(regular_callback_path) == 0);
	assert(unlink(fifo_path) == 0);
	assert(unlink(hardlink_path) == 0);
	assert(unlink(symlink_path) == 0);
	assert(unlink(victim) == 0);
	assert(unlink(options) == 0);
	assert(rmdir(directory) == 0);
	return 0;
}
