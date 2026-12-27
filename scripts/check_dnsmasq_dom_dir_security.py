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
gfw_prepare_start = rules.index("ss_prepare_gfwlist_config() {")
gfw_prepare_end = rules.index("\n}\n", gfw_prepare_start)
gfw_prepare = rules[gfw_prepare_start:gfw_prepare_end]
assert 'ss_gfw_persistent_dir=${ss_gfw_persistent_list%/*}' in gfw_prepare
assert 'if mkdir -p "$ss_gfw_persistent_dir"; then' in gfw_prepare
assert 'ss_create_private_stage_dir "$ss_gfw_persistent_dir" shadowsocks-gfwlist-config' in gfw_prepare
assert 'if cp -rf /etc_ro/gfwlist_list.conf "$ss_gfw_stage_dir/gfwlist_list.conf"; then' in gfw_prepare
assert 'mv -f "$ss_gfw_stage_dir/gfwlist_list.conf" "$ss_gfw_persistent_list"' in gfw_prepare
assert 'if lua /etc_ro/ss/gfwcreate.lua; then' in gfw_prepare
assert 'ss_prepare_gfwlist_config || return $?' in rules

rules_guard = rules_body.index("/sbin/dnsmasq_dom_dir.sh")
rules_domain_publish = rules_body.index("ss_publish_domain_configs || return $?")
assert rules_guard < rules_domain_publish
assert "mkdir -p /tmp/dnsmasq.dom" not in rules_body

domain_publisher_start = rules.index("ss_publish_domain_configs() {")
domain_publisher_end = rules.index("\n}\n", domain_publisher_start)
domain_publisher = rules[domain_publisher_start:domain_publisher_end]
domain_stage = domain_publisher.index(
    "ss_create_private_stage_dir /tmp/dnsmasq.dom shadowsocks-domain-config")
domain_blacklist = domain_publisher.index(
    'ss_build_domain_config /etc/storage/ss_dom.sh')
domain_whitelist = domain_publisher.index(
    'ss_build_domain_config /etc/storage/uss_dom.sh')
assert domain_stage < domain_blacklist < domain_whitelist
assert 'mv -f "$ss_domain_stage_dir/ss_dom.conf" /tmp/dnsmasq.dom/ss_dom.conf' in domain_publisher
assert 'mv -f "$ss_domain_stage_dir/uss_dom.conf" /tmp/dnsmasq.dom/uss_dom.conf' in domain_publisher

ad_start = shadowsocks.index("start_AD() {")
ad_end = shadowsocks.index("\n}\n", ad_start)
ad_body = shadowsocks[ad_start:ad_end]
ad_guard = ad_body.index("/sbin/dnsmasq_dom_dir.sh")
ad_stage = ad_body.index("ss_create_private_stage_dir /tmp shadowsocks-adblock-download")
ad_download = ad_body.index('ss_adblock_input="$ss_adblock_stage_dir/adblock.download"')
ad_curl = ad_body.index('if curl -fsS -o "$ss_adblock_input"')
ad_publish = ad_body.index('if ss_publish_adblock_config "$ss_adblock_input" "$ss_adblock_output"')
ad_cleanup = ad_body.rindex('ss_cleanup_private_stage_dir "$ss_adblock_stage_dir" adblock.download')
assert ad_guard < ad_stage < ad_download < ad_curl < ad_publish < ad_cleanup
assert "ss_cleanup_private_stage_dir" in ad_body
assert "mktemp" not in ad_body
assert "mkdir -p /tmp/dnsmasq.dom" not in ad_body

lua_text = gfwcreate.replace("\r\n", "\n")
lua_output = lua_text.index('os.getenv("GFWLIST_OUTPUT") or "/tmp/dnsmasq.dom/gfwlist_list.conf"')
lua_guard = lua_text.index('os.execute("/sbin/dnsmasq_dom_dir.sh " .. output_parent)')
lua_stage = lua_text.index('io.popen("/sbin/dnsmasq_dom_dir.sh --stage " .. output_parent, "r")')
assert 'not string.match(output_path, "^/[A-Za-z0-9_./%-]+$")' in lua_text
assert 'path_part == "." or path_part == ".."' in lua_text
assert 'os.rename(stage_file, output_path)' in lua_text
lua_open = lua_text.index('io.open(stage_file, "w")')
input_loop = lua_text.index("io.lines(")
input_loop_end = lua_text.index("\n\tend", input_loop)
assert lua_output < lua_guard < input_loop < input_loop_end < lua_stage < lua_open
assert 'mkdir -m 700 "$dnsmasq_dom_stage_dir"' in helper
assert "dnsmasq_dom_stage_dir=" in helper
assert 'if ! printf \'%s\\n\' "$dnsmasq_dom_stage_dir/gfwlist_list.conf"; then' in helper
assert 'rmdir "$dnsmasq_dom_stage_dir" 2>/dev/null' in helper
assert "stage-path publication failure cleanup: PASS" in stage_test
assert '1>&-' in stage_test
assert ".gfwlist-stage." + chr(36) * 2 + "." in helper
assert "--stage" in helper and "dnsmasq_dom_attempt" in helper
assert 'local stage_prefix = output_dir .. "/.gfwlist-stage."' in lua_text
assert 'string.match(stage_identity, "^%d+%.%d+$")' in lua_text
assert 'assert_stage_path "$stage_file_one"' in stage_test
assert 'assert_stage_path "$stage_concurrent_one"' in stage_test
assert "concurrent stage allocators collided" in stage_test
assert 'os.rename(stage_file, output_path)' in lua_text
assert 'os.execute("chmod 644 " .. stage_file)' in lua_text
assert "out:close()" in lua_text and "discard_stage()" in lua_text
assert "if next(domains) == nil then" in lua_text
assert "GFWList source contains no valid domains" in lua_text
assert "if dnsmasq_dom_status ~= 0 then" in lua_text
assert "os.exit(1)" in lua_text
assert 'lua /etc_ro/ss/gfwcreate.lua' in rules
assert 'lua /etc_ro/ss/gfwcreate.lua' in gfw_update

print("DNSMasq domain directory privileged-writer contracts: PASS")
