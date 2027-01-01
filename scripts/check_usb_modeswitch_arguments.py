#!/usr/bin/env python3
"""Enforce the usb_modeswitch bounded command-line message contract."""
from pathlib import Path
import re
import sys

ROOT = Path(__file__).resolve().parents[1]
SOURCE = ROOT / "trunk/user/usb-modeswitch/usb_modeswitch.c"
HEADER = ROOT / "trunk/user/usb-modeswitch/usb_modeswitch.h"
POLICY = ROOT / "trunk/user/usb-modeswitch/usb_modeswitch_argument_policy.h"
MESSAGE_POLICY = ROOT / "trunk/user/usb-modeswitch/usb_modeswitch_message_alloc_policy.h"
DRIVER_POLICY = ROOT / "trunk/user/usb-modeswitch/usb_modeswitch_driver_policy.h"
RESET_POLICY = ROOT / "trunk/user/usb-modeswitch/usb_modeswitch_reset_policy.h"
TRANSFER_POLICY = ROOT / "trunk/user/usb-modeswitch/usb_modeswitch_transfer_policy.h"
SUCCESS_POLICY = ROOT / "trunk/user/usb-modeswitch/usb_modeswitch_success_policy.h"
SIGNAL_POLICY = ROOT / "trunk/user/usb-modeswitch/usb_modeswitch_signal_policy.h"
MAKEFILE = ROOT / "trunk/user/usb-modeswitch/Makefile"
TEST = ROOT / "trunk/user/usb-modeswitch/tests/argument_bounds.c"
WORKFLOW = ROOT / ".github/workflows/usb-modeswitch-argument-bounds.yml"
DISPATCHER_SOURCE = ROOT / "trunk/user/usb-modeswitch/dispatcher.c"
DISPATCHER_POLICY = ROOT / "trunk/user/usb-modeswitch/usb_modeswitch_dispatcher_argument_policy.h"
UDEV_WRAPPER = ROOT / "trunk/user/usb-modeswitch/usb_modeswitch.sh"


def fail(message: str) -> None:
    print(f"USB modeswitch argument source check: FAIL: {message}", file=sys.stderr)
    raise SystemExit(1)


source = SOURCE.read_text()
header = HEADER.read_text()
policy = POLICY.read_text()
message_policy = MESSAGE_POLICY.read_text()
driver_policy = DRIVER_POLICY.read_text()
reset_policy = RESET_POLICY.read_text()
transfer_policy = TRANSFER_POLICY.read_text()
success_policy = SUCCESS_POLICY.read_text()
signal_policy = SIGNAL_POLICY.read_text()
makefile = MAKEFILE.read_text()
test = TEST.read_text()
workflow = WORKFLOW.read_text()
dispatcher = DISPATCHER_SOURCE.read_text()
dispatcher_policy = DISPATCHER_POLICY.read_text()
udev_wrapper = UDEV_WRAPPER.read_text()

if '#include "usb_modeswitch_argument_policy.h"' not in source:
    fail("production usb_modeswitch.c does not include the bounded argument helper")

normalized_source = re.sub(r"\s+", " ", source)

if '#include "usb_modeswitch_signal_policy.h"' not in source:
    fail("production usb_modeswitch.c does not include the async-safe SIGTERM policy")
if "signal(SIGTERM, usb_modeswitch_termination_handler);" not in normalized_source:
    fail("SIGTERM must use the dedicated async-safe termination handler")
if "release_usb_device" in source:
    fail("the old SIGTERM callback still performs unsafe libusb/stdio cleanup")
if "usb_modeswitch_termination_handler(int signal_number)" not in signal_policy or \
   "_exit(128 + signal_number);" not in signal_policy:
    fail("SIGTERM handler must use only _exit with a failure status")
handler_body = signal_policy.split("usb_modeswitch_termination_handler(int signal_number)", 1)[1]
handler_body = handler_body.split("}", 1)[0]
for forbidden in ("libusb_", "fprintf(", "printf(", "SHOW_PROGRESS", "close_all(", "free("):
    if forbidden in handler_body:
        fail(f"SIGTERM handler calls non-async-safe operation: {forbidden}")
if "exit" in handler_body.replace("_exit", ""):
    fail("SIGTERM handler must not call exit() from signal context")
if "test_sigterm_handler_uses_async_safe_termination" not in test or \
   "USB modeswitch SIGTERM handler async-safe termination policy: PASS" not in test:
    fail("SIGTERM termination policy must have a fork/wait regression")
if "usb_modeswitch_signal_policy.h" not in makefile:
    fail("usb_modeswitch Makefile does not depend on the SIGTERM policy header")


if "usb_modeswitch_parse_integer(const char *text, int base," not in policy:
    fail("strict full-token numeric parser is missing")
if "errno == ERANGE" not in policy or "end == text" not in policy:
    fail("numeric parser must reject empty input and strtol overflow")
if "#include <ctype.h>" not in policy or \
   "isspace((unsigned char)text[0])" not in policy:
    fail("numeric parser must reject leading whitespace before strtol normalization")
if "parse_numeric_option(char option, const char *text, int base," not in source:
    fail("CLI numeric parser wrapper is missing")
for option, base, minimum, maximum, destination in (
    ("v", 16, "0", "0xffff", "DefaultVendor"),
    ("p", 16, "0", "0xffff", "DefaultProduct"),
    ("V", 16, "0", "0xffff", "TargetVendor"),
    ("P", 16, "-1", "0xffff", "TargetProduct"),
    ("C", 16, "0", "0xff", "TargetClass"),
    ("m", 16, "0", "0xff", "MessageEndpoint"),
    ("w", 10, "0", "INT_MAX", "ReleaseDelay"),
    ("r", 16, "0", "0xff", "ResponseEndpoint"),
    ("F", 10, "0", "INT_MAX", "PantechMode"),
    ("s", 10, "0", "INT_MAX", "CheckSuccess"),
    ("b", 10, "0", "0xff", "busnum"),
    ("g", 10, "0", "0xff", "devnum"),
    ("i", 16, "-1", "0xff", "Interface"),
    ("u", 16, "-1", "0xff", "Configuration"),
    ("a", 16, "-1", "0xff", "AltSetting"),
):
    expected = (
        f"parse_numeric_option('{option}', optarg, {base}, " +
        f"{minimum}, {maximum}, &{destination})"
    )
    if expected not in normalized_source:
        fail(f"-{option} numeric option is missing strict range validation")
if re.search(r"\b(?:strtol|strtoul|atoi|atol)\s*\(\s*optarg", source):
    fail("readArguments still uses an unchecked numeric optarg parser")
for parameter in (
    "TargetVendor", "TargetProduct", "TargetClass", "DefaultVendor",
    "DefaultProduct", "PantechMode", "MessageEndpoint", "ReleaseDelay",
    "ResponseEndpoint", "ResetUSB", "CheckSuccess", "Interface",
    "Configuration", "AltSetting",
):
    if f'parse_config_numeric_parameter(configFilename, "{parameter}"' not in normalized_source:
        fail(f"{parameter} configuration value lacks strict parsing")
if "int ResetUSB=0, CheckSuccess=0;" not in source:
    fail("ResetUSB and CheckSuccess must not narrow numeric settings to char")
if "wait_for_release_delay(void)" not in source or "wait_for_release_delay();" not in source:
    fail("release delay call sites must use the safe delay helper")
if "usleep(ReleaseDelay*1000)" in normalized_source or "ReleaseDelay * 1000" in normalized_source:
    fail("release delay still multiplies signed milliseconds by 1000")
