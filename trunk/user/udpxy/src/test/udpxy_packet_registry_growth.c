/* GNU89 regression tests for UDPXY packet registry growth arithmetic. */
#include <errno.h>
#include <stdint.h>
#include <stdio.h>

#include "udpxy_packet_registry_policy.h"

#define CHECK(condition) do { \
    if (!(condition)) { \
        fprintf(stderr, "%s:%d: check failed: %s\n", __FILE__, __LINE__, #condition); \
        return __LINE__; \
    } \
} while (0)

static int
test_registry_growth_doubles_available_capacity(void)
{
    size_t next = 0U;

    CHECK(udpxy_packet_registry_next_capacity(8U, 8U, 16U,
                                               (size_t)INT32_MAX, &next));
    CHECK(next == 16U);
    return 0;
}

static int
test_registry_growth_saturates_at_signed_capacity_limit(void)
{
    size_t next = 0U;

    CHECK(udpxy_packet_registry_next_capacity(8U, 8U, 1U, 10U, &next));
    CHECK(next == 10U);
    return 0;
}

static int
test_registry_growth_rejects_invalid_state(void)
{
    size_t next = 123U;

    errno = 0;
    CHECK(!udpxy_packet_registry_next_capacity(0U, 0U, 1U, 10U, &next));
    CHECK(errno == EINVAL);
    CHECK(next == 123U);

    errno = 0;
    CHECK(!udpxy_packet_registry_next_capacity(8U, 7U, 1U, 10U, &next));
    CHECK(errno == EINVAL);
    CHECK(next == 123U);

    errno = 0;
    CHECK(!udpxy_packet_registry_next_capacity(11U, 11U, 1U, 10U, &next));
    CHECK(errno == EINVAL);
    CHECK(next == 123U);
    return 0;
}

static int
test_registry_growth_rejects_capacity_and_allocation_overflow(void)
{
    size_t next = 321U;
    size_t maximum = (size_t)INT32_MAX;

    errno = 0;
    CHECK(!udpxy_packet_registry_next_capacity(maximum, maximum, 1U,
                                                maximum, &next));
    CHECK(errno == EOVERFLOW);
    CHECK(next == 321U);

    errno = 0;
    CHECK(!udpxy_packet_registry_next_capacity(
        2U, 2U, ((size_t)-1) / 2U + 1U, (size_t)-1, &next));
    CHECK(errno == EOVERFLOW);
    CHECK(next == 321U);
    return 0;
}

int
main(void)
{
    int rc;

    rc = test_registry_growth_doubles_available_capacity();
    if( rc ) return rc;
    rc = test_registry_growth_saturates_at_signed_capacity_limit();
    if( rc ) return rc;
    rc = test_registry_growth_rejects_invalid_state();
    if( rc ) return rc;
    rc = test_registry_growth_rejects_capacity_and_allocation_overflow();
    if( rc ) return rc;

    puts("UDPXY packet registry growth regression: PASS");
    return 0;
}
