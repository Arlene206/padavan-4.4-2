#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include <string.h>
#include "../rp_l2tp_select_retry_policy.h"
struct script {
    unsigned int calls, clock_calls;
    int interrupt_first, fail_ebadf, mutate;
    int read_fd, write_fd;
    struct timeval deadline, clocks[3], seen[3];
};
static int fake_clock(struct timeval *now, void *ctx)
{
    struct script *s = (struct script *)ctx;
    assert(s && s->clock_calls < 3U);
    *now = s->clocks[s->clock_calls++];
    return 0;
}
static int fake_select(int nfds, fd_set *r, fd_set *w, struct timeval *tv, void *ctx)
{
    struct script *s = (struct script *)ctx;
    unsigned int call = s->calls++;
    assert(s && nfds > 0);
    if (r) assert(FD_ISSET(s->read_fd, r));
    if (w) assert(FD_ISSET(s->write_fd, w));
    if (tv) {
        s->seen[call] = *tv;
        if (s->mutate) tv->tv_sec = tv->tv_usec = 0;
    }
    if (s->mutate) {
        if (r) FD_ZERO(r);
        if (w) FD_ZERO(w);
    }
    if (s->fail_ebadf) {
        errno = EBADF;
        return -1;
    }
    if (s->interrupt_first && call == 0U) {
        errno = EINTR;
        return -1;
    }
    if (r) FD_SET(s->read_fd, r);
    if (w) FD_ZERO(w);
    return 1;
}
static void init_script(struct script *s)
{
    memset(s, 0, sizeof(*s));
    s->read_fd = 3;
    s->write_fd = 4;
    s->deadline.tv_sec = 20;
    s->deadline.tv_usec = 250000;
    s->clocks[0].tv_sec = 10;
    s->clocks[0].tv_usec = 500000;
    s->clocks[1].tv_sec = 12;
    s->clocks[1].tv_usec = 0;
}
static void test_eintr_rebuilds_sets_and_recomputes_deadline(void)
{
    struct script s;
    fd_set rt, wt, rr, wr;
    init_script(&s);
    s.interrupt_first = s.mutate = 1;
    FD_ZERO(&rt); FD_ZERO(&wt);
    FD_SET(s.read_fd, &rt); FD_SET(s.write_fd, &wt);
    assert(rp_l2tp_select_retry_with(5, &rt, &wt, &s.deadline, &rr, &wr,
                                     fake_select, fake_clock, &s) == 1);
    assert(s.calls == 2U && s.clock_calls == 2U);
    assert(s.seen[0].tv_sec == 9 && s.seen[0].tv_usec == 750000);
    assert(s.seen[1].tv_sec == 8 && s.seen[1].tv_usec == 250000);
    assert(FD_ISSET(s.read_fd, &rr) && !FD_ISSET(s.write_fd, &wr));
}
static void test_eintr_without_timer_still_restores_fdsets(void)
{
    struct script s;
    fd_set rt, rr;
    init_script(&s);
    s.interrupt_first = s.mutate = 1;
    FD_ZERO(&rt); FD_SET(s.read_fd, &rt);
    assert(rp_l2tp_select_retry_with(4, &rt, NULL, NULL, &rr, NULL,
                                     fake_select, NULL, &s) == 1);
    assert(s.calls == 2U && s.clock_calls == 0U);
    assert(FD_ISSET(s.read_fd, &rr));
}
static void test_aliased_templates_are_restored_after_eintr(void)
{
    struct script s;
    fd_set readfds, writefds;

    init_script(&s);
    s.interrupt_first = s.mutate = 1;
    FD_ZERO(&readfds); FD_ZERO(&writefds);
    FD_SET(s.read_fd, &readfds);
    FD_SET(s.write_fd, &writefds);

    /* Exercise the supported in-place form: template == result buffer. */
    assert(rp_l2tp_select_retry_with(5, &readfds, &writefds, NULL,
                                     &readfds, &writefds,
                                     fake_select, NULL, &s) == 1);
    assert(s.calls == 2U && s.clock_calls == 0U);
    assert(FD_ISSET(s.read_fd, &readfds));
    assert(!FD_ISSET(s.write_fd, &writefds));
}
static void test_non_eintr_error_is_returned_without_retry(void)
{
    struct script s;
    fd_set rt, rr;
    init_script(&s);
    s.fail_ebadf = 1;
    FD_ZERO(&rt); FD_SET(s.read_fd, &rt);
    errno = 0;
    assert(rp_l2tp_select_retry_with(4, &rt, NULL, NULL, &rr, NULL,
                                     fake_select, NULL, &s) == -1);
    assert(errno == EBADF && s.calls == 1U);
}
static void test_expired_deadline_is_clamped_to_zero(void)
{
    struct script s;
    fd_set rt, rr;
    init_script(&s);
    s.clocks[0].tv_sec = 21;
    FD_ZERO(&rt); FD_SET(s.read_fd, &rt);
    assert(rp_l2tp_select_retry_with(4, &rt, NULL, &s.deadline, &rr, NULL,
                                     fake_select, fake_clock, &s) == 1);
    assert(s.seen[0].tv_sec == 0 && s.seen[0].tv_usec == 0);
}
static void test_invalid_arguments_are_rejected(void)
{
    struct script s;
    init_script(&s);
    errno = 0;
    assert(rp_l2tp_select_retry_with(-1, NULL, NULL, NULL, NULL, NULL,
                                     fake_select, NULL, &s) == -1);
    assert(errno == EINVAL);
    errno = 0;
    assert(rp_l2tp_select_retry_with(1, NULL, NULL, &s.deadline, NULL, NULL,
                                     fake_select, NULL, &s) == -1);
    assert(errno == EINVAL);
}
int main(void)
{
    test_eintr_rebuilds_sets_and_recomputes_deadline();
    test_eintr_without_timer_still_restores_fdsets();
    test_aliased_templates_are_restored_after_eintr();
    test_non_eintr_error_is_returned_without_retry();
    test_expired_deadline_is_clamped_to_zero();
    test_invalid_arguments_are_rejected();
    puts("rp-l2tp select EINTR retry policy: PASS");
    return 0;
}
