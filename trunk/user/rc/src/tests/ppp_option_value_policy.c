#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "ppp_option_value_policy.h"


static void
test_custom_text_cannot_override_rc_linkname(void)
{
	char *escaped = NULL;

	assert(ppp_option_text_escape_alloc(
		"debug linkname wan1", &escaped) == -1);
	assert(errno == EPERM && escaped == NULL);

	assert(ppp_option_text_escape_alloc(
		"linkname=wan1", &escaped) == -1);
	assert(errno == EPERM && escaped == NULL);

	/* PPPD concatenates quoted fragments in an option name before lookup. */
	assert(ppp_option_text_escape_alloc(
		"debug li\"nk\"name wan1", &escaped) == -1);
	assert(errno == EPERM && escaped == NULL);

	assert(ppp_option_text_escape_alloc(
		"debug \"linkname\" wan1", &escaped) == -1);
	assert(errno == EPERM && escaped == NULL);

	/* A comment mentioning linkname is not an active PPP option. */
	assert(ppp_option_text_escape_alloc(
		"debug # linkname is RC-owned\nlcp-echo-interval 15",
		&escaped) == 0);
	assert(strcmp(escaped,
		"debug # linkname is RC-owned\nlcp-echo-interval 15") == 0);
	free(escaped);
}

static void
test_custom_text_cannot_override_rc_ppp_unit_floor(void)
{
	char *escaped = NULL;

	/*
	 * Linux pppd uses req_unit in preference to req_minunit. If custom
	 * text can set unit, it bypasses the generated per-WAN minunit floor.
	 */
	assert(ppp_option_text_escape_alloc("unit 0", &escaped) == -1);
	assert(errno == EPERM && escaped == NULL);

	assert(ppp_option_text_escape_alloc("unit=0", &escaped) == -1);
	assert(errno == EPERM && escaped == NULL);

	assert(ppp_option_text_escape_alloc("minunit 0", &escaped) == -1);
	assert(errno == EPERM && escaped == NULL);

	assert(ppp_option_text_escape_alloc("minunit=0", &escaped) == -1);
	assert(errno == EPERM && escaped == NULL);

	/* pppd concatenates quoted fragments before option lookup. */
	assert(ppp_option_text_escape_alloc(
		"debug u\"nit\" 0", &escaped) == -1);
	assert(errno == EPERM && escaped == NULL);

	assert(ppp_option_text_escape_alloc(
		"debug min\"unit\" 0", &escaped) == -1);
	assert(errno == EPERM && escaped == NULL);

	/* Mentioning the options in comments is harmless. */
	assert(ppp_option_text_escape_alloc(
		"debug # unit and minunit are RC-owned\nlcp-echo-interval 15",
		&escaped) == 0);
	assert(strcmp(escaped,
		"debug # unit and minunit are RC-owned\nlcp-echo-interval 15") == 0);
	free(escaped);
}

static void
test_custom_text_cannot_include_unchecked_option_files(void)
{
	char *escaped = NULL;

	/*
	 * pppd's file/call directives recursively parse another options file.
	 * That file would bypass this scanner and could set unit/minunit.
	 */
	assert(ppp_option_text_escape_alloc("file /tmp/ppp-options", &escaped) == -1);
	assert(errno == EPERM && escaped == NULL);

	assert(ppp_option_text_escape_alloc("call wan1", &escaped) == -1);
	assert(errno == EPERM && escaped == NULL);

	assert(ppp_option_text_escape_alloc("file=/tmp/ppp-options", &escaped) == -1);
	assert(errno == EPERM && escaped == NULL);

	assert(ppp_option_text_escape_alloc("call=wan1", &escaped) == -1);
	assert(errno == EPERM && escaped == NULL);

	/* pppd concatenates quoted fragments before option lookup. */
	assert(ppp_option_text_escape_alloc(
		"debug fi\"le\" /tmp/ppp-options", &escaped) == -1);
	assert(errno == EPERM && escaped == NULL);

	assert(ppp_option_text_escape_alloc(
		"debug ca\"ll\" wan1", &escaped) == -1);
	assert(errno == EPERM && escaped == NULL);

	/* Comments are not parsed as recursive option-file directives. */
	assert(ppp_option_text_escape_alloc(
		"debug # file and call are disabled for custom text\nlcp-echo-interval 15",
		&escaped) == 0);
	assert(strcmp(escaped,
		"debug # file and call are disabled for custom text\nlcp-echo-interval 15") == 0);
	free(escaped);
}





static void
test_custom_text_cannot_override_rc_selected_l2tp_identity(void)
{
	char *escaped = NULL;
	const char *blocked_options[] = {
		"pppol2tp_ifname ppp17",
		"pppol2tp_ifname=ppp17",
		"pppol2tp_lns_mode",
		"pppol2tp_lns_mode=1",
		"debug pppol2tp_i\"fname\" ppp17",
		"debug \"pppol2tp_lns_mode\""
	};
	size_t i;

	/*
	 * L2TP selects the PPPoL2TP channel before loading the WAN options
	 * file. These plugin options can change the kernel role or rename the
	 * PPP interface away from the RC-owned unit identity.
	 */
	for (i = 0; i < sizeof(blocked_options) / sizeof(blocked_options[0]); ++i) {
		assert(ppp_option_text_escape_alloc(blocked_options[i], &escaped) == -1);
		assert(errno == EPERM && escaped == NULL);
	}

	/* These names in comments are not active L2TP plugin directives. */
	assert(ppp_option_text_escape_alloc(
		"debug # pppol2tp_ifname and pppol2tp_lns_mode are RC-owned\nlcp-echo-interval 15",
		&escaped) == 0);
	assert(strcmp(escaped,
		"debug # pppol2tp_ifname and pppol2tp_lns_mode are RC-owned\nlcp-echo-interval 15") == 0);
	free(escaped);
}


