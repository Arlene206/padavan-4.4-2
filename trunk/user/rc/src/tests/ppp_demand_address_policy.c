#include "ppp_demand_address_policy.h"

#include <stdio.h>

#define CHECK(condition) do { \
    if (!(condition)) { \
        fprintf(stderr, "FAIL %s:%d: %s\\n", __FILE__, __LINE__, #condition); \
        return 1; \
    } \
} while (0)

int
main(void)
{
    int present = 9;

    CHECK(ppp_demand_local_address_status(0, 0, &present) == 0);
    CHECK(present == 1);

    present = 9;
    CHECK(ppp_demand_local_address_status(-1, EADDRNOTAVAIL, &present) == 0);
    CHECK(present == 0);

    present = 9;
    CHECK(ppp_demand_local_address_status(-1, EACCES, &present) == EACCES);
    CHECK(present == 0);

    present = 9;
    CHECK(ppp_demand_local_address_status(-1, EIO, &present) == EIO);
    CHECK(present == 0);

    present = 9;
    CHECK(ppp_demand_local_address_status(-1, 0, &present) == EIO);
    CHECK(present == 0);

    CHECK(ppp_demand_local_address_status(-1, ENODEV, &present) == ENODEV);
    CHECK(ppp_demand_local_address_status(-1, 0, NULL) == EINVAL);

    CHECK(ppp_demand_peer_address_status(0, 0) == 0);
    CHECK(ppp_demand_peer_address_status(-1, EADDRNOTAVAIL) == EADDRNOTAVAIL);
    CHECK(ppp_demand_peer_address_status(-1, EACCES) == EACCES);
    CHECK(ppp_demand_peer_address_status(-1, 0) == EIO);

    puts("demand PPP address probe error policy: PASS");
    return 0;
}
