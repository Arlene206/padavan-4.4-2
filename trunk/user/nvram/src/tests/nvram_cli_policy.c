#include <stdio.h>
#include <errno.h>
#include <string.h>

#include "nvram_cli_policy.h"

#define CHECK(condition) do { \
    if (!(condition)) { \
        fprintf(stderr, "FAIL:%d: %s\\n", __LINE__, #condition); \
        return 0; \
    } \
} while (0)

static int test_valid_assignments(void)
{
    char storage[1024];
    char *name = NULL;
    char *value = NULL;

    CHECK(nvram_cli_parse_assignment(storage, sizeof(storage),
                                     "wl_ssid=Guest Network", 63, 4095,
                                     &name, &value) == 0);
    CHECK(name == storage);
    CHECK(strcmp(name, "wl_ssid") == 0);
    CHECK(strcmp(value, "Guest Network") == 0);

    CHECK(nvram_cli_parse_assignment(storage, sizeof(storage),
                                     "empty=", 63, 4095,
                                     &name, &value) == 0);
    CHECK(strcmp(name, "empty") == 0);
    CHECK(strcmp(value, "") == 0);
    return 1;
}

static int test_rejects_invalid_assignments(void)
{
    char storage[1024];
    char *name;
    char *value;
    char long_name[68];
    char long_value[16];
    char oversized[1025];

    name = (char *)1;
    value = (char *)1;
    CHECK(nvram_cli_parse_assignment(storage, sizeof(storage),
                                     "missing-separator", 63, 4095,
                                     &name, &value) < 0);
    CHECK(name == NULL && value == NULL);
    CHECK(nvram_cli_parse_assignment(storage, sizeof(storage),
                                     "=value", 63, 4095,
                                     &name, &value) < 0);
    CHECK(name == NULL && value == NULL);
    CHECK(nvram_cli_parse_assignment(storage, sizeof(storage),
                                     "", 63, 4095, &name, &value) < 0);
    CHECK(name == NULL && value == NULL);

    memset(long_name, 'n', sizeof(long_name));
    long_name[64] = '=';
    long_name[65] = 'v';
    long_name[66] = '\0';
    CHECK(nvram_cli_parse_assignment(storage, sizeof(storage),
                                     long_name, 63, 4095,
                                     &name, &value) < 0);

    memcpy(long_value, "key=12345", 10);
    CHECK(nvram_cli_parse_assignment(storage, sizeof(storage),
                                     long_value, 63, 4,
                                     &name, &value) < 0);

    memset(oversized, 'x', sizeof(oversized));
    oversized[0] = 'k';
    oversized[1] = '=';
    oversized[sizeof(oversized) - 1] = '\0';
    CHECK(nvram_cli_parse_assignment(storage, sizeof(storage),
                                     oversized, 63, 4095,
                                     &name, &value) < 0);

    CHECK(nvram_cli_parse_assignment(NULL, sizeof(storage), "key=value",
                                     63, 4095, &name, &value) < 0);
    CHECK(nvram_cli_parse_assignment(storage, 0, "key=value", 63, 4095,
                                     &name, &value) < 0);
    CHECK(nvram_cli_parse_assignment(storage, sizeof(storage), NULL,
                                     63, 4095, &name, &value) < 0);
    return 1;
}

static int test_max_value_length_boundary(void)
{
    char storage[64U + 4096U];
    char assignment[64U + 4096U];
    char *name = NULL;
    char *value = NULL;
    size_t i;

    memset(assignment, 'v', sizeof(assignment));
    for (i = 0; i < 63U; ++i)
        assignment[i] = 'n';
    assignment[63] = '=';
    assignment[sizeof(assignment) - 1] = '\0';

    CHECK(nvram_cli_parse_assignment(storage, sizeof(storage), assignment,
                                     63, 4095, &name, &value) == 0);
    CHECK(strlen(name) == 63U);
    CHECK(strlen(value) == 4095U);
    return 1;
}

