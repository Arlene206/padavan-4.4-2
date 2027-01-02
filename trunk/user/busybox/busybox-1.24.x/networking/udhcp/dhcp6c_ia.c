/* vi: set sw=4 ts=4: */
/*
 * Copyright (C) 2003 WIDE Project.
 * All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 * 1. Redistributions of source code must retain the above copyright
 *    notice, this list of conditions and the following disclaimer.
 * 2. Redistributions in binary form must reproduce the above copyright
 *    notice, this list of conditions and the following disclaimer in the
 *    documentation and/or other materials provided with the distribution.
 * 3. Neither the name of the project nor the names of its contributors
 *    may be used to endorse or promote products derived from this software
 *    without specific prior written permission.
 *
 * THIS SOFTWARE IS PROVIDED BY THE PROJECT AND CONTRIBUTORS ``AS IS'' AND
 * ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
 * IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE
 * ARE DISCLAIMED.  IN NO EVENT SHALL THE PROJECT OR CONTRIBUTORS BE LIABLE
 * FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL
 * DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS
 * OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION)
 * HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT
 * LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY
 * OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF
 * SUCH DAMAGE.
 */

#include <errno.h>
#include <netinet/in.h>

#include "dhcp6c.h"
#include "dhcp6c_ia_policy.h"
#include "dhcp6c_pd_sla_policy.h"

typedef enum {IAS_ACTIVE, IAS_RENEW, IAS_REBIND, IAS_REQUEST} iastate_t;

TAILQ_HEAD(iaprefix_list, iaprefix);

struct iaprefix {
	TAILQ_ENTRY(iaprefix) link;

	struct dhcp6_prefix pa;
	unsigned long long updatetime_ms;
	struct dhcp6_timer *timer;
	int cleanup_pending; /* retry a failed kernel removal without a timer */
	int expiry_callback_pending; /* preserve PD expiry notification across delete retries */
	struct iactl *ctl;
	int addr_owned; /* this IA successfully installed its NA address */

	union {
		TAILQ_HEAD(, dhcp6_ifprefix) ifprefix_list; /* interface prefixes */
		const struct dhcp6_if *dhcpif;
	} u;
};

struct ia {
	TAILQ_ENTRY(ia) link;

	/* back pointer to configuration */
	struct ia_conf *conf;

	/* common parameters of IA */
	uint32_t t1;				/* duration for renewal */
	uint32_t t2;				/* duration for rebind  */
	struct dhcp6c_ia_reply_state reply; /* lease clock for current Reply */

	/* internal parameters for renewal/rebinding */
	iastate_t state;
	int cleanup_pending;		/* cleanup retries outlive the IA event */
	int pd_expiry_callback_pending;	/* LAN reconciliation after delegated prefix expiry */
	struct dhcp6_timer *pd_expiry_timer;	/* separate from the IA T2 watchdog */
	int release_pending;		/* retry Release preparation before local cleanup */
	int release_started;		/* do not enqueue duplicate Release events */
	struct dhcp6_timer *timer;

	/* DHCP related parameters */
	struct dhcp6_if *ifp;		/* DHCP interface */
	struct dhcp6_vbuf serverid; /* the server ID that provided this IA */

	/* control information shared with each particular config routine */
	struct iactl *ctl;

	/* authentication parameters for transaction with servers on this IA */
	struct authparam *authparam;
};

struct iactl {
	struct ia *iactl_ia;		/* back pointer to IA */

	int type;

	struct pifc_list *pifc_head;
	struct iaprefix_list iaprefix_head;
};

struct dhcp6_ifprefix {
	TAILQ_ENTRY(dhcp6_ifprefix) plink;

	/* interface configuration */
	struct prefix_ifconf *ifconf;

	/* interface prefix parameters */
	struct in6_addr paddr;
	int plen;

	/* address assigned on the interface based on the prefix */
	struct in6_addr ifaddr;
};


void destruct_iadata(struct dhcp6_eventdata *evd);

static int prepare_iaevent(struct ia *, int);
static int reestablish_ia(struct ia *);
static int remove_ia(struct ia *);
static struct ia *get_ia(struct dhcp6_if *, struct ia_conf *,
    struct dhcp6_listval *, struct dhcp6_vbuf *);
static struct dhcp6_timer *ia_timo(void *);

#if defined CONFIG_UDHCP_DEBUG && CONFIG_UDHCP_DEBUG >= 1
static const char *iastatestr(iastate_t);
#endif

static int update_prefix6(struct ia *, struct dhcp6_listval *,
        struct pifc_list *, const struct dhcp6_if *, struct iactl **, int);
static struct iaprefix *find_iaprefix(struct iaprefix_list *,
    struct dhcp6_prefix *, int);
static int remove_iaprefix(struct iaprefix *, int);

static int iapref_renew(struct iactl *, struct dhcp6_ia *,
        struct dhcp6_eventdata *);
static ALWAYS_INLINE int pref_isvalid(struct iactl *);
static uint32_t pref_duration(struct iactl *);
static uint32_t valid_duration(struct iactl *);
static int pref_cleanup(struct iactl *);
static struct dhcp6_timer *iapref_timo(void *);
static int add_ifprefix(struct iaprefix *,
    struct dhcp6_prefix *, struct prefix_ifconf *);
static int ifprefix_is_installed(struct iaprefix *, struct prefix_ifconf *);


#if ENABLE_FEATURE_DHCP6_AUTH
static struct authparam *copy_authparam(struct authparam *authparam) RETURNS_MALLOC;

static struct authparam *copy_authparam(struct authparam *authparam)
{
	struct authparam *dst = malloc_or_warn(sizeof(*dst));

	if (dst == NULL)
		return NULL;

	memcpy(dst, authparam, sizeof(*dst));

	return dst;
}

static int update_authparam(struct ia *ia, struct authparam *authparam)
{
	if (authparam == NULL)
		return 0;

	if (ia->authparam == NULL) {
		ia->authparam = copy_authparam(authparam);
		if (ia->authparam == NULL) {
			return -1;
		}
		return 0;
	}

	/* update the previous RD value and flags */
	ia->authparam->prevrd = authparam->prevrd;
	ia->authparam->flags = authparam->flags;

	return 0;
}
#endif /* ENABLE_FEATURE_DHCP6_AUTH */

