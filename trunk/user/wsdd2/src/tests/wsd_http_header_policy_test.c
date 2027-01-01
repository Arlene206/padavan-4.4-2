#include <assert.h>
#include <errno.h>
#include <signal.h>
#include <stddef.h>
#include <string.h>
#include <sys/socket.h>
#include <time.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

#include "wsd_http_header_policy.h"

static void
test_http_request_requires_host_for_http11_semantics(void)
{
	assert(!wsd_http_request_requires_host("HTTP/1.0"));
	assert(wsd_http_request_requires_host("HTTP/1.1"));
	assert(wsd_http_request_requires_host("HTTP/1.9"));
	assert(!wsd_http_request_requires_host("HTTP/2.0"));
	assert(!wsd_http_request_requires_host("HTTP/1.10"));
	assert(!wsd_http_request_requires_host(NULL));
}

static void
test_host_header_field_recognition(void)
{
	const char *value = NULL;

	assert(wsd_http_host_header_value("Host: router.example", &value) == 1);
	assert(strcmp(value, "router.example") == 0);
	assert(wsd_http_host_header_value("hOsT: 192.0.2.1:8080", &value) == 1);
	assert(strcmp(value, "192.0.2.1:8080") == 0);
	assert(wsd_http_host_header_value("X-Host: router.example", &value) == 0);
	assert(wsd_http_host_header_value("HostX: router.example", &value) == 0);
	assert(wsd_http_host_header_value("Host : router.example", &value) == -1);
	assert(wsd_http_host_header_value("Host", &value) == -1);
	assert(wsd_http_host_header_value(NULL, &value) == -1);
	assert(wsd_http_host_header_value("Host: router.example", NULL) == -1);
}

static void
test_host_authority_validation(void)
{
	assert(wsd_http_host_value_is_valid("router.example"));
	assert(wsd_http_host_value_is_valid("router.example:8080"));
	assert(wsd_http_host_value_is_valid("192.0.2.1"));
	assert(wsd_http_host_value_is_valid("[2001:db8::1]"));
	assert(wsd_http_host_value_is_valid("[2001:db8::1]:8080"));
	assert(wsd_http_host_value_is_valid("[v1.fe80::a+en1]"));
	assert(wsd_http_host_value_is_valid("router%2Eexample"));
	assert(wsd_http_host_value_is_valid(" router.example \t"));

	assert(!wsd_http_host_value_is_valid(NULL));
	assert(!wsd_http_host_value_is_valid(""));
	assert(!wsd_http_host_value_is_valid(" \t"));
	assert(!wsd_http_host_value_is_valid("@router.example"));
	assert(!wsd_http_host_value_is_valid("router.example/path"));
	assert(!wsd_http_host_value_is_valid("router.example:abc"));
	assert(!wsd_http_host_value_is_valid("router.example:80:90"));
	assert(!wsd_http_host_value_is_valid("2001:db8::1"));
	assert(!wsd_http_host_value_is_valid("[2001:db8::zz]"));
	assert(!wsd_http_host_value_is_valid("[2001:db8::1"));
	assert(!wsd_http_host_value_is_valid("router%2.example"));
	assert(!wsd_http_host_value_is_valid("router example"));
}

static void
test_http_request_version_validation(void)
{
	assert(wsd_http_request_version_status("HTTP/1.0") == 0);
	assert(wsd_http_request_version_status("HTTP/1.1") == 0);
	assert(wsd_http_request_version_status("HTTP/1.9") == 0);
	assert(wsd_http_request_version_status("HTTP/2.0") == 505);
	assert(wsd_http_request_version_status("HTTP/0.9") == 505);

	assert(wsd_http_request_version_status(NULL) == 400);
	assert(wsd_http_request_version_status("HTTP/") == 400);
	assert(wsd_http_request_version_status("http/1.1") == 400);
	assert(wsd_http_request_version_status("HTTP/1.") == 400);
	assert(wsd_http_request_version_status("HTTP/1.10") == 400);
	assert(wsd_http_request_version_status("HTTP/1.1X") == 400);
	assert(wsd_http_request_version_status("HTTP/x.1") == 400);
}

static void
test_find_crlf_bounds(void)
{
	char raw[] = {'a', 'b', '\r', '\n', 'x'};

	assert(wsd_http_find_crlf(NULL, sizeof(raw)) == NULL);
	assert(wsd_http_find_crlf(raw, 0) == NULL);
	assert(wsd_http_find_crlf(raw, 3) == NULL);
	assert(wsd_http_find_crlf(raw, 4) == raw + 2);
	assert(wsd_http_find_crlf(raw, sizeof(raw)) == raw + 2);
}

