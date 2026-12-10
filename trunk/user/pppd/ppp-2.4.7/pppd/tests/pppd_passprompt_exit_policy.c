#include <assert.h>
#include <signal.h>
#include <stdio.h>
#include "pppd_passprompt_exit_policy.h"

static void test_successful_child_exit(void)
{ assert(pppd_passprompt_exit_succeeded(1, 0)); }
static void test_nonzero_child_exit_fails_closed(void)
{ assert(!pppd_passprompt_exit_succeeded(1, 1 << 8)); }
static void test_signalled_child_fails_closed(void)
{ assert(!pppd_passprompt_exit_succeeded(1, SIGTERM)); }
static void test_failed_wait_fails_closed_even_with_zero_status(void)
{ assert(!pppd_passprompt_exit_succeeded(0, 0)); }

int main(void)
{
    test_successful_child_exit();
    test_nonzero_child_exit_fails_closed();
    test_signalled_child_fails_closed();
    test_failed_wait_fails_closed_even_with_zero_status();
    puts("PPPD passprompt child exit status policy: PASS");
    return 0;
}
