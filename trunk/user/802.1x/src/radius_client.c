
#include <stdlib.h>
#include <stdio.h>
#include <unistd.h>
#include <netinet/in.h>
#include <string.h>
#include <time.h>
#include <errno.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <arpa/inet.h>

#include "rtdot1x.h"
#include "radius.h"
#include "radius_client.h"
#include "sta_info.h"
#include "eloop.h"
#include "radius_client_retry_timer_policy.h"
#include "radius_client_response_socket_policy.h"
#include "radius_client_server_switch_policy.h"
#include "radius_client_response_policy.h"
#include "radius_client_packet_debug_policy.h"
#include "radius_client_primary_retry_policy.h"

/* Defaults for RADIUS retransmit values (exponential backoff) */
#define RADIUS_CLIENT_FIRST_WAIT 1 /* seconds */
#define RADIUS_CLIENT_MAX_WAIT 120 /* seconds */
#define RADIUS_CLIENT_MAX_RETRIES 10 /* maximum number of retransmit attempts
					  * before entry is removed from retransmit list */
#define RADIUS_CLIENT_MAX_ENTRIES 30 /* maximum number of entries in retransmit
					  * list (oldest will be removed, if this limit is exceeded) */
#define RADIUS_CLIENT_NUM_FAILOVER 4 /* try to change RADIUS server after this
					  * many failed retry attempts */

static int
Radius_change_server(rtapd *rtapd, struct hostapd_radius_server *nserv,
			 struct hostapd_radius_server *oserv, int sock, int apidx, int auth);

static void
Radius_retry_primary_timer(void *eloop_ctx, void *timeout_ctx);
static void
Radius_client_timer(void *eloop_ctx, void *timeout_ctx);

static int Radius_client_cancel_retry_timeout(void *context)
{
	rtapd *client = context;

	if (!client) {
		errno = EINVAL;
		return -1;
	}
	return eloop_cancel_timeout(Radius_client_timer, client, NULL) < 0 ? -1 : 0;
}

static int Radius_client_register_retry_timeout(unsigned int delay,
						void *context)
{
	if (!context) {
		errno = EINVAL;
		return -1;
	}
	return eloop_register_timeout(delay, 0, Radius_client_timer,
				      context, NULL);
}

static int Radius_client_reschedule_retry_timer(rtapd *rtapd)
{
	struct radius_msg_list *entry;
	time_t now, first = 0;
	size_t pending_count = 0;
	unsigned int delay = 0;

	if (!rtapd || !rtapd->radius) {
		errno = EINVAL;
		return -1;
	}

	for (entry = rtapd->radius->msgs; entry; entry = entry->next) {
		if (pending_count == 0 || entry->next_try < first)
			first = entry->next_try;
		pending_count++;
	}
	if (pending_count) {
		if (!radius_client_retry_clock_read_succeeded(time(&now))) {
			if (errno == 0)
				errno = EIO;
			DBGPRINT(RT_DEBUG_ERROR,
				 "Could not read system clock for RADIUS retry timer; dropping pending requests\\n");
			Radius_client_flush(rtapd);
			return -1;
		}
		if (first > now)
			delay = (unsigned int)(first - now);
	}

	if (radius_client_retry_timer_reschedule_with(
		    pending_count ? 1 : 0, delay,
		    Radius_client_cancel_retry_timeout,
		    Radius_client_register_retry_timeout, rtapd) != 0) {
		if (errno == 0)
			errno = EIO;
		DBGPRINT(RT_DEBUG_ERROR,
			 "Could not rebuild RADIUS retry timer after queue change; dropping pending requests\n");
		Radius_client_flush(rtapd);
		return -1;
	}

	return 0;
}

static int Radius_client_schedule_primary_retry(rtapd *rtapd)
{
	int interval = rtapd->conf->radius_retry_primary_interval;

	if (interval == 0)
		return 0;

	/* Reinitialization may have cancelled the old timer; never duplicate it. */
	eloop_cancel_timeout(Radius_retry_primary_timer, rtapd, NULL);
	if (eloop_register_timeout(interval, 0,
				   Radius_retry_primary_timer, rtapd, NULL) != 0)
	{
		DBGPRINT(RT_DEBUG_ERROR,
			"Could not schedule primary RADIUS retry timer; automatic primary failback stops until reinitialization\n");
		return -1;
	}
	return 0;
}

static void Radius_client_msg_free(struct radius_msg_list *req)
{
	Radius_msg_free(req->msg);
	free(req->msg);
	free(req);
}

