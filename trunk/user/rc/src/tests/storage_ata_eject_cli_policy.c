#include <assert.h>
#include <errno.h>
#include <stdio.h>

#include "storage_ata_eject_cli_policy.h"

int
main(void)
{
	assert(storage_ata_eject_cli_argument_status(1) == 0);
	assert(storage_ata_eject_cli_argument_status(2) == 0);
	assert(storage_ata_eject_cli_argument_status(0) == EINVAL);
	assert(storage_ata_eject_cli_argument_status(3) == EINVAL);
	assert(storage_ata_eject_cli_argument_status(4) == EINVAL);

	puts("ATA eject CLI optional-device argument regression: PASS");
	return 0;
}
