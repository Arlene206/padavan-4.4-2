#!/usr/bin/env python3
import re
from pathlib import Path

ROOT = Path("trunk/user/802.1x/src")
ELOOP = (ROOT / "eloop.c").read_text()
HEADER = (ROOT / "eloop.h").read_text()
RTO = (ROOT / "rtdot1x.c").read_text()
CONFIG = (ROOT / "config.c").read_text()
AUTH_STARTUP = (ROOT / "auth_startup_handshake.h").read_text()
AUTH_CONFIG_RELOAD = (ROOT / "auth_config_reload_policy.h").read_text()
AUTH_CONFIG_RELOAD_TEST = (ROOT / "tests/auth_config_reload_policy.c").read_text()
AUTH_STARTUP_TEST = (ROOT / "tests/auth_startup_handshake.c").read_text()
TEST = (ROOT / "tests/eloop_signal_safety.c").read_text()
RADIUS_CLIENT = (ROOT / "radius_client.c").read_text()
RADIUS_SWITCH_POLICY = (ROOT / "radius_client_server_switch_policy.h").read_text()
RADIUS_SWITCH_TEST = (ROOT / "tests/radius_client_server_switch_policy.c").read_text()
RADIUS_RESPONSE_POLICY = (ROOT / "radius_client_response_policy.h").read_text()
RADIUS_RESPONSE_TEST = (ROOT / "tests/radius_client_response_policy.c").read_text()
RADIUS_SOCKET_POLICY = (ROOT / "radius_client_response_socket_policy.h").read_text()
RADIUS_SOCKET_TEST = (ROOT / "tests/radius_client_response_socket_policy.c").read_text()
RADIUS_STATION_POLICY = (ROOT / "radius_client_station_id_policy.h").read_text()
RADIUS_STATION_TEST = (ROOT / "tests/radius_client_station_id_policy.c").read_text()
STA_INFO = (ROOT / "sta_info.c").read_text()
STA_INFO_HEADER = (ROOT / "sta_info.h").read_text()
RADIUS = (ROOT / "radius.c").read_text()
IEEE802_1X = (ROOT / "ieee802_1x.c").read_text()
RADIUS_AUTH_POLICY = (ROOT / "radius_message_authenticator_policy.h").read_text()
RADIUS_AUTH_TEST = (ROOT / "tests/radius_message_authenticator_policy.c").read_text()
RADIUS_MS_POLICY = (ROOT / "radius_ms_attr_policy.h").read_text()
RADIUS_MS_TEST = (ROOT / "tests/radius_ms_attr_bounds.c").read_text()
RADIUS_MPPE_DECRYPT_POLICY = (ROOT / "radius_ms_mppe_decrypt_policy.h").read_text()
RADIUS_MPPE_DECRYPT_TEST = (ROOT / "tests/radius_ms_mppe_decrypt_policy.c").read_text()
MPPE_LIFECYCLE = (ROOT / "radius_mppe_keys_lifecycle.h").read_text()
MPPE_LIFECYCLE_TEST = (ROOT / "tests/radius_mppe_keys_lifecycle.c").read_text()
RADIUS_ATTR_POLICY = (ROOT / "radius_attr_bounds_policy.h").read_text()
RADIUS_ATTR_TEST = (ROOT / "tests/radius_attr_bounds.c").read_text()
RADIUS_FINISH_POLICY = (ROOT / "radius_message_finish_policy.h").read_text()
RADIUS_FINISH_TEST = (ROOT / "tests/radius_message_finish_policy.c").read_text()
RADIUS_BUFFER_POLICY = (ROOT / "radius_buffer_rebase_policy.h").read_text()
RADIUS_BUFFER_TEST = (ROOT / "tests/radius_buffer_rebase_policy.c").read_text()
RADIUS_POLICY = (ROOT / "radius_client_packet_debug_policy.h").read_text()
RADIUS_TEST = (ROOT / "tests/radius_client_debug_bounds.c").read_text()
RADIUS_RETRY_POLICY = (ROOT / "radius_client_retry_timer_policy.h").read_text()
RADIUS_RETRY_TEST = (ROOT / "tests/radius_client_retry_timer_policy.c").read_text()
RADIUS_PRIMARY_POLICY = (ROOT / "radius_client_primary_retry_policy.h").read_text()
RADIUS_PRIMARY_TEST = (ROOT / "tests/radius_client_primary_retry_policy.c").read_text()
RADIUS_HEADER = (ROOT / "radius_client.h").read_text()
TIMEOUT_POLICY = (ROOT / "eloop_timeout_policy.h").read_text()
FRAME_POLICY = (ROOT / "rtdot1x_frame_bounds_policy.h").read_text()
FRAME_TEST = (ROOT / "tests/rtdot1x_frame_bounds.c").read_text()
WORKFLOW = Path(".github/workflows/rtdot1x-eloop-safety.yml").read_text()


def body(source, marker):
    start = source.find(marker)
    assert start >= 0, f"missing source marker: {marker}"
    brace = source.find("{", start + len(marker))
    assert brace >= 0, f"missing body: {marker}"
    depth = 0
    for pos in range(brace, len(source)):
        if source[pos] == "{":
            depth += 1
        elif source[pos] == "}":
            depth -= 1
            if depth == 0:
                return source[brace + 1:pos]
    raise AssertionError(f"unterminated body: {marker}")


CONFIG_RADIUS_ADDR = body(CONFIG, "Config_read_radius_addr(")
assert "if (addr == 0)" in CONFIG_RADIUS_ADDR
assert "errno = EINVAL;" in CONFIG_RADIUS_ADDR
assert "if (errno == 0)" in CONFIG_RADIUS_ADDR
assert "errno = ENOMEM;" in CONFIG_RADIUS_ADDR
QUERY_CONFIG = body(CONFIG, "BOOLEAN Query_config_from_driver(")
assert "auth_startup_radius_entry_status(" in AUTH_STARTUP
assert "test_driver_radius_address_rejects_empty_and_preserves_allocation_errors" in AUTH_STARTUP_TEST
assert "auth_startup_radius_entry_status(0, 0, 0) ==" in AUTH_STARTUP_TEST
assert "AUTH_STARTUP_RADIUS_ENTRY_SKIP" in AUTH_STARTUP_TEST
assert QUERY_CONFIG.count("auth_startup_radius_entry_status(") == 2
radius_call = QUERY_CONFIG.index("Config_read_radius_addr(")
multi_start = QUERY_CONFIG.rfind("#ifdef MULTIPLE_RADIUS", 0, radius_call)
assert multi_start >= 0, "missing MULTIPLE_RADIUS RADIUS-server branch"
preprocessor_depth = 0
multi_else = -1
single_end = -1
directive_offset = 0
for directive_line in QUERY_CONFIG[multi_start:].splitlines(keepends=True):
    stripped = directive_line.lstrip()
    if stripped.startswith("#"):
        directive_words = stripped[1:].strip().split()
        command = directive_words[0] if directive_words else ""
        if command in ("ifdef", "ifndef", "if"):
            preprocessor_depth += 1
        elif command == "else" and preprocessor_depth == 1 and multi_else < 0:
            multi_else = multi_start + directive_offset
        elif command == "endif":
            preprocessor_depth -= 1
            if preprocessor_depth == 0:
                single_end = multi_start + directive_offset
                break
    directive_offset += len(directive_line)
assert multi_else > multi_start and single_end > multi_else, (
    "unterminated MULTIPLE_RADIUS server-entry branches"
)
multi_radius = QUERY_CONFIG[multi_start:multi_else]
single_radius = QUERY_CONFIG[multi_else:single_end]
for branch_name, branch_source, selected_server in (
    ("MULTIPLE_RADIUS", multi_radius, "conf->mbss_auth_server[i]"),
    ("single RADIUS", single_radius, "conf->auth_server"),
):
    append_at = branch_source.index("Config_read_radius_addr(")
    status_at = branch_source.index("auth_startup_radius_entry_status(", append_at)
    invalid_at = branch_source.index("if (radius_addr_status == AUTH_STARTUP_RADIUS_ENTRY_SKIP)", status_at)
    skip_at = branch_source.index("continue;", invalid_at)
    allocation_at = branch_source.index("if (radius_addr_status != 0)", skip_at)
    server_fields_at = branch_source.index(selected_server + "->", allocation_at)
    assert append_at < status_at < invalid_at < skip_at < allocation_at < server_fields_at, (
        branch_name + ": invalid address must skip before current-server dereference"
    )
    assert "free(buf);" in branch_source[allocation_at:server_fields_at]

