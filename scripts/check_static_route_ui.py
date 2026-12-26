#!/usr/bin/env python3
"""Regression check for the gateway static-route WebUI capacity boundary."""

from pathlib import Path
import re

ROOT = Path(__file__).resolve().parents[1]
PAGE = ROOT / "trunk/user/www/n56u_ribbon_fixed/Advanced_GWStaticRoute_Content.asp"
WAN_PAGE = ROOT / "trunk/user/www/n56u_ribbon_fixed/Advanced_WAN_Content.asp"


def main():
    source = PAGE.read_text(encoding="utf-8")
    wan_source = WAN_PAGE.read_text(encoding="utf-8")
    add_guard = re.search(
        r"document\.form\.sr_num_x_0\.value\s*(>=|>)\s*c",
        source,
    )
    assert add_guard, "static-route add guard was not found"
    assert add_guard.group(1) == ">=", (
        "adding a route when 64 entries already exist must be rejected"
    )

    assert re.search(
        r"GWStatic_markGroup\(this,\s*64,\s*' Add '\)",
        source,
    ), "static-route Add button must keep the 64-entry limit"
    # The Delete call is emitted from a JavaScript string, so its quotes are escaped.
    assert "GWStatic_markGroup(this, 64,\\' Del \\');" in source, (
        "static-route Delete button must keep the same 64-entry limit"
    )



    apply_start = source.index("function applyRule(){")
    apply_end = source.index("\n}", apply_start)
    apply_body = source[apply_start:apply_end]
    assert 'name="dr_enable_x_orig" value="<% nvram_get_x("RouterConfig", "dr_enable_x"); %>"' in source, (
        "the DHCP-route initial value must be captured from RouterConfig NVRAM"
    )
    assert "document.form.dr_enable_x[0].checked" in apply_body
    assert "document.form.dr_enable_x_orig.value" in apply_body
    assert "dr_enable_changed = dr_enabled != dr_enabled_before" in apply_body
    assert "if (document.form.sr_enable_x[0].checked || dr_enable_changed)" in apply_body, (
        "changing DHCP-route acceptance must select Restart even when static routes are disabled"
    )
    assert 'document.form.action_mode.value = " Restart ";' in apply_body
    assert 'document.form.action_mode.value = " Apply ";' in apply_body

    mwan_add_start = wan_source.index("function markGroupMDHCP(o, c, b) {")
    mwan_add_end = wan_source.index("pageChanged = 0;", mwan_add_start)
    mwan_add_body = wan_source[mwan_add_start:mwan_add_end]
    compact_mwan_add_body = "".join(mwan_add_body.split())
    assert "document.form.pppoemwan_ip_x_0.value==m_dhcp[i][1]" in compact_mwan_add_body, (
        "PPPoE-MWAN static-client duplicate-IP validation must compare the input value"
    )
    assert "document.form.pppoemwan_ip_x_0.value.value" not in compact_mwan_add_body, (
        "duplicate-IP validation must not dereference the string value twice"
    )

if __name__ == "__main__":
    main()
    print("Static-route WebUI capacity boundary: OK")
