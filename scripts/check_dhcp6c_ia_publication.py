#!/usr/bin/env python3
"""Check DHCPv6 IA publication retry and partial-prefix reconciliation contracts."""
from pathlib import Path
ROOT = Path(__file__).resolve().parents[1]
BASE = "trunk/user/busybox/busybox-1.24.x/networking/udhcp/"


def read(path):
    return (ROOT / path).read_text()


def function_body(source, signature):
    # Prefer the definition over an earlier forward declaration.
    start = source.rindex(signature)
    brace = source.index("{", start)
    depth, state, pos = 0, "code", brace
    while pos < len(source):
        ch = source[pos]
        nxt = source[pos + 1] if pos + 1 < len(source) else ""
        if state == "code":
            if ch == '"':
                state = "string"
            elif ch == "'":
                state = "char"
            elif ch == "/" and nxt == "*":
                state = "block_comment"
                pos += 1
            elif ch == "/" and nxt == "/":
                state = "line_comment"
                pos += 1
            elif ch == "{":
                depth += 1
            elif ch == "}":
                depth -= 1
                if depth == 0:
                    return source[brace + 1:pos]
        elif state in ("string", "char"):
            if ch == "\\":
                pos += 1
            elif state == "string" and ch == '"':
                state = "code"
            elif state == "char" and ch == "'":
                state = "code"
        elif state == "block_comment":
            if ch == "*" and nxt == "/":
                state = "code"
                pos += 1
        elif state == "line_comment" and ch == "\n":
            state = "code"
        pos += 1
    raise AssertionError("unterminated function: " + signature)


ia = read(BASE + "dhcp6c_ia.c")
client = read(BASE + "dhcp6c.c")
script_runner = read(BASE + "dhcp6c_script.c")
wan6_source = read("trunk/user/rc/src/net_wan6.c")
select_fd_policy = read(BASE + "udhcp_select_fd_policy.h")
socket = read(BASE + "dhcp6c_socket.c")
header = read(BASE + "dhcp6c.h")
policy = read(BASE + "dhcp6c_ia_policy.h")
reply_status_policy = read(BASE + "dhcp6c_reply_status_policy.h")
max_rt_policy = read(BASE + "dhcp6c_max_rt_policy.h")
max_rt_test = read(BASE + "tests/dhcp6c_max_rt_policy.c")
rate_limit_policy = read(BASE + "dhcp6c_rate_limit_policy.h")
rate_limit_test = read(BASE + "tests/dhcp6c_rate_limit_policy.c")
dhcp_header = read(BASE + "dhcp6.h")
config_header = read(BASE + "dhcp6c_config.h")
test = read(BASE + "tests/dhcp6c_ia_publication_policy.c")
config = read(BASE + "dhcp6c_config.c")
iaid_policy = read(BASE + "dhcp6c_iaid_policy.h")
iaid_test = read(BASE + "tests/dhcp6c_iaid_policy.c")
ia_source = read(BASE + "dhcp6c_ia.c")
sla_policy = read(BASE + "dhcp6c_pd_sla_policy.h")
sla_test = read(BASE + "tests/dhcp6c_pd_sla_policy.c")
config_cleanup = read(BASE + "dhcp6c_config_cleanup_policy.h")
config_cleanup_test = read(BASE + "tests/dhcp6c_config_cleanup_policy.c")
common = read(BASE + "dhcp6c_common.c")
bounds_policy = read(BASE + "dhcp6c_option_bounds_policy.h")
timer_policy = read(BASE + "dhcp6c_timer_policy.h")
timer_test = read(BASE + "tests/dhcp6c_timer_traversal_policy.c")
bounds_test = read(BASE + "tests/dhcp6c_option_bounds_policy.c")
pktinfo_policy = read(BASE + "dhcp6c_pktinfo_policy.h")
pktinfo_test = read(BASE + "tests/dhcp6c_pktinfo_policy.c")
udp_io = read("trunk/user/busybox/busybox-1.24.x/libbb/udp_io.c")
udp_pktinfo_policy = read("trunk/user/busybox/busybox-1.24.x/libbb/udp_io_pktinfo_policy.h")
udp_pktinfo_test = read("trunk/user/busybox/busybox-1.24.x/libbb/tests/udp_io_pktinfo_policy.c")
xy_workflow = read(".github/workflows/xy-c1-firmware-validation.yml")
workflow = read(".github/workflows/dhcp6c-ia-publication-stability.yml")

assert '#include "dhcp6c_ia_policy.h"' in ia
assert '#include "dhcp6c_ia_policy.h"' in client
assert "int update_ia(struct dhcp6_list *iahead" in ia
assert "int update_ia(struct dhcp6_list *iahead" in header
assert "dhcp6c_ia_pd_target_needs_apply" in policy
assert "dhcp6c_ia_first_error" in policy
assert "dhcp6c_ia_retry_required" in policy
assert "dhcp6c_ia_ifaddr_change_complete" in policy
assert "dhcp6c_ia_prefix_expiry_timer_required" in policy
assert "dhcp6c_ia_lifetimes_valid" in policy
assert "test_preferred_lifetime_greater_than_valid_is_discarded" in test
assert "test_preferred_lifetime_greater_than_valid_is_discarded();" in test
assert "dhcp6c_ia_preferred_lifetime_remaining" in policy
assert "dhcp6c_ia_reply_begin" in policy
assert "dhcp6c_ia_reply_should_skip" in policy
assert "dhcp6c_ia_reply_elapsed_since_apply_ms" in policy
assert "dhcp6c_ia_lifetime_remaining" in policy
assert "test_zero_preferred_lifetime_uses_valid_lifetime_for_local_timers" in test
assert "test_zero_preferred_lifetime_uses_valid_lifetime_for_local_timers();" in test
assert "dhcp6c_ia_local_timer_duration" in policy
assert "dhcp6c_ia_valid_lifetime_remaining" in policy
assert "test_preferred_lifetime_uses_monotonic_elapsed_time" in test
assert "test_same_reply_retry_preserves_first_monotonic_receipt_time" in test
assert "test_fully_applied_reply_is_skipped_until_a_new_xid" in test
assert "test_server_and_local_t2_deadlines_do_not_restart_after_delayed_apply" in test
assert "struct dhcp6c_ia_reply_state reply;" in ia
assert "unsigned long long updatetime_ms;" in ia
assert "time_t updatetime;" not in ia
pref_duration = function_body(ia, "static uint32_t pref_duration(struct iactl *iac)")
assert "monotonic_ms()" in pref_duration
assert "sp->updatetime_ms" in pref_duration
assert "dhcp6c_ia_preferred_lifetime_remaining(" in pref_duration
assert "time(NULL)" not in pref_duration
valid_duration = function_body(ia, "static uint32_t valid_duration(struct iactl *iac)")
assert "monotonic_ms()" in valid_duration
assert "sp->updatetime_ms" in valid_duration
assert "sp->pa.vltime" in valid_duration
assert "dhcp6c_ia_valid_lifetime_remaining(" in valid_duration
assert "time(NULL)" not in valid_duration
assert "sp->updatetime_ms = ia->reply.received_ms;" in ia

assert '#include "dhcp6c_iaid_policy.h"' in config
assert "dhcp6c_iaid_parse" in iaid_policy
assert "0xffffffffUL" in iaid_policy
assert "atoi(iap->ptr)" not in config
configure_ia = function_body(config, "static int configure_ia(void)")
iaid_parse = configure_ia.index("dhcp6c_iaid_parse(iap->ptr, &iaid)")
iaid_alloc = configure_ia.index("iac = xzalloc(sizeof(struct ia_conf));")
iaid_publish = configure_ia.index("TAILQ_INSERT_TAIL(&client6_config.ia_allconflist, iac, link);")
assert iaid_parse < iaid_alloc < iaid_publish
assert "client6_config.conffile, iap->line" in configure_ia
assert "test_decimal_iaid_boundaries" in iaid_test
assert "test_malformed_iaid_is_rejected_without_partial_output" in iaid_test
assert "test_output_pointer_is_required" in iaid_test
assert "DHCPv6 IAID strict decimal parsing policy: PASS" in iaid_test
assert '#include "dhcp6c_pd_sla_policy.h"' in ia_source
assert '#include "dhcp6c_pd_sla_policy.h"' in config
assert "dhcp6c_pd_sla_id_valid" in sla_policy
assert "dhcp6c_pd_sla_insert" in sla_policy
assert "dhcp6c_pd_prefix_clear_host_bits" in sla_policy
add_ifprefix = function_body(ia_source, "static int add_ifprefix(struct iaprefix *iaprefix,")
assert "dhcp6c_pd_prefix_clear_host_bits(ifpfx->paddr.s6_addr," in add_ifprefix
assert add_ifprefix.index("dhcp6c_pd_prefix_clear_host_bits(") < add_ifprefix.index("dhcp6c_pd_sla_insert(")
assert "test_delegated_prefix_clears_host_bits_at_byte_boundaries" in sla_test
assert "test_sla_insertion_preserves_only_canonical_prefix_bits" in sla_test
assert "test_prefix_canonicalization_rejects_invalid_input_atomically" in sla_test
assert "dhcp6c_pd_sla_insert(" in add_ifprefix
assert "htonl(pconf->sla_id)" not in add_ifprefix
assert "sp = ((char *)&sla_id + 3)" not in add_ifprefix
add_pd_pif = function_body(config, "static int add_pd_pif(struct ia_conf *iac,")
assert "pif->sla_len > 32" in add_pd_pif
assert "dhcp6c_pd_sla_id_valid(pif->sla_len, pif->sla_id)" in add_pd_pif
assert "test_partial_sla_field_is_network_bit_aligned" in sla_test
assert "test_byte_aligned_and_full_width_sla_fields" in sla_test
assert "test_invalid_sla_configurations_are_rejected_atomically" in sla_test
assert "DHCPv6 delegated-prefix SLA bit placement policy: PASS" in sla_test
assert "tests/dhcp6c_pd_sla_policy.c" in workflow

assert '#include "dhcp6c_config_cleanup_policy.h"' in config
assert "dhcp6c_config_cleanup_prefix_list" in config_cleanup
assert "test_ia_na_prefix_list_is_released" in config_cleanup_test
assert "test_ia_pd_prefix_list_is_released" in config_cleanup_test
assert "test_unrelated_ia_type_does_not_release_unowned_list" in config_cleanup_test
clear_pd_pif = function_body(config, "static void clear_pd_pif(")
assert "dhcp6_clear_list(&iac->prefix_list)" not in clear_pd_pif
clear_prefix_adapter = function_body(config, "clear_dhcp6_config_prefix_list(void *context)")
assert "dhcp6_clear_list((struct dhcp6_list *)context);" in clear_prefix_adapter
clear_iaconf = function_body(config, "static void clear_iaconf(")
cleanup_call = clear_iaconf.index("dhcp6c_config_cleanup_prefix_list(iac->type")
assert clear_iaconf.index("switch (iac->type)") < cleanup_call < clear_iaconf.index("free(iac);")
assert "DHCPOPT_IA_NA, DHCPOPT_IA_PD" in clear_iaconf
assert "tests/dhcp6c_config_cleanup_policy.c" in workflow
assert "tests/dhcp6c_config_cleanup_policy.c" in xy_workflow
assert "tests/dhcp6c_iaid_policy.c" in workflow
assert "DHCP6C_IA_CLEANUP_RETRY_DELAY_MS == 5000ULL" in test

