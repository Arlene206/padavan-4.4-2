#include <assert.h>
#include <limits.h>
#include <stdio.h>
#include "igmpproxy_select_fd_policy.h"
int
main(void)
{
    assert(!igmpproxy_select_fd_is_valid(-1));
    assert(igmpproxy_select_fd_is_valid(0));
    assert(igmpproxy_select_fd_is_valid(FD_SETSIZE - 1));
    assert(!igmpproxy_select_fd_is_valid(FD_SETSIZE));
    assert(!igmpproxy_select_fd_is_valid(FD_SETSIZE + 1));
    assert(!igmpproxy_select_fd_is_valid(INT_MAX));
    assert(igmpproxy_vif_slot_index(0U, 4U) == 0);
    assert(igmpproxy_vif_slot_index(3U, 4U) == 3);
    assert(igmpproxy_vif_slot_index(4U, 4U) == -1);
    assert(igmpproxy_vif_slot_index(100U, 4U) == -1);
    assert(igmpproxy_vif_slot_index((size_t)INT_MAX + 1U,
                                    (size_t)INT_MAX + 2U) == -1);
    assert(!igmpproxy_ifconf_length_is_valid(-1, 256U));
    assert(igmpproxy_ifconf_length_is_valid(0, 256U));
    assert(igmpproxy_ifconf_length_is_valid(255, 256U));
    assert(!igmpproxy_ifconf_length_is_valid(256, 256U));
    assert(!igmpproxy_ifconf_length_is_valid(257, 256U));
    assert(igmpproxy_ifdesc_slot_is_valid(0U, 1U));
    assert(igmpproxy_ifdesc_slot_is_valid(3U, 4U));
    assert(!igmpproxy_ifdesc_slot_is_valid(4U, 4U));
    assert(!igmpproxy_ifdesc_slot_is_valid(5U, 4U));
    assert(!igmpproxy_ifdesc_slot_is_valid(0U, 0U));
    assert(igmpproxy_ioctl_error_code(0, EACCES) == 0);
    assert(igmpproxy_ioctl_error_code(1, EACCES) == 0);
    assert(igmpproxy_ioctl_error_code(-1, EACCES) == EACCES);
    assert(igmpproxy_ioctl_error_code(-1, 0) == EIO);
    assert(igmpproxy_ioctl_error_code(-1, -1) == EIO);
    assert(igmpproxy_ioctl_error_code(-2, EPERM) == EPERM);
    assert(!igmpproxy_has_upstream_vif(0U));
    assert(igmpproxy_has_upstream_vif(1U));
    assert(igmpproxy_has_upstream_vif(7U));
    puts("IGMPproxy select descriptor and VIF slot boundary policy: PASS");
    puts("IGMPproxy rejects startup without an upstream VIF: PASS");
    puts("IGMPproxy interface inventory length boundary policy: PASS");
    puts("IGMPproxy interface descriptor capacity policy: PASS");
    puts("IGMPproxy interface ioctl failure policy: PASS");
    return 0;
}
