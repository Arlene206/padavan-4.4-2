#include <stdio.h>
#include "../src/mtd_type_policy.h"

static int
fail(const char *message)
{
    fprintf(stderr, "MTD NAND type classification regression: FAIL: %s\n",
            message);
    return 1;
}

int
main(void)
{
    /* Linux MTD ABI values: NOR=3, SLC NAND=4, MLC/TLC NAND=8. */
    if (!mtd_type_is_nand(4, 4, 8))
        return fail("SLC NAND was not classified as NAND");
    if (!mtd_type_is_nand(8, 4, 8))
        return fail("MLC/TLC NAND was not classified as NAND");
    if (mtd_type_is_nand(3, 4, 8))
        return fail("NOR flash was incorrectly classified as NAND");
    if (mtd_type_is_nand(6, 4, 8))
        return fail("DataFlash was incorrectly classified as NAND");
    if (mtd_type_is_nand(7, 4, 8))
        return fail("UBI volume type was incorrectly classified as raw NAND");
    if (mtd_type_is_nand(0, 4, 8))
        return fail("absent MTD type was incorrectly classified as NAND");

    puts("MTD NAND type classification regression: PASS");
    return 0;
}
