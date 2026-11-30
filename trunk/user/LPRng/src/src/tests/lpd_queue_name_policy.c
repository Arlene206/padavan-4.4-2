#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include <string.h>

#include "lpd_queue_name_policy.h"

static void
test_long_untrusted_queue_token_is_not_copied_to_fixed_buffer(void)
{
    char input[4096];

    memset(input, 'Q', sizeof(input) - 1);
    input[sizeof(input) - 1] = '\0';

    assert(lpd_queue_name_prepare(input) == 0);
    assert(strlen(input) == sizeof(input) - 1);
    assert(input[sizeof(input) - 2] == 'Q');
}

static void
test_trailing_request_fields_are_trimmed_in_place(void)
{
    char input[] = "LPRServer user host";

    assert(lpd_queue_name_prepare(input) == 0);
    assert(strcmp(input, "LPRServer") == 0);
}

static void
test_null_request_is_rejected(void)
{
    errno = 0;
    assert(lpd_queue_name_prepare(NULL) == -1);
    assert(errno == EINVAL);
}

int
main(void)
{
    test_long_untrusted_queue_token_is_not_copied_to_fixed_buffer();
    test_trailing_request_fields_are_trimmed_in_place();
    test_null_request_is_rejected();
    puts("LPRng queue-name bounded parsing regression: PASS");
    return 0;
}
