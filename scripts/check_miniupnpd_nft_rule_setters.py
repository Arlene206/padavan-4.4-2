#!/usr/bin/env python3
"""Keep nftables rule string attributes on libnftnl's non-deprecated typed API."""
from pathlib import Path
import re

ROOT = Path(__file__).resolve().parents[1]
NFT_DIR = ROOT / "trunk/user/miniupnpd/miniupnpd-2.x/netfilter_nft"
COMPAT = (NFT_DIR / "nftnlrdr_compat.h").read_text()
SOURCE = (NFT_DIR / "nftnlrdr_misc.c").read_text()

assert re.search(
    r"^#define\\s+nft_rule_attr_set_str\\s+nftnl_rule_set_str\\s*$",
    COMPAT,
    re.MULTILINE,
), "compatibility header must map the typed string setter to libnftnl"
assert not re.search(
    r"\\bnft_rule_attr_set\\s*\\(",
    SOURCE,
), "generic deprecated rule setter must not be used for string attributes"

attributes = re.findall(
    r"\\bnft_rule_attr_set_str\\s*\\(\\s*r\\s*,\\s*(NFT_RULE_ATTR_[A-Z_]+)",
    SOURCE,
)
assert len(attributes) == 8, f"expected 8 typed table/chain writes, found {len(attributes)}"
assert attributes.count("NFT_RULE_ATTR_TABLE") == 4
assert attributes.count("NFT_RULE_ATTR_CHAIN") == 4
assert set(attributes) == {"NFT_RULE_ATTR_TABLE", "NFT_RULE_ATTR_CHAIN"}

print("MiniUPnP libnftnl typed rule-string setter contract: PASS")
