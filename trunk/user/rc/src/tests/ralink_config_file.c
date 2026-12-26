#include <dirent.h>
#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

/* Inject deterministic write, cleanup and publication failures. */
static int ralink_test_short_write;
static int ralink_test_fail_rename;
static int ralink_test_fail_fchmod;
static int ralink_test_fail_fdopen;
static int ralink_test_fail_close;
static int ralink_test_fail_fclose;
static char ralink_test_last_unlink_path[PATH_MAX];

static size_t
ralink_test_write(const void *data, size_t length, FILE *stream)
{
    if (ralink_test_short_write && length > 0)
        return fwrite(data, 1, length - 1U, stream);
    return fwrite(data, 1, length, stream);
}

static int
ralink_test_rename(const char *source, const char *destination)
{
    if (ralink_test_fail_rename) {
        errno = EIO;
        return -1;
    }
    return rename(source, destination);
}

static int
ralink_test_fchmod(int fd, mode_t mode)
{
    if (ralink_test_fail_fchmod) {
        errno = EACCES;
        return -1;
    }
    return fchmod(fd, mode);
}

static FILE *
ralink_test_fdopen(int fd, const char *mode)
{
    if (ralink_test_fail_fdopen) {
        errno = EMFILE;
        return NULL;
    }
    return fdopen(fd, mode);
}

static int
ralink_test_close(int fd)
{
    int status = close(fd);

    if (ralink_test_fail_close) {
        errno = EIO;
        return -1;
    }
    return status;
}

static int
ralink_test_fclose(FILE *stream)
{
    int status = fclose(stream);

    if (ralink_test_fail_fclose) {
        errno = EIO;
        return -1;
    }
    return status;
}

static int
ralink_test_unlink(const char *path)
{
    snprintf(ralink_test_last_unlink_path,
             sizeof(ralink_test_last_unlink_path), "%s", path);
    return unlink(path);
}

#define RALINK_CONFIG_FILE_WRITE(data, length, stream) \
    ralink_test_write((data), (length), (stream))
#define RALINK_CONFIG_FILE_FCHMOD(fd, mode) \
    ralink_test_fchmod((fd), (mode))
#define RALINK_CONFIG_FILE_FDOPEN(fd, mode) \
    ralink_test_fdopen((fd), (mode))
#define RALINK_CONFIG_FILE_CLOSE(fd) ralink_test_close(fd)
#define RALINK_CONFIG_FILE_FCLOSE(stream) ralink_test_fclose(stream)
#define RALINK_CONFIG_FILE_UNLINK(path) ralink_test_unlink(path)
#define rename(source, destination) \
    ralink_test_rename((source), (destination))

/* Inject one interrupted fsync without relying on GNU ld --wrap. */
static int ralink_test_fsync_interrupt_call = -1;
static int ralink_test_fsync_fail_call = -1;
static int ralink_test_fsync_call_count;
static int ralink_test_fsync_always_interrupt;

static int
ralink_test_fsync(int fd)
{
    ralink_test_fsync_call_count++;
    if (ralink_test_fsync_call_count == ralink_test_fsync_fail_call) {
        errno = EIO;
        return -1;
    }
    if (ralink_test_fsync_always_interrupt ||
        ralink_test_fsync_call_count == ralink_test_fsync_interrupt_call) {
        errno = EINTR;
        return -1;
    }
    return fsync(fd);
}

#define CONFIG_FILE_SYNC_FSYNC(fd) ralink_test_fsync(fd)
#include "../ralink_config_file.h"
#undef rename

#define CHECK(condition) do { \
    if (!(condition)) { \
        fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__, #condition); \
        return 1; \
    } \
} while (0)

static int
read_file_equals(const char *path, const char *expected)
{
    char buffer[128];
    FILE *fp = fopen(path, "r");
    size_t length;

    if (!fp)
        return 0;
    length = fread(buffer, 1, sizeof(buffer) - 1, fp);
    {
        int failed = ferror(fp);
        if (fclose(fp) != 0)
            failed = 1;
        if (failed)
            return 0;
    }
    buffer[length] = '\0';
    return strcmp(buffer, expected) == 0;
}