static void Radius_client_msg_requeue(rtapd *rtapd, struct radius_msg_list *req)
{
	req->next = rtapd->radius->msgs;
	rtapd->radius->msgs = req;
	rtapd->radius->num_msgs++;
}

int Radius_client_register(rtapd *apd, RadiusType msg_type,
			   RadiusRxResult (*handler)(rtapd *apd, struct radius_msg *msg, struct radius_msg *req,
							 u8 *shared_secret, size_t shared_secret_len, u8 ApIdx, void *data), void *data)
{
	struct radius_rx_handler **handlers, *newh;
	size_t *num;

	handlers = &apd->radius->auth_handlers;
	num = &apd->radius->num_auth_handlers;

	newh = (struct radius_rx_handler *)
		realloc(*handlers, (*num + 1) * sizeof(struct radius_rx_handler));
	if (newh == NULL)
		return -1;

	newh[*num].handler = handler;
	newh[*num].data = data;
	(*num)++;
	*handlers = newh;

	return 0;
}

static int Radius_client_retransmit(rtapd *rtapd, struct radius_msg_list *entry, time_t now)
{
	int s;

#ifdef MULTIPLE_RADIUS
	s = rtapd->radius->mbss_auth_serv_sock[entry->ApIdx];
#else
	s = rtapd->radius->auth_serv_sock;
#endif
	/* retransmit; remove entry if too many attempts */
	entry->attempts++;

	if (send(s, entry->msg->buf, entry->msg->buf_used, 0) < 0)
		perror("send[RADIUS]");

	entry->next_try = now + entry->next_wait;
	entry->next_wait *= 2;
	if (entry->next_wait > RADIUS_CLIENT_MAX_WAIT)
		entry->next_wait = RADIUS_CLIENT_MAX_WAIT;
	if (entry->attempts >= RADIUS_CLIENT_MAX_RETRIES)
	{
		DBGPRINT(RT_DEBUG_ERROR,"Removing un-ACKed RADIUS message due to too many failed retransmit attempts\n");
		return 1;
	}

	return 0;
}

static void Radius_client_timer(void *eloop_ctx, void *timeout_ctx)
{
	rtapd *rtapd = eloop_ctx;
	time_t now, first;
	struct radius_msg_list *entry, *prev, *tmp;
#ifdef MULTIPLE_RADIUS
	int	i;
	int mbss_auth_failover[MAX_MBSSID_NUM];
#else
	int auth_failover = 0;
#endif

#ifdef MULTIPLE_RADIUS
	for (i = 0; i < MAX_MBSSID_NUM; i++)
		mbss_auth_failover[i] = 0;
#endif

	entry = rtapd->radius->msgs;
	if (!entry)
		return;

	if (!radius_client_retry_clock_read_succeeded(time(&now))) {
		if (errno == 0)
			errno = EIO;
		DBGPRINT(RT_DEBUG_ERROR,
			 "Could not read system clock in RADIUS timer; dropping pending requests\\n");
		Radius_client_flush(rtapd);
		return;
	}
	first = 0;

	prev = NULL;
	while (entry)
	{
		if (now >= entry->next_try && Radius_client_retransmit(rtapd, entry, now))
		{
			if (prev)
				prev->next = entry->next;
			else
				rtapd->radius->msgs = entry->next;

			tmp = entry;
			entry = entry->next;
			Ap_clear_sta_radius_identifier(rtapd, tmp->msg->hdr->identifier, tmp->ApIdx);
			Radius_client_msg_free(tmp);
			rtapd->radius->num_msgs =
				radius_client_pending_count_after_remove(
					rtapd->radius->num_msgs);
			continue;
		}

		if (entry->attempts > RADIUS_CLIENT_NUM_FAILOVER)
		{
			if (entry->msg_type == RADIUS_AUTH)
			{
#ifdef MULTIPLE_RADIUS
				mbss_auth_failover[entry->ApIdx]++;
#else
				auth_failover++;
#endif
				DBGPRINT(RT_DEBUG_WARN, "Radius_client_timer : Failed retry attempts(%d) \n", RADIUS_CLIENT_NUM_FAILOVER);
			}	
		}

		if (first == 0 || entry->next_try < first)
			first = entry->next_try;

		prev = entry;
		entry = entry->next;
	}

	if (rtapd->radius->msgs)
	{
		if (first < now)
			first = now;
		if (radius_client_retry_schedule_action(
			eloop_register_timeout(first - now, 0,
				Radius_client_timer, rtapd, NULL), 1) ==
		    RADIUS_CLIENT_RETRY_SCHEDULE_FLUSH_PENDING)
		{
			DBGPRINT(RT_DEBUG_ERROR,
				"Could not reschedule RADIUS retransmission timer; dropping pending requests\n");
			Radius_client_flush(rtapd);
			return;
		}
	}
#ifdef MULTIPLE_RADIUS
	for (i = 0; i < rtapd->conf->SsidNum; i++)
	{	
		if (mbss_auth_failover[i] && rtapd->conf->mbss_num_auth_servers[i] > 1)
		{
			struct hostapd_radius_server *next, *old;
			int connect_result;

			old = rtapd->conf->mbss_auth_server[i];
			next = old + 1;
			if (next > &(rtapd->conf->mbss_auth_servers[i][rtapd->conf->mbss_num_auth_servers[i]- 1]))
				next = rtapd->conf->mbss_auth_servers[i];
			connect_result = Radius_change_server(
				rtapd, next, old,
				rtapd->radius->mbss_auth_serv_sock[i], i, 1);
			rtapd->conf->mbss_auth_server[i] =
				radius_client_server_after_connect(old, next, connect_result);
			if (connect_result == 0)
				DBGPRINT(RT_DEBUG_WARN, "Radius_client_timer : switched RADIUS server for %s%d\n", rtapd->prefix_wlan_name, i);
			else
				DBGPRINT(RT_DEBUG_WARN, "Radius_client_timer : failover connect failed for %s%d; keeping current server\n", rtapd->prefix_wlan_name, i);
		}	
	}
#else
	if (auth_failover && rtapd->conf->num_auth_servers > 1)
	{
		struct hostapd_radius_server *next, *old;
		int connect_result;

		old = rtapd->conf->auth_server;
		next = old + 1;
		if (next > &(rtapd->conf->auth_servers[rtapd->conf->num_auth_servers - 1]))
			next = rtapd->conf->auth_servers;
		connect_result = Radius_change_server(
			rtapd, next, old, rtapd->radius->auth_serv_sock, 0, 1);
		rtapd->conf->auth_server =
			radius_client_server_after_connect(old, next, connect_result);
		if (connect_result == 0)
			DBGPRINT(RT_DEBUG_WARN, "==> Radius_client_timer : switched RADIUS server\n");
		else
			DBGPRINT(RT_DEBUG_WARN, "Radius_client_timer : failover connect failed; keeping current server\n");
	}
#endif			
}