installed = function_body(ia, "static int ifprefix_is_installed(struct iaprefix *sp, struct prefix_ifconf *pif)")
assert "TAILQ_FOREACH(ip, &sp->u.ifprefix_list, plink)" in installed
assert "ip->ifconf == pif" in installed

update_prefix = function_body(ia, "static int update_prefix6(struct ia *ia,")
add_ifprefix = function_body(ia, "static int add_ifprefix(struct iaprefix *iaprefix,")
assert "struct dhcp6_listval *status;" in update_prefix
assert "TAILQ_FOREACH(status, &lv->sublist, link)" in update_prefix
assert "dhcp6c_ia_resource_status_allows_lease_update(" in update_prefix
assert "dhcp6c_ia_resource_status_entry_is_applicable(" in update_prefix
assert "status->dh6optype == D6_OPT_STATUS_CODE" in update_prefix
assert "status->lvtype == DHCP6_LISTVAL_NUM16" in update_prefix
assert "dhcp6c_ia_resource_status_entry_is_applicable" in policy
assert "dhcp6c_ia_resource_status_entry_is_applicable(1, 1)" in test
assert "dhcp6c_ia_resource_status_entry_is_applicable(1, 0)" in test
resource_status_compact = "".join(update_prefix.split())
resource_scan = resource_status_compact.index("TAILQ_FOREACH(status,&lv->sublist,link)")
resource_reject = resource_status_compact.index("if(!dhcp6c_ia_resource_status_allows_lease_update(", resource_scan)
resource_skip = resource_status_compact.index("errno=0;return0;", resource_reject)
lifetime_validation = resource_status_compact.index("if(!dhcp6c_ia_lifetimes_valid(")
controller_creation = resource_status_compact.index("if(iac==NULL)")
assert resource_scan < resource_reject < resource_skip < lifetime_validation < controller_creation
assert resource_skip < resource_status_compact.index("if(refresh_lease||spcreate)")
assert resource_skip < resource_status_compact.index("add_ifprefix(sp,&install_info,pif)")
assert "copyin_option(opt, (struct dhcp6opt *)(cp + tlen), np," in common
assert "case D6_OPT_STATUS_CODE:" in common

assert "if (lv->lvtype == DHCP6_LISTVAL_PREFIX6)" in update_prefix
assert "ifprefix_is_installed(sp, pif)" in update_prefix
assert "dhcp6c_ia_pd_target_needs_apply(" in update_prefix
assert "if (add_ifprefix(sp, &install_info, pif) != 0)" in update_prefix
assert "&& spcreate" not in update_prefix
update_prefix_compact = "".join(update_prefix.split())
lifetime_validation = update_prefix_compact.index("if(!dhcp6c_ia_lifetimes_valid(")
lifetime_discard = update_prefix_compact.index("errno=0;return0;", lifetime_validation)
controller_creation = update_prefix_compact.index("if(iac==NULL)", lifetime_discard)
assert lifetime_validation < lifetime_discard < controller_creation
assert "errno = EINVAL;" not in update_prefix
elapsed_timer = update_prefix.index("remaining_vltime = dhcp6c_ia_lifetime_remaining(")
expiry_policy = update_prefix.index("dhcp6c_ia_prefix_expiry_timer_required(remaining_vltime")
expiry_timer_add = update_prefix.index("dhcp6_timer_add(iapref_timo, sp)", expiry_policy)
expiry_timer_set = update_prefix.index("dhcp6_timer_set((unsigned long long)remaining_vltime * 1000ULL", expiry_timer_add)
assert elapsed_timer < expiry_policy < expiry_timer_add < expiry_timer_set
assert expiry_timer_set < update_prefix.index("add_ifprefix(sp, &install_info, pif)")
assert expiry_timer_set < update_prefix.index("ifaddrconf(IFADDRCONF_ADD,")
cleanup_rearm = update_prefix.index("dhcp6c_ia_prefix_cleanup_apply_complete(&sp->cleanup_pending, 0)")
last_pd_apply = update_prefix.index("add_ifprefix(sp, &install_info, pif)")
last_na_apply = update_prefix.index("sp->addr_owned = 1;") if "sp->addr_owned = 1;" in update_prefix else -1
expiry_cancel = update_prefix.index("dhcp6c_ia_pd_expiry_callback_cancel_required(")
expiry_clear = update_prefix.index("sp->expiry_callback_pending = 0;", expiry_cancel)
assert last_pd_apply < expiry_cancel < expiry_clear < cleanup_rearm
assert last_na_apply < 0 or last_na_apply < expiry_cancel
assert "dhcp6c_ia_pd_expiry_callback_cancel_required" in policy
assert "dhcp6c_ia_pd_expiry_callback_cancel_required(1, 1, 1)" in test
assert "if (refresh_lease || spcreate)" in update_prefix
assert "sp->updatetime_ms = ia->reply.received_ms;" in update_prefix
assert "remaining_pltime" in update_prefix and "remaining_vltime" in update_prefix
zero_lifetime = update_prefix.index("if (remaining_vltime == 0)")
zero_latch = update_prefix.index(
    "dhcp6c_ia_pd_expiry_callback_latch_required(", zero_lifetime
)
zero_marker = update_prefix.index("sp->expiry_callback_pending = 1;", zero_latch)
zero_cleanup = update_prefix.index("remove_iaprefix(sp,", zero_marker)
zero_queue = update_prefix.index(
    "queue_pd_expiry_callback(ia, expiry_callback_pending)", zero_cleanup
)
zero_run = update_prefix.index("run_pd_expiry_callback_if_pending(ia)", zero_queue)
zero_return = update_prefix.index("return 0;", zero_run)
reconcile_start = update_prefix.index("/* Reconcile all configured downstream interfaces", zero_return)
assert zero_lifetime < zero_latch < zero_marker < zero_cleanup < zero_queue < zero_run < zero_return < reconcile_start

assert "dhcp6c_ia_t2_from_duration(duration)" in ia
assert "dhcp6c_ia_t1_from_t2(ia->t2)" in ia
assert "duration * 4 / 5" not in ia
assert "ia->t2 * 5 / 8" not in ia
assert "test_default_ia_timer_ratios_do_not_overflow" in test
assert "test_server_timer_values_are_preserved_when_the_other_value_is_local" in test
assert "test_server_timer_values_are_preserved_when_the_other_value_is_local();" in test
assert "dhcp6c_ia_t1_from_duration(1U) == 1U" in test
assert "dhcp6c_ia_t2_after_t1" in policy
assert "dhcp6c_ia_t2_minimum_if_local" in policy
assert "0xfffffffeU" in test and "2000000000U" in test

update_ia = function_body(ia, "int update_ia(struct dhcp6_list *iahead")
assert "dhcp6c_ia_t1_from_duration(duration)" in update_ia
assert "ia->t1 = duration / 2;" not in update_ia
assert "preferred_duration = pref_duration(ia->ctl)" in update_ia
assert "valid_duration(ia->ctl)" in update_ia
assert "dhcp6c_ia_local_timer_duration(" in update_ia
get_ia = function_body(ia, "static struct ia *get_ia(struct dhcp6_if *ifp,")
assert "dhcp6c_ia_reply_begin(&ia->reply, xid, monotonic_ms())" in update_ia
assert "dhcp6c_ia_reply_should_skip(&ia->reply, xid)" in update_ia
assert "ia->t1 = ia->reply.t1;" in update_ia
assert "ia->t2 = ia->reply.t2;" in update_ia
assert "if (ia->reply.t1_relative)" in update_ia
assert "else if (ia->reply.t2_relative)" in update_ia
assert "dhcp6c_ia_t2_after_t1(ia->t1, ia->t2)" in update_ia
assert "dhcp6c_ia_t2_minimum_if_local(" in update_ia
assert "dhcp6c_ia_reply_mark_applied(&ia->reply, ia->t1, ia->t2," in update_ia
assert "ia->reply.t1_relative" in update_ia
assert "dhcp6c_ia_lifetime_remaining(ia->t1, elapsed_ms" in update_ia
assert "int ia_error = 0, update_status;" in update_ia
assert "dhcp6c_ia_timer_values_valid" in policy
assert "dhcp6c_ia_status_allows_lease_update" in policy
assert "dhcp6c_ia_resource_status_allows_lease_update" in policy
assert "test_nested_resource_status_requires_success_before_lease_update" in test
assert "test_nested_resource_status_requires_success_before_lease_update();" in test
assert '#include "dhcp6c_reply_status_policy.h"' in client
assert '#include "dhcp6c_reply_status_policy.h"' in test
assert "dhcp6c_reply_status_requires_retry" in reply_status_policy
assert "dhcp6c_reply_status_is_unspecfail" in reply_status_policy
assert "dhcp6c_reply_status_retry_limit" in reply_status_policy
assert "#define DHCP6C_REPLY_STATUS_EXTRA_RETRANSMISSIONS 10L" in reply_status_policy
timer = function_body(client, "static struct dhcp6_timer *client6_timo(void *arg)")
timer_increment = timer.index("ev->timeouts++;")
timer_mrc_check = timer.index("ev->timeouts >= ev->max_retrans_cnt")
timer_first_send = timer.index("client6_send(ev);", timer_mrc_check)
assert timer_increment < timer_mrc_check < timer_first_send

assert "D6_OPT_SOL_MAX_RT" in dhcp_header
assert "D6_OPT_INF_MAX_RT" in dhcp_header
assert "#define D6_OPT_SOL_MAX_RT" in dhcp_header
assert "#define D6_OPT_INF_MAX_RT" in dhcp_header
assert "D6_OPT__MAX" in dhcp_header and "D6_OPT_INF_MAX_RT" in dhcp_header
assert "int64_t sol_max_rt;" in dhcp_header
assert "int64_t inf_max_rt;" in dhcp_header
assert "uint32_t sol_max_rt;" in config_header
assert "uint32_t inf_max_rt;" in config_header
assert "DHCP6C_MAX_RT_MIN_SECONDS       60U" in max_rt_policy
assert "DHCP6C_MAX_RT_DEFAULT_SECONDS   3600U" in max_rt_policy
assert "DHCP6C_MAX_RT_MAX_SECONDS       86400U" in max_rt_policy
assert "dhcp6c_max_rt_value_valid" in max_rt_policy
assert "dhcp6c_max_rt_milliseconds" in max_rt_policy
assert "dhcp6c_max_rt_apply" in max_rt_policy
assert "test_server_override_is_persisted_and_applied_only_to_matching_exchange" in max_rt_test
assert "test_server_override_is_persisted_and_applied_only_to_matching_exchange();" in max_rt_test
assert "dhcp6c_max_rt_message_allowed" in max_rt_policy

assert "struct dhcp6c_max_rt_advertise_state" in max_rt_policy
assert "dhcp6c_max_rt_advertise_reset" in max_rt_policy
assert "dhcp6c_max_rt_advertise_update" in max_rt_policy

