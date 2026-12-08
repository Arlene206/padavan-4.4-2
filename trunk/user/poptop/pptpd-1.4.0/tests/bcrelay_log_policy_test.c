#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include <string.h>

#include "../bcrelay_log_policy.h"

static void
test_interface_log_uses_bounded_full_size_format(void)
{
        char output[64];
        char tiny[8];
        const char *long_name = "0123456789abcdef";
        const char *expected = "0123456789abcdef(254/2147483647/2147483647)";
        int length;

        length = bcrelay_format_interface_log(
                output, sizeof(output), long_name, 254, 2147483647, 2147483647);
        assert(length == (int)strlen(expected));
        assert(strcmp(output, expected) == 0);

        errno = 0;
        assert(bcrelay_format_interface_log(
                   tiny, sizeof(tiny), long_name, 254, 2147483647,
                   2147483647) == -1);
        assert(errno == ENOSPC);
        assert(tiny[sizeof(tiny) - 1] == '\0');
}

static void
test_dynamic_interface_filter_preserves_long_patterns(void)
{
        const char *incoming = "eth[0-9]+|br-lan|mesh-backhaul";
        const char *outgoing = "ppp[0-9]+|tun[0-9]+";
        const char *expected =
                "eth[0-9]+|br-lan|mesh-backhaul|ppp[0-9]+|tun[0-9]+";
        char *filter = NULL;

        assert(bcrelay_create_interface_filter(incoming, outgoing, &filter) == 0);
        assert(filter != NULL);
        assert(strcmp(filter, expected) == 0);
        assert(strlen(filter) > 31);
        free(filter);
}

static void
test_interface_filter_rejects_null_arguments(void)
{
        char *filter = NULL;

        errno = 0;
        assert(bcrelay_create_interface_filter(NULL, "", &filter) == -1);
        assert(errno == EINVAL);
        assert(filter == NULL);

        errno = 0;
        assert(bcrelay_create_interface_filter("eth0", NULL, &filter) == -1);
        assert(errno == EINVAL);
        assert(filter == NULL);

        errno = 0;
        assert(bcrelay_create_interface_filter("eth0", "br0", NULL) == -1);
        assert(errno == EINVAL);
}
static void
test_interface_log_rejects_invalid_destinations(void)
{
        char output[64];

        errno = 0;
        assert(bcrelay_format_interface_log(
                   NULL, sizeof(output), "br0", 0, 1, 3) == -1);
        assert(errno == EINVAL);
        errno = 0;
        assert(bcrelay_format_interface_log(
                   output, 0, "br0", 0, 1, 3) == -1);
        assert(errno == EINVAL);
        errno = 0;
        assert(bcrelay_format_interface_log(
                   output, sizeof(output), NULL, 0, 1, 3) == -1);
        assert(errno == EINVAL);
}

int
main(void)
{
        test_interface_log_uses_bounded_full_size_format();
        test_dynamic_interface_filter_preserves_long_patterns();
        test_interface_filter_rejects_null_arguments();
        test_interface_log_rejects_invalid_destinations();
        puts("bcrelay interface log formatting regression: PASS");
        return 0;
}
