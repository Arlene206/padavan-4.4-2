#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../src/mtd_strdup_policy.h"

static int duplicate_error;

static char *
mock_duplicate(const char *source)
{
    size_t length;
    char *copy;

    if (duplicate_error) {
        errno = duplicate_error;
        return NULL;
    }
    length = strlen(source) + 1;
    copy = malloc(length);
    if (copy)
        memcpy(copy, source, length);
    return copy;
}

static char *
mock_duplicate_without_errno(const char *source)
{
    (void)source;
    return NULL;
}

static int
fail(const char *message)
{
    fprintf(stderr, "MTD device-list allocation regression: FAIL: %s\n",
            message);
    return 1;
}

int
main(void)
{
    char *copy = NULL;

    errno = EBUSY;
    if (mtd_strdup_checked(mock_duplicate, "mtd0:mtd1", &copy) < 0)
        return fail("valid device list could not be copied");
    if (!copy || strcmp(copy, "mtd0:mtd1") != 0)
        return fail("copied device list content changed");
    free(copy);

    errno = 0;
    duplicate_error = ENOMEM;
    if (mtd_strdup_checked(mock_duplicate, "mtd0:mtd1", &copy) != -1 ||
        errno != ENOMEM || copy != NULL)
        return fail("allocator ENOMEM was not propagated");

    errno = EBUSY;
    duplicate_error = 0;
    if (mtd_strdup_checked(mock_duplicate_without_errno, "mtd0", &copy) != -1 ||
        errno != ENOMEM || copy != NULL)
        return fail("missing allocator errno did not become ENOMEM");

    errno = 0;
    if (mtd_strdup_checked(NULL, "mtd0", &copy) != -1 || errno != EINVAL)
        return fail("null allocator was accepted");
    if (mtd_strdup_checked(mock_duplicate, NULL, &copy) != -1 || errno != EINVAL)
        return fail("null input was accepted");
    if (mtd_strdup_checked(mock_duplicate, "mtd0", NULL) != -1 || errno != EINVAL)
        return fail("null output pointer was accepted");

    puts("MTD device-list allocation regression: PASS");
    return 0;
}
