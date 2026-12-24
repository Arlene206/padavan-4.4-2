/*
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License as
 * published by the Free Software Foundation; either version 2 of
 * the License, or (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 59 Temple Place, Suite 330, Boston,
 * MA 02111-1307 USA
 */
/***************************************************************************
 * LPRng - An Extended Print Spooler System
 *
 * Copyright 1988-2003, Patrick Powell, San Diego, CA
 *     papowell@lprng.com
 * See LICENSE for conditions of use.
 *
 ***************************************************************************/

 static char *const _id =
"$Id: child.c,v 1.1.1.1 2008/10/15 03:28:26 james26_jang Exp $";


#include "lp.h"
#include "getqueue.h"
#include "getopt.h"
#include "gethostinfo.h"
#include "proctitle.h"
#include "linksupport.h"
#include "child.h"
#include <fcntl.h>
#include <stdlib.h>
#include <process_io_retry_policy.h>
#include "lpd_child_identity_policy.h"
#include "lpd_exact_child_wait_policy.h"
/**** ENDINCLUDE ****/

/*
 * Historical compatibility
 */
#ifdef HAVE_SYS_IOCTL_H
# include <sys/ioctl.h>
#endif

/*
 * This avoids some problems
 * when you have things redefined in system include files.
 * Don't even think about how this came about - simply mutter
 * the mantra 'Portablility at any cost...' and be happy.
 */

#if !defined(TIOCNOTTY) && defined(HAVE_SYS_TTOLD_H) && !defined(IRIX)
#  include <sys/ttold.h>
#endif


/*
 * Patrick Powell
 *  We will normally want to wait for children explitly.
 *  Most of the time they can die, but we do not care.
 *  However, some times we want them to cause a BREAK condition
 *  on a system call.
 */

int
lpd_child_registry_retire_reaped(pid_t reaped_pid)
{
	return lpd_child_registry_retire_reaped_pid(reaped_pid, Process_list.list,
						   &Process_list.count);
}

pid_t plp_waitpid (pid_t pid, plp_status_t *statusPtr, int options)
{
	int report;
	int saved_errno;
	memset(statusPtr,0,sizeof(statusPtr[0]));
	DEBUG2("plp_waitpid: pid %d, options %d", pid, options );
	report = waitpid(pid, statusPtr, options );
	saved_errno = errno;
	if (report > 0 &&
	    lpd_child_registry_retire_reaped(report) < 0)
		DEBUG2("plp_waitpid: cannot retire reaped child %d from registry (errno %d)",
		       (int)report, errno ? errno : EIO);
	errno = saved_errno;
	DEBUG2("plp_waitpid: returned %d, status %s", report,
		Decode_status( statusPtr ) );
	return report;
}

static pid_t
plp_waitpid_exact_callback(pid_t pid, void *status, int options, void *context)
{
	(void)context;
	return plp_waitpid(pid, (plp_status_t *)status, options);
}

pid_t
plp_waitpid_with_retry(pid_t pid, plp_status_t *statusPtr)
{
	return lpd_wait_exact_child_with_retry(pid, statusPtr,
					       plp_waitpid_exact_callback, NULL);
}