ADD_ATTR_DIAGNOSTICS = body(RADIUS, "struct radius_attr_hdr *Radius_msg_add_attr(")
assert "invalid attribute data length or pointer" in ADD_ATTR_DIAGNOSTICS
assert "message exceeds RADIUS wire length limit" in ADD_ATTR_DIAGNOSTICS
assert r"\\n" not in ADD_ATTR_DIAGNOSTICS
PARSE_DIAGNOSTICS = body(RADIUS, "struct radius_msg *Radius_msg_parse(")
assert "Ignored %lu extra bytes after RADIUS message" in PARSE_DIAGNOSTICS
assert "(unsigned long)(len - msg_len)" in PARSE_DIAGNOSTICS
RADIUS_PARSE = body(RADIUS, "struct radius_msg *Radius_msg_parse(")
assert '#include "radius_attr_bounds_policy.h"' in RADIUS
assert "radius_attr_wire_length_valid(" in RADIUS_PARSE
assert RADIUS_PARSE.index("radius_attr_wire_length_valid(") < RADIUS_PARSE.index("pos += attr->length")
for marker in (
    "attribute_length >= header_length",
    "attribute_length <= remaining",
    "header_length > 0",
):
    assert marker in RADIUS_ATTR_POLICY
assert "802.1x RADIUS attribute wire-length bounds: PASS" in RADIUS_ATTR_TEST

ADD_ATTR = body(RADIUS, "struct radius_attr_hdr *Radius_msg_add_attr(")
assert '#include "radius_buffer_rebase_policy.h"' in RADIUS
assert "radius_buffer_pointer_offset(" in ADD_ATTR
assert "radius_buffer_pointer_rebase(" in ADD_ATTR
assert ADD_ATTR.index("radius_buffer_pointer_offset(") < ADD_ATTR.index("realloc(msg->buf,")
assert ADD_ATTR.index("realloc(msg->buf,") < ADD_ATTR.index("radius_buffer_pointer_rebase(")
assert "nbuf - msg->buf" not in ADD_ATTR
assert "msg->buf_used > 0xffff - sizeof(*attr) - data_len" in ADD_ATTR
for marker in (
    "used - object_size",
    "pointer_address < buffer_address",
    "(uintptr_t)pointer",
    "(uintptr_t)buffer",
):
    assert marker in RADIUS_BUFFER_POLICY
assert "pointer - buffer" not in RADIUS_BUFFER_POLICY
assert "802.1x RADIUS attribute pointer rebase policy: PASS" in RADIUS_BUFFER_TEST

VERIFY = body(RADIUS, "int Radius_msg_verify(")
assert "if (attr != NULL)" in VERIFY
assert "No Message-Authenticator attribute found" not in VERIFY
assert VERIFY.index("if (attr != NULL)") < VERIFY.index("/* ResponseAuth =")
assert "Response Authenticator invalid!" in VERIFY
AUTH_RX = body(IEEE802_1X, "ieee802_1x_receive_auth(")
assert '#include "radius_message_authenticator_policy.h"' in IEEE802_1X
assert "radius_message_authenticator_presence_valid(" in AUTH_RX
assert AUTH_RX.index("radius_message_authenticator_presence_valid(") < AUTH_RX.index("Radius_msg_verify(")
assert "msg->hdr->code == RADIUS_CODE_ACCESS_REJECT &&" not in AUTH_RX
assert "802.1x RADIUS Message-Authenticator presence policy: PASS" in RADIUS_AUTH_TEST
assert "return !has_eap_message || has_message_authenticator;" in RADIUS_AUTH_POLICY

FINISH = body(RADIUS, "int Radius_msg_finish(")
assert '#include "radius_message_finish_policy.h"' in RADIUS
assert "radius_message_finish_length_valid(" in FINISH
assert FINISH.index("radius_message_finish_length_valid(") < FINISH.index("Radius_msg_add_attr(")
assert "if (attr == NULL)" in FINISH
assert FINISH.index("if (attr == NULL)") < FINISH.index("attr + 1")
assert "return -1" in FINISH
for marker in (
    "used <= maximum",
    "additional <= maximum - used",
):
    assert marker in RADIUS_FINISH_POLICY
assert "802.1x RADIUS message finalization length policy: PASS" in RADIUS_FINISH_TEST

SEND = body(RADIUS_CLIENT, "int Radius_client_send(")
assert "Radius_msg_finish(msg, shared_secret, shared_secret_len) != 0" in SEND
assert SEND.index("Radius_msg_finish(") < SEND.index("send(s, msg->buf")
assert SEND.index("Radius_client_list_add(") < SEND.index("send(s, msg->buf")

MS_ATTR = body(RADIUS, "static u8 *Radius_msg_get_ms_attr(")
assert '#include "radius_ms_attr_policy.h"' in RADIUS
assert "radius_ms_vendor_subattr_length_valid(" in MS_ATTR
assert MS_ATTR.index("radius_ms_vendor_subattr_length_valid(") < MS_ATTR.index("ms->vendor_type != ms_type")
for marker in (
    "vendor_length >= header_length",
    "vendor_length <= remaining",
    "header_length > 0",
):
    assert marker in RADIUS_MS_POLICY
assert "802.1x Microsoft RADIUS vendor subattribute length bounds: PASS" in RADIUS_MS_TEST

MPPE_MS_ATTR = body(RADIUS, "static u8 *Radius_msg_get_ms_attr(")
assert "msg->attr_used > msg->attr_size" in MPPE_MS_ATTR
assert "msg->attrs == NULL" in MPPE_MS_ATTR
assert "attr == NULL || attr->length < sizeof(*attr)" in MPPE_MS_ATTR
MPPE_DECRYPT = body(RADIUS, "static u8 * decrypt_ms_key(")
MPPE_GET_KEYS = body(RADIUS, "Radius_msg_get_ms_keys(")
assert '#include "radius_ms_mppe_decrypt_policy.h"' in RADIUS
assert "radius_ms_mppe_decrypt_inputs_valid(" in MPPE_DECRYPT
assert MPPE_DECRYPT.index("radius_ms_mppe_decrypt_inputs_valid(") < MPPE_DECRYPT.index("MD5Update(")
assert "sent_msg != NULL && sent_msg->hdr != NULL" in MPPE_DECRYPT
assert "secret == NULL" in MPPE_DECRYPT and "&empty_secret" in MPPE_DECRYPT
assert "radius_ms_mppe_plaintext_length_valid(plain[0], plen)" in MPPE_DECRYPT
assert MPPE_DECRYPT.index("radius_ms_mppe_plaintext_length_valid(") < MPPE_DECRYPT.index("memcpy(res,")
assert "sent_msg->hdr == NULL" in MPPE_GET_KEYS
assert "secret == NULL && secret_len != 0" in MPPE_GET_KEYS
assert "msg->attr_used > msg->attr_size" in MPPE_GET_KEYS
assert "secret = &empty_secret;" in MPPE_GET_KEYS
for marker in ("key_length >= 18", "(key_length - 2) % 16 == 0",
               "(key[0] & 0x80) != 0", "request_authenticator_present",
               "secret != NULL || secret_length == 0"):
    assert marker in RADIUS_MPPE_DECRYPT_POLICY
for marker in ("key_length > 0", "key_length <= plaintext_length - 1",
               "plaintext_length - 1 - key_length <= 15"):
    assert marker in RADIUS_MPPE_DECRYPT_POLICY
assert "802.1x MPPE decrypt input, salt and padding policy: PASS" in RADIUS_MPPE_DECRYPT_TEST

