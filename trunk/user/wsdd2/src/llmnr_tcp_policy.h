#ifndef LLMNR_TCP_POLICY_H
#define LLMNR_TCP_POLICY_H

#include <errno.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <time.h>

#include "wsd_http_header_policy.h"
#include "wsd_stream_send_policy.h"

#define LLMNR_TCP_PREFIX_LENGTH 2U
#define LLMNR_TCP_MIN_PACKET_LENGTH 17U
#define LLMNR_TCP_MAX_PACKET_LENGTH 65535U
#define LLMNR_TCP_REQUEST_TIMEOUT_MS 5000U

/* Decode the DNS-over-TCP length prefix without accepting empty questions. */
static inline int
llmnr_tcp_frame_length(const uint8_t prefix[LLMNR_TCP_PREFIX_LENGTH],
                       size_t capacity, size_t *packet_length)
{
	 size_t decoded;

	 if (!prefix || !packet_length) {
		 errno = EINVAL;
		 return -1;
	 }

	 decoded = ((size_t)prefix[0] << 8) | (size_t)prefix[1];
	 if (decoded < LLMNR_TCP_MIN_PACKET_LENGTH ||
	     decoded > LLMNR_TCP_MAX_PACKET_LENGTH || decoded > capacity) {
		 errno = EMSGSIZE;
		 return -1;
	 }

	 *packet_length = decoded;
	 return 0;
}

static inline int
llmnr_tcp_frame_prefix(size_t packet_length,
                       uint8_t prefix[LLMNR_TCP_PREFIX_LENGTH])
{
	 if (!prefix) {
		 errno = EINVAL;
		 return -1;
	 }
	 if (packet_length < LLMNR_TCP_MIN_PACKET_LENGTH ||
	     packet_length > LLMNR_TCP_MAX_PACKET_LENGTH) {
		 errno = EMSGSIZE;
		 return -1;
	 }

	 prefix[0] = (uint8_t)(packet_length >> 8);
	 prefix[1] = (uint8_t)packet_length;
	 return 0;
}

/*
 * Read exactly one DNS-over-TCP frame under the caller's absolute deadline.
 * The two-byte prefix and body may arrive in arbitrarily small fragments.
 */
static inline int
llmnr_tcp_read_frame(int fd, uint8_t **packet, size_t *packet_length,
                     const struct timespec *deadline)
{
	uint8_t prefix[LLMNR_TCP_PREFIX_LENGTH];
	uint8_t *body;
	size_t used = 0, decoded;

	if (fd < 0 || !packet || !packet_length || !deadline) {
		errno = EINVAL;
		return -1;
	}
	*packet = NULL;
	*packet_length = 0;

	if (wsd_http_read_exact_until(fd, (char *)prefix, &used,
				     sizeof(prefix), deadline) != 0)
		return -1;
	if (llmnr_tcp_frame_length(prefix, LLMNR_TCP_MAX_PACKET_LENGTH,
				   &decoded) != 0)
		return -1;

	body = (uint8_t *)malloc(decoded);
	if (!body)
		return -1;
	used = 0;
	if (wsd_http_read_exact_until(fd, (char *)body, &used,
				     decoded, deadline) != 0) {
		int saved_errno = errno;
		free(body);
		errno = saved_errno;
		return -1;
	}

	*packet = body;
	*packet_length = decoded;
	return 0;
}

/* Send the length prefix and full DNS payload on one established TCP stream. */
static inline int
llmnr_tcp_send_frame(int fd, const void *packet, size_t packet_length,
                     wsd_stream_send_fn send_fn)
{
	uint8_t prefix[LLMNR_TCP_PREFIX_LENGTH];

	if (fd < 0 || !packet || !send_fn) {
		errno = EINVAL;
		return -1;
	}
	if (llmnr_tcp_frame_prefix(packet_length, prefix) != 0)
		return -1;
	if (wsd_stream_send_all(fd, prefix, sizeof(prefix), send_fn) != 0)
		return -1;
	return wsd_stream_send_all(fd, packet, packet_length, send_fn);
}

#endif /* LLMNR_TCP_POLICY_H */
