#define _GNU_SOURCE
#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/stat.h>
#include <unistd.h>

#include "firefly_process_identity_policy.h"

int
main(void)
{
    char directory[] = "/tmp/firefly-exe-identity-XXXXXX";
    char first[] = "/tmp/firefly-exe-first-XXXXXX";
    char second[] = "/tmp/firefly-exe-second-XXXXXX";
    char alias[256];
    struct stat expected, different, directory_status;
    int first_fd, second_fd;

    assert(mkdtemp(directory) != NULL);
    first_fd = mkstemp(first);
    second_fd = mkstemp(second);
    assert(first_fd >= 0 && second_fd >= 0);
    assert(write(first_fd, "same bytes", 10) == 10);
    assert(write(second_fd, "same bytes", 10) == 10);
    assert(fstat(first_fd, &expected) == 0);
    assert(fstat(second_fd, &different) == 0);

    assert(firefly_process_executable_identity_matches(&expected, &expected) == 1);
    errno = 0;
    assert(firefly_process_executable_identity_matches(&expected, &different) == 0);
    assert(errno == ESTALE);

    assert(snprintf(alias, sizeof(alias), "%s/alias", directory) > 0);
    assert(link(first, alias) == 0);
    assert(stat(alias, &different) == 0);
    assert(firefly_process_executable_identity_matches(&expected, &different) == 1);

    assert(stat(directory, &directory_status) == 0);
    errno = 0;
    assert(firefly_process_executable_identity_matches(&expected, &directory_status) == -1);
    assert(errno == EPROTO);
    errno = 0;
    assert(firefly_process_executable_identity_matches(NULL, &expected) == -1);
    assert(errno == EINVAL);

    assert(close(first_fd) == 0);
    assert(close(second_fd) == 0);
    assert(unlink(alias) == 0);
    assert(unlink(first) == 0);
    assert(unlink(second) == 0);
    assert(rmdir(directory) == 0);
    puts("Firefly executable inode identity policy regression: PASS");
    return 0;
}
