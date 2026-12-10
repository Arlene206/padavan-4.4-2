#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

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
        puts("BCrelay uClinux daemon re-exec argument regression: PASS");
        return 0;
}
