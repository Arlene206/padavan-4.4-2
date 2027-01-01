/*
 * $Id: os-unix.c 1666 2007-09-16 02:03:25Z rpedde $
 * Abstracts os interface
 *
 * Copyright (c) 2006 Ron Pedde (rpedde@users.sourceforge.net)
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 59 Temple Place, Suite 330, Boston, MA  02111-1307  USA
 */

#ifdef HAVE_CONFIG_H
# include "config.h"
#endif

#include <dlfcn.h>
#include <errno.h>
#include <fcntl.h>
#include <grp.h>
#include <limits.h>
#include <pthread.h>
#include <pwd.h>
#include <signal.h>
#include <stdarg.h>
#include <stdlib.h>
#include <stdio.h>
#include <syslog.h>
#include <string.h>

#ifdef HAVE_UNISTD_H
# include <unistd.h>
#endif
#include <sys/types.h>
#include <sys/stat.h>
#ifdef HAVE_SYS_WAIT_H
# include <sys/wait.h>
#endif
#include <sys/time.h>
#include <sys/resource.h>

#ifdef MAC
#include "CoreFoundation/CoreFoundation.h"
#endif

#include "daapd.h"
#include "conf.h"
#include "err.h"
#include "os.h"
#include "firefly_pidfile_policy.h"
#include "firefly_signal_policy.h"

/** You say po-tay-to, I say po-tat-o */
#ifndef SIGCLD
# define SIGCLD SIGCHLD
#endif

/** Where to dump the pidfile */
#ifndef PIDFILE
#define PIDFILE "/var/run/mt-daapd.pid"
#endif

/* Forwards */
static int _os_daemon_start(void);
static int _os_start_signal_handler(void);
static void _os_rollback_pidfile(const char *path,
                                 const struct stat *opened_status,
                                 int saved_errno);

/* Globals */
char *_os_pidfile = PIDFILE;

static void _os_rollback_pidfile(const char *path,
                                 const struct stat *opened_status,
                                 int saved_errno)
{
    if (firefly_pidfile_unlink_if_same(path, opened_status) != 0) {
        int cleanup_errno = errno ? errno : EIO;
        DPRINTF(E_LOG,L_MAIN,"Unable to remove failed pidfile (%s): %s\n",
                path ? path : "(null)",strerror(cleanup_errno));
    }
    errno = saved_errno ? saved_errno : EIO;
}

/**
 * this initializes the platform... sets up signal handlers, forks to the
 * background, etc
 *
 * @param foreground whether to run in fg or fork to bg
 * @returns TRUE on success, FALSE otherwise
 */