int
lpd_child_read_start_time(pid_t child, unsigned long long *start_time)
{
	char path[64], record[LPD_CHILD_STAT_BUFFER_SIZE];
	int path_length, fd, operation_status = 0, operation_error = 0;
	int close_status, close_error;
	size_t used = 0;
	ssize_t count;

	if (child <= 1 || !start_time) {
		errno = EINVAL;
		return -1;
	}
	path_length = snprintf(path, sizeof(path), "/proc/%ld/stat", (long)child);
	if (path_length < 0 || path_length >= (int)sizeof(path)) {
		errno = ENAMETOOLONG;
		return -1;
	}
	fd = process_io_open_with_retry(path, O_RDONLY | O_CLOEXEC,
					process_io_system_open, NULL);
	if (fd < 0)
		return -1;

	while (used < sizeof(record) - 1U) {
		count = process_io_read(fd, record + used,
				       sizeof(record) - 1U - used);
		if (count < 0) {
			operation_status = -1;
			operation_error = errno ? errno : EIO;
			break;
		}
		if (count == 0)
			break;
		used += (size_t)count;
	}
	if (operation_status == 0 && used == 0) {
		operation_status = -1;
		operation_error = EPROTO;
	} else if (operation_status == 0 && used == sizeof(record) - 1U) {
		operation_status = -1;
		operation_error = EOVERFLOW;
	}

	close_status = close(fd);
	close_error = errno;
	if (process_io_finish_close(operation_status, operation_error,
				    close_status, close_error) != 0)
		return -1;
	return lpd_child_parse_proc_stat(record, used, child, start_time);
}

static int
lpd_child_record_is_current(const struct lpd_child_record *record)
{
	unsigned long long actual_start_time;
	int read_error;

	if (!record || record->pid <= 1 || record->start_time == 0ULL) {
		errno = EINVAL;
		return -1;
	}
	if (lpd_child_read_start_time(record->pid, &actual_start_time) != 0) {
		read_error = errno ? errno : EIO;
		return lpd_child_identity_classify(-1, read_error,
					  record->start_time, 0ULL);
	}
	return lpd_child_identity_classify(0, 0, record->start_time,
					   actual_start_time);
}

/* A successful fork child is owned here until its generation is recorded. */
static void
lpd_child_abort_untracked(pid_t child, int reason)
{
	plp_status_t status;
	pid_t waited;
	int saved_errno = reason > 0 ? reason : EIO;
	int kill_error = 0;

	if (kill(child, SIGKILL) != 0 && errno != ESRCH)
		kill_error = errno ? errno : EIO;
	waited = plp_waitpid_with_retry(child, &status);
	if (waited != child)
		DEBUG2("dofork: could not reap untracked child %d (errno %d)",
		       (int)child, errno);
	if (kill_error != 0)
		DEBUG2("dofork: could not terminate untracked child %d (errno %d)",
		       (int)child, kill_error);
	errno = saved_errno;
}

static int
lpd_child_signal_if_current(const struct lpd_child_record *record,
			    int signal_number, int process_group)
{
	int current = lpd_child_record_is_current(record);
	int result;

	if (current != 1)
		return current;
	if (process_group)
		result = killpg(record->pid, signal_number);
	else
		result = kill(record->pid, signal_number);
	if (result != 0 && errno != ESRCH)
		DEBUG2("Killchildren: signal %d to child %d failed (errno %d)",
		       signal_number, (int)record->pid, errno ? errno : EIO);
	return 1;
}

/* Revalidate before every signal so a stale record never reaches kill/killpg. */
int
lpd_child_signal_identity(pid_t child, unsigned long long start_time,
                          int signal_number)
{
	struct lpd_child_record record;
	int current, saved_errno;

	if (child <= 1 || start_time == 0ULL || signal_number < 0) {
		errno = EINVAL;
		return -1;
	}
	record.pid = child;
	record.start_time = start_time;
	current = lpd_child_record_is_current(&record);
	if (current != 1)
		return current;
	if (kill(child, signal_number) == 0)
		return 1;
	saved_errno = errno > 0 ? errno : EIO;
	errno = saved_errno;
	return saved_errno == ESRCH ? 0 : -1;
}

static int
lpd_child_signal_sequence(const struct lpd_child_record *record, int sig)
{
	static const int process_group[5] = { 1, 1, 0, 0, 0 };
	int signals[5], i, current;

	signals[0] = sig;
	signals[1] = SIGCONT;
	signals[2] = sig;
	signals[3] = SIGCONT;
	signals[4] = sig;
	for (i = 0; i < 5; ++i) {
		current = lpd_child_signal_if_current(record, signals[i],
						      process_group[i]);
		if (current != 1)
			return current;
	}
	return lpd_child_record_is_current(record);
}

