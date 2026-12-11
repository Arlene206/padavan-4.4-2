#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/wait.h>

#include "../bcrelay_daemon_policy.h"

static void
test_short_daemon_option_is_preserved_and_terminated(void)
{
        char *argv[] = {"bcrelay", "-d", "-i", "ppp.*", NULL};
        char **child_argv = NULL;

        assert(bcrelay_build_daemon_child_argv(
                       4, argv, "/bin/bcrelay", &child_argv) == 0);
        assert(child_argv != NULL);
        assert(strcmp(child_argv[0], "/bin/bcrelay") == 0);
        assert(strcmp(child_argv[1], "-d") == 0);
        assert(strcmp(child_argv[2], "-i") == 0);
        assert(strcmp(child_argv[3], "ppp.*") == 0);
        assert(strcmp(child_argv[4], "--bcrelay-daemon-child") == 0);
        assert(child_argv[5] == NULL);
        free(child_argv);
}

static void
test_long_daemon_option_is_preserved_and_terminated(void)
{
        char *argv[] = {
                "bcrelay", "--daemon", "--incoming", "ppp.*",
                "--ipsec", "ipsec0:192.0.2.255", NULL
        };
        char **child_argv = NULL;

        assert(bcrelay_build_daemon_child_argv(
                       6, argv, "/bin/bcrelay", &child_argv) == 0);
        assert(child_argv != NULL);
        assert(strcmp(child_argv[0], "/bin/bcrelay") == 0);
        assert(strcmp(child_argv[1], "--daemon") == 0);
        assert(strcmp(child_argv[2], "--incoming") == 0);
        assert(strcmp(child_argv[3], "ppp.*") == 0);
        assert(strcmp(child_argv[4], "--ipsec") == 0);
        assert(strcmp(child_argv[5], "ipsec0:192.0.2.255") == 0);
        assert(strcmp(child_argv[6], "--bcrelay-daemon-child") == 0);
        assert(child_argv[7] == NULL);
        free(child_argv);
}

static void
test_grouped_short_options_are_preserved(void)
{
        char *argv[] = {"bcrelay", "-nd", "-i", "ppp.*", "-o", "br0", NULL};
        char **child_argv = NULL;

        assert(bcrelay_build_daemon_child_argv(
                       6, argv, "/bin/bcrelay", &child_argv) == 0);
        assert(strcmp(child_argv[1], "-nd") == 0);
        assert(strcmp(child_argv[4], "-o") == 0);
        assert(strcmp(child_argv[6], "--bcrelay-daemon-child") == 0);
        assert(child_argv[7] == NULL);
        free(child_argv);
}

static void
test_invalid_arguments_clear_the_output(void)
{
        char *argv[] = {"bcrelay", "-d", NULL};
        char *missing_argument[] = {"bcrelay", NULL};
        char **child_argv = (char **)1;

        errno = 0;
        assert(bcrelay_build_daemon_child_argv(
                       0, argv, "/bin/bcrelay", &child_argv) == -1);
        assert(errno == EINVAL);
        assert(child_argv == NULL);

        errno = 0;
        assert(bcrelay_build_daemon_child_argv(
                       2, missing_argument, "/bin/bcrelay", &child_argv) == -1);
        assert(errno == EINVAL);
        assert(child_argv == NULL);

        errno = 0;
        assert(bcrelay_build_daemon_child_argv(
                       2, argv, "", &child_argv) == -1);
        assert(errno == EINVAL);
        assert(child_argv == NULL);

        errno = 0;
        assert(bcrelay_build_daemon_child_argv(
                       2, argv, "/bin/bcrelay", NULL) == -1);
        assert(errno == EINVAL);
}


static void
test_status_pipe_reports_exec_success_as_eof(void)
{
        int descriptors[2];
        int child_errno = -1;

        assert(pipe(descriptors) == 0);
        assert(close(descriptors[1]) == 0);
        assert(bcrelay_daemon_read_child_status(descriptors[0],
                                                &child_errno) == 0);
        assert(child_errno == 0);
        assert(close(descriptors[0]) == 0);
}

