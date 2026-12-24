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
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <signal.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <sys/time.h>
#include <sys/wait.h>
#include <sys/socket.h>
#include <sys/ioctl.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <errno.h>
#include <linux/lp.h>
#include <fcntl.h>
#include "wlancom.h"
#include "lp_asus.h"
#include "syslog.h"
#include "lp.h"
#include "child.h"
#include <process_inventory.h>
#include <process_pidfile.h>
#include "lpd_pidfile_policy.h"
#include "lpd_select_error_policy.h"
#include "lpd_read_length_policy.h"
#include <process_io_retry_policy.h>
#include "lpd_child_reap_policy.h"
#include "lpd_fork_failure_policy.h"
#include "lpd_socket_send_policy.h"
#include "lpd_printer_io_policy.h"
#include "lpd_printer_fd_policy.h"
#include "lpd_busy_request_policy.h"
#include "lpd_printer_lock_policy.h"
#include "lpd_printer_reservation_policy.h"
#include "lpd_queue_name_policy.h"
#include "lpd_status_file_policy.h"

#include <bin_sem_asus.h>
#include <nvram_linux.h>
#include <netinet/tcp.h>

/* Signal handlers must not read the ordinary int in LPT_STATUS. */
static volatile sig_atomic_t lpd_signal_worker_pid;
typedef char lpd_pid_fits_sig_atomic[
    sizeof(pid_t) <= sizeof(sig_atomic_t) ? 1 : -1];


static ssize_t
lpd_system_send(int fd, const void *buffer, size_t length, void *context)
{
    (void)context;
    return lpd_socket_send_no_sigpipe(fd, buffer, length);
}

static ssize_t
lpd_system_write(int fd, const void *buffer, size_t length, void *context)
{
    (void)context;
    return write(fd, buffer, length);
}

static int
lpd_system_printer_status(int fd, int *status, void *context)
{
    (void)context;
    return ioctl(fd, LPGETSTATUS, status);
}

static int
lpd_nvram_set_printer_busy(int busy_value, void *context)
{
    (void)context;
    return nvram_set_int_temp("MFP_busy", busy_value);
}

static int
lpd_nvram_set_printer_owner(const char *owner, void *context)
{
    (void)context;
    return nvram_set_temp("u2ec_busyip", owner);
}

/*Lisa*/
#include	<stdlib.h>
#include	<getopt.h>
#include	<ctype.h>
#include	<fcntl.h>
#include	<netdb.h>
#include	<syslog.h>
#include	<sys/resource.h>
#include	<sys/stat.h>
#define		BASEPORT	9100
#ifdef 		DEBUG
#define		PRINT(...)
#else
#define		PRINT	printf
#endif
/*#define 	Raw_Printing_with_ASUS*/
#define 	LOGOPTS		(LOG_PERROR|LOG_PID|LOG_LPR|LOG_ERR)

/* 2004/09/10, added by Joey 
 * The printer server desing 
 * Remote Port/LPR/Raw
 * 1. fork() for one printing job at the same time.
 * 2. the nack is processed in parent process.
 * 3. busyflag is used globally in parent proces
 * 4. lptstatus.busy is used between parent and child
 */

//JY
//#define MAX(a, b) ((a) > (b) ? (a) : (b))//JY1112


extern int          errno;


#ifdef LPR_with_ASUS//JY1112
#define PNT_SVR_PORT_ASUS    3838
#endif
#define PNT_SVR_PORT_LPR 515
#define PRINT printf

#define UCHAR unsigned char

static FILE *lpd_open_status_file(const char *directory, const char *leaf)
{
	int fd, saved_errno;
	FILE *stream;

	fd = lpd_status_file_open(directory, leaf, 0644);
	if (fd < 0)
		return NULL;
	stream = fdopen(fd, "w");
	if (stream == NULL) {
		saved_errno = errno ? errno : EIO;
		(void)close(fd);
		errno = saved_errno;
	}
	return stream;
}




int processReq(int sockfd, int reject_busy); //Process the request from the client side
int closesocket(int sockfd); 
void sig_child(int sig);    //signal handler to the dead of child process
void sig_cleanup(int sig); 
void sig_remove(int sig);//JY1110 
//void checkstatus_usb_par();//JY1110
int waitsock(int sockfd , int sec , int usec);  //wait to socket until timeout
void reset_printer(int sec);
int check_par_usb_prn();//JY: 20031104 change to int from void
DWORD RECV(int sockfd , PBYTE pRcvbuf , DWORD dwlen , DWORD timeout);

int  fdPRN = -1; //File descriptor of the printer port

/* Error paths must reset and release a printer port acquired by this request. */
static void lpd_reset_close_printer_port(void)
{
    if (fdPRN < 0)
        return;
    reset_printer(10);
    (void)close(fdPRN);
    fdPRN = -1;
}

/* A failed client response is a failed request, not a successful printer operation. */
static int
lpd_send_client_response(int sockfd, const void *buffer, size_t length,
                         char **request_buffer, char *printer_opened)
{
    int saved_errno;

    if (lpd_send_all_with_retry(sockfd, buffer, length,
                                lpd_system_send, NULL) == 0)
        return 0;

    saved_errno = errno != 0 ? errno : EIO;
    if (request_buffer != NULL && *request_buffer != NULL) {
        free(*request_buffer);
        *request_buffer = NULL;
    }
    (void)closesocket(sockfd);
    if (printer_opened != NULL && *printer_opened == TRUE) {
        lpd_reset_close_printer_port();
        *printer_opened = FALSE;
    }
    errno = saved_errno;
    return -1;
}

char g_useUsb = TRUE;
char busy = FALSE;

/* No worker exists to emit SIGCHLD after a failed fork. Roll back the
 * printer reservation and release the accepted client before continuing. */
static void
lpd_rollback_failed_fork(void *context)
{
    int *client_fd = (int *)context;
    int lock = file_lock("printer");

    if (!lpd_printer_lock_is_held(lock)) {
        syslog(LOG_ERR, "cannot lock printer state after failed LPD fork: %m");
    } else {
        lptstatus.busy = FALSE;
        lptstatus.pid = 0;
        lpd_signal_worker_pid = 0;
        lptstatus.start_time = 0ULL;
        lptstatus.addr[0] = 0;
        busy = FALSE;
        nvram_set_int_temp("MFP_busy", 0);
        nvram_set_temp("u2ec_busyip", "");
        file_unlock(lock);
    }

    if (client_fd != NULL && *client_fd >= 0) {
        (void)close(*client_fd);
        *client_fd = -1;
    }
} //Add by Lisa
void check_prn_status(char *status_prn, char *cliadd_prn); //Added by Jiahao
void processReq_Raw(int fd); //Added by Jiahao

static volatile sig_atomic_t lpd_sigchld_pending;
static volatile sig_atomic_t lpd_sigusr2_pending;
static volatile sig_atomic_t lpd_worker_fork_pending;

/*
 * waitpid() releases a PID for reuse before returning. Keep SIGUSR2 blocked
 * from the reap until the callback has detached that PID from lptstatus, so
 * sig_remove() cannot signal a newly allocated process with the old number.
 */
struct lpd_sigusr2_reap_guard {
    sigset_t previous_set;
    int blocked;
};

static int
lpd_restore_sigusr2_reap_guard(struct lpd_sigusr2_reap_guard *guard)
{
    if (guard == NULL || !guard->blocked)
        return 0;
    if (sigprocmask(SIG_SETMASK, &guard->previous_set, NULL) < 0)
        return -1;
    guard->blocked = 0;
    return 0;
}