static int Radius_client_list_add(rtapd *rtapd, struct radius_msg *msg,
				   RadiusType msg_type, u8 *shared_secret, size_t shared_secret_len, u8 ApIdx)
{
	struct radius_msg_list *entry, *prev;
	int queue_was_empty;

	if (eloop_terminated())
	{
		/* No point in adding entries to retransmit queue since event
		 * loop has already been terminated. */
		DBGPRINT(RT_DEBUG_TRACE,"eloop_terminate \n");
		Ap_clear_sta_radius_identifier(rtapd, msg->hdr->identifier, ApIdx);
		Radius_msg_free(msg);
		free(msg);
		return -1;
	}

	entry = malloc(sizeof(*entry));
	if (entry == NULL)
	{
		DBGPRINT(RT_DEBUG_TRACE,"Failed to add RADIUS packet into retransmit list\n");
		Ap_clear_sta_radius_identifier(rtapd, msg->hdr->identifier, ApIdx);
		Radius_msg_free(msg);
		free(msg);
		return -1;
	}

	memset(entry, 0, sizeof(*entry));
	entry->msg = msg;
	entry->msg_type = msg_type;
	entry->shared_secret = shared_secret;
	entry->shared_secret_len = shared_secret_len;
	entry->ApIdx = ApIdx;
	if (!radius_client_retry_clock_read_succeeded(time(&entry->first_try))) {
		if (errno == 0)
			errno = EIO;
		DBGPRINT(RT_DEBUG_ERROR,
			 "Could not read system clock for new RADIUS request; dropping request\\n");
		Ap_clear_sta_radius_identifier(rtapd, entry->msg->hdr->identifier, entry->ApIdx);
		Radius_client_msg_free(entry);
		return -1;
	}
	entry->next_try = entry->first_try + RADIUS_CLIENT_FIRST_WAIT;
	entry->attempts = 1;
	entry->next_wait = RADIUS_CLIENT_FIRST_WAIT * 2;

	queue_was_empty = rtapd->radius->msgs == NULL;
	if (queue_was_empty)
	{
		if (radius_client_retry_schedule_action(
			eloop_register_timeout(RADIUS_CLIENT_FIRST_WAIT, 0,
				Radius_client_timer, rtapd, NULL), 0) ==
		    RADIUS_CLIENT_RETRY_SCHEDULE_DROP_NEW)
		{
			DBGPRINT(RT_DEBUG_ERROR,
				"Could not schedule RADIUS retransmission timer; dropping new request\n");
			Ap_clear_sta_radius_identifier(rtapd, entry->msg->hdr->identifier, entry->ApIdx);
			Radius_client_msg_free(entry);
			return -1;
		}
	}

	entry->next = rtapd->radius->msgs;
	rtapd->radius->msgs = entry;

	if (rtapd->radius->num_msgs >= RADIUS_CLIENT_MAX_ENTRIES)
	{
		DBGPRINT(RT_DEBUG_TRACE,"Removing the oldest un-ACKed RADIUS packet due to retransmit list limits.\n");
		prev = NULL;
		while (entry->next)
		{
			prev = entry;
			entry = entry->next;
		}
		if (prev)
		{
			prev->next = NULL;
			Ap_clear_sta_radius_identifier(rtapd, entry->msg->hdr->identifier, entry->ApIdx);
			Radius_client_msg_free(entry);
		}
	} else
		rtapd->radius->num_msgs++;

	/*
	 * A new request can be due before an older request's backed-off timeout.
	 * Rebuild after insertion and capacity eviction to arm the earliest
	 * deadline across the complete pending queue.
	 */
	if (!queue_was_empty &&
	    Radius_client_reschedule_retry_timer(rtapd) != 0)
		return -1;

	return 0;
}

