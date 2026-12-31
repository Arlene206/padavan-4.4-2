#include <stdio.h>
#include <string.h>

#include "configparse.h"

static int run_dhcp_config(const char *path)
{
	memset(&drcom_config, 0, sizeof(drcom_config));
	strcpy(mode, "dhcp");
	if (config_parse((char *)path) != 0)
		return 1;
	if (strcmp(drcom_config.server, "198.51.100.21") != 0)
		return 2;
	if (strcmp(drcom_config.username, "blank-line-test") != 0)
		return 3;
	return 0;
}

static int expect_config_rejection(const char *path, const char *auth_mode)
{
    memset(&drcom_config, 0, sizeof(drcom_config));
    strcpy(mode, auth_mode);
    return config_parse((char *)path) == 0 ? 1 : 0;
}

static int run_pppoe_config(const char *path)
{
	memset(&drcom_config, 0, sizeof(drcom_config));
	strcpy(mode, "pppoe");
	if (config_parse((char *)path) != 0)
		return 1;
	if (strcmp(drcom_config.server, "198.51.100.22") != 0)
		return 2;
	if (drcom_config.pppoe_flag != 1)
		return 3;
	if (drcom_config.keep_alive2_flag != 2)
		return 4;
	return 0;
}

int main(int argc, char **argv)
{
	int status;

	if (argc != 3)
		return 64;
	if (strcmp(argv[1], "dhcp") == 0)
		status = run_dhcp_config(argv[2]);
	else if (strcmp(argv[1], "pppoe") == 0)
		status = run_pppoe_config(argv[2]);
	else if (strcmp(argv[1], "reject-dhcp") == 0)
		status = expect_config_rejection(argv[2], "dhcp");
	else if (strcmp(argv[1], "reject-pppoe") == 0)
		status = expect_config_rejection(argv[2], "pppoe");
	else
		return 64;

	if (status != 0)
		fprintf(stderr, "dogcom config parser regression failed: mode=%s status=%d\n",
			argv[1], status);
	return status;
}
