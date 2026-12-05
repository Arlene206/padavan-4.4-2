#!/usr/bin/env python3
"""Reject HTML-only NVRAM output in JavaScript execution contexts."""

from pathlib import Path
import re
import sys

ROOT = Path("trunk/user/www/n56u_ribbon_fixed")
WEB_SOURCE = Path("trunk/user/httpd/src/web_ex.c")
RALINK_SOURCE = Path("trunk/user/httpd/src/ralink.c")
HTML_POLICY = Path("trunk/user/httpd/src/httpd_html_output_policy.h")
JSON_POLICY = Path("trunk/user/httpd/src/httpd_json_output_policy.h")
DDNS_POLL_POLICY = Path("trunk/user/httpd/src/httpd_ddns_poll_policy.h")
DDNS_POLL_TEST = Path("trunk/user/httpd/src/tests/httpd_ddns_poll_policy.c")
AIDISK_SOURCE = Path("trunk/user/httpd/src/aidisk.c")
DIRECT_POLICY = Path("trunk/user/httpd/src/httpd_direct_ej_policy.h")
RAW_JS_ENDPOINTS = {"lan_clients.asp", "ajax_ddnscode.asp"}
CALL = re.compile(r"<%\s*(nvram_get_list_x|nvram_get_buf_x|nvram_get_table_x|get_nvram_list|nvram_get_js|nvram_get_ddns|nvram_get_x|nvram_get)\s*\(")


def js_state_before(line: str, stop: int):
    """Return None for code, 'comment' for a comment, or the open JS quote."""
    quote = None
    escaped = False
    index = 0
    while index < stop:
        if line.startswith("<%", index):
            close = line.find("%>", index + 2)
            if close >= 0 and close < stop:
                index = close + 2
                continue
        char = line[index]
        if quote:
            if escaped:
                escaped = False
            elif char == "\\":
                escaped = True
            elif char == quote:
                quote = None
        else:
            if line.startswith("//", index):
                return "comment"
            if line.startswith("/*", index):
                close = line.find("*/", index + 2)
                if close < 0 or close >= stop:
                    return "comment"
                index = close + 2
                continue
            if char in ("'", '"', chr(96)):
                quote = char
        index += 1
    return quote


def check_templates():
    js_calls = 0
    ddns_calls = 0
    json_calls = 0
    violations = []
    candidates = sorted(
        path for path in ROOT.rglob("*")
        if path.is_file() and path.suffix.lower() in {".asp", ".js", ".htm", ".html"}
    )
    for path in candidates:
        in_script = path.suffix.lower() == ".js" or path.name in RAW_JS_ENDPOINTS
        for line_number, line in enumerate(path.read_text(encoding="utf-8").splitlines(), 1):
            lowered = line.lower()
            if "<script" in lowered:
                in_script = True
            if in_script:
                for match in CALL.finditer(line):
                    state = js_state_before(line, match.start())
                    if state == "comment":
                        continue
                    callback = match.group(1)
                    if callback in {
                        "nvram_get_x",
                        "nvram_get",
                        "nvram_get_list_x",
                        "nvram_get_buf_x",
                        "nvram_get_table_x",
                    }:
                        violations.append(
                            f"{path}:{line_number}: unsafe {callback} emitter used in JavaScript"
                        )
                    elif state is not None:
                        violations.append(
                            f"{path}:{line_number}: {callback} is wrapped by a JavaScript string"
                        )
                    elif callback == "nvram_get_js":
                        js_calls += 1
                    elif callback == "nvram_get_ddns":
                        ddns_calls += 1
                    elif callback == "get_nvram_list":
                        json_calls += 1
            if "</script" in lowered:
                in_script = False

    if js_calls < 115:
        violations.append(
            f"only {js_calls} safe nvram_get_js calls found; expected at least 115 migrated sinks"
        )
    if ddns_calls != 3:
        violations.append(
            f"expected 3 unquoted nvram_get_ddns JavaScript calls, found {ddns_calls}"
        )
    if json_calls < 10:
        violations.append(
            f"only {json_calls} JSON-safe get_nvram_list calls found; expected at least 10"
        )
    clients = (ROOT / "device-map" / "clients.asp").read_text(encoding="utf-8")
    for variable, key in (
        ("arpon", "dhcp_static_arp"),
        ("mdhcp", "dhcp_static_x"),
    ):
        if f"var {variable} = Number(<% nvram_get_js" not in clients or key not in clients:
            violations.append(
                f"Device Map numeric variable {variable} no longer preserves number semantics"
            )
    if violations:
        raise AssertionError("\n".join(violations))
    print(
        f"JavaScript NVRAM contexts: PASS ({js_calls} nvram_get_js, "
        f"{ddns_calls} nvram_get_ddns, {json_calls} get_nvram_list; "
        f"numeric Device Map types retained)"
    )