static int
test_atomic_replace_and_mode(const char *directory)
{
    char path[256];
    char temp_path[300];
    FILE *fp = NULL;
    struct stat info;

    snprintf(path, sizeof(path), "%s/wireless.dat", directory);
    fp = fopen(path, "w");
    CHECK(fp != NULL);
    CHECK(fputs("old-valid-config\n", fp) >= 0);
    CHECK(fclose(fp) == 0);
    CHECK(chmod(path, 0640) == 0);

    CHECK(ralink_config_open_atomic(path, temp_path, sizeof(temp_path), &fp) == 0);
    CHECK(fp != NULL);
    CHECK(strcmp(path, temp_path) != 0);
    CHECK(strncmp(path, temp_path, strlen(path)) == 0);
    CHECK(stat(temp_path, &info) == 0);
    CHECK((info.st_mode & 0777) == 0640);
    CHECK(fputs("new-complete-config\n", fp) >= 0);
    CHECK(ralink_config_publish_atomic(&fp, temp_path, path) == 0);
    CHECK(fp == NULL);
    CHECK(access(temp_path, F_OK) != 0 && errno == ENOENT);
    CHECK(read_file_equals(path, "new-complete-config\n"));
    CHECK(stat(path, &info) == 0 && (info.st_mode & 0777) == 0640);
    return 0;
}

static int
test_new_file_is_owner_only(const char *directory)
{
    char path[256];
    char temp_path[300];
    FILE *fp = NULL;
    struct stat info;

    snprintf(path, sizeof(path), "%s/new-wireless.dat", directory);
    CHECK(ralink_config_open_atomic(path, temp_path, sizeof(temp_path), &fp) == 0);
    CHECK(stat(temp_path, &info) == 0);
    CHECK((info.st_mode & 0777) == 0600);
    ralink_config_discard_atomic(&fp, temp_path);
    CHECK(access(temp_path, F_OK) != 0 && errno == ENOENT);
    return 0;
}

static int
test_open_cleanup_preserves_primary_errno(const char *directory)
{
    char path[256];
    char temp_path[300];
    FILE *fp = NULL;

    snprintf(path, sizeof(path), "%s/open-cleanup.dat", directory);
    ralink_test_fail_close = 1;
    ralink_test_fail_fchmod = 1;
    errno = 0;
    CHECK(ralink_config_open_atomic(path, temp_path,
                                    sizeof(temp_path), &fp) < 0);
    CHECK(errno == EACCES);
    CHECK(fp == NULL);
    CHECK(temp_path[0] == '\0');
    CHECK(ralink_test_last_unlink_path[0] != '\0');
    CHECK(access(ralink_test_last_unlink_path, F_OK) != 0 &&
          errno == ENOENT);
    ralink_test_fail_fchmod = 0;

    ralink_test_last_unlink_path[0] = '\0';
    ralink_test_fail_fdopen = 1;
    errno = 0;
    CHECK(ralink_config_open_atomic(path, temp_path,
                                    sizeof(temp_path), &fp) < 0);
    CHECK(errno == EMFILE);
    CHECK(fp == NULL);
    CHECK(temp_path[0] == '\0');
    CHECK(ralink_test_last_unlink_path[0] != '\0');
    CHECK(access(ralink_test_last_unlink_path, F_OK) != 0 &&
          errno == ENOENT);
    ralink_test_fail_fdopen = 0;
    ralink_test_fail_close = 0;
    return 0;
}

static int
test_discard_preserves_old_file(const char *directory)
{
    char path[256];
    char temp_path[300];
    FILE *fp = NULL;

    snprintf(path, sizeof(path), "%s/wireless.dat", directory);
    CHECK(ralink_config_open_atomic(path, temp_path, sizeof(temp_path), &fp) == 0);
    CHECK(fputs("unpublished-config\n", fp) >= 0);
    ralink_test_fail_fclose = 1;
    errno = EDOM;
    ralink_config_discard_atomic(&fp, temp_path);
    CHECK(errno == EDOM);
    ralink_test_fail_fclose = 0;
    CHECK(fp == NULL);
    CHECK(access(temp_path, F_OK) != 0 && errno == ENOENT);
    CHECK(read_file_equals(path, "new-complete-config\n"));
    return 0;
}

static int
test_rename_failure_cleans_temp(const char *directory)
{
    char path[256];
    char temp_path[300];
    FILE *fp = NULL;

    snprintf(path, sizeof(path), "%s/becomes-directory", directory);
    CHECK(ralink_config_open_atomic(path, temp_path, sizeof(temp_path), &fp) == 0);
    CHECK(fputs("cannot-publish\n", fp) >= 0);
    CHECK(mkdir(path, 0700) == 0);
    CHECK(ralink_config_publish_atomic(&fp, temp_path, path) < 0);
    CHECK(fp == NULL);
    CHECK(access(temp_path, F_OK) != 0 && errno == ENOENT);
    CHECK(access(path, F_OK) == 0);
    CHECK(rmdir(path) == 0);
    return 0;
}

