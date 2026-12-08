#include <regex.h>
#include <stdio.h>
#include <string.h>

#include "init_mdev_device_regex_policy.h"

#define CHECK(condition) do { \
	if (!(condition)) { \
		fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__, #condition); \
		return 1; \
	} \
} while (0)

/* Match exactly as BusyBox mdev does: a whole-name POSIX ERE match. */
static int
mdev_regex_matches_device(const char *pattern, const char *device_name)
{
	regex_t compiled;
	regmatch_t range[1];
	int status, matches;

	if (!pattern || !device_name)
		return 0;
	status = regcomp(&compiled, pattern, REG_EXTENDED);
	if (status != 0)
		return 0;
	status = regexec(&compiled, device_name, 1, range, 0);
	matches = (status == 0 && range[0].rm_so == 0 &&
		   range[0].rm_eo == (regoff_t)strlen(device_name));
	regfree(&compiled);
	return matches;
}

int
main(void)
{
	CHECK(mdev_regex_matches_device(INIT_MDEV_REGEX_MMC_DISK, "mmcblk0"));
	CHECK(mdev_regex_matches_device(INIT_MDEV_REGEX_MMC_DISK, "mmcblk12"));
	CHECK(!mdev_regex_matches_device(INIT_MDEV_REGEX_MMC_DISK, "mmcblk12p10"));
	CHECK(mdev_regex_matches_device(INIT_MDEV_REGEX_MMC_PARTITION, "mmcblk0p1"));
	CHECK(mdev_regex_matches_device(INIT_MDEV_REGEX_MMC_PARTITION, "mmcblk12p10"));
	CHECK(!mdev_regex_matches_device(INIT_MDEV_REGEX_MMC_PARTITION, "mmcblk12p"));

	CHECK(mdev_regex_matches_device(INIT_MDEV_REGEX_SD_DISK, "sda"));
	CHECK(mdev_regex_matches_device(INIT_MDEV_REGEX_SD_DISK, "sdaa"));
	CHECK(!mdev_regex_matches_device(INIT_MDEV_REGEX_SD_DISK, "sdaa10"));
	CHECK(mdev_regex_matches_device(INIT_MDEV_REGEX_SD_PARTITION, "sda1"));
	CHECK(mdev_regex_matches_device(INIT_MDEV_REGEX_SD_PARTITION, "sdaa10"));
	CHECK(!mdev_regex_matches_device(INIT_MDEV_REGEX_SD_PARTITION, "sdaa"));

	CHECK(mdev_regex_matches_device(INIT_MDEV_REGEX_USB_PRINTER, "usb/lp0"));
	CHECK(mdev_regex_matches_device(INIT_MDEV_REGEX_USB_PRINTER, "usb/lp10"));
	CHECK(mdev_regex_matches_device(INIT_MDEV_REGEX_SG, "sg10"));
	CHECK(mdev_regex_matches_device(INIT_MDEV_REGEX_SR, "sr10"));
	CHECK(mdev_regex_matches_device(INIT_MDEV_REGEX_WETH, "weth10"));
	CHECK(mdev_regex_matches_device(INIT_MDEV_REGEX_WWAN, "wwan10"));
	CHECK(mdev_regex_matches_device(INIT_MDEV_REGEX_CDC_WDM, "cdc-wdm10"));
	CHECK(mdev_regex_matches_device(INIT_MDEV_REGEX_TTY_USB, "ttyUSB10"));
	CHECK(mdev_regex_matches_device(INIT_MDEV_REGEX_TTY_ACM, "ttyACM10"));
	CHECK(mdev_regex_matches_device(INIT_MDEV_REGEX_VIDEO, "video10"));

	CHECK(!mdev_regex_matches_device(INIT_MDEV_REGEX_SG, "sg"));
	CHECK(!mdev_regex_matches_device(INIT_MDEV_REGEX_TTY_USB, "ttyUSBx"));

	puts("PID 1 mdev multi-digit device and partition regex regression: PASS");
	return 0;
}