int update_ia(struct dhcp6_list *iahead, struct dhcp6_if *ifp,
	  struct dhcp6_vbuf *serverid, uint32_t xid
	  IF_FEATURE_DHCP6_AUTH(,struct authparam *authparam))
{
	int first_error = 0;
	struct ia *ia;
	struct ia_conf *iac;
	struct dhcp6_listval *iav, *siav;

	TAILQ_FOREACH(iav, iahead, link) {
		int ia_error = 0, update_status;
		int is_renew_or_rebind, is_request, no_binding_found = 0;
		int no_resources_available = 0;
		int new_reply;
		unsigned long long elapsed_ms;
		uint32_t t1_delay_seconds;

		/* if we're not interested in this IA, ignore it. */
		iac = find_iaconf(&ifp->iaconf_list, iav->dh6optype, iav->val_ia.iaid);
		if (iac == NULL)
			continue;

		/* validate parameters */
		/*
		 * RFC 8415 Sections 21.4 and 21.22 require discarding only this
		 * IA_NA/IA_PD option when both nonzero timers have T1 > T2, then
		 * continuing to process the remainder of the Reply. Do not turn
		 * a malformed server IA into an interface-wide retry condition.
		 */
		if (!dhcp6c_ia_timer_values_valid(
		    iav->val_ia.t1, iav->val_ia.t2)) {
			bb_info_msg("discarding %s-%u with invalid T1(%u) > T2(%u)",
				dhcp6optstr(iac->type), iac->iaid,
				iav->val_ia.t1, iav->val_ia.t2);
			continue;
		}

		/* locate the local IA or make a new one */
		ia = get_ia(ifp, iac, iav, serverid);
		if (ia == NULL) {
			ia_error = errno > 0 ? errno : EIO;
			first_error = dhcp6c_ia_first_error(first_error, ia_error);
			continue;
		}

		new_reply = dhcp6c_ia_reply_begin(&ia->reply, xid, monotonic_ms());
		if (!new_reply && dhcp6c_ia_reply_should_skip(&ia->reply, xid)) {
			/* get_ia() copies zero T1/T2 fields from the Reply. Restore
			 * locally-derived values cached when this IA was applied. */
			ia->t1 = ia->reply.t1;
			ia->t2 = ia->reply.t2;
			goto nextia;
		}

#if ENABLE_FEATURE_DHCP6_AUTH
		/* Updating authentication state is required before accepting Reply. */
		if (update_authparam(ia, authparam)) {
			int auth_errno = errno;
			int cleanup_status, cleanup_errno;

			bb_info_msg("can't update authentication param for %s, ID: %u",
				dhcp6optstr(iac->type), iac->iaid);
			cleanup_status = remove_ia(ia);
			cleanup_errno = errno;
			ia_error = dhcp6c_ia_auth_failure_status(
				-1, auth_errno, cleanup_status, cleanup_errno);
			first_error = dhcp6c_ia_first_error(first_error, ia_error);
			if (cleanup_status != 0)
				bb_error_msg("can't complete IA cleanup after authentication failure (status=%d)",
					     dhcp6c_ia_operation_error(cleanup_status, cleanup_errno));
			continue;
		}
#endif

		/*
		 * NoBinding applies to the whole IA, not just the suboption sequence
		 * position where its Status Code appears. Inspect the complete IA
		 * before installing/updating any address or delegated prefix.
		 */
		is_renew_or_rebind =
			ia->state == IAS_RENEW || ia->state == IAS_REBIND;
		is_request = (ia->state == IAS_REQUEST);
		TAILQ_FOREACH(siav, &iav->sublist, link) {
			if (siav->lvtype != DHCP6_LISTVAL_NUM16)
				continue;
			if (!dhcp6c_ia_status_allows_lease_update(siav->val_num16))
				no_resources_available = 1;
			if ((is_renew_or_rebind || is_request) &&
			    siav->val_num16 == D6_OPT_STCODE_NOBINDING)
				no_binding_found = 1;
		}
		/*
		 * A failed multi-IA Reply can be replayed while a separate Request
		 * exchange is already recovering this IA. Do not let the replayed
		 * NoBinding retire that Request watchdog or mark the IA active.
		 */
		if (dhcp6c_ia_request_nobinding_is_duplicate(
			is_request, no_binding_found)) {
			bb_info_msg("ignoring duplicate NoBinding while Request is active for %s-%u",
			    dhcp6optstr(ia->conf->type), ia->conf->iaid);
			goto nextia;
		}
		if (dhcp6c_ia_nobinding_requires_request(
			is_renew_or_rebind, no_binding_found)) {
			bb_info_msg("receive NoBinding against "
				    "renew/rebind for %s-%u",
				    dhcp6optstr(ia->conf->type), ia->conf->iaid);
			errno = 0;
			update_status = reestablish_ia(ia);
			if (update_status != 0) {
				ia_error = dhcp6c_ia_first_error(ia_error,
				    dhcp6c_ia_operation_error(update_status, errno));
				first_error = dhcp6c_ia_first_error(first_error, ia_error);
				bb_error_msg("cannot re-establish %s-%u after NoBinding (status=%d)",
				    dhcp6optstr(ia->conf->type), ia->conf->iaid, ia_error);
			}
			goto nextia;
		}

		/* update IA configuration information */
		TAILQ_FOREACH(siav, &iav->sublist, link) {
			char p[INET6_ADDRSTRLEN];

			switch (siav->lvtype) {
			case DHCP6_LISTVAL_PREFIX6:
				/* An unavailable IA is not an authoritative lease grant. */
				if (no_resources_available)
					break;
				/* add or update the prefix */
				update_status = update_prefix6(ia, siav, &iac->iapd_pif_list,
						      ifp, &ia->ctl, new_reply);
				if (update_status != 0) {
					ia_error = dhcp6c_ia_first_error(ia_error,
					    errno > 0 ? errno : EIO);
					first_error = dhcp6c_ia_first_error(first_error, ia_error);
					sprint_nip6(p, (const uint8_t *)&siav->val_prefix6.addr);
					bb_error_msg("can't update a prefix %s/%d (status=%d)",
					    p, siav->val_prefix6.plen, ia_error);
				}
				break;
			case DHCP6_LISTVAL_STATEFULADDR6:
				if (no_resources_available)
					break;
				update_status = update_prefix6(ia, siav, NULL, ifp,
							      &ia->ctl, new_reply);
				if (update_status != 0) {
					ia_error = dhcp6c_ia_first_error(ia_error,
					    errno > 0 ? errno : EIO);
					first_error = dhcp6c_ia_first_error(first_error, ia_error);
					sprint_nip6(p, (const uint8_t *)&siav->val_statefuladdr6.addr);
					bb_error_msg("can't update an address %s (status=%d)", p, ia_error);
				}
				break;
			case DHCP6_LISTVAL_NUM16:
				bb_info_msg("status code for %s-%u: %s",
				    dhcp6optstr(iav->dh6optype), iav->val_ia.iaid,
				    dhcp6stcodestr(siav->val_num16));
				break;
			default:
				bb_error_msg("impossible subopt");
				goto nextia;
			}
		}

		/* Do not publish an IA as active or advance its renewal timers until
		 * every address/prefix operation for it has succeeded. */
		if (ia_error != 0) {
			/* The active Request event may be replaying a Reply whose
			 * local application failed. Defer the watchdog so it cannot
			 * spawn a duplicate exchange while that Reply retries. */
			if (ia->state == IAS_REQUEST && ia->timer)
				dhcp6_timer_set(dhcp6c_ia_request_retry_delay(1, 1),
						ia->timer);
			goto nextia;
		}

		/* see if this IA is still valid.  if not, remove it. */
		if (ia->ctl == NULL || !pref_isvalid(ia->ctl)) {
			log1("%s-%u invalidated",
				dhcp6optstr(ia->conf->type), ia->conf->iaid);
			update_status = remove_ia(ia);
			if (update_status != 0) {
				ia_error = dhcp6c_ia_operation_error(update_status, errno);
				first_error = dhcp6c_ia_first_error(first_error, ia_error);
				bb_error_msg("can't complete invalidated IA cleanup (status=%d)",
					     ia_error);
			}
			continue;
		}

		/* if T1 or T2 is 0, determine appropriate values locally. */
		if (ia->t1 == 0 || ia->t2 == 0) {
			uint32_t duration, preferred_duration, valid_lifetime;

			if (ia->ctl) {
				preferred_duration = pref_duration(ia->ctl);
				valid_lifetime = 0U;
				if (preferred_duration == 0U)
					valid_lifetime = valid_duration(ia->ctl);
				duration = dhcp6c_ia_local_timer_duration(
					preferred_duration, valid_lifetime,
					DHCP6_DURATION_MIN);
			} else {
				duration = 1800; /* 30min. XXX: no rationale */
			}

			if (ia->t1 == 0) {
				if (duration == DHCP6_DURATION_INFINITE)
					ia->t1 = DHCP6_DURATION_INFINITE;
				else
					ia->t1 = dhcp6c_ia_t1_from_duration(duration);
				ia->reply.t1_relative = 1;
			}
			if (ia->t2 == 0) {
				if (duration == DHCP6_DURATION_INFINITE)
					ia->t2 = DHCP6_DURATION_INFINITE;
				else
					ia->t2 = dhcp6c_ia_t2_from_duration(duration);
				ia->reply.t2_relative = 1;
			}

			/* Preserve server-supplied timers; adjust only local values. */
			if (ia->t1 > ia->t2) {
				if (ia->reply.t1_relative) {
					ia->t1 = dhcp6c_ia_t1_from_t2(ia->t2);
					ia->reply.t1_relative = ia->reply.t2_relative;
				} else if (ia->reply.t2_relative) {
					ia->t2 = dhcp6c_ia_t2_after_t1(ia->t1, ia->t2);
				}
			}

			bb_info_msg("T1(%u) and/or T2(%u) is locally determined",
						ia->t1, ia->t2);
		}

		/*
		 * Be proactive for too-small timeout values.  Note that
		 * the adjusted values may make some information expire
		 * without renewal.
		 */
		if (ia->t2 < DHCP6_DURATION_MIN) {
			uint32_t adjusted_t2;

			adjusted_t2 = dhcp6c_ia_t2_minimum_if_local(
				ia->t2, ia->reply.t2_relative, DHCP6_DURATION_MIN);
			if (adjusted_t2 != ia->t2) {
				bb_info_msg("locally selected T2 (%u) is too small", ia->t2);
				ia->t2 = adjusted_t2;
				if (ia->reply.t1_relative)
					ia->t1 = dhcp6c_ia_t1_from_t2(ia->t2);
				bb_info_msg(" adjusted to %u and %u", ia->t1, ia->t2);
			}
		}

		/*
		 * Server T1 is measured from the first receipt of this Reply.
		 * Locally-derived T1 is based on remaining preferred lifetime and
		 * starts only when publication completes.
		 */
		elapsed_ms = dhcp6c_ia_reply_elapsed_ms(&ia->reply, monotonic_ms());
		t1_delay_seconds = ia->reply.t1_relative ? ia->t1 :
			dhcp6c_ia_lifetime_remaining(ia->t1, elapsed_ms,
						      DHCP6_DURATION_INFINITE);

		/* set up a timer for this IA. */
		if (ia->t1 == DHCP6_DURATION_INFINITE) {
			if (ia->timer) {
				dhcp6_timer_remove(&ia->timer);
			}
		} else {
			if (ia->timer == NULL) {
				ia->timer = dhcp6_timer_add(ia_timo, ia);
			}
			dhcp6_timer_set((unsigned long long)t1_delay_seconds * 1000ULL,
					ia->timer);
		}

		ia->state = IAS_ACTIVE;
		dhcp6c_ia_reply_mark_applied(&ia->reply, ia->t1, ia->t2,
					     monotonic_ms());

	  nextia:
		;
	}
	return first_error;
}

