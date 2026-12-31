#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include <string.h>

#include "lanauth_redirect_policy.h"

static void
test_valid_redirect_replaces_gateway(void)
{
    char gateway[17] = "10.0.0.1";
    const char redirect[] = "192.0.2.11";

    assert(lanauth_redirect_gateway_replace(
        gateway, sizeof(gateway), redirect, sizeof(redirect) - 1) == 0);
    assert(strcmp(gateway, redirect) == 0);
}

static void
test_invalid_redirect_preserves_gateway(void)
{
    char gateway[17] = "10.0.0.1";
    const char invalid[] = "not-an-ip";

    assert(lanauth_redirect_gateway_replace(
        gateway, sizeof(gateway), invalid, sizeof(invalid) - 1) == EINVAL);
    assert(strcmp(gateway, "10.0.0.1") == 0);
}

static void
test_embedded_nul_preserves_gateway(void)
{
    char gateway[17] = "10.0.0.1";
    const char invalid[] = { '1', '9', '2', '.', '0', '\0', '.', '1' };

    assert(lanauth_redirect_gateway_replace(
        gateway, sizeof(gateway), invalid, sizeof(invalid)) == EINVAL);
    assert(strcmp(gateway, "10.0.0.1") == 0);
}

static void
test_address_rejected_by_legacy_connect_parser_preserves_gateway(void)
{
    char gateway[17] = "10.0.0.1";
    const char invalid[] = "255.255.255.255";

    assert(lanauth_redirect_gateway_replace(
        gateway, sizeof(gateway), invalid, sizeof(invalid) - 1) == EINVAL);
    assert(strcmp(gateway, "10.0.0.1") == 0);
}

static void
test_invalid_length_and_capacity_preserve_gateway(void)
{
    char gateway[17] = "10.0.0.1";
    char small_gateway[8] = "10.0.0";
    const char valid[] = "192.0.2.11";
    const char short_value[] = "1.2.3";

    assert(lanauth_redirect_gateway_replace(
        gateway, sizeof(gateway), short_value, sizeof(short_value) - 1) == EINVAL);
    assert(lanauth_redirect_gateway_replace(
        gateway, sizeof(gateway), valid, 16) == EINVAL);
    assert(lanauth_redirect_gateway_replace(
        small_gateway, sizeof(small_gateway), valid, sizeof(valid) - 1) == EINVAL);
    assert(strcmp(gateway, "10.0.0.1") == 0);
    assert(strcmp(small_gateway, "10.0.0") == 0);
}

int
main(void)
{
    test_valid_redirect_replaces_gateway();
    test_invalid_redirect_preserves_gateway();
    test_embedded_nul_preserves_gateway();
    test_address_rejected_by_legacy_connect_parser_preserves_gateway();
    test_invalid_length_and_capacity_preserve_gateway();
    puts("lanauth remote gateway redirect policy: PASS");
    return 0;
}
