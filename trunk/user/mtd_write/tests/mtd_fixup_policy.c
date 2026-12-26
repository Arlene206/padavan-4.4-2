#include <errno.h>
#include <string.h>
#include <stdio.h>
#include "../src/mtd_fixup_policy.h"

static int fail(const char *message)
{
    fprintf(stderr,"MTD target fixup status regression: FAIL: %s\n",message);
    return 1;
}


static int mock_trx_fixup_result;
static int mock_trx_fixup_errno;
static int mock_trx_fixup_calls;
static int mock_trx_fixup_fd;
static const char *mock_trx_fixup_name;

static int mock_trx_fixup(int fd, const char *name)
{
    ++mock_trx_fixup_calls;
    mock_trx_fixup_fd = fd;
    mock_trx_fixup_name = name;
    errno = mock_trx_fixup_errno;
    return mock_trx_fixup_result;
}

static int test_jffs2_trx_fixup_result_propagation(void)
{
    mock_trx_fixup_calls = 0;
    errno = ERANGE;
    if (mtd_jffs2_trx_fixup_status(0, 7, "rootfs") != 0 ||
        errno != ERANGE || mock_trx_fixup_calls != 0)
        return 0;

    mock_trx_fixup_result = 0;
    mock_trx_fixup_errno = 0;
    errno = 0;
    if (mtd_jffs2_trx_fixup_status(mock_trx_fixup, 7, "rootfs") != 0 ||
        mock_trx_fixup_calls != 1 || mock_trx_fixup_fd != 7 ||
        mock_trx_fixup_name == 0 ||
        strcmp(mock_trx_fixup_name, "rootfs") != 0)
        return 0;

    mock_trx_fixup_result = 1;
    mock_trx_fixup_errno = 0;
    errno = 0;
    if (mtd_jffs2_trx_fixup_status(mock_trx_fixup, 7, "rootfs") != 0)
        return 0;

    mock_trx_fixup_result = -1;
    mock_trx_fixup_errno = EPERM;
    errno = 0;
    if (mtd_jffs2_trx_fixup_status(mock_trx_fixup, 7, "rootfs") != -1 ||
        errno != EPERM)
        return 0;

    mock_trx_fixup_result = -1;
    mock_trx_fixup_errno = 0;
    errno = 0;
    if (mtd_jffs2_trx_fixup_status(mock_trx_fixup, 7, "rootfs") != -1 ||
        errno != EIO)
        return 0;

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

    if (!test_jffs2_trx_fixup_result_propagation())
        return fail("JFFS2 TRX fixup failure was not propagated or errno was lost");

    puts("MTD target fixup status and JFFS2 TRX propagation regression: PASS");
    return 0;
}