static void
lpd_child_records_clear(void)
{
	int i;

	if (Process_list.list) {
		for (i = 0; i < Process_list.count; ++i) {
			free(Process_list.list[i]);
			Process_list.list[i] = 0;
		}
	}
	Process_list.count = 0;
}

#ifdef ORIGINAL_DEBUG//JY@1020
/***************************************************************************
 * Commentary:
 * When we fork a child, then we need to clean it up.
 * Note that the forking operation should either be to create
 * a subchild which will be in the process group, or one
 * that will be in the same process group
 *
 * We will keep a list of the children which will be in the new
 * process group.  When we exit, during cleanup,  we will
 * kill all of these off.  Note that we may have to dynamically allocate
 * memory to keep the list.
 *
 * Killchildren( signal ) - kill all children of this process
 ***************************************************************************/

void Dump_pinfo( char *title, struct line_list *p )
{
	int i, pid;
	struct lpd_child_record *record;
	LOGDEBUG("*** Dump_pinfo %s - count %d ***", title, p->count );
	for( i = 0; i < p->count; ++i ){
		record = (struct lpd_child_record *)p->list[i];
		pid = record ? (int)record->pid : 0;
		LOGDEBUG("  pid %d", pid );
	}
	LOGDEBUG("*** done ***");
}
#endif

int Countpid(void)
{
	int i, j, active, current;
	struct lpd_child_record *record;

#ifdef ORIGINAL_DEBUG//JY@1020
	if(DEBUGL4)Dump_pinfo("Countpid - before",&Process_list);
#endif
	for( i = j = active = 0; i < Process_list.count; ++i ){
		record = (struct lpd_child_record *)Process_list.list[i];
		if (!record)
			continue;
		current = lpd_child_record_is_current(record);
		if (current == 0) {
			free(record);
			continue;
		}
		if (current == 1) {
			DEBUG4("Countpid: child %d generation active", (int)record->pid);
			++active;
		} else {
			DEBUG2("Countpid: child %d identity unknown (errno %d)",
			       (int)record->pid, errno ? errno : EIO);
		}
		Process_list.list[j++] = (char *)record;
	}
	Process_list.count = j;
#ifdef ORIGINAL_DEBUG//JY@1020
	if(DEBUGL4)Dump_pinfo("Countpid - after", &Process_list);
#endif
	return active;
}

void Killchildren( int sig )
{
	int i, j, current;
	struct lpd_child_record *record;

	DEBUG2("Killchildren: pid %d, signal %s, count %d",
			(int)getpid(),Sigstr(sig), Process_list.count );
	for( i = j = 0; i < Process_list.count; ++i ){
		record = (struct lpd_child_record *)Process_list.list[i];
		if (!record)
			continue;
		DEBUG2("Killchildren: child pid %d, signal '%s'",
		       (int)record->pid, Sigstr(sig));
		current = lpd_child_signal_sequence(record, sig);
		if (current == 0) {
			free(record);
			continue;
		}
		if (current < 0)
			DEBUG2("Killchildren: child %d identity unknown; retaining record (errno %d)",
			       (int)record->pid, errno ? errno : EIO);
		else
			DEBUG4("Killchildren: child %d generation remains present",
			       (int)record->pid);
		Process_list.list[j++] = (char *)record;
	}
	Process_list.count = j;
#ifdef ORIGINAL_DEBUG//JY@1020
	if(DEBUGL2)Dump_pinfo("Killchildren - after",&Process_list);
#endif
}

/*
 * dofork: fork a process and set it up as a process group leader
 */

