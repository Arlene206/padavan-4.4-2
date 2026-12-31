#!/usr/bin/env python3
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
PPPD = ROOT / "trunk/user/pppd/ppp-2.4.7/pppd"
PPTP = PPPD / "plugins/pptp"
OPTIONS = (PPPD / "options.c").read_text()
CALLFILE_POLICY = (PPPD / "pppd_callfile_path_policy.h").read_text()
PPTP_CTRL = (PPTP / "pptp_ctrl.c").read_text()
PHONE_POLICY = (PPTP / "pptp_phone_policy.h").read_text()
TEST = (PPPD / "tests/pppd_dial_number_path_policy.c").read_text()
PPPD_MAKE = (PPPD / "Makefile.linux").read_text()
PPTP_MAKE = (PPTP / "Makefile.linux").read_text()
WORKFLOW = (ROOT / ".github/workflows/pppd-dial-number-options-path.yml").read_text()
XY_WORKFLOW = (ROOT / ".github/workflows/xy-c1-firmware-validation.yml").read_text()

assert '#include "pppd_callfile_path_policy.h"' in OPTIONS
assert '#include "pptp_phone_policy.h"' in PPTP_CTRL

call_start = OPTIONS.index("static int\ncallfile(argv)")
call_end = OPTIONS.index("\n#ifdef PPP_FILTER", call_start)
callfile = OPTIONS[call_start:call_end]
assert "pppd_callfile_path_create(_PATH_PEERFILES, arg, &fname)" in callfile
assert "options_from_file(fname, 1, 1, 1)" in callfile
assert "free(fname);" in callfile
assert "strcat(" not in callfile
assert "slprintf(fname" not in callfile

assert "pppd_callfile_path_size(" in CALLFILE_POLICY
assert "peer_length == (size_t)-1" in CALLFILE_POLICY
assert "prefix_length > (size_t)-1 - peer_length - 1" in CALLFILE_POLICY
assert "pppd_callfile_peer_name_valid(" in CALLFILE_POLICY
assert "component[0] == '.' && component[1] == '.'" in CALLFILE_POLICY
assert "memcpy(path, prefix, prefix_length);" in CALLFILE_POLICY
assert "memcpy(path + prefix_length, peer_name, peer_length);" in CALLFILE_POLICY
assert "path[required_length - 1] = '\\0';" in CALLFILE_POLICY

open_start = PPTP_CTRL.index("PPTP_CALL * pptp_call_open(")
open_end = PPTP_CTRL.index("/*** pptp_call_close", open_start)
call_open = PPTP_CTRL[open_start:open_end]
assert "pptp_phone_number_copy(" in call_open
assert "packet.phone_len = hton16((u_int16_t)phone_length);" in call_open
assert "strncpy(packet.phone_num" not in call_open
assert "packet.phone_len = strlen(phonenr)" not in call_open
assert "length = strlen(phone_number);" in PHONE_POLICY
assert "if (length >= capacity)" in PHONE_POLICY
assert "length = capacity - 1;" in PHONE_POLICY
assert "memset(destination, 0, capacity);" in PHONE_POLICY
assert "destination[length] = '\\0';" in PHONE_POLICY

for case in (
    "test_pptp_phone_number_empty_and_zero_padding",
    "test_pptp_phone_number_exact_capacity_is_terminated",
    "test_pptp_phone_number_does_not_narrow_before_clamping",
    "test_callfile_path_join",
    "test_callfile_path_rejects_escape_components",
    "test_callfile_path_allows_non_parent_components",
    "test_callfile_path_size_checks_overflow",
):
    assert case in TEST

assert "pppd_callfile_path_policy.h" in PPPD_MAKE
assert "pptp_ctrl.o: pptp_ctrl.c pptp_phone_policy.h pptp_msg.h" in PPTP_MAKE
assert "$(CC) $(CFLAGS) -c -o $@ -fPIC pptp_ctrl.c" in PPTP_MAKE
assert "pppd_dial_number_path_policy.c" in WORKFLOW
assert "check_pppd_dial_number_options_path.py" in WORKFLOW
assert "-std=gnu89 -Wall -Wextra -Werror" in WORKFLOW
assert "-fsanitize=address,undefined" in WORKFLOW

for source_path in (
    ".github/workflows/pppd-dial-number-options-path.yml",
    "scripts/check_pppd_dial_number_options_path.py",
    "trunk/user/pppd/ppp-2.4.7/pppd/options.c",
    "trunk/user/pppd/ppp-2.4.7/pppd/pppd_callfile_path_policy.h",
    "trunk/user/pppd/ppp-2.4.7/pppd/Makefile.linux",
    "trunk/user/pppd/ppp-2.4.7/pppd/plugins/pptp/pptp_ctrl.c",
    "trunk/user/pppd/ppp-2.4.7/pppd/plugins/pptp/pptp_phone_policy.h",
    "trunk/user/pppd/ppp-2.4.7/pppd/plugins/pptp/Makefile.linux",
    "trunk/user/pppd/ppp-2.4.7/pppd/tests/pppd_dial_number_path_policy.c",
):
    assert f'- "{source_path}"' in XY_WORKFLOW

print("PPPD dial-number, peer-options path and XY-C1 source contract: PASS")