static void
test_http_lines_reject_embedded_nul(void)
{
	static const char clean[] = "Content-Length: 12";
	static const char embedded[] = {
		'C', 'o', 'n', 't', 'e', 'n', 't', '-', 'L', 'e', 'n', 'g', 't', 'h',
		':', ' ', '1', '2', '\0', 'x'
	};
	static const char leading_nul[] = { '\0', 'H', 'o', 's', 't' };

	assert(wsd_http_line_contains_nul(clean, sizeof(clean) - 1) == 0);
	assert(wsd_http_line_contains_nul(embedded, sizeof(embedded)) == 1);
	assert(wsd_http_line_contains_nul(leading_nul, sizeof(leading_nul)) == 1);
	assert(wsd_http_line_contains_nul(clean, 0) == 0);
	assert(wsd_http_line_contains_nul(NULL, 0) == 0);
	errno = 0;
	assert(wsd_http_line_contains_nul(NULL, 1) == -1);
	assert(errno == EINVAL);
}

static void
test_content_length(void)
{
	size_t length = 77;

	assert(wsd_http_parse_content_length("12", &length) == 0);
	assert(length == 12);
	assert(wsd_http_parse_content_length("  4096\t", &length) == 0);
	assert(length == 4096);
	length = 77;
	assert(wsd_http_parse_content_length("0", &length) == -1);
	assert(errno == EINVAL && length == 77);
	assert(wsd_http_parse_content_length("-1", &length) == -1);
	assert(wsd_http_parse_content_length("+1", &length) == -1);
	assert(wsd_http_parse_content_length("12x", &length) == -1);
	assert(wsd_http_parse_content_length("12 3", &length) == -1);
	assert(wsd_http_parse_content_length(
		"999999999999999999999999999999999", &length) == -1);
	assert(errno == ERANGE);
	assert(wsd_http_parse_content_length("1", NULL) == -1);
}

static void
test_content_length_header_field_variants(void)
{
	const char *value = NULL;

	assert(wsd_http_content_length_header_value(
		"Content-Length: 12", &value) == 1);
	assert(strcmp(value, "12") == 0);

	assert(wsd_http_content_length_header_value(
		"content-length:\t 12", &value) == 1);
	assert(strcmp(value, "12") == 0);

	assert(wsd_http_content_length_header_value(
		"CONTENT-LENGTH:12", &value) == 1);
	assert(strcmp(value, "12") == 0);

	assert(wsd_http_content_length_header_value(
		"X-Content-Length: 12", &value) == 0);
	assert(wsd_http_content_length_header_value(
		"Content-LengthX: 12", &value) == 0);

	errno = 0;
	assert(wsd_http_content_length_header_value(
		"Content-Length : 12", &value) == -1);
	assert(errno == EINVAL);

	errno = 0;
	assert(wsd_http_content_length_header_value(
		"Content-Length", &value) == -1);
	assert(errno == EINVAL);

	errno = 0;
	assert(wsd_http_content_length_header_value(NULL, &value) == -1);
	assert(errno == EINVAL);
}

static void
test_content_type_header_field_variants(void)
{
	const char *value = NULL;

	assert(wsd_http_content_type_header_value(
		"Content-Type: application/soap+xml", &value) == 1);
	assert(wsd_http_content_type_is_soap(value));

	assert(wsd_http_content_type_header_value(
		"content-type:\t application/soap+xml", &value) == 1);
	assert(wsd_http_content_type_is_soap(value));

	assert(wsd_http_content_type_header_value(
		"CONTENT-TYPE:application/soap+xml", &value) == 1);
	assert(wsd_http_content_type_is_soap(value));

	assert(wsd_http_content_type_is_soap("APPLICATION/SOAP+XML"));
	assert(wsd_http_content_type_is_soap("application/soap+xml \t"));
	assert(!wsd_http_content_type_is_soap("text/xml"));
	assert(!wsd_http_content_type_is_soap("application/json"));
	assert(!wsd_http_content_type_is_soap("application/soap+xmlx"));
	assert(!wsd_http_content_type_is_soap(NULL));

	assert(wsd_http_content_type_header_value(
		"X-Content-Type: application/soap+xml", &value) == 0);
	assert(wsd_http_content_type_header_value(
		"Content-TypeX: application/soap+xml", &value) == 0);

	errno = 0;
	assert(wsd_http_content_type_header_value(
		"Content-Type : application/soap+xml", &value) == -1);
	assert(errno == EINVAL);

	errno = 0;
	assert(wsd_http_content_type_header_value(
		"Content-Type", &value) == -1);
	assert(errno == EINVAL);

	errno = 0;
	assert(wsd_http_content_type_header_value(NULL, &value) == -1);
	assert(errno == EINVAL);
}