static pid_t lpd_waitpid_system(pid_t child, int *status, int options,
                                void *context)
{
    struct lpd_sigusr2_reap_guard *guard =
        (struct lpd_sigusr2_reap_guard *)context;
    sigset_t remove_set;
    pid_t reaped;
    int saved_errno;

    if (guard == NULL) {
        errno = EINVAL;
        return -1;
    }
    if (guard->blocked) {
        errno = EBUSY;
        return -1;
    }
    if (sigemptyset(&remove_set) < 0 || sigaddset(&remove_set, SIGUSR2) < 0)
        return -1;
    if (sigprocmask(SIG_BLOCK, &remove_set, &guard->previous_set) < 0)
        return -1;
    guard->blocked = 1;

    reaped = waitpid(child, status, options);
    saved_errno = errno;
    if (reaped > 0 && lpd_child_registry_retire_reaped(reaped) < 0) {
        int retire_errno = errno ? errno : EIO;
        syslog(LOG_ERR,
               "cannot retire reaped LPD child %d from process registry: %d",
               (int)reaped, retire_errno);
    }
    if (reaped <= 0) {
        if (lpd_restore_sigusr2_reap_guard(guard) < 0)
            return -1;
    }
    errno = saved_errno;
    return reaped;
}

static void lpd_record_reaped_child(pid_t child, int status, void *context)
{
    struct lpd_sigusr2_reap_guard *guard =
        (struct lpd_sigusr2_reap_guard *)context;
    FILE *statusFp;
    unsigned int remaining = 10;
    int owner_detached;

    (void)status;
    owner_detached = lpd_reap_owner_pid_detach(child, &lptstatus.pid);
    if (owner_detached > 0) {
        lptstatus.start_time = 0ULL;
        lpd_signal_worker_pid = 0;
    } else if (owner_detached < 0 && lptstatus.pid == child) {
        /* waitpid already released this PID; never restore SIGUSR2 with it live. */
        lptstatus.pid = 0;
        lptstatus.start_time = 0ULL;
        lpd_signal_worker_pid = 0;
    }
    if (lpd_restore_sigusr2_reap_guard(guard) < 0)
        syslog(LOG_ERR, "cannot restore SIGUSR2 mask after LPD child reap: %m");
    if (owner_detached < 0) {
        syslog(LOG_ERR, "cannot detach reaped LPD child PID safely: %m");
        return;
    }
    if (owner_detached == 0)
        return;

    statusFp = lpd_open_status_file("/var/state/parport", "svr_status");
    if (statusFp == NULL) {
        syslog(LOG_ERR, "cannot open printer session status file safely: %m");
    } else {
        int status_failed = fprintf(statusFp, "PRN_CLIENT=\"\"\n") < 0;
        if (fclose(statusFp) < 0)
            status_failed = 1;
        if (status_failed)
            syslog(LOG_ERR, "cannot publish printer session status file: %m");
    }

    /* Keep the historical grace; retry sleep if another signal interrupts it. */
    while (remaining > 0)
        remaining = sleep(remaining);

    lptstatus.busy = FALSE;
    check_prn_status(ONLINE, "");
}

static void lpd_reap_children_in_process_context(void)
{
    struct lpd_sigusr2_reap_guard guard;
    unsigned int reaped_count = 0;
    int reap_result;

    guard.blocked = 0;
    reap_result = lpd_reap_children_with_retry(lpd_waitpid_system,
                                                lpd_record_reaped_child,
                                                &guard, &reaped_count);
    if (lpd_restore_sigusr2_reap_guard(&guard) < 0)
        syslog(LOG_ERR, "cannot restore SIGUSR2 mask after LPD reap loop: %m");
    if (reap_result < 0) {
        if (errno == EINTR)
            lpd_sigchld_pending = 1;
        else
            syslog(LOG_ERR, "lpd waitpid child reap failed: %m");
    }
}

static int lpd_take_sigchld_pending(void)
{
    sigset_t child_set;
    sigset_t previous_set;
    int pending;

    sigemptyset(&child_set);
    sigaddset(&child_set, SIGCHLD);
    if (sigprocmask(SIG_BLOCK, &child_set, &previous_set) < 0)
        return 0;
    pending = lpd_sigchld_pending != 0;
    lpd_sigchld_pending = 0;
    if (sigprocmask(SIG_SETMASK, &previous_set, NULL) < 0) {
        lpd_sigchld_pending = 1;
        return 0;
    }
    return pending;
}

static void lpd_process_pending_children(void)
{
    if (lpd_take_sigchld_pending())
        lpd_reap_children_in_process_context();
}

/* Take the SIGUSR2 latch atomically with respect to its async handler. */
static int lpd_take_sigusr2_pending(void)
{
    sigset_t remove_set;
    sigset_t previous_set;
    int pending;

    if (sigemptyset(&remove_set) < 0 ||
        sigaddset(&remove_set, SIGUSR2) < 0)
        return 0;
    if (sigprocmask(SIG_BLOCK, &remove_set, &previous_set) < 0)
        return 0;

    pending = lpd_sigusr2_pending != 0;
    lpd_sigusr2_pending = 0;
    if (sigprocmask(SIG_SETMASK, &previous_set, NULL) < 0) {
        lpd_sigusr2_pending = 1;
        return 0;
    }
    return pending;
}

/* Run after the worker PID/start_time publication and after pending reaps. */
static void lpd_process_pending_remove(void)
{
    pid_t child;
    unsigned long long start_time;
    int decision;

    if (!lpd_take_sigusr2_pending())
        return;

    child = (pid_t)lptstatus.pid;
    start_time = lptstatus.start_time;
    decision = lpd_child_remove_signal_decision(1, child, start_time);
    if (decision == 0)
        return;
    if (decision < 0) {
        syslog(LOG_ERR, "cannot validate deferred LPD removal target: %m");
        return;
    }
    if (lpd_child_signal_identity(child, start_time, SIGKILL) < 0 &&
        errno != ESRCH)
        syslog(LOG_ERR, "cannot safely cancel LPD worker %d: %m", (int)child);
}

static int update_pidfile(void)
{
	return process_pidfile_write("/var/run/lpdparent.pid", "lpd");
}


static int read_lpd_pidfile_legacy(pid_t *pid)
{
	char buffer[32];
	struct stat st;
	size_t used = 0;
	int fd;
	int saved_errno;

	fd = open("/var/run/lpdparent.pid", O_RDONLY | O_NOFOLLOW | O_NONBLOCK | O_CLOEXEC);
	if (fd < 0)
		return errno == ENOENT ? 0 : -1;
	if (fstat(fd, &st) != 0)
		goto failed;
	if (!S_ISREG(st.st_mode) || st.st_uid != (uid_t)0 ||
	    st.st_nlink != 1 || (st.st_mode & 022) != 0) {
		errno = EPERM;
		goto failed;
	}

	/* Propagate the shared EINTR budget; never restart it in an outer loop. */
	if (lpd_pidfile_read_legacy_bounded(fd, buffer, sizeof(buffer) - 1,
	                                    &used, process_io_system_read,
	                                    NULL) < 0) {
		saved_errno = errno;
		(void)close(fd);
		errno = saved_errno;
		return -1;
	}
	if (close(fd) < 0)
		return -1;
	if (lpd_pidfile_parse(buffer, used, pid) != 0)
		return -1;
	return 1;

failed:
	saved_errno = errno ? errno : EIO;
	(void)close(fd);
	errno = saved_errno;
	return -1;
}


static int read_lpd_pidfile(pid_t *pid)
{
	struct process_identity identity;
	enum process_presence state;

	state = process_pidfile_read_identity("/var/run/lpdparent.pid", "lpd",
					      &identity);
	if (state == PROCESS_PRESENCE_RUNNING) {
		*pid = identity.pid;
		return 1;
	}
	if (state == PROCESS_PRESENCE_ABSENT)
		return 0;

	/* Older firmware wrote PID-only records. Fall back only for the strict
	 * parser's EINVAL format mismatch; unsafe files and procfs UNKNOWN remain
	 * fail-closed and must never reach the legacy reader. */
	if (errno != EINVAL)
		return -1;
	return read_lpd_pidfile_legacy(pid);
}