static int
test_path_overflow_has_no_side_effect(const char *directory)
{
    char path[256];
    char temp_path[8];
    FILE *fp = NULL;

    snprintf(path, sizeof(path), "%s/too-long", directory);
    CHECK(ralink_config_open_atomic(path, temp_path, sizeof(temp_path), &fp) < 0);
    CHECK(fp == NULL);
    CHECK(temp_path[0] == '\0');
    CHECK(access(path, F_OK) != 0 && errno == ENOENT);
    return 0;
}

static int
test_delayed_write_error(void)
{
    FILE *fp;

    fp = fopen("/dev/full", "w");
    if (!fp)
        return 0; /* Non-Linux hosts may not provide /dev/full. */
    CHECK(fputs("buffered write must fail on flush\n", fp) >= 0);
    CHECK(ralink_config_finish_stream(fp) < 0);
    return 0;
}


static int
readlink_equals(const char *path, const char *expected)
{
    char value[PATH_MAX];
    ssize_t length = readlink(path, value, sizeof(value) - 1U);

    if (length < 0 || (size_t)length >= sizeof(value) - 1U)
        return 0;
    value[length] = '\0';
    return strcmp(value, expected) == 0;
}

static int
count_sku_staging_directories(const char *directory)
{
    DIR *stream;
    struct dirent *entry;
    int count = 0;

    stream = opendir(directory);
    if (!stream)
        return -1;
    while ((entry = readdir(stream)) != NULL) {
        if (strncmp(entry->d_name, ".ralink-sku-link.", 17U) == 0)
            count++;
    }
    if (closedir(stream) != 0)
        return -1;
    return count;
}

static int
test_symlink_publication_replaces_live_link_atomically(const char *directory)
{
    char old_target[256];
    char new_target[256];
    char link_path[256];
    FILE *fp;

    snprintf(old_target, sizeof(old_target), "%s/sku-old.dat", directory);
    snprintf(new_target, sizeof(new_target), "%s/sku-new.dat", directory);
    snprintf(link_path, sizeof(link_path), "%s/SingleSKU.dat", directory);

    fp = fopen(old_target, "w");
    CHECK(fp != NULL);
    CHECK(fputs("old-sku\n", fp) >= 0);
    CHECK(fclose(fp) == 0);
    fp = fopen(new_target, "w");
    CHECK(fp != NULL);
    CHECK(fputs("new-sku\n", fp) >= 0);
    CHECK(fclose(fp) == 0);
    CHECK(symlink(old_target, link_path) == 0);

    CHECK(ralink_config_publish_symlink_atomic(new_target, link_path) == 0);
    CHECK(readlink_equals(link_path, new_target));
    CHECK(read_file_equals(link_path, "new-sku\n"));
    CHECK(count_sku_staging_directories(directory) == 0);

    CHECK(unlink(link_path) == 0);
    CHECK(unlink(old_target) == 0);
    CHECK(unlink(new_target) == 0);
    return 0;
}

static int
test_symlink_publication_failure_preserves_destination(const char *directory)
{
    char target[256];
    char destination[256];
    struct stat info;
    FILE *fp;

    snprintf(target, sizeof(target), "%s/sku-target.dat", directory);
    snprintf(destination, sizeof(destination), "%s/sku-is-directory", directory);
    fp = fopen(target, "w");
    CHECK(fp != NULL);
    CHECK(fputs("safe-target\n", fp) >= 0);
    CHECK(fclose(fp) == 0);
    CHECK(mkdir(destination, 0700) == 0);

    CHECK(ralink_config_publish_symlink_atomic(target, destination) < 0);
    CHECK(stat(destination, &info) == 0 && S_ISDIR(info.st_mode));
    CHECK(count_sku_staging_directories(directory) == 0);

    CHECK(rmdir(destination) == 0);
    CHECK(unlink(target) == 0);
    return 0;
}

static int
test_optional_unlink_is_idempotent_and_checks_errors(const char *directory)
{
    char missing[256];
    char existing_directory[256];

    snprintf(missing, sizeof(missing), "%s/no-such-sku-link", directory);
    snprintf(existing_directory, sizeof(existing_directory),
             "%s/sku-directory", directory);
    CHECK(ralink_config_unlink_optional(missing) == 0);
    CHECK(mkdir(existing_directory, 0700) == 0);
    CHECK(ralink_config_unlink_optional(existing_directory) < 0);
    CHECK(access(existing_directory, F_OK) == 0);
    CHECK(rmdir(existing_directory) == 0);
    return 0;
}

