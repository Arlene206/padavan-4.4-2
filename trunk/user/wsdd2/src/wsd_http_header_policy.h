#ifndef WSD_HTTP_HEADER_POLICY_H
#define WSD_HTTP_HEADER_POLICY_H

#include <ctype.h>
#include <arpa/inet.h>
#include <errno.h>
#include <limits.h>
#include <poll.h>
#include <stddef.h>
#include <strings.h>
#include <sys/socket.h>
#include <time.h>
#include <string.h>

/*
 * HTTP request/header lines are parsed by C string routines after framing.
 * Reject embedded NUL bytes before adding the terminating NUL ourselves.
 * Return -1 for an invalid argument, 0 for a clean span and 1 for an
 * embedded NUL.
 */
static inline int
wsd_http_line_contains_nul(const char *line, size_t length)
{
	if (!line && length != 0) {
		errno = EINVAL;
		return -1;
	}
	return length != 0 && memchr(line, '\0', length) != NULL;
}

/* Locate CRLF without reading beyond the bytes currently buffered. */
static inline char *
wsd_http_find_crlf(char *buffer, size_t length)
{
	size_t i;

	if (!buffer)
		return NULL;
	for (i = 0; i + 1 < length; ++i) {
		if (buffer[i] == '\r' && buffer[i + 1] == '\n')
			return buffer + i;
	}
	return NULL;
}


#define WSD_HTTP_REQUEST_TIMEOUT_MS 5000U

/*
 * Use one absolute connection deadline across the request line, all headers
 * and the body. SO_RCVTIMEO alone is a per-recv timeout and can be defeated
 * by a peer that trickles one byte before each timeout expires.
 */
static inline int
wsd_http_deadline_after_ms(struct timespec *deadline, unsigned int timeout_ms)
{
	if (!deadline) {
		errno = EINVAL;
		return -1;
	}
	/* Wall-clock corrections must not extend or prematurely expire a request. */
	if (clock_gettime(CLOCK_MONOTONIC, deadline) != 0)
		return -1;
	deadline->tv_sec += (time_t)(timeout_ms / 1000U);
	deadline->tv_nsec += (long)(timeout_ms % 1000U) * 1000000L;
	if (deadline->tv_nsec >= 1000000000L) {
		deadline->tv_sec++;
		deadline->tv_nsec -= 1000000000L;
	}
	return 0;
}

static inline int
wsd_http_wait_readable_until(int fd, const struct timespec *deadline)
{
	struct pollfd descriptor;

	if (fd < 0 || !deadline) {
		errno = EINVAL;
		return -1;
	}
	descriptor.fd = fd;
	descriptor.events = POLLIN;
	descriptor.revents = 0;

	for (;;) {
		struct timespec now;
		long long remaining_ns, remaining_ms;
		int status;

		if (clock_gettime(CLOCK_MONOTONIC, &now) != 0)
			return -1;
		remaining_ns =
			((long long)deadline->tv_sec - (long long)now.tv_sec) *
			1000000000LL +
			((long long)deadline->tv_nsec - (long long)now.tv_nsec);
		if (remaining_ns <= 0) {
			errno = ETIMEDOUT;
			return -1;
		}
		remaining_ms = (remaining_ns + 999999LL) / 1000000LL;
		if (remaining_ms > INT_MAX)
			remaining_ms = INT_MAX;

		descriptor.revents = 0;
		status = poll(&descriptor, 1, (int)remaining_ms);
		if (status < 0 && errno == EINTR)
			continue;
		if (status < 0)
			return -1;
		if (status == 0) {
			errno = ETIMEDOUT;
			return -1;
		}
		if (descriptor.revents & POLLNVAL) {
			errno = EBADF;
			return -1;
		}
		if (descriptor.revents & (POLLIN | POLLHUP | POLLERR))
			return 0;
		errno = EIO;
		return -1;
	}
}