USER_PASSWORD = body(RADIUS, "Radius_msg_add_attr_user_password(")
assert "radius_user_password_inputs_valid(" in USER_PASSWORD
assert USER_PASSWORD.index("radius_user_password_inputs_valid(") < USER_PASSWORD.index("memcpy(buf, data, data_len)")
assert USER_PASSWORD.index("radius_user_password_inputs_valid(") < USER_PASSWORD.index("MD5Update(")
assert "msg->hdr == (struct radius_hdr *)msg->buf" in USER_PASSWORD
assert "secret == NULL" in USER_PASSWORD and "&empty_secret" in USER_PASSWORD
assert "secret_length == 0 || secret_present" in RADIUS_ATTR_POLICY
assert "radius_user_password_inputs_valid(1, 1, 16, 0, 0, 128)" in RADIUS_ATTR_TEST
VERIFY = body(RADIUS, "int Radius_msg_verify(")
assert "radius_attr_payload_length_is_exact(" in VERIFY
assert VERIFY.index("radius_attr_payload_length_is_exact(") < VERIFY.index("memcpy(orig, attr + 1, MD5_MAC_LEN)")
MPPE_KEYS = body(RADIUS, "Radius_msg_get_ms_keys(struct radius_msg *msg")
assert "decrypt_ms_key(key, keylen, sent_msg, secret, secret_len, &keys->send_len)" in MPPE_KEYS
assert "decrypt_ms_key(key, keylen, sent_msg, secret, secret_len, &keys->recv_len)" in MPPE_KEYS
IEEE_KEYS = body(IEEE802_1X, "static void ieee802_1x_get_keys(")
assert "keys->recv[" not in IEEE_KEYS
assert '"PMK =' not in IEEE_KEYS and '"PMK[16] =' not in IEEE_KEYS
assert "goto cleanup;" in IEEE_KEYS
assert "radius_ms_mppe_recv_key_valid(" in IEEE_KEYS
assert "sizeof(WepKey.KeyMaterial)" in IEEE_KEYS
assert "memcpy(WepKey.KeyMaterial, keys->recv, keys->recv_len)" in IEEE_KEYS
assert "radius_ms_mppe_pair_valid(keys)" in IEEE_KEYS
assert "memcpy(&WepKey.KeyMaterial[32], keys->send," in IEEE_KEYS
assert IEEE_KEYS.index("radius_ms_mppe_recv_key_valid(") < IEEE_KEYS.index("cleanup:")
assert "keys->send = NULL;" in IEEE_KEYS
assert "keys->recv = NULL;" in IEEE_KEYS
assert "radius_ms_mppe_keys_free(keys);" in IEEE_KEYS
MPPE_RECV_POLICY = body(MPPE_LIFECYCLE, "radius_ms_mppe_recv_key_valid(")
assert "key != NULL" in MPPE_RECV_POLICY
assert "key_len > 0" in MPPE_RECV_POLICY
assert "key_len <= key_capacity" in MPPE_RECV_POLICY
MPPE_PAIR_POLICY = body(MPPE_LIFECYCLE, "radius_ms_mppe_pair_valid(")
assert "keys->send != NULL" in MPPE_PAIR_POLICY
assert "keys->recv != NULL" in MPPE_PAIR_POLICY
assert "RADIUS_MS_MPPE_SESSION_KEY_LEN" in MPPE_PAIR_POLICY
for accepted_length in ("key, 1,", "key, 5,", "key, 13,", "key, 32,", "key, 64,"):
    assert accepted_length in MPPE_LIFECYCLE_TEST
assert "key, 65," in MPPE_LIFECYCLE_TEST
assert "free(keys->send);" in MPPE_LIFECYCLE
assert "free(keys->recv);" in MPPE_LIFECYCLE
assert "free(keys);" in MPPE_LIFECYCLE
assert "802.1x partial Microsoft MPPE key ownership cleanup: PASS" in MPPE_LIFECYCLE_TEST


for debug_call in re.findall(r"DBGPRINT\s*\((.*?)\);", RADIUS, re.S):
    assert not re.search(r"\b(secret|shared_secret|password|passwd)\b", debug_call, re.I), "RADIUS debug output must never disclose shared secrets or passwords"


handler = body(ELOOP, "static void eloop_handle_signal(int sig)")
assert "eloop_pending_signals[sig] = 1" in handler
assert "handler(" not in handler
assert "eloop.signals" not in handler

register_timeout = body(ELOOP, "int eloop_register_timeout(")
assert "handler == NULL" in register_timeout
assert "errno = EINVAL" in register_timeout
assert register_timeout.index("handler == NULL") < register_timeout.index("malloc(")

assert '#include "eloop_timeout_policy.h"' in ELOOP
assert "#include <limits.h>" in ELOOP
assert "eloop_timeout_add(&timeout->time.tv_sec, &timeout->time.tv_usec," in register_timeout
assert "secs, usecs, LONG_MAX" in register_timeout
arithmetic_call = register_timeout.index("eloop_timeout_add(")
arithmetic_failure = register_timeout.index("if (ret != 0)", arithmetic_call)
free_timeout = register_timeout.index("free(timeout)", arithmetic_failure)
set_errno = register_timeout.index("errno = ret", free_timeout)
return_failure = register_timeout.index("return -1", set_errno)
publish_timeout = register_timeout.index("timeout->eloop_data =", return_failure)
assert arithmetic_call < arithmetic_failure < free_timeout < set_errno < return_failure < publish_timeout
for marker in (
    "total_microseconds / 1000000ULL",
    "total_seconds = (unsigned long long)add_seconds",
    "max_seconds - *seconds",
    "return EOVERFLOW",
    "return EINVAL",
    "*seconds += (long)total_seconds",
    "*microseconds = (long)(total_microseconds % 1000000ULL)",
):
    assert marker in TIMEOUT_POLICY
assert TIMEOUT_POLICY.index("if (total_seconds >") < TIMEOUT_POLICY.index("*seconds +=")
assert TIMEOUT_POLICY.index("*seconds +=") < TIMEOUT_POLICY.index("*microseconds =")
assert "802.1x timeout deadline arithmetic and ILP32 overflow policy: PASS" in TEST

register_signal = body(ELOOP, "int eloop_register_signal(")
assert "sig <= 0 || sig >= NSIG" in register_signal
assert "handler == NULL" in register_signal
assert "sigaction(sig, &action, NULL)" in register_signal
assert "signal(sig," not in register_signal

pending = body(ELOOP, "static int eloop_process_pending_signals(void)")
assert "eloop_pending_signals[sig] = 0" in pending
assert "callbacks[i].handler(" in pending

register_read = body(ELOOP, "int eloop_register_read_sock(")
assert "sock < 0 || sock >= FD_SETSIZE || handler == NULL" in register_read
assert register_read.index("sock >= FD_SETSIZE") < register_read.index("realloc(")
assert register_read.index("if (eloop.readers[i].sock == sock)") < register_read.index("realloc(")
assert "errno = EEXIST;" in register_read
assert "test_duplicate_read_sock_registration_is_rejected" in TEST
assert "assert(errno == EEXIST);" in TEST
assert "assert(read(sock, &byte, 1) == 1);" in TEST
assert "eloop.reader_generation++" in register_read
unregister_read = body(ELOOP, "int eloop_unregister_read_sock(")
assert "eloop.reader_generation++" in unregister_read

run = body(ELOOP, "void eloop_run(void)")
assert "sigprocmask(SIG_BLOCK" in run
assert "eloop.signal_count > 0" in run
assert "pselect(" in run
assert "eloop_process_pending_signals();" in run
assert "#define ELOOP_PSELECT pselect" in ELOOP
assert "return callback_count;" in pending
pselect_call = run.index("res = ELOOP_PSELECT(")
assert run.index("eloop_process_pending_signals();") < pselect_call
post_dispatch = run.index("if (eloop_process_pending_signals() > 0)", pselect_call)
assert pselect_call < post_dispatch
assert post_dispatch < run.index("if (eloop.terminate)", post_dispatch)
res_ready_guard = run.index("if (res <= 0 || eloop.reader_generation != reader_generation)", post_dispatch)
assert post_dispatch < res_ready_guard
assert "sigprocmask(SIG_SETMASK" in run
assert "FD_SET(eloop.readers[i].sock" in run
assert "reader_generation = eloop.reader_generation;" in run
assert "if (eloop.reader_generation != reader_generation)" in run
assert "if (readers_changed)" in run
reader_snapshot = run.index("reader_generation = eloop.reader_generation;")
timeout_callback = run.index("tmp->handler(")
timeout_stale_guard = run.index("if (res <= 0 || eloop.reader_generation != reader_generation)")
assert reader_snapshot < timeout_callback < timeout_stale_guard
assert "test_timeout_callback_discards_readiness_after_fd_reuse();" in TEST
assert '#include "../eloop.c"' in TEST
assert "#define ELOOP_PSELECT test_eloop_pselect" in TEST
assert "test_signal_dispatch_discards_readiness_after_fd_reuse" in TEST
assert "test_signal_dispatch_discards_readiness_after_fd_reuse();" in TEST
assert "test_reader_callback_discards_readiness_after_fd_reuse();" in TEST
mock_pselect = body(TEST, "static int test_eloop_pselect(")
assert TEST.count("FD_ZERO(readfds)") >= 5
assert "DEBUG " not in TEST
assert "trunk/user/802.1x/src/tests/eloop_signal_safety.c \\" in WORKFLOW
assert "trunk/user/802.1x/src/eloop.c \\" not in WORKFLOW

