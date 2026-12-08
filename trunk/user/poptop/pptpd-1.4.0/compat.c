/*
 * compat.c
 *
 * Compatibility functions for different OSes
 */

#if HAVE_CONFIG_H
#include "config.h"
#endif

#include "compat.h"
#include "our_syslog.h"
#include "pptpd_sigpipe_policy.h"

#include <string.h>
#include <stdio.h>

#ifndef HAVE_STRLCPY
void strlcpy(char *dst, const char *src, size_t size)
{
        strncpy(dst, src, size - 1);
        dst[size - 1] = '\0';
}
#endif

#ifndef HAVE_MEMMOVE
void *memmove(void *dst, const void *src, size_t size)
{
        bcopy(src, dst, size);
        return dst;
}
#endif

#ifndef HAVE_OPENPTY
/*
 * Finds a free PTY/TTY pair.
 *
 * This is derived from C.S. Ananian's pty.c that was with his pptp client.
 *
 *************************************************************************
 * pty.c - find a free pty/tty pair.
 *         inspired by the xterm source.
 *         NOTE: This is very likely to be highly non-portable.
 *         C. Scott Ananian <cananian@alumni.princeton.edu>
 *
 * Heavily modified to chage from getpseudopty() to openpty().
 */

#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#if HAVE_SYSLOG_H
#include <syslog.h>
#else
#include "our_syslog.h"
#endif

int openpty(int *master, int *slave, char *name, void *unused1, void *unused2)
{
        int devindex = 0, letter = 0;
        int fd1, fd2;
        char ttydev[PTYMAX], ptydev[TTYMAX];

        syslog(LOG_DEBUG, "CTRL: Allocating pty/tty pair");
        strcpy(ttydev, TTYDEV);
        strcpy(ptydev, PTYDEV);
        while (PTYCHAR1[letter]) {
                ttydev[TTYMAX - 3] = ptydev[PTYMAX - 3] = PTYCHAR1[letter];
                while (PTYCHAR2[devindex]) {
                        ttydev[TTYMAX - 2] = ptydev[PTYMAX - 2] = PTYCHAR2[devindex];
                        if ((fd1 = open(ptydev, O_RDWR)) >= 0) {
                                if ((fd2 = open(ttydev, O_RDWR)) >= 0) {
                                        goto out;
                                } else {
                                        close(fd1);
                                }
                        }
                        devindex++;
                }
                devindex = 0;
                letter++;
        }
        syslog(LOG_ERR, "CTRL: Failed to allocate pty");
        return -1;              /* Unable to allocate pty */

      out:
        syslog(LOG_INFO, "CTRL: Allocated pty/tty pair (%s,%s)", ptydev, ttydev);
        if (master)
                *master = fd1;
        if (slave)
                *slave = fd2;
        if (name)
                strcpy(name, ttydev);   /* no way to bounds check */
        return 0;
}
#endif

#ifndef HAVE_STRERROR
char *strerror(int errnum) {
        static char buf[16];
        sprintf(buf, "Error %d", errnum);
        return buf;
}
#endif

#ifndef HAVE_SETPROCTITLE
#include "inststr.h"
#endif

#define __USE_BSD 1
#include <stdarg.h>
#include <stdio.h>

void my_setproctitle(int argc, char **argv, const char *format, ...) {
       char proctitle[64];
       va_list parms;
       va_start(parms, format);
       vsnprintf(proctitle, sizeof(proctitle), format, parms);

#ifndef HAVE_SETPROCTITLE
       inststr(argc, argv, proctitle);
#else
       setproctitle(proctitle);
#endif
       va_end(parms);
}

/* signal to pipe delivery implementation */
#include <unistd.h>
#include <fcntl.h>
#include <signal.h>

/* pipe private to process */
static int sigpipe[2] = {-1, -1};
static volatile sig_atomic_t sigpipe_termination_pending;
static volatile sig_atomic_t sigpipe_child_pending;

/* Adapt fcntl's varargs API to the fixed test-policy callback. */
static int sigpipe_fcntl(int fd, int command, int argument)
{
  return fcntl(fd, command, argument);
}

/* create a signal pipe, returns 0 for success, -1 with errno for failure */
int sigpipe_create()
{
  int rc;
  int saved_errno;

#ifdef O_NONBLOCK
#define FLAG_TO_SET O_NONBLOCK
#else
#ifdef SYSV
#define FLAG_TO_SET O_NDELAY
#else /* BSD */
#define FLAG_TO_SET FNDELAY
#endif
#endif

  if (sigpipe[0] >= 0 || sigpipe[1] >= 0) {
    errno = EBUSY;
    return -1;
  }

  sigpipe_termination_pending = 0;
  sigpipe_child_pending = 0;
  rc = pipe(sigpipe);
  if (rc < 0)
    return rc;

  if (pptpd_sigpipe_configure_descriptor(sigpipe[0], 0,
                                         sigpipe_fcntl) < 0)
    goto fail;
  if (pptpd_sigpipe_configure_descriptor(sigpipe[1], FLAG_TO_SET,
                                         sigpipe_fcntl) < 0)
    goto fail;

  return 0;

fail:
  saved_errno = errno;
  sigpipe_close();
  errno = saved_errno;
#undef FLAG_TO_SET
  return -1;
}

/* generic handler for signals, writes signal number to pipe */
void sigpipe_handler(int signum)
{
  if (signum == SIGTERM)
    sigpipe_termination_pending = 1;
  if (signum == SIGCHLD)
    sigpipe_child_pending = 1;

  /*
   * Keep the handler async-signal-safe: the pipe is nonblocking, and a full
   * pipe is already readable. Never log or reinstall a sigaction here.
   */
  (void)pptpd_sigpipe_write_event(sigpipe[1], signum, write);
}

/* assign a signal number to the pipe */
void sigpipe_assign(int signum)
{
  struct sigaction sa;

  memset(&sa, 0, sizeof(sa));
  sa.sa_handler = sigpipe_handler;
  sigaction(signum, &sa, NULL);
}

/* return the signal pipe read file descriptor for select(2) */
int sigpipe_fd()
{
  return sigpipe[0];
}

/* read and return the pending signal from the pipe */
int sigpipe_read()
{
  int signum;

  /* Termination and child reap requests survive a full nonblocking pipe. */
  signum = pptpd_sigpipe_prefer_events(
      0, sigpipe_child_pending, sigpipe_termination_pending,
      SIGCHLD, SIGTERM);
  if (signum == SIGTERM)
    return SIGTERM;
  if (signum == SIGCHLD) {
    sigpipe_child_pending = 0;
    return SIGCHLD;
  }

  if (read(sigpipe[0], &signum, sizeof(signum)) == -1) {
    syslog_perror("sigpipe read");
    return 0;
  }

  signum = pptpd_sigpipe_prefer_events(
      signum, sigpipe_child_pending, sigpipe_termination_pending,
      SIGCHLD, SIGTERM);
  if (signum == SIGCHLD)
    sigpipe_child_pending = 0;
  return signum;
}

void sigpipe_close()
{
  if (sigpipe[0] >= 0)
    close(sigpipe[0]);
  if (sigpipe[1] >= 0)
    close(sigpipe[1]);
  sigpipe[0] = -1;
  sigpipe[1] = -1;
  sigpipe_termination_pending = 0;
  sigpipe_child_pending = 0;
}