assert "DHCP6C_RATE_LIMIT_BURST 20U" in rate_limit_policy
assert "DHCP6C_RATE_LIMIT_REFILL_INTERVAL_MS 1000ULL" in rate_limit_policy
assert "dhcp6c_rate_limit_reset" in rate_limit_policy
assert "dhcp6c_rate_limit_allow" in rate_limit_policy
assert "test_initial_burst_and_refill" in rate_limit_test
assert "test_idle_period_refills_full_burst" in rate_limit_test
assert "test_full_bucket_discards_partial_idle_refill_before_burst" in rate_limit_test
assert "test_full_bucket_discards_partial_idle_refill_before_burst();" in rate_limit_test
assert "test_interfaces_have_independent_buckets" in rate_limit_test
assert "test_clock_rollback_does_not_mint_tokens" in rate_limit_test
assert "DHCPv6 transmit rate-limit policy: PASS" in rate_limit_test
assert '#include "dhcp6c_rate_limit_policy.h"' in config_header
assert "struct dhcp6c_rate_limit_state tx_rate_limit;" in config_header
assert "int rate_limit_pending;" in config_header
rate_send = function_body(client, "void client6_send(struct dhcp6_event *ev)")
rate_timer = function_body(client, "static struct dhcp6_timer *client6_timo(void *arg)")
rate_advert = function_body(client, "static int client6_recvadvert(")
rate_reply = function_body(client, "static int client6_recvreply(")
rate_gate = rate_send.index("dhcp6c_rate_limit_allow")
packet_build = rate_send.index("len = sizeof(struct dhcp6);")
assert rate_gate < packet_build
assert "ev->rate_limit_pending = 1;" in rate_send
assert "dhcp6_timer_set(rate_limit_wait_ms, ev->timer)" in rate_send
assert "monotonic_ms()" in rate_send[rate_gate:packet_build]
pending_gate = rate_timer.index("if (ev->rate_limit_pending)")
timeouts_increment = rate_timer.index("ev->timeouts++")
assert pending_gate < timeouts_increment
assert "client6_send(ev);" in rate_timer[pending_gate:timeouts_increment]
assert "if (!ev->rate_limit_pending)" in rate_timer
assert "if (!ev->rate_limit_pending)" in rate_advert
assert "dhcp6c_rate_limit_pending_after_advert(" in rate_advert
assert "deferred_solicit = ev->rate_limit_pending && ev->state == DHCP6S_SOLICIT;" in rate_advert
assert "dhcp6c_rate_limit_advertise_wait_ms(" in rate_advert
assert rate_advert.index("deferred_solicit =") < rate_advert.index(
    "ev->rate_limit_pending = dhcp6c_rate_limit_pending_after_advert(")
assert "test_deferred_solicit_does_not_extend_advertise_collection_window" in rate_limit_test
assert "test_deferred_solicit_does_not_extend_advertise_collection_window();" in rate_limit_test
assert rate_advert.index("*sp = newserver;") < rate_advert.index(
    "dhcp6c_rate_limit_pending_after_advert(") < rate_advert.index(
    "if (newserver->pref == D6_OPT_PREF_MAX)")
assert "test_accepted_advert_cancels_only_superseded_solicit_retry" in rate_limit_test
assert "test_accepted_advert_cancels_only_superseded_solicit_retry();" in rate_limit_test
assert "dhcp6c_rate_limit_pending_after_valid_reply(" in rate_reply
assert rate_reply.index("if (retry_server_reply)") < rate_reply.index(
    "dhcp6c_rate_limit_pending_after_valid_reply(") < rate_reply.index(
    "ia_status = update_ia(")
assert "test_valid_reply_cancels_deferred_retransmit_before_local_retry" in rate_limit_test
assert "test_valid_reply_cancels_deferred_retransmit_before_local_retry();" in rate_limit_test
assert "test_advertise_max_rt_values_require_consensus" in max_rt_test
assert "test_advertise_max_rt_values_require_consensus();" in max_rt_test
assert "sol_max_rt_advertise;" in config_header
assert "inf_max_rt_advertise;" in config_header
client_start = function_body(client, "int client6_start(struct dhcp6_if *ifp)")
assert "dhcp6c_max_rt_advertise_reset(&ifp->sol_max_rt_advertise);" in client_start
assert "dhcp6c_max_rt_advertise_reset(&ifp->inf_max_rt_advertise);" in client_start
assert "test_max_rt_options_are_restricted_to_valid_message_types" in max_rt_test
assert "test_max_rt_options_are_restricted_to_valid_message_types();" in max_rt_test
recv_body = function_body(client, "static void client6_recv(void)")
sol_apply = recv_body.index("dhcp6c_max_rt_message_allowed(DHCP6C_SOL_MAX_RT_OPTION")
inf_apply = recv_body.index("dhcp6c_max_rt_message_allowed(DHCP6C_INF_MAX_RT_OPTION")
assert "DH6_ADVERTISE, DH6_REPLY" in recv_body[sol_apply:sol_apply + 180]
assert "DH6_ADVERTISE, DH6_REPLY" in recv_body[inf_apply:inf_apply + 180]
assert "dhcp6c_max_rt_advertise_update" in recv_body
assert "if (dh6->dh6_msgtype == DH6_ADVERTISE)" in recv_body
assert "ifp->sol_max_rt_advertise" in recv_body
assert "ifp->inf_max_rt_advertise" in recv_body
assert "ifp->inf_max_rt_advertise" in recv_body
assert "dhcp6c_max_rt_request_option" in max_rt_policy
assert "tests/dhcp6c_max_rt_policy.c" in workflow
assert "test_max_rt_value_range_and_defaults" in max_rt_test
assert "test_only_matching_exchange_requests_max_rt_option" in max_rt_test
assert "DHCPv6 SOL_MAX_RT/INF_MAX_RT negotiation policy: PASS" in max_rt_test
assert '#include "dhcp6c_max_rt_policy.h"' in client
assert '#include "dhcp6c_max_rt_policy.h"' in common
assert '[D6_OPT_SOL_MAX_RT]     = { DHCP6_LISTVAL_NUM, sizeof(uint32_t) }' in common
assert '[D6_OPT_INF_MAX_RT]     = { DHCP6_LISTVAL_NUM, sizeof(uint32_t) }' in common
assert "optinfo->sol_max_rt = -1;" in common
assert "optinfo->inf_max_rt = -1;" in common
assert "dst->sol_max_rt = src->sol_max_rt;" in common
assert "dst->inf_max_rt = src->inf_max_rt;" in common
assert "test_retryable_top_level_reply_status_keeps_transaction" in test
assert "test_retryable_top_level_reply_status_keeps_transaction();" in test
assert "test_no_resource_status_rejects_IA_leases" in test
assert "test_no_resource_status_rejects_IA_leases();" in test
assert "int no_resources_available = 0;" in update_ia
assert "dhcp6c_ia_status_allows_lease_update(siav->val_num16)" in update_ia
preflight_status = update_ia.index("dhcp6c_ia_status_allows_lease_update(siav->val_num16)")
lease_loop = update_ia.index("/* update IA configuration information */")
assert preflight_status < lease_loop
prefix_case = update_ia.index("case DHCP6_LISTVAL_PREFIX6:")
address_case = update_ia.index("case DHCP6_LISTVAL_STATEFULADDR6:")
assert "if (no_resources_available)" in update_ia[prefix_case:prefix_case + 260]
assert "if (no_resources_available)" in update_ia[address_case:address_case + 200]
assert "dhcp6c_ia_timer_values_valid" in test
assert "test_invalid_ia_timer_values_discard_only_that_ia" in test
assert "test_invalid_ia_timer_values_discard_only_that_ia();" in test
assert "if (!dhcp6c_ia_timer_values_valid(" in update_ia
invalid_timer = update_ia.index("if (!dhcp6c_ia_timer_values_valid(")
invalid_timer_skip = update_ia.index("continue;", invalid_timer)
invalid_timer_block = update_ia[invalid_timer:invalid_timer_skip]
assert "discarding %s-%u with invalid T1(%u) > T2(%u)" in invalid_timer_block
assert "first_error" not in invalid_timer_block
assert "get_ia(" not in invalid_timer_block
assert "RFC 8415 Sections 21.4 and 21.22" in update_ia
assert "dhcp6c_ia_first_error(ia_error" in update_ia
assert "first_error = dhcp6c_ia_first_error(first_error, ia_error);" in update_ia
assert "if (ia_error != 0)" in update_ia
assert update_ia.index("if (ia_error != 0)") < update_ia.index("if (ia->ctl == NULL || !pref_isvalid(ia->ctl))")
assert update_ia.index("if (ia_error != 0)") < update_ia.index("dhcp6_timer_set((unsigned long long)t1_delay_seconds * 1000ULL")
assert "return first_error;" in update_ia

# Both DHCPv6 option decoders validate lengths before forming the option-end
# pointer, and reject any truncated trailing header instead of silently
# accepting the packet/suboption list.
assert '#include "dhcp6c_option_bounds_policy.h"' in common
assert '#include "dhcp6c_option_bounds_policy.h"' in client
assert "dhcp6c_option_wire_length_valid" in bounds_policy
assert "DHCPv6 option bounds and NTP suboption policy: PASS" in bounds_test
assert "dhcp6c_datagram_length_fits" in bounds_policy
assert "dhcp6c_option_vbuf_is_unset" in bounds_policy
assert "Singleton option buffer policy" in bounds_test
outer_options = function_body(common, "int dhcp6_get_options(")
nested_options = function_body(common, "static int copyin_option(int type, struct dhcp6opt *p,")
outer_options_compact = "".join(outer_options.split())
for option_buffer in (
        "optinfo->clientID.dv_buf,optinfo->clientID.dv_len",
        "optinfo->serverID.dv_buf,optinfo->serverID.dv_len",
        "optinfo->relaymsg_msg,optinfo->relaymsg_len",
        "optinfo->ifidopt_id,optinfo->ifidopt_len"):
    assert ("dhcp6c_option_vbuf_is_unset(" + option_buffer + ")") in outer_options_compact, (
        "duplicate DHCPv6 singleton vbuf must be rejected before reallocation: " +
        option_buffer)
assert outer_options.count("dhcp6c_option_vbuf_is_unset(") == 4
assert "dhcp6_clear_options(optinfo);" in outer_options

reconf_accept_start = outer_options.index("case D6_OPT_RECONF_ACCEPT:")
reconf_accept_end = outer_options.index("default:", reconf_accept_start)
reconf_accept = outer_options[reconf_accept_start:reconf_accept_end]
assert ("dhcp6c_option_zero_payload_length_valid((size_t)optlen)" in
        "".join(reconf_accept.split()))