assert "eloop_register_signal(SIGUSR1, Handle_usr1, NULL)" in RTO
assert "eloop_register_signal(SIGHUP, Handle_usr1, NULL)" in RTO
signal_setup = body(RTO, "auth_register_event_loop_signals(void)")
for signal_name, handler in (
    ("SIGINT", "Handle_term"),
    ("SIGTERM", "Handle_term"),
    ("SIGUSR1", "Handle_usr1"),
    ("SIGHUP", "Handle_usr1"),
):
    registration = f"eloop_register_signal({signal_name}, {handler}, NULL)"
    assert registration in signal_setup
    assert f"if ({registration} != 0)" in signal_setup
assert "if (auth_register_event_loop_signals() != 0)" in RTO
assert 'perror("Ralink 802.1X signal registration")' in RTO
assert RTO.index("auth_register_event_loop_signals()") < RTO.index("Apd_init(prefix_name)")
reload_handler = body(RTO, "static void Handle_usr1(")
reload_wrapper_start = RTO.rindex("static int\nauth_reload_configuration(")
reload_wrapper = body(RTO[reload_wrapper_start:], "static int\nauth_reload_configuration(")
reload_clear = body(RTO, "static void\nauth_reload_clear_radius(")
reload_free_stations = body(RTO, "static void\nauth_reload_free_stations(")
reload_init = body(RTO, "static int\nauth_reload_init_radius(")
reload_free_config = body(RTO, "static void\nauth_reload_free_config(")
assert "Config_read(" in reload_handler
assert "auth_reload_configuration(rtapd, newconf)" in reload_handler
assert "AUTH_CONFIG_RELOAD_ROLLBACK_FAILED" in reload_handler
assert "AUTH_CONFIG_RELOAD_PREVIOUS_RESTORED" in reload_handler
for token in ("Radius_client_clear(", "Apd_free_stas(", "Radius_client_init("):
    assert token not in reload_handler, "reload lifecycle work must remain transactionally delegated"
assert "Config_free(rtapd->conf)" not in reload_handler
assert "Config_free(newconf)" in reload_handler, "unadopted candidate must be released on invalid input"
assert "Radius_client_clear((rtapd *)context);" in reload_clear
assert "Apd_free_stas((rtapd *)context);" in reload_free_stations
assert "Radius_client_init((rtapd *)context)" in reload_init
assert "Config_free((struct rtapd_config *)config);" in reload_free_config
assert "auth_config_reload_with_rollback(" in reload_wrapper

for marker in (
    "test_descriptor_registration_is_bounded",
    "test_registered_signal_must_be_catchable",
    "test_timeout_registration_requires_handler",
    "test_pending_signal_dispatches_only_inside_event_loop",
    "test_signal_interrupts_pselect_without_losing_wakeup",
    "test_signal_only_registration_keeps_loop_active",
    "test_reader_callback_discards_readiness_after_fd_reuse",
    "test_timeout_callback_discards_readiness_after_fd_reuse",
):
    assert marker in TEST

before_jobs = WORKFLOW.split("jobs:", 1)[0]
push_section, pr_section = before_jobs.split("  pull_request:", 1)


def paths(section):
    return tuple(
        line.strip()[3:-1]
        for line in section.splitlines()
        if line.strip().startswith('- "')
    )


assert paths(push_section) == paths(pr_section)
for watched in (
    ".github/workflows/rtdot1x-eloop-safety.yml",
    "trunk/user/802.1x/src/eloop.c",
    "trunk/user/802.1x/src/radius.c",
    "trunk/user/802.1x/src/radius_client.c",
    "trunk/user/802.1x/src/radius_client_server_switch_policy.h",
    "trunk/user/802.1x/src/tests/radius_client_server_switch_policy.c",
    "trunk/user/802.1x/src/radius_client_primary_retry_policy.h",
    "trunk/user/802.1x/src/tests/radius_client_primary_retry_policy.c",
    "trunk/user/802.1x/src/radius_client_response_policy.h",
    "trunk/user/802.1x/src/tests/radius_client_response_policy.c",
    "trunk/user/802.1x/src/radius_client_response_socket_policy.h",
    "trunk/user/802.1x/src/radius_client_station_id_policy.h",
    "trunk/user/802.1x/src/tests/radius_client_station_id_policy.c",
    "trunk/user/802.1x/src/sta_info.c",
    "trunk/user/802.1x/src/sta_info.h",
    "trunk/user/802.1x/src/radius_client.h",
    "trunk/user/802.1x/src/tests/radius_client_response_socket_policy.c",
    "trunk/user/802.1x/src/ieee802_1x.c",
    "trunk/user/802.1x/src/radius_message_authenticator_policy.h",
    "trunk/user/802.1x/src/tests/radius_message_authenticator_policy.c",
    "trunk/user/802.1x/src/radius_ms_attr_policy.h",
    "trunk/user/802.1x/src/radius_attr_bounds_policy.h",
    "trunk/user/802.1x/src/radius_message_finish_policy.h",
    "trunk/user/802.1x/src/tests/radius_message_finish_policy.c",
    "trunk/user/802.1x/src/radius_buffer_rebase_policy.h",
    "trunk/user/802.1x/src/tests/radius_buffer_rebase_policy.c",
    "trunk/user/802.1x/src/tests/radius_attr_bounds.c",
    "trunk/user/802.1x/src/tests/radius_ms_attr_bounds.c",
    "trunk/user/802.1x/src/radius_mppe_keys_lifecycle.h",
    "trunk/user/802.1x/src/tests/radius_mppe_keys_lifecycle.c",
    "trunk/user/802.1x/src/eloop_timeout_policy.h",
    "trunk/user/802.1x/src/rtdot1x.c",
    "trunk/user/802.1x/src/rtdot1x_frame_bounds_policy.h",
    "trunk/user/802.1x/src/tests/rtdot1x_frame_bounds.c",
    "trunk/user/802.1x/src/tests/eloop_signal_safety.c",
    "scripts/check_rtdot1x_eloop_safety.py",
    "dev_log.md",
):
    assert paths(push_section).count(watched) == 1

if "datagram_length <= 0 || prefix_limit <= 0" not in RADIUS_POLICY or \
   "datagram_length < prefix_limit ? datagram_length : prefix_limit" not in RADIUS_POLICY:
    raise AssertionError("RADIUS debug prefix policy must clamp to received datagram bytes")
if "debug_len = radius_client_packet_debug_length(len, len_80211hdr);" not in RADIUS_CLIENT or \
   "if (debug_len > 0 && buf[0] != 0xff)" not in RADIUS_CLIENT or \
   "for (i = 0; i < debug_len; i++)" not in RADIUS_CLIENT:
    raise AssertionError("RADIUS debug dump must not inspect or print bytes outside a non-empty datagram")
assert "802.1x RADIUS UDP debug prefix bounds regression: PASS" in RADIUS_TEST
print("PASS: 802.1x deferred signal dispatch and select descriptor contract")
if "schedule_status == 0" not in RADIUS_RETRY_POLICY or \
   "pending_queue ? RADIUS_CLIENT_RETRY_SCHEDULE_FLUSH_PENDING" not in RADIUS_RETRY_POLICY:
    raise AssertionError("RADIUS retry schedule failures must distinguish new and pending queue ownership")
