#ifndef PADAVAN_PPP_WAN_OPTION_POLICY_H
#define PADAVAN_PPP_WAN_OPTION_POLICY_H

#include <errno.h>
#include <string.h>

struct ppp_wan_option_values {
	int auth_type;
	int mtu;
	int mru;
	int pppoe_idletime;
	int pppoe_demand;
	int pppoe_txonly_x;
	int dnsenable_x;
	int mppe_mode;
	int lcp_echo;
	int adaptive_lcp;
};

typedef int (*ppp_wan_option_read_int_fn)(void *context,
					  const char *param_name,
					  int *value);

/*
 * WAN startup configures the physical interface from an earlier coherent
 * snapshot. PPP options are read later; reject identity changes instead of
 * mixing a new PPP generation with the previously configured physical link.
 */
static inline int
ppp_wan_option_startup_identity_status(
	int is_pppoe, int is_pptp, int is_l2tp,
	const char *actual_protocol, const char *actual_ifname,
	const char *expected_ifname)
{
	const char *expected_protocol;

	if ((is_pppoe != 0 && is_pppoe != 1) ||
	    (is_pptp != 0 && is_pptp != 1) ||
	    (is_l2tp != 0 && is_l2tp != 1) ||
	    is_pppoe + is_pptp + is_l2tp != 1 ||
	    !actual_protocol || !actual_ifname ||
	    !expected_ifname || !expected_ifname[0])
		return EINVAL;
	expected_protocol = is_pppoe ? "pppoe" :
			     (is_pptp ? "pptp" : "l2tp");
	if (strcmp(actual_protocol, expected_protocol) != 0 ||
	    strcmp(actual_ifname, expected_ifname) != 0)
		return EAGAIN;
	return 0;
}

/*
 * Read every integer that affects one PPP option file before stopping a
 * daemon or opening the shared file. Missing NVRAM keys retain the legacy
 * zero default; a backend/parse error aborts the whole snapshot.
 */
static inline int
ppp_wan_option_values_read(int is_pppoe, int is_pptp, int is_l2tp,
			   ppp_wan_option_read_int_fn read_int,
			   void *context,
			   struct ppp_wan_option_values *values)
{
	int status;

	if (!values || !read_int ||
	    (is_pppoe != 0 && is_pppoe != 1) ||
	    (is_pptp != 0 && is_pptp != 1) ||
	    (is_l2tp != 0 && is_l2tp != 1) ||
	    is_pppoe + is_pptp + is_l2tp != 1)
		return EINVAL;

	memset(values, 0, sizeof(*values));
#define PPP_WAN_READ_OPTION(name, member) \
	do { \
		status = read_int(context, name, &values->member); \
		if (status != 0) \
			goto failed; \
	} while (0)

	PPP_WAN_READ_OPTION("ppp_auth", auth_type);
	if (is_pppoe) {
		PPP_WAN_READ_OPTION("pppoe_mtu", mtu);
		PPP_WAN_READ_OPTION("pppoe_mru", mru);
		PPP_WAN_READ_OPTION("pppoe_idletime", pppoe_idletime);
		PPP_WAN_READ_OPTION("pppoe_demand", pppoe_demand);
		PPP_WAN_READ_OPTION("pppoe_txonly_x", pppoe_txonly_x);
	} else if (is_pptp) {
		PPP_WAN_READ_OPTION("pptp_mtu", mtu);
		PPP_WAN_READ_OPTION("pptp_mru", mru);
	} else {
		PPP_WAN_READ_OPTION("l2tp_mtu", mtu);
		PPP_WAN_READ_OPTION("l2tp_mru", mru);
	}

	PPP_WAN_READ_OPTION("dnsenable_x", dnsenable_x);
	if (!is_pppoe)
		PPP_WAN_READ_OPTION("ppp_mppe", mppe_mode);
	PPP_WAN_READ_OPTION("ppp_lcp", lcp_echo);
	PPP_WAN_READ_OPTION("ppp_alcp", adaptive_lcp);

#undef PPP_WAN_READ_OPTION
	return 0;

failed:
	memset(values, 0, sizeof(*values));
	return status > 0 ? status : EIO;
}