def check_handler_wiring():
    source = WEB_SOURCE.read_text(encoding="utf-8")
    html_policy = HTML_POLICY.read_text(encoding="utf-8")
    json_policy = JSON_POLICY.read_text(encoding="utf-8")
    direct_policy = DIRECT_POLICY.read_text(encoding="utf-8")

    generic_start = source.index("static int\nej_nvram_get_x(")
    js_start = source.index("static int\nej_nvram_get_js(", generic_start)
    ddns_start = source.index("static int\nej_nvram_get_ddns(", js_start)
    match_start = source.index("static int\nej_nvram_match_x(", ddns_start)
    generic = source[generic_start:js_start]
    ddns = source[ddns_start:match_start]
    list_start = source.index("static int ej_get_nvram_list(")
    list_end = source.index("\nstatic void\nwrite_json_string(", list_start)
    json_list = source[list_start:list_end]
    writer_start = source.index("write_json_string(webs_t wp, const char *value)")
    writer_end = source.index("\nstatic int ej_get_static_client", writer_start)
    json_writer = source[writer_start:writer_end]

    assert "httpd_html_escape_byte(*c, escaped)" in generic
    assert "fwrite(escaped, 1, escaped_len, wp)" in generic
    assert "nvram_get_checked(name, &value)" in ddns
    assert "httpd_ddns_poll_should_clear(read_result, saved_errno," in ddns
    assert "httpd_ddns_poll_response_status(flush_result, saved_errno)" in ddns
    clear_start = source.index(
        "static int\nhttpd_nvram_clear_ddns_result_if_unchanged("
    )
    clear_end = source.index("\nstatic int\nej_nvram_get_ddns(", clear_start)
    clear_helper = source[clear_start:clear_end]
    assert "nvram_transaction_begin(&transaction)" in clear_helper
    assert "nvram_transaction_get(&transaction," in clear_helper
    assert "httpd_ddns_poll_clear_matches(read_result, saved_errno," in clear_helper
    assert "nvram_transaction_set(&transaction," in clear_helper
    assert "nvram_transaction_end(&transaction)" in clear_helper
    assert "httpd_ddns_poll_clear_matches(" in DDNS_POLL_POLICY.read_text(encoding="utf-8")
    assert "test_clear_only_when_reported_value_is_unchanged" in DDNS_POLL_TEST.read_text(encoding="utf-8")
    assert "test_compare_clear_read_errors_fail_closed" in DDNS_POLL_TEST.read_text(encoding="utf-8")
    assert ddns.index("httpd_ddns_poll_response_status(") < ddns.index(
        "httpd_nvram_clear_ddns_result_if_unchanged(reported_value)")
    assert "httpd_nvram_clear_ddns_result_if_unchanged(reported_value)" in ddns
    assert "test_response_flush_failure_is_reported" in DDNS_POLL_TEST.read_text(encoding="utf-8")
    assert 'nvram_match("ddns_return_code", "ddns_query")' not in ddns
    ddns_policy = DDNS_POLL_POLICY.read_text(encoding="utf-8")
    ddns_test = DDNS_POLL_TEST.read_text(encoding="utf-8")
    assert "if (read_result < 0)" in ddns_policy
    assert 'strcmp(value, "ddns_query") != 0' in ddns_policy
    assert "test_read_errors_preserve_result_and_errno" in ddns_test
    assert "test_pending_result_is_not_cleared" in ddns_test
    mfp_requeue_start = source.index('else if (!strcmp(name, "mfp_requeue"))')
    mfp_monopoly_start = source.index('else if (!strcmp(name, "mfp_monopolize"))',
                                      mfp_requeue_start)
    mfp_fifo_end = source.index('else if (strcmp(name, "wlan11a.sh")',
                                mfp_monopoly_start)
    mfp_requeue = source[mfp_requeue_start:mfp_monopoly_start]
    mfp_monopoly = source[mfp_monopoly_start:mfp_fifo_end]
    assert "static int httpd_nvram_set_temp_status(const char *name, const char *value);" in source
    assert "nvram_set_temp(name, value)" in source
    for action, key, command in (
        (mfp_requeue, "mfp_ip_requeue", "q"),
        (mfp_monopoly, "mfp_ip_monopoly", "m"),
    ):
        setter = f'httpd_nvram_set_temp_status("{key}", s_addr)'
        fifo = 'open("/var/u2ec_fifo", O_WRONLY|O_NONBLOCK)'
        assert f"if ({setter} != 0)" in action
        assert action.index(setter) < action.index("return;") < action.index(fifo)
        assert f'fifo_result = write(u2ec_fifo, "{command}", 1)' in action
        assert "if (fifo_result != 1)" in action
        assert "fifo_errno ? fifo_errno : EIO" in action
    bandwidth_start = source.index("static int\n" + "ej_bandwidth(")
    bandwidth_end = source.index("\nstatic int\nej_backup_nvram(", bandwidth_start)
    bandwidth = source[bandwidth_start:bandwidth_end]
    assert "httpd_nvram_set_temp_status(nvkey, netdev) != 0" in bandwidth
    assert bandwidth.index("httpd_nvram_set_temp_status(") < bandwidth.index("return -1;")
    assert bandwidth.index("return -1;") < bandwidth.index("unlink(fname);")
    assert "nvram_set_temp(nvkey, netdev)" not in bandwidth
    backup_start = source.index("static int\nej_backup_nvram(")
    backup_end = source.index("\n#if !defined (USE_USB_SUPPORT)", backup_start)
    backup = source[backup_start:backup_end]
    backup_first_output = backup.index('websWrite(wp, "\\nnvram = {\\n");')
    transaction_begin = backup.index("nvram_transaction_begin(&transaction)")
    first_read = backup.index("nvram_transaction_get(&transaction, k, &value)")
    http_id_read = backup.index('nvram_transaction_get(&transaction, "http_id", &value)')
    transaction_end = backup.index("nvram_transaction_end(&transaction)")
    assert transaction_begin < first_read < http_id_read < transaction_end < backup_first_output
    assert "struct nvram_transaction transaction;" in backup
    assert "transaction_active = 1" in backup and "if (transaction_active)" in backup
    assert "nvram_get_checked(" not in backup
    assert "nvram_safe_get(" not in backup
    assert "httpd_nvram_read_status(read_result, saved_errno)" in backup
    assert "NVRAM backup aborted before output" in backup
    assert '{ "nvram_get_js", ej_nvram_get_js}' in source
    assert '{ "nvram_get_js", HTTPD_DIRECT_EJ_ESCAPED_OUTPUT }' in direct_policy
    assert 'entity = "&#39;"' in html_policy
    assert '#include "httpd_json_output_policy.h"' in source
    assert "write_json_string(wp, nvram_get_list_x(gv->name, i));" in json_list
    assert "httpd_json_escape_next" in json_writer and "fwrite(" in json_writer
    assert "httpd_json_escape_next" in json_policy
    print("HTML, JSON and JavaScript NVRAM output-context wiring: PASS")


