#ifndef EEPROM_MTD_READ_POLICY_H
#define EEPROM_MTD_READ_POLICY_H

/* flash_mtd_read returns 0 only for a complete read. Positive values include
 * short reads and seek failures; negative values report other failures. */
static inline int
eeprom_mtd_read_complete(int read_status)
{
	return read_status == 0;
}

/* Preserve the first failed NVRAM publication result while attempting all
 * required writes; callers must not continue with partial factory state. */
static inline int
eeprom_record_first_status(int first_status, int operation_status)
{
	return first_status != 0 ? first_status : operation_status;
}

#endif
