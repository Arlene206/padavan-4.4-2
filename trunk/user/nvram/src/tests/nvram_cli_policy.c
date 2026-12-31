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


#define SNAPSHOT_TEST_FIELDS 3

static const char *const snapshot_test_names[SNAPSHOT_TEST_FIELDS] = {
    "first", "second", "third"
};

struct snapshot_test_context {
    const char *live_values[SNAPSHOT_TEST_FIELDS];
    const char *captured_values[SNAPSHOT_TEST_FIELDS];
    int begin_calls;
    int get_calls;
    int end_calls;
    int flip_live_after_first_get;
    int fail_begin;
    int fail_get_at;
    int fail_end;
};

static int snapshot_test_begin(void *opaque)
{
    struct snapshot_test_context *context;
    size_t i;

    context = (struct snapshot_test_context *)opaque;
    ++context->begin_calls;
    if (context->fail_begin) {
        errno = EBUSY;
        return -1;
    }
    for (i = 0; i < SNAPSHOT_TEST_FIELDS; ++i)
        context->captured_values[i] = context->live_values[i];
    return 0;
}

static int snapshot_test_get(void *opaque, const char *name,
                             const char **value)
{
    struct snapshot_test_context *context;
    size_t i;

    context = (struct snapshot_test_context *)opaque;
    ++context->get_calls;
    if (context->fail_get_at == context->get_calls) {
        errno = EACCES;
        return -1;
    }
    for (i = 0; i < SNAPSHOT_TEST_FIELDS; ++i) {
        if (strcmp(name, snapshot_test_names[i]) == 0) {
            if (context->flip_live_after_first_get && context->get_calls == 1) {
                context->live_values[0] = "generation-B-first";
                context->live_values[1] = "generation-B-second";
                context->live_values[2] = "generation-B-third";
            }
            *value = context->captured_values[i];
            return *value ? 1 : 0;
        }
    }
    errno = ENOENT;
    return -1;
}

static int snapshot_test_end(void *opaque)
{
    struct snapshot_test_context *context;

    context = (struct snapshot_test_context *)opaque;
    ++context->end_calls;
    if (context->fail_end) {
        errno = EIO;
        return -1;
    }
    return 0;
}

static void snapshot_test_reset(struct snapshot_test_context *context)
{
    memset(context, 0, sizeof(*context));
    context->live_values[0] = "generation-A-first";
    context->live_values[1] = "generation-A-second";
    context->live_values[2] = "generation-A-third";
}

static int snapshot_test_read(struct snapshot_test_context *context,
                              char first[64], char second[64], char third[64])
{
    char *destinations[SNAPSHOT_TEST_FIELDS];
    size_t sizes[SNAPSHOT_TEST_FIELDS];
    struct nvram_cli_snapshot_ops ops;

    destinations[0] = first;
    destinations[1] = second;
    destinations[2] = third;
    sizes[0] = 64;
    sizes[1] = 64;
    sizes[2] = 64;
    ops.begin = snapshot_test_begin;
    ops.get = snapshot_test_get;
    ops.end = snapshot_test_end;
    return nvram_cli_snapshot_read(snapshot_test_names, destinations, sizes,
                                   SNAPSHOT_TEST_FIELDS, &ops, context);
}

static int test_snapshot_uses_one_transaction_generation(void)
{
    struct snapshot_test_context context;
    char first[64], second[64], third[64];

    snapshot_test_reset(&context);
    context.flip_live_after_first_get = 1;
    memset(first, 0xa5, sizeof(first));
    memset(second, 0xa5, sizeof(second));
    memset(third, 0xa5, sizeof(third));

    CHECK(snapshot_test_read(&context, first, second, third) == 0);
    CHECK(strcmp(first, "generation-A-first") == 0);
    CHECK(strcmp(second, "generation-A-second") == 0);
    CHECK(strcmp(third, "generation-A-third") == 0);
    CHECK(strcmp(context.live_values[0], "generation-B-first") == 0);
    CHECK(context.begin_calls == 1);
    CHECK(context.get_calls == SNAPSHOT_TEST_FIELDS);
    CHECK(context.end_calls == 1);
    return 1;
}

