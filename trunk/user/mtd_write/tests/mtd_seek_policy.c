#include <errno.h>
#include <stdio.h>
#include <sys/types.h>
#include "../src/mtd_seek_policy.h"
static off_t mock_result;
static int mock_error, mock_calls, mock_fd, mock_whence;
static int mock_interruptions;
static int mock_errno_less_failure;
static off_t mock_offset;
static off_t mock_lseek(int fd, off_t offset, int whence)
{
    mock_calls++; mock_fd=fd; mock_offset=offset; mock_whence=whence;
    if (mock_interruptions > 0) { --mock_interruptions; errno=EINTR; return (off_t)-1; }
    if (mock_errno_less_failure) { mock_errno_less_failure=0; return (off_t)-1; }
    if (mock_error) { errno=mock_error; return (off_t)-1; }
    return mock_result;
}
static int fail(const char *message)
{
    fprintf(stderr,"MTD seek failure propagation regression: FAIL: %s\n",message);
    return 1;
}
int main(void)
{
    int status;
    mock_calls=0; mock_error=0; mock_result=(off_t)1234;
    status=mtd_seek_absolute(mock_lseek,7,(size_t)1234);
    if(status!=0||mock_calls!=1||mock_fd!=7||mock_offset!=(off_t)1234||mock_whence!=SEEK_SET)
        return fail("absolute seek did not preserve the exact requested offset");

    mock_calls=0; mock_interruptions=2; mock_error=0; mock_result=(off_t)2048;
    errno=0;
    status=mtd_seek_absolute(mock_lseek,14,(size_t)2048);
    if(status!=0||mock_calls!=3||mock_fd!=14||mock_offset!=(off_t)2048||mock_whence!=SEEK_SET)
        return fail("absolute seek did not recover from transient EINTR");

    mock_calls=0; mock_interruptions=(int)MTD_IO_MAX_INTERRUPTS+1; mock_error=0;
    errno=0;
    status=mtd_seek_absolute(mock_lseek,15,(size_t)8192);
    if(status!=-1||errno!=EINTR||mock_calls!=(int)MTD_IO_MAX_INTERRUPTS+1)
        return fail("persistent absolute-seek EINTR was not bounded");
    mock_calls=0; mock_interruptions=0; mock_error=EIO; errno=0;
    status=mtd_seek_absolute(mock_lseek,8,(size_t)4096);
    if(status!=-1||errno!=EIO||mock_calls!=1)
        return fail("absolute seek error was ignored");
    mock_calls=0; mock_error=0; mock_result=(off_t)4095; errno=0;
    status=mtd_seek_absolute(mock_lseek,9,(size_t)4096);
    if(status!=-1||errno!=EIO||mock_calls!=1)
        return fail("absolute seek that landed at the wrong offset was accepted");
    mock_calls=0; mock_error=ESPIPE; errno=0;
    status=mtd_seek_relative(mock_lseek,10,(off_t)65536);
    if(status!=-1||errno!=ESPIPE||mock_calls!=1||mock_whence!=SEEK_CUR||mock_offset!=(off_t)65536)
        return fail("bad-block relative seek error was ignored");

    mock_calls=0; mock_error=0; mock_errno_less_failure=1; errno=EACCES;
    status=mtd_seek_relative(mock_lseek,16,(off_t)32768);
    if(status!=-1||errno!=EIO||mock_calls!=1||mock_whence!=SEEK_CUR)
        return fail("relative seek failure without errno was not normalized");

    mock_calls=0; mock_error=0; mock_result=(off_t)81920;
    status=mtd_seek_relative(mock_lseek,11,(off_t)65536);
    if(status!=0||mock_calls!=1||mock_whence!=SEEK_CUR)
        return fail("successful bad-block relative seek was rejected");
    errno=0; status=mtd_seek_absolute(mock_lseek,12,(size_t)-1);
    if(status!=-1||errno!=EOVERFLOW)
        return fail("absolute offset that cannot fit in off_t was accepted");
    errno=0; status=mtd_seek_absolute(NULL,13,(size_t)1);
    if(status!=-1||errno!=EINVAL)
        return fail("missing seek operation was not rejected");
    puts("MTD seek failure propagation regression: PASS");
    return 0;
}
