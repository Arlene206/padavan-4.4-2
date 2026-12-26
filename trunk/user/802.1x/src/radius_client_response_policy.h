#ifndef RADIUS_CLIENT_RESPONSE_POLICY_H
#define RADIUS_CLIENT_RESPONSE_POLICY_H

/*
 * A RADIUS request is acknowledged only by a handler that accepted the
 * response. UNKNOWN covers malformed or unauthenticated responses and must
 * leave the request eligible for retransmission.
 */
static inline int
radius_client_response_should_ack(int result, int processed_result,
                                  int queued_result)
{
	return result == processed_result || result == queued_result;
}

#endif /* RADIUS_CLIENT_RESPONSE_POLICY_H */