static inline ssize_t
wsd_http_recv_until(int fd, void *buffer, size_t length,
                    const struct timespec *deadline)
{
	if ((!buffer && length != 0) || !deadline) {
		errno = EINVAL;
		return -1;
	}
	if (length == 0)
		return 0;

	for (;;) {
		ssize_t received;

		if (wsd_http_wait_readable_until(fd, deadline) != 0)
			return -1;
		received = recv(fd, buffer, length, MSG_DONTWAIT);
		if (received < 0 &&
		    (errno == EINTR || errno == EAGAIN || errno == EWOULDBLOCK))
			continue;
		return received;
	}
}

static inline int
wsd_http_read_until_crlf_until(int fd, char *buffer, size_t *length,
                               size_t capacity,
                               const struct timespec *deadline)
{
	if (!buffer || !length || capacity == 0 || *length >= capacity ||
	    !deadline) {
		errno = EINVAL;
		return -1;
	}

	buffer[*length] = '\0';
	while (!wsd_http_find_crlf(buffer, *length)) {
		ssize_t received;

		if (*length >= capacity - 1) {
			errno = EMSGSIZE;
			return -1;
		}
		received = wsd_http_recv_until(
			fd, buffer + *length, capacity - *length - 1, deadline);
		if (received == 0) {
			errno = ECONNRESET;
			return -1;
		}
		if (received < 0)
			return -1;
		*length += (size_t)received;
		buffer[*length] = '\0';
	}
	return 0;
}

static inline int
wsd_http_read_exact_until(int fd, char *buffer, size_t *length,
                          size_t expected,
                          const struct timespec *deadline)
{
	if (!buffer || !length || *length > expected || !deadline) {
		errno = EINVAL;
		return -1;
	}

	while (*length < expected) {
		ssize_t received = wsd_http_recv_until(
			fd, buffer + *length, expected - *length, deadline);

		if (received == 0) {
			errno = ECONNRESET;
			return -1;
		}
		if (received < 0)
			return -1;
		*length += (size_t)received;
	}
	return 0;
}

/* Read one complete CRLF-terminated line without overrunning the buffer. */
static inline int
wsd_http_read_until_crlf(int fd, char *buffer, size_t *length,
                         size_t capacity)
{
	if (!buffer || !length || capacity == 0 || *length >= capacity) {
		errno = EINVAL;
		return -1;
	}

	buffer[*length] = '\0';
	while (!wsd_http_find_crlf(buffer, *length)) {
		ssize_t received;

		if (*length >= capacity - 1) {
			errno = EMSGSIZE;
			return -1;
		}
		received = recv(fd, buffer + *length,
		                capacity - *length - 1, 0);
		if (received < 0 && errno == EINTR)
			continue;
		if (received == 0) {
			errno = ECONNRESET;
			return -1;
		}
		if (received < 0)
			return -1;
		*length += (size_t)received;
		buffer[*length] = '\0';
	}
	return 0;
}

/* Receive exactly expected bytes, preserving bytes already buffered. */
static inline int
wsd_http_read_exact(int fd, char *buffer, size_t *length, size_t expected)
{
	if (!buffer || !length || *length > expected) {
		errno = EINVAL;
		return -1;
	}

	while (*length < expected) {
		ssize_t received = recv(fd, buffer + *length,
		                        expected - *length, 0);
		if (received < 0 && errno == EINTR)
			continue;
		if (received == 0) {
			errno = ECONNRESET;
			return -1;
		}
		if (received < 0)
			return -1;
		*length += (size_t)received;
	}
	return 0;
}