assert "Reconfigure Accept has a mandatory zero-length payload" in bounds_test
ntp_parser = function_body(common, "static int dhcp6_get_ntp_server(")
ntp_parser_compact = "".join(ntp_parser.split())
assert "[D6_OPT_NTP_SERVER]     = { 0, 0 }" in common
assert "D6_NTP_SUBOPT_SRV_ADDR" in ntp_parser
assert "D6_NTP_SUBOPT_SRV_MC_ADDR" in ntp_parser
assert "D6_NTP_SUBOPT_SRV_FQDN" in ntp_parser
assert "dhcp6c_ntp_suboption_wire_length_valid(remaining,sublen)" in ntp_parser_compact
assert "dhcp6c_ntp_fqdn_wire_valid((constunsignedchar*)p,sublen)" in ntp_parser_compact
assert "dhcp6c_ntp_fqdn_wire_valid" in bounds_policy
assert "multiple_names" in bounds_test and "idna_alabel" in bounds_test
assert "dhcp6c_ntp_suboption_payload_length_valid(suboption,sublen)" in ntp_parser_compact
assert "dhcp6c_ntp_address_kind_valid(suboption,IN6_IS_ADDR_MULTICAST(&address))" in ntp_parser_compact
assert "dhcp6c_ntp_time_source_claim(suboption,&source_seen)" in ntp_parser_compact
assert "returndhcp6c_ntp_time_source_present(source_seen)?0:-1;" in ntp_parser_compact
assert "dhcp6_get_domain((int)sublen,p,D6_OPT_NTP_SERVER,list)" in ntp_parser_compact
assert "dhcp6_add_listval(list,D6_OPT_NTP_SERVER,DHCP6_LISTVAL_ADDR6,&address,NULL)" in ntp_parser_compact
ntp_case = outer_options.index("case D6_OPT_NTP_SERVER:")
ntp_case_end = outer_options.index("case D6_OPT_SIP_SERVER_A:", ntp_case)
ntp_option_case = "".join(outer_options[ntp_case:ntp_case_end].split())
assert "dhcp6_get_ntp_server(optlen,cp,&optinfo->ad_list)" in ntp_option_case
assert ntp_option_case.index("dhcp6_get_ntp_server(") < ntp_option_case.index("gotomalformed")
assert "D6_OPT_NTP_SERVER" not in outer_options[outer_options.index("case D6_OPT_SIP_SERVER_A:"):outer_options.index("case D6_OPT_IA_PD:")]
assert "DHCPv6 option bounds and NTP suboption policy: PASS" in bounds_test
assert "dhcp6c_ntp_suboption_wire_length_valid" in bounds_policy
assert "dhcp6c_ntp_suboption_payload_length_valid" in bounds_policy
assert "dhcp6c_ntp_address_kind_valid" in bounds_policy
assert "dhcp6c_ntp_time_source_claim" in bounds_policy
assert "dhcp6c_ntp_time_source_present" in bounds_policy

for option_parser in (outer_options, nested_options):
    assert "for (; (char *)p < (char *)ep; p = np)" in option_parser
    assert "for (; p + 1 <= ep; p = np)" not in option_parser
    assert "dhcp6c_option_wire_length_valid(remaining," in option_parser
    assert "np > ep" not in option_parser
    assert option_parser.index("dhcp6c_option_wire_length_valid(remaining,") < option_parser.index("np = (struct dhcp6opt *)(cp + optlen);")
assert "truncated DHCP6 option header" in outer_options
nested_wire_check = nested_options.index("dhcp6c_option_wire_length_valid(remaining,")
nested_switch = nested_options.index("/* check option context & minimum known-option length */")
nested_skip = nested_options.index("goto nextoption;", nested_switch)
assert nested_wire_check < nested_switch < nested_skip

assert "update_status = reestablish_ia(ia);" in update_ia
assert "dhcp6c_ia_operation_error(update_status, errno)" in update_ia
assert "first_error = dhcp6c_ia_first_error(first_error, ia_error);" in update_ia
assert "dhcp6c_ia_reply_reuse_allowed(ia->cleanup_pending)" in get_ia
assert "errno = EBUSY;" in get_ia
update_ia_compact = "".join(update_ia.split())
auth_failure = update_ia_compact.index("if(update_authparam(ia,authparam)){")
auth_cleanup = update_ia_compact.index("cleanup_status=remove_ia(ia);", auth_failure)
auth_status = update_ia_compact.index(
    "dhcp6c_ia_auth_failure_status(-1,auth_errno,cleanup_status,cleanup_errno)",
    auth_cleanup,
)
auth_retry = update_ia_compact.index(
    "first_error=dhcp6c_ia_first_error(first_error,ia_error);", auth_status
)
assert auth_failure < auth_cleanup < auth_status < auth_retry
assert "test_authparam_failure_keeps_reply_retryable" in test
assert "test_authparam_failure_keeps_reply_retryable();" in test
assert "test_invalidated_ia_cleanup_failure_keeps_reply_retryable" in test
invalidated = update_ia.index("if (ia->ctl == NULL || !pref_isvalid(ia->ctl))")
invalid_cleanup = update_ia.index("update_status = remove_ia(ia);", invalidated)
invalid_error = update_ia.index(
    "ia_error = dhcp6c_ia_operation_error(update_status, errno);", invalid_cleanup
)
invalid_retry = update_ia.index(
    "first_error = dhcp6c_ia_first_error(first_error, ia_error);", invalid_error
)
invalid_continue = update_ia.index("continue;", invalid_retry)
assert invalidated < invalid_cleanup < invalid_error < invalid_retry < invalid_continue
assert "return NULL;" in get_ia
assert update_ia.index("if (ia == NULL)") < update_ia.index("dhcp6c_ia_reply_begin(")
assert "ia_error = errno > 0 ? errno : EIO;" in update_ia
assert "dhcp6c_ia_reply_reuse_allowed" in policy
assert "dhcp6c_ia_prefix_cleanup_apply_complete" in policy
assert "test_late_reply_cannot_reuse_ia_during_pending_teardown" in test
assert "test_successful_lease_refresh_cancels_stale_prefix_cleanup" in test
assert "dhcp6c_ia_nobinding_requires_request" in policy
assert "test_nobinding_is_detected_before_ia_suboption_application" in test
assert "siav->lvtype != DHCP6_LISTVAL_NUM16" in update_ia
assert "dhcp6c_ia_status_allows_lease_update(siav->val_num16)" in update_ia
assert "no_resources_available = 1;" in update_ia
assert "siav->val_num16 == D6_OPT_STCODE_NOBINDING" in update_ia
nobinding_preflight = update_ia.index("if (dhcp6c_ia_nobinding_requires_request(")
main_suboption_loop = update_ia.index("/* update IA configuration information */")
first_prefix_update = update_ia.index("update_prefix6(ia, siav")
assert update_ia.index("TAILQ_FOREACH(siav, &iav->sublist, link)") < nobinding_preflight < main_suboption_loop < first_prefix_update
preflight_body = update_ia[nobinding_preflight:main_suboption_loop]
assert "is_renew_or_rebind" in preflight_body
assert "no_binding_found" in preflight_body
assert "update_status = reestablish_ia(ia);" in preflight_body
assert "goto nextia;" in preflight_body
ordinary_suboption_loop = update_ia[main_suboption_loop:]
assert "siav->val_num16 == D6_OPT_STCODE_NOBINDING" not in ordinary_suboption_loop
assert "test_operation_error_is_retryable" in test
assert update_ia.index("update_status = reestablish_ia(ia);") < update_ia.index("goto nextia;", update_ia.index("update_status = reestablish_ia(ia);"))

prepare_event = function_body(ia, "static int prepare_iaevent(struct ia *ia, int dhcpstate)")
renew_prepare = prepare_event.index("if (ia->ctl && iapref_renew(")
event_data_queue = prepare_event.index("TAILQ_INSERT_TAIL(&ev->data_list, evd, link)")
renew_failure_cleanup = prepare_event[renew_prepare:event_data_queue]
assert "free(evd);" in renew_failure_cleanup
assert renew_failure_cleanup.index("free(evd);") < renew_failure_cleanup.index("goto fail;")
assert event_data_queue > renew_prepare

reply = function_body(client, "static int client6_recvreply(struct dhcp6_if *ifp, struct dhcp6_event *ev,")
status_scan = reply.index("TAILQ_FOREACH(lv, &optinfo->stcode_list, link)")
retry_gate = reply.index("if (retry_server_reply)")
apply_begin = reply.index("ia_status = update_ia(")
assert "state != DHCP6S_RELEASE" in reply[status_scan:retry_gate]
assert "dhcp6c_reply_status_requires_retry(lv->val_num16)" in reply[status_scan:retry_gate]
assert "dhcp6c_reply_status_is_unspecfail(lv->val_num16)" in reply[status_scan:retry_gate]
assert "dhcp6c_reply_status_retry_limit(" in reply[retry_gate:apply_begin]
assert "ev->max_retrans_cnt" in reply[retry_gate:apply_begin]
assert "state == DHCP6S_SOLICIT || state == DHCP6S_INFOREQ" in reply[retry_gate:apply_begin]
assert "return -1;" in reply[retry_gate:apply_begin]
assert status_scan < retry_gate < apply_begin
send_body = function_body(client, "void client6_send(struct dhcp6_event *ev)")
assert "dst = G.sa6_allagent->u.sin6;" in send_body
assert "int max_rt_option;" in send_body
remove_evdata = function_body(client, "static void dhcp6_remove_evdata(struct dhcp6_event *ev)")
assert "int max_rt_option;" not in remove_evdata
apply_begin = reply.index("ia_status = update_ia(")
script_begin = reply.index("if (ifp->scriptpath != NULL")
apply_block = reply[apply_begin:script_begin]
assert "ia_status = update_ia(" in apply_block
assert "dhcp6c_ia_retry_required(ia_status)" in apply_block
assert "DHCP6C_SCRIPT_RETRY_DELAY_MS" in apply_block
assert "return -1;" in apply_block
assert "script_status = dhcp6_script(" in reply
assert "uint32_t xid" in client
assert "ntohl(dh6->dh6_xid) & DH6_XIDMASK" in client
assert "client6_recvreply(ifp, ev, &optinfo," in client
assert "serverID, xid" in reply

remove_prefix = function_body(ia, "static int remove_iaprefix(struct iaprefix *sp, int type)")
assert "TAILQ_NEXT(ip, plink)" in remove_prefix
assert "ret = dhcp6c_ia_first_error(" in remove_prefix
assert "ret, errno > 0 ? errno : EIO" in remove_prefix
assert "ifaddrconf(IFADDRCONF_REMOVE, ip->ifconf->ifname" in remove_prefix
assert "test_multiple_pd_cleanup_failures_preserve_first_error" in test
assert "test_missing_pd_interfaces_complete_cleanup" in test
assert "goto retry;" in remove_prefix
assert "dhcp6_timer_add(iapref_timo, sp)" in remove_prefix
assert "dhcp6_timer_set(DHCP6C_IA_CLEANUP_RETRY_DELAY_MS, sp->timer)" in remove_prefix
assert "TAILQ_REMOVE(&sp->u.ifprefix_list, ip, plink);" in remove_prefix

cleanup = function_body(ia, "static int pref_cleanup(struct iactl *iac)")
assert "expiry_callback_pending = sp->expiry_callback_pending;" in cleanup
assert "if (remove_iaprefix(sp, iac->type) != 0)" in cleanup
assert "queue_pd_expiry_callback(iac->iactl_ia, expiry_callback_pending);" in cleanup
assert cleanup.index("if (remove_iaprefix") < cleanup.index("queue_pd_expiry_callback") < cleanup.index("free(iac)")
assert "TAILQ_REMOVE(&iac->iaprefix_head, sp, link)" not in cleanup

remove_ia = function_body(ia, "static int remove_ia(struct ia *ia)")
assert "ia->cleanup_pending = 1;" in remove_ia
assert "if (ia->ctl && pref_cleanup(ia->ctl) != 0)" in remove_ia
assert remove_ia.index("pref_cleanup(ia->ctl)") < remove_ia.index("TAILQ_REMOVE(&iac->iadata, ia, link)")

expiry = function_body(ia, "static struct dhcp6_timer *iapref_timo(void *arg)")
assert "dhcp6c_ia_pd_expiry_callback_latch_required(" in expiry
assert "sp->expiry_callback_pending = 1;" in expiry
assert "expiry_callback_pending = sp->expiry_callback_pending;" in expiry
assert "if (remove_iaprefix(sp, sp->ctl->type) != 0)" in expiry
assert "queue_pd_expiry_callback(ia, expiry_callback_pending);" in expiry
assert "run_pd_expiry_callback_if_pending(ia);" in expiry
assert "ia->cleanup_pending || ia->ctl == NULL || !pref_isvalid(ia->ctl)" in expiry

