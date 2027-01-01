/*
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License as
 * published by the Free Software Foundation; either version 2 of
 * the License, or (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 59 Temple Place, Suite 330, Boston,
 * MA 02111-1307 USA
 */

#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <errno.h>
#include <fcntl.h>
#include <string.h>
#include <sys/stat.h>

#include <shutils.h>
#include "gpio_led_write_policy.h"
#include <gpioutils.h>

void gpio_led_trig_set(int led, const char* trig_name)
{
	char led_path[128];
	const char *led_name = led_to_name(led);

	if (led_name && trig_name) {
		int path_len = snprintf(led_path, sizeof(led_path),
					"/sys/class/leds/%s/trigger", led_name);
		if (path_len >= 0 && path_len < (int)sizeof(led_path))
			fput_string(led_path, trig_name);
	}
}

static int
gpio_led_write_int(void *context, const char *path, int value)
{
	(void)context;
	return fput_int(path, value);
}

int gpio_led_set(int led, int value)
{
	return gpio_led_write_status(
		led_to_name(led), value, gpio_led_write_int, NULL);
}
