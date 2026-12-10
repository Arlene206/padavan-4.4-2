#include <assert.h>
#include <errno.h>
#include <stdio.h>

#include "wan_button_toggle_policy.h"

static void
check_decision(int probe_status, int interface_is_up,
               int expected_status, int expected_disconnect)
{
        int disconnect = 99;
        int status = wan_button_toggle_decide(probe_status,
                                              interface_is_up,
                                              &disconnect);

        assert(status == expected_status);
        assert(disconnect == expected_disconnect);
}

static void
test_verified_interface_state_selects_one_action(void)
{
        check_decision(0, 1, 0, 1);
        check_decision(0, 0, 0, 0);
}

static void
test_only_absent_interface_errors_keep_reconnect_semantics(void)
{
        check_decision(ENODEV, 0, 0, 0);
        check_decision(ENXIO, 0, 0, 0);
}

static void
test_probe_errors_suppress_both_wan_actions(void)
{
        check_decision(EACCES, 1, EACCES, 0);
        check_decision(EPERM, 0, EPERM, 0);
        check_decision(EIO, 1, EIO, 0);
        check_decision(EINVAL, 0, EINVAL, 0);
        check_decision(-1, 1, EIO, 0);
}

static void
test_router_mode_gate_requires_a_successful_checked_read(void)
{
        int allowed = 99;

        assert(wan_button_router_action_status(0, 0, &allowed) == 0);
        assert(allowed == 1);
        assert(wan_button_router_action_status(0, 1, &allowed) == 0);
        assert(allowed == 0);

        allowed = 99;
        assert(wan_button_router_action_status(EACCES, 0, &allowed) == EACCES);
        assert(allowed == 0);
        assert(wan_button_router_action_status(-1, 0, &allowed) == EIO);
        assert(allowed == 0);
        assert(wan_button_router_action_status(0, 2, &allowed) == EINVAL);
        assert(allowed == 0);
        assert(wan_button_router_action_status(0, 0, NULL) == EINVAL);
}

static void
test_invalid_output_is_rejected(void)
{
        assert(wan_button_toggle_decide(0, 1, NULL) == EINVAL);
}

int
main(void)
{
        test_verified_interface_state_selects_one_action();
        test_only_absent_interface_errors_keep_reconnect_semantics();
        test_probe_errors_suppress_both_wan_actions();
        test_router_mode_gate_requires_a_successful_checked_read();
        test_invalid_output_is_rejected();
        puts("WAN button toggle fail-closed policy: PASS");
        return 0;
}