static void
test_status_pipe_reports_child_exec_errno(void)
{
        int descriptors[2];
        int child_errno = 0;

        assert(pipe(descriptors) == 0);
        assert(bcrelay_daemon_write_child_status(descriptors[1], ENOENT) == 0);
        assert(close(descriptors[1]) == 0);
        assert(bcrelay_daemon_read_child_status(descriptors[0],
                                                &child_errno) == 1);
        assert(child_errno == ENOENT);
        assert(close(descriptors[0]) == 0);
}

static void
test_status_pipe_rejects_truncated_child_errno(void)
{
        int descriptors[2];
        int child_errno = 0;
        int partial = EACCES;

        assert(pipe(descriptors) == 0);
        assert(write(descriptors[1], &partial, sizeof(partial) / 2U) ==
               (ssize_t)(sizeof(partial) / 2U));
        assert(close(descriptors[1]) == 0);
        errno = 0;
        assert(bcrelay_daemon_read_child_status(descriptors[0],
                                                &child_errno) == -1);
        assert(errno == EIO);
        assert(close(descriptors[0]) == 0);
}

static void
test_status_pipe_rejects_invalid_arguments(void)
{
        int descriptors[2];
        int child_errno;

        assert(pipe(descriptors) == 0);
        errno = 0;
        assert(bcrelay_daemon_read_child_status(-1, &child_errno) == -1);
        assert(errno == EINVAL);
        errno = 0;
        assert(bcrelay_daemon_read_child_status(descriptors[0], NULL) == -1);
        assert(errno == EINVAL);
        errno = 0;
        assert(bcrelay_daemon_write_child_status(-1, ENOENT) == -1);
        assert(errno == EINVAL);
        assert(close(descriptors[0]) == 0);
        assert(close(descriptors[1]) == 0);
}


static int fake_daemon_result;
static int fake_daemon_errno;
static int fake_daemon_calls;
static int fake_daemon_nochdir;
static int fake_daemon_noclose;

static int
fake_daemonize(int nochdir, int noclose)
{
        ++fake_daemon_calls;
        fake_daemon_nochdir = nochdir;
        fake_daemon_noclose = noclose;
        errno = fake_daemon_errno;
        return fake_daemon_result;
}

static void
reset_fake_daemon(int result, int error)
{
        fake_daemon_result = result;
        fake_daemon_errno = error;
        fake_daemon_calls = 0;
        fake_daemon_nochdir = -1;
        fake_daemon_noclose = -1;
}

static void
test_libc_daemon_success_preserves_flags(void)
{
        int daemon_error = -1;

        reset_fake_daemon(0, 0);
        assert(bcrelay_daemonize_checked(fake_daemonize, &daemon_error) == 0);
        assert(daemon_error == 0);
        assert(fake_daemon_calls == 1);
        assert(fake_daemon_nochdir == 0);
        assert(fake_daemon_noclose == 1);
}

static void
test_libc_daemon_failure_is_reported_with_original_errno(void)
{
        int daemon_error = 0;

        reset_fake_daemon(-1, EACCES);
        errno = 0;
        assert(bcrelay_daemonize_checked(fake_daemonize, &daemon_error) == -1);
        assert(daemon_error == EACCES);
        assert(errno == EACCES);
        assert(fake_daemon_calls == 1);
        assert(fake_daemon_nochdir == 0);
        assert(fake_daemon_noclose == 1);
}

static void
test_libc_daemon_failure_without_errno_uses_eio(void)
{
        int daemon_error = 0;

        reset_fake_daemon(-1, 0);
        errno = EBUSY;
        assert(bcrelay_daemonize_checked(fake_daemonize, &daemon_error) == -1);
        assert(daemon_error == EIO);
        assert(errno == EIO);
        assert(fake_daemon_calls == 1);
}