static int test_snapshot_missing_value_is_empty(void)
{
    struct snapshot_test_context context;
    char first[64], second[64], third[64];

    snapshot_test_reset(&context);
    context.live_values[1] = NULL;
    memset(first, 0xa5, sizeof(first));
    memset(second, 0xa5, sizeof(second));
    memset(third, 0xa5, sizeof(third));

    CHECK(snapshot_test_read(&context, first, second, third) == 0);
    CHECK(strcmp(first, "generation-A-first") == 0);
    CHECK(strcmp(second, "") == 0);
    CHECK(strcmp(third, "generation-A-third") == 0);
    CHECK(context.begin_calls == 1 && context.end_calls == 1);
    return 1;
}

static int test_snapshot_read_failure_ends_and_clears_all_outputs(void)
{
    struct snapshot_test_context context;
    char first[64], second[64], third[64];

    snapshot_test_reset(&context);
    context.fail_get_at = 2;
    memset(first, 0xa5, sizeof(first));
    memset(second, 0xa5, sizeof(second));
    memset(third, 0xa5, sizeof(third));

    errno = 0;
    CHECK(snapshot_test_read(&context, first, second, third) < 0);
    CHECK(errno == EACCES);
    CHECK(first[0] == '\0' && second[0] == '\0' && third[0] == '\0');
    CHECK(context.begin_calls == 1 && context.get_calls == 2);
    CHECK(context.end_calls == 1);
    return 1;
}

static int test_snapshot_begin_failure_does_not_end(void)
{
    struct snapshot_test_context context;
    char first[64], second[64], third[64];

    snapshot_test_reset(&context);
    context.fail_begin = 1;
    memset(first, 0xa5, sizeof(first));
    memset(second, 0xa5, sizeof(second));
    memset(third, 0xa5, sizeof(third));

    errno = 0;
    CHECK(snapshot_test_read(&context, first, second, third) < 0);
    CHECK(errno == EBUSY);
    CHECK(first[0] == '\0' && second[0] == '\0' && third[0] == '\0');
    CHECK(context.begin_calls == 1);
    CHECK(context.get_calls == 0 && context.end_calls == 0);
    return 1;
}

static int test_snapshot_end_failure_discards_values(void)
{
    struct snapshot_test_context context;
    char first[64], second[64], third[64];

    snapshot_test_reset(&context);
    context.fail_end = 1;
    memset(first, 0xa5, sizeof(first));
    memset(second, 0xa5, sizeof(second));
    memset(third, 0xa5, sizeof(third));

    errno = 0;
    CHECK(snapshot_test_read(&context, first, second, third) < 0);
    CHECK(errno == EIO);
    CHECK(first[0] == '\0' && second[0] == '\0' && third[0] == '\0');
    CHECK(context.begin_calls == 1 && context.end_calls == 1);
    return 1;
}

static int test_snapshot_rejects_truncation_and_clears_outputs(void)
{
    struct snapshot_test_context context;
    char first[64], second[8], third[64];
    char *destinations[SNAPSHOT_TEST_FIELDS];
    size_t sizes[SNAPSHOT_TEST_FIELDS];
    struct nvram_cli_snapshot_ops ops;

    snapshot_test_reset(&context);
    destinations[0] = first;
    destinations[1] = second;
    destinations[2] = third;
    sizes[0] = sizeof(first);
    sizes[1] = sizeof(second);
    sizes[2] = sizeof(third);
    ops.begin = snapshot_test_begin;
    ops.get = snapshot_test_get;
    ops.end = snapshot_test_end;
    memset(first, 0xa5, sizeof(first));
    memset(second, 0xa5, sizeof(second));
    memset(third, 0xa5, sizeof(third));

    errno = 0;
    CHECK(nvram_cli_snapshot_read(snapshot_test_names, destinations, sizes,
                                  SNAPSHOT_TEST_FIELDS, &ops, &context) < 0);
    CHECK(errno == ENOSPC);
    CHECK(first[0] == '\0' && second[0] == '\0' && third[0] == '\0');
    CHECK(context.end_calls == 1);
    return 1;
}

