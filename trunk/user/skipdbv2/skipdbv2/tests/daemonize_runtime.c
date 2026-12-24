#define _GNU_SOURCE

#include <assert.h>
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

int skipd_daemonize(char *path);
int skipd_daemonize_ready(const char *path);

static int fail_stage;
static int inject_kill_eintr_once;
static unsigned int kill_calls;
static const char *kill_report_path;

int
__real_kill(pid_t pid, int sig);

int
__wrap_kill(pid_t pid, int sig)
{
    kill_calls++;
    if (inject_kill_eintr_once) {
        inject_kill_eintr_once = 0;
        errno = EINTR;
        return -1;
    }
    return __real_kill(pid, sig);
}

static void
write_kill_report(void)
{
    char report[32];
    int fd;
    int length;

    if (kill_report_path == NULL)
        return;
    fd = open(kill_report_path, O_WRONLY | O_CREAT | O_TRUNC, 0600);
    assert(fd >= 0);
    length = snprintf(report, sizeof(report), "%u\\n", kill_calls);
    assert(length > 0 && (size_t)length < sizeof(report));
    assert(write(fd, report, (size_t)length) == length);
    assert(close(fd) == 0);
}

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
    char report_path[256];
    pid_t worker;
    int status;
    struct stat st;
    unsigned int reported_kill_calls = 0;

    assert(mkdtemp(directory) != NULL);
    assert(snprintf(path, sizeof(path), "%s/skipd.pid", directory) > 0);
    assert(snprintf(report_path, sizeof(report_path), "%s/kill-calls", directory) > 0);
    fail_stage = stage;
    inject_kill_eintr_once = stage == 1;
    kill_calls = 0;
    kill_report_path = report_path;

    worker = fork();
    assert(worker >= 0);
    if (worker == 0) {
        if (skipd_daemonize(path) == 0) {
            int ready_status = skipd_daemonize_ready(path);
            _exit(ready_status == 0 ? 99 : 98);
        }
        write_kill_report();
        _exit(EXIT_SUCCESS);
    }

    assert(waitpid(worker, &status, 0) == worker);
    assert(WIFEXITED(status));
    assert(WEXITSTATUS(status) == EXIT_SUCCESS);
    errno = 0;
    assert(lstat(path, &st) == -1 && errno == ENOENT);
    {
        FILE *report = fopen(report_path, "r");
        assert(report != NULL);
        assert(fscanf(report, "%u", &reported_kill_calls) == 1);
        assert(fclose(report) == 0);
    }
    if (stage == 1)
        assert(reported_kill_calls >= 2U);
    else
        assert(reported_kill_calls >= 1U);
    assert(unlink(report_path) == 0);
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
