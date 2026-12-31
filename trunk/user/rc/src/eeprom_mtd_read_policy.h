#ifndef EEPROM_MTD_READ_POLICY_H
#define EEPROM_MTD_READ_POLICY_H

#include <errno.h>

/*
 * Apply factory country defaults only when a key is genuinely absent or
 * empty. NVRAM backend errors must never authorize overwriting the value.
 */
static inline int
eeprom_factory_country_code_needs_default(int read_result, int read_errno,
					  const char *stored_value,
					  int *needs_default)
{
	if (!needs_default)
		return EINVAL;

	*needs_default = 0;
	if (read_result < 0)
		return read_errno > 0 ? read_errno : EIO;
	if (read_result > 1 || (read_result == 1 && !stored_value))
		return EIO;

	*needs_default = (read_result == 0 || stored_value[0] == '\0');
	return 0;
}

/* flash_mtd_read returns 0 only for a complete read. Positive values include
 * short reads and seek failures; negative values report other failures. */
static inline int
eeprom_mtd_read_complete(int read_status)
{
	return read_status == 0;
}

/* flash_mtd_write returns zero only after a successful factory write. */
static inline int
eeprom_mtd_write_complete(int write_status)
{
	return write_status == 0;
}

/* A successful MTD write is not enough when the setter also reads the
 * programmed factory value for validation/display. Propagate either failure
 * to the CLI caller instead of reporting a successful operation. */
static inline int
eeprom_mtd_write_verify_status(int write_status, int verify_status)
{
	return write_status != 0 ? write_status : verify_status;
}

/* Preserve the first failed NVRAM publication result while attempting all
 * required writes; callers must not continue with partial factory state. */
static inline int
eeprom_record_first_status(int first_status, int operation_status)
{
	return first_status != 0 ? first_status : operation_status;
}

/* Normalize NVRAM SET ioctl results; negative results carry errno. */
static inline int
eeprom_nvram_write_status(int write_result, int write_errno)
{
	if (write_result == 0)
		return 0;
	if (write_result > 0)
		return write_result;
	return write_errno > 0 ? write_errno : EIO;
}

/* Keep the explicit name for direct volatile factory-value publications. */
static inline int
eeprom_nvram_set_temp_status(int write_result, int write_errno)
{
	return eeprom_nvram_write_status(write_result, write_errno);
}

/* Reject multicast and all-zero factory MACs; locally administered unicast is valid. */
static inline int
eeprom_factory_mac_valid(const unsigned char *mac)
{
	unsigned char any_nonzero = 0;
	int i;

	if (!mac || (mac[0] & 0x01))
		return 0;
	for (i = 0; i < 6; ++i)
		any_nonzero |= mac[i];
	return any_nonzero != 0;
}

/* Factory country values must be exactly two ASCII letters. */
static inline int
eeprom_factory_country_code_valid(const char *country_code)
{
	int i;

	if (!country_code || !country_code[0] || !country_code[1] ||
	    country_code[2] != '\0')
		return 0;
	for (i = 0; i < 2; ++i) {
		unsigned char value = (unsigned char)country_code[i];

		if (!((value >= 'A' && value <= 'Z') ||
		      (value >= 'a' && value <= 'z')))
			return 0;
	}
	return 1;
}

/*
 * A transaction serializes the two country-code writes but each SET ioctl is
 * still independently applied. Compensate every attempted write on failure,
 * including the failing call (its result may not prove whether it took effect).
 * The caller supplies the original value: NULL means absent, "" means present
 * but empty. Roll back in reverse order and report rollback failure separately
 * without replacing the primary write error.
 */
typedef int (*eeprom_country_code_setter_t)(void *context,
					    const char *name,
					    const char *value);

static inline int
eeprom_country_code_apply_defaults(eeprom_country_code_setter_t set_value,
				   void *context,
				   const char *factory_code,
				   int rt_needs_default,
				   const char *rt_original,
				   int wl_needs_default,
				   const char *wl_original,
				   int *rollback_status)
{
	int status = 0, rollback = 0;
	int rt_attempted = 0, wl_attempted = 0;
	int write_status;

	if (!rollback_status)
		return EINVAL;
	*rollback_status = 0;
	if (!set_value ||
	    !eeprom_factory_country_code_valid(factory_code) ||
	    (rt_needs_default != 0 && rt_needs_default != 1) ||
	    (wl_needs_default != 0 && wl_needs_default != 1) ||
	    (rt_needs_default && rt_original && rt_original[0] != '\0') ||
	    (wl_needs_default && wl_original && wl_original[0] != '\0'))
		return EINVAL;

	if (rt_needs_default) {
		rt_attempted = 1;
		write_status = set_value(context, "rt_country_code", factory_code);
		status = write_status < 0 ? EIO : write_status;
	}
	if (status == 0 && wl_needs_default) {
		wl_attempted = 1;
		write_status = set_value(context, "wl_country_code", factory_code);
		status = write_status < 0 ? EIO : write_status;
	}
	if (status == 0)
		return 0;

	/* Include a failed SET in compensation in case the backend applied it. */
	if (wl_attempted) {
		write_status = set_value(context, "wl_country_code", wl_original);
		write_status = write_status < 0 ? EIO : write_status;
		rollback = eeprom_record_first_status(rollback, write_status);
	}
	if (rt_attempted) {
		write_status = set_value(context, "rt_country_code", rt_original);
		write_status = write_status < 0 ? EIO : write_status;
		rollback = eeprom_record_first_status(rollback, write_status);
	}
	*rollback_status = rollback;
	return status;
}

/* Accept a factory WPS PIN only when all eight bytes are decimal digits. */
static inline int
eeprom_factory_wps_pin_valid(const char *wps_pin)
{
	int i;

	if (!wps_pin)
		return 0;
	for (i = 0; i < 8; ++i) {
		unsigned char value = (unsigned char)wps_pin[i];

		if (value < '0' || value > '9')
			return 0;
	}
	return wps_pin[8] == '\0';
}


#define EEPROM_FACTORY_TXBF_PHASE_DATA_SIZE 14U

/*
 * Match MT76x2 ITxBFGetEEPROM(): it reads seven 16-bit response-phase words
 * and rejects calibration only when their bitwise AND remains 0xffff. That
 * condition is equivalent to all 14 bytes being erased (0xff).
 */
static inline int
eeprom_factory_txbf_should_enable(int read_status,
				  const unsigned char *parameters,
				  unsigned int parameter_count)
{
	unsigned int i;

	if (read_status != 0 || !parameters ||
	    parameter_count != EEPROM_FACTORY_TXBF_PHASE_DATA_SIZE)
		return 0;
	for (i = 0; i < EEPROM_FACTORY_TXBF_PHASE_DATA_SIZE; ++i) {
		if (parameters[i] != 0xff)
			return 1;
	}
	return 0;
}

#endif