/* Content-Length is a non-zero decimal field, not atoi()-style prefix data. */
static inline int
wsd_http_parse_content_length(const char *value, size_t *length)
{
	const unsigned char *cursor = (const unsigned char *)value;
	size_t parsed = 0;

	if (!cursor || !length) {
		errno = EINVAL;
		return -1;
	}
	while (*cursor == ' ' || *cursor == '\t')
		++cursor;
	if (!isdigit(*cursor)) {
		errno = EINVAL;
		return -1;
	}
	do {
		unsigned int digit = (unsigned int)(*cursor - '0');
		if (parsed > ((size_t)-1 - digit) / 10) {
			errno = ERANGE;
			return -1;
		}
		parsed = parsed * 10 + digit;
		++cursor;
	} while (isdigit(*cursor));
	while (*cursor == ' ' || *cursor == '\t')
		++cursor;
	if (*cursor || parsed == 0) {
		errno = EINVAL;
		return -1;
	}
	*length = parsed;
	return 0;
}
/*
 * Recognize the Content-Length field independent of case and the optional
 * whitespace allowed after its colon. Return 1 for the field, 0 for another
 * field, and -1 for a malformed Content-Length lookalike.
 */
static inline int
wsd_http_content_length_header_value(const char *line, const char **value)
{
	static const char field[] = "Content-Length";
	const char *cursor;

	if (!line || !value) {
		errno = EINVAL;
		return -1;
	}
	if (strncasecmp(line, field, sizeof(field) - 1) != 0)
		return 0;

	cursor = line + sizeof(field) - 1;
	if (*cursor != ':') {
		if (*cursor == '\0' || *cursor == ' ' || *cursor == '\t') {
			errno = EINVAL;
			return -1;
		}
		return 0;
	}

	++cursor;
	while (*cursor == ' ' || *cursor == '\t')
		++cursor;
	*value = cursor;
	return 1;
}

/*
 * Recognize Content-Type independently of field-name case and optional
 * whitespace after the colon. A malformed lookalike is not an unrelated
 * extension header and must fail closed.
 */
static inline int
wsd_http_content_type_header_value(const char *line, const char **value)
{
	static const char field[] = "Content-Type";
	const char *cursor;

	if (!line || !value) {
		errno = EINVAL;
		return -1;
	}
	if (strncasecmp(line, field, sizeof(field) - 1) != 0)
		return 0;

	cursor = line + sizeof(field) - 1;
	if (*cursor != ':') {
		if (*cursor == '\0' || *cursor == ' ' || *cursor == '\t') {
			errno = EINVAL;
			return -1;
		}
		return 0;
	}

	++cursor;
	while (*cursor == ' ' || *cursor == '\t')
		++cursor;
	*value = cursor;
	return 1;
}

/*
 * HTTP/1.1 semantics also apply to higher minor versions of HTTP/1.x.
 * The caller validates the exact HTTP/DIGIT.DIGIT grammar first.
 */
static inline int
wsd_http_request_requires_host(const char *version)
{
	return version && strlen(version) == 8 &&
	       memcmp(version, "HTTP/1.", 7) == 0 &&
	       version[7] >= '1' && version[7] <= '9';
}

static inline int
wsd_http_host_unreserved(unsigned char value)
{
	return (value >= 'A' && value <= 'Z') ||
	       (value >= 'a' && value <= 'z') ||
	       (value >= '0' && value <= '9') ||
	       value == '-' || value == '.' || value == '_' || value == '~';
}

static inline int
wsd_http_host_sub_delimiter(unsigned char value)
{
	return value == '!' || value == '$' || value == '&' ||
	       value == 0x27 || value == '(' || value == ')' ||
	       value == '*' || value == '+' || value == ',' ||
	       value == ';' || value == '=';
}

static inline int
wsd_http_host_hex_digit(unsigned char value)
{
	return (value >= '0' && value <= '9') ||
	       (value >= 'A' && value <= 'F') ||
	       (value >= 'a' && value <= 'f');
}