def check_dynamic_js_hooks():
    source = WEB_SOURCE.read_text(encoding="utf-8")

    wan_start = source.index("static int\nwanlink_hook(")
    lan_start = source.index("\nstatic int\nlanlink_hook(", wan_start)
    wan = source[wan_start:lan_start]
    for value in (
        "etherlink", "apclilink", "wan_desc", "wan0_ip", "wan0_gw",
        "wanx_ip", "wanx_gw", "wan_ip6", "lan_ip6", "wan_dns", "wan_mac",
    ):
        assert f"write_js_string(wp, {value});" in wan, (
            f"wanlink_hook emits {value} without JavaScript string escaping"
        )
    assert "return '%s'" not in wan

    lan_end = source.index("\nstatic int\nwan_action_hook(", lan_start)
    lan = source[lan_start:lan_end]
    assert "write_js_string(wp, port_status);" in lan
    assert "return '%s'" not in source
    assert source.count("write_js_string(wp, action_mode);") == 2

    wol_start = source.index("static int\nwol_action_hook(")
    nf_start = source.index("\nstatic int\nnf_values_hook(", wol_start)
    wol = source[wol_start:nf_start]
    assert 'websWrite(wp, "{\\\"wol_mac\\\": \\\"%s\\\"}", wol_mac);' not in wol
    assert 'websWrite(wp, "{\\\"wol_mac\\\": ");' in wol
    assert "write_json_string(wp, wol_mac);" in wol
    assert 'websWrite(wp, "}");' in wol
    assert "isxdigit(*p)" in wol and "dst_mac[i] != ':'" in wol

    for value in ("ver", "nf_count"):
        assert f"write_js_string(wp, {value});" in source, (
            f"dynamic status string {value} is not JavaScript escaped"
        )
    assert source.count("write_js_string(wp, count);") >= 2, (
        "route-list status strings must use the JavaScript string writer"
    )
    print("Dynamic HTTPD JavaScript hook strings: PASS")