static int prepare_iaevent(struct ia *ia, int dhcpstate)
{
	struct dhcp6_event *ev;
	struct dhcp6_ia iaparam;
	struct dhcp6_eventdata *evd;

	ev = dhcp6_create_event(ia->ifp, dhcpstate);

	if (dhcpstate == DHCP6S_RELEASE ||
	    dhcpstate == DHCP6S_REQUEST ||
	    dhcpstate == DHCP6S_RENEW
	   ) {
		dhcp6_vbuf_copy(&ev->serverid, &ia->serverid);
	}

	evd = xzalloc(sizeof(*evd));
	evd->event = ev;
	memset(&iaparam, 0, sizeof(iaparam));
	iaparam.iaid = ia->conf->iaid;
	/* XXX: should we set T1/T2 to 0 on release?  spec is silent on this. */
	iaparam.t1 = ia->t1;
	iaparam.t2 = ia->t2;

	if (ia->ctl && iapref_renew(ia->ctl, &iaparam, evd)) {
		bb_error_msg("can't prepare IA data");
			/* The node is not yet queued, so dhcp6_remove_event() won't own it. */
			free(evd);
			goto fail;
	}
	TAILQ_INSERT_TAIL(&ev->data_list, evd, link);

#if ENABLE_FEATURE_DHCP6_AUTH
	if (ia->authparam != NULL) {
		ev->authparam = copy_authparam(ia->authparam);
		if (ev->authparam == NULL) {
			goto fail;
		}
	}
#endif

	ev->timeouts = 0;
	dhcp6_set_timeoparam(ev);
	dhcp6_reset_timer(ev);

	client6_send(ev);
	return 0;

fail:
	if (ev)
		dhcp6_remove_event(ev);
	return -1;
}

static int reestablish_ia(struct ia *ia)
{
	int ret;
	unsigned long long request_delay;

	log1("re-establishing %s-%u",
	     dhcp6optstr(ia->conf->type), ia->conf->iaid);

	if (ia->state != IAS_RENEW && ia->state != IAS_REBIND) {
		bb_error_msg_and_die("invalid IA state (%d)", ia->state);
	}

	/*
	 * Allocate the watchdog before committing to REQUEST recovery or
	 * queueing the Request event. If allocation fails, leave the previous
	 * RENEW/REBIND state intact so the retained NoBinding Reply can retry
	 * this transition instead of being mistaken for an active Request.
	 */
	if (ia->timer == NULL)
		ia->timer = dhcp6_timer_add(ia_timo, ia);
	if (!dhcp6c_ia_request_start_allowed(ia->timer != NULL)) {
		errno = ENOMEM;
		return -1;
	}

	ia->state = IAS_REQUEST;
	ret = prepare_iaevent(ia, DHCP6S_REQUEST);
	request_delay = dhcp6c_ia_request_retry_delay(ret == 0,
						     ia->timer != NULL);
	if (request_delay != 0)
		dhcp6_timer_set(request_delay, ia->timer);
	return ret;
}

