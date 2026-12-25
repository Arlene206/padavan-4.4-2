#ifndef XL2TPD_LNS_RELOAD_POLICY_H
#define XL2TPD_LNS_RELOAD_POLICY_H

#include <errno.h>
#include <stdlib.h>
#include <string.h>

#include "file.h"

struct xl2tpd_lns_retired_config {
	struct xl2tpd_lns_retired_config *next;
	struct lns *config;
};

static inline int
xl2tpd_lns_reload_ranges_equal(const struct iprange *left,
			       const struct iprange *right)
{
	while (left && right) {
		if (left->start != right->start ||
		    left->end != right->end ||
		    left->sense != right->sense)
			return 0;
		left = left->next;
		right = right->next;
	}
	return left == NULL && right == NULL;
}

/* Runtime links and use-state do not change the parsed LNS configuration. */
static inline int
xl2tpd_lns_config_equal(const struct lns *left, const struct lns *right)
{
	if (left == right)
		return 1;
	if (!left || !right)
		return 0;

	return left->exclusive == right->exclusive &&
		left->localaddr == right->localaddr &&
		left->tun_rws == right->tun_rws &&
		left->call_rws == right->call_rws &&
		left->rxspeed == right->rxspeed &&
		left->txspeed == right->txspeed &&
		left->hbit == right->hbit &&
		left->lbit == right->lbit &&
		left->challenge == right->challenge &&
		left->authpeer == right->authpeer &&
		left->authself == right->authself &&
		memcmp(left->authname, right->authname, sizeof(left->authname)) == 0 &&
		memcmp(left->peername, right->peername, sizeof(left->peername)) == 0 &&
		memcmp(left->hostname, right->hostname, sizeof(left->hostname)) == 0 &&
		memcmp(left->entname, right->entname, sizeof(left->entname)) == 0 &&
		xl2tpd_lns_reload_ranges_equal(left->lacs, right->lacs) &&
		xl2tpd_lns_reload_ranges_equal(left->range, right->range) &&
		xl2tpd_lns_reload_ranges_equal(left->localrange, right->localrange) &&
		left->assign_ip == right->assign_ip &&
		left->passwdauth == right->passwdauth &&
		left->pap_require == right->pap_require &&
		left->chap_require == right->chap_require &&
		left->pap_refuse == right->pap_refuse &&
		left->chap_refuse == right->chap_refuse &&
		left->idle == right->idle &&
		left->pridns == right->pridns &&
		left->secdns == right->secdns &&
		left->priwins == right->priwins &&
		left->secwins == right->secwins &&
		left->proxyarp == right->proxyarp &&
		left->proxyauth == right->proxyauth &&
		left->debug == right->debug &&
		left->pass_peer == right->pass_peer &&
		memcmp(left->pppoptfile, right->pppoptfile,
		       sizeof(left->pppoptfile)) == 0;
}

/* Existing tunnels hold raw pointers; retain replaced objects until exit. */
static inline int
xl2tpd_lns_reload_publish(struct lns **active,
			  struct xl2tpd_lns_retired_config **retired,
			  struct lns *candidate)
{
	struct xl2tpd_lns_retired_config *entry;

	if (!active || !retired) {
		errno = EINVAL;
		return EINVAL;
	}
	if (*active == candidate) {
		errno = 0;
		return 0;
	}
	if (*active) {
		entry = malloc(sizeof(*entry));
		if (!entry) {
			errno = ENOMEM;
			return ENOMEM;
		}
		entry->config = *active;
		entry->next = *retired;
		*retired = entry;
	}
	*active = candidate;
	errno = 0;
	return 0;
}

#endif
