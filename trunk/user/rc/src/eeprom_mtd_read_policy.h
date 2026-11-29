#ifndef EEPROM_MTD_READ_POLICY_H
#define EEPROM_MTD_READ_POLICY_H

/* flash_mtd_read returns 0 only for a complete read. Positive values include
 * short reads and seek failures; negative values report other failures. */
static inline int
eeprom_mtd_read_complete(int read_status)
{
	return read_status == 0;
}

#endif