list_add = body(RADIUS_CLIENT, "static int Radius_client_list_add(")
assert "RADIUS_CLIENT_RETRY_SCHEDULE_DROP_NEW" in list_add
clock_guard = list_add.index("radius_client_retry_clock_read_succeeded(time(&entry->first_try))")
clock_drop = list_add.index("Radius_client_msg_free(entry)", clock_guard)
assert clock_guard < clock_drop < list_add.index("rtapd->radius->msgs = entry")
schedule_attempt = list_add.index("eloop_register_timeout(")
schedule_drop = list_add.index("Radius_client_msg_free(entry)", schedule_attempt)
assert schedule_attempt < schedule_drop < list_add.index("rtapd->radius->msgs = entry")
TIMER_CALLBACK_START = RADIUS_CLIENT.index("static void Radius_client_timer(void *eloop_ctx, void *timeout_ctx)\n{")
TIMER_CALLBACK_END = RADIUS_CLIENT.index("\nstatic int Radius_client_list_add(", TIMER_CALLBACK_START)
assert TIMER_CALLBACK_START >= 0 and TIMER_CALLBACK_END > TIMER_CALLBACK_START
timer_callback = RADIUS_CLIENT[TIMER_CALLBACK_START:TIMER_CALLBACK_END]
assert "RADIUS_CLIENT_RETRY_SCHEDULE_FLUSH_PENDING" in timer_callback
assert "radius_client_pending_count_after_remove(" in timer_callback
assert "rtapd->radius->num_msgs--" not in timer_callback
clock_failure_position = timer_callback.index("Could not read system clock in RADIUS timer")
clock_flush_position = timer_callback.index("Radius_client_flush(rtapd)", clock_failure_position)
assert clock_failure_position < clock_flush_position
assert clock_flush_position < timer_callback.index("return;", clock_flush_position)
schedule_flush_position = timer_callback.rindex("Radius_client_flush(rtapd)")
assert timer_callback.index("eloop_register_timeout(first - now") < schedule_flush_position
assert schedule_flush_position < timer_callback.index("return;", schedule_flush_position)
assert "802.1x RADIUS retry timer allocation, queue-count, response-reschedule, identifier-reuse and clock-failure policy: PASS" in RADIUS_RETRY_TEST
print("PASS: 802.1x RADIUS UDP debug prefix bounds contract")
read_unregister = body(ELOOP, "int eloop_unregister_read_sock(")
assert "eloop.reader_count--" in read_unregister
assert "removed++" in read_unregister
assert "eloop.max_sock" in read_unregister
assert "return removed;" in read_unregister
assert "int eloop_unregister_read_sock(int sock);" in HEADER
assert "test_duplicate_read_sock_registration_is_rejected" in TEST
assert "test_unregister_read_sock_keeps_other_readers_active" in TEST

close_auth_sock = body(RADIUS_CLIENT, "static void Radius_client_close_auth_sock(")
assert "*sock = -1;" in close_auth_sock
assert "eloop_unregister_read_sock(fd)" in close_auth_sock
assert "close(fd)" in close_auth_sock
radius_clear = body(RADIUS_CLIENT, "void Radius_client_clear(rtapd *rtapd)")
assert "Radius_client_flush(rtapd)" in radius_clear
assert "Radius_client_close_auth_sock" in radius_clear
assert "Radius_client_clear(rtapd);" in body(RADIUS_CLIENT, "void Radius_client_deinit(rtapd *rtapd)")
assert "void Radius_client_clear(rtapd *rtapd);" in RADIUS_HEADER

multi_init_auth = body(RADIUS_CLIENT, "static int Radius_client_init_auth(rtapd *rtapd, int apidx)")
assert multi_init_auth.index("Radius_change_server(") < multi_init_auth.index("Radius_client_close_auth_sock")
assert multi_init_auth.index("eloop_register_read_sock(") < multi_init_auth.rindex("Radius_client_close_auth_sock")
single_init_auth = body(RADIUS_CLIENT, "static int Radius_client_init_auth(rtapd *rtapd)")
assert single_init_auth.index("Radius_change_server(") < single_init_auth.index("Radius_client_close_auth_sock")
assert single_init_auth.index("eloop_register_read_sock(") < single_init_auth.rindex("Radius_client_close_auth_sock")
assert RTO.count("Radius_client_clear(rtapd);") == 3  # reload teardown is delegated through auth_reload_clear_radius()
assert "rtapd->radius->auth_serv_sock = -1;" not in RTO
assert "rtapd->radius->mbss_auth_serv_sock[i] = -1;" not in RTO
RECEIVE = body(RADIUS_CLIENT, "static void Radius_client_receive(")
assert "radius_client_response_should_ack(" in RECEIVE
assert RECEIVE.index("radius_client_response_should_ack(") < RECEIVE.index("Radius_client_msg_free(req)")
assert "Radius_client_msg_requeue(rtapd, req);" in RECEIVE
assert RECEIVE.index("Radius_client_msg_requeue(rtapd, req);") < RECEIVE.index("fail:")
assert "802.1x RADIUS response ACK policy: PASS" in RADIUS_RESPONSE_TEST
assert "result == processed_result || result == queued_result" in RADIUS_RESPONSE_POLICY
AUTH_RX = body(IEEE802_1X, "ieee802_1x_receive_auth(")
assert AUTH_RX.index("Radius_msg_verify(") < AUTH_RX.index("Ap_get_sta_radius_identifier(")
assert "Authenticated RADIUS response has no active station" in AUTH_RX
assert "return RADIUS_RX_PROCESSED;" in AUTH_RX

CHANGE_START = RADIUS_CLIENT.rindex("Radius_change_server(rtapd *rtapd")
CHANGE_SERVER = body(RADIUS_CLIENT[CHANGE_START:], "Radius_change_server(")
assert "sleep(" not in CHANGE_SERVER
assert "while (connect(" not in CHANGE_SERVER
assert "if (connect(" in CHANGE_SERVER
assert "connect_result == 0" in RADIUS_SWITCH_POLICY
assert "radius_client_server_after_connect(&backup, &primary, -1) == &backup" in RADIUS_SWITCH_TEST
for marker in ("RADIUS_CLIENT_SERVER_QUEUE_KEEP",
               "RADIUS_CLIENT_SERVER_QUEUE_RESET_RETRY",
               "RADIUS_CLIENT_SERVER_QUEUE_DROP"):
    assert marker in RADIUS_SWITCH_POLICY
for marker in (
    "2, 1, 1, 1) == RADIUS_CLIENT_SERVER_QUEUE_KEEP",
    "1, 1, 1, 1) == RADIUS_CLIENT_SERVER_QUEUE_DROP",
    "1, 1, 1, 0) == RADIUS_CLIENT_SERVER_QUEUE_RESET_RETRY",
    "0, 3, 0, 1) == RADIUS_CLIENT_SERVER_QUEUE_DROP",
):
    assert marker in RADIUS_SWITCH_TEST
assert "802.1x RADIUS failover commit and per-BSS queue policy: PASS" in RADIUS_SWITCH_TEST
assert "test_retry_deadline_starts_at_server_switch();" in RADIUS_SWITCH_TEST
SERVER_QUEUE = body(RADIUS_CLIENT, "Radius_client_reconcile_server_queue(")
assert "radius_client_server_queue_action(" in SERVER_QUEUE
assert "req->ApIdx" in SERVER_QUEUE
assert "RADIUS_CLIENT_SERVER_QUEUE_DROP" in SERVER_QUEUE
assert "RADIUS_CLIENT_SERVER_QUEUE_RESET_RETRY" in SERVER_QUEUE
assert "radius_client_retry_clock_read_succeeded(time(&now))" in SERVER_QUEUE
assert "radius_client_server_queue_retry_deadline(" in SERVER_QUEUE
assert "req->next_try = radius_client_server_queue_retry_deadline(" in SERVER_QUEUE
assert "req->first_try + RADIUS_CLIENT_FIRST_WAIT" not in SERVER_QUEUE
assert "radius_client_pending_count_after_remove(" in SERVER_QUEUE
assert "Ap_clear_sta_radius_identifier(" in SERVER_QUEUE
assert "Radius_client_reschedule_retry_timer(rtapd)" in SERVER_QUEUE
assert "Radius_client_flush(" not in SERVER_QUEUE
CHANGE_SERVER = body(RADIUS_CLIENT[CHANGE_START:], "Radius_change_server(")
assert CHANGE_SERVER.index("connect(") < CHANGE_SERVER.index("Radius_client_reconcile_server_queue(")
assert "Radius_client_flush(" not in CHANGE_SERVER
assert "secret_changed" in CHANGE_SERVER
FAILOVER_TIMER = body(RADIUS_CLIENT, "static void Radius_client_timer(")
assert FAILOVER_TIMER.count("connect_result = Radius_change_server(") == 2
assert FAILOVER_TIMER.count("radius_client_server_after_connect(old, next, connect_result)") == 2
assert "rtapd->radius->mbss_auth_serv_sock[i], i, 1)" in FAILOVER_TIMER
assert "rtapd->radius->auth_serv_sock, 0, 1)" in FAILOVER_TIMER
assert "failover connect failed; keeping current server" in FAILOVER_TIMER