static void
test_content_type_media_parameters(void)
{
	assert(wsd_http_content_type_is_soap(
		"application/soap+xml; charset=utf-8"));
	assert(wsd_http_content_type_is_soap(
		"application/soap+xml; action=\"urn:example:action;part=1\""));
	assert(wsd_http_content_type_is_soap(
		"application/soap+xml \t; charset = \"utf-8\" \t"));
	assert(wsd_http_content_type_is_soap(
		"application/soap+xml; x-empty=\"\""));

	assert(!wsd_http_content_type_is_soap("application/soap+xml;"));
	assert(!wsd_http_content_type_is_soap(
		"application/soap+xml; charset"));
	assert(!wsd_http_content_type_is_soap(
		"application/soap+xml; charset="));
	assert(!wsd_http_content_type_is_soap(
		"application/soap+xml; charset=utf-8, text/xml"));
	assert(!wsd_http_content_type_is_soap(
		"application/soap+xml; action=\"unterminated"));
	assert(!wsd_http_content_type_is_soap(
		"application/soap+xml; invalid@name=value"));
	assert(!wsd_http_content_type_is_soap(
		"application/soap+xml; charset=\"bad\nvalue\""));
	assert(!wsd_http_content_type_is_soap(
		"application/soap+xml trailing"));
}

static void
test_header_field_name_syntax(void)
{
	assert(wsd_http_header_field_name_is_valid("Host: router"));
	assert(wsd_http_header_field_name_is_valid("X-Trace_1: value"));
	assert(wsd_http_header_field_name_is_valid("Content-Type: application/soap+xml"));

	assert(!wsd_http_header_field_name_is_valid("Host : router"));
	assert(!wsd_http_header_field_name_is_valid("Host\t: router"));
	assert(!wsd_http_header_field_name_is_valid(
		"Transfer-Encoding : chunked"));
	assert(!wsd_http_header_field_name_is_valid("MissingColon"));
	assert(!wsd_http_header_field_name_is_valid(": empty"));
	assert(!wsd_http_header_field_name_is_valid(""));
	assert(!wsd_http_header_field_name_is_valid(NULL));
}

static void
test_transfer_encoding_is_rejected(void)
{
	assert(wsd_http_is_transfer_encoding_header("Transfer-Encoding: chunked"));
	assert(wsd_http_is_transfer_encoding_header("transfer-encoding: gzip"));
	assert(wsd_http_is_transfer_encoding_header("TRANSFER-ENCODING: chunked"));
	/* Malformed field-name whitespace must not bypass the 400 rejection. */
	assert(wsd_http_is_transfer_encoding_header("Transfer-Encoding : chunked"));
	assert(wsd_http_is_transfer_encoding_header("transfer-encoding\t: chunked"));
	assert(wsd_http_is_transfer_encoding_header("Transfer-Encoding"));
	assert(!wsd_http_is_transfer_encoding_header("Transfer-EncodingX: chunked"));
	assert(!wsd_http_is_transfer_encoding_header("X-Transfer-Encoding: chunked"));
	assert(!wsd_http_is_transfer_encoding_header("Content-Length: 10"));
	assert(!wsd_http_is_transfer_encoding_header(""));
	assert(!wsd_http_is_transfer_encoding_header(NULL));
}

