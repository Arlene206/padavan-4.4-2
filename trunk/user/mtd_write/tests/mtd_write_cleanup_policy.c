#include <errno.h>
#include <stdio.h>
#include "../src/mtd_write_cleanup_policy.h"
static int close_error, close_calls, free_calls, closed_fd;
static void *freed_pointer;
static int mock_close(int fd)
{
    close_calls++; closed_fd=fd;
    if(close_error){errno=close_error;return -1;}
    return 0;
}
static void mock_free(void *pointer){free_calls++;freed_pointer=pointer;}
static int fail(const char *message)
{
    fprintf(stderr,"MTD write cleanup regression: FAIL: %s\n",message);return 1;
}
static void reset(void)
{
    close_error=close_calls=free_calls=0;closed_fd=-1;freed_pointer=NULL;
}
int main(void)
{
    char owned[]="mtd0:mtd1";
    reset();errno=0;
    if(mtd_write_cleanup_failure(mock_close,mock_free,23,owned,ENOSPC)!=-1||
       errno!=ENOSPC||close_calls!=1||closed_fd!=23||
       free_calls!=1||freed_pointer!=owned)
        return fail("primary error or cleanup calls were not preserved");
    reset();close_error=EBADF;errno=0;
    if(mtd_write_cleanup_failure(mock_close,mock_free,24,owned,EIO)!=-1||
       errno!=EIO||close_calls!=1||free_calls!=1)
        return fail("close error overwrote the primary I/O error");
    reset();errno=0;
    if(mtd_write_cleanup_failure(mock_close,mock_free,-1,owned,0)!=-1||
       errno!=EIO||close_calls!=0||free_calls!=1)
        return fail("already-closed descriptor cleanup was not supported");
    reset();errno=0;
    if(mtd_write_cleanup_failure(NULL,mock_free,25,owned,EIO)!=-1||
       errno!=EINVAL||close_calls!=0||free_calls!=0)
        return fail("missing cleanup callback was not rejected");
    puts("MTD write cleanup regression: PASS");return 0;
}