static int lpd_pid_is_running(pid_t pid)
{
	struct process_snapshot snapshot;
	enum process_presence state;
	size_t i;

	/* A reused stale PID may already belong to this new lpd instance. */
	if (pid == getpid())
		return 0;

	state = process_inventory_scan("lpd", &snapshot);
	if (state == PROCESS_PRESENCE_UNKNOWN)
		return -1;
	for (i = 0; i < snapshot.count; i++) {
		if (snapshot.items[i].pid != pid)
			continue;
		state = process_identity_validate("lpd", &snapshot.items[i]);
		process_snapshot_release(&snapshot);
		if (state == PROCESS_PRESENCE_RUNNING)
			return 1;
		if (state == PROCESS_PRESENCE_UNKNOWN)
			return -1;
		return 0;
	}
	process_snapshot_release(&snapshot);
	return 0;
}

/*
 * logmessage
 *
 */
void logmessage(char *logheader, char *fmt, ...)
{
  va_list args;
  char buf[512];

  va_start(args, fmt);

  vsnprintf(buf, sizeof(buf), fmt, args);
  openlog(logheader, 0, 0);
  syslog(0, buf);
  closelog();
  va_end(args);
}



int main(int argc, char *argv[])
{
    int                 sockfd , clisockfd;
    unsigned int        clilen;
    int                 childpid;
    struct sockaddr_in  serv_addr,cli_addr;
    int err_select;//JY1113

#ifdef LPR_with_ASUS//JY1112
    int 		LPRflag = 0;
    fd_set		rfds, afds;
    int			nfds;
    int			sockfd_ASUS;
    unsigned int        clilen_ASUS;
    int                 childpid_ASUS;
    struct sockaddr_in  serv_addr_ASUS,cli_addr_ASUS;
#endif
#ifdef Raw_Printing_with_ASUS  //Lisa
	int		netfd, fd, clientlen, one = 1;
	struct sockaddr_in	netaddr, client;
#endif
	int lock;
	pid_t pid;
	int pidfile_state;
	int existing_state;
	int reservation_rollback_error;
	int reservation_errno;
	const char *busy_ip;
    struct timeval select_timeout;

	/* Descriptor zero is valid; keep -1 as the unopened sentinel. */
	fd_print = -1;
	pidfile_state = read_lpd_pidfile(&pid);
	if (pidfile_state < 0) {
		syslog(LOG_ERR, "cannot read lpd pid file safely: %m");
		exit(1);
	}
	if (pidfile_state > 0) {
		existing_state = lpd_pid_is_running(pid);
		if (existing_state < 0) {
			syslog(LOG_ERR, "cannot validate existing lpd process safely");
			exit(1);
		}
		if (existing_state > 0) {
			syslog(LOGOPTS, "another lpd daemon exists!!\n");
			exit(0);
		}
	}


    //Initial the server the not busy
    lptstatus.busy = FALSE;

    sigset_t sigs_to_catch;
    sigemptyset(&sigs_to_catch);
    sigaddset(&sigs_to_catch, SIGCHLD);
    sigaddset(&sigs_to_catch, SIGINT);
    sigaddset(&sigs_to_catch, SIGQUIT);
    sigaddset(&sigs_to_catch, SIGKILL);
    sigaddset(&sigs_to_catch, SIGUSR2);
    sigprocmask(SIG_UNBLOCK, &sigs_to_catch, NULL);

    //Setup the signal handler
    signal(SIGCHLD, sig_child); 
    signal(SIGINT, sig_cleanup); 
    signal(SIGQUIT, sig_cleanup); 
    signal(SIGKILL, sig_cleanup);
    signal(SIGUSR2, sig_remove);//JY1110 
    
    if((sockfd = socket(AF_INET,SOCK_STREAM,0)) < 0 )
    {
        syslog(LOGOPTS, "can't open stream socket: %m");
        exit(1);
    }
    
    bzero((char *)&serv_addr , sizeof(serv_addr));
    serv_addr.sin_family        = AF_INET;
    serv_addr.sin_addr.s_addr   = htonl(INADDR_ANY);
    serv_addr.sin_port          = htons(PNT_SVR_PORT_LPR);

    
    if(bind(sockfd,(struct sockaddr *)&serv_addr , sizeof(serv_addr)) < 0 )
    {
        syslog(LOGOPTS, "can't bind socket with port %d: %m", PNT_SVR_PORT_LPR);
        exit(1);
    }

	/* The bound LPR port is the singleton lock; publish only after it is held. */
	if (update_pidfile() < 0) {
		syslog(LOG_ERR, "cannot publish lpd pid file: %m");
		exit(1);
	}
    /*JY1111*/
    int windowsize=2920;
    setsockopt(sockfd, SOL_SOCKET, SO_RCVBUF, (char *)&windowsize, sizeof(windowsize));
    int no_delay=1;
    setsockopt(sockfd, IPPROTO_TCP, TCP_NODELAY, &no_delay, sizeof(no_delay));	// by Jiahao. 20080808.

    if (listen(sockfd, 15) < 0) {
        syslog(LOGOPTS, "can't listen on LPR port %d: %m", PNT_SVR_PORT_LPR);
        unlink("/var/run/lpdparent.pid");
        exit(1);
    }

#ifdef Raw_Printing_with_ASUS //Lisa
	if ((netfd = socket(AF_INET, SOCK_STREAM, IPPROTO_IP)) < 0)
	{
		syslog(LOGOPTS, "cannot open stream socket for raw printing: %m\n");
		(void)unlink("/var/run/lpdparent.pid");
		exit(1);
	}
	if (setsockopt(netfd, SOL_SOCKET, SO_REUSEADDR, &one, sizeof(one)) < 0)
	{
		syslog(LOGOPTS, "cannot setsocketopt for raw printing: %m\n");
		(void)unlink("/var/run/lpdparent.pid");
		exit(1);
	}
	netaddr.sin_family = AF_INET;
	netaddr.sin_port = htons(BASEPORT);
	netaddr.sin_addr.s_addr = htonl(INADDR_ANY);
	memset(netaddr.sin_zero, 0, sizeof(netaddr.sin_zero));
	if (bind(netfd, (struct sockaddr*) &netaddr, sizeof(netaddr)) < 0)
	{
		syslog(LOGOPTS, "cannot bind socket with port %d for raw printing: %m\n", BASEPORT);
		(void)unlink("/var/run/lpdparent.pid");
		exit(1);
	}
	if (listen(netfd, 5) < 0)
	{
		syslog(LOGOPTS, "cannot listen socket for raw printing: %m\n");
		(void)unlink("/var/run/lpdparent.pid");
		exit(1);
	}
	if (netfd >= FD_SETSIZE) {
		errno = EINVAL;
		syslog(LOGOPTS, "raw print socket fd %d exceeds select limit %d",
		       netfd, FD_SETSIZE);
		(void)unlink("/var/run/lpdparent.pid");
		exit(1);
	}
	//clientlen = sizeof(client);
	//memset(&client, 0, sizeof(client));
#endif

#ifdef LPR_with_ASUS//JY1112
	if((sockfd_ASUS = socket(AF_INET,SOCK_STREAM,0)) < 0 )
	{
	        syslog(LOG_ERR, "can't open stream socket for LPR: %m");
	        (void)unlink("/var/run/lpdparent.pid");
	        exit(1);
	}
    	bzero((char *)&serv_addr_ASUS , sizeof(serv_addr_ASUS));
    	serv_addr_ASUS.sin_family        = AF_INET;
    	serv_addr_ASUS.sin_addr.s_addr   = htonl(INADDR_ANY);
    	serv_addr_ASUS.sin_port          = htons(PNT_SVR_PORT_ASUS);

    	if(bind(sockfd_ASUS,(struct sockaddr *)&serv_addr_ASUS , sizeof(serv_addr_ASUS)) < 0 )
    	{
		syslog(LOG_ERR, "can't bind socket for LPR: %m");
		(void)unlink("/var/run/lpdparent.pid");
		exit(1);
   	}

    	setsockopt(sockfd_ASUS, SOL_SOCKET, SO_RCVBUF, (char *)&windowsize, sizeof(windowsize));

    	if (listen(sockfd_ASUS, 15) < 0) {

    	    syslog(LOG_ERR, "can't listen on ASUS LPR port %d: %m",

    	           PNT_SVR_PORT_ASUS);

    	    (void)unlink("/var/run/lpdparent.pid");

    	    exit(1);

    	}
    
    	/*set the fds; FD_SET has no bounds check on common libc implementations. */
	if (sockfd < 0 || sockfd >= FD_SETSIZE ||
	    sockfd_ASUS < 0 || sockfd_ASUS >= FD_SETSIZE) {
		errno = EINVAL;
		syslog(LOG_ERR, "LPR listener fd exceeds select limit %d", FD_SETSIZE);
		(void)unlink("/var/run/lpdparent.pid");
		exit(1);
	}
	nfds = MAX(sockfd, sockfd_ASUS);
#ifdef Raw_Printing_with_ASUS
	nfds = MAX(nfds, netfd);
#endif
	FD_ZERO(&afds);
#endif
    
    while(TRUE)
    {
        lpd_process_pending_children();
        lpd_process_pending_remove();
	//if (busy) syslog(LOG_NOTICE, "busying %d %d\n", lptstatus.busy, busy);

	lock = file_lock("printer");				// by Jiahao for U2EC. 20080808.
	if (lpd_printer_lock_is_held(lock)) {
		if (lptstatus.busy==FALSE && nvram_invmatch("MFP_busy", "2"))
		{
			busy=FALSE;
			nvram_set_int_temp("MFP_busy", 0);

			nvram_set_temp("u2ec_busyip", "");
		}
		file_unlock(lock);
	}

#ifdef Raw_Printing_with_ASUS //Lisa
	FD_SET(netfd, &afds);
#endif
#ifdef LPR_with_ASUS//JY1112
	FD_SET(sockfd, &afds);
	FD_SET(sockfd_ASUS, &afds);
	memcpy(&rfds, &afds, sizeof(rfds));

        select_timeout.tv_sec = 1;
        select_timeout.tv_usec = 0;
	err_select = select(nfds+1, &rfds, (fd_set *)0, (fd_set *)0,
			    &select_timeout);
	if (err_select < 0) {
		int select_errno = errno;

		if (lpd_select_error_should_retry(err_select, select_errno))
			continue;

		/* A broken listener descriptor cannot be recovered by retrying. */
		errno = select_errno;
		syslog(LOG_ERR, "LPD listener select failed; terminating daemon: %m");
		exit(1);
	}
        if (err_select == 0)
            continue;
#endif
        clilen = sizeof(cli_addr);

	if(FD_ISSET(sockfd_ASUS, &rfds))
	{
		LPRflag = 0;
		clisockfd   = accept(sockfd_ASUS,(struct sockaddr *)&cli_addr, &clilen);
	}
#ifdef LPR_with_ASUS//JY1112 
	else if(FD_ISSET(sockfd, &rfds))
	{
		LPRflag = 1;
		clisockfd   = accept(sockfd,(struct sockaddr *)&cli_addr, &clilen);
	}
#endif
#ifdef Raw_Printing_with_ASUS //Lisa
//	else if(FD_ISSET(netfd, &rfds) && busy==FALSE)
	else if(FD_ISSET(netfd, &rfds))
	{
		lock = file_lock("printer");	// by Jiahao for U2EC. 20080808.
		if (!lpd_printer_lock_is_held(lock)) {
			syslog(LOG_ERR, "cannot lock printer state for raw client admission: %m");
			sleep(1);
			continue;
		}
		if (nvram_match("MFP_busy", "0"))
		{
			file_unlock(lock);
			LPRflag = 2;
			clisockfd = accept(netfd, (struct sockaddr*) &cli_addr, &clilen);
		}
		else
		{
			file_unlock(lock);
			sleep(2);
			continue;
		}
	}
#endif
	else
        {
		//syslog(LOG_NOTICE, "No select\n");
		sleep(2);
		continue;
	}

	if(clisockfd < 0)
        {
	     //syslog(LOG_NOTICE, "LPD error: No clisockfd %d\n", LPRflag);
             continue;
        }

	strcpy(clientaddr , inet_ntoa(cli_addr.sin_addr));

	lock = file_lock("printer");
	if (!lpd_printer_lock_is_held(lock)) {
		syslog(LOG_ERR, "cannot lock printer state for LPD worker admission: %m");
		(void)close(clisockfd);
		continue;
	}
//	if (busy!=FALSE)	/* 2004/09/10 by Joey, process nack in parent for LPR and Remote Prot */
	if (nvram_invmatch("MFP_busy", "0"))		// by Jiahao for U2EC. 20080808.
	{
		file_unlock(lock);
		//syslog(LOG_NOTICE, "Printing others 1 %d %d\n", LPRflag, clisockfd);
		if (LPRflag==0) processReq(clisockfd, 1);
		else if (LPRflag==1) processReq_LPR(clisockfd, 0);
		//syslog(LOG_NOTICE, "Printing others %d %d\n", LPRflag, clisockfd);
		close(clisockfd);
		// For Raw printing, don't resonse to client while busy
		sleep(5);
		continue;
	}

	if (nvram_match("lan_ipaddr_t", ""))
		busy_ip = nvram_safe_get("lan_ipaddr");
	else
		busy_ip = nvram_safe_get("lan_ipaddr_t");

	lpd_worker_fork_pending = 1;
	reservation_rollback_error = 0;
	if (lpd_printer_reservation_publish(lpd_nvram_set_printer_busy,
	                                    lpd_nvram_set_printer_owner,
	                                    busy_ip, NULL,
	                                    &reservation_rollback_error) < 0) {
		lpd_worker_fork_pending = 0;
		lpd_sigusr2_pending = 0;
		reservation_errno = errno != 0 ? errno : EIO;
		if (reservation_rollback_error != 0)
			syslog(LOG_ERR,
			       "cannot fully roll back failed LPD printer reservation: %s",
			       strerror(reservation_rollback_error));
		errno = reservation_errno;
		syslog(LOG_ERR, "cannot publish LPD printer busy state: %m");
		file_unlock(lock);
		(void)close(clisockfd);
		continue;
	}

	file_unlock(lock);

        childpid = fork();
        if (lpd_handle_fork_result((pid_t)childpid,
                                   lpd_rollback_failed_fork,
                                   &clisockfd) < 0) {
            lpd_worker_fork_pending = 0;
            lpd_sigusr2_pending = 0;
            syslog(LOG_ERR, "cannot fork LPD worker: %m");
            continue;
        }
        if (childpid == 0) 
        {
            /* The signal latch belongs to the parent that owns lptstatus. */
            lpd_worker_fork_pending = 0;
            lpd_sigusr2_pending = 0;
		//syslog(LOG_NOTICE, "Printing %d\n", LPRflag);

		if(LPRflag==0) processReq(clisockfd, 0); 
#ifdef LPR_with_ASUS//JY1114 
		else if(LPRflag==1) processReq_LPR(clisockfd, 1);
#endif
#ifdef Raw_Printing_with_ASUS //Lisa
		else if(LPRflag == 2) processReq_Raw(clisockfd);
#endif
		close(sockfd);
		close(sockfd_ASUS);
#ifdef Raw_Printing_with_ASUS
		close(netfd);
#endif
        	exit(0);
        }
              
	//syslog(0, "Printing Process %d %d %d\n", busy, lptstatus.busy, childpid);

        //parents process goes on here
        //remark PRINT("fork -- childpid %d\n",childpid);

	if(lptstatus.busy == FALSE)
	{
		lptstatus.busy = TRUE;
//		busy = TRUE;				// remarked by Jiahao for U2EC. 20080808.
		strcpy(lptstatus.addr , inet_ntoa(cli_addr.sin_addr));
		lptstatus.pid = childpid;
		lptstatus.start_time = 0ULL;
		if (lpd_child_read_start_time(childpid, &lptstatus.start_time) < 0) {
			int identity_errno = errno > 0 ? errno : EIO;
			int kill_result;
			int kill_errno = 0;

			lptstatus.start_time = 0ULL;
			/*
			 * This direct child is still our unreaped child: SIGCHLD only
			 * latches work, and this parent has not called waitpid() for it.
			 * Its PID therefore cannot have been released and reused here.
			 */
			kill_result = kill(childpid, SIGKILL);
			if (kill_result < 0)
				kill_errno = errno > 0 ? errno : EIO;
			if (lpd_untracked_child_kill_result(childpid, kill_result,
							    kill_errno) < 0) {
				int termination_errno = errno;

				syslog(LOG_CRIT,
				       "cannot capture LPD worker PID generation %d (%s) "
				       "or terminate untracked child (%s)",
				       (int)childpid, strerror(identity_errno),
				       strerror(termination_errno));
			} else if (kill_result == 0) {
				syslog(LOG_ERR,
				       "cannot capture LPD worker PID generation %d: %s; "
				       "SIGKILL sent to untracked child",
				       (int)childpid, strerror(identity_errno));
			} else {
				syslog(LOG_ERR,
				       "cannot capture LPD worker PID generation %d: %s; "
				       "untracked child already exited",
				       (int)childpid, strerror(identity_errno));
			}
			errno = identity_errno;
		}
        /* Publish the signal-safe mirror before SIGUSR2 can act immediately. */
        lpd_signal_worker_pid = (sig_atomic_t)childpid;
	}
        lpd_worker_fork_pending = 0;

        close(clisockfd);
    }

}