struct ppp_wan_option_text_values {
	char username[256];
	char password[256];
	char interface_name[16];
	char peer[256];
	char access_concentrator[256];
	char service[256];
	char user_options[256];
};

typedef int (*ppp_wan_option_read_text_fn)(void *context,
					   const char *param_name,
					   char *value,
					   size_t value_size);

/* Read all PPP option strings before any session or shared-file mutation. */
static inline int
ppp_wan_option_text_values_read(int is_pppoe, int is_pptp,
				ppp_wan_option_read_text_fn read_text,
				void *context,
				struct ppp_wan_option_text_values *values)
{
	int status;

	if ((is_pppoe != 0 && is_pppoe != 1) ||
	    (is_pptp != 0 && is_pptp != 1) ||
	    (is_pppoe && is_pptp) || !read_text || !values)
		return EINVAL;
	memset(values, 0, sizeof(*values));
#define PPP_WAN_READ_TEXT(name, member) \
	do { \
		status = read_text(context, name, values->member, \
				   sizeof(values->member)); \
		if (status != 0) \
			goto text_failed; \
	} while (0)

	PPP_WAN_READ_TEXT("pppoe_username", username);
	PPP_WAN_READ_TEXT("pppoe_passwd", password);
	if (is_pptp) {
		PPP_WAN_READ_TEXT("ppp_peer", peer);
		if (!values->peer[0])
			PPP_WAN_READ_TEXT("man_gateway", peer);
	}
	if (is_pppoe) {
		PPP_WAN_READ_TEXT("ifname", interface_name);
		PPP_WAN_READ_TEXT("pppoe_ac", access_concentrator);
		PPP_WAN_READ_TEXT("pppoe_service", service);
	}
	PPP_WAN_READ_TEXT("ppp_pppd", user_options);

#undef PPP_WAN_READ_TEXT
	return 0;

text_failed:
	memset(values, 0, sizeof(*values));
	return status > 0 ? status : EIO;
}


typedef int (*ppp_wan_option_transaction_fn)(void *context);

/*
 * Integer selectors and credential/peer strings form one PPP launch
 * configuration. A single transaction prevents a concurrent GUI update
 * from mixing authentication from one generation with credentials/options
 * from another.
 */
static inline int
ppp_wan_option_config_snapshot_read(
	int is_pppoe, int is_pptp, int is_l2tp,
	const char *expected_ifname,
	ppp_wan_option_transaction_fn begin_transaction,
	ppp_wan_option_read_int_fn read_int,
	ppp_wan_option_read_text_fn read_text,
	ppp_wan_option_transaction_fn end_transaction,
	void *context,
	struct ppp_wan_option_values *option_values,
	struct ppp_wan_option_text_values *text_values)
{
	char actual_protocol[32], actual_ifname[16];
	int status, end_status;

	if (!option_values || !text_values || !begin_transaction ||
	    !read_int || !read_text || !end_transaction ||
	    !expected_ifname || !expected_ifname[0] ||
	    (is_pppoe != 0 && is_pppoe != 1) ||
	    (is_pptp != 0 && is_pptp != 1) ||
	    (is_l2tp != 0 && is_l2tp != 1) ||
	    is_pppoe + is_pptp + is_l2tp != 1) {
		if (option_values)
			memset(option_values, 0, sizeof(*option_values));
		if (text_values)
			memset(text_values, 0, sizeof(*text_values));
		return EINVAL;
	}

	memset(option_values, 0, sizeof(*option_values));
	memset(text_values, 0, sizeof(*text_values));
	status = begin_transaction(context);
	if (status != 0)
		goto failed;

