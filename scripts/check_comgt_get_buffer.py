#!/usr/bin/env python3
"""Verify comgt never writes unbounded modem data into its fixed GET buffer."""

from pathlib import Path
import re

ROOT = Path(__file__).resolve().parents[1]
SOURCE = (ROOT / "trunk/user/comgt-0.32/comgt.c").read_text()
POLICY = (ROOT / "trunk/user/comgt-0.32/comgt_get_buffer_policy.h").read_text()
STRING_POLICY = (ROOT / "trunk/user/comgt-0.32/comgt_string_policy.h").read_text()
IO_POLICY = (ROOT / "trunk/user/comgt-0.32/comgt_io_policy.h").read_text()
WAITFOR_POLICY = (ROOT / "trunk/user/comgt-0.32/comgt_waitfor_policy.h").read_text()
TOKEN_POLICY = (ROOT / "trunk/user/comgt-0.32/comgt_token_policy.h").read_text()
DURATION_POLICY = (ROOT / "trunk/user/comgt-0.32/comgt_duration_policy.h").read_text()
INTEGER_POLICY = (ROOT / "trunk/user/comgt-0.32/comgt_integer_policy.h").read_text()
BAUD_POLICY = (ROOT / "trunk/user/comgt-0.32/comgt_baud_policy.h").read_text()
TEST = (ROOT / "trunk/user/comgt-0.32/tests/comgt_get_buffer_policy_test.c").read_text()
BAUD_TEST = (ROOT / "trunk/user/comgt-0.32/tests/comgt_baud_policy_test.c").read_text()
DURATION_TEST = (ROOT / "trunk/user/comgt-0.32/tests/comgt_duration_policy_test.c").read_text()
SLEEP_POLICY = (ROOT / "trunk/user/comgt-0.32/comgt_sleep_policy.h").read_text()
SLEEP_TEST = (ROOT / "trunk/user/comgt-0.32/tests/comgt_sleep_policy_test.c").read_text()
INTEGER_TEST = (ROOT / "trunk/user/comgt-0.32/tests/comgt_integer_policy_test.c").read_text()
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
string_end = SOURCE.index("\n/* Parse a time value into bounded hundredths of a second.", string_match.start())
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

io_match = re.search(r"(?m)^int getonebyte\(void\)\s*\{", SOURCE)
require(io_match is not None, "getonebyte definition is missing")
io_end = SOURCE.index("\n}\n", io_match.start()) + 2
getonebyte = SOURCE[io_match.start():io_end]
compact_getonebyte = re.sub(r"\s+", "", getonebyte)
require('#include "comgt_io_policy.h"' in SOURCE,
        "production source does not include the guarded COM select/read policy")
require("comgt_select_read_byte(comfd,&timeout,&ch)" in compact_getonebyte,
        "getonebyte bypasses the checked select/read helper")
require("unsigned char ch;" in getonebyte and "return((int)ch);" in compact_getonebyte,
        "serial bytes must be returned as unsigned octets")
require("if(status==0)return(-1);" in compact_getonebyte and
        "if(status<0)serror(" in compact_getonebyte,
        "getonebyte must distinguish no-data from fatal I/O errors")
require("FD_SET(" not in getonebyte and "select(" not in getonebyte and "read(" not in getonebyte,
        "raw select/read calls must remain behind the checked helper")
for marker in ("fd < 0", "fd >= FD_SETSIZE", "errno == EINTR",
               "errno == EAGAIN", "errno == EWOULDBLOCK",
               "received == 0", "errno = EIO", "FD_ISSET"):
    require(marker in IO_POLICY, f"COM select/read policy is missing {marker}")
for marker in ("test_comgt_select_read_byte_policy",
               "test_comgt_select_read_byte_rejects_bad_descriptors",
               "FD_SETSIZE", "0x80", "0xff", "errno == EBADF",
               "errno == EIO", "nonblocking serial select/read regression"):
    require(marker in TEST, f"COM select/read regression is missing {marker}")


for marker in ("comgt_write_byte_with", "written < 0 && errno == EINTR",
                "written == 1", "errno = EIO"):
    require(marker in IO_POLICY, f"COM serial write policy is missing {marker}")
require("comgt_write_byte(comfd,(unsignedchar)ch)" in
        re.sub(r"\s+", "", SOURCE),
        "writecom bypasses the EINTR-safe serial write helper")