int os_init(int foreground, char *runas) {
    int pid_fd;
    char pidbuf[64];
    char pidfile_cleanup_path[PATH_MAX];
    struct stat pidfile_stat;
    int pid_length;
    int saved_errno;
    unsigned long long pid_start_time = 0;
    int pidfile_identity_valid = 0;

    /* block signals and set up the signal handling thread */
    DPRINTF(E_LOG,L_MAIN,"Starting signal handler\n");
    if(_os_start_signal_handler()) {
        DPRINTF(E_FATAL,L_MAIN,"Error starting signal handler %s\n",strerror(errno));
        return FALSE;
    }

    /* Open without truncating. Validate the descriptor before replacing any
     * existing contents so a symlink, hard link, FIFO or untrusted file cannot
     * be used to redirect the privileged pidfile write. */
    if(!foreground) {
        pid_fd = open(_os_pidfile,
                      O_WRONLY | O_CREAT | O_NOFOLLOW | O_NONBLOCK | O_CLOEXEC,
                      0644);
        if (pid_fd < 0) {
            DPRINTF(E_LOG,L_MAIN,"Error opening pidfile (%s): %s\n",
                    _os_pidfile,strerror(errno));
            return FALSE;
        }
        if (firefly_pidfile_fd_is_safe_with_stat(
                    pid_fd, geteuid(), &pidfile_stat) != 0) {
            saved_errno = errno ? errno : EIO;
            close(pid_fd);
            errno = saved_errno;
            DPRINTF(E_LOG,L_MAIN,"Unsafe pidfile (%s): %s\n",
                    _os_pidfile,strerror(errno));
            return FALSE;
        }
        if (realpath(_os_pidfile, pidfile_cleanup_path) == NULL) {
            saved_errno = errno ? errno : EIO;
            close(pid_fd);
            errno = saved_errno;
            DPRINTF(E_LOG,L_MAIN,"Unable to resolve pidfile (%s): %s\n",
                    _os_pidfile,strerror(errno));
            return FALSE;
        }
        if (firefly_pidfile_path_is_same(pidfile_cleanup_path,
                                         &pidfile_stat) != 1) {
            saved_errno = errno ? errno : ESTALE;
            if (saved_errno == ENOENT)
                saved_errno = ESTALE;
            close(pid_fd);
            errno = saved_errno;
            DPRINTF(E_LOG,L_MAIN,"Pidfile path changed during startup (%s): %s\n",
                    pidfile_cleanup_path,strerror(errno));
            errno = saved_errno;
            return FALSE;
        }
        pidfile_identity_valid = 1;
        if (_os_daemon_start() != 0) {
            saved_errno = errno ? errno : EIO;
            close(pid_fd);
            errno = saved_errno;
            DPRINTF(E_LOG,L_MAIN,"Error detaching Firefly daemon: %s\n",
                    strerror(errno));
            return FALSE;
        }
        if (ftruncate(pid_fd, 0) != 0) {
            saved_errno = errno ? errno : EIO;
            close(pid_fd);
            errno = saved_errno;
            DPRINTF(E_LOG,L_MAIN,"Error truncating pidfile (%s): %s\n",
                    _os_pidfile,strerror(errno));
            return FALSE;
        }

        if (process_pidfile_record_read_start_time(getpid(),
                                                   &pid_start_time) != 0) {
            saved_errno = errno ? errno : EIO;
            close(pid_fd);
            _os_rollback_pidfile(pidfile_cleanup_path, &pidfile_stat,
                                 saved_errno);
            DPRINTF(E_LOG,L_MAIN,"Error reading daemon start time: %s\n",
                    strerror(saved_errno));
            errno = saved_errno;
            return FALSE;
        }
        pid_length = process_pidfile_record_format(
                getpid(), pid_start_time, pidbuf, sizeof(pidbuf));
        if (pid_length < 0) {
            saved_errno = errno ? errno : EOVERFLOW;
            close(pid_fd);
            _os_rollback_pidfile(pidfile_cleanup_path, &pidfile_stat,
                                 saved_errno);
            DPRINTF(E_LOG,L_MAIN,"Error formatting pidfile (%s): %s\n",
                    _os_pidfile,strerror(saved_errno));
            errno = saved_errno;
            return FALSE;
        }
        if (firefly_pidfile_write_record(pid_fd, pidbuf, (size_t)pid_length) != 0) {
            saved_errno = errno ? errno : EIO;
            close(pid_fd);
            _os_rollback_pidfile(pidfile_cleanup_path, &pidfile_stat,
                                 saved_errno);
            DPRINTF(E_LOG,L_MAIN,"Error writing pidfile (%s): %s\n",
                    _os_pidfile,strerror(errno));
            errno = saved_errno;
            return FALSE;
        }
        if (firefly_pidfile_path_is_same(pidfile_cleanup_path,
                                         &pidfile_stat) != 1) {
            saved_errno = errno ? errno : ESTALE;
            if (saved_errno == ENOENT)
                saved_errno = ESTALE;
            close(pid_fd);
            _os_rollback_pidfile(pidfile_cleanup_path, &pidfile_stat,
                                 saved_errno);
            DPRINTF(E_LOG,L_MAIN,"Pidfile path changed while publishing (%s): %s\n",
                    pidfile_cleanup_path,strerror(saved_errno));
            errno = saved_errno;
            return FALSE;
        }
        if (close(pid_fd) != 0) {
            saved_errno = errno ? errno : EIO;
            _os_rollback_pidfile(pidfile_cleanup_path, &pidfile_stat,
                                 saved_errno);
            DPRINTF(E_LOG,L_MAIN,"Error closing pidfile (%s): %s\n",
                    _os_pidfile,strerror(errno));
            errno = saved_errno;
            return FALSE;
        }
        /*
         * Recheck after close as well as after write. The pathname can be
         * replaced in the interval between the first check and descriptor
         * close; do not report daemon startup success for a detached inode.
         */
        if (firefly_pidfile_path_is_same(pidfile_cleanup_path,
                                         &pidfile_stat) != 1) {
            saved_errno = errno ? errno : ESTALE;
            if (saved_errno == ENOENT)
                saved_errno = ESTALE;
            _os_rollback_pidfile(pidfile_cleanup_path, &pidfile_stat,
                                 saved_errno);
            DPRINTF(E_LOG,L_MAIN,"Pidfile path changed after close (%s): %s\n",
                    pidfile_cleanup_path,strerror(saved_errno));
            errno = saved_errno;
            return FALSE;
        }
        DPRINTF(E_DBG,L_MAIN,"Pid: %ld\n",(long)getpid());
    }

    // Drop privs here
    if(os_drop_privs(runas)) {
        saved_errno = errno ? errno : EIO;
        if (pidfile_identity_valid)
            _os_rollback_pidfile(pidfile_cleanup_path, &pidfile_stat,
                                 saved_errno);
        DPRINTF(E_FATAL,L_MAIN,"Error in drop_privs: %s\n",strerror(saved_errno));
        errno = saved_errno;
        return FALSE;
    }

    return TRUE;
}