pid_t dofork( int new_process_group )
{
	pid_t pid;
	int i;
	char *s;
	struct lpd_child_record *record;
	unsigned long long start_time;
	int saved_errno;

	pid = fork();
	if( pid == 0 ){
		/* you MUST put the process in another process group;
		 * if you have a filter, and it does a 'killpg()' signal,
		 * if you do not have it in a separate group the effects
		 * are catastrophic.  Believe me on this one...
		 */

		if( new_process_group ){
#if defined(HAVE_SETSID)
		i =	setsid();
		s = "setsid()";
#else
# if defined(HAVE_SETPGID)
		i =	setpgid(0,getpid());
		s =	"setpgid(0,getpid())";
# else
#   if defined(HAVE_SETPGRP_0)
		i =	setpgrp(0,getpid());
		s =	"setpgrp(0,getpid())";
#   else
	    i =	setpgrp();
	    s =	"setpgrp()";
#   endif
# endif
#endif
		if( i < 0 ){
			LOGERR_DIE(LOG_ERR) "dofork: %s failed", s );
		}
#ifdef TIOCNOTTY
		/* BSD: non-zero process group id, so it cannot get control terminal */
		/* you MUST be able to turn off the control terminal this way */
		if ((i = open ("/dev/tty", O_RDWR, 0600 )) >= 0) {
			if( ioctl (i, TIOCNOTTY, (void *)0 ) < 0 ){
				LOGERR_DIE(LOG_ERR) "dofork: TIOCNOTTY failed" );
			}
			(void)close(i);
		}
#endif
		/* BSD: We have lost the controlling terminal at this point;
		 *  we are now the process group leader and cannot get one
		 *  unless we use the TIOCTTY ioctl call
		 * Solaris && SYSV: We have lost the controlling terminal at this point;
		 *  we are now the process group leader,
		 *  we may get control tty unless we open devices with
		 *	the O_NOCTTY flag;  if you do not have this open flag
		 *	you are in trouble.
		 * See: UNIX Network Programming, W. Richard Stevens,
		 *		 Section 2.6, Daemon Processes
		 *		Advanced Programming in the UNIX environment,
		 *		 W. Richard Stevens, Section 9.5
		 */
		}
		/* Release inherited child-generation records before dropping the list. */
		lpd_child_records_clear();
		Free_line_list( &Process_list );
		Clear_tempfile_list();

		/*
		 * We need to make sure that LPD forked processes do not have blocked
		 * signals.  The only two that I block are SIGCHLD and SIGUSR1.
		 * These,  unfortunately,  are precisely the ones that cause problems.
		 * Also,  SIGALRM is used,  but it is never blocked.
		 */
		if( Is_server ){
			plp_block_mask oblock; plp_unblock_all_signals( &oblock );
		}
	} else if( pid != -1 ){
		record = (struct lpd_child_record *)malloc(sizeof(*record));
		if (!record) {
			lpd_child_abort_untracked(pid, ENOMEM);
			return -1;
		}
		if (lpd_child_read_start_time(pid, &start_time) != 0) {
			saved_errno = errno ? errno : EIO;
			free(record);
			lpd_child_abort_untracked(pid, saved_errno);
			return -1;
		}
		record->pid = pid;
		record->start_time = start_time;
		Check_max(&Process_list,1);
		Process_list.list[Process_list.count++] = (char *)record;
	}
	return( pid );
}
/*
 * routines to call on exit
 */

plp_signal_t cleanup_USR1 (int passed_signal)
{
	DEBUG4("cleanup_USR1: signal %s, Errorcode %d", Sigstr(passed_signal), Errorcode);
	cleanup(SIGUSR1);
}
plp_signal_t cleanup_HUP (int passed_signal)
{
	DEBUG4("cleanup_HUP: signal %s, Errorcode %d", Sigstr(passed_signal), Errorcode);
	cleanup(SIGHUP);
}
plp_signal_t cleanup_INT (int passed_signal)
{
	DEBUG4("cleanup_INT: signal %s, Errorcode %d", Sigstr(passed_signal), Errorcode);
	cleanup(SIGINT);
}
plp_signal_t cleanup_QUIT (int passed_signal)
{
	DEBUG4("cleanup_QUIT: signal %s, Errorcode %d", Sigstr(passed_signal), Errorcode);
	cleanup(SIGQUIT);
}
plp_signal_t cleanup_TERM (int passed_signal)
{
	DEBUG4("cleanup_TERM: signal %s, Errorcode %d", Sigstr(passed_signal), Errorcode);
	cleanup(SIGTERM);
}

