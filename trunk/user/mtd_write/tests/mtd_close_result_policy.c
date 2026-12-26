#include <errno.h>
#include <stdio.h>
#include "../src/mtd_close_result_policy.h"
static int fail(const char *message)
{
    fprintf(stderr,"MTD close error precedence regression: FAIL: %s\n",message);
    return 1;
}
int main(void)
{
    int result_errno = 0;
    if (mtd_close_result(-1,EIO,-1,EBADF,&result_errno)!=-1 ||
        result_errno!=EIO)
        return fail("close failure replaced the original erase error");
    if (mtd_close_result(-1,0,0,0,&result_errno)!=-1 ||
        result_errno!=EIO)
        return fail("missing primary errno did not become EIO");
    if (mtd_close_result(0,0,-1,EBADF,&result_errno)!=-1 ||
        result_errno!=EBADF)
        return fail("close failure after successful MTD preflight was ignored");
    if (mtd_close_result(0,0,0,0,&result_errno)!=0 || result_errno!=0)
        return fail("successful erase/close reported failure");
    errno=0;
    if (mtd_close_result(0,0,0,0,NULL)!=-1 || errno!=EINVAL)
        return fail("missing errno output was accepted");
    puts("MTD close error precedence regression: PASS");
    return 0;
}