if "sleep(seconds)" not in source or "usleep(microseconds)" not in source:
    fail("release delay must split whole seconds and sub-second microseconds")
if "test_numeric_option_parser_policy" not in test or "test_release_delay_split_policy" not in test:
    fail("numeric parser and release-delay regression tests are missing")


for helper in (
    "usb_modeswitch_usb_id_is_valid(int value)",
    "usb_modeswitch_class_is_valid(int value)",
    "usb_modeswitch_format_usb_id(char *destination, size_t destination_size,",
):
    if helper not in policy:
        fail(f"USB descriptor width helper is missing: {helper}")
if "return value >= 0 && value <= 0xffff;" not in policy:
    fail("USB vendor/product IDs must be limited to unsigned 16-bit values")
if "return value >= 0 && value <= 0xff;" not in policy:
    fail("USB interface class must be limited to an unsigned 8-bit value")
if "destination_size < 5U" not in policy or 'snprintf(destination, destination_size, "%04x"' not in policy:
    fail("product ID formatter must preflight the 5-byte destination and write four hex digits")

main_id_guard = source.index("if (!usb_modeswitch_usb_id_is_valid(DefaultVendor)")
target_id_format = source.index("usb_modeswitch_format_usb_id(TargetProductList")
default_id_format = source.index("usb_modeswitch_format_usb_id(DefaultProductList")
usb_open = source.index("libusb_init(&ctx)")
default_lookup = source.index("dev = search_devices(&numDefaults")
if not (main_id_guard < target_id_format < usb_open and
        main_id_guard < usb_open < default_id_format < default_lookup):
    fail("USB descriptor ID/class ranges must precede libusb; each product list must be formatted before its device lookup")

config_copy_call = (
    "usb_modeswitch_copy_config_line(Str, sizeof(Str), token)"
)
file_copy_call = (
    "read_config_line_or_abort(file, Str, sizeof(Str))"
)
if normalized_source.count(file_copy_call) != 2:
    fail("both config-file/stdin reads must use the complete-line reader")
if "fgets(Str, LINE_DIM-1, file)" in normalized_source:
    fail("config-file/stdin parser still silently splits overlong lines")
if "usb_modeswitch_read_config_line" not in policy:
    fail("bounded config-file line reader is missing")
if "next = fgetc(stream)" not in policy or "if (next == '\\0')" not in policy:
    fail("config-file line reader must count bytes and reject embedded NUL input")
if "length = strlen(destination)" in policy:
    fail("config-file line reader must not use strlen() to count input bytes")
if "status == -3" not in source or "embedded NUL byte" not in source:
    fail("production parser must abort explicitly on embedded NUL config lines")
if normalized_source.count(config_copy_call) != 2:
    fail("both embedded -f config token copies must use the bounded line helper")
if "strncpy(Str,token,LINE_DIM-1)" in normalized_source:
    fail("embedded -f config parsing still uses an unterminated fixed-buffer copy")
if "embedded configuration line exceeds" not in source:
    fail("oversized embedded config lines must abort before partial parsing")
if "usb_modeswitch_copy_config_line" not in policy:
    fail("bounded embedded config line helper is missing")
for option, destination in (
    ("M", "MessageContent"),
    ("2", "MessageContent2"),
    ("3", "MessageContent3"),
):
    call = (
        f"usb_modeswitch_copy_message_argument({destination}, "
        f"sizeof({destination}), optarg)"
    )
    if call not in normalized_source:
        fail(f"-{option} does not use a capacity-aware copy into {destination}")
    if f"case '{option}':" not in source:
        fail(f"-{option} parser case is missing")

if "length >= destination_size" not in policy or "memcpy(destination, source, length + 1)" not in policy:
    fail("bounded helper must reject full-capacity strings and copy the terminator")
if "if (ret < 0)" not in source or "ret = readArguments(argc, argv);" not in source:
    fail("main does not stop before device I/O when argument parsing rejects an oversized value")
if "if (longConfig == NULL)" not in source:
    fail("embedded config allocation failure is not checked")
if "usb_modeswitch_duplicate_string(Str, malloc)" not in source:
    fail("configuration line storage must use the injectable checked allocator")
if "usb_modeswitch_duplicate_string(const char *source," not in policy:
    fail("checked configuration line allocation helper is missing")

product_list_copy = "listcopy = usb_modeswitch_duplicate_string(productList, malloc);"
if product_list_copy not in source:
    fail("search_devices must duplicate the product list through the checked allocator")
product_list_call = source.index(product_list_copy)
product_list_null = source.index("if (listcopy == NULL)", product_list_call)
device_list_call = source.index("device_count = libusb_get_device_list(ctx, &devs);", product_list_null)
product_list_error = source[device_list_call:source.index("for (device_index = 0; device_index < device_count; device_index++)", device_list_call)]
if not product_list_call < product_list_null < device_list_call:
    fail("product-list allocation must be checked before acquiring the USB device list")
if "free(listcopy);" not in product_list_error or "libusb_free_device_list(devs, 1);" not in product_list_error or "abortExit();" not in product_list_error:
    fail("libusb device-list acquisition failure must release the product-list copy before aborting")

if "usb_modeswitch_config_parameter_slot_available" not in policy or \
   "test_config_parameter_capacity_policy" not in test:
    fail("configuration parameter inventory capacity policy must be regression tested")
reader_start = source.index("char* ReadParseParam(const char* FileName, char *VariableName)")
reader_end = source.index("// Now checking for parameters", reader_start)
reader = source[reader_start:reader_end]
reader_loop = reader.index("while (token != NULL)")
reader_capacity = reader.index(
    "usb_modeswitch_config_parameter_slot_available(", reader_loop
)
reader_abort = reader.index("abortExit();", reader_capacity)
reader_store = reader.index(
    "ConfigBuffer[numLines] = usb_modeswitch_duplicate_string(Str, malloc);",
    reader_capacity
)
if not reader_loop < reader_capacity < reader_abort < reader_store:
    fail("ReadParseParam must reject excess stored parameters before indexing ConfigBuffer")
if "while (token != NULL && numLines < MAXLINES)" in reader:
    fail("ReadParseParam must not silently stop reading when ConfigBuffer is full")


check_success_signature = (
    "int checkSuccess()" + chr(10) + "{" + chr(10) +
    chr(9) + "int ret, i = 0;"
)
if check_success_signature not in source:
    fail("checkSuccess() must initialize its target-search counter when no original-device loop runs")
if "for (i=i; i < CheckSuccess; i++)" not in source:
    fail("checkSuccess() target search must retain the prior original-device poll count")

if "usb_modeswitch_original_device_probe_result(" not in success_policy or \
   "claim_status == no_device_status" not in success_policy or \
   "release_status == no_device_status" not in success_policy or \
   "claim_status != success_status" not in success_policy or \
   "release_status != success_status" not in success_policy:
    fail("only LIBUSB_ERROR_NO_DEVICE may prove the original USB device vanished")
check_success_start = source.index("int checkSuccess()")
check_success_end = source.index("int write_bulk(", check_success_start)
check_success = source[check_success_start:check_success_end]
claim_call = check_success.index("ret = libusb_claim_interface(devh, Interface);")
release_guard = check_success.index("if (ret == LIBUSB_SUCCESS)", claim_call)
release_call = check_success.index("release_ret = libusb_release_interface(devh, Interface);", release_guard)
probe_call = check_success.index("usb_modeswitch_original_device_probe_result(", release_call)
probe_error = check_success.index("if (probe_result == USB_MODESWITCH_ORIGINAL_PROBE_ERROR)", probe_call)
probe_failure_return = check_success.index("return 0;", probe_error)
if not claim_call < release_guard < release_call < probe_call < probe_error < probe_failure_return:
    fail("checkSuccess must release only a successfully claimed interface and fail closed on unknown probe errors")
