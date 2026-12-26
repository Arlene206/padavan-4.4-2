
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <sys/time.h>
#include <sys/types.h>
#include <unistd.h>
#include <errno.h>
#include <signal.h>
#include <sys/select.h>
#include <time.h>
#include <limits.h>

#include "eloop.h"
#include "eloop_timeout_policy.h"

#ifndef ELOOP_PSELECT
#define ELOOP_PSELECT pselect
#endif

#ifndef NSIG
#define NSIG 128
#endif


struct eloop_sock {
	int sock;
	void *eloop_data;
	void *user_data;
	void (*handler)(int sock, void *eloop_ctx, void *sock_ctx);
};

struct eloop_timeout {
	struct timeval time;
	void *eloop_data;
	void *user_data;
	void (*handler)(void *eloop_ctx, void *sock_ctx);
	struct eloop_timeout *next;
};

struct eloop_signal {
	int sig;
	void *user_data;
	void (*handler)(int sig, void *eloop_ctx, void *signal_ctx);
};

struct eloop_data {
	void *user_data;

	int max_sock, reader_count;
	unsigned long reader_generation;
	struct eloop_sock *readers;

	struct eloop_timeout *timeout;

	int signal_count;
	struct eloop_signal *signals;

	int terminate;
    int reload;
};

static struct eloop_data eloop;
static volatile sig_atomic_t eloop_pending_signals[NSIG];


void eloop_init(void *user_data)
{
	memset(&eloop, 0, sizeof(eloop));
	memset((void *)eloop_pending_signals, 0,
	       sizeof(eloop_pending_signals));
	eloop.user_data = user_data;
}


int eloop_register_read_sock(int sock, void (*handler)(int sock, void *eloop_ctx, void *sock_ctx),
                             void *eloop_data, void *user_data)
{
	struct eloop_sock *tmp;
	int i;

	if (sock < 0 || sock >= FD_SETSIZE || handler == NULL) {
		errno = EINVAL;
		return -1;
	}

	/* One readiness bit represents one descriptor. Multiple callbacks for
	 * the same blocking socket would consume the same bit repeatedly; after
	 * the first callback drains data, a later callback can block in recv(). */
	for (i = 0; i < eloop.reader_count; i++) {
		if (eloop.readers[i].sock == sock) {
			errno = EEXIST;
			return -1;
		}
	}

	tmp = (struct eloop_sock *)realloc(
		eloop.readers,
		(eloop.reader_count + 1) * sizeof(struct eloop_sock));
	if (tmp == NULL)
		return -1;

	tmp[eloop.reader_count].sock = sock;
	tmp[eloop.reader_count].eloop_data = eloop_data;
	tmp[eloop.reader_count].user_data = user_data;
	tmp[eloop.reader_count].handler = handler;
	eloop.reader_count++;
	eloop.reader_generation++;
	eloop.readers = tmp;

	if (sock > eloop.max_sock)
		eloop.max_sock = sock;

	return 0;
}

int eloop_unregister_read_sock(int sock)
{
	int i, j, removed = 0;

	for (i = 0; i < eloop.reader_count; ) {
		if (eloop.readers[i].sock != sock) {
			i++;
			continue;
		}
		for (j = i + 1; j < eloop.reader_count; j++)
			eloop.readers[j - 1] = eloop.readers[j];
		eloop.reader_count--;
		removed++;
	}

	if (removed > 0) {
		eloop.reader_generation++;
		if (eloop.reader_count == 0) {
			free(eloop.readers);
			eloop.readers = NULL;
			eloop.max_sock = 0;
		} else {
			eloop.max_sock = eloop.readers[0].sock;
			for (i = 1; i < eloop.reader_count; i++) {
				if (eloop.readers[i].sock > eloop.max_sock)
					eloop.max_sock = eloop.readers[i].sock;
			}
		}
	}

	return removed;
}