void release_all_ia(struct dhcp6_if *ifp)
{
	struct ia_conf *iac;
	struct ia *ia, *ia_next;
	unsigned long long retry_delay;

	TAILQ_FOREACH(iac, &ifp->iaconf_list, link) {
		for (ia = TAILQ_FIRST(&iac->iadata); ia; ia = ia_next) {
			ia_next = TAILQ_NEXT(ia, link);

			log1("release an %s-%u",
				dhcp6optstr(ia->conf->type), ia->conf->iaid);

			if (dhcp6c_ia_release_needs_prepare(
			    ia->release_started, ia->release_pending, ia->timer != NULL)) {
				if (prepare_iaevent(ia, DHCP6S_RELEASE) == 0) {
					ia->release_started = 1;
				} else {
					/*
					 * Keep the server identity and IA data alive until
					 * the Release exchange can actually be prepared.
					 */
					ia->release_pending = 1;
					if (ia->timer == NULL)
						ia->timer = dhcp6_timer_add(ia_timo, ia);
					retry_delay = dhcp6c_ia_release_retry_delay(
						ia->release_pending, ia->timer != NULL);
					if (retry_delay != 0) {
						dhcp6_timer_set(retry_delay, ia->timer);
						bb_error_msg("can't prepare IA Release; retrying in %llu ms",
							     retry_delay);
					} else {
						bb_error_msg("can't prepare IA Release; retry timer unavailable");
					}
				}
			}

			/*
			 * Stop using the IA only after the Release exchange is ready.
			 * The event owns its copy of the IA data before local cleanup
			 * can free the controller and prefix records.
			 */
			if (ia->release_started)
				remove_ia(ia);
		}
	}
}

int dhcp6c_ia_has_timerless_release_pending(struct dhcp6_if *ifp)
{
	struct ia_conf *iac;
	struct ia *ia;

	if (ifp == NULL)
		return 0;
	TAILQ_FOREACH(iac, &ifp->iaconf_list, link) {
		TAILQ_FOREACH(ia, &iac->iadata, link) {
			if (dhcp6c_ia_release_timerless_retry_required(
			    ia->release_started, ia->release_pending, ia->timer != NULL))
				return 1;
		}
	}

	return 0;
}

static struct dhcp6_timer *pd_expiry_timo(void *arg);

static int run_pd_expiry_callback(struct ia *ia)
{
	char **envp;
	int status;

	if (ia == NULL || ia->ifp == NULL || ia->ifp->ifname == NULL ||
	    ia->ifp->ifname[0] == '\0') {
		errno = EINVAL;
		return -1;
	}
	/* No script means no external LAN-state publisher is configured. */
	if (ia->ifp->scriptpath == NULL || ia->ifp->scriptpath[0] == '\0')
		return 0;

	envp = fill_envp_client6_event("LAN_PD_EXPIRE", ia->ifp->ifname);
	if (envp == NULL)
		return -1;
	status = dhcp6_script(ia->ifp->scriptpath, envp);
	if (status == -2)
		return 0;
	if (status != 0) {
		errno = dhcp6c_ia_pd_callback_failure_errno(status, errno);
		return -1;
	}
	return 0;
}

static void schedule_pd_expiry_callback(struct ia *ia)
{
	if (ia->pd_expiry_timer != NULL)
		return;
	ia->pd_expiry_timer = dhcp6_timer_add(pd_expiry_timo, ia);
	if (ia->pd_expiry_timer != NULL)
		dhcp6_timer_set(DHCP6C_IA_CLEANUP_RETRY_DELAY_MS,
				ia->pd_expiry_timer);
}

static void queue_pd_expiry_callback(struct ia *ia, int prefix_expiry_pending)
{
	if (!dhcp6c_ia_pd_expiry_callback_promote(prefix_expiry_pending, 1))
		return;
	if (!dhcp6c_ia_pd_expiry_callback_required(
	    ia->conf->type == D6_OPT_IA_PD, 1,
	    ia->ifp->scriptpath != NULL && ia->ifp->scriptpath[0] != '\0'))
		return;
	ia->pd_expiry_callback_pending = 1;
}

static void run_pd_expiry_callback_if_pending(struct ia *ia)
{
	if (!ia->pd_expiry_callback_pending || ia->pd_expiry_timer != NULL)
		return;
	if (run_pd_expiry_callback(ia) == 0)
		ia->pd_expiry_callback_pending = 0;
	else {
		bb_error_msg("LAN PD expiry callback failed; retrying (errno=%d)",
			     errno ? errno : EIO);
		schedule_pd_expiry_callback(ia);
	}
}

int dhcp6c_ia_has_timerless_prefix_cleanup(struct dhcp6_if *ifp)
{
	struct ia_conf *iac;
	struct ia *ia;
	struct iaprefix *sp;

	if (ifp == NULL)
		return 0;
	TAILQ_FOREACH(iac, &ifp->iaconf_list, link) {
		TAILQ_FOREACH(ia, &iac->iadata, link) {
			if (dhcp6c_ia_pd_expiry_retry_required(
			    ia->pd_expiry_callback_pending,
			    ia->pd_expiry_timer != NULL))
				return 1;
			if (ia->ctl == NULL)
				continue;
			TAILQ_FOREACH(sp, &ia->ctl->iaprefix_head, link) {
				if (dhcp6c_ia_prefix_cleanup_timerless_retry_required(
				    sp->cleanup_pending, sp->timer != NULL))
					return 1;
			}
		}
	}

	return 0;
}

void dhcp6c_ia_retry_timerless_prefix_cleanup(struct dhcp6_if *ifp)
{
	struct ia_conf *iac;
	struct ia *ia, *ia_next;
	struct iaprefix *sp, *sp_next;

	if (ifp == NULL)
		return;
	TAILQ_FOREACH(iac, &ifp->iaconf_list, link) {
		for (ia = TAILQ_FIRST(&iac->iadata); ia != NULL; ia = ia_next) {
			ia_next = TAILQ_NEXT(ia, link);
			if (ia->ctl != NULL) {
				for (sp = TAILQ_FIRST(&ia->ctl->iaprefix_head);
				     sp != NULL; sp = sp_next) {
					sp_next = TAILQ_NEXT(sp, link);
					/*
					 * Once IA teardown has started, every remaining prefix is
					 * owned by that cleanup, not only the first failed entry.
					 * Otherwise retry just prefixes whose watchdog allocation
					 * failed.
					 */
					if (dhcp6c_ia_prefix_cleanup_retry_required(
					    ia->cleanup_pending, sp->cleanup_pending,
					    sp->timer != NULL)) {
						int expiry_callback_pending =
							sp->expiry_callback_pending;

						if (remove_iaprefix(sp, ia->ctl->type) == 0)
							queue_pd_expiry_callback(
								ia, expiry_callback_pending);
					}
				}
			}

			if (dhcp6c_ia_pd_expiry_retry_required(
			    ia->pd_expiry_callback_pending,
			    ia->pd_expiry_timer != NULL))
				run_pd_expiry_callback_if_pending(ia);

			/* Match iapref_timo(): an empty or invalid IA must be freed. */
			if (ia->ctl == NULL || !pref_isvalid(ia->ctl))
				(void)remove_ia(ia);
		}
	}
}

