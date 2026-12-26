#ifndef RADIUS_MESSAGE_AUTHENTICATOR_POLICY_H
#define RADIUS_MESSAGE_AUTHENTICATOR_POLICY_H

/*
 * RFC 2869 requires a Message-Authenticator on packets containing EAP-Message.
 * A response without EAP-Message may omit it, but its Response Authenticator
 * must still be verified by Radius_msg_verify().
 */
static inline int
radius_message_authenticator_presence_valid(int has_eap_message,
                                            int has_message_authenticator)
{
	return !has_eap_message || has_message_authenticator;
}

#endif /* RADIUS_MESSAGE_AUTHENTICATOR_POLICY_H */
