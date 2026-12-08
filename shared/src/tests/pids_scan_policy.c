#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "pids_scan_policy.h"

static void
test_reset_releases_previous_process_argv(void)
{
    static const char previous[] = "/usr/sbin/dnsmasq";
    char *argv0 = malloc(sizeof(previous));
    unsigned int argv_len = (unsigned int)(sizeof(previous) - 1);

    assert(argv0 != NULL);
    memcpy(argv0, previous, sizeof(previous));

    pids_scan_reset_argv(&argv0, &argv_len);
    assert(argv0 == NULL);
    assert(argv_len == 0);

    /* Reset is safe when an earlier candidate did not have a cmdline. */
    pids_scan_reset_argv(&argv0, &argv_len);
    assert(argv0 == NULL);
    assert(argv_len == 0);
}

static void
test_reset_accepts_independently_missing_outputs(void)
{
    unsigned int argv_len = 17;
    char *argv0 = malloc(4);

    assert(argv0 != NULL);
    memcpy(argv0, "old", 4);

    pids_scan_reset_argv(NULL, &argv_len);
    assert(argv_len == 0);

    pids_scan_reset_argv(&argv0, NULL);
    assert(argv0 == NULL);

    pids_scan_reset_argv(NULL, NULL);
}

int
main(void)
{
    test_reset_releases_previous_process_argv();
    test_reset_accepts_independently_missing_outputs();
    puts("procps per-entry argv reset and ownership regression: PASS");
    return 0;
}
