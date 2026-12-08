#include <assert.h>
#include <dirent.h>
#include <errno.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/resource.h>
#include <sys/stat.h>
#include <unistd.h>

/* Inject EINTR/EIO into the staged-file and parent-directory sync barriers. */
static int msd_lite_fsync_interrupt_call = -1;
static int msd_lite_fsync_error_call = -1;
static int msd_lite_fsync_call_count;
static const char *msd_lite_mkstemp_failure_path;
static int msd_lite_mkstemp_fail;

static int
msd_lite_test_fsync(int fd)
{
    msd_lite_fsync_call_count++;
    if (msd_lite_fsync_call_count == msd_lite_fsync_interrupt_call) {
        errno = EINTR;
        return -1;
    }
    if (msd_lite_fsync_call_count == msd_lite_fsync_error_call) {
        errno = EIO;
        return -1;
    }
    return fsync(fd);
}

static int
msd_lite_test_mkstemp(char *path)
{
    if (msd_lite_mkstemp_fail) {
        assert(msd_lite_mkstemp_failure_path != NULL);
        strcpy(path, msd_lite_mkstemp_failure_path);
        msd_lite_mkstemp_fail = 0;
        errno = EEXIST;
        return -1;
    }
    return mkstemp(path);
}

#define CONFIG_FILE_SYNC_FSYNC(fd) msd_lite_test_fsync(fd)
#define MSD_LITE_CONFIG_MKSTEMP(path) msd_lite_test_mkstemp(path)
#include "msd_lite_config_file.h"

