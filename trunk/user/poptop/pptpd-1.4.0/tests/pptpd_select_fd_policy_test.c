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

int
main(void)
{
        test_descriptor_zero_and_fd_set_boundaries();
        test_read_set_is_rebuilt_for_each_select_attempt();
        puts("PoPToP select descriptor policy regression: PASS");
        return 0;
}