assert "int addr_owned;" in ia
assert "sp->addr_owned = 1;" in update_prefix
assert "dhcp6c_ia_na_address_needs_remove(sp->addr_owned)" in remove_prefix
assert "DHCP6_DURATION_INFINITE, DHCP6_DURATION_INFINITE, 0)" in add_ifprefix
assert "DHCP6_DURATION_INFINITE, DHCP6_DURATION_INFINITE, 1)" in remove_prefix
socket_body = function_body(socket, "int ifaddrconf(ifaddrconf_cmd_t cmd, const char *ifname, struct in6_addr *addr,")
assert "xioctl(sk, SIOGIFINDEX, &ifr)" not in socket_body
assert "xsocket(" not in socket_body

socket_open = socket_body.index("sk = socket(PF_INET6, SOCK_DGRAM, IPPROTO_UDP);")
socket_open_clear = socket_body.rfind("errno = 0;", 0, socket_open)
socket_open_guard = socket_body.index("if (sk < 0)", socket_open)
socket_open_capture = socket_body.index(
    "socket_errno = udhcp_socket_operation_errno(-1, errno);",
    socket_open_guard,
)
socket_open_log = socket_body.index(
    'bb_perror_msg("can\'t open IPv6 control socket for %s", ifname);',
    socket_open_capture,
)
socket_open_restore = socket_body.index("errno = socket_errno;", socket_open_log)
socket_open_prelog = socket_body.rfind("errno = socket_errno;", socket_open_capture, socket_open_log)
assert socket_open_capture < socket_open_prelog < socket_open_log < socket_open_restore
socket_open_return = socket_body.index("return -1;", socket_open_restore)
socket_open_failure = socket_body[socket_open_guard:socket_open_return]
assert socket_open_clear < socket_open < socket_open_guard < socket_open_capture < \
       socket_open_log < socket_open_restore < socket_open_return
assert "dhcp6c_ia_ifaddr_change_complete" not in socket_open_failure
assert "test_control_socket_open_failure_is_retryable" in test
assert "static const int errors[] = { EMFILE, ENODEV, ENXIO, 0 };" in test

ifindex_call = "ioctl(sk, SIOGIFINDEX, &ifr)"
ifindex_call_pos = socket_body.index(ifindex_call)
ifindex_if_pos = socket_body.rfind("if (", 0, ifindex_call_pos)
ifindex_clear_pos = socket_body.rfind("errno = 0;", 0, ifindex_if_pos)
assert 0 <= ifindex_clear_pos < ifindex_if_pos < ifindex_call_pos
ifindex_lookup = socket_body.index("if (" + ifindex_call + " != 0)")
ifindex_capture = socket_body.index(
    "ifindex_errno = udhcp_socket_operation_errno(-1, errno);",
    ifindex_lookup,
)
ifindex_close = socket_body.index("close(sk);", ifindex_capture)
ifindex_complete = socket_body.index(
    "dhcp6c_ia_ifaddr_change_complete(cmd == IFADDRCONF_ADD,",
    ifindex_close,
)
ifindex_log = socket_body.index(
    'bb_perror_msg("can\'t get interface index for %s", ifname);',
    ifindex_complete,
)
ifindex_restore = socket_body.index("errno = ifindex_errno;", ifindex_log)
ifindex_prelog = socket_body.rfind("errno = ifindex_errno;", ifindex_complete, ifindex_log)
assert ifindex_complete < ifindex_prelog < ifindex_log < ifindex_restore
index_use = socket_body.index("req.ifr6_ifindex = ifr.ifr_ifindex;")
assert ifindex_lookup < ifindex_capture < ifindex_close < ifindex_complete < \
       ifindex_log < ifindex_restore < index_use
assert "ifindex_errno = errno ? errno : EIO;" not in socket_body
assert "dhcp6c_ia_ifaddr_change_complete(cmd == IFADDRCONF_ADD, errno," in socket_body
assert "already_owned" in socket_body
assert "return error == EEXIST && already_owned;" in policy
assert "error == ENODEV || error == ENXIO;" in policy
assert "test_missing_interface_completes_pending_address_removal" in test
assert "test_unowned_ia_na_collision_is_never_claimed_or_removed" in test
assert "if (errno == EEXIST)" not in socket_body

assert "test_failed_address_removal_is_retained_and_retried" in test
assert "test_address_change_absent_and_duplicate_errors" in test
assert "DHCPv6 IA delegated-prefix retry and removal policy: PASS" in test
assert "dhcp6c_ia_shutdown_ready" in policy
assert "dhcp6c_ia_restart_ready" in policy
assert "dhcp6c_ia_client_start_allowed" in policy
assert "test_shutdown_waits_for_ia_cleanup_and_release_events" in test
assert "test_config_reload_waits_for_pending_ia_and_release_cleanup" in test
assert "int shutting_down;" in config_header
assert "int restart_pending;" in config_header
client_start = function_body(client, "int client6_start(struct dhcp6_if *ifp)")
assert "dhcp6c_ia_client_start_allowed(ifp->shutting_down, ifp->restart_pending)" in client_start
assert client_start.index("dhcp6_timer_remove(&ifp->timer)") < client_start.index("dhcp6c_ia_client_start_allowed(") < client_start.index("dhcp6_create_event(ifp, DHCP6S_INIT)")
pending_cleanup = function_body(client, "static int client6_has_pending_ia_cleanup(void)")
assert "TAILQ_FOREACH(iac, &ifp->iaconf_list, link)" in pending_cleanup
assert "if (!TAILQ_EMPTY(&iac->iadata))" in pending_cleanup
shutdown_check = function_body(client, "static void client6_check_shutdown(void)")
assert "dhcp6c_ia_shutdown_ready(client6_has_pending_ia_cleanup(),!TAILQ_EMPTY(&client6_config.event_list))" in "".join(shutdown_check.split())
assert "check_exit(1);" in shutdown_check
assert "int release_pending;" in ia and "int release_started;" in ia
release_setup = function_body(ia, "void release_all_ia(struct dhcp6_if *ifp)")
assert "dhcp6c_ia_release_needs_prepare(" in release_setup
assert "ia->release_started, ia->release_pending, ia->timer != NULL" in release_setup
assert "if (prepare_iaevent(ia, DHCP6S_RELEASE) == 0)" in release_setup
assert "ia->release_pending = 1;" in release_setup
assert "if (ia->timer == NULL)" in release_setup
assert "dhcp6_timer_set(retry_delay, ia->timer);" in release_setup
assert "if (ia->release_started)" in release_setup
release_fail = release_setup.index("ia->release_pending = 1;")
release_cleanup = release_setup.index("if (ia->release_started)")
assert release_fail < release_cleanup
release_inventory = function_body(ia, "int dhcp6c_ia_has_timerless_release_pending(")
assert "dhcp6c_ia_release_timerless_retry_required(" in release_inventory
assert "ia->release_started, ia->release_pending, ia->timer != NULL" in release_inventory
prefix_cleanup_inventory = function_body(ia, "int dhcp6c_ia_has_timerless_prefix_cleanup(")
assert "dhcp6c_ia_prefix_cleanup_timerless_retry_required(" in prefix_cleanup_inventory
assert "sp->cleanup_pending, sp->timer != NULL" in prefix_cleanup_inventory
prefix_cleanup_retry = function_body(ia, "void dhcp6c_ia_retry_timerless_prefix_cleanup(")
prefix_cleanup_retry_compact = " ".join(prefix_cleanup_retry.split())
assert "expiry_callback_pending = sp->expiry_callback_pending;" in prefix_cleanup_retry_compact
assert "remove_iaprefix(sp, ia->ctl->type) == 0" in prefix_cleanup_retry_compact
assert "queue_pd_expiry_callback(" in prefix_cleanup_retry
assert "TAILQ_NEXT(sp, link)" in prefix_cleanup_retry
assert "if (ia->ctl != NULL)" in prefix_cleanup_retry
assert "dhcp6c_ia_prefix_cleanup_retry_required(" in prefix_cleanup_retry
prefix_cleanup_retry_compact = " ".join(prefix_cleanup_retry.split())
assert "ia->cleanup_pending, sp->cleanup_pending, sp->timer != NULL" in prefix_cleanup_retry_compact
assert "pref_isvalid(ia->ctl)" in prefix_cleanup_retry
remove_prefix = function_body(ia, "static int remove_iaprefix(struct iaprefix *sp, int type)")
assert "sp->cleanup_pending = 1;" in remove_prefix
assert "dhcp6_timer_add(iapref_timo, sp)" in remove_prefix
assert "dhcp6c_ia_prefix_cleanup_timerless_retry_required" in policy
assert "dhcp6c_ia_prefix_cleanup_retry_required" in policy
assert "test_prefix_cleanup_retries_without_a_watchdog_timer" in test
assert "test_ia_cleanup_retries_all_remaining_prefixes" in test
free_resources = function_body(client, "static void free_resources(int force)")
assert "if (!force && ev->state == DHCP6S_RELEASE)" in free_resources
restart_check = function_body(client, "static void client6_check_restart(void)")
assert "dhcp6c_ia_restart_ready(client6_has_pending_ia_cleanup(),!TAILQ_EMPTY(&client6_config.event_list))" in "".join(restart_check.split())
assert restart_check.index("ifp->restart_pending = 0;") < restart_check.index("client6_startall(1);")
read_config_reload = function_body(config, "int FAST_FUNC read_config6(const char *file)")
assert "struct ia_conf *iac;" in read_config_reload
assert "TAILQ_FOREACH(iac, &client6_config.dhcp6c_if.iaconf_list, link)" in read_config_reload
assert "errno = EBUSY;" in read_config_reload
assert read_config_reload.index("if (!TAILQ_EMPTY(&iac->iadata))") < read_config_reload.index("cleanup_cflist(") < read_config_reload.index("clear_ifconf(0);")
clear_ifconf_body = function_body(config, "void clear_ifconf(int destroy)")
assert "clear_iaconf(&ifp->iaconf_list);" in clear_ifconf_body
mainloop = function_body(client, "static void client6_mainloop(void)")
assert "client6_take_pending_signals(&signal_events)" in mainloop
assert "signal_events & DHCP6C_SIGNAL_SHUTDOWN" in mainloop
assert "signal_events & DHCP6C_SIGNAL_RESTART" in mainloop
assert mainloop.index("DHCP6C_SIGNAL_SHUTDOWN") < mainloop.index("DHCP6C_SIGNAL_RESTART")
assert "restart_cleanup_started = ifp->restart_pending;" in mainloop
assert "ifp->shutting_down = 1;" in mainloop and "ifp->restart_pending = 0;" in mainloop
assert "if (!restart_cleanup_started)" in mainloop
assert "ifp->restart_pending = 1;" in mainloop
assert "free_resources(0);" in mainloop
assert "dhcp6c_ia_has_timerless_release_pending(ifp)" in mainloop
assert "release_all_ia(ifp);" in mainloop
assert "dhcp6c_ia_has_timerless_prefix_cleanup(ifp)" in mainloop
assert "dhcp6c_ia_retry_timerless_prefix_cleanup(ifp)" in mainloop
assert "ia_retry_deadline_ms" in mainloop
assert "ia_retry_wait" in mainloop
assert "DHCP6C_IA_CLEANUP_RETRY_DELAY_MS" in mainloop
assert "client6_startall(1);" not in mainloop
check_exit = function_body(client, "static void check_exit(int force)")
assert "ifp->shutting_down" in check_exit
assert "dhcp6c_signal_shutdown_pending(&G.pending_signals)" in check_exit
assert "dhcp6c_ia_shutdown_ready(client6_has_pending_ia_cleanup(),!TAILQ_EMPTY(&client6_config.event_list))" in "".join(check_exit.split())
assert client.index("static int client6_has_pending_ia_cleanup(void);") < client.index("static void check_exit(int force)\n{")
assert "test_release_completion_waits_for_pending_kernel_cleanup" in test
assert "bb_got_signal" not in client and "record_signo" not in client
assert mainloop.count("client6_check_restart();") == 3
timer_check = mainloop.index("w = dhcp6_timer_check();")
assert timer_check < mainloop.index("client6_check_shutdown();", timer_check)
assert timer_check < mainloop.index("client6_check_restart();", timer_check)