static void
test_custom_text_cannot_attach_to_unselected_pppoe_session(void)
{
	char *escaped = NULL;
	const char *blocked_options[] = {
		"rp_pppoe_sess 7:00:11:22:33:44:55:66",
		"rp_pppoe_sess=7:00:11:22:33:44:55:66",
		"debug rp_pppoe_se\"ss\" 7:00:11:22:33:44:55:66",
		"debug \"rp_pppoe_sess\" 7:00:11:22:33:44:55:66"
	};
	size_t i;

	/*
	 * rp_pppoe_sess skips discovery and directly binds a supplied session
	 * ID and peer MAC. That bypasses the RC-selected AC/service discovery.
	 */
	for (i = 0; i < sizeof(blocked_options) / sizeof(blocked_options[0]); ++i) {
		assert(ppp_option_text_escape_alloc(blocked_options[i], &escaped) == -1);
		assert(errno == EPERM && escaped == NULL);
	}

	assert(ppp_option_text_escape_alloc(
		"debug # rp_pppoe_sess is disabled by policy\nlcp-echo-interval 15",
		&escaped) == 0);
	assert(strcmp(escaped,
		"debug # rp_pppoe_sess is disabled by policy\nlcp-echo-interval 15") == 0);
	free(escaped);
}

static void
test_custom_text_cannot_override_rc_selected_pppoe_peer(void)
{
	char *escaped = NULL;
	const char *blocked_options[] = {
		"rp_pppoe_ac attacker",
		"rp_pppoe_ac=attacker",
		"rp_pppoe_service attacker",
		"rp_pppoe_service=attacker",
		"rp_pppoe_mac 00:11:22:33:44:55",
		"rp_pppoe_mac=00:11:22:33:44:55",
		"debug rp_pppoe_a\"c\" attacker",
		"debug \"rp_pppoe_service\" attacker",
		"debug rp_pppoe_m\"ac\" 00:11:22:33:44:55"
	};
	size_t i;

	/*
	 * The RC snapshots and serializes the configured PPPoE access
	 * concentrator, service and peer/session selection before custom text
	 * in this same options file. Do not let later values replace the peer.
	 */
	for (i = 0; i < sizeof(blocked_options) / sizeof(blocked_options[0]); ++i) {
		assert(ppp_option_text_escape_alloc(blocked_options[i], &escaped) == -1);
		assert(errno == EPERM && escaped == NULL);
	}

	/* Comments do not set PPPoE peer selectors. */
	assert(ppp_option_text_escape_alloc(
		"debug # rp_pppoe_ac, rp_pppoe_service and rp_pppoe_mac are RC-owned\nlcp-echo-interval 15",
		&escaped) == 0);
	assert(strcmp(escaped,
		"debug # rp_pppoe_ac, rp_pppoe_service and rp_pppoe_mac are RC-owned\nlcp-echo-interval 15") == 0);
	free(escaped);
}

static void
test_custom_text_cannot_override_rc_selected_pptp_transport(void)
{
	char *escaped = NULL;
	const char *blocked_options[] = {
		"pptp_server attacker.example",
		"pptp_server=attacker.example",
		"pptp_client attacker.example",
		"pptp_sock 7",
		"pptp_phone 123456",
		"route_rdgw 2",
		"route_rdgw=2",
		"debug pptp_ser\"ver\" attacker.example",
		"debug \"route_rdgw\" 2"
	};
	size_t i;

	/*
	 * The RC writes the validated PPTP peer and route policy before custom
	 * text in the same options file. pppd processes the later same-priority
	 * options too, so custom text must not replace the selected transport.
	 */
	for (i = 0; i < sizeof(blocked_options) / sizeof(blocked_options[0]); ++i) {
		assert(ppp_option_text_escape_alloc(blocked_options[i], &escaped) == -1);
		assert(errno == EPERM && escaped == NULL);
	}

	/* A comment may describe the reserved transport keys harmlessly. */
	assert(ppp_option_text_escape_alloc(
		"debug # pptp_server and route_rdgw are RC-owned\nlcp-echo-interval 15",
		&escaped) == 0);
	assert(strcmp(escaped,
		"debug # pptp_server and route_rdgw are RC-owned\nlcp-echo-interval 15") == 0);
	free(escaped);
}

static void
test_custom_text_cannot_load_pap_credentials_from_a_file(void)
{
	char out[256];
	const char *const blocked[] = {
		"+ua /etc/shadow",
		"+ua=/etc/shadow",
		"+ua /tmp/attacker.credentials",
		"+u\"a\" /etc/shadow",
		"+u\"a\" /etc/shadow"
	};
	size_t i;

	for (i = 0; i < sizeof(blocked) / sizeof(blocked[0]); ++i) {
		errno = 0;
		assert(ppp_option_text_escape(blocked[i], out, sizeof(out)) == -1);
		assert(errno == EPERM && out[0] == '\0');
	}
}

static void
assert_custom_text_rejects_chap_secrets_option(const char *option)
{
	char out[256];

	errno = 0;
	if (ppp_option_text_escape(option, out, sizeof(out)) != -1 ||
	    errno != EPERM || out[0] != '\0') {
		fprintf(stderr,
			"CHAP secrets option was not rejected: %s (errno=%d, output=%s)\n",
			option, errno, out);
		abort();
	}
}