int processReq(int sockfd, int reject_busy)
{
    
    char                recv_buf[4]; //buffer to receive header
    static char         waittime = 1;
    int                 iCount;
    struct print_buffer pbuf;
    char                chPortOpened = FALSE;
    
    /***************************************/
    /**  We reset the printer only when   **/
    /**  user wants to cancel a job or    **/
    /**  error occurs                     **/
    /***************************************/
    
    //Process the request from cleint 
    //return when error or job complete
    while(TRUE)
    {
        LPT_CMD_PKT_HDR     *pHdrCmd  = NULL;
        LPT_DATA_PKT_HDR    *pHdrData = NULL;
        LPT_RES_PKT_HDR     pktRes;
        WORD                body[1];
        int                 rcv; //records how many bytes being received
        char                *para_buf = NULL; //buffer to store parameter
        
        memset(recv_buf,0,sizeof(recv_buf));
        iCount = sizeof(recv_buf);

        if(waittime < 5)
        {
            waittime ++;
        }

        //Receive the complete header here
        while( iCount > 0 )
        {
            rcv = RECV(sockfd , recv_buf + (4 - iCount) , iCount , 60);

            if( rcv < 1)
            {
                //receive error
                //PRINT("1. rcv -> %d\n",rcv);

                if(rcv < 0)
                {
                	//perror("ERR:");             
                }
                
                closesocket(sockfd);
                if (chPortOpened == TRUE)
                    lpd_reset_close_printer_port();
                
                return 0;
            }
            
            iCount = iCount - rcv;
        }


        //Check Service ID

        switch(recv_buf[0])
        {
            case NET_SERVICE_ID_LPT_EMU:
                //PRINT("Service ID -> NET_SERVICE_ID_LPT_EMU \n");
                break;
            
            default:
                //PRINT("Service ID -> Not Supported \n");
                closesocket(sockfd);
                if (chPortOpened == TRUE)
                    lpd_reset_close_printer_port();
                return(0);
                break;
        }


        //Check Packet Type

        switch(recv_buf[1])
        {
            case NET_PACKET_TYPE_CMD:
                //PRINT(">>> TYPE_CMD ");
                pHdrCmd = (LPT_CMD_PKT_HDR *)recv_buf;
                break;
            
            case NET_PACKET_TYPE_RES:
                //We should not recevice Response Packet in Server
                //PRINT("Packet Type -> NET_PACKET_TYPE_RES Error!!! \n");
                closesocket(sockfd);
                if (chPortOpened == TRUE)
                    lpd_reset_close_printer_port();
                return(0);
                break;
            
            case NET_PACKET_TYPE_DATA:
                //PRINT("$$$ TYPE_DATA ");
                pHdrData = (LPT_DATA_PKT_HDR *)recv_buf;
                break;
            
            default:
                //PRINT("Packet Type -> Not Supported \n");
                closesocket(sockfd);
                if (chPortOpened == TRUE)
                    lpd_reset_close_printer_port();
                return(0);
                break;
        
        }

        /*
         * The main accept loop deliberately routes a connection to this
         * function when another printer owner is active, so it can receive
         * ERR_SERVER_OCCUPIED. In that mode only OPEN is meaningful: never
         * let DATA/READ/CLOSE packets reach printer I/O without ownership.
         */
        if (lpd_busy_reject_non_open_packet(
                reject_busy, pHdrCmd != NULL,
                pHdrCmd != NULL &&
                    pHdrCmd->CommandID == NET_CMD_ID_OPEN)) {
            free(para_buf);
            return 0;
        }

        if( pHdrCmd != NULL) 
        {
            //We receive command
            
            para_buf = NULL;

            iCount = pHdrCmd->ParaLength;

	    if (iCount!=0)
	    {
             	para_buf = (char *)malloc(pHdrCmd->ParaLength);
            }

	    //PRINT("HdrCmd Length %d\n", iCount);

	    // para_buf may be NULL but this command still work
	    // 2004/06/07 by Joey
            if(iCount!=0 && para_buf == NULL)
            {
                //perror("malloc error 1:");
                closesocket(sockfd);
                if (chPortOpened == TRUE)
                    lpd_reset_close_printer_port();
                return(0);
            }

            while( iCount > 0 )
            {
                rcv = RECV(sockfd , (para_buf + (pHdrCmd->ParaLength - iCount )) , iCount , 30);

                if( rcv < 1)
                {
                    //receive error
                    //perror("2. RECV ERR:");             
                    closesocket(sockfd);
                    free(para_buf);
                    if (chPortOpened == TRUE)
                    lpd_reset_close_printer_port();
                    return 0;
                }
                
                iCount = iCount - rcv;
            }


            switch(pHdrCmd->CommandID)
            {
                case NET_CMD_ID_OPEN:
                    //remark PRINT("NET_CMD_ID_OPEN\n"); 
                                                                                                
                    /************************************/
                    /************************************/
                    /*** TODO: add code here to check ***/
                    /*** the printer status           ***/
                    /************************************/
                    /************************************/

                    pktRes.ServiceID = NET_SERVICE_ID_LPT_EMU;
                    pktRes.PacketType = NET_PACKET_TYPE_RES;
                    pktRes.CommandID = NET_CMD_ID_OPEN;
                    pktRes.ResLength = 2;

                    if (lpd_busy_printer_open_allowed(reject_busy,
                                                       busy != FALSE))
                    {
                        int prnstatus=0;
		        FILE *statusFp = NULL;
                        
                        
                        //remark PRINT("--------lptstatus.busy == FALSE\n"); 
                        
                        /* add by James Yeh to support usb printer */
                        /* 2002/12/25 							   */
                        
                        
                        check_par_usb_prn();
                        
                        //Open printer port -modified by PaN
                        if(g_useUsb == TRUE)
                        {
                        	fdPRN = open("/dev/usb/lp0",O_RDWR);
                        }
                        else
                        {
                        	fdPRN = open("/dev/lp0",O_RDWR);
                        }

                        if(fdPRN < 0)
                        {
                            //Failed to open printer port
                            //PRINT("Can not open lp0 errno -> %d \n",errno);
                            //perror("ERR:");
    
                            //Send header
                            if (lpd_send_client_response(sockfd, (const char *)&pktRes, sizeof(pktRes),
                                                    &para_buf, &chPortOpened) < 0)
                        return 0;
                            //Send body
                            body[0] = ERR_SERVER_LPT_FAIL;
                            if (lpd_send_client_response(sockfd, body, sizeof(body),
                                                    &para_buf, &chPortOpened) < 0)
                        return 0;
                            free(para_buf);
                            return(0);
                        }
                        
                        if (lpd_printer_status_with(
                                fdPRN, &prnstatus,
                                lpd_system_printer_status, NULL) < 0) {
                            int status_errno = errno;

                            (void)close(fdPRN);
                            fdPRN = -1;
                            errno = status_errno;
                            body[0] = ERR_SERVER_LPT_FAIL;
                            if (lpd_send_client_response(sockfd, (const char *)&pktRes, sizeof(pktRes),
                                                    &para_buf, &chPortOpened) < 0)
                        return 0;
                            if (lpd_send_client_response(sockfd, body, sizeof(body),
                                                    &para_buf, &chPortOpened) < 0)
                        return 0;
                            free(para_buf);
                            return(0);
                        }

                        if(prnstatus != 0)
                        {
                            (void)close(fdPRN);
                            fdPRN = -1;
                            body[0] = ERR_SERVER_OCCUPIED;
                            if (lpd_send_client_response(sockfd, (const char *)&pktRes, sizeof(pktRes),
                                                    &para_buf, &chPortOpened) < 0)
                        return 0;
                            if (lpd_send_client_response(sockfd, body, sizeof(body),
                                                    &para_buf, &chPortOpened) < 0)
                        return 0;
                            free(para_buf);
                            return(0);
                        }
                        
			            statusFp = lpd_open_status_file("/var/state/parport", "svr_status");

                        if (statusFp != NULL) {
                            int status_failed = fprintf(statusFp,
                                "PRN_CLIENT=\"%s\"\n", lptstatus.addr) < 0;
                            if (fclose(statusFp) < 0)
                                status_failed = 1;
                            if (status_failed)
                                syslog(LOG_ERR, "cannot publish printer session status file: %m");
                        } else {
                            syslog(LOG_ERR, "cannot open printer session status file safely: %m");
                        }

                        chPortOpened = TRUE;
                        
                        body[0] = ERR_SUCCESS;
                    }
                    else
                    {
                        //PRINT("*********lptstatus.busy == TRUE\n");
                        body[0] = ERR_SERVER_OCCUPIED;

                        //Send header
                        if (lpd_send_client_response(sockfd, (const char *)&pktRes, sizeof(pktRes),
                                                    &para_buf, &chPortOpened) < 0)
                        return 0;
                        //Send body 
                        if (lpd_send_client_response(sockfd, body, sizeof(body),
                                                    &para_buf, &chPortOpened) < 0)
                        return 0;
                        free(para_buf);
                        return(0);
                    }

                    //Send header
                    if (lpd_send_client_response(sockfd, (const char *)&pktRes, sizeof(pktRes),
                                                    &para_buf, &chPortOpened) < 0)
                        return 0;
                    //Send body 
                    if (lpd_send_client_response(sockfd, body, sizeof(body),
                                                    &para_buf, &chPortOpened) < 0)
                        return 0;

                    break;

                case NET_CMD_ID_CLOSE:
                {
                    char bCancel = FALSE;
                    
                     
                    //remark PRINT("NET_CMD_ID_CLOSE\n");

                    /*****************************************************/
                    /* Check if user normally or abnormally end this job */
                    /*                                 James 2002/06/05  */
                    /*****************************************************/
                    
                    if(pHdrCmd->ParaLength != 1) //Length should be 1 byte long
                    {
                        //remark PRINT("NET_CMD_ID_CLOSE length error -- %d\n",pHdrCmd->ParaLength);
                        closesocket(sockfd);
                        free(para_buf);
                        if (chPortOpened == TRUE)
                    lpd_reset_close_printer_port();
                        return(0);
                    }
                    
                    //remark PRINT("para_buf[0] - %02X\n",para_buf[0]); 
                    
                    if(para_buf[0] == 1)
                    {
                        bCancel = TRUE;
                    }
                    

                    pktRes.ServiceID = NET_SERVICE_ID_LPT_EMU;
                    pktRes.PacketType = NET_PACKET_TYPE_RES;
                    pktRes.CommandID = NET_CMD_ID_CLOSE;
                    pktRes.ResLength = 2;

                
                    //Send header
                    if (lpd_send_client_response(sockfd, (const char *)&pktRes, sizeof(pktRes),
                                                    &para_buf, &chPortOpened) < 0)
                        return 0;

                    //Send body 
                    body[0] = ERR_SUCCESS;
                    if (lpd_send_client_response(sockfd, body, sizeof(body),
                                                    &para_buf, &chPortOpened) < 0)
                        return 0;

                    closesocket(sockfd);
                    free(para_buf);
                    
                    //close printer port modified by PaN
                    sleep(1);

                    if(bCancel == TRUE)
                    {
                        //reset printer
                        //PRINT("Reset Printer\n");
                        reset_printer(10);
                    }

                    (void)close(fdPRN);
                    fdPRN = -1;

                    return(0);                              
                    break;
                }//case NET_CMD_ID_CLOSE:
                    
                case NET_CMD_ID_READ:
                {
                    LPT_DATA_PKT_HDR    pktData;
                    WORD                len;
                    unsigned int        read_length;
                    int                 res_fread = 0;
                    int                 read_count = 0;
                    int                 read_result;
                    PBYTE               pReadbuf;

                    if (lpd_decode_read_length(
                            (const unsigned char *)para_buf,
                            (size_t)pHdrCmd->ParaLength, &read_length) != 0) {
                        closesocket(sockfd);
                        free(para_buf);
                        if (chPortOpened == TRUE)
                        lpd_reset_close_printer_port();
                        return 0;
                    }
                    len = (WORD)read_length;
                    
                    //remark PRINT("NET_CMD_ID_READ len -> %d\n",len);

                    /************************************/
                    /************************************/
                    /*** TODO: add code here to read  ***/
                    /*** the printer port             ***/
                    /************************************/
                    /************************************/
                    
                    pReadbuf = (char *)malloc(len + 1);
                    
                    if(pReadbuf == NULL)
                    {
                        //perror("malloc error 2:");
                        closesocket(sockfd);
                        free(para_buf);
                        if (chPortOpened == TRUE)
                    lpd_reset_close_printer_port();
                        return(0);
                    }
                    
                    pbuf.len = len;
                    pbuf.buf = pReadbuf;
                    //PRINT("Start Read\n");
                    errno = 0;
                    read_result = ioctl(fdPRN, LPREADDATA, &pbuf);
                    if (lpd_printer_read_count((int)len, read_result, &read_count) < 0) {
                        free(pReadbuf);
                        closesocket(sockfd);
                        free(para_buf);
                        if (chPortOpened == TRUE)
                        lpd_reset_close_printer_port();
                        return 0;
                    }
                    res_fread = read_count;
                    //PRINT("End Read\n");
                    //PRINT("---- res_fread %d\n",res_fread);
                    
                    if(res_fread > 0)
                    {
                        len = res_fread;
                        pReadbuf[res_fread]= 0;
                        //PRINT("*** %s\n",pReadbuf);
                    }
                    else
                    {
                        len = 0;
                    }

                    pktData.ServiceID = NET_SERVICE_ID_LPT_EMU;
                    pktData.PacketType = NET_PACKET_TYPE_DATA;
                    pktData.DataLength = len; //can not exceed 0xFFFF

                    /**********    Sending Header     **********/
                    if (lpd_send_client_response(sockfd, (const char *)&pktData, sizeof(pktData),
                                                    &para_buf, &chPortOpened) < 0) {
                        free(pReadbuf);
                        return 0;
                    }
                
                    if( len > 0)
                    {
                        /**********    Sending Body       **********/
                        if (lpd_send_client_response(sockfd, (const char *)pReadbuf, len,
                                                    &para_buf, &chPortOpened) < 0) {
                        free(pReadbuf);
                        return 0;
                    }
                    }
                    free(pReadbuf);                     
                    
                    break;
                }

                free(para_buf);
            }//switch(pHdrCmd->CommandID)
        }//if( pHdrCmd != NULL) 


        if( pHdrData != NULL) 
        {
            //We receive Data
            int     res_fwrite;
            int     res_total_fwrite;
            int     total_len;
            int     write_failed = 0;
            int     write_errno = 0;
            int     write_result;
            PBYTE   write_buf;
            int prnstatus=0;

            iCount = pHdrData->DataLength;

            if (iCount!=0)
	    {
            	para_buf = (char *)malloc(pHdrData->DataLength);
            }
            //remark 
	    //PRINT("pHdrData->DataLength -- %d\n",pHdrData->DataLength);

            if(iCount!=0 && para_buf == NULL)
            {
                //perror("malloc error 3:");
                closesocket(sockfd);
                if (chPortOpened == TRUE)
                    lpd_reset_close_printer_port();
                return(0);
            }
            
            //PRINT("DATA HDR OK...\n");

            while( iCount > 0 )
            {
                rcv = RECV(sockfd , (para_buf + (pHdrData->DataLength - iCount )) , iCount , 30);

                if( rcv < 1)
                {
                    //receive error
                    //perror("3. RECV ERR:");             
                    closesocket(sockfd);
                    free(para_buf);
                    if (chPortOpened == TRUE)
                    lpd_reset_close_printer_port();
                    return 0;
                }

                iCount = iCount - rcv;
            }


            //PRINT("DATA BODY OK...\n");

            pbuf.len = pHdrData->DataLength;
            pbuf.buf = para_buf;
            
            total_len = pHdrData->DataLength;
            write_buf = para_buf;
            res_fwrite = 0;
            res_total_fwrite = 0;
            
            //remark PRINT("total_len %d\n",total_len);
            
            /* Validate every ioctl count before using it in pointer arithmetic. */
            while (total_len > 0)
            {
                int chunk_len = total_len > 4096 ? 4096 : total_len;
                DWORD retry = 0;

                pbuf.len = chunk_len;
                pbuf.buf = write_buf;
                res_fwrite = 0;
                write_result = ioctl(fdPRN, LPWRITEDATA, &pbuf);
                if (lpd_printer_write_progress(
                        chunk_len, &res_fwrite, write_result) < 0) {
                    write_failed = 1;
                    write_errno = errno;
                }

                if (!write_failed && res_fwrite != chunk_len) {
                    if (lpd_printer_status_with(
                            fdPRN, &prnstatus,
                            lpd_system_printer_status, NULL) < 0) {
                        write_failed = 1;
                        write_errno = errno;
                    }

                    while (!write_failed &&
                           ((prnstatus == 0) || (prnstatus & LP_PBUSY)) &&
                           res_fwrite != chunk_len && retry < 3) {
                        pbuf.len = chunk_len - res_fwrite;
                        pbuf.buf = write_buf + res_fwrite;
                        sleep(1);
                        write_result = ioctl(fdPRN, LPWRITEDATA, &pbuf);
                        if (lpd_printer_write_progress(
                                chunk_len, &res_fwrite, write_result) < 0) {
                            write_failed = 1;
                            write_errno = errno;
                            break;
                        }
                        if (lpd_printer_status_with(
                                fdPRN, &prnstatus,
                                lpd_system_printer_status, NULL) < 0) {
                            write_failed = 1;
                            write_errno = errno;
                            break;
                        }
                        retry++;
                    }
                }

                res_total_fwrite += res_fwrite;
                if (write_failed || res_fwrite != chunk_len)
                    break;

                total_len -= chunk_len;
                write_buf += chunk_len;
            }

            //remark PRINT("WritePrint %d - %d bytes\n",res_total_fwrite,pHdrData->DataLength);

            if(res_total_fwrite != pHdrData->DataLength)
            {
                //remark PRINT("res_total_fwrite != pHdrData->DataLength \n");
                if (write_failed) {
                    if (write_errno > 0)
                        errno = write_errno;
                    res_total_fwrite |= 0x8000;
                } else if (lpd_printer_status_with(
                               fdPRN, &prnstatus,
                               lpd_system_printer_status, NULL) < 0) {
                    res_total_fwrite |= 0x8000;
                } else if((prnstatus & LP_PERRORP) == 1 ) {
                    res_total_fwrite |= 0x8000;
                } else {
                    res_total_fwrite |= 0x4000;
                }
		check_prn_status("BUSY or ERROR", clientaddr);
            }
            else{//JY1113 add
/*JY1113*/
		check_prn_status("Printing", clientaddr);
/**/
            }
            //remark PRINT("res_total_fwrite %08X\n",res_total_fwrite);

            body[0] = res_total_fwrite;

            pktRes.ServiceID = NET_SERVICE_ID_LPT_EMU;
            pktRes.PacketType = NET_PACKET_TYPE_RES;
            pktRes.CommandID = NET_CMD_ID_DATA_RES;
            pktRes.ResLength = 2;

            //Send header
            if (lpd_send_client_response(sockfd, (const char *)&pktRes, sizeof(pktRes),
                                                    &para_buf, &chPortOpened) < 0)
                        return 0;

            //Send body 
            if (lpd_send_client_response(sockfd, body, sizeof(body),
                                                    &para_buf, &chPortOpened) < 0)
                        return 0;
 
            free(para_buf);
        }//if( pHdrData != NULL) 
    }
    //remark PRINT("Thread Over\n");

    return(0);                              
    
}


