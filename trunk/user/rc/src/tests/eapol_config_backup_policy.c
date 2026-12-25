#define _GNU_SOURCE
#include <assert.h>
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
#include "eapol_config_backup_policy.h"

static void write_file(const char *path, const char *content, mode_t mode)
{
    int fd;
    size_t length = strlen(content), offset = 0;
    ssize_t count;

    fd = open(path, O_WRONLY | O_CREAT | O_TRUNC, mode);
    assert(fd >= 0);
    assert(fchmod(fd, mode) == 0);
    while (offset < length) {
        count = write(fd, content + offset, length - offset);
        assert(count > 0);
        offset += (size_t)count;
    }
    assert(close(fd) == 0);
}

static void assert_file_equals(const char *path, const char *expected)
{
    char content[256];
    FILE *fp;
    size_t length;

    fp = fopen(path, "r");
    assert(fp != NULL);
    length = fread(content, 1, sizeof(content) - 1, fp);
    assert(!ferror(fp));
    content[length] = '\0';
    assert(fclose(fp) == 0);
    assert(strcmp(content, expected) == 0);
}

static void assert_path_missing(const char *path)
{
    struct stat st;

    errno = 0;
    assert(lstat(path, &st) != 0);
    assert(errno == ENOENT);
}

static void test_existing_configuration_is_restored_atomically(const char *dir)
{
    char config[256], backup[320];
    struct stat st;
    int had_previous = -1;

    assert(snprintf(config, sizeof(config), "%s/wpa.conf", dir) > 0);
    write_file(config, "old credentials\n", 0644);
    assert(wpa_eapol_config_backup_create(
        config, backup, sizeof(backup), &had_previous) == 0);
    assert(had_previous == 1 && backup[0] != '\0');
    assert_file_equals(backup, "old credentials\n");
    assert(stat(backup, &st) == 0);
    assert((st.st_mode & 0777) == 0600);

    write_file(config, "new credentials\n", 0600);
    assert(wpa_eapol_config_backup_restore(config, backup, had_previous) == 0);
    assert_file_equals(config, "old credentials\n");
    assert(stat(config, &st) == 0);
    assert((st.st_mode & 0777) == 0600);
    assert_path_missing(backup);
    assert(unlink(config) == 0);
}

static void test_missing_configuration_is_removed_on_rollback(const char *dir)
{
    char config[256], backup[320];
    int had_previous = -1;

    assert(snprintf(config, sizeof(config), "%s/absent.conf", dir) > 0);
    assert_path_missing(config);
    strcpy(backup, "stale-output");
    assert(wpa_eapol_config_backup_create(
        config, backup, sizeof(backup), &had_previous) == 0);
    assert(had_previous == 0 && backup[0] == '\0');

    write_file(config, "new credentials\n", 0600);
    assert(wpa_eapol_config_backup_restore(config, backup, had_previous) == 0);
    assert_path_missing(config);
}

static void test_successful_start_discards_only_the_backup(const char *dir)
{
    char config[256], backup[320];
    int had_previous = 0;

    assert(snprintf(config, sizeof(config), "%s/success.conf", dir) > 0);
    write_file(config, "old credentials\n", 0600);
    assert(wpa_eapol_config_backup_create(
        config, backup, sizeof(backup), &had_previous) == 0);
    assert(had_previous == 1);
    write_file(config, "new credentials\n", 0600);
    assert(wpa_eapol_config_backup_discard(backup, had_previous) == 0);
    assert_file_equals(config, "new credentials\n");
    assert_path_missing(backup);
    assert(unlink(config) == 0);
}

static void test_backup_path_length_fails_without_touching_original(const char *dir)
{
    char config[256], backup[8];
    int had_previous = 1;

    assert(snprintf(config, sizeof(config), "%s/long-path.conf", dir) > 0);
    write_file(config, "original credentials\n", 0600);
    assert(wpa_eapol_config_backup_create(
        config, backup, sizeof(backup), &had_previous) == ENAMETOOLONG);
    assert(had_previous == 0 && backup[0] == '\0');
    assert_file_equals(config, "original credentials\n");
    assert(unlink(config) == 0);
}

static void test_non_regular_source_fails_closed(const char *dir)
{
    char backup[320];
    int had_previous = 1;

    assert(wpa_eapol_config_backup_create(
        dir, backup, sizeof(backup), &had_previous) == EINVAL);
    assert(had_previous == 0 && backup[0] == '\0');
}

static void test_invalid_arguments_are_rejected(void)
{
    char path[16] = "unused";
    int had_previous = 0;

    assert(wpa_eapol_config_backup_create(
        NULL, path, sizeof(path), &had_previous) == EINVAL);
    assert(wpa_eapol_config_backup_create(
        "/tmp/config", NULL, sizeof(path), &had_previous) == EINVAL);
    assert(wpa_eapol_config_backup_create(
        "/tmp/config", path, 0, &had_previous) == EINVAL);
    assert(wpa_eapol_config_backup_create(
        "/tmp/config", path, sizeof(path), NULL) == EINVAL);
    assert(wpa_eapol_config_backup_restore(NULL, path, 1) == EINVAL);
    assert(wpa_eapol_config_backup_restore(
        "/tmp/config", "unexpected", 0) == EINVAL);
    assert(wpa_eapol_config_backup_discard(NULL, 1) == EINVAL);
}

int main(void)
{
    char directory[] = "/tmp/eapol-config-backup.XXXXXX";

    assert(mkdtemp(directory) != NULL);
    test_existing_configuration_is_restored_atomically(directory);
    test_missing_configuration_is_removed_on_rollback(directory);
    test_successful_start_discards_only_the_backup(directory);
    test_backup_path_length_fails_without_touching_original(directory);
    test_non_regular_source_fails_closed(directory);
    test_invalid_arguments_are_rejected();
    assert(rmdir(directory) == 0);
    puts("EAPoL configuration backup and rollback policy: PASS");
    return 0;
}
