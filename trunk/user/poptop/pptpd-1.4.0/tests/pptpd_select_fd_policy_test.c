#include <assert.h>
#include <stdio.h>

#include "../pptpd_select_fd_policy.h"

static void
test_descriptor_zero_and_fd_set_boundaries(void)
{
        assert(pptpd_select_fd_is_safe(0));
        assert(pptpd_select_fd_is_safe(1));
        assert(pptpd_select_fd_is_safe(FD_SETSIZE - 1));
        assert(!pptpd_select_fd_is_safe(-1));
        assert(!pptpd_select_fd_is_safe(FD_SETSIZE));
        assert(!pptpd_select_fd_is_safe(FD_SETSIZE + 1));
}

static void
test_select_nfds_tracks_the_highest_descriptor(void)
{
        fd_set read_set;
        int max_nfds = 0;

        FD_ZERO(&read_set);
        assert(pptpd_select_add_fd(&read_set, 0, &max_nfds) == 0);
        assert(max_nfds == 1 && FD_ISSET(0, &read_set));
        assert(pptpd_select_add_fd(&read_set, 8, &max_nfds) == 0);
        assert(max_nfds == 9 && FD_ISSET(8, &read_set));
        assert(pptpd_select_add_fd(&read_set, 3, &max_nfds) == 0);
        assert(max_nfds == 9 && FD_ISSET(3, &read_set));

        errno = 0;
        assert(pptpd_select_add_fd(&read_set, FD_SETSIZE, &max_nfds) == -1);
        assert(errno == EINVAL);
        assert(max_nfds == 9);
        assert(FD_ISSET(8, &read_set));
}

static void
test_read_set_is_rebuilt_for_each_select_attempt(void)
{
        fd_set read_set;
        int max_fd;

        FD_ZERO(&read_set);
        FD_SET(1, &read_set);
        assert(pptpd_select_prepare_read_set(
                   &read_set, 0, FD_SETSIZE - 1, 1, &max_fd) == 0);
        assert(FD_ISSET(0, &read_set));
        assert(FD_ISSET(FD_SETSIZE - 1, &read_set));
        assert(!FD_ISSET(1, &read_set));
        assert(max_fd == FD_SETSIZE - 1);

        /* A retry with no listener must also clear the old listener bit. */
        assert(pptpd_select_prepare_read_set(
                   &read_set, 0, 7, 0, &max_fd) == 0);
        assert(!FD_ISSET(0, &read_set));
        assert(FD_ISSET(7, &read_set));
        assert(!FD_ISSET(FD_SETSIZE - 1, &read_set));
        assert(max_fd == 7);

        errno = 0;
        assert(pptpd_select_prepare_read_set(
                   &read_set, FD_SETSIZE, 7, 1, &max_fd) == -1);
        assert(errno == EINVAL);
        errno = 0;
        assert(pptpd_select_prepare_read_set(
                   &read_set, 0, FD_SETSIZE, 0, &max_fd) == -1);
        assert(errno == EINVAL);
}

static void
test_client_timeout_preserves_deadline_across_interruptions(void)
{
        struct timeval started_at = { 100, 900000 };
        struct timeval now = { 101, 100000 };
        struct timeval remaining;

        assert(pptpd_select_timeout_remaining(
                   &started_at, 10, &now, &remaining) == 1);
        assert(remaining.tv_sec == 9 && remaining.tv_usec == 800000);

        now.tv_sec = 105;
        now.tv_usec = 400000;
        assert(pptpd_select_timeout_remaining(
                   &started_at, 10, &now, &remaining) == 1);
        assert(remaining.tv_sec == 5 && remaining.tv_usec == 500000);

        now.tv_sec = 110;
        now.tv_usec = 900000;
        assert(pptpd_select_timeout_remaining(
                   &started_at, 10, &now, &remaining) == 0);
        assert(remaining.tv_sec == 0 && remaining.tv_usec == 0);

        now.tv_sec = 99;
        now.tv_usec = 900000;
        errno = 0;
        assert(pptpd_select_timeout_remaining(
                   &started_at, 10, &now, &remaining) == -1);
        assert(errno == EINVAL);

        assert(pptpd_select_timeout_remaining(
                   &started_at, 0, &started_at, &remaining) == 0);
}

int
main(void)
{
        test_descriptor_zero_and_fd_set_boundaries();
        test_select_nfds_tracks_the_highest_descriptor();
        test_read_set_is_rebuilt_for_each_select_attempt();
        test_client_timeout_preserves_deadline_across_interruptions();
        puts("PoPToP select descriptor and timeout policy regression: PASS");
        return 0;
}