static void
test_custom_text_cannot_select_untrusted_chap_secrets_file(void)
{
	const char *const blocked[] = {
		"chap-secrets /etc/shadow",
		"chap-secrets=/tmp/ppp/pap-secrets",
		"chap-secrets /tmp/attacker.secrets",
		"chap-se\"cre\"ts /etc/shadow",
		"\"chap-secrets\" /etc/shadow"
	};
	size_t i;

	for (i = 0; i < sizeof(blocked) / sizeof(blocked[0]); ++i)
		assert_custom_text_rejects_chap_secrets_option(blocked[i]);

	/* Comments do not redirect the CHAP credentials file. */
	{
		char out[256];
		const char *comment =
			"debug # chap-secrets remains RC-owned\nlcp-echo-interval 15";

		assert(ppp_option_text_escape(comment, out, sizeof(out)) == 0);
		assert(strcmp(out, comment) == 0);
	}
}

static void
test_custom_text_cannot_override_rc_selected_remote_auth_identity(void)
{
	char out[256];
	const char *const blocked[] = {
		"remotename attacker.example",
		"remotename=attacker.example",
		"debug remote\"name\" attacker.example",
		"\"remotename\" attacker.example",
		":auth.attacker.example",
		"192.0.2.10:auth.attacker.example",
		"debug :auth.attacker.example",
		"debug :auth.attacker.\"example\""
	};
	size_t i;

	for (i = 0; i < sizeof(blocked) / sizeof(blocked[0]); ++i) {
		errno = 0;
		assert(ppp_option_text_escape(blocked[i], out, sizeof(out)) == -1);
		assert(errno == EPERM && out[0] == '\0');
	}

	/* A comment mentioning the option remains inert. */
	assert(ppp_option_text_escape(
		"debug # remotename remains RC-owned\nlcp-echo-interval 15",
		out, sizeof(out)) == 0);
	assert(strcmp(out,
		"debug # remotename remains RC-owned\nlcp-echo-interval 15") == 0);
	/* IPv6CP's comma-delimited identifier argument is not an IP-pair option. */
	assert(ppp_option_text_escape("ipv6 ::1", out, sizeof(out)) == 0);
	assert(ppp_option_text_escape("ipv6 ::1,::2", out, sizeof(out)) == 0);
}

static void
test_custom_text_cannot_prime_ipv6_colon_allowance_with_domain_value(void)
{
	char out[256];
	const char *const blocked[] = {
		"domain ipv6 :auth.attacker.example",
		"domain=ipv6 :auth.attacker.example",
		"debug do\\"main\\" ipv6 :auth.attacker.example",
		"domain \\"ipv6\\" :auth.attacker.example"
	};
	size_t i;

	/*
	 * The unsafe-token scanner permits a colon-bearing token after the ipv6
	 * option so IPv6CP interface identifiers remain usable. Without reserving
	 * domain, its free-form argument can be the literal "ipv6"; the following
	 * colon token is then misclassified as an IPv6CP argument even though pppd
	 * parses it as IPCP's wildcard IP-address option and copies its hostname
	 * into remote_name for CHAP secret lookup.
	 */
	for (i = 0; i < sizeof(blocked) / sizeof(blocked[0]); ++i) {
		errno = 0;
		assert(ppp_option_text_escape(blocked[i], out, sizeof(out)) == -1);
		assert(errno == EPERM && out[0] == '\\0');
	}

	/* IPv6CP's actual comma-delimited identifier option remains available. */
	assert(ppp_option_text_escape("ipv6 ::1", out, sizeof(out)) == 0);
	assert(ppp_option_text_escape("ipv6 ::1,::2", out, sizeof(out)) == 0);
	assert(ppp_option_text_escape(
		"debug # domain ipv6 :auth.attacker.example is inert\\nlcp-echo-interval 15",
		out, sizeof(out)) == 0);
}

static void
test_custom_text_cannot_override_rc_selected_authentication_credentials(void)
{
	char out[256];
	const char *const blocked[] = {
		"name attacker-local",
		"name=attacker-local",
		"debug na\"me\" attacker-local",
		"user attacker",
		"user=attacker",
		"debug us\"er\" attacker",
		"password attacker-secret",
		"password=attacker-secret",
		"debug pass\"word\" attacker-secret",
		"usehostname"
	};
	size_t i;

	for (i = 0; i < sizeof(blocked) / sizeof(blocked[0]); ++i) {
		errno = 0;
		assert(ppp_option_text_escape(blocked[i], out, sizeof(out)) == -1);
		assert(errno == EPERM && out[0] == '\0');
	}

	/* Comments and ordinary link tuning remain available. */
	assert(ppp_option_text_escape(
		"debug # user/password/name are RC-owned\nlcp-echo-interval 15",
		out, sizeof(out)) == 0);
	assert(strcmp(out,
		"debug # user/password/name are RC-owned\nlcp-echo-interval 15") == 0);
	assert(ppp_option_text_escape("lcp-echo-interval 15", out, sizeof(out)) == 0);
	assert(strcmp(out, "lcp-echo-interval 15") == 0);
}