int Radius_client_send(rtapd *rtapd, struct radius_msg *msg, RadiusType msg_type, u8 ApIdx)
{
	u8 *shared_secret;
	size_t shared_secret_len;
	char *name;
	int s, res = 0;

#ifdef MULTIPLE_RADIUS
	if (ApIdx >= MAX_MBSSID_NUM ||
	    rtapd->conf->mbss_auth_server[ApIdx] == NULL ||
	    rtapd->radius->mbss_auth_serv_sock[ApIdx] < 0)
	{
		DBGPRINT(RT_DEBUG_ERROR,
			 "Cannot send RADIUS request for invalid MBSSID index/socket (%u)\n",
			 ApIdx);
		Ap_clear_sta_radius_identifier(rtapd, msg->hdr->identifier, ApIdx);
		Radius_msg_free(msg);
		free(msg);
		return -1;
	}
	shared_secret = rtapd->conf->mbss_auth_server[ApIdx]->shared_secret;
	shared_secret_len = rtapd->conf->mbss_auth_server[ApIdx]->shared_secret_len;
	s = rtapd->radius->mbss_auth_serv_sock[ApIdx];
	DBGPRINT(RT_DEBUG_TRACE, "Send packet to server (%s)\n",
			inet_ntoa(rtapd->conf->mbss_auth_server[ApIdx]->addr));
#else
	shared_secret = rtapd->conf->auth_server->shared_secret;
	shared_secret_len = rtapd->conf->auth_server->shared_secret_len;
	s = rtapd->radius->auth_serv_sock;
#endif
	if (Radius_msg_finish(msg, shared_secret, shared_secret_len) != 0)
	{
		DBGPRINT(RT_DEBUG_ERROR,"Could not finalize RADIUS authentication packet\n");
		Ap_clear_sta_radius_identifier(rtapd, msg->hdr->identifier, ApIdx);
		Radius_msg_free(msg);
		free(msg);
		return -1;
	}
	name = "authentication";

	/*
	 * Establish retry ownership before the first send. If memory or timer
	 * allocation fails, do not transmit a request that cannot be matched
	 * or retransmitted; Radius_client_list_add() frees msg on failure.
	 */
	if (Radius_client_list_add(rtapd, msg, msg_type,
				   shared_secret, shared_secret_len, ApIdx) != 0)
	{
		DBGPRINT(RT_DEBUG_ERROR,
			 "Could not queue initial RADIUS request; not sending packet\n");
		return -1;
	}

	res = send(s, msg->buf, msg->buf_used, 0);
	if (res < 0)
		perror("send[RADIUS]");

	return res;
}