/**
 * do any deinitialization necessary for the platform
 */
void os_deinit(void) {
}

/**
 * start syslogging
 *
 * @returns TRUE on success, FALSE otherwise
 */
int os_opensyslog(void) {
    openlog(PACKAGE,LOG_PID,LOG_DAEMON);
    return TRUE;
}


/**
 * stop syslogging
 *
 * @returns TRUE on success, FALSE otherwise
 */
int os_closesyslog(void) {
    closelog();
    return TRUE;
}

/**
 * log a syslog message
 *
 * @param level log level (1-9: 1=fatal, 9=debug)
 * @param msg message to log to the syslog
 * @returns TRUE on success, FALSE otherwise
 */
int os_syslog(int level, char *msg) {
    int priority;

    switch(level) {
    case 0:
    case 1:
        priority = LOG_ALERT;
        break;
    case 2:
    case 3:
    case 4:
        priority = LOG_NOTICE;
        break;
    case 5:
    case 6:
    case 7:
    case 8:
        priority = LOG_INFO;
        break;

    case 9:
    default:
        priority = LOG_DEBUG;
        break;
    }

    syslog(priority,"%s",msg);
    return TRUE;
}


/**
 * os-specific chown
 *
 *
 */
extern int os_chown(char *path, char *user) {
    struct passwd *pw=NULL;

    DPRINTF(E_DBG,L_MISC,"Chowning %s to %s\n",path,user);

    /* drop privs */
    if(getuid() == (uid_t)0) {
        if(atoi(user)) {
            pw=getpwuid((uid_t)atoi(user)); /* doh! */
        } else {
            pw=getpwnam(user);
        }

        if(pw) {
            if(initgroups(user,pw->pw_gid) != 0 ||
               chown(path, pw->pw_uid, pw->pw_gid) != 0) {
                DPRINTF(E_LOG,L_MISC,"Couldn't chown %s, gid=%d, uid=%d\n",
                        user,pw->pw_gid, pw->pw_uid);
                return FALSE;
            }
        } else {
            DPRINTF(E_LOG,L_MISC,"Couldn't lookup user %s for chown\n",user);
            return FALSE;
        }
    }

    DPRINTF(E_DBG,L_MISC,"Success!\n");
    return TRUE;
}

/**
 * find the old service pid and send it a SIGTERM
 */