static void
test_custom_text_cannot_override_rc_selected_auth_negotiation(void)
{
	char out[256];
	const char *const blocked[] = {
		"auth", "noauth",
		"require-pap", "+pap",
		"require-chap", "+chap",
		"require-mschap", "+mschap",
		"require-mschap-v2", "+mschap-v2",
		"require-eap",
		"refuse-pap", "-pap",
		"refuse-chap", "-chap",
		"refuse-mschap", "-mschap",
		"refuse-mschap-v2", "-mschap-v2",
		"refuse-eap",
		"debug au\"th",
		"debug no\"auth",
		"debug require-\"chap\"",
		"debug +ch\"ap\""
	};
	size_t i;

	for (i = 0; i < sizeof(blocked) / sizeof(blocked[0]); ++i) {
		errno = 0;
		assert(ppp_option_text_escape(blocked[i], out, sizeof(out)) == -1);
		assert(errno == EPERM && out[0] == '\0');
	}

	/* Comments and non-authentication link tuning remain available. */
	assert(ppp_option_text_escape(
		"debug # auth/noauth and PAP/CHAP policy remain RC-owned\nlcp-echo-interval 15",
		out, sizeof(out)) == 0);
	assert(strcmp(out,
		"debug # auth/noauth and PAP/CHAP policy remain RC-owned\nlcp-echo-interval 15") == 0);
}

static void
test_custom_text_cannot_override_rc_selected_ccp_encryption(void)
{
	char out[256];
	const char *const blocked[] = {
		"noccp", "-ccp", "require-mppe", "+mppe", "nomppe", "-mppe",
		"require-mppe-40", "+mppe-40", "nomppe-40", "-mppe-40",
		"require-mppe-56", "+mppe-56", "nomppe-56", "-mppe-56",
		"require-mppe-128", "+mppe-128", "nomppe-128", "-mppe-128",
		"nomppe-stateful", "mppe-stateful",
		"mppc", "+mppc", "nomppc", "-mppc",
		"debug +mppe-\"128\"",
		"debug nomppe-state\"ful\"",
		"debug no\"ccp\"",
		"debug -mpp\"c\""
	};
	size_t i;

	for (i = 0; i < sizeof(blocked) / sizeof(blocked[0]); ++i) {
		errno = 0;
		assert(ppp_option_text_escape(blocked[i], out, sizeof(out)) == -1);
		assert(errno == EPERM && out[0] == '\0');
	}

	/* Comments and ordinary link tuning remain available. */
	assert(ppp_option_text_escape(
		"debug # MPPE/CCP settings remain RC-owned\nlcp-echo-interval 15",
		out, sizeof(out)) == 0);
	assert(strcmp(out,
		"debug # MPPE/CCP settings remain RC-owned\nlcp-echo-interval 15") == 0);
}

static void
test_custom_text_cannot_disable_rc_selected_ecp(void)
{
	char out[256];
	const char *const blocked[] = {
		"noecp",
		"-ecp",
		"debug noecp",
		"debug no\"ecp\""
	};
	size_t i;

	for (i = 0; i < sizeof(blocked) / sizeof(blocked[0]); ++i) {
		errno = 0;
		assert(ppp_option_text_escape(blocked[i], out, sizeof(out)) == -1);
		assert(errno == EPERM && out[0] == '\0');
	}

	/* Mentioning ECP disable aliases in comments is harmless. */
	assert(ppp_option_text_escape(
		"debug # noecp and -ecp remain RC-owned\nlcp-echo-interval 15",
		out, sizeof(out)) == 0);
	assert(strcmp(out,
		"debug # noecp and -ecp remain RC-owned\nlcp-echo-interval 15") == 0);
}

static void
test_custom_text_cannot_enable_unrequested_peer_dns(void)
{
	char out[256];
	const char *const blocked[] = {
		"usepeerdns",
		"debug usepeerdns",
		"debug usepeer\"dns\"",
		"debug usepeerdns # force peer DNS"
	};
	size_t i;

	for (i = 0; i < sizeof(blocked) / sizeof(blocked[0]); ++i) {
		errno = 0;
		assert(ppp_option_text_escape(blocked[i], out, sizeof(out)) == -1);
		assert(errno == EPERM && out[0] == '\0');
	}

	/* A comment and unrelated link tuning are still allowed. */
	assert(ppp_option_text_escape(
		"debug # usepeerdns remains RC-owned\nlcp-echo-interval 15",
		out, sizeof(out)) == 0);
	assert(strcmp(out,
		"debug # usepeerdns remains RC-owned\nlcp-echo-interval 15") == 0);
}

static void
test_custom_text_cannot_override_rc_selected_daemon_lifecycle(void)
{
	char out[256];
	const char *const blocked[] = {
		"nodetach",
		"-detach",
		"updetach",
		"\"nodetach\"",
		"debug no\"detach",
		"debug up\"detach"
	};
	size_t i;

	for (i = 0; i < sizeof(blocked) / sizeof(blocked[0]); ++i) {
		errno = 0;
		assert(ppp_option_text_escape(blocked[i], out, sizeof(out)) == -1);
		assert(errno == EPERM && out[0] == '\0');
	}

	/* Comments cannot change whether the synchronous launcher waits. */
	assert(ppp_option_text_escape(
		"debug # nodetach and updetach remain RC-owned\nlcp-echo-interval 15",
		out, sizeof(out)) == 0);
	assert(strcmp(out,
		"debug # nodetach and updetach remain RC-owned\nlcp-echo-interval 15") == 0);
}

