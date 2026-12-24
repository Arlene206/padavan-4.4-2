#define _GNU_SOURCE

#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

int skipd_daemonize(char *path);
int skipd_daemonize_ready(const char *path);

static int fail_stage;

pid_t
__real_setsid(void);

int
__real_chdir(const char *path);

pid_t
__wrap_setsid(void)
{
    if (fail_stage == 1) {
        errno = EPERM;
        return (pid_t)-1;
    }
    return __real_setsid();
}

int
__wrap_chdir(const char *path)
{
    if (fail_stage == 2) {
        errno = EACCES;
        return -1;
    }
    return __real_chdir(path);
}

static void
run_child_setup_failure(int stage)
{
    char directory[] = "/tmp/skipd-daemon-runtime-XXXXXX";
    char path[256];
    pid_t worker;
    int status;
    struct stat st;

    assert(mkdtemp(directory) != NULL);
    assert(snprintf(path, sizeof(path), "%s/skipd.pid", directory) > 0);
    fail_stage = stage;

    worker = fork();
    assert(worker >= 0);
    if (worker == 0) {
        if (skipd_daemonize(path) == 0) {
            int ready_status = skipd_daemonize_ready(path);
            _exit(ready_status == 0 ? 99 : 98);
        }
        _exit(EXIT_SUCCESS);
    }

    assert(waitpid(worker, &status, 0) == worker);
    assert(WIFEXITED(status));
    assert(WEXITSTATUS(status) == EXIT_SUCCESS);
    errno = 0;
    assert(lstat(path, &st) == -1 && errno == ENOENT);
    assert(rmdir(directory) == 0);
}

static void
run_pidfile_publication_failure(void)
{
    char directory[] = "/tmp/skipd-daemon-runtime-XXXXXX";
    char path[256];
    pid_t worker;
    int status;
    struct stat st;

    assert(mkdtemp(directory) != NULL);
    assert(snprintf(path, sizeof(path), "%s/skipd.pid", directory) > 0);
    assert(mkdir(path, 0700) == 0);
    fail_stage = 0;

    worker = fork();
    assert(worker >= 0);
    if (worker == 0) {
        if (skipd_daemonize(path) == 0) {
            int ready_status = skipd_daemonize_ready(path);
            _exit(ready_status == 0 ? 99 : 98);
        }
        _exit(EXIT_SUCCESS);
    }

    assert(waitpid(worker, &status, 0) == worker);
    assert(WIFEXITED(status));
    assert(WEXITSTATUS(status) == EXIT_SUCCESS);
    assert(lstat(path, &st) == 0 && S_ISDIR(st.st_mode));
    assert(rmdir(path) == 0);
    assert(rmdir(directory) == 0);
}

int
main(void)
{
    run_child_setup_failure(1); /* setsid() */
    run_child_setup_failure(2); /* chdir("/") */
    run_pidfile_publication_failure();
    puts("skipd daemonization runtime failure regression: PASS");
    return 0;
}
