#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "pppd_callfile_path_policy.h"
#include "pptp_phone_policy.h"

static void
test_pptp_phone_number_empty_and_zero_padding(void)
{
    unsigned char output[64];
    size_t length;
    size_t i;

    memset(output, 0x7f, sizeof(output));
    length = pptp_phone_number_copy(output, sizeof(output), "");
    assert(length == 0);
    for (i = 0; i < sizeof(output); ++i)
        assert(output[i] == 0);

    memset(output, 0x7f, sizeof(output));
    length = pptp_phone_number_copy(output, sizeof(output), "123");
    assert(length == 3);
    assert(memcmp(output, "123", 3) == 0);
    for (i = 3; i < sizeof(output); ++i)
        assert(output[i] == 0);
}

static void
test_pptp_phone_number_exact_capacity_is_terminated(void)
{
    unsigned char output[64];
    char exact[65];
    size_t length;

    memset(exact, '2', sizeof(exact) - 1);
    exact[sizeof(exact) - 1] = '\0';
    length = pptp_phone_number_copy(output, sizeof(output), exact);
    assert(length == sizeof(output) - 1);
    assert(output[sizeof(output) - 1] == '\0');
}

static void
test_pptp_phone_number_does_not_narrow_before_clamping(void)
{
    unsigned char output[64];
    char very_long[65537];
    size_t length;

    memset(very_long, '8', sizeof(very_long) - 1);
    very_long[sizeof(very_long) - 1] = '\0';

    length = pptp_phone_number_copy(output, sizeof(output), very_long);
    assert(length == sizeof(output) - 1);
    assert(output[0] == '8');
    assert(output[sizeof(output) - 1] == '\0');
}

static void
test_callfile_path_join(void)
{
    char *path = NULL;

    assert(pppd_callfile_path_create("/etc/ppp/peers/", "wan0",
                                     &path) == 0);
    assert(strcmp(path, "/etc/ppp/peers/wan0") == 0);
    free(path);

    path = NULL;
    assert(pppd_callfile_path_create("/etc/ppp/peers/", "provider/wan0",
                                     &path) == 0);
    assert(strcmp(path, "/etc/ppp/peers/provider/wan0") == 0);
    free(path);
}

static void
test_callfile_path_rejects_escape_components(void)
{
    static const char *const invalid_names[] = {
        "", "/etc/passwd", "../secret", "provider/../secret",
        "provider/..", "provider/../", "a/../../b"
    };
    size_t i;

    for (i = 0; i < sizeof(invalid_names) / sizeof(invalid_names[0]); ++i) {
        char *path = NULL;
        errno = 0;
        assert(pppd_callfile_path_create("/etc/ppp/peers/",
                                         invalid_names[i], &path) == -1);
        assert(errno == EINVAL);
        assert(path == NULL);
    }
}

static void
test_callfile_path_allows_non_parent_components(void)
{
    assert(pppd_callfile_peer_name_valid("..wan"));
    assert(pppd_callfile_peer_name_valid("provider..backup/wan0"));
    assert(pppd_callfile_peer_name_valid("provider/wan0"));
    assert(!pppd_callfile_peer_name_valid(NULL));
}

static void
test_callfile_path_size_checks_overflow(void)
{
    size_t required = 0;

    assert(pppd_callfile_path_size(1, 3, &required) == 0);
    assert(required == 5);

    errno = 0;
    assert(pppd_callfile_path_size(1, (size_t)-1, &required) == -1);
    assert(errno == EOVERFLOW);

    errno = 0;
    assert(pppd_callfile_path_size((size_t)-1, 1, &required) == -1);
    assert(errno == EOVERFLOW);
}

int
main(void)
{
    test_pptp_phone_number_empty_and_zero_padding();
    test_pptp_phone_number_exact_capacity_is_terminated();
    test_pptp_phone_number_does_not_narrow_before_clamping();
    test_callfile_path_join();
    test_callfile_path_rejects_escape_components();
    test_callfile_path_allows_non_parent_components();
    test_callfile_path_size_checks_overflow();

    puts("PPPD dial-number and peer-options path policy: PASS");
    return 0;
}
