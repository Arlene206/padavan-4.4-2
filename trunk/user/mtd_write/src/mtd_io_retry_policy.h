#ifndef MTD_IO_RETRY_POLICY_H
#define MTD_IO_RETRY_POLICY_H
#include <errno.h>
#define MTD_IO_MAX_INTERRUPTS 8U
/* EAGAIN retries are opt-in; persistent no-progress interruptions are bounded. */
static int mtd_io_should_retry(unsigned int *interruptions, int retry_eagain)
{
    int error = errno;
    if (!interruptions) { errno = EINVAL; return 0; }
    if (error != EINTR && !(retry_eagain && error == EAGAIN)) return 0;
    if (*interruptions >= MTD_IO_MAX_INTERRUPTS) return 0;
    ++*interruptions;
    return 1;
}
/* Reset only after observable positive I/O progress. */
static void mtd_io_retry_progress(unsigned int *interruptions)
{
    if (interruptions) *interruptions = 0;
}
#endif