if "USB_MODESWITCH_ORIGINAL_PROBE_VANISHED" not in check_success:
    fail("checkSuccess must reserve original-device disappearance for the dedicated policy result")

read_arguments_start = source.index("int readArguments(int argc, char **argv)")
read_arguments_end = source.index("int main(", read_arguments_start)
read_arguments = source[read_arguments_start:read_arguments_end]
if read_arguments.count("usb_modeswitch_config_source_is_allowed(config_source_seen)") != 3 or \
   read_arguments.count("config_source_seen++;") != 3:
    fail("all -c, -f and -t paths must reject a second cached configuration source")
for option in ("case 'c':", "case 'f':", "case 't':"):
    option_start = read_arguments.index(option)
    next_case = read_arguments.find("case " + chr(39), option_start + len(option))
    option_body = read_arguments[option_start:next_case if next_case >= 0 else len(read_arguments)]
    if "usb_modeswitch_config_source_is_allowed(config_source_seen)" not in option_body:
        fail(f"{option} must enforce the single configuration source contract")
if "usb_modeswitch_config_source_is_allowed" not in policy or \
   "test_config_source_uniqueness_policy" not in test:
    fail("configuration source uniqueness must have a shared regression-tested policy")

if "usb_modeswitch_copy_config_string" not in policy or \
   "test_config_string_copy_policy" not in test:
    fail("bounded configuration string copy helper must have regression coverage")
if "usb_modeswitch_copy_config_string(" not in header or \
   "sizeof(Str)" not in header or "strcpy(Str, TempPP)" in header:
    fail("ParseParamString must use a destination-capacity-aware copy")

if "Usage: usb_modeswitch [<params>] [-c filename | -f text | -t]" not in source:
    fail("CLI usage synopsis must include every supported config input form")
if "Abort" + chr(92) * 2 + "n" in header:
    fail("ParseParamString diagnostic must use a real newline escape")

config_string_destinations = (
    "TargetProductList", "MessageContent", "MessageContent2", "MessageContent3",
)
for destination in config_string_destinations:
    declaration = re.search(
        rf"\bchar\s+{destination}\s*\[\s*LINE_DIM\s*\]\s*;",
        source,
    )
    call = f"ParseParamString(configFilename, {destination})"
    if declaration is None or normalized_source.count(call) != 1:
        fail(
            f"{destination} must be a single LINE_DIM array destination "
            "for ParseParamString"
        )
if normalized_source.count("ParseParamString(configFilename,") != len(
    config_string_destinations
):
    fail("unexpected ParseParamString destination or missing config string field")

allocation_call = source.index("ConfigBuffer[numLines] = usb_modeswitch_duplicate_string(Str, malloc);")
allocation_null = source.index("if (ConfigBuffer[numLines] == NULL)", allocation_call)
allocation_abort = source.index("abortExit();", allocation_null)
line_count_increment = source.index("numLines++;", allocation_abort)
if not allocation_call < allocation_null < allocation_abort < line_count_increment:
    fail("configuration parser must abort on allocation failure before publishing the line count")
if "could not allocate memory for configuration line" not in source:
    fail("configuration allocation failure must be reported explicitly")

if '#include "usb_modeswitch_message_alloc_policy.h"' not in source:
    fail("production message buffers do not use the checked allocation policy")
message_allocation_call = (
    "usb_modeswitch_allocate_message_buffers( &Messages, MSG_DIM, LINE_DIM, calloc, free)"
)
if message_allocation_call not in normalized_source:
    fail("production message buffer vector is not allocated through the complete-vector helper")
if "Messages = (char**) calloc(MSG_DIM, sizeof(char*));" in source or \
   "Messages[i] = (char*) calloc(LINE_DIM, sizeof(char));" in source:
    fail("production message buffers still dereference unchecked calloc results")
if "usb_modeswitch_allocate_message_buffers(char ***messages," not in message_policy or \
   "if (allocated[i] == NULL)" not in message_policy or \
   "release(allocated[--i]);" not in message_policy or \
   "*messages = allocated;" not in message_policy:
    fail("message allocation helper must release partial state before publishing the complete vector")
if "usb_modeswitch_message_alloc_policy.h" not in makefile:
    fail("usb_modeswitch Makefile does not depend on the message allocation policy header")

if "usb_modeswitch_first_interface_altsetting_is_valid" not in policy:
    fail("first interface alternate-setting descriptor guard is missing from policy")

for line in source.splitlines():
    if line.strip() == "libusb_get_device_descriptor(dev, &descriptor);":
        fail("USB device descriptor query result must be checked before reading descriptor fields")

for line in source.splitlines():
    if line.strip() == "libusb_open(dev, &devh);":
        fail("libusb_open result must be checked before using or closing its handle")
if source.count("ret = libusb_open(dev, &devh);") != 3:
    fail("all device open paths must check the libusb status before using the handle")
open_sites = [match.start() for match in re.finditer(
    r"ret = libusb_open\(dev, &devh\);", source
)]
if len(open_sites) != 3:
    fail("all three device-open call sites must retain explicit result checks")
target_open = open_sites[2]
target_description = source.index("deviceDescription();", target_open)
if source.index("if (ret == LIBUSB_SUCCESS && devh != NULL)", target_open) > target_description:
    fail("verbose target description must only use a successfully opened handle")

default_descriptor_guard = source.index(
    "if (libusb_get_device_descriptor(dev, &descriptor) < 0)"
)
default_class_read = source.index("defaultClass = descriptor.bDeviceClass")
if default_descriptor_guard > default_class_read:
    fail("default device descriptor fields must only be read after a successful libusb query")

description_start = source.index("void deviceDescription ()")
description_end = source.index("/* Auxiliary function used by the wrapper */", description_start)
description = source[description_start:description_end]
if "if (libusb_get_device_descriptor(dev, &descriptor) < 0)" not in description:
    fail("deviceDescription must handle failed device descriptor reads")
if any(f'strcpy({name}, "read error");' not in description
       for name in ("imanufact", "iproduct", "iserial")):
    fail("deviceDescription must initialize every display field after descriptor failure")
if description.count("DESCR_MAX - 1") < 3 or \
   description.count("[DESCR_MAX - 1] = '\\0';") < 6:
    fail("USB string descriptor buffers must reserve explicit NUL terminators before strstr/printing")

detach_start = source.index("int detachDrivers()")
detach_end = source.index("int sendMessage", detach_start)
detach = source[detach_start:detach_end]
if "config_status = libusb_get_active_config_descriptor(dev, &config);" not in detach or \
   "usb_modeswitch_interface_array_is_valid(" not in detach or \
   "libusb_free_config_descriptor(config);" not in detach:
    fail("detachDrivers must validate active configuration results and release descriptors")

if "usb_modeswitch_all_interface_altsettings_are_valid(" not in policy or \
   "usb_modeswitch_all_interface_altsettings_are_valid(" not in detach or \
   "usb_modeswitch_read_active_config_altsettings" not in source or \
   "test_detach_driver_altsetting_preflight_policy" not in test:
    fail("driver detachment must preflight every interface alternate-setting array")
