#include <assert.h>
#include <errno.h>
#include <stdio.h>

#include "httpd_wan_nat_value_policy.h"

static void test_accepts_canonical_boolean_values(void)
{
    int enabled = -1;

    assert(httpd_wan_nat_value_parse("0", &enabled) == 0);
    assert(enabled == 0);
    assert(httpd_wan_nat_value_parse("1", &enabled) == 0);
    assert(enabled == 1);
}

static void test_rejects_noncanonical_values(void)
{
    static const char * const invalid[] = {
        "", "00", "01", "2", "-1", "+1", "1junk", "0junk",
        " 1", "1 ", "999999999999999999999999999999999999", NULL
    };
    size_t i;
    int enabled;

    for (i = 0; i < sizeof(invalid) / sizeof(invalid[0]); ++i) {
        enabled = 1;
        assert(httpd_wan_nat_value_parse(invalid[i], &enabled) == EINVAL);
        assert(enabled == 0);
    }
}

static void test_rejects_null_arguments(void)
{
    int enabled = 1;

    assert(httpd_wan_nat_value_parse(NULL, &enabled) == EINVAL);
    assert(enabled == 0);
    assert(httpd_wan_nat_value_parse("1", NULL) == EINVAL);
}

int main(void)
{
    test_accepts_canonical_boolean_values();
    test_rejects_noncanonical_values();
    test_rejects_null_arguments();
    puts("HTTPD WAN NAT boolean input regression: PASS");
    return 0;
}
