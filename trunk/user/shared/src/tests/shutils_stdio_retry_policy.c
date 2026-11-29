#include <stdio.h>
#include "process_io_retry_policy.h"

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
    puts("Shared stdio retry progress reset: PASS");
    return 0;
}