static void write_file(const char *path, const char *contents)
{
    FILE *stream = fopen(path, "w");
    size_t length = strlen(contents);
    assert(stream != NULL);
    assert(fwrite(contents, 1, length, stream) == length);
    assert(fclose(stream) == 0);
}
static void assert_file_equals(const char *path, const char *expected)
{
    char buffer[4096];
    FILE *stream = fopen(path, "r");
    size_t length;
    assert(stream != NULL);
    length = fread(buffer, 1, sizeof(buffer) - 1, stream);
    assert(!ferror(stream));
    assert(feof(stream));
    buffer[length] = '\0';
    assert(fclose(stream) == 0);
    assert(strcmp(buffer, expected) == 0);
}
static void assert_no_temporary_files(const char *directory, const char *prefix)
{
    DIR *stream = opendir(directory);
    struct dirent *entry;
    size_t prefix_length = strlen(prefix);
    assert(stream != NULL);
    while ((entry = readdir(stream)) != NULL)
        assert(strncmp(entry->d_name, prefix, prefix_length) != 0);
    assert(closedir(stream) == 0);
}
int main(void)
{
    char directory_template[] = "/tmp/msd-lite-config.XXXXXX";
    char *directory;
    char source_path[512], destination_path[512], missing_source[512];
    char collision_path[512];
    char missing_destination[512], directory_destination[512];
    char symlink_target[512], symlink_path[512], fifo_path[512];
    char boundary_line[512], oversized_line[513];
    size_t i;
    const char *source_text =
        "# keep this comment\n"
        "<ifName>old-iface</ifName>\n"
        "<bind><address>0.0.0.0:9000</address><fAcceptFilter>n</fAcceptFilter></bind>\n"
        "<bind><address>[::]:9000</address></bind>\n"
        "<custom>keep-me</custom>\n";
    const char *expected_text =
        "# keep this comment\n"
        "\t\t\t\t<ifName>eth3.2</ifName>\n"
        "\t\t\t<bind><address>0.0.0.0:4022</address><fAcceptFilter>y</fAcceptFilter></bind>\n"
        "\t\t\t<bind><address>[::]:4022</address></bind>\n"
        "<custom>keep-me</custom>\n";
    struct stat st;
    struct rlimit saved_limit, constrained_limit;
    void (*old_sigxfsz)(int);
    int status;
    directory = mkdtemp(directory_template);
    assert(directory != NULL);
    assert(snprintf(source_path, sizeof(source_path), "%s/source.conf", directory) > 0);
    assert(snprintf(destination_path, sizeof(destination_path), "%s/msd_lite.conf", directory) > 0);
    assert(snprintf(collision_path, sizeof(collision_path), "%s/mkstemp-collision", directory) > 0);
    assert(snprintf(missing_source, sizeof(missing_source), "%s/missing.conf", directory) > 0);
    assert(snprintf(missing_destination, sizeof(missing_destination), "%s/no-parent/msd_lite.conf", directory) > 0);
    assert(snprintf(directory_destination, sizeof(directory_destination), "%s/directory-target", directory) > 0);
    assert(snprintf(symlink_target, sizeof(symlink_target), "%s/symlink-target", directory) > 0);
    assert(snprintf(symlink_path, sizeof(symlink_path), "%s/symlink-config", directory) > 0);
    assert(snprintf(fifo_path, sizeof(fifo_path), "%s/fifo-source", directory) > 0);

    write_file(source_path, source_text);
    assert(chmod(source_path, 0644) == 0);
    write_file(destination_path, "old-config\n");
    assert(chmod(destination_path, 0600) == 0);
    msd_lite_fsync_call_count = 0;
    msd_lite_fsync_interrupt_call = 2; /* Parent directory fsync after file fsync. */
    status = msd_lite_config_publish(source_path, destination_path, "eth3.2", 4022);
    msd_lite_fsync_interrupt_call = -1;
    assert(status == 0);
    assert(msd_lite_fsync_call_count == 3); /* EINTR must be retried. */
    assert_file_equals(destination_path, expected_text);
    assert(stat(destination_path, &st) == 0 && (st.st_mode & 0777) == 0600);
    assert_no_temporary_files(directory, "msd_lite.conf.tmp.");

    /*
     * Simulate mkstemp() mutating its template to a pre-existing pathname
     * before returning EEXIST. Cleanup must preserve this unrelated sentinel.
     */
    write_file(collision_path, "keep-mkstemp-collision-target\n");
    msd_lite_mkstemp_failure_path = collision_path;
    msd_lite_mkstemp_fail = 1;
    errno = 0;
    status = msd_lite_config_publish(source_path, destination_path, "eth3.2", 4022);
    assert(status == EEXIST);
    assert(errno == EEXIST);
    assert(msd_lite_mkstemp_fail == 0);
    assert_file_equals(collision_path, "keep-mkstemp-collision-target\n");
    assert_file_equals(destination_path, expected_text);
    assert_no_temporary_files(directory, "msd_lite.conf.tmp.");
    msd_lite_mkstemp_failure_path = NULL;

    /* An unsafe ROM source mode must not be inherited by a new destination. */
    assert(unlink(destination_path) == 0);
    assert(chmod(source_path, 0660) == 0);
    status = msd_lite_config_publish(source_path, destination_path, "eth3.2", 4022);
    assert(status == EPERM);
    errno = 0;
    assert(lstat(destination_path, &st) != 0 && errno == ENOENT);
    assert_no_temporary_files(directory, "msd_lite.conf.tmp.");
    assert(chmod(source_path, 0644) == 0);

    /* Existing group/world-writable last-good configs fail closed before staging. */
    write_file(destination_path, "last-good-group-writable\n");
    assert(chmod(destination_path, 0660) == 0);
    status = msd_lite_config_publish(source_path, destination_path, "eth3.2", 4022);
    assert(status == EPERM);
    assert_file_equals(destination_path, "last-good-group-writable\n");
    assert(stat(destination_path, &st) == 0 && (st.st_mode & 0777) == 0660);
    assert_no_temporary_files(directory, "msd_lite.conf.tmp.");

    write_file(destination_path, "last-good-world-writable\n");
    assert(chmod(destination_path, 0606) == 0);
    status = msd_lite_config_publish(source_path, destination_path, "eth3.2", 4022);
    assert(status == EPERM);
    assert_file_equals(destination_path, "last-good-world-writable\n");
    assert(stat(destination_path, &st) == 0 && (st.st_mode & 0777) == 0606);
    assert_no_temporary_files(directory, "msd_lite.conf.tmp.");
    assert(chmod(destination_path, 0600) == 0);

    /* A directory-sync error is reported after rename; visibility is not rolled back. */
    msd_lite_fsync_call_count = 0;
    msd_lite_fsync_error_call = 2;
    status = msd_lite_config_publish(source_path, destination_path, "eth3.2", 4022);
    msd_lite_fsync_error_call = -1;
    assert(status == EIO);
    assert(msd_lite_fsync_call_count == 2);
    assert_file_equals(destination_path, expected_text);
    assert_no_temporary_files(directory, "msd_lite.conf.tmp.");

    write_file(destination_path, "last-good-configuration\n");
    status = msd_lite_config_publish(missing_source, destination_path, "eth3.2", 4022);
    assert(status != 0);
    assert_file_equals(destination_path, "last-good-configuration\n");
    assert(msd_lite_config_publish(source_path, destination_path, "eth3.2\nquickleave", 4022) == EINVAL);
    assert(msd_lite_config_publish(source_path, destination_path, "eth3.2", 70000) == EINVAL);
    assert_file_equals(destination_path, "last-good-configuration\n");
    assert_no_temporary_files(directory, "msd_lite.conf.tmp.");

    /* A FIFO in persisted storage must fail quickly rather than block boot. */
    assert(mkfifo(fifo_path, 0600) == 0);
    alarm(5);
    status = msd_lite_config_publish(fifo_path, destination_path, "eth3.2", 4022);
    alarm(0);
    assert(status == EINVAL);
    assert(lstat(fifo_path, &st) == 0 && S_ISFIFO(st.st_mode));
    assert_file_equals(destination_path, "last-good-configuration\n");
    assert_no_temporary_files(directory, "msd_lite.conf.tmp.");
    assert(unlink(fifo_path) == 0);

    status = msd_lite_config_publish(source_path, missing_destination, "eth3.2", 4022);
    assert(status != 0);
    assert_file_equals(destination_path, "last-good-configuration\n");
    assert_no_temporary_files(directory, "msd_lite.conf.tmp.");

    assert(mkdir(directory_destination, 0700) == 0);
    status = msd_lite_config_publish(source_path, directory_destination, "eth3.2", 4022);
    assert(status != 0);
    assert(stat(directory_destination, &st) == 0 && S_ISDIR(st.st_mode));
    assert_no_temporary_files(directory, "directory-target.tmp.");

    write_file(symlink_target, "symlink-target-last-good\n");
    assert(symlink(symlink_target, symlink_path) == 0);
    status = msd_lite_config_publish(source_path, symlink_path, "eth3.2", 4022);
    assert(status == EINVAL);
    assert_file_equals(symlink_target, "symlink-target-last-good\n");
    assert(lstat(symlink_path, &st) == 0 && S_ISLNK(st.st_mode));

    /*
     * fgets() returns exactly sizeof(line)-1 bytes without setting feof().
     * That complete final line is valid even when it has no trailing LF.
     */
    memcpy(boundary_line, "<!--", 4);
    memset(boundary_line + 4, 'x', 504);
    memcpy(boundary_line + 508, "-->", 3);
    boundary_line[511] = '\0';
    write_file(source_path, boundary_line);
    write_file(destination_path, "last-good-before-exact-boundary\n");
    status = msd_lite_config_publish(source_path, destination_path, "eth3.2", 4022);
    assert(status == 0);
    assert_file_equals(destination_path, boundary_line);
    assert_no_temporary_files(directory, "msd_lite.conf.tmp.");

    /* One additional byte proves that genuinely overlong lines still fail. */
    memcpy(oversized_line, "<!--", 4);
    memset(oversized_line + 4, 'x', 505);
    memcpy(oversized_line + 509, "-->", 3);
    oversized_line[512] = '\0';
    for (i = 0; i < sizeof(oversized_line) - 1; ++i)
        assert(oversized_line[i] != '\n');
    write_file(destination_path, "last-good-after-overlong-line\n");
    write_file(source_path, oversized_line);
    status = msd_lite_config_publish(source_path, destination_path, "eth3.2", 4022);
    assert(status == EOVERFLOW);
    assert_file_equals(destination_path, "last-good-after-overlong-line\n");
    assert_no_temporary_files(directory, "msd_lite.conf.tmp.");
    write_file(source_path, source_text);

    write_file(destination_path, "last-good-after-write-failure\n");
    assert(getrlimit(RLIMIT_FSIZE, &saved_limit) == 0);
    assert(saved_limit.rlim_max == RLIM_INFINITY || saved_limit.rlim_max >= 1);
    constrained_limit = saved_limit;
    constrained_limit.rlim_cur = 1;
    old_sigxfsz = signal(SIGXFSZ, SIG_IGN);
    assert(old_sigxfsz != SIG_ERR);
    assert(setrlimit(RLIMIT_FSIZE, &constrained_limit) == 0);
    status = msd_lite_config_publish(source_path, destination_path, "eth3.2", 4022);
    assert(setrlimit(RLIMIT_FSIZE, &saved_limit) == 0);
    assert(signal(SIGXFSZ, old_sigxfsz) != SIG_ERR);
    assert(status != 0);
    assert_file_equals(destination_path, "last-good-after-write-failure\n");
    assert_no_temporary_files(directory, "msd_lite.conf.tmp.");

    assert(unlink(source_path) == 0);
    assert(unlink(destination_path) == 0);
    assert(unlink(collision_path) == 0);
    assert(unlink(symlink_path) == 0);
    assert(unlink(symlink_target) == 0);
    assert(unlink(fifo_path) != 0 && errno == ENOENT);
    assert(rmdir(directory_destination) == 0);
    assert(rmdir(directory) == 0);
    puts("MSD Lite atomic configuration publication: PASS");
    return 0;
}
