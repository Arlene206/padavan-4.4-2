#!/usr/bin/env python3
"""Static contracts for privileged writers of /tmp/dnsmasq.dom."""

from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]


def read(relative: str) -> str:
    return (ROOT / relative).read_text(encoding="utf-8")


helper = read("trunk/user/scripts/files/sbin/dnsmasq_dom_dir.sh")
autostart = read("trunk/user/scripts/files/usr/bin/autostart.sh")
rules = read("trunk/user/shadowsocks/scripts/ss-rules")
shadowsocks = read("trunk/user/shadowsocks/scripts/shadowsocks.sh")
gfwcreate = read("trunk/user/shadowsocks/ss/gfwcreate.lua")
gfw_update = read("trunk/user/shadowsocks/scripts/update_gfwlist.sh")
stage_test = read("trunk/user/scripts/tests/dnsmasq_dom_dir_security.sh")

assert "stat -c %u" in helper and "stat -c %a" in helper
assert '[ ! -L "$dnsmasq_dom_directory" ]' in helper
assert 'mkdir -m 755 "$dnsmasq_dom_directory"' in helper
assert "dnsmasq_dom_sticky" in helper
assert "dnsmasq_dom_group_write" in helper
assert "dnsmasq_dom_world_write" in helper
assert "mkdir -p" not in helper

assert '/sbin/dnsmasq_dom_dir.sh' in autostart
assert "mkdir -p /tmp/dnsmasq.dom" not in autostart

rules_start = rules.index("ipset_r() {")
rules_end = rules.index("\n}\n", rules_start)
rules_body = rules[rules_start:rules_end]
rules_guard = rules_body.index("/sbin/dnsmasq_dom_dir.sh")
rules_first_write = rules_body.index("> /tmp/dnsmasq.dom/")
assert rules_guard < rules_first_write
assert "mkdir -p /tmp/dnsmasq.dom" not in rules_body

ad_start = shadowsocks.index("start_AD() {")
ad_end = shadowsocks.index("\n}\n", ad_start)
ad_body = shadowsocks[ad_start:ad_end]
ad_guard = ad_body.index("/sbin/dnsmasq_dom_dir.sh")
ad_download = ad_body.index("ss_adblock_input=$(mktemp")
assert ad_guard < ad_download
assert "mkdir -p /tmp/dnsmasq.dom" not in ad_body

lua_text = gfwcreate.replace("\r\n", "\n")
lua_guard = lua_text.index('os.execute("/sbin/dnsmasq_dom_dir.sh")')
lua_stage = lua_text.index('io.popen("/sbin/dnsmasq_dom_dir.sh --stage", "r")')
lua_open = lua_text.index('io.open(stage_file, "w")')
input_loop = lua_text.index("io.lines(")
input_loop_end = lua_text.index("\n\tend", input_loop)
assert lua_guard < input_loop < input_loop_end < lua_stage < lua_open
assert 'mkdir -m 700 "$dnsmasq_dom_stage_dir"' in helper
assert '.gfwlist-stage.' + '
assert "--stage" in helper and "dnsmasq_dom_attempt" in helper
assert r"%.gfwlist%-stage%.%d+%.%d+" in lua_text
assert 'assert_stage_path "$stage_file_one"' in stage_test
assert 'assert_stage_path "$stage_concurrent_one"' in stage_test
assert 'concurrent stage allocators collided' in stage_test
assert 'os.rename(stage_file, "/tmp/dnsmasq.dom/gfwlist_list.conf")' in lua_text
assert 'os.execute("chmod 644 " .. stage_file)' in lua_text
assert "out:close()" in lua_text and "discard_stage()" in lua_text
assert "if next(domains) == nil then" in lua_text
assert "GFWList source contains no valid domains" in lua_text
assert "if dnsmasq_dom_status ~= 0 then" in lua_text
assert "os.exit(1)" in lua_text
assert 'lua /etc_ro/ss/gfwcreate.lua' in rules
assert 'lua /etc_ro/ss/gfwcreate.lua' in gfw_update

print("DNSMasq domain directory privileged-writer contracts: PASS")
 * 2 + '.' in helper
assert "--stage" in helper and "dnsmasq_dom_attempt" in helper
assert r"%.gfwlist%-stage%.%d+%.%d+" in lua_text
assert 'assert_stage_path "$stage_file_one"' in stage_test
assert 'assert_stage_path "$stage_concurrent_one"' in stage_test
assert 'concurrent stage allocators collided' in stage_test
assert 'os.rename(stage_file, "/tmp/dnsmasq.dom/gfwlist_list.conf")' in lua_text
assert 'os.execute("chmod 644 " .. stage_file)' in lua_text
assert "out:close()" in lua_text and "discard_stage()" in lua_text
assert "if next(domains) == nil then" in lua_text
assert "GFWList source contains no valid domains" in lua_text
assert "if dnsmasq_dom_status ~= 0 then" in lua_text
assert "os.exit(1)" in lua_text
assert 'lua /etc_ro/ss/gfwcreate.lua' in rules
assert 'lua /etc_ro/ss/gfwcreate.lua' in gfw_update

print("DNSMasq domain directory privileged-writer contracts: PASS")