PRIMARY_TIMER = body(RADIUS_CLIENT, "static void Radius_retry_primary_timer(")
assert PRIMARY_TIMER.count("connect_result = Radius_change_server(") == 2
assert PRIMARY_TIMER.count("radius_client_server_after_connect(") == 2
assert PRIMARY_TIMER.count("next, connect_result)") == 2
assert "rtapd->radius->mbss_auth_serv_sock[i], i, 1)" in PRIMARY_TIMER
assert "rtapd->radius->auth_serv_sock, 0, 1)" in PRIMARY_TIMER
assert "primary RADIUS server unavailable; keeping current server" in PRIMARY_TIMER
INIT_AUTH_MULTI = body(RADIUS_CLIENT, "static int Radius_client_init_auth(rtapd *rtapd, int apidx)")
INIT_AUTH_SINGLE = body(RADIUS_CLIENT, "static int Radius_client_init_auth(rtapd *rtapd)")
assert "rtapd->radius->mbss_auth_serv_sock[apidx], apidx, 1)" in INIT_AUTH_MULTI
assert "rtapd->radius->auth_serv_sock, 0, 1)" in INIT_AUTH_SINGLE

assert "802.1x RADIUS failover commit and per-BSS queue policy: PASS" in RADIUS_SWITCH_TEST

LIST_ADD = body(RADIUS_CLIENT, "static int Radius_client_list_add(")
SEND_REQUEST = body(RADIUS_CLIENT, "int Radius_client_send(")
assert "return -1;" in LIST_ADD
assert "return 0;" in LIST_ADD
assert "if (Radius_client_list_add(" in SEND_REQUEST
assert SEND_REQUEST.index("Radius_client_list_add(") < SEND_REQUEST.index("res = send(")
assert "queue_was_empty = rtapd->radius->msgs == NULL;" in LIST_ADD
assert "if (queue_was_empty)" in LIST_ADD
assert "if (!queue_was_empty &&" in LIST_ADD
assert "Radius_client_reschedule_retry_timer(rtapd)" in LIST_ADD
assert LIST_ADD.index("rtapd->radius->msgs = entry;") < LIST_ADD.index("Radius_client_reschedule_retry_timer(rtapd)")
assert "test_new_request_shortens_backoff_timeout();" in RADIUS_RETRY_TEST
GET_ID_START = RADIUS_CLIENT.index("u8 Radius_client_get_id(rtapd *rtapd)\n{")
GET_ID_END = RADIUS_CLIENT.index("\nvoid Radius_client_flush(", GET_ID_START)
assert GET_ID_START >= 0 and GET_ID_END > GET_ID_START
GET_ID = RADIUS_CLIENT[GET_ID_START:GET_ID_END]
assert "next = entry->next;" in GET_ID
assert "prev->next = next;" in GET_ID
assert "rtapd->radius->msgs = next;" in GET_ID
assert "radius_client_pending_count_after_remove(" in GET_ID
assert "prev = entry;" in GET_ID
assert "entry = next;" in GET_ID
assert GET_ID.index("next = entry->next;") < GET_ID.index("Radius_client_msg_free(entry)")
assert "Radius_client_reschedule_retry_timer(rtapd)" in GET_ID
assert "radius_client_pending_count_after_remove" in RADIUS_RETRY_POLICY
assert "pending_count - 1 : 0" in RADIUS_RETRY_POLICY
assert "radius_client_pending_count_after_remove(5) == 4" in RADIUS_RETRY_TEST
assert "test_identifier_reuse_prune_cancels_old_timeout();" in RADIUS_RETRY_TEST
assert "802.1x RADIUS retry timer allocation, queue-count, response-reschedule, identifier-reuse and clock-failure policy: PASS" in RADIUS_RETRY_TEST
assert "queue_changed = 1;" in GET_ID
assert "if (queue_changed)" in GET_ID
assert GET_ID.index("radius_client_pending_count_after_remove(") < GET_ID.index("Radius_client_reschedule_retry_timer(rtapd)")
assert GET_ID.index("Radius_client_reschedule_retry_timer(rtapd)") < GET_ID.index("return id;")
print("PASS: 802.1x RADIUS identifier reuse unlinks entries and decrements pending count")

RETRY_RESCHEDULE_POLICY = body(
    RADIUS_RETRY_POLICY, "radius_client_retry_timer_reschedule_with(")
assert "cancel_timeout(context) < 0" in RETRY_RESCHEDULE_POLICY
assert RETRY_RESCHEDULE_POLICY.index("cancel_timeout(context)") < RETRY_RESCHEDULE_POLICY.index("if (!pending_queue)")
assert RETRY_RESCHEDULE_POLICY.index("if (!pending_queue)") < RETRY_RESCHEDULE_POLICY.index("register_timeout(delay, context)")
for marker in (
    "test_response_callback_replaces_stale_timeout",
    "test_identifier_reuse_prune_cancels_old_timeout",
    "test_reschedule_propagates_cancel_failure",
    "test_reschedule_propagates_register_failure",
):
    assert marker + "();" in RADIUS_RETRY_TEST
CANCEL_RETRY = body(RADIUS_CLIENT, "static int Radius_client_cancel_retry_timeout(")
REGISTER_RETRY = body(RADIUS_CLIENT, "static int Radius_client_register_retry_timeout(")
RESCHEDULE_RETRY = body(RADIUS_CLIENT, "static int Radius_client_reschedule_retry_timer(")
assert "eloop_cancel_timeout(Radius_client_timer, client, NULL)" in CANCEL_RETRY
assert "eloop_register_timeout(delay, 0, Radius_client_timer" in REGISTER_RETRY
assert "entry->next_try < first" in RESCHEDULE_RETRY
assert "radius_client_retry_timer_reschedule_with(" in RESCHEDULE_RETRY
assert "radius_client_retry_clock_read_succeeded(time(&now))" in RESCHEDULE_RETRY
assert "Could not read system clock for RADIUS retry timer" in RESCHEDULE_RETRY
assert "Radius_client_flush(rtapd);" in RESCHEDULE_RETRY
LIST_ADD_CLOCK = body(RADIUS_CLIENT, "static int Radius_client_list_add(")
assert "radius_client_retry_clock_read_succeeded(time(&entry->first_try))" in LIST_ADD_CLOCK
assert "Radius_client_msg_free(entry)" in LIST_ADD_CLOCK
CLIENT_TIMER = timer_callback
assert "radius_client_retry_clock_read_succeeded(time(&now))" in CLIENT_TIMER
assert "Could not read system clock in RADIUS timer" in CLIENT_TIMER
assert "test_retry_clock_failure_is_detected();" in RADIUS_RETRY_TEST
assert RECEIVE.count("Radius_client_reschedule_retry_timer(rtapd);") == 2
ACK_FREE = RECEIVE.index("Radius_client_msg_free(req)")
ACK_RESCHEDULE = RECEIVE.index("Radius_client_reschedule_retry_timer(rtapd);", ACK_FREE)
REQUEUE_REQ = RECEIVE.index("Radius_client_msg_requeue(rtapd, req);")
REQUEUE_RESCHEDULE = RECEIVE.index("Radius_client_reschedule_retry_timer(rtapd);", REQUEUE_REQ)
assert ACK_FREE < ACK_RESCHEDULE < RECEIVE.index("return;", ACK_RESCHEDULE)
assert REQUEUE_REQ < REQUEUE_RESCHEDULE < RECEIVE.index("fail:", REQUEUE_RESCHEDULE)
print("PASS: 802.1x RADIUS request is queued before its initial UDP send")
print("PASS: 802.1x RADIUS retry timer failure cleanup contract")
print("PASS: 802.1x unregister and RADIUS socket lifecycle cleanup contract")
RELOAD_ONE = body(RTO, "static void Handle_reload_config(")
RELOAD_SIGNAL = body(RTO, "void Handle_usr1(")
INTERNAL_RELOAD_DISPATCH = body(RTO, "static void Handle_read(")
assert "case DOT1X_RELOAD_CONFIG:" in INTERNAL_RELOAD_DISPATCH
assert "Handle_reload_config(rtapd);" in INTERNAL_RELOAD_DISPATCH
for reload_body in (RELOAD_ONE, RELOAD_SIGNAL):
    assert "Config_read(" in reload_body
    assert "auth_reload_configuration(rtapd, newconf)" in reload_body
    assert "AUTH_CONFIG_RELOAD_INVALID" in reload_body
    assert "Config_free(newconf)" in reload_body
    assert "Config_free(rtapd->conf)" not in reload_body
    for token in ("Radius_client_clear(", "Apd_free_stas(", "Radius_client_init("):
        assert token not in reload_body, "all live reload entry points must use the rollback-safe transaction"