for marker in ("test_comgt_write_byte_retries_interruption",
               "test_comgt_write_byte_reports_real_errors",
               "retry_once_writer", "errno == EPIPE",
               "errno == EIO"):
    require(marker in TEST, f"COM serial write regression is missing {marker}")


waitfor_match = re.search(r"(?m)^int dowaitfor\(void\)\s*\{", SOURCE)
require(waitfor_match is not None, "dowaitfor definition is missing")
waitfor_end = SOURCE.index("\n/* Parse script for", waitfor_match.start())
dowaitfor = SOURCE[waitfor_match.start():waitfor_end]
compact_waitfor = re.sub(r"\s+", "", dowaitfor)
require('#include "comgt_waitfor_policy.h"' in SOURCE,
        "production source does not include the bounded WAITFOR policy")
for marker in ("comgt_waitfor_init(&wait_state,ignorecase)",
               "comgt_waitfor_add_pattern(&wait_state,string)",
               "comgt_waitfor_feed_byte(&wait_state,(unsignedchar)c)",
               "if(match>=0)return(match)"):
    require(marker in compact_waitfor, f"dowaitfor bypasses {marker}")
for unsafe in ("strings[20][80]", "strcpy(strings[b],string)",
               "buffer[128]", "buffer[a]=buffer[a+1]"):
    require(unsafe not in dowaitfor, f"unsafe WAITFOR state remains: {unsafe}")
for marker in ("COMGT_WAITFOR_MAX_PATTERNS 20",
               "COMGT_WAITFOR_PATTERN_SIZE 80",
               "COMGT_WAITFOR_WINDOW_SIZE 127",
               "state->pattern_count >= COMGT_WAITFOR_MAX_PATTERNS",
               "length >= COMGT_WAITFOR_PATTERN_SIZE",
               "state->window_length < COMGT_WAITFOR_WINDOW_SIZE",
               "memmove(state->window, state->window + 1",
               "memcmp(state->window + state->window_length - length"):
    require(marker in WAITFOR_POLICY, f"WAITFOR policy is missing {marker}")
for marker in ("test_waitfor_pattern_boundaries",
               "test_waitfor_incremental_and_case_insensitive_match",
               "test_waitfor_sliding_window_and_partial_prefix",
               "errno == E2BIG", "errno == EOVERFLOW",
               "WAITFOR pattern bounds and matcher regression"):
    require(marker in TEST, f"WAITFOR regression is missing {marker}")


token_match = re.search(r"(?m)^int gettoken\(void\)\s*\{", SOURCE)
require(token_match is not None, "gettoken definition is missing")
token_end = SOURCE.index("\n/* shitfaced recursive value parser", token_match.start())
gettoken = SOURCE[token_match.start():token_end]
compact_gettoken = re.sub(r"\s+", "", gettoken)
require('#include "comgt_token_policy.h"' in SOURCE,
        "production source does not include the bounded token policy")
require(compact_gettoken.count("comgt_token_append(token,sizeof(token),&tokenp,") == 2,
        "both operator and ordinary tokens must use bounded append")
require("script[pc]!='\\0'" in compact_gettoken,
        "ordinary token parsing must stop at the script terminator")
require("token[tokenp++]" not in gettoken and "token[tokenp]" not in gettoken,
        "unbounded direct token writes remain")
for marker in ("*used >= capacity - 1", "token[*used] = '\\0'",
               "errno = EOVERFLOW", "errno = EINVAL"):
    require(marker in TOKEN_POLICY, f"token policy is missing {marker}")
for marker in ("test_token_append_preserves_capacity_and_terminator",
               "test_token_append_rejects_invalid_destinations",
               "errno == EOVERFLOW", "bounded token parser regression"):
    require(marker in TEST, f"token parser regression is missing {marker}")


print_match = re.search(r"(?m)^void doprint\(int channel\)\s*\{", SOURCE)
require(print_match is not None, "doprint definition is missing")
print_end = SOURCE.index("\nvoid doclose(void)", print_match.start())
doprint = SOURCE[print_match.start():print_end]
compact_print = re.sub(r"\s+", "", doprint)
require("comgt_string_append(msg,sizeof(msg),string)" in compact_print,
        "PRINT string fragments bypass bounded composition")
require('comgt_string_appendf(msg,sizeof(msg),"%ld",getvalue())' in compact_print,
        "PRINT numeric fragments bypass bounded formatting")
