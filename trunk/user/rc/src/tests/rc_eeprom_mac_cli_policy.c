#include <assert.h>
#include <errno.h>
#include <stdio.h>

#include "rc_eeprom_mac_cli_policy.h"

static void
check_action(int argc, const char *mac, int expected_status,
	     int expected_action)
{
	int action = -1;

	assert(rc_eeprom_mac_cli_action(argc, mac, &action) == expected_status);
	if (expected_status == 0)
		assert(action == expected_action);
	else
		assert(action == RC_EEPROM_MAC_ACTION_READ);
}

int
main(void)
{
	check_action(1, NULL, 0, RC_EEPROM_MAC_ACTION_READ);
	check_action(2, "00:11:22:33:44:55", 0, RC_EEPROM_MAC_ACTION_WRITE);
	check_action(2, "aa:bb:cc:dd:ee:ff", 0, RC_EEPROM_MAC_ACTION_WRITE);
	check_action(2, "00-11-22-33-44-55", EINVAL, RC_EEPROM_MAC_ACTION_READ);
	check_action(2, "0011.2233.4455", EINVAL, RC_EEPROM_MAC_ACTION_READ);
	check_action(2, "00:11:22:33:44:5g", EINVAL, RC_EEPROM_MAC_ACTION_READ);
	check_action(2, "00:11:22:33:44:5", EINVAL, RC_EEPROM_MAC_ACTION_READ);
	check_action(2, "", EINVAL, RC_EEPROM_MAC_ACTION_READ);
	check_action(2, NULL, EINVAL, RC_EEPROM_MAC_ACTION_READ);
	check_action(3, "00:11:22:33:44:55", EINVAL, RC_EEPROM_MAC_ACTION_READ);
	check_action(0, NULL, EINVAL, RC_EEPROM_MAC_ACTION_READ);
	assert(rc_eeprom_mac_cli_action(1, NULL, NULL) == EINVAL);
	assert(rc_eeprom_mac_text_status(NULL) == EINVAL);

	puts("EEPROM MAC CLI argument validation regression: PASS");
	return 0;
}