assert "Radius_client_flush(rtapd);" in body(RADIUS_CLIENT, "void Radius_client_clear(")
assert "Radius_client_flush(rtapd);" in body(RADIUS_CLIENT, "void Radius_client_clear(")


PRIMARY_SCHEDULE = body(RADIUS_CLIENT, "static int Radius_client_schedule_primary_retry(")
assert "eloop_cancel_timeout(Radius_retry_primary_timer, rtapd, NULL)" in PRIMARY_SCHEDULE
assert PRIMARY_SCHEDULE.index("eloop_cancel_timeout(") < PRIMARY_SCHEDULE.index("eloop_register_timeout(")
assert "if (eloop_register_timeout(" in PRIMARY_SCHEDULE
assert "return -1;" in PRIMARY_SCHEDULE
assert "Could not schedule primary RADIUS retry timer" in PRIMARY_SCHEDULE
PRIMARY_CALLBACK = body(RADIUS_CLIENT, "static void Radius_retry_primary_timer(")
assert "radius_client_primary_retry_schedule_required(" in PRIMARY_CALLBACK
assert "Radius_client_schedule_primary_retry(rtapd)" in PRIMARY_CALLBACK
RADIUS_INIT = body(RADIUS_CLIENT, "int Radius_client_init(")
assert "bReInit" not in RADIUS_INIT
assert RADIUS_INIT.count("radius_client_primary_retry_schedule_required(") == 2
assert RADIUS_INIT.count("Radius_client_schedule_primary_retry(rtapd) != 0") == 2
for marker in (
    "retry_interval != 0",
    "ready_sock_count > 0",
):
    assert marker in RADIUS_PRIMARY_POLICY
assert "802.1x RADIUS primary server retry scheduling policy: PASS" in RADIUS_PRIMARY_TEST
assert "eloop_cancel_timeout(Radius_retry_primary_timer, rtapd, NULL)" in radius_clear
print("PASS: 802.1x RADIUS primary-server retry timer survives client reinitialization")

SEND_SOCKET_GUARD = body(RADIUS_CLIENT, "int Radius_client_send(")
MULTI_SEND = SEND_SOCKET_GUARD.split("#else", 1)[0]
assert "ApIdx >= MAX_MBSSID_NUM" in MULTI_SEND
assert MULTI_SEND.index("ApIdx >= MAX_MBSSID_NUM") < MULTI_SEND.index("mbss_auth_server[ApIdx]")
assert "mbss_auth_server[ApIdx] == NULL" in MULTI_SEND
assert "mbss_auth_serv_sock[ApIdx] < 0" in MULTI_SEND
assert "Cannot send RADIUS request for invalid MBSSID index/socket" in MULTI_SEND
assert "req->ApIdx < MAX_MBSSID_NUM" in RECEIVE
assert "radius_client_response_socket_matches(" in RECEIVE
assert RECEIVE.index("req->ApIdx < MAX_MBSSID_NUM") < RECEIVE.index("mbss_auth_serv_sock[req->ApIdx]")
for marker in (
    "request_socket >= 0",
    "receive_socket >= 0",
    "request_socket == receive_socket",
):
    assert marker in RADIUS_SOCKET_POLICY
assert "802.1x RADIUS response socket isolation policy: PASS" in RADIUS_SOCKET_TEST
print("PASS: 802.1x MULTIPLE_RADIUS responses are bound to the originating BSS socket")

STATION_LOOKUP = body(STA_INFO, "struct sta_info* Ap_get_sta_radius_identifier(")
assert "radius_client_station_request_matches(" in STATION_LOOKUP
assert "s->ApIdx" in STATION_LOOKUP
STATION_CLEAR = body(STA_INFO, "void Ap_clear_sta_radius_identifier(")
assert "radius_client_station_request_matches(" in STATION_CLEAR
assert "s->radius_identifier = -1;" in STATION_CLEAR
assert "Ap_clear_sta_radius_identifier" in STA_INFO_HEADER
assert "u8 ApIdx, void *data" in RADIUS_HEADER
assert "req->shared_secret_len, req->ApIdx" in RECEIVE
assert "Ap_get_sta_radius_identifier(rtapd, msg->hdr->identifier, ApIdx)" in AUTH_RX
CLIENT_TIMEOUT = body(RADIUS_CLIENT, "static void Radius_client_timer(")
assert CLIENT_TIMEOUT.index("Ap_clear_sta_radius_identifier(") < CLIENT_TIMEOUT.index("Radius_client_msg_free(tmp)")
CLIENT_GET_ID = GET_ID
assert CLIENT_GET_ID.index("Ap_clear_sta_radius_identifier(") < CLIENT_GET_ID.index("Radius_client_msg_free(entry)")
CLIENT_LIST_ADD = body(RADIUS_CLIENT, "static int Radius_client_list_add(")
assert CLIENT_LIST_ADD.count("Ap_clear_sta_radius_identifier(") >= 4
CLIENT_FLUSH = body(RADIUS_CLIENT, "void Radius_client_flush(")
assert CLIENT_FLUSH.index("Ap_clear_sta_radius_identifier(") < CLIENT_FLUSH.index("Radius_client_msg_free(prev)")
assert "radius_client_station_request_matches(" in RADIUS_STATION_POLICY
assert "station_apidx == request_apidx" in RADIUS_STATION_POLICY
assert "802.1x RADIUS station identifier/BSS correlation policy: PASS" in RADIUS_STATION_TEST

FREE_STA = body(STA_INFO, "void Ap_free_sta(")
assert "eloop_cancel_timeout(Ap_handle_session_timer, apd, sta)" in FREE_STA
assert FREE_STA.index("eloop_cancel_timeout(Ap_handle_session_timer, apd, sta)") < FREE_STA.index("Ap_sta_hash_del(apd, sta)")
print("PASS: station removal cancels session timeout before freeing its context")

SESSION_TIMER_MARKER = "static void Ap_handle_session_timer("
SESSION_TIMER_START = STA_INFO.rfind(SESSION_TIMER_MARKER)
assert SESSION_TIMER_START >= 0
assert SESSION_TIMER_START > STA_INFO.find(SESSION_TIMER_MARKER)
SESSION_TIMER = body(STA_INFO[SESSION_TIMER_START:], SESSION_TIMER_MARKER)
SESSION_TIMER_IOCTL_ERROR = SESSION_TIMER.split("if (RT_ioctl", 1)[1].split("\n\t}", 1)[0]
assert "free(buf);" in SESSION_TIMER_IOCTL_ERROR
assert SESSION_TIMER_IOCTL_ERROR.index("free(buf);") < SESSION_TIMER_IOCTL_ERROR.index("return;")
print("PASS: session-timeout deauthentication buffer is released on ioctl failure")