require("strcat(msg,string)" not in compact_print and
        'sprintf(string,"%ld",getvalue())' not in compact_print,
        "unbounded PRINT message composition remains")
require("if(msg[0]&&msg[strlen(msg)-1]=='\\n')" in compact_print,
        "empty LOG messages can index before the output buffer")

exec_match = re.search(r'(?m)^int doscript\(void\)\s*\{', SOURCE)
require(exec_match is not None, "doscript definition is missing")
exec_start = SOURCE.index('else if(strcmp(token,"exec")==0)', exec_match.start())
exec_end = SOURCE.index('\n    else if(strcmp(token,"exit")==0)', exec_start)
exec_branch = SOURCE[exec_start:exec_end]
compact_exec = re.sub(r"\s+", "", exec_branch)
require('comgt_string_copy(msg,sizeof(msg),"exec ")' in exec_branch and
        'comgt_string_append(msg,sizeof(msg),string)' in compact_exec,
        "EXEC prefix/command must use bounded composition")
require("strcat(msg,string)" not in compact_exec,
        "unbounded EXEC command composition remains")
for marker in ("test_command_output_composition_boundaries",
               "exec ab", "1234567",
               "comgt command/output composition bounds regression"):
    require(marker in TEST, f"command/output regression is missing {marker}")


main_match = re.search(r"(?m)^int main\(int argc,char \*\*argv\)\s*\{", SOURCE)
require(main_match is not None, "main definition is missing")
main_body = SOURCE[main_match.start():]
compact_main = re.sub(r"\s+", "", main_body)
require("comgt_string_copy(device,sizeof(device),devenv)" in compact_main,
        "COMGTDEVICE is copied without a destination bound")
require("comgt_string_copy(device,sizeof(device),optarg)" in compact_main,
        "-d device argument is copied without a destination bound")
require("comgt_string_copy(scriptfile,sizeof(scriptfile),argv[optind++])" in compact_main,
        "script filename argument is copied without a destination bound")
require('comgt_string_appendf(msg,sizeof(msg),"Script file: %s",scriptfile)' in main_body,
        "script filename status message is not formatted with a bound")
require('comgt_string_copy(scriptfilepath,sizeof(scriptfilepath),"/etc/comgt/")' in main_body and
        "comgt_string_append(scriptfilepath,sizeof(scriptfilepath),scriptfile)" in compact_main,
        "fallback /etc/comgt path is assembled without bounds")
for unsafe in ("strcpy(device,devenv)", "strcpy(device,optarg)",
               "strcpy(scriptfile,argv[optind++])",
               'strcpy(scriptfilepath,"/etc/comgt/")',
               "strcat(scriptfilepath,scriptfile)"):
    require(unsafe not in compact_main, f"unbounded command-line path operation remains: {unsafe}")
for marker in ("test_path_buffer_composition_boundaries",
               "/etc/ab", "command-line path bounds regression"):
    require(marker in TEST, f"path composition regression is missing {marker}")


require("comgt_string_copy(token,sizeof(token),string)" in re.sub(r"\s+", "", SOURCE),
        "COM speed string is copied into token without a size check")
require("strcpy(token,string)" not in re.sub(r"\s+", "", SOURCE),
        "unbounded COM speed token copy remains")
require("COM speed specification too long" in SOURCE,
        "overlong COM speed token does not fail closed")
for marker in ("test_com_speed_token_copy_bounds",
               "guarded_com_token", "sizeof(guarded.token) - 1",
               "errno == EOVERFLOW", "COM speed token copy regression"):
    require(marker in TEST, f"COM speed token regression is missing {marker}")


require('fprintf(stdout,"Can\'t open device %s' in SOURCE,
        "device-open error must use a fixed printf format")
require("printf(msg)" not in SOURCE,
        "user-controlled diagnostic text is still used as a printf format")
require("comgt_string_append(msg,sizeof(msg),argv[aa])" in re.sub(r"\s+", "", SOURCE),
        "verbose argv values are appended without a length check")
require("comgt_string_appendf(msg,sizeof(msg),\"Opened %s as FD %d\"" in SOURCE,
        "device-open success message is not formatted with bounds")
for marker in ("test_diagnostic_append_treats_percent_as_data",
               "device:%n%s%%", "untrusted diagnostic composition regression"):
    require(marker in TEST, f"untrusted diagnostic regression is missing {marker}")


