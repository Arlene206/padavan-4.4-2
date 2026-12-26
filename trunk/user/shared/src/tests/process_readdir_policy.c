#include <dirent.h>
#include <errno.h>
#include <stdio.h>

#include "process_readdir_policy.h"

static struct dirent fake_entry;
static int calls;
static int interrupts_remaining;
static int hard_error;

static struct dirent *
mock_readdir(DIR *directory)
{
    (void)directory;
    ++calls;
    if (interrupts_remaining > 0) {
        --interrupts_remaining;
        errno = EINTR;
        return NULL;
    }
    if (hard_error) {
        errno = hard_error;
        return NULL;
    }
    return &fake_entry;
}

static struct dirent *
mock_eof(DIR *directory)
{
    (void)directory;
    ++calls;
    return NULL;
}

static int
fail(const char *message)
{
    fprintf(stderr, "%s\n", message);
    return 1;
}

int
main(void)
{
    struct dirent *entry = NULL;
    int status;

    calls = 0;
    interrupts_remaining = 2;
    hard_error = 0;
    errno = EACCES;
    status = process_readdir_next(mock_readdir, (DIR *)1, &entry);
    if (status != 1 || entry != &fake_entry || calls != 3)
        return fail("readdir did not retry EINTR and return the next entry");

    calls = 0;
    interrupts_remaining = (int)PROCESS_IO_MAX_INTERRUPTS + 1;
    errno = 0;
    status = process_readdir_next(mock_readdir, (DIR *)1, &entry);
    if (status != -1 || errno != EINTR ||
        calls != (int)PROCESS_IO_MAX_INTERRUPTS + 1)
        return fail("persistent readdir EINTR was not bounded");

    calls = 0;
    interrupts_remaining = 0;
    hard_error = EIO;
    errno = 0;
    status = process_readdir_next(mock_readdir, (DIR *)1, &entry);
    if (status != -1 || errno != EIO || calls != 1)
        return fail("hard readdir error was treated as end-of-directory");

    calls = 0;
    hard_error = 0;
    errno = EACCES;
    status = process_readdir_next(mock_eof, (DIR *)1, &entry);
    if (status != 0 || errno != 0 || calls != 1)
        return fail("clean readdir EOF inherited a stale errno");

    errno = 0;
    status = process_readdir_next(NULL, (DIR *)1, &entry);
    if (status != -1 || errno != EINVAL)
        return fail("missing readdir callback was accepted");

    puts("Legacy procps readdir error and EINTR regression: PASS");
    return 0;
}