assert "test_partial_pd_failure_is_retried_without_reapplying_successes" in test
assert "test_first_error_and_retry_gate" in test


# recv_from_to() previously returned the copied buffer length for an oversized
# UDP datagram, so a packet truncated exactly at an option boundary could look
# complete. MSG_TRUNC exposes the original Linux datagram size; reject it before
# computing any packet-end pointer.
receive = function_body(client, "static void client6_recv(void)")
assert "char *a = NULL;" in receive
peer_name_init = receive.index("char *a = NULL;")
option_parse = receive.index("dhcp6_get_options(")
assert receive.count("free(a);") == 2
peer_name_cleanup = receive.rindex("free(a);")
assert peer_name_init < option_parse < peer_name_cleanup
receive_call = receive.index("len = recv_from_to(")
receive_error = receive.index("if (len < 0)")
receive_call_end = receive.index(";", receive_call)
short_check = receive.index("if (len < (ssize_t)sizeof(struct dhcp6))")
datagram_check = receive.index("dhcp6c_datagram_length_fits(")
option_parse = receive.index("dhcp6_get_options(")
assert "MSG_TRUNC" in receive[receive_call:receive_call_end]
assert receive_call < receive_error < short_check < datagram_check < option_parse
assert "(size_t)len, sizeof(G.rbuf)" in receive[datagram_check:option_parse]
assert "return;" in receive[datagram_check:option_parse]

# stop_dhcp6c holds the session lock across the daemon stop. A failed
# kill must not stale callback tokens belonging to a still-live client.
wan6 = read("trunk/user/rc/src/net_wan6.c")
callback_test = read("trunk/user/rc/src/tests/dhcp6c_callback_generation.c")
callback_policy = read("trunk/user/rc/src/dhcp6c_callback_generation_policy.h")
wan_ifname_policy = read("trunk/user/rc/src/wan_ifname_policy.h")
wan_ifname_test = read("trunk/user/rc/src/tests/wan_ifname_policy.c")
start_dhcp6c = function_body(wan6, "static int\nstart_dhcp6c_with_settings(")
assert '#include "wan_ifname_policy.h"' in wan6
ifname_validate = start_dhcp6c.index(
    "ifname_status = wan_ifname_copy(validated_ifname,"
)
ifname_bind = start_dhcp6c.index("wan_ifname = validated_ifname;", ifname_validate)
config_emit = start_dhcp6c.index(
    'fprintf(fp, "interface %s {\\n", wan_ifname);', ifname_bind
)
assert ifname_validate < ifname_bind < config_emit
assert "test_empty_and_invalid_tokens_are_rejected" in wan_ifname_test
assert '"eth0\\nrule"' in wan_ifname_test and '"eth#0"' in wan_ifname_test
assert "token alphabet used by config files" in wan_ifname_policy
stop_dhcp6c = function_body(wan6, "int stop_dhcp6c(void)")
assert "stop_status = kill_services(svcs, 16, 0);" in stop_dhcp6c
assert "stop_status = kill_services(svcs, 3, 1);" not in stop_dhcp6c
stop_call = stop_dhcp6c.index("stop_status = kill_services(svcs, 16, 0);")
generation_advance = stop_dhcp6c.index(
    "dhcp6c_callback_session_advance(session_fd, &generation, &callback_lock_retained)")
generation_guard = stop_dhcp6c.rindex("if (stop_status == 0 &&",
                                     stop_call, generation_advance)
final_unlock = stop_dhcp6c.rindex(
    "unlock_status = dhcp6c_callback_session_unlock_safe(session_fd);")
assert stop_call < generation_guard < generation_advance < final_unlock
assert "test_failed_stop_preserves_waiting_old_callback_generation" in callback_test
assert "test_successful_stop_invalidates_waiting_old_callback_generation" in callback_test
assert "run_stop_fencing_case(EBUSY, 1, 1)" in callback_test
assert "run_stop_fencing_case(0, 0, 2)" in callback_test
assert "dhcp6c_callback_primary_errno(saved_errno, unlock_errno)" in stop_dhcp6c
assert "dhcp6c_callback_session_lock" in callback_policy
assert "#define DHCP6C_CALLBACK_IO_EINTR_RETRIES 8U" in callback_policy
assert "dhcp6c_callback_read_retry_with" in callback_policy
assert "dhcp6c_callback_write_retry_with" in callback_policy
assert "count = dhcp6c_callback_read_retry_with(" in callback_policy
assert "count = dhcp6c_callback_write_retry_with(" in callback_policy
callback_lock = function_body(callback_policy, "dhcp6c_callback_session_lock_with(")
callback_write = function_body(callback_policy, "dhcp6c_callback_session_write_with(")
assert "if (errno == EINTR)" not in callback_lock
assert "if (errno == EINTR)" not in callback_write
assert "test_callback_state_read_eintr_budget_exhaustion" in callback_test
assert "test_callback_state_read_progress_resets_eintr_budget" in callback_test
assert "test_callback_state_write_eintr_budget_exhaustion" in callback_test
assert "test_callback_state_write_progress_resets_eintr_budget" in callback_test
assert "test_callback_io_retry_rejects_invalid_arguments" in callback_test
assert "dhcp6c_callback_read_retry_with(\n\t\tNULL" in callback_test
assert "dhcp6c_callback_write_retry_with(\n\t\tNULL" in callback_test
assert "assert(errno == EINVAL)" in callback_test

# Timer callbacks may free the saved-next node (for example, IA prefix
# cleanup removes sibling retry timers). The iterator must restart from the
# live head after any callback-side list mutation and skip visited/new nodes.
timer_add = function_body(common, "struct dhcp6_timer *dhcp6_timer_add(")
timer_remove = function_body(common, "void dhcp6_timer_remove(")
timer_check = function_body(common, "struct timeval *dhcp6_timer_check(void)")
timer_check_compact = "".join(timer_check.split())
assert '#include "dhcp6c_timer_policy.h"' in common
assert "unsigned int check_generation;" in header
assert "dhcp6c_timer_next_check_generation" in timer_policy
assert "dhcp6c_timer_seen_in_check" in timer_policy
assert "dhcp6c_timer_callback_requires_rescan" in timer_policy
assert "newtimer->check_generation = timer_check_generation;" in timer_add
assert timer_add.index("newtimer->check_generation = timer_check_generation;") < timer_add.index("LIST_INSERT_HEAD(")
assert "++timer_list_generation;" in timer_add
assert "++timer_list_generation;" in timer_remove
assert "timer_check_generation=dhcp6c_timer_next_check_generation(timer_check_generation);" in timer_check_compact
assert "tm->check_generation=0U;" in timer_check_compact
assert "dhcp6c_timer_seen_in_check(tm->check_generation,timer_check_generation)" in timer_check_compact
assert timer_check.index("tm->check_generation = timer_check_generation;") < timer_check.index("callback_result = expire(expire_data);")
rescan = timer_check.index("dhcp6c_timer_callback_requires_rescan(")
restart = timer_check.index("tm = LIST_FIRST(&client6_config.timer_head);", rescan)
continue_after = timer_check.index("continue;", rescan)
advance = timer_check.rindex("tm = LIST_NEXT(tm, link);")
assert rescan < restart < continue_after < advance
assert "tm_next" not in timer_check
assert timer_check.rindex("client6_config.tm_sentinel = ULLONG_MAX;") > timer_check.index("while (tm != NULL)")
assert "assert(dhcp6c_timer_next_check_generation(UINT_MAX) == 1U);" in timer_test
assert "test_callback_removal_restarts_without_revisiting_or_running_new_timer" in timer_test
assert "visited_second == 0" in timer_test and "visited_third == 1" in timer_test
assert "DHCPv6 timer generation and callback invalidation policy: PASS" in timer_test

# Keep the IA timer as the owner of T2/Rebind until the exchange is ready.
ia_timeout = function_body(ia, "static struct dhcp6_timer *ia_timo(void *arg)")
release_retry = ia_timeout.index("if (ia->release_pending)")
release_prepare = ia_timeout.index("if (prepare_iaevent(ia, DHCP6S_RELEASE) != 0)", release_retry)
release_success = ia_timeout.index("ia->release_pending = 0;", release_prepare)
release_cleanup = ia_timeout.index("remove_ia(ia);", release_success)
assert release_retry < release_prepare < release_success < release_cleanup
assert "dhcp6c_ia_release_retry_delay(" in ia_timeout
assert "ia->reply.t2_relative" in ia_timeout
assert "dhcp6c_ia_reply_elapsed_since_apply_ms(" in ia_timeout
assert "dhcp6c_ia_lifetime_remaining(" in ia_timeout
assert "DHCP6C_IA_EVENT_RETRY_DELAY_MS 5000ULL" in policy
assert "dhcp6c_ia_event_timer_action" in policy
assert "case IAS_REBIND:" in ia_timeout
assert "case DHCP6C_IA_EVENT_TIMER_KEEP_T2:" in ia_timeout
assert "case DHCP6C_IA_EVENT_TIMER_RETRY_REBIND:" in ia_timeout
assert "dhcp6_timer_set(DHCP6C_IA_EVENT_RETRY_DELAY_MS, ia->timer);" in ia_timeout
prepared = ia_timeout.index("event_prepared = (prepare_iaevent(ia, dhcpstate) == 0);")
selected = ia_timeout.index("dhcp6c_ia_event_timer_action(", prepared)
removed = ia_timeout.index("dhcp6_timer_remove(&ia->timer);", selected)
assert prepared < selected < removed
renew_case = ia_timeout.index("case IAS_RENEW:")
rebind_case = ia_timeout.index("case IAS_REBIND:")
default_case = ia_timeout.index("default:", rebind_case)
assert renew_case < rebind_case < default_case
assert "dhcp6_timer_remove(&ia->timer);" not in ia_timeout[renew_case:rebind_case]
retry_case = ia_timeout.index("case DHCP6C_IA_EVENT_TIMER_RETRY_REBIND:")
remove_case = ia_timeout.index("case DHCP6C_IA_EVENT_TIMER_REMOVE_REBIND:")
assert retry_case < remove_case
assert "dhcp6_timer_set(DHCP6C_IA_EVENT_RETRY_DELAY_MS, ia->timer);" in ia_timeout[retry_case:remove_case]
assert "if (ia->timer)" in ia_timeout[default_case:]
assert "test_ia_event_timer_is_retained_until_rebind_is_ready" in test
assert "DHCP6C_IA_EVENT_TIMER_RETRY_REBIND" in test

