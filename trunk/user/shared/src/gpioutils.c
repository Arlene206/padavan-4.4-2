#include <string.h>
#include <dirent.h>
#include "gpioutils.h"
#include "gpio_scan_cache_policy.h"

const char* led_to_name(int led)
{
	switch (led)
	{
		case LED_PWR:
			return "power";
		case LED_WIFI:
			return "wifi";
		case LED_SW2G:
			return "sw2g";
		case LED_SW5G:
			return "sw5g";
		case LED_WAN:
			return "wan";
		case LED_LAN:
			return "lan";
		case LED_USB:
			return "usb";
		case LED_USB2:
			return "usb2";
		case LED_ROUTER:
			return "router";
		default:
			break;
	}
	return NULL;
}

static int
gpio_scan_led_devices(void *context, int *discovered_mask)
{
	const char *leds_dir = "/sys/devices/platform/leds/leds";
	DIR *dp;
	struct dirent *dirp;
	int found_leds = 0;
	int scan_status;

	(void)context;
	if (!discovered_mask)
		return EINVAL;
	dp = opendir(leds_dir);
	if (!dp)
		return errno > 0 ? errno : EIO;

	errno = 0;
	while ((dirp = readdir(dp)) != NULL)
	{
		if (dirp->d_type == DT_DIR) {
			if (!strcmp(dirp->d_name, "power"))
				found_leds |= LED_PWR;
			else if (!strcmp(dirp->d_name, "wifi"))
				found_leds |= LED_WIFI;
			else if (!strcmp(dirp->d_name, "sw2g"))
				found_leds |= LED_SW2G;
			else if (!strcmp(dirp->d_name, "sw5g"))
				found_leds |= LED_SW5G;
			else if (!strcmp(dirp->d_name, "wan"))
				found_leds |= LED_WAN;
			else if (!strcmp(dirp->d_name, "lan"))
				found_leds |= LED_LAN;
			else if (!strcmp(dirp->d_name, "usb"))
				found_leds |= LED_USB;
			else if (!strcmp(dirp->d_name, "usb2"))
				found_leds |= LED_USB2;
			else if (!strcmp(dirp->d_name, "router"))
				found_leds |= LED_ROUTER;
		}
	}
	scan_status = errno;
	errno = 0;
	if (closedir(dp) != 0 && scan_status == 0)
		scan_status = errno > 0 ? errno : EIO;
	if (scan_status != 0)
		return scan_status;
	*discovered_mask = found_leds;
	return 0;
}

int
search_gpio_led_status(int *mask)
{
	static int leds = -1;
	int saved_errno = errno;
	int status;

	status = gpio_scan_cache_read_status(
		&leds, gpio_scan_led_devices, NULL, mask);
	if (status != 0) {
		errno = status;
		return status;
	}
	errno = saved_errno;
	return 0;
}

int
search_gpio_led(void)
{
	int leds = 0;

	if (search_gpio_led_status(&leds) != 0)
		return 0;
	return leds;
}

int
search_gpio_btn(void)
{
	static int btns = -1;
	const char* dts_dir = "/sys/firmware/devicetree/base/gpio-keys-polled";
	DIR *dp;
	struct dirent *dirp;
	int found_btns = 0;
	int scan_status;

	if (gpio_scan_cache_needs_refresh(btns)) {
		if ((dp = opendir(dts_dir)) == NULL) {
			scan_status = errno > 0 ? errno : EIO;
			(void)gpio_scan_cache_publish(scan_status, 0, &btns);
			errno = scan_status;
			return 0;
		}

		errno = 0;
		while ((dirp = readdir(dp)) != NULL)
		{
			if (dirp->d_type == DT_DIR) {
				if (!strcmp(dirp->d_name, "reset")) {
					found_btns |= BTN_RESET;
				} else if (!strcmp(dirp->d_name, "wps")) {
					found_btns |= BTN_WPS;
				} else if (!strcmp(dirp->d_name, "fn1")) {
					found_btns |= BTN_FN1;
				} else if (!strcmp(dirp->d_name, "fn2")) {
					found_btns |= BTN_FN2;
				}
			}
		}

		scan_status = errno;
		errno = 0;
		if (closedir(dp) != 0 && scan_status == 0)
			scan_status = errno > 0 ? errno : EIO;
		if (gpio_scan_cache_publish(scan_status, found_btns, &btns) != 0) {
			errno = scan_status;
			return 0;
		}
	}

	return btns;
}
