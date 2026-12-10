#ifndef RADIUS_CLIENT_RESPONSE_SOCKET_POLICY_H
#define RADIUS_CLIENT_RESPONSE_SOCKET_POLICY_H

/*
 * In MULTIPLE_RADIUS mode each BSS owns a connected UDP socket. A response
 * arriving on one BSS socket must never acknowledge another BSS's request,
 * even when identifiers and shared secrets happen to overlap.
 */
static inline int
radius_client_response_socket_matches(int request_socket, int receive_socket)
{
	return request_socket >= 0 && receive_socket >= 0 &&
		request_socket == receive_socket;
}

#endif /* RADIUS_CLIENT_RESPONSE_SOCKET_POLICY_H */
