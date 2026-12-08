#ifndef PROCESS_PIDFILE_H
#define PROCESS_PIDFILE_H

#include <errno.h>
#include <stddef.h>
#include <sys/types.h>
#include "process_inventory.h"

/* Strict record format: decimal PID, one space, decimal /proc start_time. */
int process_pidfile_parse_record(const char *text, size_t length,
				 pid_t *pid, unsigned long long *start_time);
int process_pidfile_parse_link_record(const char *text, size_t length,
				      pid_t *pid, unsigned long long *start_time);
enum process_presence process_pidfile_read_identity(const char *path,
						    const char *process_name,
						    struct process_identity *identity);
int process_pidfile_write(const char *path, const char *process_name);
int process_pidfile_signal(const char *path, const char *process_name, int sig);
int process_pidfile_signal_group(const char *path, const char *process_name, int sig);
int process_pidfile_signal_identity(pid_t pid, unsigned long long start_time,
				     const char *process_name, int sig,
				     int process_group);

typedef int (*process_pidfile_signal_callback)(pid_t pid, int sig,
                                               void *context);
static inline int
process_pidfile_signal_dispatch(pid_t pid, int sig, int process_group,
                                process_pidfile_signal_callback process_fn,
                                process_pidfile_signal_callback group_fn,
                                void *context)
{
	if (pid <= 1 || sig < 0 ||
	    (process_group ? group_fn == NULL : process_fn == NULL)) {
		errno = EINVAL;
		return -1;
	}
	return process_group ? group_fn(pid, sig, context) :
		process_fn(pid, sig, context);
}

#endif