static int remove_ia(struct ia *ia)
{
	struct ia_conf *iac = ia->conf;
	struct dhcp6_if *ifp = ia->ifp;

	log1("remove an %s-%u", dhcp6optstr(ia->conf->type), ia->conf->iaid);

	ia->cleanup_pending = 1;
	if (ia->timer)
		dhcp6_timer_remove(&ia->timer);

	/* Keep the IA and controller alive while kernel address deletion retries. */
	if (ia->ctl && pref_cleanup(ia->ctl) != 0)
		return -1;

	/* Do not discard the IA before the LAN has reconciled the expired PD. */
	if (ia->pd_expiry_callback_pending) {
		if (ia->pd_expiry_timer != NULL)
			return -1;
		if (run_pd_expiry_callback(ia) != 0) {
			schedule_pd_expiry_callback(ia);
			return -1;
		}
		ia->pd_expiry_callback_pending = 0;
	}
	if (ia->pd_expiry_timer != NULL)
		dhcp6_timer_remove(&ia->pd_expiry_timer);

	TAILQ_REMOVE(&iac->iadata, ia, link);
	dhcp6_vbuf_free(&ia->serverid);
	free(ia->authparam);
	free(ia);

	client6_start(ifp);
	return 0;
}

static struct dhcp6_timer *pd_expiry_timo(void *arg)
{
	struct ia *ia = (struct ia *)arg;

	if (ia->pd_expiry_timer != NULL)
		dhcp6_timer_remove(&ia->pd_expiry_timer);
	run_pd_expiry_callback_if_pending(ia);
	if (ia->pd_expiry_callback_pending)
		return ia->pd_expiry_timer;

	if (ia->cleanup_pending || ia->ctl == NULL || !pref_isvalid(ia->ctl))
		(void)remove_ia(ia);
	return NULL;
}

static struct dhcp6_timer *ia_timo(void *arg)
{
	struct ia *ia = (struct ia *)arg;
	unsigned long long elapsed_ms;
	uint32_t t2_delay_seconds;
	int dhcpstate;
	int event_prepared;
	unsigned long long request_delay;
	unsigned long long release_delay;
	enum dhcp6c_ia_event_timer_action action;

	log1("timeout for %s-%u, state=%s",
	    dhcp6optstr(ia->conf->type), ia->conf->iaid, iastatestr(ia->state));

	/* Retry failed Release event construction before discarding its IA data. */
	if (ia->release_pending) {
		if (prepare_iaevent(ia, DHCP6S_RELEASE) != 0) {
			release_delay = dhcp6c_ia_release_retry_delay(
				ia->release_pending, ia->timer != NULL);
			if (release_delay != 0) {
				dhcp6_timer_set(release_delay, ia->timer);
				bb_error_msg("can't prepare IA Release; retrying in %llu ms",
					     release_delay);
			} else {
				bb_error_msg("can't prepare IA Release; retry timer unavailable");
			}
			return ia->timer;
		}
		ia->release_pending = 0;
		ia->release_started = 1;
		remove_ia(ia);
		return NULL;
	}

	/*
	 * A NoBinding recovery Request has a finite MRC and MRT. This watchdog
	 * starts a fresh Request only after that bounded exchange can expire.
	 */
	if (ia->state == IAS_REQUEST) {
		event_prepared = (prepare_iaevent(ia, DHCP6S_REQUEST) == 0);
		request_delay = dhcp6c_ia_request_retry_delay(
			event_prepared, ia->timer != NULL);
		if (request_delay != 0)
			dhcp6_timer_set(request_delay, ia->timer);
		if (!event_prepared)
			bb_error_msg("can't prepare IA Request; retrying in %llu ms",
				     request_delay);
		return ia->timer;
	}

	switch (ia->state) {
	case IAS_ACTIVE:
		ia->state = IAS_RENEW;
		dhcpstate = DHCP6S_RENEW;
		if (ia->reply.t2_relative) {
			elapsed_ms = dhcp6c_ia_reply_elapsed_since_apply_ms(
				&ia->reply, monotonic_ms());
			t2_delay_seconds = dhcp6c_ia_lifetime_remaining(
				ia->t2, elapsed_ms, DHCP6_DURATION_INFINITE);
		} else {
			elapsed_ms = dhcp6c_ia_reply_elapsed_ms(
				&ia->reply, monotonic_ms());
			t2_delay_seconds = dhcp6c_ia_lifetime_remaining(
				ia->t2, elapsed_ms, DHCP6_DURATION_INFINITE);
		}
		dhcp6_timer_set((unsigned long long)t2_delay_seconds * 1000ULL,
				ia->timer);
		break;
	case IAS_RENEW:
		ia->state = IAS_REBIND;
		dhcpstate = DHCP6S_REBIND;
		break;
	case IAS_REBIND:
		/* A failed Rebind setup is retried without losing this IA timer. */
		dhcpstate = DHCP6S_REBIND;
		break;
	default:
		bb_error_msg("invalid IA state (%d)", ia->state);
		if (ia->timer)
			dhcp6_timer_remove(&ia->timer);
		return NULL;
	}

	event_prepared = (prepare_iaevent(ia, dhcpstate) == 0);
	action = dhcp6c_ia_event_timer_action(
		dhcpstate == DHCP6S_REBIND, event_prepared, ia->timer != NULL);

	switch (action) {
	case DHCP6C_IA_EVENT_TIMER_KEEP_T2:
		if (!event_prepared)
			bb_error_msg("can't prepare IA Renew; retaining T2 timer");
		return ia->timer;
	case DHCP6C_IA_EVENT_TIMER_RETRY_REBIND:
		bb_error_msg("can't prepare IA Rebind; retrying in %llu ms",
			     DHCP6C_IA_EVENT_RETRY_DELAY_MS);
		dhcp6_timer_set(DHCP6C_IA_EVENT_RETRY_DELAY_MS, ia->timer);
		return ia->timer;
	case DHCP6C_IA_EVENT_TIMER_REMOVE_REBIND:
		dhcp6_timer_remove(&ia->timer);
		return NULL;
	case DHCP6C_IA_EVENT_TIMER_NONE:
	default:
		return NULL;
	}
}

static struct ia *get_ia(struct dhcp6_if *ifp,
	struct ia_conf *iac, struct dhcp6_listval *iaparam,
	struct dhcp6_vbuf *serverid)
{
	struct ia *ia;
	IF_UDHCP_VERBOSE(bool create = false;)

	TAILQ_FOREACH(ia, &iac->iadata, link) {
		if (ia->conf->type == iaparam->dh6optype &&
		    ia->conf->iaid == iaparam->val_ia.iaid)
			break;
	}