static int test_exact_buffer_boundary(void)
{
    char storage[1024];
    char assignment[1024];
    char *name = NULL;
    char *value = NULL;

    memset(assignment, 'v', sizeof(assignment));
    assignment[0] = 'k';
    assignment[1] = '=';
    assignment[sizeof(assignment) - 1] = '\0';
    CHECK(nvram_cli_parse_assignment(storage, sizeof(storage), assignment,
                                     63, 4095, &name, &value) == 0);
    CHECK(strcmp(name, "k") == 0);
    CHECK(strlen(value) == sizeof(assignment) - 3);
    return 1;
}

static int test_sensitive_buffer_clear_erases_complete_region(void)
{
    unsigned char secret[73];
    size_t i;

    memset(secret, 0xa5, sizeof(secret));
    memcpy(secret + 7, "wifi-password", sizeof("wifi-password"));
    nvram_cli_secure_clear(secret, sizeof(secret));
    for (i = 0; i < sizeof(secret); ++i)
        CHECK(secret[i] == 0);

    nvram_cli_secure_clear(NULL, sizeof(secret));
    nvram_cli_secure_clear(secret, 0);
    return 1;
}

static int test_checked_get_error_status(void)
{
    CHECK(nvram_cli_get_error_status(0, 0) == 0);
    CHECK(nvram_cli_get_error_status(1, 0) == 0);
    CHECK(nvram_cli_get_error_status(-1, EACCES) == EACCES);
    CHECK(nvram_cli_get_error_status(-1, 0) == EIO);
    CHECK(nvram_cli_get_error_status(-1, -1) == EIO);
    CHECK(nvram_cli_get_error_status(2, 0) == EIO);
    CHECK(nvram_cli_get_error_status(17, EACCES) == EIO);
    return 1;
}


static int test_table_key_match_accepts_exact_and_decimal_indexed_names(void)
{
    CHECK(nvram_cli_table_key_matches("vts_port_x", "vts_port_x"));
    CHECK(nvram_cli_table_key_matches("vts_port_x0", "vts_port_x"));
    CHECK(nvram_cli_table_key_matches("vts_port_x12", "vts_port_x"));
    CHECK(nvram_cli_table_key_matches("acc_username", "acc_username"));
    CHECK(nvram_cli_table_key_matches("acc_username1", "acc_username"));
    CHECK(nvram_cli_table_key_matches("dhcp_staticip_x63", "dhcp_staticip_x"));
    return 1;
}

static int test_table_key_match_rejects_substring_and_malformed_names(void)
{
    CHECK(!nvram_cli_table_key_matches(NULL, "vts_port_x"));
    CHECK(!nvram_cli_table_key_matches("vts_port_x0", NULL));
    CHECK(!nvram_cli_table_key_matches("vts_port_x0", ""));
    CHECK(!nvram_cli_table_key_matches("evil_vts_port_x0", "vts_port_x"));
    CHECK(!nvram_cli_table_key_matches("vts_port_x0_evil", "vts_port_x"));
    CHECK(!nvram_cli_table_key_matches("vts_port_xevil", "vts_port_x"));
    CHECK(!nvram_cli_table_key_matches("vts_port_x1a", "vts_port_x"));
    CHECK(!nvram_cli_table_key_matches("vts_port_x-1", "vts_port_x"));
    CHECK(!nvram_cli_table_key_matches("vts_port_x 1", "vts_port_x"));
    CHECK(!nvram_cli_table_key_matches("vts_port", "vts_port_x"));
    return 1;
}

int main(void)
{
    if (!test_checked_get_error_status() ||
        !test_sensitive_buffer_clear_erases_complete_region() ||
        !test_valid_assignments() || !test_rejects_invalid_assignments() ||
        !test_max_value_length_boundary() ||
        !test_exact_buffer_boundary() ||
        !test_table_key_match_accepts_exact_and_decimal_indexed_names() ||
        !test_table_key_match_rejects_substring_and_malformed_names())
        return 1;
    puts("NVRAM CLI maximum assignment boundary: PASS");
    puts("NVRAM CLI sensitive-buffer erasure: PASS");
    puts("NVRAM CLI assignment and checked-get policy: PASS");
    puts("NVRAM restore table-key allowlist: PASS");
    return 0;
}