static void Radius_client_receive(int sock, void *eloop_ctx, void *sock_ctx)
{
	rtapd *rtapd = eloop_ctx;
	RadiusType msg_type = (RadiusType) sock_ctx;
	int len, i, len_80211hdr = 24, debug_len;
	unsigned char buf[3000];
	struct radius_msg *msg;
	struct radius_rx_handler *handlers;
	size_t num_handlers;
	struct radius_msg_list *req, *prev_req;

	DBGPRINT(RT_DEBUG_TRACE, "RADIUS_CLIENT_RECEIVE : msg_type= %d \n", msg_type);
	len = recv(sock, buf, sizeof(buf), 0);
	if (len < 0)
	{
		perror("recv[RADIUS]");
		return;
	}
	if (len == sizeof(buf))
	{
		DBGPRINT(RT_DEBUG_ERROR,"Possibly too long UDP frame for our buffer - dropping it\n");
		return;
	}
	
	debug_len = radius_client_packet_debug_length(len, len_80211hdr);
	if (debug_len > 0 && buf[0] != 0xff)
	{
		DBGPRINT(RT_DEBUG_INFO,"  r_dump %d bytes:",len);
		for (i = 0; i < debug_len; i++)
			DBGPRINT(RT_DEBUG_INFO," %02x", buf[i]);
		DBGPRINT(RT_DEBUG_INFO,"\n");
	}

	msg = Radius_msg_parse(buf, len);
	if (msg == NULL)
	{
		DBGPRINT(RT_DEBUG_ERROR,"Parsing incoming RADIUS frame failed\n");
		return;
	}

	handlers = rtapd->radius->auth_handlers;
	num_handlers = rtapd->radius->num_auth_handlers;

	prev_req = NULL;
	req = rtapd->radius->msgs;
	while (req)
	{
		/* TODO: also match by src addr:port of the packet when using
		 * alternative RADIUS servers (?) */
#ifdef MULTIPLE_RADIUS
		/* A response is valid only on the socket for the request's BSS. */
		if (req->msg_type == msg_type &&
		    req->msg->hdr->identifier == msg->hdr->identifier &&
		    req->ApIdx < MAX_MBSSID_NUM &&
		    radius_client_response_socket_matches(
			    rtapd->radius->mbss_auth_serv_sock[req->ApIdx], sock))
#else
		if (req->msg_type == msg_type &&
		    req->msg->hdr->identifier == msg->hdr->identifier)
#endif
			break;

		prev_req = req;
		req = req->next;
	}

	if (req == NULL)
	{
		goto fail;
	}

	/* Detach while handlers run so a challenge callback can safely send a
	 * new request without finding/reusing this Identifier. Only an accepted
	 * response consumes the detached request. */
	if (prev_req)
		prev_req->next = req->next;
	else
		rtapd->radius->msgs = req->next;
	rtapd->radius->num_msgs =
		radius_client_pending_count_after_remove(rtapd->radius->num_msgs);

	for (i = 0; i < num_handlers; i++)
	{
		RadiusRxResult res;

		res = handlers[i].handler(rtapd, msg, req->msg, req->shared_secret,
					  req->shared_secret_len, req->ApIdx,
					  handlers[i].data);
		if (!radius_client_response_should_ack(
			    res, RADIUS_RX_PROCESSED, RADIUS_RX_QUEUED))
			continue;

		if (res == RADIUS_RX_PROCESSED)
		{
			Radius_msg_free(msg);
			free(msg);
		}
		Radius_client_msg_free(req);
		(void)Radius_client_reschedule_retry_timer(rtapd);
		return;
	}

	DBGPRINT(RT_DEBUG_WARN,
		 "No RADIUS RX handler accepted response (type=%d code=%d id=%d); retaining request for retry\n",
		 msg_type, msg->hdr->code, msg->hdr->identifier);
	Radius_client_msg_requeue(rtapd, req);
	(void)Radius_client_reschedule_retry_timer(rtapd);

 fail:
	Radius_msg_free(msg);
	free(msg);
}

u8 Radius_client_get_id(rtapd *rtapd)
{
	int queue_changed = 0;
	struct radius_msg_list *entry, *prev, *next;
	u8 id = rtapd->radius->next_radius_identifier++;

	/* Remove expired entries before reusing an 8-bit identifier. */
	entry = rtapd->radius->msgs;
	prev = NULL;
	while (entry)
	{
		next = entry->next;
		if (entry->msg->hdr->identifier == id)
		{
			if (prev)
				prev->next = next;
			else
				rtapd->radius->msgs = next;
			rtapd->radius->num_msgs =
				radius_client_pending_count_after_remove(
					rtapd->radius->num_msgs);
			Ap_clear_sta_radius_identifier(rtapd, entry->msg->hdr->identifier, entry->ApIdx);
			Radius_client_msg_free(entry);
			queue_changed = 1;
		}
		else
			prev = entry;
		entry = next;
	}

	/*
	 * Reusing an identifier can prune the last queued request. Cancel or
	 * rebuild the shared timeout before Radius_client_list_add() schedules
	 * the newly allocated request, otherwise the old callback can survive.
	 */
	if (queue_changed)
		(void)Radius_client_reschedule_retry_timer(rtapd);

	return id;
}

