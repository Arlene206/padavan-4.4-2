#include <assert.h>
#include <stdio.h>
#include <string.h>

#include "lpd_printer_status_policy.h"

static void
test_valid_status_is_copied_and_terminated(void)
{
    char destination[32];
    char line[] = "PRINTER_STATUS=\"Paper out\"\n";

    memset(destination, 'X', sizeof(destination));
    assert(lpd_printer_status_extract(line, destination,
                                      sizeof(destination)) == 1);
    assert(strcmp(destination, "Paper out") == 0);
}

static void
test_maximum_status_fits_with_terminator(void)
{
    char destination[32];
    char line[] = "PRINTER_STATUS=\"1234567890123456789012345678901\"";

    assert(lpd_printer_status_extract(line, destination,
                                      sizeof(destination)) == 1);
    assert(strlen(destination) == sizeof(destination) - 1);
    assert(destination[sizeof(destination) - 1] == '\0');
}

static void
test_overlong_value_is_rejected_without_partial_copy(void)
{
    char destination[32];
    char line[] = "PRINTER_STATUS=\"12345678901234567890123456789012\"\n";

    strcpy(destination, "unchanged");
    assert(lpd_printer_status_extract(line, destination,
                                      sizeof(destination)) == -1);
    assert(strcmp(destination, "unchanged") == 0);
}

static void
test_malformed_quotes_and_trailing_data_are_rejected(void)
{
    char destination[32];

    strcpy(destination, "unchanged");
    assert(lpd_printer_status_extract("PRINTER_STATUS=\"truncated\n",
                                      destination, sizeof(destination)) == -1);
    assert(strcmp(destination, "unchanged") == 0);
    assert(lpd_printer_status_extract("PRINTER_STATUS=\"ready\" junk\n",
                                      destination, sizeof(destination)) == -1);
    assert(strcmp(destination, "unchanged") == 0);
}

static void
test_line_endings_and_non_status_lines(void)
{
    char destination[32];

    assert(lpd_printer_status_extract("PRINTER_USER=\"guest\"\n",
                                      destination, sizeof(destination)) == 0);
    assert(lpd_printer_status_extract("PRINTER_STATUS=\"ready\"\r\n",
                                      destination, sizeof(destination)) == 1);
    assert(strcmp(destination, "ready") == 0);
    assert(lpd_printer_status_extract("PRINTER_STATUS=\"ready\"",
                                      destination, sizeof(destination)) == 1);
    assert(strcmp(destination, "ready") == 0);
}

static void
test_invalid_arguments_are_rejected(void)
{
    char destination[4];

    assert(lpd_printer_status_extract(NULL, destination,
                                      sizeof(destination)) == -1);
    assert(lpd_printer_status_extract("PRINTER_STATUS=\"x\"", NULL, 4) == -1);
    assert(lpd_printer_status_extract("PRINTER_STATUS=\"x\"",
                                      destination, 0) == -1);
}

int
main(void)
{
    test_valid_status_is_copied_and_terminated();
    test_maximum_status_fits_with_terminator();
    test_overlong_value_is_rejected_without_partial_copy();
    test_malformed_quotes_and_trailing_data_are_rejected();
    test_line_endings_and_non_status_lines();
    test_invalid_arguments_are_rejected();
    puts("LPRng printer-status bounded parser regression: PASS");
    return 0;
}