int os_signal_server(int what) {
    char pidbuf[64];
    size_t used = 0;
    int pid_fd;
    int signal_number;
    int identity_status;
    unsigned long long recorded_start_time = 0;
    unsigned long long current_start_time = 0;
    char pidfile_path[PATH_MAX];
    struct stat pidfile_stat;
    pid_t pid;

    switch (what) {
    case S_SCAN:
        signal_number = SIGUSR1;
        break;
    case S_FULL:
        signal_number = SIGUSR2;
        break;
    case S_STOP:
        signal_number = SIGTERM;
        break;
    default:
        errno = EINVAL;
        DPRINTF(E_LOG,L_MAIN,"os_signal_server: unsupported action %d\n",what);
        return FALSE;
    }

    pid_fd = open(_os_pidfile, O_RDONLY | O_NOFOLLOW | O_NONBLOCK | O_CLOEXEC);
    if (pid_fd < 0) {
        DPRINTF(E_LOG,L_MAIN,"os_signal_server: open pidfile %s failed: %s\n",
                _os_pidfile,strerror(errno));
        return FALSE;
    }

    if (firefly_pidfile_fd_is_safe_with_stat(
                pid_fd, geteuid(), &pidfile_stat) != 0) {
        int saved_errno = errno ? errno : EIO;
        close(pid_fd);
        errno = saved_errno;
        DPRINTF(E_LOG,L_MAIN,"os_signal_server: unsafe pidfile %s: %s\n",
                _os_pidfile,strerror(errno));
        return FALSE;
    }

    if (realpath(_os_pidfile, pidfile_path) == NULL) {
        int saved_errno = errno ? errno : EIO;
        close(pid_fd);
        errno = saved_errno;
        DPRINTF(E_LOG,L_MAIN,"os_signal_server: resolve pidfile %s failed: %s\n",
                _os_pidfile,strerror(errno));
        return FALSE;
    }

    if (firefly_pidfile_read_record(pid_fd, pidbuf, sizeof(pidbuf), &used) != 0) {
        int saved_errno = errno ? errno : EIO;
        close(pid_fd);
        errno = saved_errno;
        DPRINTF(E_LOG,L_MAIN,"os_signal_server: read pidfile %s failed: %s\n",
                _os_pidfile,strerror(errno));
        return FALSE;
    }
    if (close(pid_fd) != 0) {
        DPRINTF(E_LOG,L_MAIN,"os_signal_server: close pidfile %s failed: %s\n",
                _os_pidfile,strerror(errno));
        return FALSE;
    }

    if (firefly_pidfile_parse_record(pidbuf, used, &pid,
                                     &recorded_start_time) != 0) {
        DPRINTF(E_LOG,L_MAIN,"os_signal_server: malformed pidfile %s: %s\n",
                _os_pidfile,strerror(errno));
        return FALSE;
    }

    identity_status = firefly_pidfile_owner_matches(pid, getpid(), "/proc");
    if (identity_status != 1) {
        if (identity_status == 0)
            errno = ESRCH;
        else if (errno == 0)
            errno = EIO;
        DPRINTF(E_LOG,L_MAIN,"os_signal_server: pidfile %s does not identify a live mt-daapd process: %s\n",
                _os_pidfile,strerror(errno));
        return FALSE;
    }

    if (recorded_start_time != 0 &&
        (process_pidfile_record_read_start_time(pid, &current_start_time) != 0 ||
         firefly_pidfile_start_time_matches(recorded_start_time,
                                            current_start_time) != 1)) {
        if (errno == 0)
            errno = ESTALE;
        DPRINTF(E_LOG,L_MAIN,"os_signal_server: pid %ld no longer matches recorded start time: %s\n",
                (long)pid,strerror(errno));
        return FALSE;
    }

    /* Linux 4.4 has no pidfd_send_signal(); re-read generation immediately
     * before the final pidfile-authority check and kill() to narrow the
     * remaining PID-reuse window. */
    if (recorded_start_time != 0 &&
        (process_pidfile_record_read_start_time(pid, &current_start_time) != 0 ||
         firefly_pidfile_start_time_matches(recorded_start_time,
                                            current_start_time) != 1)) {
        if (errno == 0)
            errno = ESTALE;
        DPRINTF(E_LOG,L_MAIN,"os_signal_server: pid %ld changed generation before signal delivery: %s\n",
                (long)pid,strerror(errno));
        return FALSE;
    }

    /*
     * Revalidate the exact pidfile inode after the final procfs read. A
     * replacement during that read must revoke the old file's authority to
     * signal its recorded PID.
     */
    if (firefly_pidfile_path_is_same(pidfile_path, &pidfile_stat) != 1) {
        int saved_errno = errno ? errno : ESTALE;
        if (saved_errno == ENOENT)
            saved_errno = ESTALE;
        errno = saved_errno;
        DPRINTF(E_LOG,L_MAIN,"os_signal_server: pidfile %s changed while reading: %s\n",
                _os_pidfile,strerror(errno));
        errno = saved_errno;
        return FALSE;
    }

    if (kill(pid, signal_number) != 0) {
        DPRINTF(E_LOG,L_MAIN,"os_signal_server: signal %d to pid %ld failed: %s\n",
                signal_number,(long)pid,strerror(errno));
        return FALSE;
    }
    return TRUE;
}


