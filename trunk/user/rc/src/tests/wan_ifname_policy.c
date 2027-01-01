#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include <string.h>

#include "wan_ifname_policy.h"

static void
test_valid_interface_names_are_copied(void)
{
        char name[16];

        assert(wan_ifname_copy(name, sizeof(name), "eth3.2") == 0);
        assert(strcmp(name, "eth3.2") == 0);
        assert(wan_ifname_copy(name, sizeof(name), "ppp0") == 0);
        assert(strcmp(name, "ppp0") == 0);
        assert(wan_ifname_copy(name, sizeof(name), "usb_net-1") == 0);
        assert(strcmp(name, "usb_net-1") == 0);
}

static void
test_kernel_sized_boundary_is_enforced(void)
{
        char name[16];
        const char maximum_name[] = "abcdefghijklmn0";

        assert(strlen(maximum_name) == sizeof(name) - 1);
        assert(wan_ifname_copy(name, sizeof(name), maximum_name) == 0);
        assert(strcmp(name, maximum_name) == 0);

        strcpy(name, "stale");
        assert(wan_ifname_copy(name, sizeof(name), "abcdefghijklmnop") ==
               ENAMETOOLONG);
        assert(name[0] == '\0');

        strcpy(name, "stale");
        assert(wan_ifname_copy(name, 5, "eth0") == 0);
        assert(strcmp(name, "eth0") == 0);
        strcpy(name, "x");
        assert(wan_ifname_copy(name, 5, "eth00") == ENAMETOOLONG);
        assert(name[0] == '\0');
}

static void
test_empty_and_invalid_tokens_are_rejected(void)
{
        char name[16];
        const char *invalid[] = {
                "", ".", "..", "all", "default", "eth 0",
                "eth0\nrule", "eth0\t", "eth/0", "eth:0",
                "eth#0", "eth'0", "eth=0", "eth@0", NULL
        };
        size_t i;

        strcpy(name, "stale");
        assert(wan_ifname_copy(name, sizeof(name), NULL) == EINVAL);
        assert(name[0] == '\0');
        for (i = 0; invalid[i] != NULL; ++i) {
                strcpy(name, "stale");
                assert(wan_ifname_copy(name, sizeof(name), invalid[i]) == EINVAL);
                assert(name[0] == '\0');
        }
}

static void
test_checked_snapshot_preserves_read_failures(void)
{
        char name[16] = "stale";

        assert(wan_ifname_snapshot_status(EACCES, "eth0", name,
                                          sizeof(name)) == EACCES);
        assert(name[0] == '\0');
        assert(wan_ifname_snapshot_status(-1, "eth0", name,
                                          sizeof(name)) == EIO);
        assert(name[0] == '\0');
        assert(wan_ifname_snapshot_status(0, "eth0", name,
                                          sizeof(name)) == 0);
        assert(strcmp(name, "eth0") == 0);
        assert(wan_ifname_snapshot_status(0, "eth0/../x", name,
                                          sizeof(name)) == EINVAL);
        assert(name[0] == '\0');
        assert(wan_ifname_snapshot_status(0, "abcdefghijklmnop", name,
                                          sizeof(name)) == ENAMETOOLONG);
        assert(name[0] == '\0');
}

static void
test_invalid_destination_is_rejected(void)
{
        char name[4] = "old";

        assert(wan_ifname_copy(NULL, sizeof(name), "eth0") == EINVAL);
        assert(wan_ifname_copy(name, 0, "eth0") == EINVAL);
        assert(strcmp(name, "old") == 0);
}


static void
test_ndis_modem_uses_configured_usbnet_interface(void)
{
        int source = -1;
        assert(wan_ifname_source_resolve(1,0,1,1,-1,10,5,EIO,0,1,2,3,&source)==0);
        assert(source == WAN_IFNAME_SOURCE_CONFIGURED);
}

static void
test_ndis_modem_falls_back_to_manual_interface_for_non_usbnet_name(void)
{
        int source = -1;
        assert(wan_ifname_source_resolve(1,0,1,0,-1,10,5,EIO,0,1,2,3,&source)==0);
        assert(source == WAN_IFNAME_SOURCE_MANUAL);
}

static void
test_ras_modem_uses_configured_ppp_only_for_ras_unit(void)
{
        int source = -1;
        assert(wan_ifname_source_resolve(1,0,0,0,9,10,5,EIO,0,1,2,3,&source)==0);
        assert(source == WAN_IFNAME_SOURCE_RAS);
        assert(wan_ifname_source_resolve(1,0,0,0,10,10,5,EIO,0,1,2,3,&source)==0);
        assert(source == WAN_IFNAME_SOURCE_CONFIGURED);
}

static void
test_manual_ppp_uses_configured_interface_only_for_wan_unit(void)
{
        int source = -1;
        assert(wan_ifname_source_resolve(0,EIO,0,0,4,10,5,0,1,1,2,3,&source)==0);
        assert(source == WAN_IFNAME_SOURCE_PPP);
        assert(wan_ifname_source_resolve(0,EIO,0,0,5,10,5,0,1,1,2,3,&source)==0);
        assert(source == WAN_IFNAME_SOURCE_CONFIGURED);
}

static void
test_non_ppp_manual_protocol_uses_manual_interface(void)
{
        int source = -1;
        assert(wan_ifname_source_resolve(0,EIO,0,0,-1,10,5,0,4,1,2,3,&source)==0);
        assert(source == WAN_IFNAME_SOURCE_MANUAL);
}

static void
test_ifname_selector_propagates_only_relevant_snapshot_errors(void)
{
        int source = -1;
        assert(wan_ifname_source_resolve(1,EACCES,0,0,-1,10,5,EIO,0,1,2,3,&source)==EACCES);
        assert(wan_ifname_source_resolve(0,EACCES,0,0,-1,10,5,ENOENT,0,1,2,3,&source)==ENOENT);
        assert(wan_ifname_source_resolve(1,0,0,0,-1,10,5,EIO,0,1,2,3,&source)==0);
}

static void
test_ifname_selector_rejects_invalid_flags_and_thresholds(void)
{
        int source = -1;
        assert(wan_ifname_source_resolve(2,0,0,0,-1,10,5,0,4,1,2,3,&source)==EINVAL);
        assert(wan_ifname_source_resolve(0,0,0,2,-1,10,5,0,4,1,2,3,&source)==EINVAL);
        assert(wan_ifname_source_resolve(0,0,0,0,-1,0,5,0,4,1,2,3,&source)==EINVAL);
}

int
main(void)
{
        test_valid_interface_names_are_copied();
        test_kernel_sized_boundary_is_enforced();
        test_empty_and_invalid_tokens_are_rejected();
        test_checked_snapshot_preserves_read_failures();
        test_invalid_destination_is_rejected();
        test_ndis_modem_uses_configured_usbnet_interface();
        test_ndis_modem_falls_back_to_manual_interface_for_non_usbnet_name();
        test_ras_modem_uses_configured_ppp_only_for_ras_unit();
        test_manual_ppp_uses_configured_interface_only_for_wan_unit();
        test_non_ppp_manual_protocol_uses_manual_interface();
        test_ifname_selector_propagates_only_relevant_snapshot_errors();
        test_ifname_selector_rejects_invalid_flags_and_thresholds();
        puts("WAN interface-name bounds regression: PASS");
        return 0;
}