void Radius_client_flush(rtapd *rtapd)
{
	struct radius_msg_list *entry, *prev;

	if (!rtapd->radius)
		return;

	eloop_cancel_timeout(Radius_client_timer, rtapd, NULL);

	entry = rtapd->radius->msgs;
	rtapd->radius->msgs = NULL;
	rtapd->radius->num_msgs = 0;
	while (entry)
	{
		prev = entry;
		entry = entry->next;
		Ap_clear_sta_radius_identifier(rtapd, prev->msg->hdr->identifier, prev->ApIdx);
		Radius_client_msg_free(prev);
	}
}

/*
 * Reconcile the shared retry queue for a successful server transition.
 * MULTIPLE_RADIUS entries carry ApIdx, so only the affected BSS is reset or
 * discarded. Other BSS entries keep their retry deadlines and identifiers.
 */
static int
Radius_client_reconcile_server_queue(rtapd *rtapd, int apidx,
                                     int secret_changed)
{
	struct radius_msg_list **entry;
	time_t now;
	int now_valid = 0;
	int queue_changed = 0;
	int multiple_radius = 0;

	if (!rtapd || !rtapd->radius || apidx < 0 ||
	    (secret_changed != 0 && secret_changed != 1)) {
		errno = EINVAL;
		return -1;
	}
#ifdef MULTIPLE_RADIUS
	multiple_radius = 1;
#endif

	entry = &rtapd->radius->msgs;
	while (*entry) {
		struct radius_msg_list *req = *entry;
		RadiusClientServerQueueAction action;

		action = radius_client_server_queue_action(
			req->ApIdx, (unsigned int)apidx,
			multiple_radius, secret_changed);
		if (action == RADIUS_CLIENT_SERVER_QUEUE_INVALID) {
			errno = EINVAL;
			if (queue_changed)
				(void)Radius_client_reschedule_retry_timer(rtapd);
			return -1;
		}
		if (action == RADIUS_CLIENT_SERVER_QUEUE_DROP) {
			*entry = req->next;
			rtapd->radius->num_msgs =
				radius_client_pending_count_after_remove(
					rtapd->radius->num_msgs);
			Ap_clear_sta_radius_identifier(
				rtapd, req->msg->hdr->identifier, req->ApIdx);
			Radius_client_msg_free(req);
			queue_changed = 1;
			continue;
		}
		if (action == RADIUS_CLIENT_SERVER_QUEUE_RESET_RETRY) {
			if (!now_valid) {
				if (!radius_client_retry_clock_read_succeeded(time(&now)))
					return -1;
				now_valid = 1;
			}
			req->next_try = radius_client_server_queue_retry_deadline(
				now, RADIUS_CLIENT_FIRST_WAIT);
			req->attempts = 0;
			req->next_wait = RADIUS_CLIENT_FIRST_WAIT * 2;
			queue_changed = 1;
		}
		entry = &req->next;
	}

	if (queue_changed)
		return Radius_client_reschedule_retry_timer(rtapd);
	return 0;
}

static int
Radius_change_server(rtapd *rtapd, struct hostapd_radius_server *nserv,
                     struct hostapd_radius_server *oserv, int sock, int apidx, int auth)
{
	struct sockaddr_in serv;

	(void)auth;
	if (nserv == NULL || sock < 0)
		return -1;

	memset(&serv, 0, sizeof(serv));
	serv.sin_family = AF_INET;
	serv.sin_addr.s_addr = nserv->addr.s_addr;
	serv.sin_port = htons(nserv->port);

	/*
	 * RADIUS uses UDP, so connect() selects the peer without waiting for a
	 * handshake. Do not sleep/retry here: this function can run in the
	 * eloop, and a persistent route error must not freeze all station work.
	 * The primary-server timer will retry on its next scheduled interval.
	 */
	if (connect(sock, (struct sockaddr *) &serv, sizeof(serv)) < 0)
	{
		perror("connect[radius]");
		return -1;
	}

{
		int secret_changed;

		secret_changed = !oserv ||
			nserv->shared_secret_len != oserv->shared_secret_len ||
			(nserv->shared_secret_len > 0 &&
			 memcmp(nserv->shared_secret, oserv->shared_secret,
				nserv->shared_secret_len) != 0);
		if (Radius_client_reconcile_server_queue(
			rtapd, apidx, secret_changed) != 0)
			DBGPRINT(RT_DEBUG_ERROR,
				"Could not reconcile pending RADIUS requests after server change\n");
	}

