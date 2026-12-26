#ifndef RC_EEPROM_MAC_CLI_POLICY_H
#define RC_EEPROM_MAC_CLI_POLICY_H

#include <errno.h>
#include <stddef.h>
#include <string.h>

#define RC_EEPROM_MAC_ACTION_READ  0
#define RC_EEPROM_MAC_ACTION_WRITE 1

static inline int
rc_eeprom_mac_text_status(const char *mac)
{
	size_t i;

	if (mac == NULL || strlen(mac) != 17)
		return EINVAL;

	for (i = 0; i < 17; ++i) {
		unsigned char c = (unsigned char)mac[i];

		if (i == 2 || i == 5 || i == 8 || i == 11 || i == 14) {
			if (c != ':')
				return EINVAL;
		} else if (!((c >= '0' && c <= '9') ||
			     (c >= 'a' && c <= 'f') ||
			     (c >= 'A' && c <= 'F'))) {
			return EINVAL;
		}
	}

	return 0;
}

/*
 * With no operand the EEPROM applets display the current MAC. A supplied
 * operand must be exactly one syntactically valid colon-separated address;
 * invalid input must never fall through into the read-only query path.
 */
static inline int
rc_eeprom_mac_cli_action(int argc, const char *mac, int *action_out)
{
	int status;

	if (action_out == NULL)
		return EINVAL;
	*action_out = RC_EEPROM_MAC_ACTION_READ;

	if (argc == 1)
		return 0;
	if (argc != 2)
		return EINVAL;

	status = rc_eeprom_mac_text_status(mac);
	if (status != 0)
		return status;

	*action_out = RC_EEPROM_MAC_ACTION_WRITE;
	return 0;
}

#endif /* RC_EEPROM_MAC_CLI_POLICY_H */
