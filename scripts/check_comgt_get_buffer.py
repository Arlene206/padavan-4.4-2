#!/usr/bin/env python3
"""Verify comgt never writes unbounded modem data into its fixed GET buffer."""

from pathlib import Path
import re

ROOT = Path(__file__).resolve().parents[1]
SOURCE = (ROOT / "trunk/user/comgt-0.32/comgt.c").read_text()
POLICY = (ROOT / "trunk/user/comgt-0.32/comgt_get_buffer_policy.h").read_text()
STRING_POLICY = (ROOT / "trunk/user/comgt-0.32/comgt_string_policy.h").read_text()
TEST = (ROOT / "trunk/user/comgt-0.32/tests/comgt_get_buffer_policy_test.c").read_text()
RUNNER = (ROOT / "trunk/user/comgt-0.32/tests/comgt_get_buffer_policy.sh").read_text()
WORKFLOW = (ROOT / ".github/workflows/comgt-get-buffer.yml").read_text()
XY_WORKFLOW = (ROOT / ".github/workflows/xy-c1-firmware-validation.yml").read_text()


def require(condition: bool, message: str) -> None:
    if not condition:
        raise SystemExit(f"comgt GET buffer contract: FAIL: {message}")


match = re.search(r"(?m)^void doget\(void\)\s*\{", SOURCE)
require(match is not None, "doget definition is missing")
end = SOURCE.index("\nvoid doprint(int channel)", match.start())
doget = SOURCE[match.start():end]

hard_match = re.search(r"(?m)^void gethardstring\(void\)\s*\{", SOURCE)
require(hard_match is not None, "gethardstring definition is missing")
hard_end = SOURCE.index("\n}\n", hard_match.start()) + 2
hard_string = SOURCE[hard_match.start():hard_end]
require("comgt_get_buffer_append(string, sizeof(string), &used, &truncated," in hard_string,
        "hard-string token bypasses the bounded append policy")
require('serror("Hard string too long",7);' in hard_string,
        "overlong hard-string tokens must fail closed")
require("string[a++]" not in hard_string and "string[a]=0" not in hard_string,
        "unbounded hard-string writes remain")

require('#include "comgt_get_buffer_policy.h"' in SOURCE,
        "production source does not include the bounded append policy")
require("size_t used = 0;" in doget and "int truncated=0;" in doget,
        "GET loop does not initialize bounded-buffer state")
require("comgt_get_buffer_append(string, sizeof(string), &used," in doget,
        "modem response bytes bypass the bounded append policy")
require("&truncated, (unsigned char)c)" in doget,
        "GET loop does not track discarded over-limit bytes")
require("if(goahead || truncated) resultcode= -1;" in doget,
        "GET timeout/truncation is not reported to script callers")
require("strcpy(stringvars[index],string);" in doget,
        "bounded response is not copied to the destination variable")
require("string[b++]" not in doget and "string[b]" not in doget,
        "unbounded GET writes remain in the input loop")

string_match = re.search(r"(?m)^void getstring\(void\)\s*\{", SOURCE)
require(string_match is not None, "getstring definition is missing")
string_end = SOURCE.index("\n/* Get a value, multiply by a hundred", string_match.start())
getstring = SOURCE[string_match.start():string_end]
compact_getstring = re.sub(r"\s+", "", getstring)
require('#include "comgt_string_policy.h"' in SOURCE,
        "production source does not include the bounded string policy")
for helper in ("comgt_string_append(", "comgt_string_append_n(",
               "comgt_string_append_char(", "comgt_string_appendf(",
               "comgt_string_copy("):
    require(helper in getstring, f"getstring bypasses {helper}")
for unsafe in ("strcat(", "strcpy(", "sprintf(", "string[p++]",
               "toto[a++]", "toto[c++]"):
    require(unsafe not in getstring, f"unbounded string composition remains: {unsafe}")
require("while((c=fgetc(fp))!=EOF)" in compact_getstring,
        "rpipe does not drain child output")
require("comgt_get_buffer_append(string,sizeof(string),&used,&truncated," in compact_getstring,
        "rpipe output does not use bounded storage")
require("line_complete" in getstring and "fgetc(fp)" in getstring,
        "rpipe must preserve the first-line result while draining trailing output")
require("if(truncated)" in compact_getstring and 'serror("String too long",7);' in getstring,
        "rpipe truncation is not reported after draining")
require("getcwd(string,sizeof(string))==NULL" in compact_getstring,
        "cwd expansion does not check bounded getcwd failure")
for marker in ("capacity - used - 1", "memmove(buffer + used, suffix, suffix_length)",
               "(size_t)written >= available", "errno = EOVERFLOW"):
    require(marker in STRING_POLICY, f"string policy is missing {marker}")
for marker in ("test_string_append_overflow_is_atomic",
               "test_string_copy_append_and_overlap", "test_formatted_append",
               "EOVERFLOW", "comgt bounded modem GET buffer regression"):
    require(marker in TEST, f"string composition regression is missing {marker}")

for marker in ("capacity == 0", "*used >= capacity", "*used == capacity - 1",
               "*truncated = 1", "buffer[*used] = '\\0'"):
    require(marker in POLICY, f"buffer policy is missing {marker}")
for marker in ("guarded.before", "guarded.after", "one_truncated",
               "errno == EINVAL", "bounded modem GET buffer regression"):
    require(marker in TEST, f"boundary regression is missing {marker}")
require("ASAN_OPTIONS=detect_leaks=1:abort_on_error=1" in RUNNER,
        "runner does not enable ASan")
require('python3 "$ROOT_DIR/scripts/check_comgt_get_buffer.py"' in RUNNER,
        "runner does not execute the source contract")

for path in (
    ".github/workflows/comgt-get-buffer.yml",
    "scripts/check_comgt_get_buffer.py",
    "trunk/user/comgt-0.32/comgt.c",
    "trunk/user/comgt-0.32/comgt_get_buffer_policy.h",
    "trunk/user/comgt-0.32/comgt_string_policy.h",
    "trunk/user/comgt-0.32/tests/**",
):
    require(WORKFLOW.count(f'"{path}"') == 2,
            f"dedicated workflow push/pull_request path filters missing {path}")
require('      - "trunk/user/comgt-0.32/**"' in XY_WORKFLOW,
        "comgt production directory is missing from XY-C1 production trigger")
require('      - "scripts/check_comgt_get_buffer.py"' in XY_WORKFLOW,
        "comgt source contract is missing from XY-C1 trigger")
require('      - ".github/workflows/comgt-get-buffer.yml"' in XY_WORKFLOW,
        "comgt host workflow is missing from XY-C1 trigger")

print("comgt bounded modem GET buffer source/workflow contract: PASS")