static int
test_checked_nvram_read_status(void)
{
    CHECK(ralink_config_nvram_read_status(1, 0, "CE") == 0);
    CHECK(ralink_config_nvram_read_status(0, 0, NULL) == 0);
    CHECK(ralink_config_nvram_read_status(-1, EACCES, NULL) == EACCES);
    CHECK(ralink_config_nvram_read_status(-1, 0, NULL) == EIO);
    CHECK(ralink_config_nvram_read_status(2, 0, "CE") == EIO);
    CHECK(ralink_config_nvram_read_status(1, 0, NULL) == EIO);
    return 0;
}

static int
test_sku_transaction_rollback_restores_old_symlink(const char *directory)
{
    char old_target[256], new_target[256], link_path[256];
    ralink_config_symlink_transaction_t transaction;
    FILE *fp;

    snprintf(old_target, sizeof(old_target), "%s/sku-transaction-old.dat", directory);
    snprintf(new_target, sizeof(new_target), "%s/sku-transaction-new.dat", directory);
    snprintf(link_path, sizeof(link_path), "%s/sku-transaction-link", directory);
    fp = fopen(old_target, "w");
    CHECK(fp != NULL && fputs("old-sku\n", fp) >= 0 && fclose(fp) == 0);
    fp = fopen(new_target, "w");
    CHECK(fp != NULL && fputs("new-sku\n", fp) >= 0 && fclose(fp) == 0);
    CHECK(symlink(old_target, link_path) == 0);

    CHECK(ralink_config_symlink_transaction_begin(link_path, &transaction) == 0);
    CHECK(ralink_config_symlink_transaction_publish(&transaction, new_target) == 0);
    CHECK(readlink_equals(link_path, new_target));
    CHECK(count_sku_staging_directories(directory) == 1);
    CHECK(ralink_config_symlink_transaction_rollback(&transaction) == 0);
    CHECK(readlink_equals(link_path, old_target));
    CHECK(count_sku_staging_directories(directory) == 0);

    CHECK(unlink(link_path) == 0 && unlink(old_target) == 0 && unlink(new_target) == 0);
    return 0;
}

static int
test_sku_transaction_rollback_removes_new_link(const char *directory)
{
    char target[256], link_path[256];
    ralink_config_symlink_transaction_t transaction;
    FILE *fp;

    snprintf(target, sizeof(target), "%s/sku-transaction-new-only.dat", directory);
    snprintf(link_path, sizeof(link_path), "%s/sku-transaction-new-only-link", directory);
    fp = fopen(target, "w");
    CHECK(fp != NULL && fputs("new-only\n", fp) >= 0 && fclose(fp) == 0);

    CHECK(ralink_config_symlink_transaction_begin(link_path, &transaction) == 0);
    CHECK(ralink_config_symlink_transaction_publish(&transaction, target) == 0);
    CHECK(readlink_equals(link_path, target));
    CHECK(ralink_config_symlink_transaction_rollback(&transaction) == 0);
    CHECK(access(link_path, F_OK) != 0 && errno == ENOENT);
    CHECK(count_sku_staging_directories(directory) == 0);
    CHECK(unlink(target) == 0);
    return 0;
}

static int
test_sku_transaction_rollback_restores_removed_link(const char *directory)
{
    char target[256], link_path[256];
    ralink_config_symlink_transaction_t transaction;
    FILE *fp;

    snprintf(target, sizeof(target), "%s/sku-transaction-remove.dat", directory);
    snprintf(link_path, sizeof(link_path), "%s/sku-transaction-remove-link", directory);
    fp = fopen(target, "w");
    CHECK(fp != NULL && fputs("remove-target\n", fp) >= 0 && fclose(fp) == 0);
    CHECK(symlink(target, link_path) == 0);

    CHECK(ralink_config_symlink_transaction_begin(link_path, &transaction) == 0);
    CHECK(ralink_config_symlink_transaction_publish(&transaction, NULL) == 0);
    CHECK(access(link_path, F_OK) != 0 && errno == ENOENT);
    CHECK(ralink_config_symlink_transaction_rollback(&transaction) == 0);
    CHECK(readlink_equals(link_path, target));
    CHECK(count_sku_staging_directories(directory) == 0);
    CHECK(unlink(link_path) == 0 && unlink(target) == 0);
    return 0;
}