assert "dhcp6c_ia_release_retry_delay" in policy
assert "dhcp6c_ia_release_needs_prepare" in policy
assert "test_release_preparation_failure_retries_before_local_cleanup" in test
assert "dhcp6c_ia_release_retry_delay(release_pending, 1) == 5000ULL" in test

# NoBinding starts a bounded REQUEST exchange. Keep an IA watchdog beyond
# all MRC=10 retransmission intervals so server silence cannot orphan the IA.
ia_timeout = function_body(ia, "static struct dhcp6_timer *ia_timo(void *arg)")
reestablish = function_body(ia, "static int reestablish_ia(struct ia *ia)")
update_ia_body = function_body(ia, "int update_ia(struct dhcp6_list *iahead")
assert "typedef enum {IAS_ACTIVE, IAS_RENEW, IAS_REBIND, IAS_REQUEST}" in ia
assert "DHCP6C_IA_REQUEST_RETRY_DELAY_MS 240000ULL" in policy
assert "dhcp6c_ia_request_retry_delay" in policy
assert "dhcp6c_ia_request_start_allowed" in policy
assert "dhcp6c_ia_request_nobinding_is_duplicate" in policy
assert "prepare_iaevent(ia, DHCP6S_REQUEST)" in ia_timeout
assert "dhcp6_timer_set(request_delay, ia->timer);" in ia_timeout
watchdog_start = reestablish.index("if (ia->timer == NULL)")
watchdog_add = reestablish.index("ia->timer = dhcp6_timer_add(ia_timo, ia);", watchdog_start)
watchdog_gate = reestablish.index(
    "if (!dhcp6c_ia_request_start_allowed(ia->timer != NULL))", watchdog_add
)
request_state = reestablish.index("ia->state = IAS_REQUEST;", watchdog_gate)
request_prepared = reestablish.index("ret = prepare_iaevent(ia, DHCP6S_REQUEST);", request_state)
delay_select = reestablish.index(
    "request_delay = dhcp6c_ia_request_retry_delay(ret == 0,", request_prepared
)
watchdog_set = reestablish.index("dhcp6_timer_set(request_delay, ia->timer);", delay_select)
assert watchdog_start < watchdog_add < watchdog_gate < request_state < request_prepared < delay_select < watchdog_set
assert "errno = ENOMEM;" in reestablish[watchdog_gate:request_state]
assert "test_nobinding_request_requires_watchdog_before_state_transition" in test
assert "test_nobinding_request_requires_watchdog_before_state_transition();" in test
assert "dhcp6_timer_remove(&ia->timer);" not in reestablish
assert "return ret;" in reestablish[watchdog_set:]
assert "dhcp6c_ia_request_nobinding_is_duplicate(" in update_ia_body
assert update_ia_body.index("dhcp6c_ia_request_nobinding_is_duplicate(") < update_ia_body.index("dhcp6c_ia_nobinding_requires_request(")
assert "dhcp6_timer_set(dhcp6c_ia_request_retry_delay(1, 1)," in update_ia_body
assert "case IAS_REQUEST:" in ia
assert 'return "REQUEST";' in ia
assert "test_nobinding_request_has_a_bounded_retry_watchdog" in test
assert "dhcp6c_ia_request_retry_delay(1, 1) == 240000ULL" in test

# Fatal select errors must stop new IA acquisition and drain local
# address/prefix cleanup while the broken socket is no longer polled.
# DHCPv6 must not continue with a wildcard socket if interface binding fails:
# a global-unicast server response/Request could otherwise use another WAN.
client_main = function_body(client, "int dhcp6c_main(int argc UNUSED_PARAM, char **argv)")
bind_setup = client_main.index("if (setsockopt_bindtodevice(csock, client6_config.dhcp6c_if.ifname) < 0)")
bind_failure = client_main.index(
    'bb_error_msg_and_die("refusing to start DHCPv6 without interface-bound socket");',
    bind_setup)
multicast_setup = client_main.index(
    "if (setsockopt_1(csock, IPPROTO_IPV6, IPV6_MULTICAST_LOOP) < 0)")
pid_publication = client_main.index("write_pidfile(G.pid_file);")
start_exchange = client_main.index("client6_startall(0);")
assert bind_setup < bind_failure < multicast_setup < pid_publication < start_exchange
assert "setsockopt_bindtodevice(csock, client6_config.dhcp6c_if.ifname);" not in client_main

# The DHCPv6 receive path rejects packets without the ancillary interface index.
# Packet-info setup is therefore a mandatory socket precondition, unlike the
# generic libbb best-effort helper.
assert '#include "dhcp6c_pktinfo_policy.h"' in socket
assert "dhcp6c_pktinfo_enable" in pktinfo_policy
assert "errno = EINVAL;" in pktinfo_policy
assert "errno = saved_errno;" in pktinfo_policy
assert "errno = last_errno;" in pktinfo_policy
pktinfo_setup = function_body(socket, "static int require_ipv6_pktinfo(int sock)")
assert "IPV6_RECVPKTINFO" in pktinfo_setup
assert "IPV6_PKTINFO" in pktinfo_setup
assert "IPV6_2292PKTINFO" in pktinfo_setup
assert "dhcp6c_pktinfo_enable(set_ipv6_pktinfo_option, &sock" in pktinfo_setup
socket_init = function_body(socket, "int sock6_init(")
assert "socket_want_pktinfo(sock)" not in socket_init
assert "if (require_ipv6_pktinfo(sock) < 0)" in socket_init
assert socket_init.index("require_ipv6_pktinfo(sock)") < socket_init.index("xbind(")
assert "test_primary_option_success" in pktinfo_test
assert "test_legacy_fallback_success" in pktinfo_test
assert "test_failure_preserves_last_option_error" in pktinfo_test
assert "test_unavailable_options_fail_closed" in pktinfo_test
assert "test_duplicate_option_is_not_retried" in pktinfo_test
assert "test_errno_less_failure_is_normalized" in pktinfo_test
assert "test_missing_setter_is_rejected" in pktinfo_test
assert "DHCPv6 required packet-info socket policy: PASS" in pktinfo_test

# The shared recv_from_to() helper must reject undersized/out-of-range packet
# info control records before it copies addresses or a DHCPv6 scope/interface.
recv_from_to = function_body(udp_io, "ssize_t FAST_FUNC\nrecv_from_to(")
assert '#include "udp_io_pktinfo_policy.h"' in udp_io
assert "memset(&u, 0, sizeof(u));" in recv_from_to
assert "udp_io_pktinfo_control_complete(msg.msg_flags)" in recv_from_to
truncation_check = recv_from_to.index("udp_io_pktinfo_control_complete(msg.msg_flags)")
first_cmsg = recv_from_to.index("CMSG_FIRSTHDR(&msg)")
assert truncation_check < first_cmsg
assert "test_control_truncation_is_rejected_but_payload_truncation_is_separate" in udp_pktinfo_test
assert recv_from_to.count("udp_io_pktinfo_cmsg_payload_fits(") == 2
v4_check = recv_from_to.index("udp_io_pktinfo_cmsg_payload_fits(")
v4_copy = recv_from_to.index("memcpy(&to4->sin_addr", v4_check)
v6_check = recv_from_to.index("udp_io_pktinfo_cmsg_payload_fits(", v4_copy)
v6_copy = recv_from_to.index("memcpy(&to6->sin6_addr", v6_check)
v6_ifindex = recv_from_to.index("move_from_unaligned_int(to6->sin6_scope_id", v6_copy)
assert v4_check < v4_copy < v6_check < v6_copy < v6_ifindex
udp_policy_body = function_body(
    udp_pktinfo_policy, "udp_io_pktinfo_cmsg_payload_fits(")
assert "control_offset > control_length" in udp_policy_body
assert "cmsg_length < CMSG_LEN(payload_length)" in udp_policy_body
assert "cmsg_length > remaining" in udp_policy_body
assert "errno = EMSGSIZE;" in udp_policy_body
for marker in (
    "test_complete_ipv6_packet_info_payload_is_accepted",
    "test_complete_ipv4_packet_info_payload_is_accepted_after_prior_control_data",
    "test_short_packet_info_payload_is_rejected_before_copy",
    "test_control_record_past_returned_length_is_rejected",
    "test_control_offset_past_returned_length_is_rejected",
    "test_overreported_control_record_is_rejected",
):
    assert marker in udp_pktinfo_test, marker
assert "libbb packet-info ancillary bounds regression" in workflow
assert "libbb packet-info ancillary bounds regression" in xy_workflow
assert "tests/dhcp6c_pktinfo_policy.c" in workflow
assert BASE + "dhcp6c_pktinfo_policy.h" in xy_workflow

client_mainloop = function_body(client, "static void client6_mainloop(void)")
client_exit = function_body(client, "static void check_exit(int force)")
assert "static int client6_select_failed;" in client
assert "dhcp6c_ia_select_failure_requires_shutdown(" in client_mainloop
assert "client6_select_failed = 1;" in client_mainloop
assert "bb_perror_msg_and_die(\"select\")" not in client_mainloop
assert "bb_perror_msg(\"select\");" in client_mainloop
client_mainloop_compact = "".join(client_mainloop.split())
assert "intcleanup_started=ifp->shutting_down||ifp->restart_pending;" in client_mainloop_compact
assert "ifp->shutting_down = 1;" in client_mainloop
assert "ifp->restart_pending = 0;" in client_mainloop
assert "if (!cleanup_started)" in client_mainloop
assert "free_resources(0);" in client_mainloop
assert "if (client6_select_failed)" in client_mainloop
assert "select(0, NULL, NULL, NULL, w)" in client_mainloop
assert "sleep(1);" in client_mainloop
assert "exit(client6_select_failed ? 1 : 0);" in client_exit
# The WIDE-derived client also builds an fd_set directly; guard csock
# before FD_SET and route an invalid descriptor through fatal-select cleanup.
select_fd = function_body(
    select_fd_policy, "static inline int udhcp_select_fd_fits_set(")
assert "fd >= 0 && fd_set_size > 0 && fd < fd_set_size" in select_fd
client_loop = function_body(client, "static void client6_mainloop(void)")
assert '#include "udhcp_select_fd_policy.h"' in client
assert client_loop.index(
    "udhcp_select_fd_fits_set(csock, FD_SETSIZE)") < client_loop.index(
    "FD_SET(csock, &r)")
assert "errno = EOVERFLOW;" in client_loop
assert "ret = -1;" in client_loop
assert "dhcp6c_ia_select_failure_requires_shutdown(" in client_loop

select_failure_policy = function_body(
    policy, "dhcp6c_ia_select_failure_requires_shutdown(")
assert "select_result < 0 && !interrupted" in select_failure_policy
assert "dhcp6c_ia_select_failure_requires_shutdown(-1, 0)" in test
assert "dhcp6c_ia_select_failure_requires_shutdown(-1, 1)" in test
assert "dhcp6c_ia_select_failure_requires_shutdown(0, 0)" in test
assert "dhcp6c_ia_select_failure_requires_shutdown(1, 0)" in test