/* Validate the bracketed IPvFuture alternative from RFC 3986. */
static inline int
wsd_http_host_ipvfuture_is_valid(const unsigned char *value, size_t length)
{
	size_t index = 1, version_digits = 0, address_chars = 0;

	if (!value || length < 4 || (value[0] != 'v' && value[0] != 'V'))
		return 0;
	while (index < length && wsd_http_host_hex_digit(value[index])) {
		++index;
		++version_digits;
	}
	if (version_digits == 0 || index >= length || value[index++] != '.')
		return 0;
	for (; index < length; ++index) {
		if (!wsd_http_host_unreserved(value[index]) &&
		    !wsd_http_host_sub_delimiter(value[index]) &&
		    value[index] != ':')
			return 0;
		++address_chars;
	}
	return address_chars != 0;
}

/* A Host field is one URI authority, not an unparsed header extension. */
static inline int
wsd_http_host_value_is_valid(const char *value)
{
	const unsigned char *start, *end, *host_end, *cursor, *port;
	size_t host_length;

	if (!value)
		return 0;
	start = (const unsigned char *)value;
	while (*start == ' ' || *start == '\t')
		++start;
	end = start + strlen((const char *)start);
	while (end > start && (end[-1] == ' ' || end[-1] == '\t'))
		--end;
	if (start == end)
		return 0;

	if (*start == '[') {
		const unsigned char *close;
		char address[INET6_ADDRSTRLEN];
		struct in6_addr parsed_address;

		close = memchr(start + 1, ']', (size_t)(end - start - 1));
		if (!close || close == start + 1)
			return 0;
		host_length = (size_t)(close - start - 1);
		if (!wsd_http_host_ipvfuture_is_valid(start + 1, host_length)) {
			if (host_length >= sizeof(address))
				return 0;
			memcpy(address, start + 1, host_length);
			address[host_length] = '\0';
			if (inet_pton(AF_INET6, address, &parsed_address) != 1)
				return 0;
		}
		cursor = close + 1;
		if (cursor == end)
			return 1;
		if (*cursor++ != ':')
			return 0;
		port = cursor;
	} else {
		host_end = memchr(start, ':', (size_t)(end - start));
		if (host_end) {
			/* Unbracketed IPv6 literals are not valid URI authorities. */
			if (memchr(host_end + 1, ':', (size_t)(end - host_end - 1)))
				return 0;
			port = host_end + 1;
		} else {
			host_end = end;
			port = end;
		}
		if (host_end == start)
			return 0;
		for (cursor = start; cursor < host_end; ++cursor) {
			if (wsd_http_host_unreserved(*cursor) ||
			    wsd_http_host_sub_delimiter(*cursor))
				continue;
			if (*cursor == '%' && host_end - cursor >= 3 &&
			    wsd_http_host_hex_digit(cursor[1]) &&
			    wsd_http_host_hex_digit(cursor[2])) {
				cursor += 2;
				continue;
			}
			return 0;
		}
	}
	for (cursor = port; cursor < end; ++cursor) {
		if (*cursor < '0' || *cursor > '9')
			return 0;
	}
	return 1;
}

/*
 * Recognize Host without accepting malformed field-name lookalikes. The
 * parser separately rejects duplicate occurrences for every HTTP version.
 */
static inline int
wsd_http_host_header_value(const char *line, const char **value)
{
	static const char field[] = "Host";
	const char *cursor;

	if (!line || !value) {
		errno = EINVAL;
		return -1;
	}
	if (strncasecmp(line, field, sizeof(field) - 1) != 0)
		return 0;
	cursor = line + sizeof(field) - 1;
	if (*cursor != ':') {
		if (*cursor == '\0' || *cursor == ' ' || *cursor == '\t') {
			errno = EINVAL;
			return -1;
		}
		return 0;
	}
	++cursor;
	while (*cursor == ' ' || *cursor == '\t')
		++cursor;
	*value = cursor;
	return 1;
}

/*
 * HTTP/1.0 is supported. HTTP/1.1 semantics also apply to higher minor
 * versions of HTTP/1.x. The caller validates the exact HTTP/DIGIT.DIGIT
 * grammar first; other major versions are rejected with status 505.
 */