static int
test_sku_transaction_rollback_restores_regular_file(const char *directory)
{
    char target[256], link_path[256];
    struct stat info;
    ralink_config_symlink_transaction_t transaction;
    FILE *fp;

    snprintf(target, sizeof(target), "%s/sku-transaction-regular-target.dat", directory);
    snprintf(link_path, sizeof(link_path), "%s/sku-transaction-regular-link", directory);
    fp = fopen(target, "w");
    CHECK(fp != NULL && fputs("target\n", fp) >= 0 && fclose(fp) == 0);
    fp = fopen(link_path, "w");
    CHECK(fp != NULL && fputs("previous regular SKU file\n", fp) >= 0 && fclose(fp) == 0);

    CHECK(ralink_config_symlink_transaction_begin(link_path, &transaction) == 0);
    CHECK(ralink_config_symlink_transaction_publish(&transaction, target) == 0);
    CHECK(readlink_equals(link_path, target));
    CHECK(ralink_config_symlink_transaction_rollback(&transaction) == 0);
    CHECK(lstat(link_path, &info) == 0 && S_ISREG(info.st_mode));
    CHECK(read_file_equals(link_path, "previous regular SKU file\n"));
    CHECK(count_sku_staging_directories(directory) == 0);
    CHECK(unlink(link_path) == 0 && unlink(target) == 0);
    return 0;
}

static int
test_sku_transaction_rolls_back_after_config_publish_failure(const char *directory)
{
    char old_target[256], new_target[256], link_path[256];
    char config_path[256], temp_path[300];
    int fd;
    FILE *fp;
    ralink_config_symlink_transaction_t transaction;

    snprintf(old_target, sizeof(old_target), "%s/sku-config-old.dat", directory);
    snprintf(new_target, sizeof(new_target), "%s/sku-config-new.dat", directory);
    snprintf(link_path, sizeof(link_path), "%s/sku-config-link", directory);
    snprintf(config_path, sizeof(config_path), "%s/config-publish-directory", directory);
    fp = fopen(old_target, "w");
    CHECK(fp != NULL && fputs("old-config-sku\n", fp) >= 0 && fclose(fp) == 0);
    fp = fopen(new_target, "w");
    CHECK(fp != NULL && fputs("new-config-sku\n", fp) >= 0 && fclose(fp) == 0);
    CHECK(symlink(old_target, link_path) == 0 && mkdir(config_path, 0700) == 0);

    snprintf(temp_path, sizeof(temp_path), "%s/config.tmpXXXXXX", directory);
    fd = mkstemp(temp_path);
    CHECK(fd >= 0);
    fp = fdopen(fd, "w");
    CHECK(fp != NULL && fputs("new wireless config\n", fp) >= 0);

    CHECK(ralink_config_symlink_transaction_begin(link_path, &transaction) == 0);
    CHECK(ralink_config_symlink_transaction_publish(&transaction, new_target) == 0);
    CHECK(ralink_config_publish_atomic(&fp, temp_path, config_path) < 0);
    CHECK(fp == NULL);
    CHECK(access(temp_path, F_OK) != 0 && errno == ENOENT);
    CHECK(ralink_config_symlink_transaction_rollback(&transaction) == 0);
    CHECK(readlink_equals(link_path, old_target));
    CHECK(count_sku_staging_directories(directory) == 0);

    CHECK(rmdir(config_path) == 0);
    CHECK(unlink(link_path) == 0 && unlink(old_target) == 0 && unlink(new_target) == 0);
    return 0;
}

static int
test_sku_transaction_commit_keeps_published_link(const char *directory)
{
    char old_target[256], new_target[256], link_path[256];
    ralink_config_symlink_transaction_t transaction;
    FILE *fp;

    snprintf(old_target, sizeof(old_target), "%s/sku-commit-old.dat", directory);
    snprintf(new_target, sizeof(new_target), "%s/sku-commit-new.dat", directory);
    snprintf(link_path, sizeof(link_path), "%s/sku-commit-link", directory);
    fp = fopen(old_target, "w");
    CHECK(fp != NULL && fputs("old-commit\n", fp) >= 0 && fclose(fp) == 0);
    fp = fopen(new_target, "w");
    CHECK(fp != NULL && fputs("new-commit\n", fp) >= 0 && fclose(fp) == 0);
    CHECK(symlink(old_target, link_path) == 0);

    CHECK(ralink_config_symlink_transaction_begin(link_path, &transaction) == 0);
    CHECK(ralink_config_symlink_transaction_publish(&transaction, new_target) == 0);
    ralink_test_fsync_call_count = 0;
    ralink_test_fsync_fail_call = -1;
    CHECK(ralink_config_symlink_transaction_commit(&transaction) == 0);
    CHECK(ralink_test_fsync_call_count == 1);
    CHECK(!transaction.active && !transaction.published);
    CHECK(readlink_equals(link_path, new_target));
    CHECK(count_sku_staging_directories(directory) == 0);
    CHECK(unlink(link_path) == 0 && unlink(old_target) == 0 && unlink(new_target) == 0);
    return 0;
}