preflight_start = detach.index("if (!usb_modeswitch_all_interface_altsettings_are_valid(")
preflight_abort = detach.index("abortExit();", preflight_start)
driver_loop = detach.index("for (i = 0; i < config->bNumInterfaces; i++)", preflight_abort)
driver_query = detach.index("libusb_kernel_driver_active(devh, interface_number)", driver_loop)
if not preflight_start < preflight_abort < driver_loop < driver_query:
    fail("all-interface descriptor preflight must abort before any kernel-driver query")
if "Skipping interface entry" in detach:
    fail("malformed interface descriptors must not be silently skipped during driver enumeration")
reader_start = source.index("usb_modeswitch_read_active_config_altsettings(")
reader_end = source.index("int detachDrivers()", reader_start)
reader_body = source[reader_start:reader_end]
if "config->interface[interface_index].num_altsetting" not in reader_body or \
   "config->interface[interface_index].altsetting" not in reader_body:
    fail("active-config reader must expose each interface's actual alternate-setting array")
invalid_config_start = detach.index("if (!usb_modeswitch_interface_array_is_valid(")
invalid_config_end = detach.index("for (i = 0; i < config->bNumInterfaces; i++)", invalid_config_start)
invalid_config_branch = detach[invalid_config_start:invalid_config_end]
if "abortExit();" not in invalid_config_branch or "return 2;" in invalid_config_branch:
    fail("detachDrivers must abort mode switching on active-configuration lookup failure, not treat it as platform-not-supported")
if "libusb_free_config_descriptor(config);\n\t\t\t\treturn 2;" not in detach:
    fail("detachDrivers must release the config descriptor before the unsupported-driver return")

if '#include "usb_modeswitch_driver_policy.h"' not in source or \
   "usb_modeswitch_driver_error_is_disconnect" not in driver_policy or \
   "test_driver_disconnect_error_policy" not in test:
    fail("driver disconnect error policy must be shared by production and regression tests")
query_disconnect = detach.index(
    "if (usb_modeswitch_driver_error_is_disconnect("
)
query_disconnect_free = detach.index(
    "libusb_free_config_descriptor(config);", query_disconnect
)
query_disconnect_abort = detach.index("abortExit();", query_disconnect_free)
query_generic_error = detach.index("if (ret < 0)", query_disconnect)
if not query_disconnect < query_disconnect_free < query_disconnect_abort < query_generic_error:
    fail("kernel-driver query must abort on disconnect after releasing the active configuration")

detach_call = detach.index("ret = libusb_detach_kernel_driver(devh, interface_number)")
detach_disconnect = detach.index(
    "if (usb_modeswitch_driver_error_is_disconnect(", detach_call
)
detach_disconnect_free = detach.index(
    "libusb_free_config_descriptor(config);", detach_disconnect
)
detach_disconnect_abort = detach.index("abortExit();", detach_disconnect_free)
detach_success = detach.index("if (ret == 0)", detach_call)
if not detach_call < detach_disconnect < detach_disconnect_free < detach_disconnect_abort < detach_success:
    fail("kernel-driver detach must abort on disconnect before accepting or continuing the result")

if '#include "usb_modeswitch_reset_policy.h"' not in source or \
   "usb_modeswitch_reset_error_is_terminal" not in reset_policy or \
   "test_reset_terminal_error_policy" not in test:
    fail("USB reset retry policy must be shared by production and regression tests")
if "int resetUSB(void);" not in header or "int resetUSB(void)" not in source:
    fail("USB reset status-returning definition and public declaration must agree")
reset_start = source.index("int resetUSB(void)")
reset_end = source.index("wait_for_release_delay", reset_start)
reset = source[reset_start:reset_end]
reset_call = reset.index("success = libusb_reset_device(devh);")
reset_terminal = reset.index(
    "if (usb_modeswitch_reset_error_is_terminal(", reset_call
)
reset_break = reset.index("break;", reset_terminal)
reset_retry_limit = reset.index("if (bpoint > 100)", reset_terminal)
reset_result = reset.index("usb_modeswitch_reset_result_is_successful(", reset_retry_limit)
reset_close = reset.index("libusb_close(devh);", reset_result)
reset_null = reset.index("devh = NULL;", reset_close)
if not reset_call < reset_terminal < reset_break < reset_retry_limit < reset_result < reset_close < reset_null:
    fail("USB reset must stop retrying terminal errors, classify the final result and close the handle")
if "return reset_status ? 0 : -1;" not in reset[reset_result:]:
    fail("USB reset must return failure for unsupported or retry-exhausted reset attempts")
main_reset_gate = source.index("if (ResetUSB && resetUSB() != 0)")
main_reset_return = source.index("return EXIT_FAILURE;", main_reset_gate)
main_success_check = source.rindex("if (CheckSuccess)")
if not main_reset_gate < main_reset_return < main_success_check:
    fail("USB reset failures must abort before mode-switch success detection")
if "test_reset_result_policy" not in test or \
   "USB modeswitch reset terminal-error and outcome policy: PASS" not in test:
    fail("USB reset outcome classification requires a regression decision table")
if "usb_modeswitch_reset_result_is_successful" not in reset_policy:
    fail("USB reset result classification must be shared by production and tests")


option_case = 'case "$1" in' + chr(10) + chr(9) + '--*)'
if 'if [ $(expr "$1" : "--.*") ]; then' in udev_wrapper or \
   option_case not in udev_wrapper:
    fail("udev wrapper must distinguish -- options from ordinary device-path arguments")

if '#include "usb_modeswitch_transfer_policy.h"' not in source or \
   "usb_modeswitch_transfer_error_is_disconnect" not in transfer_policy or \
   "test_transfer_disconnect_error_policy" not in test:
    fail("transfer disconnect policy must be shared by production and regression tests")
if "usb_modeswitch_bulk_read_error_is_stall" not in transfer_policy or \
   "usb_modeswitch_bulk_read_retry_available" not in transfer_policy or \
   "test_bulk_read_stall_retry_budget_policy" not in test:
    fail("synchronous bulk response-stall retry-budget regression is missing")

if "usb_modeswitch_bulk_write_is_complete" not in transfer_policy or \
   "test_bulk_write_completion_policy" not in test:
    fail("complete bulk-write policy regression is missing")
if "usb_modeswitch_bulk_read_is_complete" not in transfer_policy or \
   "test_bulk_read_completion_policy" not in test:
    fail("complete command-status read policy regression is missing")

write_bulk_start = source.index("int write_bulk(")
write_bulk_end = source.index("int read_bulk(", write_bulk_start)
write_bulk = source[write_bulk_start:write_bulk_end]
if "usb_modeswitch_bulk_write_is_complete(ret, length)" not in write_bulk:
    fail("write_bulk must report success only when the complete message was transferred")
send_message_start = source.index("int sendMessage(char* message, int count)")
send_message_end = source.index("int checkSuccess()", send_message_start)
send_message = source[send_message_start:send_message_end]
write_call = send_message.index("ret = write_bulk(MessageEndpoint, ByteString, message_length);")
device_guard = send_message.index("if (ret == LIBUSB_ERROR_NO_DEVICE)", write_call)
complete_guard = send_message.index("usb_modeswitch_bulk_write_is_complete(ret, message_length)", device_guard)
failure_return = send_message.index("return -1;", complete_guard)
success_return = send_message.index("return 0;", failure_return)
if not write_call < device_guard < complete_guard < failure_return < success_return:
    fail("sendMessage must reject every failed or short bulk write before reporting success")
if "Message exchange failed; abort switching without claiming success" not in source:
    fail("generic message errors must not be reported as device disappearance or switch success")