required_paths = (
    ".github/workflows/dhcp6c-ia-publication-stability.yml",
    "scripts/check_dhcp6c_ia_publication.py",
    BASE + "dhcp6c_ia.c",
    BASE + "dhcp6c_script.c",
    BASE + "dhcp6c.c",
    BASE + "udhcp_select_fd_policy.h",
    BASE + "signalpipe.c",
    BASE + "dhcp6c_socket.c",
    BASE + "dhcp6c_pktinfo_policy.h",
    BASE + "tests/dhcp6c_pktinfo_policy.c",
    "trunk/user/busybox/busybox-1.24.x/libbb/udp_io.c",
    "trunk/user/busybox/busybox-1.24.x/libbb/udp_io_pktinfo_policy.h",
    "trunk/user/busybox/busybox-1.24.x/libbb/tests/udp_io_pktinfo_policy.c",
    BASE + "dhcp6c.h",
    BASE + "dhcp6c_config.h",
    BASE + "dhcp6c_ia_policy.h",
    BASE + "tests/dhcp6c_ia_publication_policy.c",
    BASE + "dhcp6c_config.c",
    BASE + "dhcp6c_iaid_policy.h",
    BASE + "tests/dhcp6c_iaid_policy.c",
    BASE + "dhcp6c_pd_sla_policy.h",
    BASE + "tests/dhcp6c_pd_sla_policy.c",
    BASE + "dhcp6c_config_cleanup_policy.h",
    BASE + "tests/dhcp6c_config_cleanup_policy.c",
    BASE + "dhcp6c_common.c",
    BASE + "dhcp6.h",
    BASE + "dhcp6c_max_rt_policy.h",
    BASE + "dhcp6c_rate_limit_policy.h",
    BASE + "tests/dhcp6c_rate_limit_policy.c",
    BASE + "tests/dhcp6c_max_rt_policy.c",
    BASE + "dhcp6c_timer_policy.h",
    BASE + "tests/dhcp6c_timer_traversal_policy.c",
    BASE + "dhcp6c_option_bounds_policy.h",
    BASE + "tests/dhcp6c_option_bounds_policy.c",
    "trunk/user/rc/src/net_wan6.c",
    "trunk/user/rc/src/dhcp6c_callback_generation_policy.h",
    "trunk/user/rc/src/tests/dhcp6c_callback_generation.c",
    "trunk/user/rc/src/wan_ifname_policy.h",
    "trunk/user/rc/src/tests/wan_ifname_policy.c",
)
filters = workflow.split("jobs:", 1)[0]
push, pull = filters.split("  pull_request:", 1)
for path in required_paths:
    quoted = '"' + path + '"'
    assert push.count(quoted) == 1, "push filter missing/duplicate: " + path
    assert pull.count(quoted) == 1, "pull_request filter missing/duplicate: " + path

xy_push = xy_workflow.split("jobs:", 1)[0].split("  pull_request:", 1)[0]
for path in (BASE + "dhcp6c_config_cleanup_policy.h",
             BASE + "tests/dhcp6c_config_cleanup_policy.c",
             "trunk/user/busybox/busybox-1.24.x/libbb/udp_io.c",
             "trunk/user/busybox/busybox-1.24.x/libbb/udp_io_pktinfo_policy.h",
             "trunk/user/busybox/busybox-1.24.x/libbb/tests/udp_io_pktinfo_policy.c"):
    quoted = '"' + path + '"'
    assert xy_push.count(quoted) == 1, "XY-C1 push filter missing/duplicate: " + path

# An expected-benign interface-index failure (for example, removing an
# address from an interface that has already disappeared) is a completed
# operation. Do not leak the ioctl errno after converting it to success.
socket_compact = "".join(socket_body.split())
ifindex_complete_success = socket_compact.index(
    "if(dhcp6c_ia_ifaddr_change_complete(cmd==IFADDRCONF_ADD,"
    "ifindex_errno,already_owned)){"
)
ifindex_success_reset = socket_compact.index("errno=0;return0;", ifindex_complete_success)
ifindex_error_log = socket_compact.index(
    'bb_perror_msg("can\'tgetinterfaceindexfor%s",ifname);',
    ifindex_success_reset,
)
# All offsets in this ordering check must use the same compacted source.
ifindex_close_compact = socket_compact.rindex(
    "close(sk);", 0, ifindex_complete_success
)
assert (
    ifindex_close_compact < ifindex_complete_success
    < ifindex_success_reset < ifindex_error_log
)

# All successful ifaddrconf operations share the close path. close() errors
# remain non-fatal as before, but must not leave errno on a successful return.
success_exit = socket_compact.index("out:close(sk);errno=0;return0;")
assert success_exit > socket_compact.index("free(a);")
assert "return0;" in socket_compact[success_exit:]

# ifaddrconf() only accepts ADD/REMOVE. An invalid enum must report EINVAL
# rather than leaking an unrelated errno from the caller.
command_switch = socket_compact.index("switch(cmd){")
invalid_command = socket_compact.index("default:errno=EINVAL;return-1;", command_switch)
socket_open = socket_compact.index("errno=0;sk=socket(PF_INET6", invalid_command)
assert command_switch < invalid_command < socket_open


# Natural IA_PD prefix expiry must reconcile automatic LAN address state.
assert "int expiry_callback_pending;" in ia
assert "int pd_expiry_callback_pending;" in ia
assert "struct dhcp6_timer *pd_expiry_timer;" in ia
assert "dhcp6c_ia_pd_expiry_callback_required" in policy
assert "dhcp6c_ia_pd_expiry_callback_latch_required" in policy
assert "dhcp6c_ia_pd_expiry_callback_promote" in policy
assert "dhcp6c_ia_pd_expiry_retry_required" in policy
assert "test_pd_expiry_notification_survives_prefix_delete_retry" in test
assert "dhcp6c_ia_pd_callback_failure_errno" in policy
pd_expiry_callback = function_body(ia, "static int run_pd_expiry_callback(struct ia *ia)")
assert "fill_envp_client6_event(\"LAN_PD_EXPIRE\", ia->ifp->ifname)" in pd_expiry_callback
assert "dhcp6_script(ia->ifp->scriptpath, envp)" in pd_expiry_callback
assert "errno = dhcp6c_ia_pd_callback_failure_errno(status, errno);" in pd_expiry_callback
assert "ia->ifp->scriptpath == NULL" in pd_expiry_callback
assert "ia->ifp->scriptpath[0] == '\\0'" in pd_expiry_callback
schedule_pd_expiry = function_body(ia, "static void schedule_pd_expiry_callback(struct ia *ia)")
assert "dhcp6_timer_add(pd_expiry_timo, ia)" in schedule_pd_expiry
assert "DHCP6C_IA_CLEANUP_RETRY_DELAY_MS" in schedule_pd_expiry
queue_pd_expiry = function_body(ia, "static void queue_pd_expiry_callback(")
assert "dhcp6c_ia_pd_expiry_callback_promote(prefix_expiry_pending, 1)" in queue_pd_expiry
assert "dhcp6c_ia_pd_expiry_callback_required(" in queue_pd_expiry
assert "ia->pd_expiry_callback_pending = 1;" in queue_pd_expiry
run_pd_expiry = function_body(ia, "static void run_pd_expiry_callback_if_pending(")
assert "if (!ia->pd_expiry_callback_pending || ia->pd_expiry_timer != NULL)" in run_pd_expiry
assert run_pd_expiry.index("if (!ia->pd_expiry_callback_pending || ia->pd_expiry_timer != NULL)") < run_pd_expiry.index("run_pd_expiry_callback(ia)")
assert "schedule_pd_expiry_callback(ia);" in run_pd_expiry
pd_expiry_timer = function_body(ia, "static struct dhcp6_timer *pd_expiry_timo(void *arg)")
assert "dhcp6_timer_remove(&ia->pd_expiry_timer)" in pd_expiry_timer
assert "run_pd_expiry_callback_if_pending(ia)" in pd_expiry_timer
assert "if (ia->pd_expiry_callback_pending)" in pd_expiry_timer
remove_ia_expiry = function_body(ia, "static int remove_ia(struct ia *ia)")
cleanup_done = remove_ia_expiry.index("pref_cleanup(ia->ctl)")
expiry_gate = remove_ia_expiry.index("if (ia->pd_expiry_callback_pending)")
free_ia = remove_ia_expiry.index("TAILQ_REMOVE(&iac->iadata, ia, link)")
assert cleanup_done < expiry_gate < free_ia
assert "if (ia->pd_expiry_timer != NULL)\n\t\t\treturn -1;" in remove_ia_expiry
prefix_timeout = function_body(ia, "static struct dhcp6_timer *iapref_timo(void *arg)")
expiry_latch = prefix_timeout.index(
    "dhcp6c_ia_pd_expiry_callback_latch_required("
)
expiry_marker = prefix_timeout.index("sp->expiry_callback_pending = 1;", expiry_latch)
prefix_timeout_compact = " ".join(prefix_timeout.split())
expiry_capture = prefix_timeout_compact.index(
    "expiry_callback_pending = sp->expiry_callback_pending;"
)
remove_prefix = prefix_timeout.index("remove_iaprefix(sp, sp->ctl->type)")
expiry_queue = prefix_timeout.index(
    "queue_pd_expiry_callback(ia, expiry_callback_pending)", remove_prefix
)
expiry_publish = prefix_timeout.index(
    "run_pd_expiry_callback_if_pending(ia)", expiry_queue
)
assert expiry_latch < expiry_marker < expiry_capture < remove_prefix < expiry_queue < expiry_publish
assert "ia->conf->type == D6_OPT_IA_PD" in prefix_timeout
assert "pd_expiry_callback_pending" in ia[ia.index("struct ia {"):ia.index("struct iactl {")]
timerless_scan = function_body(ia, "int dhcp6c_ia_has_timerless_prefix_cleanup(struct dhcp6_if *ifp)")
timerless_retry = function_body(ia, "void dhcp6c_ia_retry_timerless_prefix_cleanup(struct dhcp6_if *ifp)")
assert "dhcp6c_ia_pd_expiry_retry_required" in timerless_scan
assert "run_pd_expiry_callback_if_pending(ia)" in timerless_retry
assert "schedule_pd_expiry_callback(ia);" in run_pd_expiry
event_builder = function_body(script_runner, "char **fill_envp_client6_event(")
assert 'xasprintf("REASON=%s", reason)' in event_builder
assert 'xasprintf("interface=%s", ifname)' in event_builder
assert "dhcp6c_script_env_publish(envp, putenv, client6_unsetenv)" in event_builder
assert "for (curr = envp; *curr != NULL; ++curr)" in event_builder
wan6_callback = function_body(wan6_source, "int dhcp6c_main(int argc, char **argv)")
assert 'strcmp(callback_reason, "LAN_PD_EXPIRE") == 0' in wan6_callback
assert "dns6_auto = (callback_reason != NULL" in wan6_callback
assert "if (dns6_auto)" in wan6_callback
assert "lan6_auto = callback_snapshot.lan6_auto;" in wan6_callback
assert "fill_envp_client6_event(const char *reason, const char *ifname);" in header
assert "test_only_configured_ia_pd_expiry_requests_lan_reconciliation" in test
no_script_guard = pd_expiry_callback.index("if (ia->ifp->scriptpath == NULL ||")
no_script_return = pd_expiry_callback.index("return 0;", no_script_guard)
event_build = pd_expiry_callback.index("fill_envp_client6_event(")
assert no_script_guard < no_script_return < event_build
assert "ia->ifp->scriptpath != NULL" in prefix_timeout
assert "ia->ifp->scriptpath[0] !=" in prefix_timeout
assert "test_pd_expiry_callback_without_timer_is_retried_by_event_loop" in test

print("DHCPv6 IA, required packet-info and config-cleanup source contracts: PASS")
