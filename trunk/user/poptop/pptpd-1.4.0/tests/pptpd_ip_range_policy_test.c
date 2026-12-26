#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include <string.h>

#include "pptpd_ip_range_policy.h"

static void expect_range(const char *text, const char *prefix,
                         int lower, int upper, const char *suffix)
{
        struct pptpd_ipv4_range range;

        assert(pptpd_is_ipv4_range_candidate(text));
        assert(pptpd_parse_ipv4_range(text, &range) == 0);
        assert(strcmp(range.prefix, prefix) == 0);
        assert(range.lower == lower);
        assert(range.upper == upper);
        assert(strcmp(range.suffix, suffix) == 0);
}

static void expect_invalid(const char *text)
{
        struct pptpd_ipv4_range range;

        errno = 0;
        assert(pptpd_parse_ipv4_range(text, &range) == -1);
        assert(errno == EINVAL || errno == ERANGE);
}

static void test_legacy_range_positions(void)
{
        expect_range("192.168.0.10-12", "192.168.0.", 10, 12, "");
        expect_range("192.168.10-12.1", "192.168.", 10, 12, ".1");
        expect_range("192.10-12.0.1", "192.", 10, 12, ".0.1");
        expect_range("10-12.168.0.1", "", 10, 12, ".168.0.1");
}

static void test_empty_and_incomplete_fields_are_rejected(void)
{
        assert(!pptpd_is_ipv4_range_candidate(""));
        assert(!pptpd_is_ipv4_range_candidate(NULL));
        expect_invalid("");
        expect_invalid(".1.2.3-4");
        expect_invalid("1..2.3-4");
        expect_invalid("1.2..3-4");
        expect_invalid("1.2.3.-4");
        expect_invalid("1.2.3.4-");
        expect_invalid("1.2.3.4-5.");
}

static void test_range_and_octet_bounds(void)
{
        expect_invalid("1.2.3.4-5-6");
        expect_invalid("1.2.3.4-5.6");
        expect_invalid("256.2.3.4-5");
        expect_invalid("1.2.3.255-256");
        expect_invalid("1.2.3.12-11");
        expect_invalid("1.2.3.0000-2");
        expect_invalid("1.2.3.1-999");
}

static void test_invalid_api_arguments(void)
{
        struct pptpd_ipv4_range range;

        errno = 0;
        assert(pptpd_parse_ipv4_range(NULL, &range) == -1);
        assert(errno == EINVAL);
        errno = 0;
        assert(pptpd_parse_ipv4_range("1.2.3.4-5", NULL) == -1);
        assert(errno == EINVAL);
}

static void test_expansion_matches_legacy_forms(void)
{
        struct pptpd_ipv4_range range;
        char address[16];
        int written;

        assert(pptpd_parse_ipv4_range("192.168.10-11.1", &range) == 0);
        written = snprintf(address, sizeof(address), "%s%d%s",
                           range.prefix, 10, range.suffix);
        assert(written == 12);
        assert(strcmp(address, "192.168.10.1") == 0);
        written = snprintf(address, sizeof(address), "%s%d%s",
                           range.prefix, 11, range.suffix);
        assert(written == 12);
        assert(strcmp(address, "192.168.11.1") == 0);
}

int main(void)
{
        test_legacy_range_positions();
        test_empty_and_incomplete_fields_are_rejected();
        test_range_and_octet_bounds();
        test_invalid_api_arguments();
        test_expansion_matches_legacy_forms();
        puts("PoPToP IPv4 range parser policy: PASS");
        return 0;
}
