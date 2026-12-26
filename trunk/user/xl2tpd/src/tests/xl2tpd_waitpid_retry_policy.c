#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include <string.h>
#include <sys/wait.h>

#include "xl2tpd_waitpid_retry_policy.h"

struct wait_step {
    pid_t result;
    int error_number;
    int status;
};

struct wait_script {
    struct wait_step steps[8];
    unsigned int step_count;
    unsigned int next_step;
    pid_t requested_child;
    int requested_options;
};

static struct wait_script *active_script;

static pid_t scripted_waitpid(pid_t child, int *status, int options)
{
    struct wait_step *step;

    assert(active_script != NULL);
    assert(active_script->next_step < active_script->step_count);
    active_script->requested_child = child;
    active_script->requested_options = options;
    step = &active_script->steps[active_script->next_step++];
    if (step->result < 0) {
        errno = step->error_number;
        return -1;
    }
    if (status)
        *status = step->status;
    return step->result;
}

static void reset_script(struct wait_script *script)
{
    memset(script, 0, sizeof(*script));
    active_script = script;
}

static void test_retries_eintr_until_child_is_reaped(void)
{
    struct wait_script script;
    int status = 0;

    reset_script(&script);
    script.step_count = 4;
    script.steps[0].result = -1;
    script.steps[0].error_number = EINTR;
    script.steps[1].result = -1;
    script.steps[1].error_number = EINTR;
    script.steps[2].result = -1;
    script.steps[2].error_number = EINTR;
    script.steps[3].result = 4321;
    script.steps[3].status = 7 << 8;

    assert(xl2tpd_waitpid_with_retry(-1, &status, WNOHANG,
                                      scripted_waitpid) == 4321);
    assert(script.next_step == 4);
    assert(script.requested_child == -1);
    assert(script.requested_options == WNOHANG);
    assert(WIFEXITED(status));
    assert(WEXITSTATUS(status) == 7);
}

static void test_retries_eintr_then_reports_no_ready_child(void)
{
    struct wait_script script;
    int status = 0;

    reset_script(&script);
    script.step_count = 2;
    script.steps[0].result = -1;
    script.steps[0].error_number = EINTR;
    script.steps[1].result = 0;

    assert(xl2tpd_waitpid_with_retry(-1, &status, WNOHANG,
                                      scripted_waitpid) == 0);
    assert(script.next_step == 2);
}

static void test_non_eintr_wait_error_is_preserved(void)
{
    struct wait_script script;
    int status = 0;

    reset_script(&script);
    script.step_count = 1;
    script.steps[0].result = -1;
    script.steps[0].error_number = ECHILD;
    errno = 0;

    assert(xl2tpd_waitpid_with_retry(-1, &status, WNOHANG,
                                      scripted_waitpid) == -1);
    assert(script.next_step == 1);
    assert(errno == ECHILD);
}

static void test_missing_wait_callback_is_rejected(void)
{
    int status = 0;

    errno = 0;
    assert(xl2tpd_waitpid_with_retry(-1, &status, WNOHANG, NULL) == -1);
    assert(errno == EINVAL);
}

int main(void)
{
    test_retries_eintr_until_child_is_reaped();
    test_retries_eintr_then_reports_no_ready_child();
    test_non_eintr_wait_error_is_preserved();
    test_missing_wait_callback_is_rejected();
    puts("xl2tpd child wait EINTR policy: PASS");
    return 0;
}