void sig_child(int sig)
{
    int saved_errno = errno;

    (void)sig;
    lpd_sigchld_pending = 1;
    errno = saved_errno;
}

void sig_cleanup(int sig)
{
    (void)sig;
    _exit(0);
}

//JY1110
void sig_remove(int sig)
{
	int saved_errno = errno;
	int action;
	sig_atomic_t worker_pid_snapshot;

	(void)sig;
	worker_pid_snapshot = lpd_signal_worker_pid;
	action = lpd_child_remove_signal_action(
		lpd_worker_fork_pending, (pid_t)worker_pid_snapshot);
	switch (action) {
	case LPD_CHILD_REMOVE_SIGNAL_DEFERRED:
		lpd_sigusr2_pending = 1;
		break;
	case LPD_CHILD_REMOVE_SIGNAL_IMMEDIATE:
		(void)kill((pid_t)worker_pid_snapshot, SIGKILL);
		break;
	default:
		break;
	}
	errno = saved_errno;
}


int closesocket(int sockfd)
{
    //shutdown(sockfd,SHUT_RDWR);
    return close(sockfd);
}

/************************************/
/***  Receive the socket          ***/
/***  with a timeout value        ***/
/************************************/
DWORD RECV(int sockfd , PBYTE pRcvbuf , DWORD dwlen , DWORD timeout)
{
    int ready;

    ready = waitsock(sockfd, (int)timeout, 0);
    if (ready <= 0) {
        if (ready == 0)
            PRINT("RECV timeout %u\n", (unsigned int)timeout);
        return (DWORD)-1;
    }

    return (DWORD)process_io_read(sockfd, pRcvbuf, (size_t)dwlen);
}