static void
test_custom_text_cannot_override_rc_selected_retry_policy(void)
{
	char out[256];
	const char *const blocked[] = {
		"persist",
		"nopersist",
		"maxfail 1",
		"maxfail 0",
		"holdoff 0",
		"holdoff 300",
		"debug # persist remains comment text\npersist",
		"debug # nopersist remains comment text\nnopersist",
		"debug # maxfail remains comment text\nmaxfail 1",
		"debug # holdoff remains comment text\nholdoff 0"
	};
	size_t i;

	for (i = 0; i < sizeof(blocked) / sizeof(blocked[0]); ++i) {
		errno = 0;
		assert(ppp_option_text_escape(blocked[i], out, sizeof(out)) == -1);
		assert(errno == EPERM && out[0] == '\0');
	}

	/* Comments do not change RC-owned reconnect policy. */
	assert(ppp_option_text_escape(
		"debug # persist/maxfail/holdoff remain RC-owned\nlcp-echo-interval 15",
		out, sizeof(out)) == 0);
	assert(strcmp(out,
		"debug # persist/maxfail/holdoff remain RC-owned\nlcp-echo-interval 15") == 0);
}

static void
test_custom_text_keeps_backslash_escapes_inert(void)
{
	char out[256];

	/* The serializer doubles backslashes before pppd's getword() parser. */
	assert(ppp_option_text_escape("+u\\141 /etc/shadow", out, sizeof(out)) == 0);
	assert(strcmp(out, "+u\\\\141 /etc/shadow") == 0);
	assert(ppp_option_text_escape("\\x2bua /etc/shadow", out, sizeof(out)) == 0);
	assert(strcmp(out, "\\\\x2bua /etc/shadow") == 0);
}

static void
test_custom_text_cannot_expose_pap_passwords(void)
{
	char out[128];

	errno = 0;
	assert(ppp_option_text_escape("show-password", out, sizeof(out)) == -1);
	assert(errno == EPERM && out[0] == '\0');
	errno = 0;
	assert(ppp_option_text_escape("debug show-password=1", out, sizeof(out)) == -1);
	assert(errno == EPERM && out[0] == '\0');

	/* The safe default remains explicit and valid. */
	assert(ppp_option_text_escape("hide-password", out, sizeof(out)) == 0);
	assert(strcmp(out, "hide-password") == 0);
}

static void
test_custom_text_cannot_redirect_pppd_logging(void)
{
	char out[256];
	const char *const blocked[] = {
		"logfile /tmp/attacker.log",
		"logfile=/tmp/attacker.log",
		"logfd 3",
		"logfd=3",
		"nolog",
		"nologfd"
	};
	size_t i;

	for (i = 0; i < sizeof(blocked) / sizeof(blocked[0]); ++i) {
		errno = 0;
		assert(ppp_option_text_escape(blocked[i], out, sizeof(out)) == -1);
		assert(errno == EPERM && out[0] == '\0');
	}

	assert(ppp_option_text_escape("debug\n# logfile /tmp/attacker.log",
				      out, sizeof(out)) == 0);
	assert(strcmp(out, "debug\n# logfile /tmp/attacker.log") == 0);
}
 
static void
test_custom_text_cannot_load_privileged_plugins(void)
{
	char *escaped = NULL;
	const char *blocked_options[] = {
		"plugin /tmp/attacker.so",
		"plugin=/tmp/attacker.so",
		"debug pl\"ug\"in /tmp/attacker.so",
		"debug \"plugin\" /tmp/attacker.so"
	};
	size_t i;

	/*
	 * pppd's plugin option calls plugin_init() in the privileged daemon.
	 * User text must not load arbitrary shared objects after the RC's
	 * protocol plugin has already been selected.
	 */
	for (i = 0; i < sizeof(blocked_options) / sizeof(blocked_options[0]); ++i) {
		assert(ppp_option_text_escape_alloc(blocked_options[i], &escaped) == -1);
		assert(errno == EPERM && escaped == NULL);
	}

	/* A backslash escape remains literal after serialization. */
	assert(ppp_option_text_escape_alloc(
		"debug pl\\165gin /tmp/ordinary-value", &escaped) == 0);
	assert(strcmp(escaped,
		"debug pl\\\\165gin /tmp/ordinary-value") == 0);
	free(escaped);
	escaped = NULL;

	/* Comments may mention the blocked directive without activating it. */
	assert(ppp_option_text_escape_alloc(
		"debug # plugin /tmp/attacker.so is disabled\nlcp-echo-interval 15",
		&escaped) == 0);
	assert(strcmp(escaped,
		"debug # plugin /tmp/attacker.so is disabled\nlcp-echo-interval 15") == 0);
	free(escaped);
}


static void
test_custom_text_cannot_install_unowned_wan_routes_or_proxy_arp(void)
{
	char *escaped = NULL;
	const char *blocked_options[] = {
		"defaultroute",
		"defaultroute=1",
		"debug defaultroute",
		"debug \"defaultroute\"",
		"debug default\"route\"",
		"proxyarp",
		"proxyarp=1",
		"debug proxyarp",
		"debug \"proxyarp\""
	};
	size_t i;

	/*
	 * PPPD IPCP installs a main-table default route when this option is
	 * enabled. RC WAN ip-up owns route installation and chooses the primary
	 * WAN, so custom options must not add a second/unowned default route.
	 */
	for (i = 0; i < sizeof(blocked_options) / sizeof(blocked_options[0]); ++i) {
		assert(ppp_option_text_escape_alloc(blocked_options[i], &escaped) == -1);
		assert(errno == EPERM && escaped == NULL);
	}

	/* Documentation and unrelated options remain valid. */
	assert(ppp_option_text_escape_alloc(
		"debug # defaultroute and proxyarp are managed by rc\nlcp-echo-interval 15",
		&escaped) == 0);
	assert(strcmp(escaped,
		"debug # defaultroute and proxyarp are managed by rc\nlcp-echo-interval 15") == 0);
	free(escaped);
}