	DBGPRINT(RT_DEBUG_TRACE,
		 "Radius_change_server :: Connect to Radius Server (%s:%d)\n",
		 inet_ntoa(nserv->addr), nserv->port);
	return 0;
}

static void Radius_retry_primary_timer(void *eloop_ctx, void *timeout_ctx)
{
	rtapd *rtapd = eloop_ctx;
	struct hostapd_radius_server *oserv;

	DBGPRINT(RT_DEBUG_TRACE, "RUN Radius_retry_primary_timer.....\n");
#ifdef MULTIPLE_RADIUS
	int	i;

	for (i = 0; i < rtapd->conf->SsidNum; i++)
	{
		if (rtapd->radius->mbss_auth_serv_sock[i] >= 0 && rtapd->conf->mbss_auth_servers[i] &&
		    rtapd->conf->mbss_auth_server[i] != rtapd->conf->mbss_auth_servers[i])
		{
			struct hostapd_radius_server *next;
			int connect_result;

			oserv = rtapd->conf->mbss_auth_server[i];
			next = rtapd->conf->mbss_auth_servers[i];
			connect_result = Radius_change_server(
				rtapd, next, oserv,
				rtapd->radius->mbss_auth_serv_sock[i], i, 1);
			rtapd->conf->mbss_auth_server[i] =
				radius_client_server_after_connect(
					oserv, next, connect_result);
			if (connect_result == 0)
				DBGPRINT(RT_DEBUG_WARN,
					 "Radius_client_timer: switched RADIUS server for %s%d\n",
					 rtapd->prefix_wlan_name, i);
			else
				DBGPRINT(RT_DEBUG_WARN,
					 "Radius_client_timer: primary RADIUS server unavailable for %s%d; keeping current server\n",
					 rtapd->prefix_wlan_name, i);
		}
	}
#else
	if (rtapd->radius->auth_serv_sock >= 0 && rtapd->conf->auth_servers &&
	    rtapd->conf->auth_server != rtapd->conf->auth_servers)
	{
		struct hostapd_radius_server *next;
		int connect_result;

		oserv = rtapd->conf->auth_server;
		next = rtapd->conf->auth_servers;
		connect_result = Radius_change_server(
			rtapd, next, oserv, rtapd->radius->auth_serv_sock, 0, 1);
		rtapd->conf->auth_server =
			radius_client_server_after_connect(oserv, next, connect_result);
		if (connect_result == 0)
			DBGPRINT(RT_DEBUG_WARN,
				 "Radius_client_timer: switched to primary RADIUS server\n");
		else
			DBGPRINT(RT_DEBUG_WARN,
				 "Radius_client_timer: primary RADIUS server unavailable; keeping current server\n");
	}
#endif

	if (radius_client_primary_retry_schedule_required(
		rtapd->conf->radius_retry_primary_interval, 1))
		(void)Radius_client_schedule_primary_retry(rtapd);
}

static void Radius_client_close_auth_sock(int *sock)
{
	int fd;

	if (sock == NULL)
		return;
	fd = *sock;
	*sock = -1;
	if (fd >= 0) {
		eloop_unregister_read_sock(fd);
		close(fd);
	}
}


