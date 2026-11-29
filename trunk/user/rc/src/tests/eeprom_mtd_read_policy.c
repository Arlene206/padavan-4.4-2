#include <stdio.h>

#include "eeprom_mtd_read_policy.h"

#define CHECK(condition) do { \
	if (!(condition)) { \
		fprintf(stderr, "%s:%d: check failed: %s\n", __FILE__, __LINE__, #condition); \
		return 1; \
	} \
} while (0)

int
main(void)
{
	CHECK(eeprom_mtd_read_complete(0));
	CHECK(!eeprom_mtd_read_complete(1));  /* Short read. */
	CHECK(!eeprom_mtd_read_complete(3));  /* lseek failure is positive. */
	CHECK(!eeprom_mtd_read_complete(-1));
	CHECK(!eeprom_mtd_read_complete(-2));
	CHECK(!eeprom_mtd_read_complete(-4));

	CHECK(eeprom_record_first_status(0, 0) == 0);
	CHECK(eeprom_record_first_status(0, -1) == -1);
	CHECK(eeprom_record_first_status(0, 17) == 17);
	CHECK(eeprom_record_first_status(-5, -1) == -5);
	CHECK(eeprom_record_first_status(23, -1) == 23);
	puts("EEPROM full-read result policy: PASS");
	return 0;
}
