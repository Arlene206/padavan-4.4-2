#include <assert.h>
#include <errno.h>
#include <stddef.h>
#include <stdio.h>
#include <signal.h>
#include <sys/types.h>
#include <sys/wait.h>

#include "../inetd_sigchld_policy.h"

struct wait_result {
    pid_t result;
    int error_number;
    int status;
};

struct reap_observer {
    unsigned int count;
    pid_t children[4];
    int statuses[4];
};

static struct wait_result *scripted_results;
static size_t scripted_count;
static size_t scripted_index;
static pid_t expected_child;
static int expected_options;

static void
set_wait_script(struct wait_result *results, size_t count,
                pid_t child, int options)
{
    scripted_results = results;
    scripted_count = count;
    scripted_index = 0;
    expected_child = child;
    expected_options = options;
}

static pid_t
scripted_waitpid(pid_t child, int *status, int options)
{
    struct wait_result current;

    assert(child == expected_child);
    assert(options == expected_options);
    assert(scripted_index < scripted_count);

    current = scripted_results[scripted_index++];
    if (current.result < 0)
        errno = current.error_number;
    else if (current.result > 0 && status != NULL)
        *status = current.status;
    return current.result;
}

static void
observe_reaped_child(pid_t child, int status, void *opaque)
{
    struct reap_observer *observer = (struct reap_observer *)opaque;

    assert(observer != NULL);
    assert(observer->count < sizeof(observer->children) / sizeof(observer->children[0]));
    observer->children[observer->count] = child;
    observer->statuses[observer->count] = status;
    observer->count++;
}

static void
test_managed_signal_events_coalesce_and_clear(void)
{
    inetd_pending_signals pending = { 0, 0, 0, 0 };
    unsigned int events;

    inetd_signal_record(&pending, SIGCHLD);
    inetd_signal_record(&pending, SIGCHLD);
    inetd_signal_record(&pending, SIGHUP);
    inetd_signal_record(&pending, SIGALRM);
    inetd_signal_record(&pending, SIGTERM);
    inetd_signal_record(&pending, SIGINT);

    events = inetd_signal_take(&pending);
    assert(events == (INETD_SIGNAL_CHILD | INETD_SIGNAL_RELOAD |
                      INETD_SIGNAL_RETRY | INETD_SIGNAL_TERMINATE));
    assert(inetd_signal_take(&pending) == 0U);
}

static void
test_unknown_and_null_managed_signal_inputs_are_ignored(void)
{
    inetd_pending_signals pending = { 0, 0, 0, 0 };

    inetd_signal_record(NULL, SIGCHLD);
    inetd_signal_record(&pending, SIGUSR1);
    assert(inetd_signal_take(&pending) == 0U);
    assert(inetd_signal_take(NULL) == 0U);
}

static void
test_child_reaper_retries_eintr_and_drains_children(void)
{
    struct wait_result results[] = {
        { -1, EINTR, 0 },
        { 101, 0, 0x0100 },
        { -1, EINTR, 0 },
        { 102, 0, 0x0200 },
        { 0, 0, 0 }
    };
    struct reap_observer observer = { 0, { 0 }, { 0 } };

    set_wait_script(results, sizeof(results) / sizeof(results[0]), -1, WNOHANG);
    assert(inetd_reap_children(scripted_waitpid, observe_reaped_child,
                               &observer) == 2);
    assert(scripted_index == 5);
    assert(observer.count == 2);
    assert(observer.children[0] == 101);
    assert(observer.statuses[0] == 0x0100);
    assert(observer.children[1] == 102);
    assert(observer.statuses[1] == 0x0200);
}

static void
test_no_ready_child_does_not_dispatch_stale_status(void)
{
    struct wait_result results[] = { { 0, 0, 0 } };
    struct reap_observer observer = { 0, { 0 }, { 0 } };

    set_wait_script(results, 1, -1, WNOHANG);
    assert(inetd_reap_children(scripted_waitpid, observe_reaped_child,
                               &observer) == 0);
    assert(observer.count == 0);
    assert(scripted_index == 1);
}

static void
test_echild_means_reap_queue_is_empty(void)
{
    struct wait_result results[] = { { -1, ECHILD, 0 } };
    struct reap_observer observer = { 0, { 0 }, { 0 } };

    set_wait_script(results, 1, -1, WNOHANG);
    assert(inetd_reap_children(scripted_waitpid, observe_reaped_child,
                               &observer) == 0);
    assert(observer.count == 0);
}

static void
test_unexpected_wait_error_is_propagated(void)
{
    struct wait_result results[] = { { -1, EINTR, 0 }, { -1, EIO, 0 } };
    struct reap_observer observer = { 0, { 0 }, { 0 } };

    set_wait_script(results, sizeof(results) / sizeof(results[0]), -1, WNOHANG);
    errno = 0;
    assert(inetd_reap_children(scripted_waitpid, observe_reaped_child,
                               &observer) == -1);
    assert(errno == EIO);
    assert(observer.count == 0);
    assert(scripted_index == 2);
}

static void
test_child_reaper_bounds_repeated_eintr(void)
{
    struct wait_result results[] = {
        { -1, EINTR, 0 }, { -1, EINTR, 0 }, { -1, EINTR, 0 },
        { -1, EINTR, 0 }, { -1, EINTR, 0 }, { -1, EINTR, 0 },
        { -1, EINTR, 0 }, { -1, EINTR, 0 }, { -1, EINTR, 0 }
    };
    struct reap_observer observer = { 0, { 0 }, { 0 } };

    set_wait_script(results, sizeof(results) / sizeof(results[0]), -1, WNOHANG);
    errno = 0;
    assert(inetd_reap_children(scripted_waitpid, observe_reaped_child,
                               &observer) == -1);
    assert(errno == EINTR);
    assert(scripted_index == 9);
    assert(observer.count == 0);
}


static void
test_invalid_callbacks_are_rejected(void)
{
    struct reap_observer observer = { 0, { 0 }, { 0 } };

    errno = 0;
    assert(inetd_reap_children(NULL, observe_reaped_child, &observer) == -1);
    assert(errno == EINVAL);
    errno = 0;
    assert(inetd_reap_children(scripted_waitpid, NULL, &observer) == -1);
    assert(errno == EINVAL);
}


static void
test_select_timeout_bounds_deferred_signal_wakeup(void)
{
    assert(INETD_SIGNAL_SELECT_TIMEOUT_SECONDS == 1);
}


int
main(void)
{
    test_managed_signal_events_coalesce_and_clear();
    test_unknown_and_null_managed_signal_inputs_are_ignored();
    test_select_timeout_bounds_deferred_signal_wakeup();
    test_child_reaper_retries_eintr_and_drains_children();
    test_no_ready_child_does_not_dispatch_stale_status();
    test_echild_means_reap_queue_is_empty();
    test_unexpected_wait_error_is_propagated();
    test_child_reaper_bounds_repeated_eintr();
    test_invalid_callbacks_are_rejected();
    puts("BusyBox inetd deferred managed-signal and child-reaper policy: PASS");
    return 0;
}
