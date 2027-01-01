#!/usr/bin/env python3
"""Verify that the modular xt_tcpudp match can be auto-loaded for UDP-Lite."""

from pathlib import Path
import re

ROOT = Path(__file__).resolve().parents[1]
MODULE_SOURCE = (ROOT / "trunk/linux-4.4.x/net/netfilter/xt_tcpudp.c").read_text()
XTABLES_CORE = (ROOT / "trunk/linux-4.4.x/net/netfilter/x_tables.c").read_text()
NETFILTER_MAKEFILE = (ROOT / "trunk/linux-4.4.x/net/netfilter/Makefile").read_text()

# xt_request_find_match() requests these family-specific module names.
for alias in ('MODULE_ALIAS("ipt_udplite");', 'MODULE_ALIAS("ip6t_udplite");'):
    assert alias in MODULE_SOURCE, alias

# Ensure both families register UDP-Lite with the kernel's UDP-sized payload.
registrations = re.findall(
    r'\{\s*\.name\s*=\s*"udplite",(.*?)\n\s*\}',
    MODULE_SOURCE,
    flags=re.DOTALL,
)
assert len(registrations) == 2, len(registrations)
families = set()
for registration in registrations:
    family = re.search(r'\.family\s*=\s*(NFPROTO_[A-Z0-9_]+)', registration)
    protocol = re.search(r'\.proto\s*=\s*IPPROTO_UDPLITE', registration)
    match_size = re.search(r'\.matchsize\s*=\s*sizeof\(struct xt_udp\)', registration)
    assert family and protocol and match_size, registration
    families.add(family.group(1))
assert families == {"NFPROTO_IPV4", "NFPROTO_IPV6"}, families

# The loader creates "ipt_<match>" / "ip6t_<match>" using these prefixes.
assert '[NFPROTO_IPV4]   = "ip"' in XTABLES_CORE
assert '[NFPROTO_IPV6]   = "ip6"' in XTABLES_CORE
assert 'request_module("%st_%s", xt_prefix[nfproto], name);' in XTABLES_CORE
assert "obj-$(CONFIG_NETFILTER_XTABLES) += x_tables.o xt_tcpudp.o" in NETFILTER_MAKEFILE

print("Xtables UDP-Lite module auto-load aliases: PASS")