static inline int
wsd_http_request_version_status(const char *version)
{
	if (!version || strlen(version) != 8 ||
	    memcmp(version, "HTTP/", 5) != 0 ||
	    version[5] < '0' || version[5] > '9' ||
	    version[6] != '.' ||
	    version[7] < '0' || version[7] > '9')
		return 400;

	return version[5] == '1' ? 0 : 505;
}

/*
 * HTTP token characters (RFC 9110 tchar). Parameter names and unquoted
 * parameter values use this grammar; explicit ASCII checks avoid locale
 * dependent ctype behavior on arbitrary header bytes.
 */
static inline int
wsd_http_token_character(unsigned char value)
{
	return (value >= '0' && value <= '9') ||
	       (value >= 'A' && value <= 'Z') ||
	       (value >= 'a' && value <= 'z') ||
	       value == '!' || value == '#' || value == '$' ||
	       value == '%' || value == '&' || value == '\'' ||
	       value == '*' || value == '+' || value == '-' ||
	       value == '.' || value == '^' || value == '_' ||
	       value == '`' || value == '|' || value == '~';
}

/*
 * Validate the complete field-name token and the immediately following
 * colon. A whitespace or invalid byte before the colon is a malformed
 * request header, even when the field is otherwise ignored by this server.
 */
static inline int
wsd_http_header_field_name_is_valid(const char *line)
{
	const unsigned char *cursor = (const unsigned char *)line;

	if (!cursor || !wsd_http_token_character(*cursor))
		return 0;
	while (wsd_http_token_character(*cursor))
		++cursor;
	return *cursor == ':';
}

static inline const unsigned char *
wsd_http_skip_ows(const unsigned char *value)
{
	while (*value == ' ' || *value == '\t')
		++value;
	return value;
}

/* Consume one RFC quoted-string, including quoted-pair escapes. */
static inline int
wsd_http_parse_quoted_string(const unsigned char **cursor)
{
	const unsigned char *value;

	if (!cursor || !*cursor || **cursor != '"') {
		errno = EINVAL;
		return -1;
	}
	value = *cursor + 1;
	while (*value) {
		if (*value == '"') {
			*cursor = value + 1;
			return 0;
		}
		if (*value == '\\') {
			unsigned char escaped = value[1];

			if (!(escaped == '\t' || escaped == ' ' ||
			      (escaped >= 0x21 && escaped <= 0x7e) ||
			      escaped >= 0x80)) {
				errno = EINVAL;
				return -1;
			}
			value += 2;
			continue;
		}
		if (*value == '\t' || *value == ' ' || *value == '!' ||
		    (*value >= '#' && *value <= '[') ||
		    (*value >= ']' && *value <= '~') || *value >= 0x80) {
			++value;
			continue;
		}
		errno = EINVAL;
		return -1;
	}
	errno = EINVAL;
	return -1;
}

/*
 * Accept syntactically valid semicolon-delimited media-type parameters.
 * SOAP 1.2 registers optional "charset" and "action" parameters; the server
 * uses the SOAP envelope for dispatch and therefore validates MIME syntax
 * without interpreting unrelated parameter semantics.
 */
static inline int
wsd_http_content_type_parameters_valid(const char *parameters)
{
	const unsigned char *cursor = (const unsigned char *)parameters;

	if (!cursor) {
		errno = EINVAL;
		return 0;
	}
	cursor = wsd_http_skip_ows(cursor);
	while (*cursor) {
		if (*cursor != ';')
			return 0;
		cursor = wsd_http_skip_ows(cursor + 1);
		if (!wsd_http_token_character(*cursor))
			return 0;
		while (wsd_http_token_character(*cursor))
			++cursor;
		cursor = wsd_http_skip_ows(cursor);
		if (*cursor != '=')
			return 0;
		cursor = wsd_http_skip_ows(cursor + 1);
		if (*cursor == '"') {
			if (wsd_http_parse_quoted_string(&cursor) != 0)
				return 0;
		} else {
			if (!wsd_http_token_character(*cursor))
				return 0;
			while (wsd_http_token_character(*cursor))
				++cursor;
		}
		cursor = wsd_http_skip_ows(cursor);
	}
	return 1;
}

