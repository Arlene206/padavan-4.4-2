#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include <string.h>

#include "manual_ddns_hostname_policy.h"
#include "rc_notify_batch_policy.h"

static int calls;
static int result;
static char last_name[32];
static char last_value[32];

static int
mock_nvram_set(const char *name, const char *value)
{
    calls++;
    snprintf(last_name, sizeof(last_name), "%s", name ? name : "");
    snprintf(last_value, sizeof(last_value), "%s", value ? value : "");
    return result;
}

static void
reset_case(int status)
{
    calls = 0;
    result = status;
    last_name[0] = '\0';
    last_value[0] = '\0';
}

static void
test_publishes_unsupported_result(void)
{
    reset_case(0);
    assert(rc_manual_ddns_publish_unsupported(mock_nvram_set) == 0);
    assert(calls == 1);
    assert(strcmp(last_name, "ddns_return_code") == 0);
    assert(strcmp(last_value, "inadyn_unsupport") == 0);
}

static void
test_nvram_failure_is_propagated_to_notification(void)
{
    reset_case(-1);
    assert(rc_manual_ddns_publish_unsupported(mock_nvram_set) == -1);
    assert(calls == 1);
    assert(rc_notify_merge_action_result(0, result) == -1);
}

static void
test_missing_setter_fails_without_side_effects(void)
{
    reset_case(0);
    assert(rc_manual_ddns_publish_unsupported(NULL) == EINVAL);
    assert(calls == 0);
}

int
main(void)
{
    test_publishes_unsupported_result();
    test_nvram_failure_is_propagated_to_notification();
    test_missing_setter_fails_without_side_effects();
    puts("Manual DDNS hostname NVRAM result propagation: PASS");
    return 0;
}