/**
 * Fork and exit.  Stolen pretty much straight from Stevens.
 *
 * @returns 0 on success, -1 with errno set on error
 */
int _os_daemon_start(void) {
    int childpid, fd;

    signal(SIGTTOU, SIG_IGN);
    signal(SIGTTIN, SIG_IGN);
    signal(SIGTSTP, SIG_IGN);

    // Fork and exit
    if ((childpid = fork()) < 0) {
        fprintf(stderr, "Can't fork!\n");
        return -1;
    } else if (childpid > 0)
        exit(0);

#ifdef SETPGRP_VOID
    setpgrp();
#else
    setpgrp(0,0);
#endif

#ifdef TIOCNOTTY
    if ((fd = open("/dev/tty", O_RDWR)) >= 0) {
        ioctl(fd, TIOCNOTTY, (char *) NULL);
        close(fd);
    }
#endif

    if((fd = open("/dev/null", O_RDWR, 0)) != -1) {
        dup2(fd, STDIN_FILENO);
        dup2(fd, STDOUT_FILENO);
        dup2(fd, STDERR_FILENO);
        if (fd > 2)
            close(fd);
    }

    /*
    for (fd = 0; fd < FOPEN_MAX; fd++)
        close(fd);
    */

    errno = 0;

    chdir("/");
    umask(0);

    return 0;
}


/**
 * Drop privs.  This allows mt-daapd to run as a non-privileged user.
 * Hopefully this will limit the damage it could do if exploited
 * remotely.  Note that only the user need be specified.  GID
 * is set to the primary group of the user.
 *
 * \param user user to run as (or UID)
 */
int os_drop_privs(char *user) {
    int err;
    struct passwd *pw=NULL;

    /* drop privs */
    if(getuid() == (uid_t)0) {
        if(atoi(user)) {
            pw=getpwuid((uid_t)atoi(user)); /* doh! */
        } else {
            pw=getpwnam(user);
        }

        if(pw) {
            if(initgroups(user,pw->pw_gid) != 0 ||
               setgid(pw->pw_gid) != 0 ||
               setuid(pw->pw_uid) != 0) {
                err=errno;
                fprintf(stderr,"Couldn't change to %s, gid=%d, uid=%d\n",
                        user,pw->pw_gid, pw->pw_uid);
                errno=err;
                return -1;
            }
        } else {
            err=errno;
            fprintf(stderr,"Couldn't lookup user %s\n",user);
            errno=err;
            return -1;
        }
    }

    return 0;
}

/**
 * wait for specified time, while setting signal flags
 * (if necessary)
 */
void os_wait(int seconds) {
    sigset_t intmask;
    int status;
    struct sigaction sa_ign;
    struct sigaction sa_dfl;
    sleep(seconds);

    sigpending(&intmask);

    sa_ign.sa_handler=SIG_IGN;
    sa_ign.sa_flags=0;
    sigemptyset(&sa_ign.sa_mask);

    sa_dfl.sa_handler=SIG_DFL;
    sa_dfl.sa_flags=0;
    sigemptyset(&sa_dfl.sa_mask);


    if(sigismember(&intmask, SIGCLD)) {
        DPRINTF(E_LOG,L_MAIN,"Got CLD signal.  Reaping\n");
        while (wait3(&status, WNOHANG, NULL) > 0) {};

        sigaction(SIGCLD,&sa_ign,NULL);
        sigaction(SIGCLD,&sa_dfl,NULL);
    }

    if((sigismember(&intmask, SIGTERM)) ||
       (sigismember(&intmask, SIGINT))) {
        DPRINTF(E_LOG,L_MAIN,"Got shutdown signal.\n");
        config.stop=1;

        sigaction(SIGTERM,&sa_ign,NULL);
        sigaction(SIGTERM,&sa_dfl,NULL);

        sigaction(SIGINT,&sa_ign,NULL);
        sigaction(SIGINT,&sa_dfl,NULL);
    }

    if(sigismember(&intmask, SIGHUP)) {
        DPRINTF(E_LOG,L_MAIN,"Got HUP signal.\n");
        /* if we can't reload, it keeps the old config file,
         * so no real damage */
        conf_reload();
        err_reopen();

        config.reload=1;

        sigaction(SIGHUP,&sa_ign,NULL);
        sigaction(SIGHUP,&sa_dfl,NULL);
    }
}