switch_send_start = source.index("int switchSendMessage ()")
switch_send_end = source.index("int switchConfiguration", switch_send_start)
switch_send = source[switch_send_start:switch_send_end]
response_branch = switch_send.index("if (strstr(Messages[i], cmdHead) != NULL)")
response_end = switch_send.index('SHOW_PROGRESS(output,"\\n");', response_branch)
response_body = switch_send[response_branch:response_end]
read_label = response_body.index("retry_response:")
read_call = response_body.index("read_bulk(ResponseEndpoint, ByteString, 13)")
retry_policy = response_body.index("usb_modeswitch_bulk_read_retry_available(")
clear_response = response_body.index("libusb_clear_halt(devh, ResponseEndpoint)", retry_policy)
clear_failure = response_body.index("if (clear_status != 0)", clear_response)
retry_read = response_body.index("goto retry_response;", clear_failure)
read_complete = response_body.index("if (!usb_modeswitch_bulk_read_is_complete(ret, 13))", retry_read)
read_abort = response_body.index("goto failure;", read_complete)
read_status = response_body.index('SHOW_PROGRESS(output,", status %d", ByteString[12]);', read_abort)
if not response_branch < response_end or not read_label < read_call < retry_policy < clear_response < clear_failure < retry_read < read_complete < read_abort < read_status:
    fail("a response PIPE must retry only the current read and require all 13 CSW bytes before status access")
if "goto retry;" in switch_send or "\nretry:" in switch_send:
    fail("response recovery must not replay earlier UFI message writes")
if "LIBUSB_ERROR_PIPE" not in response_body or "MessageEndpoint" in response_body:
    fail("bulk-read retry must use LIBUSB_ERROR_PIPE and clear ResponseEndpoint only")
if "goto failure;" not in response_body[clear_failure:retry_read]:
    fail("failed response endpoint halt recovery must abort without another read")

send_message_start = source.index("int sendMessage(char* message, int count)")
send_message_end = source.index("int checkSuccess()", send_message_start)
send_message = source[send_message_start:send_message_end]
if send_message.count("return 1;") != 1 or "return -1;" not in send_message:
    fail("sendMessage must distinguish physical device disappearance from local/transfer failure")
switch_send_start = source.index("int switchSendMessage ()")
switch_send_end = source.index("int switchConfiguration", switch_send_start)
switch_send = source[switch_send_start:switch_send_end]
for required in ("send_status == 1", "send_status < 0", "goto device_gone;", "goto failure;", "return 2;", "return -1;"):
    if required not in switch_send:
        fail("switchSendMessage must separate device disappearance from message-exchange failure")
main_start = source.index("int main(int argc, char **argv)")
main_end = source.index("/* Get descriptor strings", main_start)
main_body = source[main_start:main_end]
if main_body.count("message_status = switchSendMessage();") != 5 or "switchSendMessage();" in main_body.replace("message_status = switchSendMessage();", ""):
    fail("main must capture every message-send result")
message_failure_gate = main_body.index("if (message_status < 0)")
configuration_start = main_body.index("if (Configuration > 0)")
if message_failure_gate > configuration_start or "return EXIT_FAILURE;" not in main_body[message_failure_gate:configuration_start]:
    fail("message exchange failures must terminate before configuration or success detection")
configuration_start = source.index("int switchConfiguration ()")
configuration_end = source.index("int switchAltSetting ()", configuration_start)
configuration_body = source[configuration_start:configuration_end]
if not (configuration_body.index("if (!devh)") < configuration_body.index("libusb_set_configuration")):
    fail("switchConfiguration must reject a missing device handle before libusb calls")
alt_start = source.index("int switchAltSetting ()")
alt_end = source.index("void switchHuaweiMode", alt_start)
alt_body = source[alt_start:alt_end]
if not (alt_body.index("if (!devh)") < alt_body.index("libusb_claim_interface")):
    fail("switchAltSetting must reject a missing device handle before libusb calls")

if "if (devh != NULL && (Configuration > 0 || AltSetting > -1) && !ResetUSB)" not in main_body:
    fail("post-switch cleanup must not close a NULL libusb device handle")
if "int post_switch_status = 0;" not in main_body:
    fail("configuration and alternate-setting outcomes need a main status accumulator")
configuration_result = main_body.index("if (switchConfiguration())")
configuration_failure = main_body.index("post_switch_status = -1;", configuration_result)
alt_result = main_body.index("if (!switchAltSetting())")
alt_failure = main_body.index("post_switch_status = -1;", alt_result)
post_switch_gate = main_body.index("if (post_switch_status < 0)")
reset_start = main_body.index("if (ResetUSB && resetUSB() != 0)")
reset_failure_return = main_body.index("return EXIT_FAILURE;", reset_start)
reset_success_check = main_body.rindex("if (CheckSuccess)")
if not reset_start < reset_failure_return < reset_success_check:
    fail("requested USB reset failure must abort before success detection")
if not configuration_result < configuration_failure < alt_result < alt_failure < post_switch_gate < reset_start:
    fail("configuration/alternate-setting failures must abort before reset and success detection")
if "currentConfigVal == Configuration" not in main_body[configuration_result:configuration_failure]:
    fail("configuration must be verified after the switch before reporting success")
alt_start = source.index("int switchAltSetting ()")
alt_end = source.index("void switchHuaweiMode", alt_start)
alt_body = source[alt_start:alt_end]
set_alt = alt_body.index("libusb_set_interface_alt_setting")
release_alt = alt_body.index("release_ret = libusb_release_interface", set_alt)
release_check = alt_body.index("if (release_ret < 0)", release_alt)
if not set_alt < release_alt < release_check:
    fail("alternate-setting success requires a successful interface release")
if "return 0;" not in alt_body[release_check:] or "return 1;" not in alt_body[release_check:]:
    fail("alternate-setting result must fail closed on release errors")
if "usb_modeswitch_configuration_already_active_is_terminal(" not in success_policy:
    fail("already-active configuration must use the follow-up action policy")
if "test_configuration_already_active_secondary_action_policy" not in test or \
   "USB modeswitch already-active configuration preserves follow-up actions: PASS" not in test:
    fail("already-active configuration follow-up action decision table is missing")
already_active_marker = main_body.index("Target configuration %d already active.")
terminal_decision = main_body.index(
    "usb_modeswitch_configuration_already_active_is_terminal(", already_active_marker
)
alt_follow_up = main_body.index("if (post_switch_status == 0 && AltSetting != -1)", terminal_decision)
already_active_body = main_body[already_active_marker:alt_follow_up]
normalized_already_active = re.sub(r"\s+", " ", already_active_body)
expected_terminal_gate = "if (usb_modeswitch_configuration_already_active_is_terminal( AltSetting != -1, ResetUSB, CheckSuccess)) { close_all(); exit(0); }"
if expected_terminal_gate not in normalized_already_active:
    fail("already-active configuration may exit only when AltSetting, ResetUSB and CheckSuccess are all absent")
    fail("already-active configuration may exit only when AltSetting, ResetUSB and CheckSuccess are all absent")
if not already_active_marker < terminal_decision < alt_follow_up:
    fail("already-active configuration decision must precede, not bypass, requested follow-up actions")

action_start = source.index("void switchActionMode ()")
action_end = source.index("void switchSequansMode()", action_start)
action_mode = source[action_start:action_end]
action_transfer_count = (
    action_mode.count("libusb_control_transfer(") +
    action_mode.count("usb_interrupt_io(")
)
action_guard_count = action_mode.count("check_mobile_action_transfer(")
if action_transfer_count == 0 or action_guard_count != action_transfer_count:
    fail("every MobileAction control and interrupt transfer must check disconnect before the next request")