printwhere_match = re.search(r"(?m)^void printwhere\(void\)\s*\{", SOURCE)
require(printwhere_match is not None, "printwhere definition is missing")
printwhere_end = SOURCE.index("\n/* Write a null-terminated string", printwhere_match.start())
printwhere = SOURCE[printwhere_match.start():printwhere_end]
compact_printwhere = re.sub(r"\s+", "", printwhere)
require('comgt_string_appendf(msg,sizeof(msg),"@%04d ",pc)' in printwhere and
        "comgt_string_append_n(msg,sizeof(msg),script+a,line_length)" in compact_printwhere,
        "long script source lines bypass bounded diagnostic composition")
require("msg[c++]" not in printwhere and "sprintf(msg" not in printwhere,
        "unbounded script-context diagnostic writes remain")

dump_match = re.search(r"(?m)^void dodump\(void\)\s*\{", SOURCE)
require(dump_match is not None, "dodump definition is missing")
dump_end = SOURCE.index("\n/* Report script errors and quit */", dump_match.start())
dodump = SOURCE[dump_match.start():dump_end]
compact_dump = re.sub(r"\s+", "", dodump)
require('comgt_string_copy(lmsg,sizeof(lmsg),"$  = \\"")' in dodump and
        "comgt_string_append_n(lmsg,sizeof(lmsg),value,copy_length)" in compact_dump and
        'comgt_string_append(lmsg,sizeof(lmsg),"\\"")' in dodump,
        "string-variable dump can overflow while adding labels/quotes")
require('sprintf(lmsg,"$  = \\"%s\\""' not in dodump,
        "unbounded string-variable dump format remains")

error_match = re.search(r"(?m)^void serror\(char \*text, int exitcode\)\s*\{", SOURCE)
require(error_match is not None, "serror definition is missing")
error_end = SOURCE.index("\nvoid skipspaces(void)", error_match.start())
serror = SOURCE[error_match.start():error_end]
compact_error = re.sub(r"\s+", "", serror)
require("column>(int)sizeof(lmsg)-9" in compact_error and
        "caret+1]=0;" in compact_error,
        "error caret position is not clamped to lmsg capacity")
require('comgt_string_appendf(lmsg,sizeof(lmsg),"Error @%d, line %d, ",pc,line)' in serror and
        "comgt_string_append_n(lmsg,sizeof(lmsg),text,text_length)" in compact_error,
        "dynamic error message text bypasses bounded composition")
require("lmsg[a+8]" in serror and "(size_t)(a+8)<sizeof(lmsg)-1" in compact_error,
        "tab alignment can index outside error caret buffer")
for marker in ("test_long_diagnostic_text_is_bounded",
               "long diagnostic truncation regression", "@123 ab..."):
    require(marker in TEST, f"long diagnostic regression is missing {marker}")


require("comgt_string_copy(device,sizeof(device),string)" in re.sub(r"\s+", "", SOURCE),
        "script-provided COM device name bypasses bounded path copy")
require("strcpy(device,string)" not in re.sub(r"\s+", "", SOURCE),
        "script-controlled COM device path still uses strcpy")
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

baud_match = re.search(r"(?m)^void doset\(void\)\s*\{", SOURCE)
require(baud_match is not None, "doset definition is missing")
baud_end = SOURCE.index("\nvoid dogoto", baud_match.start())
doset = SOURCE[baud_match.start():baud_end]
compact_doset = re.sub(r"\s+", "", doset)
require('#include "comgt_baud_policy.h"' in SOURCE and
        "comgt_baud_parse(token,&a,&b)" in compact_doset,
        "set com does not use the checked baud-rate parser")
require('comgt_string_appendf(cspeed,sizeof(cspeed),"%d",a)' in compact_doset and
        'sprintf(cspeed,"%d",a)' not in doset and
        "a=10*a+" not in compact_doset,
        "baud rate must be bounded before arithmetic and destination formatting")
for marker in ("4000000U", "(4000000U - digit) / 10U",
               "errno = ERANGE", "*suffix_offset = offset"):
    require(marker in BAUD_POLICY, f"baud policy is missing {marker}")
for marker in ("test_valid_rates_and_suffix_offsets",
               "test_oversized_rates_fail_without_changing_outputs",
               "test_invalid_arguments", "4000001n81",
               "9999999999999999999n81"):
    require(marker in BAUD_TEST, f"baud regression is missing {marker}")