/**
 * Wait for signals and flag the main process.  This is
 * a thread handler for the signal processing thread.  It
 * does absolutely nothing except wait for signals.  The rest
 * of the threads are running with signals blocked, so this thread
 * is guaranteed to catch all the signals.  It sets flags in
 * the config structure that the main thread looks for.  Specifically,
 * the stop flag (from an INT signal), and the reload flag (from HUP).
 * \param arg NULL, but required of a thread procedure
 */
/**
 * Block signals, then start the signal handler.  The
 * signal handler started by spawning a new thread on
 * signal_handler().
 *
 * \returns 0 on success, -1 on failure with errno set
 */
int _os_start_signal_handler(void) {
    sigset_t set;
    int saved_errno;

    if ((sigemptyset(&set) == -1) ||
        (sigaddset(&set, SIGINT) == -1) ||
        (sigaddset(&set, SIGHUP) == -1) ||
        (sigaddset(&set, SIGCLD) == -1) ||
        (sigaddset(&set, SIGTERM) == -1) ||
        (sigaddset(&set, SIGPIPE) == -1)) {
        saved_errno = errno ? errno : EIO;
        DPRINTF(E_LOG,L_MAIN,"Error constructing signal set: %s\n",
                strerror(saved_errno));
        errno = saved_errno;
        return -1;
    }

    /*
     * pthread_sigmask() returns an error number directly; unlike most POSIX
     * syscalls it does not report failure by returning -1 and setting errno.
     */
    if (firefly_signal_mask_block_with(&set, pthread_sigmask) != 0) {
        saved_errno = errno ? errno : EIO;
        DPRINTF(E_LOG,L_MAIN,"Error blocking signal set: %s\n",
                strerror(saved_errno));
        errno = saved_errno;
        return -1;
    }

    return 0;
}

/**
 * set the pidfile to a non-default value
 *
 * @param file file to use as pidfile
 */
 void os_set_pidfile(char *file) {
    _os_pidfile = file;
 }

/**
 * load a shared library
 *
 * @param
 */
void *os_loadlib(char **pe, char *path) {
    void *retval;

    if(!(retval = dlopen(path,RTLD_NOW)))
        *pe = strdup(dlerror());

    return retval;
}

void *os_libfunc(char **pe, void *handle, char *function) {
    void *retval;

    if((!(retval = dlsym(handle,function))) && (pe))
        *pe = strdup(dlerror());

    return retval;
}

int os_unload(void *handle) {
    return dlclose(handle);
}

/**
 * Determine if an address is local or not
 *
 * @param hostaddr the address to test for locality
 */
int os_islocaladdr(char *hostaddr) {
    /* how can we check interfaces without something like libnet? */

    if(strncmp(hostaddr,"127.",4) == 0)
        return TRUE;

    return FALSE;
}

#ifdef MAC
char *os_apppath(char *parm) {
    CFURLRef pluginRef = CFBundleCopyBundleURL(CFBundleGetMainBundle());
    CFStringRef macPath = CFURLCopyFileSystemPath(pluginRef,
                                                  kCFURLPOSIXPathStyle);
    const char *pathPtr = CFStringGetCStringPtr(macPath,
                                                CFStringGetSystemEncoding());

    return strdup(pathPtr);
}
#else
char *os_apppath(char *parm) {
    char path[PATH_MAX];

    realpath(parm,path);
    if(strrchr(path,'/')) {
        *strrchr(path,'/') = '\0';
    }

    return strdup(path);
}
#endif

/**
 * stat wrapper
 */
int os_stat(const char *path, struct stat *sb) {
    return stat(path, sb);
}

int os_lstat(const char *path, struct stat *sb) {
    return lstat(path, sb);
}