static int test_snapshot_count_policy_allows_complete_service_transactions(void)
{
    CHECK(!nvram_cli_snapshot_count_valid(0));
    CHECK(nvram_cli_snapshot_count_valid(1));
    CHECK(nvram_cli_snapshot_count_valid(8));
    CHECK(nvram_cli_snapshot_count_valid(13));
    CHECK(nvram_cli_snapshot_count_valid(NVRAM_CLI_SNAPSHOT_MAX_FIELDS));
    CHECK(!nvram_cli_snapshot_count_valid(NVRAM_CLI_SNAPSHOT_MAX_FIELDS + 1));
    return 1;
}

static int test_snapshot_base64_supports_the_maximum_field_count(void)
{
    const char *values[NVRAM_CLI_SNAPSHOT_MAX_FIELDS];
    char encoded[256];
    size_t i;
    size_t separators;

    for (i = 0; i < NVRAM_CLI_SNAPSHOT_MAX_FIELDS; ++i)
        values[i] = "field";
    memset(encoded, 0xa5, sizeof(encoded));
    CHECK(nvram_cli_snapshot_encode(values,
                                    NVRAM_CLI_SNAPSHOT_MAX_FIELDS,
                                    encoded, sizeof(encoded)) == 0);
    separators = 0;
    for (i = 0; encoded[i] != '\\0'; ++i) {
        if (encoded[i] == ':')
            ++separators;
    }
    CHECK(separators == NVRAM_CLI_SNAPSHOT_MAX_FIELDS - 1);
    CHECK(encoded[0] != ':' && encoded[strlen(encoded) - 1] != ':');
    return 1;
}

static int test_snapshot_base64_preserves_values_and_empty_fields(void)
{
    const char *values[5];
    char encoded[128];

    values[0] = "";
    values[1] = "hello\n";
    values[2] = "abc";
    values[3] = "f";
    values[4] = "world";
    CHECK(nvram_cli_snapshot_encode(values, 5, encoded, sizeof(encoded)) == 0);
    CHECK(strcmp(encoded, "-:aGVsbG8K:YWJj:Zg==:d29ybGQ=") == 0);
    return 1;
}

static int test_snapshot_base64_rejects_small_output(void)
{
    const char *values[1];
    char encoded[5];

    values[0] = "hello";
    memset(encoded, 0xa5, sizeof(encoded));
    errno = 0;
    CHECK(nvram_cli_snapshot_encode(values, 1, encoded, sizeof(encoded)) < 0);
    CHECK(errno == ENOSPC);
    CHECK(encoded[0] == '\0' && encoded[sizeof(encoded) - 1] == '\0');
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
        !test_table_key_match_rejects_substring_and_malformed_names() ||
        !test_snapshot_uses_one_transaction_generation() ||
        !test_snapshot_missing_value_is_empty() ||
        !test_snapshot_read_failure_ends_and_clears_all_outputs() ||
        !test_snapshot_begin_failure_does_not_end() ||
        !test_snapshot_end_failure_discards_values() ||
        !test_snapshot_rejects_truncation_and_clears_outputs() ||
        !test_snapshot_count_policy_allows_complete_service_transactions() ||
        !test_snapshot_base64_supports_the_maximum_field_count() ||
        !test_snapshot_base64_preserves_values_and_empty_fields() ||
        !test_snapshot_base64_rejects_small_output())
        return 1;
    puts("NVRAM CLI maximum assignment boundary: PASS");
    puts("NVRAM CLI sensitive-buffer erasure: PASS");
    puts("NVRAM CLI assignment and checked-get policy: PASS");
    puts("NVRAM restore table-key allowlist: PASS");
    puts("NVRAM checked transaction snapshot count boundary: PASS");
    puts("NVRAM checked transaction snapshot and Base64 framing: PASS");
    return 0;
}