static void
test_libc_daemon_rejects_invalid_callback_arguments(void)
{
        int daemon_error = 0;

        errno = 0;
        assert(bcrelay_daemonize_checked(NULL, &daemon_error) == -1);
        assert(daemon_error == EINVAL);
        assert(errno == EINVAL);

        errno = 0;
        assert(bcrelay_daemonize_checked(fake_daemonize, NULL) == -1);
        assert(errno == EINVAL);
}

static void
test_fork_daemon_parent_receives_child_setup_error(void)
{
        int descriptors[2];
        int child_errno = 0;
        int result;
        int wait_status;
        pid_t child;

        assert(pipe(descriptors) == 0);
        child = fork();
        assert(child >= 0);
        if (child == 0) {
                close(descriptors[0]);
                assert(bcrelay_daemon_write_child_status(
                               descriptors[1], EACCES) == 0);
                close(descriptors[1]);
                _exit(1);
        }

        close(descriptors[1]);
        result = bcrelay_daemon_read_fork_status(
                descriptors[0], &child_errno);
        assert(result == 1);
        assert(child_errno == EACCES);
        assert(close(descriptors[0]) == 0);
        assert(waitpid(child, &wait_status, 0) == child);
        assert(WIFEXITED(wait_status));
        assert(WEXITSTATUS(wait_status) == 1);
}

static void
test_fork_daemon_parent_accepts_completed_child_setup(void)
{
        int descriptors[2];
        int child_errno = -1;
        int result;
        int wait_status;
        pid_t child;

        assert(pipe(descriptors) == 0);
        child = fork();
        assert(child >= 0);
        if (child == 0) {
                close(descriptors[0]);
                assert(bcrelay_daemon_write_child_status(
                               descriptors[1], 0) == 0);
                assert(close(descriptors[1]) == 0);
                _exit(0);
        }

        close(descriptors[1]);
        result = bcrelay_daemon_read_child_status(
                descriptors[0], &child_errno);
        assert(result == 0);
        assert(child_errno == 0);
        assert(close(descriptors[0]) == 0);
        assert(waitpid(child, &wait_status, 0) == child);
        assert(WIFEXITED(wait_status));
        assert(WEXITSTATUS(wait_status) == 0);
}

static void
test_fork_daemon_parent_rejects_unreported_child_exit(void)
{
        int descriptors[2];
        int child_errno = -1;
        int result;
        int wait_status;
        pid_t child;

        assert(pipe(descriptors) == 0);
        child = fork();
        assert(child >= 0);
        if (child == 0) {
                close(descriptors[0]);
                close(descriptors[1]);
                _exit(1);
        }

        close(descriptors[1]);
        errno = 0;
        result = bcrelay_daemon_read_fork_status(
                descriptors[0], &child_errno);
        assert(result == -1);
        assert(errno == EIO);
        assert(close(descriptors[0]) == 0);
        assert(waitpid(child, &wait_status, 0) == child);
        assert(WIFEXITED(wait_status));
        assert(WEXITSTATUS(wait_status) == 1);
}

int
main(void)
{
        test_short_daemon_option_is_preserved_and_terminated();
        test_long_daemon_option_is_preserved_and_terminated();
        test_grouped_short_options_are_preserved();
        test_invalid_arguments_clear_the_output();
        test_status_pipe_reports_exec_success_as_eof();
        test_status_pipe_reports_child_exec_errno();
        test_status_pipe_rejects_truncated_child_errno();
        test_status_pipe_rejects_invalid_arguments();
        test_libc_daemon_success_preserves_flags();
        test_libc_daemon_failure_is_reported_with_original_errno();
        test_libc_daemon_failure_without_errno_uses_eio();
        test_libc_daemon_rejects_invalid_callback_arguments();
        test_fork_daemon_parent_receives_child_setup_error();
        test_fork_daemon_parent_accepts_completed_child_setup();
        test_fork_daemon_parent_rejects_unreported_child_exit();
        puts("BCrelay libc daemon failure, fork setup handshake and uClinux re-exec policy regression: PASS");
        return 0;
}