def check_wol_dom_sinks():
    """Keep client and third-party labels in text-only DOM sinks."""
    source = (ROOT / "Advanced_WOL_Content.asp").read_text(encoding="utf-8")

    assert ".find('td.vendor').text(vendorName);" in source
    assert ".find('td.vendor').text(String(company));" in source
    assert "$j('<td>').addClass('mac').text(mac).appendTo($row);" in source
    assert "$j('<td>').text(name).appendTo($row);" in source
    assert "$j('<td>').addClass('vendor').appendTo($row);" in source
    assert "t_body += " not in source, "client data must not be concatenated into HTML"
    assert ".html(vendorObj.company)" not in source
    assert ".html(company)" not in source
    print("WOL client/vendor DOM text sinks: PASS")


def check_aidisk_script_messages():
    source = AIDISK_SOURCE.read_text(encoding="utf-8")
    assert '#include "httpd_json_output_policy.h"' in source
    assert "httpd_json_escape_next" in source
    helper_start = source.index("static void\nwrite_script_message(")
    helper_end = source.index("\nstatic void\nwrite_tree_entry(", helper_start)
    helper = source[helper_start:helper_end]
    assert r'websWrite(wp, "<script>\n%s(", callback);' in helper
    assert "write_json_string(wp, message);" in helper
    assert r'websWrite(wp, ");\n</script>\n");' in helper
    message_lines = [line for line in source.splitlines() if "get_alert_msg_from_dict(" in line]
    assert len(message_lines) == 48, (
        f"expected 48 AiDisk error messages, found {len(message_lines)}"
    )
    assert all("write_script_message(wp," in line for line in message_lines)
    assert all("websWrite(wp," not in line for line in message_lines)
    assert source.count('write_script_message(wp, "safely_remove_disk_error"') == 2
    print("AiDisk JavaScript error-message encoding: PASS")

def check_aidisk_usb_string_outputs():
    source = AIDISK_SOURCE.read_text(encoding="utf-8")
    start = source.index("int\nej_get_usb_ports_info(")
    end = source.index("\n#endif", start)
    usb = source[start:end]
    for label in ("hub", "printer", "modem_eth", "modem_tty", "storage", "unknown"):
        assert f'= "{label}";' in usb
    assert "write_json_string(wp, usb_dev_string[0]);" in usb
    assert "write_json_string(wp, usb_dev_string[1]);" in usb
    assert 'write_json_string(wp, "unknown");' in usb
    assert 'write_json_string(wp, (follow_usb->dev_type == DEVICE_TYPE_MODEM_TTY) ? "RAS" : "NDIS/RNDIS");' in usb
    print("AiDisk USB enum JavaScript string encoding: PASS")


def check_syslog_html_sinks():
    """Syslog text must not be able to terminate a textarea or inject markup."""
    source = WEB_SOURCE.read_text(encoding="utf-8")
    writer_start = source.index("static int\nwrite_html_text(")
    file_start = source.index("\nstatic int\ndump_html_text_file(", writer_start)
    writer = source[writer_start:file_start]
    assert "httpd_html_escape_byte(*p, escaped)" in writer
    assert "fwrite(escaped, 1, escaped_len, wp)" in writer

    file_end = source.index("\nstatic int\ndump_file(", file_start)
    file_writer = source[file_start:file_end]
    assert "write_html_text(wp, buf)" in file_writer

    dump_start = source.index("static int\ndump_file(")
    dump_end = source.index("\nstatic int\nej_dump(", dump_start)
    dump = source[dump_start:dump_end]
    assert 'strcmp(filename, "/tmp/syslog.log") == 0' in dump
    assert "dump_html_text_file(wp, filename)" in dump

    syslog_start = source.index("static int ej_dump_syslog_hook(")
    syslog_end = source.index("\nstatic int ej_dump_eth_mib_hook(", syslog_start)
    syslog = source[syslog_start:syslog_end]
    assert "write_html_text(wp, buf)" in syslog
    assert "fputs(buf, wp)" not in syslog
    assert "if (ferror(fp))" in syslog and "fclose(fp)" in syslog

    log_page = (ROOT / "Main_LogStatus_Content.asp").read_text(encoding="utf-8")
    log_endpoint = (ROOT / "log_content.asp").read_text(encoding="utf-8")
    assert 'nvram_dump("syslog.log","")' in log_page
    assert "<% dump_syslog(); %>" in log_endpoint
    print("Syslog HTML output escaping: PASS")