/*
 * Media type tokens are case-insensitive. Permit valid MIME parameters and
 * trailing optional whitespace while rejecting malformed or comma-joined
 * values rather than accepting an ambiguous Content-Type.
 */
static inline int
wsd_http_content_type_is_soap(const char *value)
{
	static const char media_type[] = "application/soap+xml";
	size_t length;

	if (!value)
		return 0;
	length = sizeof(media_type) - 1;
	if (strncasecmp(value, media_type, length) != 0)
		return 0;
	value += length;
	return wsd_http_content_type_parameters_valid(value);
}

/*
 * This endpoint accepts bounded Content-Length bodies, not transfer coding.
 * Also flag whitespace/no-colon lookalikes: RFC 9112 requires a server to
 * reject whitespace between a field name and colon rather than ignore it.
 */
static inline int
wsd_http_is_transfer_encoding_header(const char *line)
{
	static const char field[] = "Transfer-Encoding";
	const char *cursor;

	if (!line || strncasecmp(line, field, sizeof(field) - 1) != 0)
		return 0;
	cursor = line + sizeof(field) - 1;
	return *cursor == ':' || *cursor == '\0' ||
	       *cursor == ' ' || *cursor == '\t';
}

#endif
 || value == '&' ||
	       value == '\'' || value == '(' || value == ')' ||
	       value == '*' || value == '+' || value == ',' ||
	       value == ';' || value == '=';
}

static inline int
wsd_http_host_hex_digit(unsigned char value)
{
	return (value >= '0' && value <= '9') ||
	       (value >= 'A' && value <= 'F') ||
	       (value >= 'a' && value <= 'f');
}

/* Validate the bracketed IPvFuture alternative from RFC 3986. */
static inline int
wsd_http_host_ipvfuture_is_valid(const unsigned char *value, size_t length)
{
	size_t index = 1, version_digits = 0, address_chars = 0;

	if (!value || length < 4 || (value[0] != 'v' && value[0] != 'V'))
		return 0;
	while (index < length && wsd_http_host_hex_digit(value[index])) {
		++index;
		++version_digits;
	}
	if (version_digits == 0 || index >= length || value[index++] != '.')
		return 0;
	for (; index < length; ++index) {
		if (!wsd_http_host_unreserved(value[index]) &&
		    !wsd_http_host_sub_delimiter(value[index]) &&
		    value[index] != ':')
			return 0;
		++address_chars;
	}
	return address_chars != 0;
}

/* A Host field is one URI authority, not an unparsed header extension. */
static inline int
wsd_http_host_value_is_valid(const char *value)
{
	const unsigned char *start, *end, *host_end, *cursor, *port;
	size_t host_length;

	if (!value)
		return 0;
	start = (const unsigned char *)value;
	while (*start == ' ' || *start == '\t')
		++start;
	end = start + strlen((const char *)start);
	while (end > start && (end[-1] == ' ' || end[-1] == '\t'))
		--end;
	if (start == end)
		return 0;

	if (*start == '[') {
		const unsigned char *close;
		char address[INET6_ADDRSTRLEN];
		struct in6_addr parsed_address;

		close = memchr(start + 1, ']', (size_t)(end - start - 1));
		if (!close || close == start + 1)
			return 0;
		host_length = (size_t)(close - start - 1);
		if (wsd_http_host_ipvfuture_is_valid(start + 1, host_length)) {
			/* The IPvFuture literal has already been checked. */
		} else {
			if (host_length >= sizeof(address))
				return 0;
			memcpy(address, start + 1, host_length);
			address[host_length] = '\0';
			if (inet_pton(AF_INET6, address, &parsed_address) != 1)
				return 0;
		}
		cursor = close + 1;
		if (cursor == end)
			return 1;
		if (*cursor++ != ':')
			return 0;
		port = cursor;
	} else {
		host_end = memchr(start, ':', (size_t)(end - start));
		if (host_end) {
			/* Unbracketed IPv6 literals are not valid URI authorities. */
			if (memchr(host_end + 1, ':', (size_t)(end - host_end - 1)))
				return 0;
			port = host_end + 1;
		} else {
			host_end = end;
			port = end;
		}
		if (host_end == start)
			return 0;
		for (cursor = start; cursor < host_end; ++cursor) {
			if (wsd_http_host_unreserved(*cursor) ||
			    wsd_http_host_sub_delimiter(*cursor))
				continue;
			if (*cursor == '%' && host_end - cursor >= 3 &&
			    wsd_http_host_hex_digit(cursor[1]) &&
			    wsd_http_host_hex_digit(cursor[2])) {
				cursor += 2;
				continue;
			}
			return 0;
		}
	}
	for (cursor = port; cursor < end; ++cursor) {
		if (*cursor < '0' || *cursor > '9')
			return 0;
	}
	return 1;
}

