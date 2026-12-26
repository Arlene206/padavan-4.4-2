#ifndef HTTPD_WAN_NAT_VALUE_POLICY_H
#define HTTPD_WAN_NAT_VALUE_POLICY_H

#include <errno.h>
#include <string.h>

/* WAN NAT is a binary switch; do not let atoi() silently accept junk. */
static inline int
httpd_wan_nat_value_parse(const char *text, int *enabled)
{
    if (!enabled)
        return EINVAL;

    *enabled = 0;
    if (!text)
        return EINVAL;
    if (strcmp(text, "0") == 0)
        return 0;
    if (strcmp(text, "1") == 0) {
        *enabled = 1;
        return 0;
    }

    return EINVAL;
}

#endif /* HTTPD_WAN_NAT_VALUE_POLICY_H */
