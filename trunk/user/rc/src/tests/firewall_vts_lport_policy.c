#include <assert.h>
#include <errno.h>
#include <stdio.h>

#include "firewall_vts_lport_policy.h"

static void
assert_error_preserves_output(int read_status, int present,
                              const char *value, int expected_status)
{
    int has_translation = 7;

    assert(firewall_vts_lport_read_status(read_status, present, value,
                                          &has_translation) == expected_status);
    assert(has_translation == 7);
}

static void
test_missing_optional_translation_port_keeps_external_port_fallback(void)
{
    int has_translation = 9;

    assert(firewall_vts_lport_read_status(0, 0, NULL,
                                          &has_translation) == 0);
    assert(has_translation == 0);
    assert(firewall_vts_lport_read_status(0, 0, "",
                                          &has_translation) == 0);
    assert(has_translation == 0);
}

static void
test_empty_and_configured_translation_values(void)
{
    int has_translation = 9;

    assert(firewall_vts_lport_read_status(0, 1, "",
                                          &has_translation) == 0);
    assert(has_translation == 0);
    assert(firewall_vts_lport_read_status(0, 1, "80",
                                          &has_translation) == 0);
    assert(has_translation == 1);
    assert(firewall_vts_lport_read_status(0, 1, "65535",
                                          &has_translation) == 0);
    assert(has_translation == 1);
}

static void
test_nvram_read_errors_never_become_missing_values(void)
{
    assert_error_preserves_output(EACCES, 0, NULL, EACCES);
    assert_error_preserves_output(-1, 0, NULL, EIO);
    assert_error_preserves_output(ERANGE, 1, "80", ERANGE);
}

static void
test_malformed_reader_results_are_rejected(void)
{
    assert_error_preserves_output(0, 2, "80", EINVAL);
    assert_error_preserves_output(0, 1, NULL, EIO);

    assert(firewall_vts_lport_read_status(0, 0, NULL, NULL) == EINVAL);
}

static void
test_virtual_server_required_fields_fail_on_checked_read_errors(void)
{
    assert(firewall_vts_required_read_status(1, EACCES) == 0);
    assert(firewall_vts_required_read_status(0, EACCES) == EACCES);
    assert(firewall_vts_required_read_status(0, 0) == EIO);
    assert(firewall_vts_required_read_status(0, -1) == EIO);
}

static void
test_virtual_server_optional_source_range_preserves_invalid_value_skip(void)
{
    /* A malformed configured range has no read errno and remains skippable. */
    assert(firewall_vts_optional_parse_read_status(0, 0) == 0);
    assert(firewall_vts_optional_parse_read_status(1, 0) == 0);
    assert(firewall_vts_optional_parse_read_status(0, EACCES) == EACCES);
    assert(firewall_vts_optional_parse_read_status(0, -1) == EIO);
}

int
main(void)
{
    test_missing_optional_translation_port_keeps_external_port_fallback();
    test_empty_and_configured_translation_values();
    test_nvram_read_errors_never_become_missing_values();
    test_malformed_reader_results_are_rejected();
    test_virtual_server_required_fields_fail_on_checked_read_errors();
    test_virtual_server_optional_source_range_preserves_invalid_value_skip();

    puts("Firewall virtual-server read/translation-port policy: PASS");
    return 0;
}
