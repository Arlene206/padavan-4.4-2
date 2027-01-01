#include <errno.h>
#include <limits.h>
#include <stdio.h>

#include "../rc_integer_parse_policy.h"

#define CHECK(condition) do { \
    if (!(condition)) { \
        fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__, #condition); \
        return 1; \
    } \
} while (0)

static int test_atoi_compatible_prefixes(void)
{
    int value = 99;

    CHECK(rc_atoi_checked("123", &value) == 0 && value == 123);
    CHECK(rc_atoi_checked("123tail", &value) == 0 && value == 123);
    CHECK(rc_atoi_checked("  -42tail", &value) == 0 && value == -42);
    CHECK(rc_atoi_checked("nonnumeric", &value) == 0 && value == 0);
    CHECK(rc_atoi_checked("", &value) == 0 && value == 0);
    CHECK(rc_atoi_checked("0x10", &value) == 0 && value == 0);
    return 0;
}

static int test_int_boundaries(void)
{
    char text[64];
    int value = 0;

    CHECK(snprintf(text, sizeof(text), "%d", INT_MAX) > 0);
    CHECK(rc_atoi_checked(text, &value) == 0 && value == INT_MAX);
    CHECK(snprintf(text, sizeof(text), "%d", INT_MIN) > 0);
    CHECK(rc_atoi_checked(text, &value) == 0 && value == INT_MIN);
    return 0;
}

static int test_out_of_range_values_fail_without_mutation(void)
{
    int value = 7654;

    errno = 0;
    CHECK(rc_atoi_checked("2147483648", &value) == -1);
    CHECK(errno == ERANGE && value == 7654);

    errno = 0;
    CHECK(rc_atoi_checked("-2147483649", &value) == -1);
    CHECK(errno == ERANGE && value == 7654);
    return 0;
}

static int test_invalid_arguments(void)
{
    int value = 17;

    errno = 0;
    CHECK(rc_atoi_checked(NULL, &value) == -1);
    CHECK(errno == EINVAL && value == 17);
    errno = 0;
    CHECK(rc_atoi_checked("18", NULL) == -1);
    CHECK(errno == EINVAL);
    return 0;
}

int main(void)
{
    CHECK(test_atoi_compatible_prefixes() == 0);
    CHECK(test_int_boundaries() == 0);
    CHECK(test_out_of_range_values_fail_without_mutation() == 0);
    CHECK(test_invalid_arguments() == 0);
    puts("RC checked atoi-compatible integer parsing: PASS");
    return 0;
}