static void
test_fragmented_line_and_body(void)
{
	int sockets[2];
	pid_t child;
	char buffer[64];
	size_t length = 0;
	const char expected[] = "POST /device HTTP/1.1\r\n";
	const char body[] = "<soap/>";
	size_t body_length = sizeof(body) - 1;

	assert(socketpair(AF_UNIX, SOCK_STREAM, 0, sockets) == 0);
	child = fork();
	assert(child >= 0);
	if (child == 0) {
		close(sockets[0]);
		assert(write(sockets[1], "POST /de", 8) == 8);
		usleep(20000);
		assert(write(sockets[1], "vice HTTP/1.1\r", 14) == 14);
		usleep(20000);
		assert(write(sockets[1], "\n", 1) == 1);
		assert(write(sockets[1], body, body_length) == (ssize_t)body_length);
		close(sockets[1]);
		_exit(0);
	}
	close(sockets[1]);
	assert(wsd_http_read_until_crlf(sockets[0], buffer, &length,
	                                sizeof(buffer)) == 0);
	{
		char *line_end = wsd_http_find_crlf(buffer, length);
		size_t consumed;
		assert(line_end != NULL);
		assert((size_t)(line_end - buffer) == strlen(expected) - 2);
		consumed = (size_t)(line_end + 2 - buffer);
		length -= consumed;
		memmove(buffer, buffer + consumed, length);
	}
	assert(wsd_http_read_exact(sockets[0], buffer, &length,
	                           body_length) == 0);
	assert(length == body_length);
	assert(memcmp(buffer, body, body_length) == 0);
	close(sockets[0]);
	{
		int status;
		assert(waitpid(child, &status, 0) == child);
		assert(WIFEXITED(status) && WEXITSTATUS(status) == 0);
	}
}

static void
test_unterminated_line_is_bounded(void)
{
	int sockets[2];
	char buffer[5] = "abcd";
	size_t length = 4;

	assert(socketpair(AF_UNIX, SOCK_STREAM, 0, sockets) == 0);
	assert(wsd_http_read_until_crlf(sockets[0], buffer, &length,
	                                sizeof(buffer)) == -1);
	assert(errno == EMSGSIZE);
	close(sockets[0]);
	close(sockets[1]);
}

static void
test_eof_is_reported(void)
{
	int sockets[2];
	char buffer[16];
	size_t length = 0;

	assert(socketpair(AF_UNIX, SOCK_STREAM, 0, sockets) == 0);
	close(sockets[1]);
	assert(wsd_http_read_until_crlf(sockets[0], buffer, &length,
	                                sizeof(buffer)) == -1);
	assert(errno == ECONNRESET);
	close(sockets[0]);
}


static void
test_absolute_deadline_rejects_slow_trickle(void)
{
	int sockets[2];
	pid_t child;
	char buffer[64];
	size_t length = 0;
	struct timespec deadline;

	assert(socketpair(AF_UNIX, SOCK_STREAM, 0, sockets) == 0);
	child = fork();
	assert(child >= 0);
	if (child == 0) {
		const char byte = 'x';

		close(sockets[0]);
		(void)signal(SIGPIPE, SIG_IGN);
		for (;;) {
			if (write(sockets[1], &byte, 1) != 1)
				_exit(0);
			usleep(30000);
		}
	}
	close(sockets[1]);
	assert(wsd_http_deadline_after_ms(&deadline, 180) == 0);
	assert(wsd_http_read_until_crlf_until(
		sockets[0], buffer, &length, sizeof(buffer), &deadline) == -1);
	assert(errno == ETIMEDOUT);
	close(sockets[0]);
	{
		int status;

		assert(waitpid(child, &status, 0) == child);
		assert(WIFEXITED(status) && WEXITSTATUS(status) == 0);
	}
}

static void
test_idle_client_deadline(void)
{
	int sockets[2];
	char buffer[8];
	ssize_t received;
	struct timespec deadline;

	assert(socketpair(AF_UNIX, SOCK_STREAM, 0, sockets) == 0);
	assert(wsd_http_deadline_after_ms(&deadline, 80) == 0);
	received = wsd_http_recv_until(sockets[0], buffer,
	                               sizeof(buffer), &deadline);
	assert(received == -1);
	assert(errno == ETIMEDOUT);
	close(sockets[0]);
	close(sockets[1]);
}

int
main(void)
{
	test_http_request_requires_host_for_http11_semantics();
	test_host_header_field_recognition();
	test_host_authority_validation();
	test_http_request_version_validation();
	test_find_crlf_bounds();
	test_http_lines_reject_embedded_nul();
	test_content_length();
	test_content_length_header_field_variants();
	test_content_type_header_field_variants();
	test_content_type_media_parameters();
	test_header_field_name_syntax();
	test_transfer_encoding_is_rejected();
	test_fragmented_line_and_body();
	test_unterminated_line_is_bounded();
	test_eof_is_reported();
	test_absolute_deadline_rejects_slow_trickle();
	test_idle_client_deadline();
	return 0;
}