int waitsock(int sockfd , int sec , int usec)
{
    struct timeval tv;
    fd_set fdvar;
    unsigned int interruptions = 0;
    int res;

    /* FD_SET is unchecked on common libc implementations. */
    if (sockfd < 0 || sockfd >= FD_SETSIZE ||
        sec < 0 || usec < 0 || usec >= 1000000) {
        errno = EINVAL;
        return -1;
    }

    for (;;) {
        FD_ZERO(&fdvar);
        FD_SET(sockfd, &fdvar);
        tv.tv_sec = sec;
        tv.tv_usec = usec;
        res = select(sockfd + 1, &fdvar, NULL, NULL, &tv);
        if (res >= 0 || errno != EINTR ||
            process_io_retry_interrupted(&interruptions) != 0)
            return res;
    }
}

void reset_printer(int sec)
{
    sleep(sec);
    ioctl(fdPRN,LPRESET);
}


/* to check use usb or parport printer */
/* James Yeh 2002/12/25 02:13	       */
int check_par_usb_prn()//JY: 20031104 change to int from void
{
    char    buf[1024];
    char    *token;
    FILE    *fp;

#ifdef USBONLY
    g_useUsb = TRUE;
    return(g_useUsb);
#else
    fp=fopen("/proc/sys/dev/parport/parport0/devices/lp/deviceid","r");

    if( fp != NULL)
    {
        while ( fgets(buf, sizeof(buf), fp) != NULL )  
        {
            if(buf[0] == '\n')
            {
                //PRINT("skip empty line\n");
                continue;
            }
    
            if(strncmp(buf , "status: " , strlen("status: "))   == 0)
            {
                token= buf + strlen("status: ");
                
                //PRINT("token[0] %d\n",token[0]);

//printf("token=%s\n", token);//JY1104                
                if(token[0] == '0')
                {
                    g_useUsb = TRUE;
//printf("USB\n");//JY1112: delete               
                }
                else
                {
                    g_useUsb = FALSE;
//printf("PARALLEL\n");//JY1112: delete               
                }
                break;
            }
            
        }
        
        fclose(fp);
    }
#endif
    return(g_useUsb);
    
}
void checkstatus_usb_par()
{
	if (!lpd_printer_fd_is_valid(fd_print)) {
		check_prn_status("Off-line", "");
	}
	else {
		check_prn_status(ONLINE, "");
	}
}

