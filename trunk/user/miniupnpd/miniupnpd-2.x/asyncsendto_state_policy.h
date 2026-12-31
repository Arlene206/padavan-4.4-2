#ifndef MINIUPNPD_ASYNCSENDTO_STATE_POLICY_H
#define MINIUPNPD_ASYNCSENDTO_STATE_POLICY_H

/*
 * A scheduled packet is inspected by both the producer and the select loop.
 * Keep one enum type and stable values across those two paths.
 */
enum miniupnpd_asyncsendto_state {
	MINIUPNPD_ASYNCSENDTO_SCHEDULED = 1,
	MINIUPNPD_ASYNCSENDTO_WAIT_READY = 2,
	MINIUPNPD_ASYNCSENDTO_SEND_NOW = 3
};

#endif