static void
test_custom_text_cannot_override_rc_ppp_callbacks(void)
{
	char *escaped = NULL;
	const char *blocked_options[] = {
		"ip-up-script /tmp/evil-ip-up",
		"ip-down-script /tmp/evil-ip-down",
		"ip-pre-up-script /tmp/evil-ip-pre-up",
		"ipv6-up-script /tmp/evil-ipv6-up",
		"ipv6-down-script /tmp/evil-ipv6-down",
		"set LINKNAME=wan7",
		"unset LINKNAME",
		"set IFNAME=ppp7",
		"unset IFNAME",
		"set IPLOCAL=192.0.2.1",
		"set IPREMOTE=192.0.2.2",
		"set DNS1=192.0.2.53",
		"unset DNS2"
	};
	size_t i;

	for (i = 0; i < sizeof(blocked_options) / sizeof(blocked_options[0]); ++i) {
		assert(ppp_option_text_escape_alloc(blocked_options[i], &escaped) == -1);
		assert(errno == EPERM && escaped == NULL);
	}

	/* pppd concatenates quoted fragments before option lookup. */
	assert(ppp_option_text_escape_alloc(
		"debug ip\"-up-script\" /tmp/evil", &escaped) == -1);
	assert(errno == EPERM && escaped == NULL);

	assert(ppp_option_text_escape_alloc(
		"debug ipv6-down-script /tmp/evil", &escaped) == -1);
	assert(errno == EPERM && escaped == NULL);

	/* The directives may be mentioned safely in comments. */
	assert(ppp_option_text_escape_alloc(
		"debug # set/unset and ip-up-script are RC-owned\nlcp-echo-interval 15",
		&escaped) == 0);
	assert(strcmp(escaped,
		"debug # set/unset and ip-up-script are RC-owned\nlcp-echo-interval 15") == 0);
	free(escaped);
}

static void
test_custom_text_cannot_select_character_devices(void)
{
	char out[1024];
	const char *const blocked[] = {
		"/dev/null",
		"null",
		"/dev/zero",
		"zero",
		"\"/dev/null\"",
		"\"null\""
	};
	size_t i;

	for (i = 0; i < sizeof(blocked) / sizeof(blocked[0]); ++i) {
		errno = 0;
		assert(ppp_option_text_escape(blocked[i], out, sizeof(out)) == -1);
		assert(errno == EPERM && out[0] == '\0');
	}

	/* Character-device lookalikes in comments and regular files remain valid. */
	assert(ppp_option_text_escape(
		"# /dev/null is only an example\ndebug\nlcp-echo-interval 15",
		out, sizeof(out)) == 0);
	assert(strcmp(out,
		"# /dev/null is only an example\ndebug\nlcp-echo-interval 15") == 0);
}

static void
test_custom_text_cannot_install_tty_channel_commands(void)
{
	char out[1024];
	const char *const blocked[] = {
		"init /bin/sh",
		"connect /bin/sh",
		"disconnect /bin/sh",
		"welcome /bin/sh",
		"pty /bin/sh",
		"notty",
		"socket 127.0.0.1:1701",
		"init=/bin/sh",
		"connect=/bin/sh",
		"disconnect=/bin/sh",
		"welcome=/bin/sh",
		"pty=/bin/sh",
		"notty=1",
		"socket=127.0.0.1:1701"
	};
	size_t i;

	for (i = 0; i < sizeof(blocked) / sizeof(blocked[0]); ++i) {
		errno = 0;
		assert(ppp_option_text_escape(blocked[i], out, sizeof(out)) == -1);
		assert(errno == EPERM && out[0] == '\0');
	}

	/* pppd getword() joins quoted fragments within the same option token. */
	errno = 0;
	assert(ppp_option_text_escape("debug co\"n\"nect /bin/sh",
				      out, sizeof(out)) == -1);
	assert(errno == EPERM && out[0] == '\0');
	errno = 0;
	assert(ppp_option_text_escape("debug p\"t\"y /bin/sh",
				      out, sizeof(out)) == -1);
	assert(errno == EPERM && out[0] == '\0');

	/* Comments and normal link tuning remain valid WAN custom options. */
	assert(ppp_option_text_escape("# connect /bin/sh\ndebug\nlcp-echo-interval 15",
				      out, sizeof(out)) == 0);
	assert(strcmp(out, "# connect /bin/sh\ndebug\nlcp-echo-interval 15") == 0);
}

