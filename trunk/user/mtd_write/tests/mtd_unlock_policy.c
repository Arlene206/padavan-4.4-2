#include <errno.h>
#include <stdio.h>
#include "../src/mtd_unlock_policy.h"
static int ioctl_error, close_error, ioctl_calls, close_calls, observed_fd;
static void *observed_info;
static int marker;
static int mock_ioctl(int fd, void *info)
{
    ioctl_calls++; observed_fd=fd; observed_info=info;
    if (ioctl_error) { errno=ioctl_error; return -1; }
    return 0;
}
static int mock_close(int fd)
{
    close_calls++; observed_fd=fd;
    if (close_error) { errno=close_error; return -1; }
    return 0;
}
static int fail(const char *message)
{
    fprintf(stderr,"MTD unlock failure propagation regression: FAIL: %s\n",message);
    return 1;
}
static void reset_mocks(void)
{
    ioctl_error=0; close_error=0; ioctl_calls=0; close_calls=0;
    observed_fd=-1; observed_info=NULL;
}
int main(void)
{
    int status;
    reset_mocks();
    status=mtd_unlock_and_close(mock_ioctl,mock_close,41,&marker);
    if(status!=0||ioctl_calls!=1||close_calls!=1||observed_fd!=41||observed_info!=&marker)
        return fail("successful unlock and close did not return success");
    reset_mocks(); ioctl_error=ENOTTY; errno=0;
    status=mtd_unlock_and_close(mock_ioctl,mock_close,42,&marker);
    if(status!=-1||errno!=ENOTTY||ioctl_calls!=1||close_calls!=1)
        return fail("failed MEMUNLOCK was ignored or descriptor was not closed");
    reset_mocks(); close_error=EBADF; errno=0;
    status=mtd_unlock_and_close(mock_ioctl,mock_close,43,&marker);
    if(status!=-1||errno!=EBADF||ioctl_calls!=1||close_calls!=1)
        return fail("close failure after successful unlock was ignored");
    reset_mocks(); ioctl_error=ENOTTY; close_error=EBADF; errno=0;
    status=mtd_unlock_and_close(mock_ioctl,mock_close,44,&marker);
    if(status!=-1||errno!=ENOTTY||close_calls!=1)
        return fail("close failure overwrote the primary MEMUNLOCK error");
    reset_mocks(); errno=0;
    status=mtd_unlock_and_close(NULL,mock_close,45,&marker);
    if(status!=-1||errno!=EINVAL||close_calls!=0)
        return fail("missing unlock callback was not rejected");
    if(mtd_unlock_first_error(0,ENOTTY)!=ENOTTY)
        return fail("first unlock error was not retained");
    if(mtd_unlock_first_error(ENOSPC,EBADF)!=ENOSPC)
        return fail("later partition error replaced the first error");
    if(mtd_unlock_first_error(0,0)!=EIO)
        return fail("missing open failure errno did not become EIO");
    puts("MTD unlock failure propagation regression: PASS");
    return 0;
}
