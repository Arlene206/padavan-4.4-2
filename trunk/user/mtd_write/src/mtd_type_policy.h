#ifndef MTD_TYPE_POLICY_H
#define MTD_TYPE_POLICY_H

/* Both SLC and MLC/TLC NAND expose the MEMGETBADBLOCK capability. */
static int
mtd_type_is_nand(int type, int slc_nand_type, int mlc_nand_type)
{
    return type == slc_nand_type || type == mlc_nand_type;
}

#endif