/*JY1114: check printer status*/
void check_prn_status(char *status_prn, char *cliadd_prn)
{
	int status_failed = 0;

	STATUSFILE = lpd_open_status_file("/var/state", "printstatus.txt");
	if (STATUSFILE == NULL) {
		syslog(LOG_ERR, "cannot open printer status file safely: %m");
		return;
	}
	if (cliadd_prn == NULL) {
		if (fprintf(STATUSFILE, "PRINTER_USER=\"\"\n") < 0)
			status_failed = 1;
	} else if (fprintf(STATUSFILE, "PRINTER_USER=\"%s\"\n", cliadd_prn) < 0) {
		status_failed = 1;
	}
	if (fprintf(STATUSFILE, "PRINTER_STATUS=\"%s\"\n", status_prn) < 0)
		status_failed = 1;
	if (fclose(STATUSFILE) < 0)
		status_failed = 1;
	if (status_failed)
		syslog(LOG_ERR, "cannot publish printer status file: %m");

	//strcpy(printerstatus, status_prn);
}
/*JY1114: get printer queue name for LPR*/
int get_queue_name(char *input)
{
	if (lpd_queue_name_prepare(input) != 0)
		return 1;

	/* Keep the legacy queue-name bypass without an unsafe stack copy. */
	return 0;
}