require("Run COMGT baud-rate overflow regression" in WORKFLOW,
        "dedicated baud overflow regression is not run by CI")
require(WORKFLOW.count('"trunk/user/comgt-0.32/comgt_baud_policy.h"') == 2,
        "baud policy path missing from both workflow triggers")

duration_match = re.search(r"(?m)^unsigned long getdvalue\(void\)\s*\{", SOURCE)
require(duration_match is not None, "getdvalue definition is missing")
duration_end = SOURCE.index("\nvoid dolet", duration_match.start())
getdvalue = SOURCE[duration_match.start():duration_end]
compact_getdvalue = re.sub(r"\s+", "", getdvalue)
require('#include "comgt_duration_policy.h"' in SOURCE and
        "comgt_duration_parse(token,&centiseconds)" in compact_getdvalue,
        "time values do not use the checked duration parser")
require('sscanf(token,"%f",&f)' not in getdvalue and "f+=0.00001" not in getdvalue,
        "uninitialized/unchecked floating-point conversion remains")
for marker in ("strtod(token, &end)", "*end != '\\0'", "seconds != seconds",
               "seconds < 0.0", "(double)INT_MAX + 1.0"):
    require(marker in DURATION_POLICY, f"duration policy is missing {marker}")

senddelay_match = re.search(r"else if\(strcmp\(token,\"senddelay\"\)==0\)\s*\{", SOURCE)
require(senddelay_match is not None, "senddelay branch is missing")
senddelay_end = SOURCE.index("\n  }", senddelay_match.start()) + 4
senddelay = SOURCE[senddelay_match.start():senddelay_end]
compact_senddelay = re.sub(r"\s+", "", senddelay)
require("comgt_duration_to_microseconds(getdvalue(),&microseconds)" in compact_senddelay and
        "senddelay=microseconds" in compact_senddelay and
        "10000L*getdvalue()" not in compact_senddelay,
        "senddelay conversion is not overflow-checked")

script_match = re.search(r"(?m)^int doscript\(void\)\s*\{", SOURCE)
require(script_match is not None, "doscript definition is missing")
script_end = SOURCE.index("\nint main(", script_match.start())
doscript = SOURCE[script_match.start():script_end]
compact_script = re.sub(r"\s+", "", doscript)
require(("unsignedlongduration;" in compact_script or
         "unsignedlongduration,htime_value;" in compact_script) and
        "longmicroseconds;" in compact_script,
        "sleep/flash do not retain a wide checked duration")
require("comgt_duration_to_microseconds(duration,&microseconds)" in compact_script and
        "dormir((unsignedlong)microseconds)" in compact_script,
        "flash microsecond conversion is not checked")
require("if(duration<10000UL)dormir(10000UL*duration);" in compact_script and
        "comgt_sleep_seconds(duration/100UL)" in compact_script,
        "short and long sleeps do not use bounded delay conversions")
require("dormir(10000L*a)" not in compact_script and "sleep(a/100)" not in compact_script,
        "legacy narrowed duration arithmetic remains")

dormir_start = SOURCE.index("void dormir(unsigned long microsecs) {")
dormir_end = SOURCE.index("\n}", dormir_start) + 2
dormir_body = SOURCE[dormir_start:dormir_end]
require("comgt_sleep_microseconds(microsecs)" in re.sub(r"\s+", "", dormir_body) and
        "select(" not in dormir_body,
        "modem pacing sleep can return early on EINTR")
require("comgt_sleep_seconds(duration/100UL)" in compact_script and
        "sleep((unsignedint)(duration/100UL))" not in compact_script,
        "long COMGT sleep still loses its remaining delay on signals")
for marker in ("errno != EINTR", "request = remaining",
               "remaining.tv_sec == 0 && remaining.tv_nsec == 0",
               "remaining.tv_nsec >= 1000000000L"):
    require(marker in SLEEP_POLICY, f"signal-resilient sleep policy is missing {marker}")
for marker in ("test_sleep_restarts_with_reported_remaining_time",
               "test_sleep_retries_repeated_interruptions",
               "test_sleep_accepts_interruption_after_deadline",
               "test_sleep_preserves_non_interruption_errors",
               "test_sleep_rejects_invalid_arguments_and_overflow"):
    require(marker in SLEEP_TEST, f"sleep regression is missing {marker}")