static int
test_sku_transaction_commit_dirsync_failure_keeps_pair(const char *directory)
{
    char old_target[256], new_target[256], link_path[256];
    char config_path[256], temp_path[300];
    FILE *fp = NULL;
    ralink_config_symlink_transaction_t transaction;

    snprintf(old_target, sizeof(old_target), "%s/sku-pair-old.dat", directory);
    snprintf(new_target, sizeof(new_target), "%s/sku-pair-new.dat", directory);
    snprintf(link_path, sizeof(link_path), "%s/sku-pair-link", directory);
    snprintf(config_path, sizeof(config_path), "%s/sku-pair-config.dat", directory);

    fp = fopen(old_target, "w");
    CHECK(fp != NULL && fputs("old-sku-target\n", fp) >= 0 && fclose(fp) == 0);
    fp = fopen(new_target, "w");
    CHECK(fp != NULL && fputs("new-sku-target\n", fp) >= 0 && fclose(fp) == 0);
    fp = fopen(config_path, "w");
    CHECK(fp != NULL && fputs("old-config\n", fp) >= 0 && fclose(fp) == 0);
    CHECK(symlink(old_target, link_path) == 0);

    CHECK(ralink_config_open_atomic(config_path, temp_path,
                                    sizeof(temp_path), &fp) == 0);
    CHECK(fp != NULL && fputs("new-config\n", fp) >= 0);
    CHECK(ralink_config_symlink_transaction_begin(link_path, &transaction) == 0);
    CHECK(ralink_config_symlink_transaction_publish(&transaction, new_target) == 0);

    ralink_test_fsync_call_count = 0;
    ralink_test_fsync_interrupt_call = -1;
    ralink_test_fsync_fail_call = -1;
    CHECK(ralink_config_publish_atomic(&fp, temp_path, config_path) == 0);
    CHECK(ralink_test_fsync_call_count == 2);
    ralink_test_fsync_fail_call = 3;
    errno = 0;
    CHECK(ralink_config_symlink_transaction_commit(&transaction) < 0);
    CHECK(errno == EIO);
    ralink_test_fsync_fail_call = -1;

    /* Both live names stay on the new generation; no one-sided rollback. */
    CHECK(!transaction.active && !transaction.published);
    CHECK(read_file_equals(config_path, "new-config\n"));
    CHECK(readlink_equals(link_path, new_target));
    CHECK(count_sku_staging_directories(directory) == 0);

    CHECK(unlink(config_path) == 0);
    CHECK(unlink(link_path) == 0);
    CHECK(unlink(old_target) == 0 && unlink(new_target) == 0);
    return 0;
}

static int
test_fsync_retries_eintr(const char *directory)
{
    char path[256], temp_path[300];
    FILE *fp = NULL;

    snprintf(path, sizeof(path), "%s/eintr-wireless.dat", directory);
    CHECK(ralink_config_open_atomic(path, temp_path, sizeof(temp_path), &fp) == 0);
    CHECK(fp != NULL);
    CHECK(fputs("durable after EINTR\n", fp) >= 0);
    ralink_test_fsync_call_count = 0;
    ralink_test_fsync_interrupt_call = 1;
    CHECK(ralink_config_publish_atomic(&fp, temp_path, path) == 0);
    ralink_test_fsync_interrupt_call = -1;
    CHECK(ralink_test_fsync_call_count == 3);
    CHECK(fp == NULL);
    CHECK(read_file_equals(path, "durable after EINTR\n"));
    CHECK(unlink(path) == 0);
    return 0;
}