void Max_open( int fd )
{
	if( fd > 0 ){
#if 0
		if( fd > Max_fd+10 ){
			FATAL(LOG_ERR) "Max_open: fd %d and old Max_fd %d", fd, Max_fd);
		}
#endif
		if( fd > Max_fd ) Max_fd = fd;
	}
}

plp_signal_t cleanup (int passed_signal)
{
	plp_block_mask oblock;
	int i;
	int signalv = passed_signal;

	plp_block_all_signals( &oblock ); /**/

	DEBUG2("cleanup: signal %s, Errorcode %d",
		Sigstr(passed_signal), Errorcode );
#if defined(__CYGWIN__)
	if( getpid() == Server_pid ) {
		char *path = safestrdup3( Lockfile_DYN,".", Lpd_port_DYN, __FILE__, __LINE__ );
        unlink(path);
		if( path ) free(path); path = 0;
	}
#endif

	/* shut down all logging stuff */
	Doing_cleanup = 1;
	/* first we try to close all the output ports */
	for( i = 3; i < Max_fd; ++i ){
#ifdef DMALLOC
		extern int _dmalloc_outfile_fd;
		if( i == _dmalloc_outfile_fd ) continue;
#endif
		close(i);
	}

	Remove_tempfiles();
	/* then we do exit cleanup */

	if( passed_signal == 0 ){
		signalv = SIGINT;
	} else if( passed_signal == SIGUSR1 ){
		passed_signal = 0;
		signalv = SIGINT;
		Errorcode = 0;
	}

	/* kill children of this process */
	Killchildren( signalv );
	Killchildren( SIGINT );
	Killchildren( SIGHUP );
	Killchildren( SIGQUIT );
	lpd_child_records_clear();
	DEBUG1("cleanup: done, exit(%d)", Errorcode);

	if( Errorcode == 0 ){
		Errorcode = passed_signal;
	}

	Dump_unfreed_mem("**** cleanup");

	exit(Errorcode);
}

void Dump_unfreed_mem(char *title)
{
	char buffer[SMALLBUFFER];
	buffer[0] = 0;
	SNPRINTF(buffer,sizeof(buffer))"*** Dump_unfreed_mem: %s, pid %d\n",
		title, getpid() );
#if defined(DMALLOC)
	{
	extern int _dmalloc_outfile_fd;
	extern char *_dmalloc_logpath;

	if( _dmalloc_logpath && _dmalloc_outfile_fd < 0 ){
		_dmalloc_outfile_fd = open( _dmalloc_logpath,  O_WRONLY | O_CREAT | O_TRUNC, 0666);
		Max_open( _dmalloc_outfile_fd );
	}
	SNPRINTF(buffer,sizeof(buffer))"*** Dump_unfreed_mem: %s, pid %d\n",
		title, getpid() );
	Write_fd_str(_dmalloc_outfile_fd, buffer );
	if(Outbuf) free(Outbuf); Outbuf = 0;
	if(Inbuf) free(Inbuf); Inbuf = 0;
	Clear_tempfile_list();
	{
		struct line_list **l;
		for( l = Allocs; *l; ++l ) Free_line_list(*l);
	}
	Process_list.count = 0;
	Free_line_list(&Process_list);
	Clear_all_host_information();
    Clear_var_list( Pc_var_list, 0 );
    Clear_var_list( DYN_var_list, 0 );
	dmalloc_log_unfreed();
	Write_fd_str(_dmalloc_outfile_fd, "***\n" );
	exit(Errorcode);
	}
#endif
}
