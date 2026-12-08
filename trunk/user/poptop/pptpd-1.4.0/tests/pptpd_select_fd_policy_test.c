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

int
main(void)
{
        test_descriptor_zero_and_fd_set_boundaries();
        puts("PoPToP select descriptor policy regression: PASS");
        return 0;
}