static int
test_parent_directory_sync_failure_reports_visible_publish(const char *directory)
{
    char path[256], temp_path[300];
    FILE *fp = NULL;

    snprintf(path, sizeof(path), "%s/parent-sync-failure.dat", directory);
    fp = fopen(path, "w");
    CHECK(fp != NULL);
    CHECK(fputs("previous-good-config\n", fp) >= 0);
    CHECK(fclose(fp) == 0);

    CHECK(ralink_config_open_atomic(path, temp_path, sizeof(temp_path), &fp) == 0);
    CHECK(fp != NULL);
    CHECK(fputs("new-visible-config\n", fp) >= 0);
    ralink_test_fsync_call_count = 0;
    ralink_test_fsync_interrupt_call = -1;
    ralink_test_fsync_fail_call = 2;
    errno = 0;
    CHECK(ralink_config_publish_atomic(&fp, temp_path, path) < 0);
    ralink_test_fsync_fail_call = -1;
    CHECK(errno == EIO);
    CHECK(fp == NULL);
    CHECK(temp_path[0] == '\0');
    CHECK(read_file_equals(path, "new-visible-config\n"));
    CHECK(ralink_test_fsync_call_count == 2);
    CHECK(unlink(path) == 0);
    return 0;
}

static int
test_fsync_persistent_eintr_is_bounded(const char *directory)
{
    char path[256], temp_path[300];
    FILE *fp = NULL;

    snprintf(path, sizeof(path), "%s/persistent-eintr-wireless.dat", directory);
    fp = fopen(path, "w");
    CHECK(fp != NULL);
    CHECK(fputs("last-good-configuration\n", fp) >= 0);
    CHECK(fclose(fp) == 0);

    CHECK(ralink_config_open_atomic(path, temp_path, sizeof(temp_path), &fp) == 0);
    CHECK(fp != NULL);
    CHECK(fputs("candidate-must-not-publish\n", fp) >= 0);
    ralink_test_fsync_call_count = 0;
    ralink_test_fsync_interrupt_call = -1;
    ralink_test_fsync_always_interrupt = 1;
    CHECK(ralink_config_publish_atomic(&fp, temp_path, path) < 0);
    ralink_test_fsync_always_interrupt = 0;
    CHECK(ralink_test_fsync_call_count ==
          (int)CONFIG_FILE_SYNC_MAX_EINTR_RETRIES + 1);
    CHECK(fp == NULL);
    CHECK(access(temp_path, F_OK) != 0 && errno == ENOENT);
    CHECK(read_file_equals(path, "last-good-configuration\n"));
    CHECK(unlink(path) == 0);
    return 0;
}

static int
count_prefixed_files(const char *directory, const char *prefix)
{
    DIR *stream;
    struct dirent *entry;
    int count = 0;
    size_t prefix_length = strlen(prefix);

    stream = opendir(directory);
    if (!stream)
        return -1;
    while ((entry = readdir(stream)) != NULL) {
        if (strncmp(entry->d_name, prefix, prefix_length) == 0)
            count++;
    }
    if (closedir(stream) != 0)
        return -1;
    return count;
}

static int
test_atomic_binary_write_preserves_mode_and_bytes(const char *directory)
{
    char path[256];
    unsigned char expected[512], actual[512];
    struct stat info;
    FILE *fp;
    size_t length;
    int i;

    snprintf(path, sizeof(path), "%s/inic-eeprom.bin", directory);
    fp = fopen(path, "wb");
    CHECK(fp != NULL);
    CHECK(fwrite("old-valid-eeprom", 1, 16, fp) == 16);
    CHECK(fclose(fp) == 0);
    CHECK(chmod(path, 0640) == 0);
    for (i = 0; i < (int)sizeof(expected); ++i)
        expected[i] = (unsigned char)((i * 37 + 11) & 0xff);

    CHECK(ralink_config_write_atomic(path, expected, sizeof(expected)) == 0);
    CHECK(stat(path, &info) == 0 && (info.st_mode & 0777) == 0640);
    fp = fopen(path, "rb");
    CHECK(fp != NULL);
    length = fread(actual, 1, sizeof(actual), fp);
    CHECK(!ferror(fp));
    CHECK(fclose(fp) == 0);
    CHECK(length == sizeof(expected));
    CHECK(memcmp(actual, expected, sizeof(expected)) == 0);
    CHECK(unlink(path) == 0);

    CHECK(ralink_config_write_atomic(path, expected, sizeof(expected)) == 0);
    CHECK(stat(path, &info) == 0 && (info.st_mode & 0777) == 0600);
    CHECK(unlink(path) == 0);
    return 0;
}