guard_start = source.index("check_mobile_action_transfer(int ret)")
guard_end = source.index("void switchActionMode ()", guard_start)
guard = source[guard_start:guard_end]
guard_disconnect = guard.index("usb_modeswitch_transfer_error_is_disconnect(")
guard_abort = guard.index("abortExit();", guard_disconnect)
if not guard_disconnect < guard_abort or "LIBUSB_ERROR_NO_DEVICE" not in guard:
    fail("MobileAction disconnect must abort through shared resource cleanup")

fatal_switch_functions = (
    ("void switchHuaweiMode ()", "void switchSierraMode ()"),
    ("void switchSierraMode ()", "void switchGCTMode ()"),
    ("void switchGCTMode ()", "void switchKobilMode()"),
    ("void switchKobilMode()", "void switchQisdaMode ()"),
    ("void switchQisdaMode ()", "void switchQuantaMode()"),
    ("void switchQuantaMode()", "void switchBlackberryMode ()"),
    ("void switchBlackberryMode ()", "void switchPantechMode()"),
    ("void switchPantechMode()", "#define EP_OUT"),
    ("void switchSequansMode()", "void switchCiscoMode()"),
)
for function_start, function_end in fatal_switch_functions:
    function_begin = source.index(function_start)
    function_finish = source.index(function_end, function_begin)
    function_body = source[function_begin:function_finish]
    if "Abort" not in function_body or "abortExit();" not in function_body:
        fail(f"{function_start} must route its fatal transfer errors through abortExit")
    if "exit(0);" in function_body:
        fail(f"{function_start} must not report success on a fatal transfer error")

sony_start = source.index("int switchSonyMode ()")
sony_end = source.index("int detachDrivers()", sony_start)
sony = source[sony_start:sony_end]
sony_initial_failure = sony.index(
    'fprintf(stderr, "Error: Sony control message failed (error %d). Abort'
)
sony_initial_abort = sony.index("abortExit();", sony_initial_failure)
sony_initial_else = sony.index("} else", sony_initial_failure)
if not sony_initial_failure < sony_initial_abort < sony_initial_else:
    fail("Sony first control-transfer failure must run shared cleanup and report failure")
if "exit(0);" in sony:
    fail("Sony control-transfer failure must not exit with success before cleanup")

if "config->interface[i].altsetting[0].bInterfaceNumber" not in detach or \
   "libusb_kernel_driver_active(devh, interface_number)" not in detach or \
   "libusb_detach_kernel_driver(devh, interface_number)" not in detach:
    fail("detachDrivers must use each descriptor's bInterfaceNumber, not its array index")
if "libusb_kernel_driver_active(devh, 0)" in detach:
    fail("detachDrivers must not probe a hard-coded interface zero before reading the active configuration")

config_start = source.index("int get_current_config_value()")
config_end = source.index("int get_interface_class()", config_start)
active_config_reader = source[config_start:config_end]
if "usb_modeswitch_interface_array_is_valid(" not in active_config_reader or \
   "usb_modeswitch_altsetting_array_is_valid(" not in active_config_reader:
    fail("get_current_config_value must validate interface and first alternate-setting arrays before returning")

endpoint_start = source.index("int find_first_bulk_endpoint(int direction)")
endpoint_end = source.index("int get_current_config_value()", endpoint_start)
endpoint_reader = source[endpoint_start:endpoint_end]
if "usb_modeswitch_altsetting_array_is_valid(" not in endpoint_reader or \
   "usb_modeswitch_endpoint_array_is_valid(" not in endpoint_reader:
    fail("bulk endpoint discovery must validate alternate-setting and endpoint arrays")

interface_start = source.index("int get_interface_class()")
interface_end = source.index("\n\n/*", interface_start)
interface_reader = source[interface_start:interface_end]
if "usb_modeswitch_altsetting_array_is_valid(" not in interface_reader:
    fail("interface class lookup must skip missing alternate-setting descriptors")
class_guard = source.index("usb_modeswitch_first_interface_altsetting_is_valid(")
search_devices_class_guard = source.index(
    "if (!usb_modeswitch_first_interface_altsetting_is_valid(", source.index("struct libusb_device* search_devices(")
)
search_devices_class_validation = source[
    search_devices_class_guard:source.index("ifaceClass =", search_devices_class_guard)
]
if "usb_modeswitch_scan_error_status(config_status)" not in search_devices_class_validation or \
   "scan_error == 0" not in search_devices_class_validation:
    fail("failed or malformed target-class configuration descriptors must mark enumeration incomplete")
if "USB_MODESWITCH_SCAN_STRUCTURE_ERROR (-99)" not in policy or \
   "test_device_descriptor_scan_failure_policy" not in test:
    fail("configuration-descriptor scan failure status regression is missing")
class_access = source.index("config->interface[0].altsetting[0].bInterfaceClass", class_guard)
class_free = source.index("libusb_free_config_descriptor(config)", class_guard)
if not class_guard < class_free < class_access:
    fail("first interface alternate-setting fields must be validated before dereference and released on both paths")
if "goto NextToken;" not in source[class_guard:class_access]:
    fail("a missing or failed interface descriptor must not count as a target-class match")

if "usb_modeswitch_interface_array_is_valid" not in policy or \
   "usb_modeswitch_altsetting_array_is_valid" not in policy:
    fail("MBIM interface and alternate-setting structural checks are missing")
if "usb_modeswitch_altsetting_array_is_valid(int altsetting_count," not in policy or \
   "return altsetting_count > 0 && altsettings != NULL;" not in policy:
    fail("MBIM alternate-setting counts must remain signed and strictly positive")
if "usb_modeswitch_device_list_is_valid(ssize_t device_count," not in policy or \
   "return device_count >= 0 && devices != NULL;" not in policy:
    fail("libusb device-list count and pointer validator is missing")

mbim_start = source.index("int findMBIMConfig(int vendor, int product, int mode)")
mbim_end = source.index("int resetUSB(void)", mbim_start)
mbim = source[mbim_start:mbim_end]

if "ssize_t device_count;" not in mbim or \
   "device_count = libusb_get_device_list(ctx, &devs);" not in mbim or \
   "usb_modeswitch_device_list_is_valid(device_count, devs)" not in mbim:
    fail("MBIM scan must validate the device-list result and pointer before enumeration")

if "usb_modeswitch_mbim_device_matches(" not in mbim or \
   "mode == SEARCH_BUSDEV" not in mbim or \
   "matched_device = 1;" not in mbim:
    fail("MBIM scan must filter requested VID/PID in both default and bus/device modes")
if "return matched_device ? -1 : 0;" not in mbim:
    fail("MBIM scan must distinguish an unobserved VID/PID from a matched device with no MBIM configuration")
if "unsigned int expected_vendor" not in policy or \
   "return device_vendor == expected_vendor &&" not in policy:
    fail("MBIM device matching policy must always compare vendor and product IDs")
if "test_mbim_device_match_policy" not in test:
    fail("MBIM default and bus/device VID/PID filter regression is missing")

if "for (device_index = 0; device_index < (size_t)device_count; device_index++)" not in mbim or \
   "for (interface_index = 0;" not in mbim:
    fail("MBIM device and interface loops must use independent bounded indices")
if "devs[device_index]" not in mbim or "config->interface[interface_index]" not in mbim:
    fail("MBIM nested enumeration is not using the independent loop indices")
if "int i = 0, j;" in mbim or "for (i = 0; i < config->bNumInterfaces; i++)" in mbim:
    fail("MBIM interface iteration must not overwrite the outer device-list index")
