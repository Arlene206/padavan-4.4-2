#ifndef FLASH_MTD_DEVICE_NAME_POLICY_H
#define FLASH_MTD_DEVICE_NAME_POLICY_H

#include <limits.h>

/*
 * A decimal signed int needs fewer characters than its bit width, including
 * a possible sign. Include the prefix's terminating NUL in both capacities.
 * This keeps every representable MTD index from truncating its device path
 * or its diagnostic label.
 */
#define FLASH_MTD_DEVICE_PATH_SIZE (sizeof("/dev/mtd") + sizeof(int) * CHAR_BIT)
#define FLASH_MTD_DEVICE_NAME_SIZE (sizeof("mtd") + sizeof(int) * CHAR_BIT)

#endif /* FLASH_MTD_DEVICE_NAME_POLICY_H */