int eloop_register_timeout(unsigned int secs, unsigned int usecs,
			   void (*handler)(void *eloop_ctx, void *timeout_ctx),
			   void *eloop_data, void *user_data)
{
	struct eloop_timeout *timeout, *tmp, *prev;
	int ret;

	if (handler == NULL) {
		errno = EINVAL;
		return -1;
	}

	timeout = (struct eloop_timeout *) malloc(sizeof(*timeout));
	if (timeout == NULL)
		return -1;

	gettimeofday(&timeout->time, NULL);
	ret = eloop_timeout_add(&timeout->time.tv_sec, &timeout->time.tv_usec,
				secs, usecs, LONG_MAX);
	if (ret != 0) {
		free(timeout);
		errno = ret;
		return -1;
	}
	timeout->eloop_data = eloop_data;
	timeout->user_data = user_data;
	timeout->handler = handler;
	timeout->next = NULL;

	if (eloop.timeout == NULL) {
		eloop.timeout = timeout;
		return 0;
	}

	prev = NULL;
	tmp = eloop.timeout;
	while (tmp != NULL)
    {
		if (timercmp(&timeout->time, &tmp->time, <))
			break;
		prev = tmp;
		tmp = tmp->next;
	}

	if (prev == NULL)
    {
		timeout->next = eloop.timeout;
		eloop.timeout = timeout;
	}
    else
    {
		timeout->next = prev->next;
		prev->next = timeout;
	}

	return 0;
}

int eloop_cancel_timeout(void (*handler)(void *eloop_ctx, void *sock_ctx),
			 void *eloop_data, void *user_data)
{
	struct eloop_timeout *timeout, *prev, *next;
	int removed = 0;

	prev = NULL;
	timeout = eloop.timeout;
	while (timeout != NULL)
    {
		next = timeout->next;

		if (timeout->handler == handler && (timeout->eloop_data == eloop_data || eloop_data == ELOOP_ALL_CTX) 
            && (timeout->user_data == user_data || user_data == ELOOP_ALL_CTX))
        {
			if (prev == NULL)
				eloop.timeout = next;
			else
				prev->next = next;
			free(timeout);
			removed++;
		} else
			prev = timeout;

		timeout = next;
	}

	return removed;
}

static void eloop_handle_signal(int sig)
{
	/* Signal context: only store an atomic flag. Do not call application code. */
	if (sig > 0 && sig < NSIG)
		eloop_pending_signals[sig] = 1;
}

int eloop_register_signal(int sig, void (*handler)(int sig, void *eloop_ctx, void *signal_ctx), void *user_data)
{
	struct eloop_signal *tmp;
	struct sigaction action;

	if (sig <= 0 || sig >= NSIG || handler == NULL) {
		errno = EINVAL;
		return -1;
	}

	tmp = (struct eloop_signal *)realloc(
		eloop.signals,
		(eloop.signal_count + 1) * sizeof(struct eloop_signal));
	if (tmp == NULL)
		return -1;

	eloop.signals = tmp;
	tmp[eloop.signal_count].sig = sig;
	tmp[eloop.signal_count].user_data = user_data;
	tmp[eloop.signal_count].handler = handler;

	memset(&action, 0, sizeof(action));
	if (sigemptyset(&action.sa_mask) < 0)
		return -1;
	action.sa_handler = eloop_handle_signal;
	action.sa_flags = 0;
	if (sigaction(sig, &action, NULL) < 0)
		return -1;

	eloop.signal_count++;
	return 0;
}

/*
 * Called only while every registered signal is blocked by eloop_run().
 * Snapshot each signal once (the first registered callback wins, matching
 * the original dispatch order), clear its atomic flag, then run callbacks
 * in ordinary event-loop context.
 */
static int eloop_process_pending_signals(void)
{
	struct eloop_signal callbacks[NSIG];
	int dispatched[NSIG];
	int callback_count = 0;
	int i;

	memset(dispatched, 0, sizeof(dispatched));
	for (i = 0; i < eloop.signal_count; i++) {
		int sig = eloop.signals[i].sig;

		if (sig <= 0 || sig >= NSIG || dispatched[sig])
			continue;
		if (!eloop_pending_signals[sig])
			continue;

		dispatched[sig] = 1;
		eloop_pending_signals[sig] = 0;
		callbacks[callback_count++] = eloop.signals[i];
	}

	for (i = 0; i < callback_count; i++) {
		callbacks[i].handler(callbacks[i].sig, eloop.user_data,
		                      callbacks[i].user_data);
	}
	return callback_count;
}