if "return USB_MODESWITCH_MBIM_SCAN_ERROR;" not in mbim or \
   "exit(usb_modeswitch_mbim_scan_failed(mbim_config) ?" not in source:
    fail("MBIM device/descriptor query failures must remain distinct from a normal no-match result")
if "USB_MODESWITCH_MBIM_SCAN_ERROR" not in policy or \
   "test_mbim_scan_error_result_policy" not in test:
    fail("MBIM scan error status policy regression is missing")

for required in (
    "libusb_get_device_descriptor(dev, &descriptor) < 0",
    "config_status = libusb_get_config_descriptor(dev, j, &config)",
    "usb_modeswitch_interface_array_is_valid(",
    "usb_modeswitch_all_interface_altsettings_are_valid(",
    "usb_modeswitch_read_active_config_altsettings",
    "libusb_free_device_list(devs, 1);",
):
    if required not in mbim:
        fail(f"findMBIMConfig must validate and release MBIM descriptor state: {required}")
if mbim.index("libusb_get_device_descriptor(dev, &descriptor) < 0") > mbim.index("descriptor.idVendor"):
    fail("findMBIMConfig must reject failed device descriptor reads before matching IDs")
if mbim.index("usb_modeswitch_interface_array_is_valid(") > mbim.index("config->bConfigurationValue"):
    fail("findMBIMConfig must validate interface arrays before reading configuration metadata")
mbim_preflight = mbim.index(
    "if (!usb_modeswitch_all_interface_altsettings_are_valid("
)
mbim_preflight_error = mbim.index("scan_error = 1;", mbim_preflight)
mbim_preflight_release = mbim.index(
    "libusb_free_config_descriptor(config);", mbim_preflight_error
)
mbim_preflight_continue = mbim.index("continue;", mbim_preflight_release)
mbim_interface_loop = mbim.index("for (interface_index = 0;", mbim_preflight_continue)
if not (
    mbim_preflight < mbim_preflight_error < mbim_preflight_release <
    mbim_preflight_continue < mbim_interface_loop
):
    fail("MBIM configuration must validate every alternate-setting array before class matching")
if "usb_modeswitch_read_active_config_altsettings(size_t interface_index," not in source:
    fail("MBIM all-interface preflight callback is missing")

if "usb_modeswitch_mbim_match_allowed(int scan_error)" not in policy or \
   "usb_modeswitch_mbim_match_allowed(scan_error)" not in mbim or \
   "usb_modeswitch_mbim_match_allowed(1)" not in test:
    fail("MBIM success must be gated on a complete descriptor scan")
mbim_class_hit = mbim.index(
    "if (config->interface[interface_index].altsetting[0].bInterfaceClass == 2"
)
mbim_match_guard = mbim.index(
    "if (!usb_modeswitch_mbim_match_allowed(scan_error))", mbim_class_hit
)
mbim_config_release = mbim.index(
    "libusb_free_config_descriptor(config);", mbim_class_hit
)
mbim_match_guard = mbim.index(
    "if (!usb_modeswitch_mbim_match_allowed(scan_error))", mbim_class_hit
)
mbim_error_release = mbim.index(
    "libusb_free_device_list(devs, 1);", mbim_match_guard
)
mbim_error_return = mbim.index(
    "return USB_MODESWITCH_MBIM_SCAN_ERROR;", mbim_error_release
)
mbim_success_release = mbim.index(
    "libusb_free_device_list(devs, 1);", mbim_error_return
)
mbim_success_return = mbim.index(
    "return result_config;", mbim_success_release
)
if not (
    mbim_class_hit < mbim_config_release < mbim_match_guard <
    mbim_error_release < mbim_error_return < mbim_success_release <
    mbim_success_return
):
    fail("MBIM match must release descriptor/list state and reject incomplete scans before success")

search_devices_start = source.index("struct libusb_device* search_devices(")
if "ssize_t device_count, device_index;" not in source or \
   "device_count = libusb_get_device_list(ctx, &devs);" not in source or \
   "for (device_index = 0; device_index < device_count; device_index++)" not in source:
    fail("search_devices must bound USB enumeration by libusb's returned device count")
if "usb_modeswitch_device_list_is_valid(device_count, devs)" not in source:
    fail("search_devices must reject a failed or NULL libusb device list")
if "libusb_ref_device(right_dev)" not in source or "libusb_free_device_list(devs, 1);" not in source:
    fail("search_devices must retain its selected device and release the enumerated device list")
if "libusb_unref_device(search_device_reference);" not in source or \
   "search_device_reference = NULL;" not in source:
    fail("selected libusb device reference must be released during replacement and close_all cleanup")
if "candidate_dev = devs[device_index];" not in source or "while ((dev = devs[i++]) != NULL)" in source:
    fail("search_devices must not keep a global pointer into a freed device-list array")
if "test_device_list_result_validation" not in test:
    fail("libusb device-list count/pointer regression is missing")

search_devices_end = source.index("/* Autodetect bulk endpoints", search_devices_start)
search_devices_body = source[search_devices_start:search_devices_end]
descriptor_query = search_devices_body.index(
    "descriptor_status = libusb_get_device_descriptor(candidate_dev, &descriptor);"
)
descriptor_error_guard = search_devices_body.index(
    "usb_modeswitch_device_descriptor_query_failed(descriptor_status)", descriptor_query
)
descriptor_error_state = search_devices_body.index(
    "scan_error = descriptor_status;", descriptor_error_guard
)
descriptor_error_continue = search_devices_body.index("continue;", descriptor_error_state)
descriptor_vendor_read = search_devices_body.index("descriptor.idVendor", descriptor_error_continue)
if not descriptor_query < descriptor_error_guard < descriptor_error_state < descriptor_error_continue < descriptor_vendor_read:
    fail("search_devices must record descriptor failures as an incomplete scan before skipping device metadata")

bus_filter = search_devices_body.index("if (mode == SEARCH_BUSDEV)")
bus_filter_continue = search_devices_body.index("continue;", bus_filter)
if not bus_filter < bus_filter_continue < descriptor_query:
    fail("bus/device searches must filter unrelated devices before descriptor queries")

if "USB_MODESWITCH_DEVICE_SCAN_ERROR" not in policy or \
   "test_device_descriptor_scan_failure_policy" not in test:
    fail("incomplete USB descriptor-scan result policy regression is missing")
for call_marker in (
    "usb_modeswitch_device_scan_result_is_error(targetDeviceCount)",
    "usb_modeswitch_device_scan_result_is_error(numDefaults)",
    "usb_modeswitch_device_scan_result_is_error(found)",
    "usb_modeswitch_device_scan_result_is_error(newTargetCount)",
):
    if call_marker not in source:
        fail(f"search_devices caller does not stop on incomplete enumeration: {call_marker}")
message_allocation_if = source.index("if (usb_modeswitch_allocate_message_buffers(")
message_allocation_abort = source.index("abortExit();", message_allocation_if)
first_message_endpoint = source.index("if (!MessageEndpoint)", message_allocation_abort)
if not message_allocation_if < message_allocation_abort < first_message_endpoint:
    fail("message allocation failure must abort before endpoint discovery or message use")
close_all_start = source.index("void close_all()")
close_all_end = source.index("void abortExit()", close_all_start)
close_all = source[close_all_start:close_all_end]
if "if (Messages)" not in close_all or "free(Messages[i]);" not in close_all:
    fail("close_all must tolerate a failed vector allocation and release complete vectors")
