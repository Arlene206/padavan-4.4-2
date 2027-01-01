#include <assert.h>
#include <errno.h>
#include <stddef.h>
#include <stdio.h>

#include "../comgt_baud_policy.h"

static void test_valid_rates_and_suffix_offsets(void)
{
    int baud = -1;
    size_t suffix = 99;

    assert(comgt_baud_parse("115200n81", &baud, &suffix) == 0);
    assert(baud == 115200 && suffix == 6);
    assert(comgt_baud_parse("4000000", &baud, &suffix) == 0);
    assert(baud == 4000000 && suffix == 7);
    assert(comgt_baud_parse("0n8", &baud, &suffix) == 0);
    assert(baud == 0 && suffix == 1);
    /* Preserve the legacy B0 form with no leading decimal digits. */
    assert(comgt_baud_parse("n81", &baud, &suffix) == 0);
    assert(baud == 0 && suffix == 0);
}

static void test_oversized_rates_fail_without_changing_outputs(void)
{
    int baud = 123;
    size_t suffix = 456;

    errno = 0;
    assert(comgt_baud_parse("4000001n81", &baud, &suffix) == -1);
    assert(errno == ERANGE);
    assert(baud == 123 && suffix == 456);

    errno = 0;
    assert(comgt_baud_parse("9999999999999999999n81", &baud, &suffix) == -1);
    assert(errno == ERANGE);
    assert(baud == 123 && suffix == 456);
}

static void test_invalid_arguments(void)
{
    int baud = 0;
    size_t suffix = 0;

    errno = 0;
    assert(comgt_baud_parse(NULL, &baud, &suffix) == -1);
    assert(errno == EINVAL);
    errno = 0;
    assert(comgt_baud_parse("9600", NULL, &suffix) == -1);
    assert(errno == EINVAL);
    errno = 0;
    assert(comgt_baud_parse("9600", &baud, NULL) == -1);
    assert(errno == EINVAL);
}

int main(void)
{
    test_valid_rates_and_suffix_offsets();
    test_oversized_rates_fail_without_changing_outputs();
    test_invalid_arguments();
    puts("COMGT baud-rate overflow regression: PASS");
    return 0;
}