	actual_protocol[0] = '\0';
	actual_ifname[0] = '\0';
	status = read_text(context, "proto", actual_protocol,
			   sizeof(actual_protocol));
	if (status == 0)
		status = read_text(context, "ifname", actual_ifname,
				   sizeof(actual_ifname));
	if (status == 0)
		status = ppp_wan_option_startup_identity_status(
			is_pppoe, is_pptp, is_l2tp,
			actual_protocol, actual_ifname, expected_ifname);
	if (status == 0)
		status = ppp_wan_option_values_read(
			is_pppoe, is_pptp, is_l2tp, read_int, context, option_values);
	if (status == 0)
		status = ppp_wan_option_text_values_read(
			is_pppoe, is_pptp, read_text, context, text_values);

	end_status = end_transaction(context);
	if (status == 0)
		status = end_status;
	if (status == 0)
		return 0;

failed:
	memset(option_values, 0, sizeof(*option_values));
	memset(text_values, 0, sizeof(*text_values));
	return status > 0 ? status : EIO;
}

struct ppp_wan_launch_mode {
	int multiwan_enabled;
	int use_rpl2tp;
};

/* Invalid public WAN indices must not leak a stale caller errno. */
static inline int
ppp_wan_launch_unit_status(int unit)
{
	return unit < 0 ? EINVAL : 0;
}

/*
 * Preserve nvram_match(key, "1") semantics after a checked snapshot.
 * A missing key is copied as an empty string and remains disabled; a failed
 * transaction must never silently select the single-WAN/XL2TPD fallback.
 */
static inline int
ppp_wan_launch_mode_resolve(int read_status, const char *multiwan_value,
			    const char *wan_l2tpd_value,
			    int rpl2tp_supported, int is_l2tp,
			    struct ppp_wan_launch_mode *mode)
{
	if (!mode)
		return EINVAL;
	memset(mode, 0, sizeof(*mode));
	if (!multiwan_value ||
	    (rpl2tp_supported != 0 && rpl2tp_supported != 1) ||
	    (is_l2tp != 0 && is_l2tp != 1) ||
	    (rpl2tp_supported && is_l2tp && !wan_l2tpd_value))
		return EINVAL;
	if (read_status != 0)
		return read_status > 0 ? read_status : EIO;

	mode->multiwan_enabled = (strcmp(multiwan_value, "1") == 0);
	if (rpl2tp_supported && is_l2tp)
		mode->use_rpl2tp = (strcmp(wan_l2tpd_value, "1") == 0);
	return 0;
}


/*
 * Resolve whether the generated PPP options need IPv6CP. The checked service
 * selector uses -1 for disabled, 0 for native IPv6, and 1 for tunnel modes.
 * Only native IPv6 depends on the separate WAN-interface selector.
 */
static inline int
ppp_wan_ipv6cp_option_resolve(int service_read_status, int is_sit,
                              int interface_read_status, int is_ppp,
                              int *enable_ipv6cp)
{
	if (!enable_ipv6cp)
		return EINVAL;
	*enable_ipv6cp = 0;
	if (service_read_status != 0)
		return service_read_status > 0 ? service_read_status : EIO;
	if (is_sit == -1 || is_sit == 1)
		return 0;
	if (is_sit != 0)
		return EINVAL;
	if (interface_read_status != 0)
		return interface_read_status > 0 ? interface_read_status : EIO;
	if (is_ppp != 0 && is_ppp != 1)
		return EINVAL;
	*enable_ipv6cp = !!is_ppp;
	return 0;
}

/*
 * Return the authoritative option to append after user-supplied ppp_pppd
 * text. pppd processes same-priority options in file order, so a final
 * explicit setting prevents custom text from bypassing the checked policy.
 */
static inline const char *
ppp_wan_ipv6cp_option_name(int enable_ipv6cp)
{
	if (enable_ipv6cp == 1)
		return "+ipv6";
	if (enable_ipv6cp == 0)
		return "noipv6";
	return NULL;
}

#endif /* PADAVAN_PPP_WAN_OPTION_POLICY_H */