/*
 * Recognize Host without accepting malformed field-name lookalikes. The
 * parser separately rejects duplicate occurrences for every HTTP version.
 */
static inline int
wsd_http_host_header_value(const char *line, const char **value)
{
	static const char field[] = "Host";
	const char *cursor;

	if (!line || !value) {
		errno = EINVAL;
		return -1;
	}
	if (strncasecmp(line, field, sizeof(field) - 1) != 0)
		return 0;
	cursor = line + sizeof(field) - 1;
	if (*cursor != ':') {
		if (*cursor == '\0' || *cursor == ' ' || *cursor == '\t') {
			errno = EINVAL;
			return -1;
		}
		return 0;
	}
	++cursor;
	while (*cursor == ' ' || *cursor == '\t')
		++cursor;
	*value = cursor;
	return 1;
}

/*
 * HTTP/1.x versions use the exact HTTP/DIGIT.DIGIT grammar. HTTP/1.0 is
 * supported, and RFC 9110 §2.5 requires a recipient to process a higher
 * minor version of a supported major version as its highest supported
 * minor version. Other major versions are syntactically valid but unsupported.
 * Return zero for supported versions or an HTTP error status for rejection.
 */
static inline int
wsd_http_request_version_status(const char *version)
{
	if (!version || strlen(version) != 8 ||
	    memcmp(version, "HTTP/", 5) != 0 ||
	    version[5] < '0' || version[5] > '9' ||
	    version[6] != '.' ||
	    version[7] < '0' || version[7] > '9')
		return 400;

	return version[5] == '1' ? 0 : 505;
}

/*
 * HTTP token characters (RFC 9110 tchar). Parameter names and unquoted
 * parameter values use this grammar; explicit ASCII checks avoid locale
 * dependent ctype behavior on arbitrary header bytes.
 */
static inline int
wsd_http_token_character(unsigned char value)
{
	return (value >= '0' && value <= '9') ||
	       (value >= 'A' && value <= 'Z') ||
	       (value >= 'a' && value <= 'z') ||
	       value == '!' || value == '#' || value == '$' ||
	       value == '%' || value == '&' || value == '\'' ||
	       value == '*' || value == '+' || value == '-' ||
	       value == '.' || value == '^' || value == '_' ||
	       value == '`' || value == '|' || value == '~';
}

/*
 * Validate the complete field-name token and the immediately following
 * colon. A whitespace or invalid byte before the colon is a malformed
 * request header, even when the field is otherwise ignored by this server.
 */
static inline int
wsd_http_header_field_name_is_valid(const char *line)
{
	const unsigned char *cursor = (const unsigned char *)line;

	if (!cursor || !wsd_http_token_character(*cursor))
		return 0;
	while (wsd_http_token_character(*cursor))
		++cursor;
	return *cursor == ':';
}