static void
test_multiline_allocator_preserves_format_and_blocks_ipparam(void)
{
	char *escaped = NULL;

	assert(ppp_option_text_escape_alloc(
		"debug\nlcp-echo-interval 15", &escaped) == 0);
	assert(strcmp(escaped, "debug\nlcp-echo-interval 15") == 0);
	free(escaped);

	escaped = NULL;
	assert(ppp_option_text_escape_alloc(
		"option 'quoted'\\value", &escaped) == 0);
	assert(strcmp(escaped, "option \\'quoted\\'\\\\value") == 0);
	free(escaped);

	escaped = NULL;
	assert(ppp_option_text_escape_alloc("bad\rline", &escaped) == -1);
	assert(errno == EINVAL);
	assert(escaped == NULL);

	escaped = NULL;
	assert(ppp_option_text_escape_alloc(
		"debug\nipparam=attacker", &escaped) == -1);
	assert(errno == EPERM);
	assert(escaped == NULL);

	assert(ppp_option_text_escape_alloc(
		"debug ipparam attacker", &escaped) == -1);
	assert(errno == EPERM);
	assert(escaped == NULL);

	assert(ppp_option_text_escape_alloc(
		"debug ipparam=attacker", &escaped) == -1);
	assert(errno == EPERM);
	assert(escaped == NULL);

	/* These remain literal because the serializer doubles backslashes. */
	assert(ppp_option_text_escape_alloc(
		"debug \\151pparam attacker", &escaped) == 0);
	assert(strcmp(escaped, "debug \\\\151pparam attacker") == 0);
	free(escaped);

	assert(ppp_option_text_escape_alloc(
		"debug \\x69pparam attacker", &escaped) == 0);
	assert(strcmp(escaped, "debug \\\\x69pparam attacker") == 0);
	free(escaped);

	assert(ppp_option_text_escape_alloc(
		"debug ippar\\141m attacker", &escaped) == 0);
	assert(strcmp(escaped, "debug ippar\\\\141m attacker") == 0);
	free(escaped);

	assert(ppp_option_text_escape_alloc(
		"debug ip\\x70aram attacker", &escaped) == 0);
	assert(strcmp(escaped, "debug ip\\\\x70aram attacker") == 0);
	free(escaped);

	assert(ppp_option_text_escape_alloc(
		"debug ip\\160aram attacker", &escaped) == 0);
	assert(strcmp(escaped, "debug ip\\\\160aram attacker") == 0);
	free(escaped);

	/* Backslash escapes stay literal after the option text is serialized. */
	assert(ppp_option_text_escape_alloc(
		"debug ipparam\\000attacker", &escaped) == 0);
	assert(strcmp(escaped, "debug ipparam\\\\000attacker") == 0);
	free(escaped);

	assert(ppp_option_text_escape_alloc(
		"debug ipparam\\x00attacker", &escaped) == 0);
	assert(strcmp(escaped, "debug ipparam\\\\x00attacker") == 0);
	free(escaped);

	/* An empty hexadecimal escape is literal after backslash doubling. */
	assert(ppp_option_text_escape_alloc(
		"debug ipparam\\x attacker", &escaped) == 0);
	assert(strcmp(escaped, "debug ipparam\\\\x attacker") == 0);
	free(escaped);

	assert(ppp_option_text_escape_alloc(
		"debug i\\000pparam attacker", &escaped) == 0);
	assert(strcmp(escaped, "debug i\\\\000pparam attacker") == 0);
	free(escaped);
	escaped = NULL;

	assert(ppp_option_text_escape_alloc(
		"debug \"ipparam\" attacker", &escaped) == -1);
	assert(errno == EPERM);
	assert(escaped == NULL);

	/*
	 * PPPD getword() permits quote segments anywhere in a word and
	 * concatenates every segment before option lookup.
	 */
	assert(ppp_option_text_escape_alloc(
		"debug ip\"param\" attacker", &escaped) == -1);
	assert(errno == EPERM);
	assert(escaped == NULL);

	assert(ppp_option_text_escape_alloc(
		"debug i\"pparam\" attacker", &escaped) == -1);
	assert(errno == EPERM);
	assert(escaped == NULL);

	assert(ppp_option_text_escape_alloc(
		"debug \"ip\"param attacker", &escaped) == -1);
	assert(errno == EPERM);
	assert(escaped == NULL);

	/* A suffix after a closing quote is still part of the same word. */
	assert(ppp_option_text_escape_alloc(
		"debug \"ipparam\"attacker", &escaped) == 0);
	assert(strcmp(escaped, "debug \"ipparam\"attacker") == 0);
	free(escaped);
	escaped = NULL;

	/* Single quotes are escaped by our serializer and remain literal. */
	assert(ppp_option_text_escape_alloc(
		"debug 'ipparam' attacker", &escaped) == 0);
	free(escaped);
	escaped = NULL;

	assert(ppp_option_text_escape_alloc(
		"debug # ipparam is only a comment\nlcp-echo-interval 15",
		&escaped) == 0);
	assert(strcmp(escaped,
		"debug # ipparam is only a comment\nlcp-echo-interval 15") == 0);
	free(escaped);

	assert(ppp_option_text_escape_alloc(NULL, &escaped) == -1);
	assert(errno == EINVAL);
	assert(escaped == NULL);
	assert(ppp_option_text_escape_alloc("debug", NULL) == -1);
	assert(errno == EINVAL);
}