def check_language_option_html_sinks():
    source = WEB_SOURCE.read_text(encoding="utf-8")
    start = source.index("int ej_shown_language_option(")
    end = source.index("\nstatic int\nis_valid_cert_common_name(", start)
    language_options = source[start:end]
    assert r'websWrite(wp, "<option value=\"");' in language_options
    assert "write_html_attribute(wp, key);" in language_options
    assert r'websWrite(wp, "\"%s>", selected);' in language_options
    assert "write_html_text(wp, target)" in language_options
    assert r'websWrite(wp, "<option value=\"%s\"%s>%s</option>\n", key, selected, target);' not in language_options
    print("Language-option HTML attribute/text escaping: PASS")




def check_uptime_html_sink():
    source = WEB_SOURCE.read_text(encoding="utf-8")
    start = source.index("static int\nej_uptime(")
    end = source.index("\nstatic int\nwrite_html_text(", start)
    uptime = source[start:end]
    assert "formatted_time = rfctime(&tm);" in uptime
    assert 'write_html_text(wp, formatted_time ? formatted_time : "")' in uptime
    assert "websWrite(wp, rfctime(&tm))" not in uptime
    assert "static int write_html_text(webs_t wp, const char *value);" in source[:start]
    print("Uptime output uses a constant HTML text encoder: PASS")



def check_wireless_scan_json_sinks():
    source = RALINK_SOURCE.read_text(encoding="utf-8")
    assert '#include "httpd_json_output_policy.h"' in source

    writer_start = source.index("static int\nralink_write_json_string(")
    entry_start = source.index("\nstatic int\nwrite_scan_json_entry(", writer_start)
    writer = source[writer_start:entry_start]
    assert "httpd_json_escape_next(p, escaped," in writer
    assert "fwrite(escaped, 1, escaped_len, wp)" in writer

    entry_end = source.index("\n/****************************************************************", entry_start)
    entry = source[entry_start:entry_end]
    assert "fields[0] = ssid;" in entry
    assert "fields[1] = bssid;" in entry
    assert "fields[2] = channel;" in entry
    assert "fields[3] = signal;" in entry
    assert entry.count("ralink_write_json_string(wp, fields[i])") == 1

    scan_5_start = source.index("int\nej_wl_scan_5g(")
    scan_2_start = source.index("int \nej_wl_scan_2g(", scan_5_start)
    bssid_5_start = source.index("int\nej_wl_bssid_5g(", scan_2_start)
    scan_5 = source[scan_5_start:scan_2_start]
    scan_2 = source[scan_2_start:bssid_5_start]
    for scan in (scan_5, scan_2):
        assert "write_scan_json_entry(wp, ssid_str," in scan
        assert "trim_r(site_bssid), trim_r(site_chnl)," in scan
        assert "trim_r(site_signal)" in scan
        assert 'ssid_str, trim_r(site_bssid)' not in scan

    bssid_2_start = source.index("int\nej_wl_bssid_2g(", bssid_5_start)
    bssid_5 = source[bssid_5_start:bssid_2_start]
    bssid_2 = source[bssid_2_start:]
    for output in (bssid_5, bssid_2):
        assert "ralink_write_json_string(wp, bssid)" in output
        assert "return '%s'" not in output

    caption_start = source.index("static int\nprint_apcli_wds_header(")
    caption_end = source.index("\nstatic int\nget_rssi_from_me(", caption_start)
    caption = source[caption_start:caption_end]
    assert 'websWrite(wp, "%s", caption);' in caption
    assert "websWrite(wp, caption)" not in caption

    wds_template = (ROOT / "wds_aplist.asp").read_text(encoding="utf-8")
    assert "wds_aplist = <% wl_scan_5g(); %>;" in wds_template
    print("Ralink wireless scan/BSSID JSON output escaping: PASS")