/*JY1120: send ack*/
void send_ack_packet(int *talk, int ack)
{
	unsigned char ack_byte = (unsigned char)ack;

	if (talk == NULL || *talk < 0) {
		errno = EINVAL;
		return;
	}
	/* ACK is exactly one byte, including the valid zero/success value. */
	if (lpd_send_all_with_retry(*talk, &ack_byte, sizeof(ack_byte),
				    lpd_system_send, NULL) < 0) {
		/* A disconnected peer must not terminate the LPRng worker via SIGPIPE. */
	}
}

/*#######Lisa: Raw printing##########
 * open printer()
 * copy stream()
 * ProcessReq_Raw()
 ##################################*/
int open_printer(void)  
{
        int		f;

	check_par_usb_prn();
	if(g_useUsb==TRUE)
	{		
		if ((f=open("/dev/usb/lp0",O_RDWR)) < 0 ) 
		{
			syslog(LOGOPTS, "cannot open /dev/usb/lp0: %m\n");
			exit(1);
		}
	}
	else
	{
		if ((f=open("/dev/lp0",O_RDWR)) < 0)
		{
//			syslog(LOGOPTS, "Open Parallel port error");
			exit(1);
		} 
	}
	return (f);
}

int copy_stream(int fd,int f)
{
	int		nread,nwrite;
	char		buffer[8192];
	int 		timeout=20, wait;
	int 		busyflag=0;

	//PRINT("copy_stream\n");
	while ((nread = process_io_read(fd, buffer, sizeof(buffer))) > 0)
	{
		int index=0,countread;

		check_prn_status("Printing", clientaddr);

		while (index < nread)
		{
			if (busyflag) {
				wait = waitsock(f, timeout, 0);
				if (wait == 0) {
					check_prn_status("Busy or Error", clientaddr);
					continue;
				}
				if (wait < 0) {
					logmessage("lpd", "can not write : %d\n", errno);
					check_prn_status("Busy or Error", clientaddr);
					return -1;
				}
				busyflag = 0;
				check_prn_status("Printing", clientaddr);
			}

			countread = nread - index;
			nwrite = process_io_write(f, &buffer[index], countread);
			if (nwrite <= 0) {
				if (nwrite == 0)
					errno = EIO;
				logmessage("lpd", "write error : %d\n", errno);
				check_prn_status("Busy or Error", clientaddr);
				return -1;
			}

			/* The successful write consumed these bytes before readiness polling. */
			index += nwrite;
			wait = waitsock(f, timeout, 0);
			if (wait == 0) {
				check_prn_status("Busy or Error", clientaddr);
				busyflag = 1;
			} else if (wait < 0) {
				logmessage("lpd", "can not write : %d\n", errno);
				check_prn_status("Busy or Error", clientaddr);
				return -1;
			}
		}

		/* Do not report the printer online while its final output buffer is busy. */
		while (busyflag) {
			wait = waitsock(f, timeout, 0);
			if (wait == 0) {
				check_prn_status("Busy or Error", clientaddr);
				continue;
			}
			if (wait < 0) {
				logmessage("lpd", "can not write : %d\n", errno);
				check_prn_status("Busy or Error", clientaddr);
				return -1;
			}
			busyflag = 0;
			check_prn_status("Printing", clientaddr);
		}
	}

	if (nread < 0) {
		logmessage("lpd", "read error : %d\n", errno);
		check_prn_status("Busy or Error", clientaddr);
		return -1;
	}
	check_prn_status(ONLINE, "");
	return 0;
}


void processReq_Raw(int fd)
{
	int f1;

	if (busy == FALSE)
	{
		if ((f1 = open_printer()) >= 0)   //modify by Lisa
		{
			if (copy_stream(fd, f1) < 0)
			{
				//syslog(0, "copy stream err\n");
			}
			close(f1);
		}		
	}
	close(fd);
}
