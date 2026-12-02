#include <errno.h>
#include <stdio.h>
#include "../src/mtd_fixup_policy.h"

static int fail(const char *message)
{
    fprintf(stderr,"MTD target fixup status regression: FAIL: %s\n",message);
    return 1;
}

int main(void)
{
    errno=0;
    if(mtd_fixup_status(0)!=0 || errno!=0)
        return fail("zero return was not accepted");

    errno=ERANGE;
    if(mtd_fixup_status(1)!=0 || errno!=ERANGE)
        return fail("nonnegative return was treated as failure");

    errno=EPERM;
    if(mtd_fixup_status(-1)!=-1 || errno!=EPERM)
        return fail("callback errno was not preserved");

    errno=0;
    if(mtd_fixup_status(-1)!=-1 || errno!=EIO)
        return fail("missing callback errno did not become EIO");

    errno=0;
    if(mtd_fixup_status(-7)!=-1 || errno!=EIO)
        return fail("negative callback result was ignored");

    puts("MTD target fixup status regression: PASS");
    return 0;
}