	if (ia == NULL) {
		ia = xzalloc(sizeof(*ia));
		ia->state = IAS_ACTIVE;

		TAILQ_INSERT_TAIL(&iac->iadata, ia, link);
		ia->conf = iac;

		IF_UDHCP_VERBOSE(create = true;)
	} else {
		/*
		 * This IA is retained only to drain failed kernel cleanup. A late
		 * Reply must not repopulate it while teardown owns its prefix list.
		 */
		if (!dhcp6c_ia_reply_reuse_allowed(ia->cleanup_pending)) {
			errno = EBUSY;
			return NULL;
		}
		dhcp6_vbuf_free(&ia->serverid);
	}

	ia->t1 = iaparam->val_ia.t1;
	ia->t2 = iaparam->val_ia.t2;
	ia->ifp = ifp;
	dhcp6_vbuf_copy(&ia->serverid, serverid);

	log1("%s an %s-%u", create ? "make" : "update",
	    dhcp6optstr(iaparam->dh6optype), ia->conf->iaid);

	return ia;
}


void destruct_iadata(struct dhcp6_eventdata *evd)
{
	struct dhcp6_list *ial;

	if (evd->type != D6_OPT_IA_PD && evd->type != D6_OPT_IA_NA) {
		bb_error_msg_and_die("impossible IA type %d", evd->type);
	}

	ial = (struct dhcp6_list *)evd->data;
	dhcp6_clear_list(ial);
	free(ial);

	free(evd);
}

#if defined CONFIG_UDHCP_DEBUG && CONFIG_UDHCP_DEBUG >= 1
static const char *iastatestr(iastate_t state)
{
	switch (state) {
	case IAS_ACTIVE:
		return "ACTIVE";
	case IAS_RENEW:
		return "RENEW";
	case IAS_REBIND:
		return "REBIND";
	case IAS_REQUEST:
		return "REQUEST";
	default:
		return "???";	/* should be a bug */
	}
}
#endif


static int update_prefix6(struct ia *ia, struct dhcp6_listval *lv,
		struct pifc_list *pifc, const struct dhcp6_if *dhcpifp,
		struct iactl **ctlp, int refresh_lease)
{
	struct iactl *iac = (struct iactl *)(*ctlp);
	struct iaprefix *sp;
	struct dhcp6_listval *status;
	struct dhcp6_prefix pinfo;
	struct prefix_ifconf *pif;
	struct dhcp6_prefix install_info;
	int spcreate = 0;
	unsigned long long now_ms, elapsed_ms;
	uint32_t remaining_pltime, remaining_vltime;
	char p[INET6_ADDRSTRLEN];

	/*
	 * IAADDR and IAPREFIX Status Codes describe this individual resource,
	 * not the enclosing IA. Preserve any previously applied lease and skip
	 * this resource unless every explicit nested status is Success.
	 */
	TAILQ_FOREACH(status, &lv->sublist, link) {
		/* Ignore non-Status-Code suboptions, even if their payload is NUM16. */
		if (!dhcp6c_ia_resource_status_entry_is_applicable(
		    status->dh6optype == D6_OPT_STATUS_CODE,
		    status->lvtype == DHCP6_LISTVAL_NUM16))
			continue;
		if (!dhcp6c_ia_resource_status_allows_lease_update(
		    status->val_num16)) {
			bb_info_msg("skipping DHCPv6 IA resource with status code %s",
			    dhcp6stcodestr(status->val_num16));
			errno = 0;
			return 0;
		}
	}

	switch (lv->lvtype) {
		case DHCP6_LISTVAL_PREFIX6:
			memcpy(&pinfo, &lv->uv.uv_prefix6, sizeof(pinfo));
			break;
		case DHCP6_LISTVAL_STATEFULADDR6:
			memcpy(&pinfo, &lv->uv.uv_statefuladdr6, sizeof(struct dhcp6_statefuladdr));
			pinfo.plen = 128;
			break;
		default:
			break;
	}

	/*
	 * A client discards any addresses for which the preferred
         * lifetime is greater than the valid lifetime.
	 * [RFC3315 22.6]
	 */
	sprint_nip6(p, (const uint8_t *)&pinfo.addr);
	if (!dhcp6c_ia_lifetimes_valid(pinfo.pltime, pinfo.vltime,
					      DHCP6_DURATION_INFINITE)) {
		bb_info_msg("discarding %s/%d with preferred lifetime greater than valid lifetime",
				p, pinfo.plen);
		/* RFC requires discarding this option, not retrying the Reply. */
		errno = 0;
		return 0;
	}

	if (iac == NULL) {
		iac = xzalloc(sizeof(*iac));

		iac->iactl_ia = ia;
		iac->type = (lv->lvtype == DHCP6_LISTVAL_PREFIX6) ?
					D6_OPT_IA_PD : D6_OPT_IA_NA;

		iac->pifc_head = pifc;
		TAILQ_INIT(&iac->iaprefix_head);
		*ctlp = (struct iactl *)iac;
	}

	/* search for the given prefix, and make a new one if it fails */
	sp = find_iaprefix(&iac->iaprefix_head, &pinfo,
					(lv->lvtype==DHCP6_LISTVAL_PREFIX6));
	if (sp == NULL) {
		sp = xzalloc(sizeof(*sp));
		sp->pa.addr = pinfo.addr;
		sp->pa.plen = pinfo.plen;
		sp->ctl = iac;

		if (lv->lvtype == DHCP6_LISTVAL_PREFIX6)
			TAILQ_INIT(&sp->u.ifprefix_list);

		TAILQ_INSERT_TAIL(&iac->iaprefix_head, sp, link);

		spcreate = 1;
	}

	/*
	 * Replaying one Reply is not a new lease grant. Preserve the original
	 * monotonic origin and lease values for known prefixes; a prefix first
	 * seen during a retry inherits the original IA Reply timestamp.
	 */
	if (refresh_lease || spcreate) {
		sp->updatetime_ms = ia->reply.received_ms;
		sp->pa.pltime = pinfo.pltime;
		sp->pa.vltime = pinfo.vltime;
	}
	if (lv->lvtype == DHCP6_LISTVAL_STATEFULADDR6)
		sp->u.dhcpif = dhcpifp;

	log2("%s a address %s/%d pltime=%u, vltime=%u",
	    spcreate ? "create" : "update",
	    p, pinfo.plen, pinfo.pltime, pinfo.vltime);

	/*
	 * Keep the lease expiry independent of downstream publication. If one
	 * interface update fails, update_ia() retries the Reply but any address
	 * already installed by this partial attempt must still expire on time.
	 */

