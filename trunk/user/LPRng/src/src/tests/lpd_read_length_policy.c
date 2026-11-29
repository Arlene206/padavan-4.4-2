#include <assert.h>
#include <errno.h>
#include <stddef.h>
#include <stdio.h>
#include "lpd_read_length_policy.h"

static void expect_invalid(const unsigned char *parameters, size_t parameter_length)
{
    unsigned int length = 0x12345678U;
    errno = 0;
    assert(lpd_decode_read_length(parameters, parameter_length, &length) == -1);
    assert(errno == EINVAL);
    assert(length == 0x12345678U);
}

static void expect_length(unsigned int low, unsigned int high, unsigned int expected)
{
    const unsigned char parameters[2] = {(unsigned char)low, (unsigned char)high};
    unsigned int length = 0;
    assert(lpd_decode_read_length(parameters, sizeof(parameters), &length) == 0);
    assert(length == expected);
}

int main(void)
{
    const unsigned char one[1] = {0x80U};
    const unsigned char three[3] = {0x01U, 0x02U, 0x03U};
    expect_invalid(NULL, 2U);
    expect_invalid(one, 0U);
    expect_invalid(one, 1U);
    expect_invalid(three, 3U);
    expect_length(0x80U, 0x00U, 128U);
    expect_length(0xffU, 0x7fU, 32767U);
    expect_length(0x00U, 0x80U, 32768U);
    expect_length(0xffU, 0xffU, 65535U);
    puts("LPD READ command length validation regression: PASS");
    return 0;
}