FRAME_READ = body(RTO, "static void Handle_read(")
assert '#include "rtdot1x_frame_bounds_policy.h"' in RTO
assert "rtdot1x_frame_payload_length(" in FRAME_READ
assert FRAME_READ.index("rtdot1x_frame_payload_length(") < FRAME_READ.index("sa = rec->saddr;")
assert "left = len -sizeof(*rec)+1;" not in FRAME_READ
assert "if (received_length < 0" in FRAME_POLICY
assert "(size_t)received_length <= payload_offset" in FRAME_POLICY
assert "(size_t)received_length - payload_offset" in FRAME_POLICY
for marker in (
    "test_negative_length_is_rejected_before_conversion",
    "test_empty_and_short_ethernet_headers_are_rejected",
    "test_payload_length_is_exact_after_complete_header",
    "test_missing_output_pointer_is_rejected",
):
    assert marker in FRAME_TEST
print("PASS: 802.1x receive-frame length is validated before unsigned arithmetic")

EAPOL_RECEIVE = body(IEEE802_1X, "void ieee802_1x_receive(")
assert '#include "rtdot1x_frame_bounds_policy.h"' in IEEE802_1X
assert "rtdot1x_eapol_frame_layout(" in EAPOL_RECEIVE
assert EAPOL_RECEIVE.index("RTMPCompareMemory(buf, SNAP_802_1H") < EAPOL_RECEIVE.index("rtdot1x_eapol_frame_layout(")
assert "len >= sizeof(SNAP_802_1H)" in EAPOL_RECEIVE
assert EAPOL_RECEIVE.index("rtdot1x_eapol_frame_layout(") < EAPOL_RECEIVE.index("hdr = (struct ieee802_1x_hdr *)buf")
assert EAPOL_RECEIVE.index("buf += header_offset;") < EAPOL_RECEIVE.index("hdr = (struct ieee802_1x_hdr *)buf")
assert EAPOL_RECEIVE.index("len -= header_offset;") < EAPOL_RECEIVE.index("hdr = (struct ieee802_1x_hdr *)buf")
assert EAPOL_RECEIVE.index("available_payload_length < datalen") < EAPOL_RECEIVE.index("Ap_get_sta(")
assert EAPOL_RECEIVE.index("hdr->version != EAPOL_VERSION") < EAPOL_RECEIVE.index("Ap_get_sta(")
assert "len - sizeof(*hdr)" not in EAPOL_RECEIVE
for marker in (
    "test_eapol_header_requires_complete_minimum_length",
    "test_snap_envelope_is_fully_subtracted_before_length_check",
    "test_eapol_layout_rejects_invalid_arguments",
):
    assert marker in FRAME_TEST
print("PASS: 802.1x EAPOL/SNAP lengths are normalized before parsing")

assert "rtdot1x_eapol_type_is_handled(" in FRAME_POLICY
assert EAPOL_RECEIVE.index("rtdot1x_eapol_type_is_handled(") < EAPOL_RECEIVE.index("Ap_get_sta(")
assert EAPOL_RECEIVE.index("Unsupported EAPoL message type") < EAPOL_RECEIVE.index("Ap_get_sta(")
assert "test_only_implemented_eapol_types_are_accepted" in FRAME_TEST
assert "rtdot1x_eap_response_payload_valid(" in FRAME_POLICY
assert "rtdot1x_eapol_control_payload_valid(" in FRAME_POLICY
assert "test_only_supplicant_eap_responses_with_complete_type_are_accepted" in FRAME_TEST
assert "test_eapol_start_and_logoff_require_empty_payloads" in FRAME_TEST
assert EAPOL_RECEIVE.index("datalen < sizeof(*eap)") < EAPOL_RECEIVE.index("ntohs(eap->length)")
assert EAPOL_RECEIVE.index("rtdot1x_eap_response_payload_valid(") < EAPOL_RECEIVE.index("rtdot1x_eapol_type_requires_existing_station(")
assert EAPOL_RECEIVE.index("rtdot1x_eapol_control_payload_valid(") < EAPOL_RECEIVE.index("rtdot1x_eapol_type_requires_existing_station(")
assert EAPOL_RECEIVE.index("rtdot1x_eap_response_payload_valid(") < EAPOL_RECEIVE.index("Ap_find_sta(")
assert EAPOL_RECEIVE.index("rtdot1x_eapol_control_payload_valid(") < EAPOL_RECEIVE.index("sta = Ap_get_sta(")
print("PASS: malformed EAP and EAPOL control payloads are dropped before station allocation")

EXISTING_STA_FILTER = body(IEEE802_1X, "void ieee802_1x_receive(")
AP_FIND_STA = body(STA_INFO, "struct sta_info* Ap_find_sta(")
AP_GET_STA = body(STA_INFO, "struct sta_info* Ap_get_sta(")
assert "rtdot1x_eapol_type_requires_existing_station(" in FRAME_POLICY
assert EXISTING_STA_FILTER.index("rtdot1x_eap_response_payload_valid(") < EXISTING_STA_FILTER.index("Ap_find_sta(")
assert EXISTING_STA_FILTER.index("rtdot1x_eapol_type_requires_existing_station(") < EXISTING_STA_FILTER.index("Ap_find_sta(")
assert EXISTING_STA_FILTER.index("Ap_find_sta(") < EXISTING_STA_FILTER.index("Ap_get_sta(")
assert "if (!sta)" in EXISTING_STA_FILTER
assert "return NULL;" in AP_FIND_STA
assert "s = apd->sta_hash[STA_HASH(sa)];" in AP_FIND_STA
assert "s = Ap_find_sta(apd, sa);" in AP_GET_STA
assert "Ap_find_sta(rtapd *apd, u8 *sa);" in STA_INFO_HEADER
assert "test_eap_packets_logoff_and_asf_require_existing_station" in FRAME_TEST
print("PASS: EAP responses, Logoff and ASF notifications require an existing station")


AUTH_RELOAD_HANDLER = body(RTO, "static void Handle_usr1(")
AUTH_RELOAD_WRAPPER = body(RTO, "static int\nauth_reload_configuration(")
assert '#include "auth_config_reload_policy.h"' in RTO
assert "auth_config_reload_with_rollback(" in AUTH_RELOAD_WRAPPER
assert "AUTH_CONFIG_RELOAD_PREVIOUS_RESTORED" in AUTH_RELOAD_WRAPPER
assert "AUTH_CONFIG_RELOAD_ROLLBACK_FAILED" in AUTH_RELOAD_WRAPPER
assert "auth_fatal_rollback_failure = 1;" in AUTH_RELOAD_WRAPPER
assert "eloop_terminate();" in AUTH_RELOAD_WRAPPER
assert "auth_reload_configuration(rtapd, newconf)" in AUTH_RELOAD_HANDLER
assert "Radius_client_clear(rtapd);" not in AUTH_RELOAD_HANDLER
assert "Config_free(rtapd->conf);" not in AUTH_RELOAD_HANDLER
assert "Apd_free_stas(rtapd);" not in AUTH_RELOAD_HANDLER
assert "AUTH_CONFIG_RELOAD_ROLLBACK_FAILED" in AUTH_RELOAD_HANDLER
assert "AUTH_CONFIG_RELOAD_PREVIOUS_RESTORED" in AUTH_RELOAD_HANDLER
assert "auth_fatal_rollback_failure ? 1 : 0" in RTO
assert AUTH_CONFIG_RELOAD.index("ops->clear_radius(context);") < AUTH_CONFIG_RELOAD.index("ops->free_stations(context);")
assert AUTH_CONFIG_RELOAD.index("ops->set_config(context, candidate_config);") < AUTH_CONFIG_RELOAD.index("ops->init_radius(context);")
assert AUTH_CONFIG_RELOAD.index("ops->set_config(context, previous_config);") < AUTH_CONFIG_RELOAD.rindex("ops->init_radius(context);")
for marker in (
    "test_candidate_configuration_replaces_previous_only_after_ready",
    "test_candidate_failure_restores_previous_configuration",
    "test_failed_previous_restore_leaves_old_config_owned_and_reports_both_errors",
    "test_invalid_reload_is_rejected_without_mutating_active_config",
):
    assert marker in AUTH_CONFIG_RELOAD_TEST and marker + "()" in AUTH_CONFIG_RELOAD_TEST
assert "auth_config_reload_policy.h" in WORKFLOW
assert "tests/auth_config_reload_policy.c" in WORKFLOW
print("PASS: transactional RADIUS reload retains and restores active configuration")