	now_ms = monotonic_ms();
	elapsed_ms = now_ms > sp->updatetime_ms ?
		now_ms - sp->updatetime_ms : 0ULL;
	remaining_pltime = dhcp6c_ia_lifetime_remaining(
		sp->pa.pltime, elapsed_ms, DHCP6_DURATION_INFINITE);
	remaining_vltime = dhcp6c_ia_lifetime_remaining(
		sp->pa.vltime, elapsed_ms, DHCP6_DURATION_INFINITE);
	if (remaining_vltime == 0) {
		int expiry_callback_pending;

		if (dhcp6c_ia_pd_expiry_callback_latch_required(
		    ia->conf->type == D6_OPT_IA_PD, ia->cleanup_pending,
		    ia->ifp->scriptpath != NULL && ia->ifp->scriptpath[0] != '\0'))
			sp->expiry_callback_pending = 1;
		expiry_callback_pending = sp->expiry_callback_pending;
		if (remove_iaprefix(sp, (lv->lvtype == DHCP6_LISTVAL_PREFIX6) ?
				    D6_OPT_IA_PD : D6_OPT_IA_NA) != 0)
			return -1;
		queue_pd_expiry_callback(ia, expiry_callback_pending);
		run_pd_expiry_callback_if_pending(ia);
		return 0;
	}
	if (dhcp6c_ia_prefix_expiry_timer_required(remaining_vltime,
						 DHCP6_DURATION_INFINITE)) {
		if (sp->timer == NULL)
			sp->timer = dhcp6_timer_add(iapref_timo, sp);
		dhcp6_timer_set((unsigned long long)remaining_vltime * 1000ULL,
				sp->timer);
	} else if (sp->timer) {
		dhcp6_timer_remove(&sp->timer);
	}

	/* Reconcile all configured downstream interfaces on every Reply.
	 * A prior add may have failed after another interface succeeded; retry
	 * only targets without a successful interface-prefix entry. */
	if (sp->pa.vltime != 0) {
		if (lv->lvtype == DHCP6_LISTVAL_PREFIX6) {
			TAILQ_FOREACH(pif, iac->pifc_head, link) {
				int is_dhcp_interface =
				    strcmp(pif->ifname, dhcpifp->ifname) == 0;
			/*
			 * The requesting router MUST NOT assign any delegated
			 * prefixes or subnets from the delegated prefix(es) to
			 * the link through which it received the DHCP message
			 * from the delegating router.
			 * [RFC3633 Section 12.1]
			 */
				if (is_dhcp_interface)
					bb_info_msg("skip %s as a prefix interface",
					    dhcpifp->ifname);
				if (!dhcp6c_ia_pd_target_needs_apply(
				    is_dhcp_interface, ifprefix_is_installed(sp, pif)))
					continue;
				install_info = sp->pa;
				install_info.pltime = remaining_pltime;
				install_info.vltime = remaining_vltime;
				if (add_ifprefix(sp, &install_info, pif) != 0)
					return -1;
			}
		}
		else if (lv->lvtype == DHCP6_LISTVAL_STATEFULADDR6) {
			/*
			 * Reconcile an address that this IA already owns, but do not
			 * adopt a pre-existing address after an unowned EEXIST.
			 */
			if (ifaddrconf(IFADDRCONF_ADD, sp->u.dhcpif->ifname, &sp->pa.addr,
				 128, remaining_pltime, remaining_vltime,
				 sp->addr_owned) < 0)
				return -1;
			sp->addr_owned = 1;
		}
	}

	/*
	 * A live lease that has been fully reconciled supersedes an expiry event
	 * deferred by an earlier failed kernel delete.
	 */
	if (dhcp6c_ia_pd_expiry_callback_cancel_required(
	    ia->conf->type == D6_OPT_IA_PD, remaining_vltime != 0, 1))
		sp->expiry_callback_pending = 0;

	/* Reconcile succeeded: discard a stale delete retry from an older lease. */
	dhcp6c_ia_prefix_cleanup_apply_complete(&sp->cleanup_pending, 0);
	return 0;
}

static int ifprefix_is_installed(struct iaprefix *sp, struct prefix_ifconf *pif)
{
	struct dhcp6_ifprefix *ip;

	TAILQ_FOREACH(ip, &sp->u.ifprefix_list, plink) {
		if (ip->ifconf == pif)
			return 1;
	}
	return 0;
}

static struct iaprefix *find_iaprefix(struct iaprefix_list *head, struct dhcp6_prefix *addr,
		int match_plen)
{
	struct iaprefix *sp;

	TAILQ_FOREACH(sp, head, link) {
		if (!IN6_ARE_ADDR_EQUAL(&sp->pa.addr, &addr->addr))
			continue;
		if (match_plen == 0 || sp->pa.plen == addr->plen)
			return sp;
	}

	return NULL;
}

static int remove_iaprefix(struct iaprefix *sp, int type)
{
	int ret = 0;
#if defined CONFIG_UDHCP_DEBUG && CONFIG_UDHCP_DEBUG >= 1
	char a[INET6_ADDRSTRLEN];

	sprint_nip6(a, (const uint8_t *)&sp->pa.addr);
	log2("remove an address %s/%d", a, sp->pa.plen);
#endif

	if (sp->timer)
		dhcp6_timer_remove(&sp->timer);

	if (type == D6_OPT_IA_PD) {
		struct dhcp6_ifprefix *ip, *next;

		/* Keep failed deletions tracked and retry them independently. */
		for (ip = TAILQ_FIRST(&sp->u.ifprefix_list); ip != NULL; ip = next) {
			next = TAILQ_NEXT(ip, plink);
			if (ifaddrconf(IFADDRCONF_REMOVE, ip->ifconf->ifname,
				       &ip->ifaddr, ip->plen,
				       DHCP6_DURATION_INFINITE, DHCP6_DURATION_INFINITE, 1) != 0) {
				ret = dhcp6c_ia_first_error(
					ret, errno > 0 ? errno : EIO);
				continue;
			}
			TAILQ_REMOVE(&sp->u.ifprefix_list, ip, plink);
			free(ip);
		}
		if (ret != 0)
			goto retry;
	} else if (dhcp6c_ia_na_address_needs_remove(sp->addr_owned) &&
		   ifaddrconf(IFADDRCONF_REMOVE, sp->u.dhcpif->ifname, &sp->pa.addr,
			      128, sp->pa.pltime, sp->pa.vltime, 1) != 0) {
		ret = errno > 0 ? errno : EIO;
		goto retry;
	}

	TAILQ_REMOVE(&sp->ctl->iaprefix_head, sp, link);
	free(sp);
	return 0;

  retry:
	/* Preserve failed-removal state if allocating its retry timer also fails. */
	sp->cleanup_pending = 1;
	if (sp->timer == NULL)
		sp->timer = dhcp6_timer_add(iapref_timo, sp);
	if (sp->timer != NULL)
		dhcp6_timer_set(DHCP6C_IA_CLEANUP_RETRY_DELAY_MS, sp->timer);
	errno = ret;
	return -1;
}

static ALWAYS_INLINE int pref_isvalid(struct iactl *iac)
{
	if (TAILQ_EMPTY(&iac->iaprefix_head))
		return 0;	/* this IA is invalid */
	return 1;
}

static uint32_t pref_duration(struct iactl *iac)
{
	struct iaprefix *sp;
	uint32_t base = DHCP6_DURATION_INFINITE, pltime;
	unsigned long long now_ms, elapsed_ms;

	/* Determine the smallest period until pltime expires. */
	now_ms = monotonic_ms();
	TAILQ_FOREACH(sp, &iac->iaprefix_head, link) {
		elapsed_ms = now_ms > sp->updatetime_ms ?
			now_ms - sp->updatetime_ms : 0ULL;
		pltime = dhcp6c_ia_preferred_lifetime_remaining(
			sp->pa.pltime, elapsed_ms, DHCP6_DURATION_INFINITE);

		if (base == DHCP6_DURATION_INFINITE || pltime < base)
			base = pltime;
	}

	return base;
}

