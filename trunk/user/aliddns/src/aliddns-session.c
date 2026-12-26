#define _XOPEN_SOURCE 700

#include <errno.h>
#include <stdio.h>
#include <string.h>
#include <sys/types.h>
#include <unistd.h>

int
main(int argc, char **argv)
{
	int exec_error;

	if (argc < 2) {
		(void)fprintf(stderr, "aliddns-session: usage: aliddns-session command [args...]\n");
		return 2;
	}

	/*
	 * The background caller is not a process-group leader, so setsid()
	 * creates a new session whose SID and PGID both equal this PID.
	 */
	if (setsid() < 0) {
		(void)fprintf(stderr, "aliddns-session: setsid: %s\n", strerror(errno));
		return 1;
	}
	if (getpgrp() != getpid() || getsid(0) != getpid()) {
		(void)fprintf(stderr, "aliddns-session: isolated process group verification failed: %s\n",
			      strerror(EPERM));
		return 1;
	}

	execvp(argv[1], &argv[1]);
	exec_error = errno;
	(void)fprintf(stderr, "aliddns-session: exec %s: %s\n", argv[1], strerror(exec_error));
	return exec_error == ENOENT ? 127 : 126;
}
