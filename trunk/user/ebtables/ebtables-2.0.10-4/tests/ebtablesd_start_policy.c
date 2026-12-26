#define _GNU_SOURCE
#include <assert.h>
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

#include "../ebtablesd_start_policy.h"

static pid_t observed_wait_pid = (pid_t)-1;
static unsigned int observed_wait_calls;
static pid_t original_process_pid;
static char child_exit_marker[256];

static pid_t
tracking_waitpid(pid_t child, int *status, int options)
{
    assert(child > 0);
    observed_wait_pid = child;
    ++observed_wait_calls;
    return waitpid(child, status, options);
}

static void
mark_normal_child_exit(void)
{
    int fd;

    if (getpid() == original_process_pid)
        return;
    fd = open(child_exit_marker, O_WRONLY | O_CREAT | O_TRUNC, 0600);
    if (fd >= 0) {
        (void)write(fd, "x", 1);
        (void)close(fd);
    }
}

static void
reset_observed_wait(void)
{
    observed_wait_pid = (pid_t)-1;
    observed_wait_calls = 0;
}

static void
test_exact_mkdir_child_and_unrelated_child_are_not_confused(void)
{
    char directory[] = "/tmp/ebtablesd-start-XXXXXX";
    char nested[512];
    char *argv[4];
    pid_t unrelated;
    pid_t waited;
    int status;
    struct stat st;

    assert(mkdtemp(directory) != NULL);
    assert(snprintf(nested, sizeof(nested), "%s/one/two", directory) > 0);
    argv[0] = "/bin/mkdir";
    argv[1] = "-p";
    argv[2] = nested;
    argv[3] = NULL;

    unrelated = fork();
    assert(unrelated >= 0);
    if (unrelated == 0)
        _exit(23);

    reset_observed_wait();
    assert(ebtablesd_prepare_pipe_directory(argv, tracking_waitpid) == 0);
    assert(observed_wait_calls == 1);
    assert(observed_wait_pid > 0 && observed_wait_pid != unrelated);
    assert(stat(nested, &st) == 0 && S_ISDIR(st.st_mode));

    /* A wait(NULL) implementation would have consumed the unrelated child. */
    waited = waitpid(unrelated, &status, 0);
    assert(waited == unrelated);
    assert(WIFEXITED(status) && WEXITSTATUS(status) == 23);

    assert(rmdir(nested) == 0);
    assert(snprintf(nested, sizeof(nested), "%s/one", directory) > 0);
    assert(rmdir(nested) == 0);
    assert(rmdir(directory) == 0);
}

static void
test_exec_failure_is_not_reported_as_success_or_normal_child_exit(void)
{
    char *argv[] = {
        "/definitely/missing/ebtablesd-mkdir-helper", NULL
    };

    assert(snprintf(child_exit_marker, sizeof(child_exit_marker),
                    "/tmp/ebtablesd-child-exit-%ld", (long)getpid()) > 0);
    (void)unlink(child_exit_marker);
    original_process_pid = getpid();
    assert(atexit(mark_normal_child_exit) == 0);

    reset_observed_wait();
    errno = 0;
    assert(ebtablesd_prepare_pipe_directory(argv, tracking_waitpid) == -1);
    assert(errno == EIO);
    assert(observed_wait_calls == 1);
    assert(observed_wait_pid > 0);
    assert(access(child_exit_marker, F_OK) == -1 && errno == ENOENT);
}

static void
test_nonzero_and_signal_terminated_children_fail(void)
{
    char *nonzero_argv[] = { "/bin/sh", "-c", "exit 37", NULL };
    char *signal_argv[] = { "/bin/sh", "-c", "kill -TERM $$", NULL };

    reset_observed_wait();
    errno = 0;
    assert(ebtablesd_prepare_pipe_directory(nonzero_argv,
                                           tracking_waitpid) == -1);
    assert(errno == EIO);
    assert(observed_wait_calls == 1);

    reset_observed_wait();
    errno = 0;
    assert(ebtablesd_prepare_pipe_directory(signal_argv,
                                           tracking_waitpid) == -1);
    assert(errno == EIO);
    assert(observed_wait_calls == 1);
}

static void
test_invalid_arguments_fail_closed(void)
{
    char *empty_argv[] = { "", NULL };

    reset_observed_wait();
    errno = 0;
    assert(ebtablesd_prepare_pipe_directory(NULL, tracking_waitpid) == -1);
    assert(errno == EINVAL);
    errno = 0;
    assert(ebtablesd_prepare_pipe_directory(empty_argv,
                                            tracking_waitpid) == -1);
    assert(errno == EINVAL);
    errno = 0;
    assert(ebtablesd_prepare_pipe_directory(empty_argv, NULL) == -1);
    assert(errno == EINVAL);
    assert(observed_wait_calls == 0);
}

int
main(void)
{
    test_exact_mkdir_child_and_unrelated_child_are_not_confused();
    test_exec_failure_is_not_reported_as_success_or_normal_child_exit();
    test_nonzero_and_signal_terminated_children_fail();
    test_invalid_arguments_fail_closed();
    puts("ebtablesd pipe-directory child lifecycle regression: PASS");
    return 0;
}