static inline const unsigned char *
wsd_http_skip_ows(const unsigned char *value)
{
	while (*value == ' ' || *value == '\t')
		++value;
	return value;
}

/* Consume one RFC quoted-string, including quoted-pair escapes. */
static inline int
wsd_http_parse_quoted_string(const unsigned char **cursor)
{
	const unsigned char *value;

	if (!cursor || !*cursor || **cursor != '"') {
		errno = EINVAL;
		return -1;
	}
	value = *cursor + 1;
	while (*value) {
		if (*value == '"') {
			*cursor = value + 1;
			return 0;
		}
		if (*value == '\\') {
			unsigned char escaped = value[1];

			if (!(escaped == '\t' || escaped == ' ' ||
			      (escaped >= 0x21 && escaped <= 0x7e) ||
			      escaped >= 0x80)) {
				errno = EINVAL;
				return -1;
			}
			value += 2;
			continue;
		}
		if (*value == '\t' || *value == ' ' || *value == '!' ||
		    (*value >= '#' && *value <= '[') ||
		    (*value >= ']' && *value <= '~') || *value >= 0x80) {
			++value;
			continue;
		}
		errno = EINVAL;
		return -1;
	}
	errno = EINVAL;
	return -1;
}

/*
 * Accept syntactically valid semicolon-delimited media-type parameters.
 * SOAP 1.2 registers optional "charset" and "action" parameters; the server
 * uses the SOAP envelope for dispatch and therefore validates MIME syntax
 * without interpreting unrelated parameter semantics.
 */
static inline int
wsd_http_content_type_parameters_valid(const char *parameters)
{
	const unsigned char *cursor = (const unsigned char *)parameters;

	if (!cursor) {
		errno = EINVAL;
		return 0;
	}
	cursor = wsd_http_skip_ows(cursor);
	while (*cursor) {
		if (*cursor != ';')
			return 0;
		cursor = wsd_http_skip_ows(cursor + 1);
		if (!wsd_http_token_character(*cursor))
			return 0;
		while (wsd_http_token_character(*cursor))
			++cursor;
		cursor = wsd_http_skip_ows(cursor);
		if (*cursor != '=')
			return 0;
		cursor = wsd_http_skip_ows(cursor + 1);
		if (*cursor == '"') {
			if (wsd_http_parse_quoted_string(&cursor) != 0)
				return 0;
		} else {
			if (!wsd_http_token_character(*cursor))
				return 0;
			while (wsd_http_token_character(*cursor))
				++cursor;
		}
		cursor = wsd_http_skip_ows(cursor);
	}
	return 1;
}

/*
 * Media type tokens are case-insensitive. Permit valid MIME parameters and
 * trailing optional whitespace while rejecting malformed or comma-joined
 * values rather than accepting an ambiguous Content-Type.
 */
static inline int
wsd_http_content_type_is_soap(const char *value)
{
	static const char media_type[] = "application/soap+xml";
	size_t length;

	if (!value)
		return 0;
	length = sizeof(media_type) - 1;
	if (strncasecmp(value, media_type, length) != 0)
		return 0;
	value += length;
	return wsd_http_content_type_parameters_valid(value);
}

/*
 * This endpoint accepts bounded Content-Length bodies, not transfer coding.
 * Also flag whitespace/no-colon lookalikes: RFC 9112 requires a server to
 * reject whitespace between a field name and colon rather than ignore it.
 */
static inline int
wsd_http_is_transfer_encoding_header(const char *line)
{
	static const char field[] = "Transfer-Encoding";
	const char *cursor;

	if (!line || strncasecmp(line, field, sizeof(field) - 1) != 0)
		return 0;
	cursor = line + sizeof(field) - 1;
	return *cursor == ':' || *cursor == '\0' ||
	       *cursor == ' ' || *cursor == '\t';
}

#endif