static uint32_t valid_duration(struct iactl *iac)
{
	struct iaprefix *sp;
	uint32_t base = DHCP6_DURATION_INFINITE, vltime;
	unsigned long long now_ms, elapsed_ms;

	/* Determine the smallest period until any lease becomes invalid. */
	now_ms = monotonic_ms();
	TAILQ_FOREACH(sp, &iac->iaprefix_head, link) {
		elapsed_ms = now_ms > sp->updatetime_ms ?
			now_ms - sp->updatetime_ms : 0ULL;
		vltime = dhcp6c_ia_valid_lifetime_remaining(
			sp->pa.vltime, elapsed_ms, DHCP6_DURATION_INFINITE);

		if (base == DHCP6_DURATION_INFINITE || vltime < base)
			base = vltime;
	}

	return base;
}

static int pref_cleanup(struct iactl *iac)
{
	struct iaprefix *sp;
	int expiry_callback_pending;

	while ((sp = TAILQ_FIRST(&iac->iaprefix_head)) != NULL) {
		/* remove_iaprefix() unlinks only after all kernel deletes succeed. */
		expiry_callback_pending = sp->expiry_callback_pending;
		if (remove_iaprefix(sp, iac->type) != 0)
			return -1;
		queue_pd_expiry_callback(iac->iactl_ia, expiry_callback_pending);
	}

	free(iac);
	return 0;
}

static int iapref_renew(struct iactl *iac, struct dhcp6_ia *iaparam,
		struct dhcp6_eventdata *evd)
{
	struct iaprefix *sp;
	struct dhcp6_list *ial = NULL, pl;

	TAILQ_INIT(&pl);
	TAILQ_FOREACH(sp, &iac->iaprefix_head, link) {
		if (dhcp6_add_listval(&pl, iac->type,
		    (iac->type == D6_OPT_IA_PD) ? DHCP6_LISTVAL_PREFIX6 : DHCP6_LISTVAL_STATEFULADDR6,
		    &sp->pa, NULL) == NULL)
			goto fail;
	}

	ial = xmalloc(sizeof(*ial));
	TAILQ_INIT(ial);
	if (dhcp6_add_listval(ial, iac->type, DHCP6_LISTVAL_IA, iaparam, &pl) == NULL)
		goto fail;
	dhcp6_clear_list(&pl);

	evd->type = iac->type;
	evd->data = ial;

	return 0;

  fail:
	dhcp6_clear_list(&pl);
	free(ial);
	return -1;
}

static struct dhcp6_timer *iapref_timo(void *arg)
{
	struct iaprefix *sp = (struct iaprefix *)arg;
	struct ia *ia = sp->ctl->iactl_ia;
	int expiry_callback_pending;
#if defined CONFIG_UDHCP_DEBUG && CONFIG_UDHCP_DEBUG >= 1
	char a[INET6_ADDRSTRLEN];

	sprint_nip6(a, (const uint8_t *)&sp->pa.addr);
	log1("address timeout for %s/%d", a, sp->pa.plen);
#endif

	if (sp->timer)
		dhcp6_timer_remove(&sp->timer);

	if (dhcp6c_ia_pd_expiry_callback_latch_required(
	    ia->conf->type == D6_OPT_IA_PD, ia->cleanup_pending,
	    ia->ifp->scriptpath != NULL && ia->ifp->scriptpath[0] != '\0'))
		sp->expiry_callback_pending = 1;
	expiry_callback_pending = sp->expiry_callback_pending;
	if (remove_iaprefix(sp, sp->ctl->type) != 0)
		return NULL;

	queue_pd_expiry_callback(ia, expiry_callback_pending);
	run_pd_expiry_callback_if_pending(ia);

	/* Continue release/auth cleanup even when other prefixes remain. */
	if (ia->cleanup_pending || ia->ctl == NULL || !pref_isvalid(ia->ctl)) {
		log1("%s-%u is invalidated",
		    dhcp6optstr(ia->conf->type), ia->conf->iaid);
		remove_ia(ia);
	}

	return NULL;
}

static int add_ifprefix(struct iaprefix *iaprefix,
		struct dhcp6_prefix *prefix, struct prefix_ifconf *pconf)
{
	struct dhcp6_ifprefix *ifpfx = NULL;
	int i;

	ifpfx = xzalloc(sizeof(*ifpfx));

	ifpfx->ifconf = pconf;

	if (prefix->plen < 0 || prefix->plen > 128 ||
	    pconf->sla_len < 0 || pconf->sla_len > 32 ||
	    pconf->ifid_len < 0 || pconf->ifid_len > 128) {
		bb_error_msg("invalid delegated-prefix SLA or interface ID length");
		errno = EINVAL;
		goto bad;
	}
	ifpfx->paddr = prefix->addr;

	if (dhcp6c_pd_prefix_clear_host_bits(ifpfx->paddr.s6_addr,
					     prefix->plen) != 0) {
		bb_error_msg("cannot canonicalize delegated prefix");
		goto bad;
	}
	ifpfx->plen = prefix->plen + pconf->sla_len;
	/*
	 * XXX: our current implementation assumes ifid len is a multiple of 8
	 */
	if ((pconf->ifid_len % 8) != 0) {
		bb_error_msg("length of interface ID must be multiple of 8");
		errno = EINVAL;
		goto bad;
	}
	if (ifpfx->plen + pconf->ifid_len < 0 ||
	    ifpfx->plen + pconf->ifid_len > 128) {
		bb_info_msg("invalid prefix length: %d + %d + %d",
			prefix->plen, pconf->sla_len, pconf->ifid_len);
		errno = EINVAL;
		goto bad;
	}

	/* Insert the SLA ID into the bits immediately after the delegated prefix. */
	if (dhcp6c_pd_sla_insert(ifpfx->paddr.s6_addr, prefix->plen,
				 pconf->sla_len, pconf->sla_id) != 0) {
		bb_error_msg("invalid SLA ID %u for SLA length %d",
			     pconf->sla_id, pconf->sla_len);
		goto bad;
	}

	/* configure the corresponding address */
	ifpfx->ifaddr = ifpfx->paddr;
	for (i = 15; i >= pconf->ifid_len / 8; i--) {
		ifpfx->ifaddr.s6_addr[i] = pconf->ifid[i];
	}
	if (ifaddrconf(IFADDRCONF_ADD, ifpfx->ifconf->ifname, &ifpfx->ifaddr,
		 ifpfx->plen, DHCP6_DURATION_INFINITE, DHCP6_DURATION_INFINITE, 0)) {
		if (errno == 0)
			errno = EIO;
		goto bad;
	}

	/* TODO: send a control message for other processes */

	TAILQ_INSERT_TAIL(&iaprefix->u.ifprefix_list, ifpfx, plink);

	return 0;

  bad:
	free(ifpfx);
	return -1;
}
