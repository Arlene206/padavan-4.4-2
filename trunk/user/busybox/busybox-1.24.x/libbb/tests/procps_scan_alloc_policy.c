#include <assert.h>
#include <dirent.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "procps_scan_alloc_policy.h"

static int calloc_calls;
static int opendir_calls;
static int free_calls;
static int fake_dir_token;

static void *
fake_calloc_success(size_t count, size_t size)
{
    calloc_calls++;
    return calloc(count, size);
}

static void *
fake_calloc_failure(size_t count, size_t size)
{
    (void)count;
    (void)size;
    calloc_calls++;
    return NULL;
}

static DIR *
fake_opendir_failure(const char *path)
{
    assert(strcmp(path, "/proc") == 0);
    opendir_calls++;
    errno = EACCES;
    return NULL;
}

static DIR *
fake_opendir_failure_without_errno(const char *path)
{
    assert(strcmp(path, "/proc") == 0);
    opendir_calls++;
    return NULL;
}

static DIR *
fake_opendir_success(const char *path)
{
    assert(strcmp(path, "/proc") == 0);
    opendir_calls++;
    return (DIR *)&fake_dir_token;
}

static void
fake_free(void *state)
{
    free_calls++;
    free(state);
}

static void
reset_counters(void)
{
    calloc_calls = 0;
    opendir_calls = 0;
    free_calls = 0;
}

static void
test_calloc_failure_returns_enomem_before_open(void)
{
    void *state = NULL;
    DIR *directory = NULL;

    reset_counters();
    errno = EDOM;
    assert(procps_scan_allocate_with(sizeof(int), fake_calloc_failure,
           fake_opendir_success, fake_free, &state, &directory) == -1);
    assert(errno == ENOMEM);
    assert(state == NULL);
    assert(directory == NULL);
    assert(calloc_calls == 1);
    assert(opendir_calls == 0);
    assert(free_calls == 0);
}

static void
test_opendir_failure_releases_state_and_preserves_error(void)
{
    void *state = NULL;
    DIR *directory = NULL;

    reset_counters();
    errno = EDOM;
    assert(procps_scan_allocate_with(sizeof(int), fake_calloc_success,
           fake_opendir_failure, fake_free, &state, &directory) == -1);
    assert(errno == EACCES);
    assert(state == NULL);
    assert(directory == NULL);
    assert(calloc_calls == 1);
    assert(opendir_calls == 1);
    assert(free_calls == 1);
}

static void
test_opendir_failure_without_errno_uses_eio(void)
{
    void *state = NULL;
    DIR *directory = NULL;

    reset_counters();
    errno = EDOM;
    assert(procps_scan_allocate_with(sizeof(int), fake_calloc_success,
           fake_opendir_failure_without_errno, fake_free,
           &state, &directory) == -1);
    assert(errno == EIO);
    assert(state == NULL);
    assert(directory == NULL);
    assert(calloc_calls == 1);
    assert(opendir_calls == 1);
    assert(free_calls == 1);
}

static void
test_success_preserves_errno_and_returns_open_directory(void)
{
    void *state = NULL;
    DIR *directory = NULL;

    reset_counters();
    errno = EDOM;
    assert(procps_scan_allocate_with(sizeof(int), fake_calloc_success,
           fake_opendir_success, fake_free, &state, &directory) == 0);
    assert(errno == EDOM);
    assert(state != NULL);
    assert(directory == (DIR *)&fake_dir_token);
    assert(calloc_calls == 1);
    assert(opendir_calls == 1);
    assert(free_calls == 0);
    free(state);
}

static void
test_invalid_arguments_are_rejected(void)
{
    void *state = NULL;
    DIR *directory = NULL;

    reset_counters();
    assert(procps_scan_allocate_with(0, fake_calloc_success,
           fake_opendir_success, fake_free, &state, &directory) == -1);
    assert(errno == EINVAL);
    assert(state == NULL);
    assert(directory == NULL);
    assert(calloc_calls == 0);
    assert(opendir_calls == 0);
}

int
main(void)
{
    test_calloc_failure_returns_enomem_before_open();
    test_opendir_failure_releases_state_and_preserves_error();
    test_opendir_failure_without_errno_uses_eio();
    test_success_preserves_errno_and_returns_open_directory();
    test_invalid_arguments_are_rejected();
    puts("BusyBox procps scan initialization failure policy: PASS");
    return 0;
}
