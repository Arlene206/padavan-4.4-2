#include <stdio.h>
#include "process_io_retry_policy.h"
#include "shutils_stdio_retry_policy.h"

int
main(void)
{
    unsigned int interruptions = 123;

    process_io_retry_progress(&interruptions);
    if (interruptions != 0)
        return 1;
    if (process_io_retry_interrupted(&interruptions) != 0)
        return 2;
    if (interruptions != 1)
        return 3;
    process_io_retry_progress(NULL);

    if (!shutils_stdio_retry_item_is_safe(1U) ||
        shutils_stdio_retry_item_is_safe(0U) ||
        shutils_stdio_retry_item_is_safe(2U) ||
        shutils_stdio_retry_item_is_safe(sizeof(unsigned int)))
        return 4;

    puts("Shared stdio retry progress and item-boundary policy: PASS");
    return 0;
}