static int
test_atomic_binary_short_write_preserves_previous(const char *directory)
{
    char path[256], temp_prefix[300];
    unsigned char candidate[512];
    int i;

    snprintf(path, sizeof(path), "%s/partial-eeprom.bin", directory);
    snprintf(temp_prefix, sizeof(temp_prefix), "%s.tmp", strrchr(path, '/') + 1);
    for (i = 0; i < (int)sizeof(candidate); ++i)
        candidate[i] = (unsigned char)i;
    {
        FILE *fp = fopen(path, "wb");
        CHECK(fp != NULL);
        CHECK(fwrite("previous-good-eeprom", 1, 20, fp) == 20);
        CHECK(fclose(fp) == 0);
    }

    ralink_test_short_write = 1;
    errno = 0;
    CHECK(ralink_config_write_atomic(path, candidate, sizeof(candidate)) < 0);
    ralink_test_short_write = 0;
    CHECK(errno == EIO);
    CHECK(read_file_equals(path, "previous-good-eeprom"));
    CHECK(count_prefixed_files(directory, temp_prefix) == 0);
    CHECK(unlink(path) == 0);
    return 0;
}

static int
test_atomic_binary_rename_failure_preserves_previous(const char *directory)
{
    char path[256], temp_prefix[300];
    unsigned char candidate[512];
    FILE *fp;

    snprintf(path, sizeof(path), "%s/rename-failure-eeprom.bin", directory);
    snprintf(temp_prefix, sizeof(temp_prefix), "%s.tmp", strrchr(path, '/') + 1);
    memset(candidate, 0xa5, sizeof(candidate));
    fp = fopen(path, "wb");
    CHECK(fp != NULL);
    CHECK(fwrite("previous-good-eeprom", 1, 20, fp) == 20);
    CHECK(fclose(fp) == 0);

    ralink_test_fail_rename = 1;
    errno = 0;
    CHECK(ralink_config_write_atomic(path, candidate, sizeof(candidate)) < 0);
    ralink_test_fail_rename = 0;
    CHECK(errno == EIO);
    CHECK(read_file_equals(path, "previous-good-eeprom"));
    CHECK(count_prefixed_files(directory, temp_prefix) == 0);
    CHECK(unlink(path) == 0);
    return 0;
}

int
main(void)
{
    char directory[] = "/tmp/ralink-config-test-XXXXXX";
    char path[256];

    CHECK(mkdtemp(directory) != NULL);
    CHECK(test_atomic_replace_and_mode(directory) == 0);
    CHECK(test_new_file_is_owner_only(directory) == 0);
    CHECK(test_open_cleanup_preserves_primary_errno(directory) == 0);
    CHECK(test_discard_preserves_old_file(directory) == 0);
    CHECK(test_rename_failure_cleans_temp(directory) == 0);
    CHECK(test_path_overflow_has_no_side_effect(directory) == 0);
    CHECK(test_delayed_write_error() == 0);
    CHECK(test_fsync_retries_eintr(directory) == 0);
    CHECK(test_parent_directory_sync_failure_reports_visible_publish(directory) == 0);
    CHECK(test_fsync_persistent_eintr_is_bounded(directory) == 0);
    CHECK(test_symlink_publication_replaces_live_link_atomically(directory) == 0);
    CHECK(test_symlink_publication_failure_preserves_destination(directory) == 0);
    CHECK(test_optional_unlink_is_idempotent_and_checks_errors(directory) == 0);
    CHECK(test_atomic_binary_write_preserves_mode_and_bytes(directory) == 0);
    CHECK(test_atomic_binary_short_write_preserves_previous(directory) == 0);
    CHECK(test_atomic_binary_rename_failure_preserves_previous(directory) == 0);
    CHECK(test_checked_nvram_read_status() == 0);
    CHECK(test_sku_transaction_rollback_restores_old_symlink(directory) == 0);
    CHECK(test_sku_transaction_rollback_removes_new_link(directory) == 0);
    CHECK(test_sku_transaction_rollback_restores_removed_link(directory) == 0);
    CHECK(test_sku_transaction_rollback_restores_regular_file(directory) == 0);
    CHECK(test_sku_transaction_rolls_back_after_config_publish_failure(directory) == 0);
    CHECK(test_sku_transaction_commit_keeps_published_link(directory) == 0);
    CHECK(test_sku_transaction_commit_dirsync_failure_keeps_pair(directory) == 0);

    snprintf(path, sizeof(path), "%s/wireless.dat", directory);
    CHECK(unlink(path) == 0);
    CHECK(rmdir(directory) == 0);
    puts("Ralink wireless config and SKU symlink atomic publication: PASS");
    return 0;
}
