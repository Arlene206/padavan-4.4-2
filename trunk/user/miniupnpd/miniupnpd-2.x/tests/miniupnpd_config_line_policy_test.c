#include <assert.h>
#include <stdio.h>
#include <string.h>

#include "../miniupnpd_config_line_policy.h"

static void
test_empty_and_all_whitespace_lines(void)
{
	char empty[] = "";
	char blank[] = " \t\r";
	char newline[] = " \t\r\n";
	char *end;

	miniupnpd_config_trim_right(empty, empty + strlen(empty));
	assert(empty[0] == '\0');

	miniupnpd_config_trim_right(blank, blank + strlen(blank));
	assert(blank[0] == '\0');

	end = strchr(newline, '\n');
	assert(end != NULL);
	*end = '\0';
	miniupnpd_config_trim_right(newline, newline + strlen(newline));
	assert(newline[0] == '\0');
}

static void
test_key_value_whitespace_and_empty_key(void)
{
	char valid[] = " \tlisten_ip  \t= \t192.0.2.1 \t";
	char malformed[] = "=value";
	char *name;
	char *equals;
	char *value;

	name = miniupnpd_config_skip_space(valid);
	equals = strchr(name, '=');
	assert(equals != NULL);
	miniupnpd_config_trim_right(name, equals);
	*equals = '\0';
	value = miniupnpd_config_skip_space(equals + 1);
	assert(strcmp(name, "listen_ip") == 0);
	assert(strcmp(value, "192.0.2.1 \t") == 0);

	name = miniupnpd_config_skip_space(malformed);
	equals = strchr(name, '=');
	assert(equals == name);
	miniupnpd_config_trim_right(name, equals);
	*equals = '\0';
	value = miniupnpd_config_skip_space(equals + 1);
	assert(name[0] == '\0');
	assert(strcmp(value, "value") == 0);
}

static void
test_high_bit_bytes_are_safe_for_ctype(void)
{
	char input[] = { (char)0xff, 'x', '\0' };
	assert(miniupnpd_config_skip_space(input) == input);
	miniupnpd_config_trim_right(input, input + strlen(input));
	assert((unsigned char)input[0] == 0xffU);
	assert(input[1] == 'x');
}

int
main(void)
{
	test_empty_and_all_whitespace_lines();
	test_key_value_whitespace_and_empty_key();
	test_high_bit_bytes_are_safe_for_ctype();
	puts("PASS: MiniUPnP config whitespace and pointer-boundary policy");
	return 0;
}