#ifdef MULTIPLE_RADIUS
static int Radius_client_init_auth(rtapd *rtapd, int apidx)
{		
	if (rtapd->conf->mbss_auth_server[apidx]->addr.s_addr == 0)
	{
		DBGPRINT(RT_DEBUG_WARN, "Radius_client_init_auth: can't create auth RADIUS socket for %s%d (it's invalid IP)\n", rtapd->prefix_wlan_name, apidx);
		return -1;
	}

	rtapd->radius->mbss_auth_serv_sock[apidx] = socket(PF_INET, SOCK_DGRAM, 0);
	if (rtapd->radius->mbss_auth_serv_sock[apidx] < 0)
	{
		perror("socket[PF_INET,SOCK_DGRAM]");
		return -1;
	}

	if (Radius_change_server(rtapd, rtapd->conf->mbss_auth_server[apidx], NULL, rtapd->radius->mbss_auth_serv_sock[apidx], apidx, 1)) {
		Radius_client_close_auth_sock(&rtapd->radius->mbss_auth_serv_sock[apidx]);
		return -1;
	}

	if (eloop_register_read_sock(rtapd->radius->mbss_auth_serv_sock[apidx], Radius_client_receive, rtapd, (void *) RADIUS_AUTH))
	{
		DBGPRINT(RT_DEBUG_ERROR,"Could not register read socket for authentication server - iface-%d\n", apidx);
		Radius_client_close_auth_sock(&rtapd->radius->mbss_auth_serv_sock[apidx]);
		return -1;
	}
	return 0;
}
#else
static int Radius_client_init_auth(rtapd *rtapd)
{
	rtapd->radius->auth_serv_sock = socket(PF_INET, SOCK_DGRAM, 0);
	if (rtapd->radius->auth_serv_sock < 0)
	{
		perror("socket[PF_INET,SOCK_DGRAM]");
		return -1;
	}

	if (Radius_change_server(rtapd, rtapd->conf->auth_server, NULL, rtapd->radius->auth_serv_sock, 0, 1)) {
		Radius_client_close_auth_sock(&rtapd->radius->auth_serv_sock);
		return -1;
	}

	if (eloop_register_read_sock(rtapd->radius->auth_serv_sock, Radius_client_receive, rtapd, (void *) RADIUS_AUTH))
	{
		DBGPRINT(RT_DEBUG_ERROR,"Could not register read socket for authentication server\n");
		Radius_client_close_auth_sock(&rtapd->radius->auth_serv_sock);
		return -1;
	}
	return 0;
}
#endif


int Radius_client_init(rtapd *rtapd)
{
#ifdef MULTIPLE_RADIUS
	int i, ready_sock_count = 0;
#endif

	if (rtapd->radius == NULL)
	{		 
		rtapd->radius = malloc(sizeof(struct radius_client_data));
		if (rtapd->radius == NULL)
			return -1;
		
		memset(rtapd->radius, 0, sizeof(struct radius_client_data));

#ifdef MULTIPLE_RADIUS
		for (i = 0; i < MAX_MBSSID_NUM; i++)
			rtapd->radius->mbss_auth_serv_sock[i] = -1;

#else
		rtapd->radius->auth_serv_sock = -1;
#endif
	}
	
#ifdef MULTIPLE_RADIUS
	// Create socket for auth RADIUS
	for (i = 0; i < rtapd->conf->SsidNum; i++)
	{
		if (rtapd->radius->mbss_auth_serv_sock[i] < 0)
		{
			if (rtapd->conf->mbss_auth_server[i] && (!Radius_client_init_auth(rtapd, i)))
					ready_sock_count++;		
		}
		else
			ready_sock_count++;
	}
	
	if (ready_sock_count == 0)
	{
		DBGPRINT(RT_DEBUG_ERROR, "Radius_client_init : no any auth RADIUS socket ready \n");
		return -1;
	}
	else
		DBGPRINT(RT_DEBUG_TRACE, "Radius_client_init : ready_sock_count %d \n", ready_sock_count);

	if (radius_client_primary_retry_schedule_required(
		rtapd->conf->radius_retry_primary_interval, ready_sock_count) &&
	    Radius_client_schedule_primary_retry(rtapd) != 0)
		return -1;
#else
	if (rtapd->radius->auth_serv_sock < 0 &&
	    rtapd->conf->auth_server && Radius_client_init_auth(rtapd))
		return -1;

	if (radius_client_primary_retry_schedule_required(
		rtapd->conf->radius_retry_primary_interval,
		rtapd->radius->auth_serv_sock >= 0 ? 1 : 0) &&
	    Radius_client_schedule_primary_retry(rtapd) != 0)
		return -1;
#endif	
	return 0;
}

void Radius_client_clear(rtapd *rtapd)
{
	int i;

	if (!rtapd || !rtapd->radius)
		return;

	eloop_cancel_timeout(Radius_retry_primary_timer, rtapd, NULL);
	Radius_client_flush(rtapd);
#ifdef MULTIPLE_RADIUS
	for (i = 0; i < MAX_MBSSID_NUM; i++)
		Radius_client_close_auth_sock(&rtapd->radius->mbss_auth_serv_sock[i]);
#else
	Radius_client_close_auth_sock(&rtapd->radius->auth_serv_sock);
#endif
}


void Radius_client_deinit(rtapd *rtapd)
{
	if (!rtapd || !rtapd->radius)
		return;

	Radius_client_clear(rtapd);
	free(rtapd->radius->auth_handlers);
	free(rtapd->radius);
	rtapd->radius = NULL;
}

