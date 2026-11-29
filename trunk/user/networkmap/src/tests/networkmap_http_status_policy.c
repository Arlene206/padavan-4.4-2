#include <assert.h>
#include <stdio.h>
#include <string.h>

#include "networkmap_http_status_policy.h"

static void
test_supported_http_status_codes(void)
{
	static const char http_10_ok[] = "HTTP/1.0 200 OK ";
	static const char http_11_redirect[] = "HTTP/1.1 302 Found";
	static const char http_11_unauthorized[] = "HTTP/1.1 401 Unauthorized";
	static const char http_11_no_content[] = "HTTP/1.1 204 No Content";
	static const char http_11_not_found[] = "HTTP/1.1 404 Not Found";
	static const char http_11_server_error[] = "HTTP/1.1 500 Error";

	assert(networkmap_http_status_is_supported(
		http_10_ok, sizeof(http_10_ok) - 1U));
	assert(networkmap_http_status_is_supported(
		http_11_redirect, sizeof(http_11_redirect) - 1U));
	assert(networkmap_http_status_is_supported(
		http_11_unauthorized, sizeof(http_11_unauthorized) - 1U));
	assert(networkmap_http_status_is_supported(
		http_11_no_content, sizeof(http_11_no_content) - 1U));
	assert(!networkmap_http_status_is_supported(
		http_11_not_found, sizeof(http_11_not_found) - 1U));
	assert(!networkmap_http_status_is_supported(
		http_11_server_error, sizeof(http_11_server_error) - 1U));
}

static void
test_http_status_prefix_rejects_partial_or_malformed_lines(void)
{
	static const char valid[] = "HTTP/1.1 200 OK ";
	static const char bad_version[] = "HTTP/2.0 200 OK ";
	static const char unsupported_minor[] = "HTTP/1.2 200 OK ";
	static const char bad_separator[] = "HTTP/1.1x200 OK ";
	static const char nondigit[] = "HTTP/1.1 2x0 OK ";
	static const char missing_reason_separator[] = "HTTP/1.1 200XOK ";

	assert(!networkmap_http_status_is_supported(NULL, sizeof(valid) - 1U));
	assert(!networkmap_http_status_is_supported(valid, 0U));
	assert(!networkmap_http_status_is_supported(valid, 11U));
	assert(!networkmap_http_status_is_supported(valid, 12U));
	assert(networkmap_http_status_is_supported(valid, 13U));
	assert(!networkmap_http_status_is_supported(
		bad_version, sizeof(bad_version) - 1U));
	assert(!networkmap_http_status_is_supported(
		unsupported_minor, sizeof(unsupported_minor) - 1U));
	assert(!networkmap_http_status_is_supported(
		bad_separator, sizeof(bad_separator) - 1U));
	assert(!networkmap_http_status_is_supported(
		nondigit, sizeof(nondigit) - 1U));
	assert(!networkmap_http_status_is_supported(
		missing_reason_separator, sizeof(missing_reason_separator) - 1U));
}

int
main(void)
{
	test_supported_http_status_codes();
	test_http_status_prefix_rejects_partial_or_malformed_lines();
	puts("networkmap fragmented HTTP status-line detection policy: PASS");
	return 0;
}