def check_ralink_status_textarea_sinks():
    source = RALINK_SOURCE.read_text(encoding="utf-8")
    assert '#include "httpd_html_output_policy.h"' in source

    field_start = source.index("static int\nwrite_escaped_html_field(")
    column_start = source.index("\nstatic int\nwrite_escaped_html_column(", field_start)
    json_start = source.index("\nstatic int\nralink_write_json_string(", column_start)
    field = source[field_start:column_start]
    column = source[column_start:json_start]
    assert "httpd_html_escape_byte(*p, escaped)" in field
    assert "fwrite(escaped, 1, escaped_len, wp)" in field
    assert "write_escaped_html_field(wp, text)" in column
    assert 'fwrite(" ", 1, 1, wp)' in column

    lan_start = source.index("int\nej_lan_leases(")
    vpn_start = source.index("\nint\nej_vpns_leases(", lan_start)
    lan = source[lan_start:vpn_start]
    assert 'write_escaped_html_column(wp, (dh_ip[0]!=0) ? dh_ip : " ", 19)' in lan
    assert 'write_escaped_html_column(wp, (dh_mac[0]!=0) ? dh_mac : " ", 21)' in lan
    assert "write_escaped_html_field(wp, dh_host)" in lan

    nat_start = source.index("int\nej_nat_table(")
    route_start = source.index("\nint\nej_route_table(", nat_start)
    nat = source[nat_start:route_start]
    for value in ("src", "proto", "range", "host", "port ? : range"):
        assert "write_escaped_html_column(wp, " + value in nat

    vpn_start = source.index("int\nej_vpns_leases(")
    hwnat_start = source.index("\nint is_hwnat_loaded(", vpn_start)
    vpn = source[vpn_start:hwnat_start]
    for value in ("addr_l", "addr_r", "peer_name"):
        assert "write_escaped_html_column(wp, " + value in vpn
    assert "write_escaped_html_field(wp, ifname)" in vpn

    route_start = source.index("int\nej_route_table(")
    conntrack_start = source.index("\nint\nej_conntrack_table(", route_start)
    route = source[route_start:conntrack_start]
    assert "write_escaped_html_field(wp, buff)" in route

    conntrack_start = source.index("int\nej_conntrack_table(")
    conntrack_end = source.index("\n/************************ CONSTANTS", conntrack_start)
    conntrack = source[conntrack_start:conntrack_end]
    assert "write_escaped_html_column(wp, proto, 8)" in conntrack
    assert "write_escaped_html_column(wp, src_endpoint, 48)" in conntrack
    assert "write_escaped_html_field(wp, dst_endpoint)" in conntrack

    web_source = WEB_SOURCE.read_text(encoding="utf-8")
    assert 'strcmp(file, "vpns_list.log")==0' in web_source
    assert "return (ej_vpns_leases(eid, wp, 0, NULL));" in web_source

    dhcp_page = (ROOT / "Main_DHCPStatus_Content.asp").read_text(encoding="utf-8")
    nat_page = (ROOT / "Main_IPTStatus_Content.asp").read_text(encoding="utf-8")
    route_page = (ROOT / "Main_RouteStatus_Content.asp").read_text(encoding="utf-8")
    conntrack_page = (ROOT / "Main_CTStatus_Content.asp").read_text(encoding="utf-8")
    assert 'nvram_dump("leases.log"' in dhcp_page
    assert 'nvram_dump("iptable.log"' in nat_page
    assert 'nvram_dump("route.log"' in route_page
    assert 'nvram_dump("conntrack.log"' in conntrack_page
    print("Ralink status-table HTML text escaping: PASS")


def main():
    check_handler_wiring()
    check_dynamic_js_hooks()
    check_templates()
    check_wol_dom_sinks()
    check_aidisk_script_messages()
    check_aidisk_usb_string_outputs()
    check_syslog_html_sinks()
    check_language_option_html_sinks()
    check_uptime_html_sink()
    check_wireless_scan_json_sinks()
    check_ralink_status_textarea_sinks()


if __name__ == "__main__":
    try:
        main()
    except (AssertionError, OSError, ValueError) as error:
        print(f"HTTPD NVRAM output-context check: FAIL: {error}", file=sys.stderr)
        sys.exit(1)