int
main(void)
{
	char out[64];
	char exact[5];
	char small[20];
	char long_value[301];
	char expanded[11];

	test_custom_text_cannot_override_rc_linkname();
	test_custom_text_cannot_override_rc_ppp_unit_floor();
	test_custom_text_cannot_include_unchecked_option_files();
	test_custom_text_cannot_load_privileged_plugins();
	test_custom_text_cannot_load_pap_credentials_from_a_file();
	test_custom_text_cannot_select_untrusted_chap_secrets_file();
	test_custom_text_cannot_prime_ipv6_colon_allowance_with_domain_value();
	test_custom_text_cannot_override_rc_selected_authentication_credentials();
	test_custom_text_cannot_override_rc_selected_auth_negotiation();
	test_custom_text_cannot_override_rc_selected_daemon_lifecycle();
	test_custom_text_cannot_override_rc_selected_retry_policy();
	test_custom_text_cannot_enable_unrequested_peer_dns();
	test_custom_text_cannot_override_rc_selected_ccp_encryption();
	test_custom_text_cannot_disable_rc_selected_ecp();
	test_custom_text_cannot_override_rc_selected_remote_auth_identity();
	test_custom_text_keeps_backslash_escapes_inert();
	test_custom_text_cannot_expose_pap_passwords();
	test_custom_text_cannot_redirect_pppd_logging();
	test_custom_text_cannot_override_rc_selected_pptp_transport();
test_custom_text_cannot_attach_to_unselected_pppoe_session();
	test_custom_text_cannot_override_rc_selected_pppoe_peer();
	test_custom_text_cannot_override_rc_selected_l2tp_identity();
	test_custom_text_cannot_install_unowned_wan_routes_or_proxy_arp();
	test_custom_text_cannot_override_rc_ppp_callbacks();
	test_custom_text_cannot_install_tty_channel_commands();
	test_custom_text_cannot_select_character_devices();
	test_multiline_allocator_preserves_format_and_blocks_ipparam();
	assert(ppp_option_value_escape("user'\\name", out, sizeof(out)) == 0);
	assert(strcmp(out, "user\\'\\\\name") == 0);

	/* Exactly enough space includes the NUL byte. */
	assert(ppp_option_value_escape("a'b", exact, sizeof(exact)) == 0);
	assert(strcmp(exact, "a\\'b") == 0);

	/* A character that needs escaping must not trigger silent truncation. */
	memset(expanded, '\\', sizeof(expanded) - 1);
	expanded[sizeof(expanded) - 1] = '\0';
	small[0] = 'x';
	assert(ppp_option_value_escape(expanded, small, sizeof(small)) == -1);
	assert(errno == EOVERFLOW);
	assert(small[0] == '\0');

	memset(long_value, 'x', sizeof(long_value) - 1);
	long_value[sizeof(long_value) - 1] = '\0';
	assert(ppp_option_value_escape(long_value, out, sizeof(out)) == -1);
	assert(errno == EOVERFLOW);
	assert(out[0] == '\0');

	assert(ppp_option_value_escape("name\npassword attacker", out, sizeof(out)) == -1);
	assert(errno == EINVAL);
	assert(out[0] == '\0');
	assert(ppp_option_value_escape("name\rvalue", out, sizeof(out)) == -1);
	assert(errno == EINVAL);
	assert(ppp_option_value_escape("name\tvalue", out, sizeof(out)) == -1);
	assert(errno == EINVAL);
	assert(out[0] == '\0');
	assert(ppp_option_value_escape(NULL, out, sizeof(out)) == -1);
	assert(errno == EINVAL);

	/* The explicitly multiline user-options field preserves LF/TAB only. */
	assert(ppp_option_text_escape("debug\nlcp-echo-interval 15", out, sizeof(out)) == 0);
	assert(strcmp(out, "debug\nlcp-echo-interval 15") == 0);
	assert(ppp_option_text_escape("option 'quoted'\\value", out, sizeof(out)) == 0);
	assert(strcmp(out, "option \\'quoted\\'\\\\value") == 0);
	assert(ppp_option_text_escape("bad\rline", out, sizeof(out)) == -1);
	assert(errno == EINVAL);
	assert(ppp_option_text_escape("ipparam attacker", out, sizeof(out)) == -1);
	assert(errno == EPERM);
	assert(ppp_option_text_escape("debug ip\"param\" attacker", out, sizeof(out)) == -1);
	assert(errno == EPERM);
	assert(out[0] == '\0');
	assert(ppp_option_text_escape("debug\nipparam=attacker", out, sizeof(out)) == -1);
	assert(errno == EPERM);
	assert(ppp_option_text_escape("# ipparam is documented\ndebug", out, sizeof(out)) == 0);
	assert(strcmp(out, "# ipparam is documented\ndebug") == 0);

	assert(ppp_config_line_value_copy("1234", exact, sizeof(exact)) == 0);
	assert(strcmp(exact, "1234") == 0);
	assert(ppp_config_line_value_copy("12345", exact, sizeof(exact)) == -1);
	assert(errno == EOVERFLOW);
	assert(exact[0] == '\0');

	assert(ppp_config_line_value_copy("peer.example", out, sizeof(out)) == 0);
	assert(strcmp(out, "peer.example") == 0);
	assert(ppp_config_line_value_copy("user name", out, sizeof(out)) == 0);
	assert(strcmp(out, "user name") == 0);
	/* xl2tpd strips the first semicolon and the rest of that line. */
	assert(ppp_config_line_value_copy("user;unexpected", out, sizeof(out)) == -1);
	assert(errno == EINVAL);
	assert(out[0] == '\0');
	assert(ppp_config_line_value_copy("peer\nsection attack", out, sizeof(out)) == -1);
	assert(errno == EINVAL);
	assert(out[0] == '\0');
	assert(ppp_config_line_value_copy("peer\rsection attack", out, sizeof(out)) == -1);
	assert(errno == EINVAL);
	assert(ppp_config_line_value_copy("bad\tvalue", out, sizeof(out)) == -1);
	assert(errno == EINVAL);
	assert(ppp_config_line_value_copy(long_value, out, sizeof(out)) == -1);
	assert(errno == EOVERFLOW);
	assert(out[0] == '\0');
	assert(ppp_config_line_value_copy(NULL, out, sizeof(out)) == -1);
	assert(errno == EINVAL);

	puts("PPP option value escaping regression: OK");
	return 0;
}
