#!/usr/bin/env python3
"""Keep nftables rule string attributes on libnftnl's non-deprecated typed API."""
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
NFT_DIR = ROOT / "trunk/user/miniupnpd/miniupnpd-2.x/netfilter_nft"
COMPAT = (NFT_DIR / "nftnlrdr_compat.h").read_text()
SOURCE = (NFT_DIR / "nftnlrdr_misc.c").read_text()

assert "#define nft_rule_attr_set_str nftnl_rule_set_str" in COMPAT, (
    "compatibility header must map the typed string setter to libnftnl"
)
assert "nft_rule_attr_set(" not in SOURCE, (
    "generic deprecated rule setter must not be used for string attributes"
)

attributes = []
for line in SOURCE.splitlines():
    if "nft_rule_attr_set_str(" not in line:
        continue
    arguments = line.split("(", 1)[1].split(",", 2)
    assert len(arguments) >= 2 and arguments[0].strip() == "r"
    attributes.append(arguments[1].strip())

assert len(attributes) == 8, f"expected 8 typed table/chain writes, found {len(attributes)}"
assert attributes.count("NFT_RULE_ATTR_TABLE") == 4
assert attributes.count("NFT_RULE_ATTR_CHAIN") == 4
assert set(attributes) == {"NFT_RULE_ATTR_TABLE", "NFT_RULE_ATTR_CHAIN"}

print("MiniUPnP libnftnl typed rule-string setter contract: PASS")