void eloop_run(void)
{
	fd_set rfds;
	int i, res, readers_changed;
	unsigned long reader_generation;
	struct timeval tv, now;
	struct timespec timeout_spec;
	sigset_t registered_signals;
	sigset_t original_mask;

	if (sigemptyset(&registered_signals) < 0) {
		perror("sigemptyset");
		return;
	}
	for (i = 0; i < eloop.signal_count; i++) {
		if (sigaddset(&registered_signals, eloop.signals[i].sig) < 0) {
			perror("sigaddset");
			return;
		}
	}
	if (sigprocmask(SIG_BLOCK, &registered_signals, &original_mask) < 0) {
		perror("sigprocmask");
		return;
	}

	/*
	 * Keep registered signals blocked while dispatching callbacks. pselect()
	 * atomically installs original_mask while sleeping, so a signal cannot
	 * slip between checking the pending flags and entering the wait.
	 */
	while (!eloop.terminate && (eloop.timeout || eloop.reader_count > 0 || eloop.signal_count > 0))
	{
		eloop_process_pending_signals();
		if (eloop.terminate)
			break;

		if (eloop.timeout)
		{
			gettimeofday(&now, NULL);
			if (timercmp(&now, &eloop.timeout->time, >=))
				tv.tv_sec = tv.tv_usec = 0;
			else
				timersub(&eloop.timeout->time, &now, &tv);
			timeout_spec.tv_sec = tv.tv_sec;
			timeout_spec.tv_nsec = tv.tv_usec * 1000L;
		}

		FD_ZERO(&rfds);
		for (i = 0; i < eloop.reader_count; i++)
			FD_SET(eloop.readers[i].sock, &rfds);
		res = ELOOP_PSELECT(eloop.max_sock + 1, &rfds, NULL, NULL,
		                    eloop.timeout ? &timeout_spec : NULL, &original_mask);
		if (res < 0 && errno != EINTR) {
			perror("pselect");
			break;
		}

		/*
		 * A signal callback may reload RADIUS and close/reopen sockets. If
		 * the kernel reuses a descriptor, rfds still describes the old
		 * socket generation; never dispatch that stale readiness snapshot.
		 */
		if (eloop_process_pending_signals() > 0)
			continue;
		if (eloop.terminate)
			break;

		/* Timeout callbacks may replace readers after this pselect snapshot. */
		reader_generation = eloop.reader_generation;

		/* check if some registered timeouts have occurred */
		if (eloop.timeout)
		{
			struct eloop_timeout *tmp;

			gettimeofday(&now, NULL);
			if (timercmp(&now, &eloop.timeout->time, >=))
			{
				tmp = eloop.timeout;
				eloop.timeout = eloop.timeout->next;
				tmp->handler(tmp->eloop_data, tmp->user_data);
				free(tmp);
			}
		}

		if (res <= 0 || eloop.reader_generation != reader_generation)
			continue;

		/*
		 * Reader callbacks may unregister, close and replace a socket. If
		 * the descriptor number is reused, the remaining bits in rfds still
		 * describe the old socket generation and must not reach the new one.
		 */
		readers_changed = 0;
		for (i = 0; i < eloop.reader_count; i++)
		{
			if (FD_ISSET(eloop.readers[i].sock, &rfds))
			{
				eloop.readers[i].handler(eloop.readers[i].sock,
				                         eloop.readers[i].eloop_data,
				                         eloop.readers[i].user_data);
				if (eloop.reader_generation != reader_generation) {
					readers_changed = 1;
					break;
				}
			}
		}
		if (readers_changed)
			continue;
	}

	if (sigprocmask(SIG_SETMASK, &original_mask, NULL) < 0)
		perror("sigprocmask restore");
}

void eloop_terminate(void)
{
	eloop.terminate = 1;
}

void eloop_reload(void)
{
	eloop.reload = 1;
}

void eloop_destroy(void)
{
	struct eloop_timeout *timeout, *prev;

	timeout = eloop.timeout;
	while (timeout != NULL)
    {
		prev = timeout;
		timeout = timeout->next;
		free(prev);
	}
	free(eloop.readers);
	free(eloop.signals);
}

int eloop_terminated(void)
{
	return eloop.terminate;
}