if "strncpy(MessageContent, optarg, LINE_DIM)" in source:
    fail("MessageContent command-line copy remains unterminated at full capacity")


if '#include "usb_modeswitch_dispatcher_argument_policy.h"' not in dispatcher:
    fail("dispatcher does not include the safe Tcl argument serializer")
if "usb_modeswitch_append_tcl_argument(char *buffer, size_t buffer_size," not in dispatcher_policy:
    fail("Tcl argument hex-serialization policy helper is missing")
if "hex_digits[byte >> 4]" not in dispatcher_policy or "hex_digits[byte & 0x0f]" not in dispatcher_policy:
    fail("Tcl argument serializer must encode every input byte as a two-digit hex escape")
dispatcher_normalized = re.sub(r"\s+", " ", dispatcher)
if "usb_modeswitch_append_tcl_argument(arglist, sizeof(arglist), &arglist_length, argv[i])" not in dispatcher_normalized:
    fail("dispatcher argv items bypass the safe Tcl list serializer")
if 'sprintf(arg, "{%s} ", argv[i]);' in dispatcher:
    fail("dispatcher still interpolates raw argv bytes into Tcl brace syntax")
if "#define ARGUMENT_LIST_CAPACITY (MAX_ARGSIZE * 4 + 1)" not in dispatcher or \
   "char arglist[ARGUMENT_LIST_CAPACITY]" not in dispatcher:
    fail("dispatcher argument list does not reserve worst-case hex-escaped capacity")
if "set argv {%s}" not in dispatcher or "set argc %d" not in dispatcher or \
   "arglist, accepted_args" not in dispatcher:
    fail("dispatcher argc must reflect only the arguments safely serialized")
if r'set argv {%s}\nset argc %d\n' not in dispatcher:
    fail("dispatcher Tcl wrapper must use real newline escapes between commands")
if "argc-1" in dispatcher:
    fail("dispatcher argc still counts arguments that may not have been accepted")
if "if (interp == NULL)" not in dispatcher or "assert(interp != NULL" in dispatcher:
    fail("dispatcher must handle interpreter allocation failure without an assertion abort")
eval_call = dispatcher.index("retval = Jim_Eval(interp, code);")
eval_exit_check = dispatcher.index("if (retval == JIM_EXIT)", eval_call)
eval_code_read = dispatcher.index("Jim_GetExitCode(interp)", eval_exit_check)
eval_error_check = dispatcher.index("if (retval == JIM_ERR)", eval_code_read)
eval_status_map = dispatcher.index(
    "usb_modeswitch_dispatcher_eval_exit_status(", eval_error_check
)
eval_free = dispatcher.index("Jim_FreeInterp(interp);", eval_status_map)
eval_return = dispatcher.index("return script_exit_status;", eval_free)
if not eval_call < eval_exit_check < eval_code_read < eval_error_check < eval_status_map < eval_free < eval_return:
    fail("dispatcher must preserve Tcl exit status, map JIM_ERR to failure, and free the interpreter")
if "retval < 0" in dispatcher or \
   "JIM_EXIT" not in dispatcher_policy or \
   "test_dispatcher_eval_result_policy" not in test:
    fail("dispatcher must not use negative-only Jim Tcl error handling or lose Tcl exit codes")

for marker in (
    "1023-byte argument", "1024-byte argument", "destination or guards",
    "1023-byte embedded configuration line",
    "1024-byte embedded configuration line",
    "rejected oversized configuration line modified destination or guards",
    "overlong file config line was accepted or line status was wrong",
    "maximum-size file config line was not preserved",
    "embedded NUL config line was accepted",
    "embedded NUL config line remainder was not consumed",
    "rejected file config line left partial data in destination",
    "USB modeswitch 16-bit USB ID and product-list formatting policy: PASS",
    "USB modeswitch config-line allocation failure policy: PASS",
    "USB modeswitch message-buffer partial allocation cleanup policy: PASS",
    "USB modeswitch first-interface descriptor bounds policy: PASS",
    "USB modeswitch active configuration descriptor bounds policy: PASS",
    "USB modeswitch SIGTERM handler async-safe termination policy: PASS",
    "USB modeswitch all-interface alternate-setting preflight policy: PASS",
    "USB modeswitch MBIM VID/PID and bus-device match policy: PASS",
    "USB modeswitch MBIM scan error result policy: PASS",
    "USB modeswitch strict numeric option and delay policy: PASS",
    "USB modeswitch config parameter capacity policy: PASS",
    "USB modeswitch config source uniqueness policy: PASS",
    "USB modeswitch bounded config string copy policy: PASS",
    "USB modeswitch libusb device-list result policy: PASS",
    "USB modeswitch device descriptor scan failure policy: PASS",
    "USB modeswitch configuration descriptor scan failure policy: PASS",
    "USB modeswitch dispatcher evaluation result policy: PASS",
    "USB modeswitch original device success-probe policy: PASS",
    "USB modeswitch dispatcher Tcl argv serialization policy: PASS",
):
    if marker not in test:
        fail(f"boundary regression is missing: {marker}")


def event_paths(event: str) -> set[str]:
    """Read one event block without a fragile escaped-newline regex."""
    marker = "  " + event + ":" + chr(10)
    start = workflow.find(marker)
    if start < 0:
        fail(f"workflow is missing {event} event block")
    if event == "push":
        end_marker = "  pull_request:" + chr(10)
    else:
        end_marker = chr(10) + "permissions:"
    end = workflow.find(end_marker, start + len(marker))
    if end < 0:
        fail(f"workflow is missing the section following {event}")
    section = workflow[start:end]
    return set(re.findall(r'(?m)^      - "([^"]+)"$', section))


push_paths = event_paths("push")
pull_paths = event_paths("pull_request")
if not push_paths or push_paths != pull_paths:
    fail("push and pull_request triggers must have matching explicit paths")

required_paths = {
    ".github/workflows/usb-modeswitch-argument-bounds.yml",
    "trunk/user/usb-modeswitch/Makefile",
    "trunk/user/usb-modeswitch/usb_modeswitch.c",
    "trunk/user/usb-modeswitch/usb_modeswitch.sh",
    "trunk/user/usb-modeswitch/usb_modeswitch.h",
    "trunk/user/usb-modeswitch/dispatcher.c",
    "trunk/user/usb-modeswitch/make_string.sh",
    "trunk/user/usb-modeswitch/usb_modeswitch_dispatcher.tcl",
    "trunk/user/usb-modeswitch/usb_modeswitch_dispatcher_argument_policy.h",
    "trunk/user/usb-modeswitch/usb_modeswitch_argument_policy.h",
    "trunk/user/usb-modeswitch/usb_modeswitch_driver_policy.h",
    "trunk/user/usb-modeswitch/usb_modeswitch_reset_policy.h",
    "trunk/user/usb-modeswitch/usb_modeswitch_transfer_policy.h",
    "trunk/user/usb-modeswitch/usb_modeswitch_success_policy.h",
    "trunk/user/usb-modeswitch/usb_modeswitch_signal_policy.h",
    "trunk/user/usb-modeswitch/usb_modeswitch_message_alloc_policy.h",
    "trunk/user/usb-modeswitch/tests/argument_bounds.c",
    "scripts/check_usb_modeswitch_arguments.py",
}
if not required_paths.issubset(push_paths):
    fail(f"workflow trigger omitted required paths: {sorted(required_paths - push_paths)}")

print("USB modeswitch config string destination capacity policy: PASS")
print("USB modeswitch config-source help synopsis policy: PASS")
print("USB modeswitch argument source check: PASS")