for marker in ("comgt_htime_value(const struct timespec *now",
               "comgt_htime_set(const struct timespec *now",
               "(unsigned long)now->tv_sec - start_seconds"):
    require(marker in DURATION_POLICY, f"monotonic htime policy is missing {marker}")
require("test_monotonic_htime_anchor_and_progress" in DURATION_TEST and
        "test_monotonic_htime_invalid_samples" in DURATION_TEST,
        "monotonic htime boundary regression is missing")
htime_match = re.search(r"(?m)^unsigned long htime\(void\)\s*\{", SOURCE)
require(htime_match is not None, "htime implementation is missing")
htime_end = SOURCE.index("\nvoid dormir(", htime_match.start())
htime_body = SOURCE[htime_match.start():htime_end]
require("clock_gettime(CLOCK_MONOTONIC" in htime_body and
        "comgt_htime_value(&monotonic_now,hstart,hset,&value)" in
        re.sub(r"\s+", "", htime_body) and
        "gettimeofday" not in htime_body,
        "htime must use CLOCK_MONOTONIC, not wall-clock time")
require("comgt_htime_set(&monotonic_now, 0UL, &hstart, &hset)" in SOURCE and
        "comgt_htime_set(&monotonic_now, htime_value," in SOURCE,
        "htime anchors are not initialized/reset from monotonic samples")

for marker in ("comgt_time_before(unsigned long now, unsigned long deadline)",
               "remaining <= ULONG_MAX / 2UL"):
    require(marker in DURATION_POLICY, f"wrap-safe deadline policy is missing {marker}")
require("test_wrap_safe_deadline_comparison" in DURATION_TEST,
        "wrap-around deadline regression is missing")
compact_source = re.sub(r"\s+", "", SOURCE)
require(compact_source.count("comgt_time_before(htime(),timeout)") == 2 and
        "comgt_time_before(now,timequiet)" in compact_source and
        "comgt_time_before(now,timeout)" in compact_source,
        "wait/get deadline comparisons are not wrap-safe")
require("htime()<timeout" not in compact_source and
        "now>=timeout" not in compact_source and
        "now>=timequiet" not in compact_source,
        "raw absolute deadline comparisons remain")

for marker in ("test_decimal_values_and_legacy_precision",
               "test_bad_values_fail_closed_and_preserve_output",
               "test_microsecond_conversion_bounds", "0.00999", "1e2",
               "21474836.48", "LONG_MAX"):
    require(marker in DURATION_TEST, f"duration regression is missing {marker}")
require("Run COMGT duration parsing regression" in WORKFLOW,
        "dedicated duration regression is not run by CI")
require(WORKFLOW.count('"trunk/user/comgt-0.32/comgt_duration_policy.h"') == 2,
        "duration policy path missing from both workflow triggers")

integer_match = re.search(
    r'else if\(strcmp\(token,"val"\)==0 \|\| strcmp\(token,"atol"\)==0\)\s*\{',
    SOURCE)
require(integer_match is not None, "val/atol integer function is missing")
integer_end = SOURCE.index("\n    else serror", integer_match.start())
integer_branch = SOURCE[integer_match.start():integer_end]
compact_integer_branch = re.sub(r"\s+", "", integer_branch)
require('#include "comgt_integer_policy.h"' in SOURCE and
        "comgt_atol_parse(string,&p)" in compact_integer_branch and
        "atol(string)" not in compact_integer_branch,
        "val/atol still uses unchecked atol()")
for marker in ("strtol(text, NULL, 10)", "errno == ERANGE",
               "*value = (unsigned long)parsed"):
    require(marker in INTEGER_POLICY, f"checked integer policy is missing {marker}")
for marker in ("test_atol_compatible_decimal_prefixes", "test_long_boundaries",
               "test_overflow_fails_without_changing_output",
               "test_invalid_arguments", "LONG_MAX", "LONG_MIN"):
    require(marker in INTEGER_TEST, f"string integer regression is missing {marker}")
require("Run COMGT checked string-to-integer regression" in WORKFLOW,
        "integer regression is not run by CI")
require(WORKFLOW.count('"trunk/user/comgt-0.32/comgt_integer_policy.h"') == 2,
        "integer policy path missing from both workflow triggers")

print("comgt bounded modem GET buffer source/workflow contract: PASS")
