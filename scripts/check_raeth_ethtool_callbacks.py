#!/usr/bin/env python3
"""Check RAETH ethtool MDIO callback addressing and net_device ref ownership."""

from pathlib import Path


SOURCE = Path(
    "trunk/linux-4.4.x/drivers/net/ethernet/raeth/ra_ethtool.c"
)


def function_body(source: str, signature: str) -> str:
    start = source.index(signature)
    end = source.index("\n}", start)
    return source[start:end + 2]


def main() -> None:
    source = SOURCE.read_text(encoding="utf-8")

    # dev_get_by_name() returns a referenced net_device. The helper returns
    # only a PHY number, so it must drop the reference before returning.
    lookup = function_body(source, "unsigned char get_current_phy_address(void)")
    acquired = lookup.index("dev_get_by_name(&init_net, DEV_NAME)")
    null_guard = lookup.index("if (!cur_dev_p)")
    read_address = lookup.index("phy_address = ei_local->mii_info.phy_id;")
    release = lookup.index("dev_put(cur_dev_p);")
    returned = lookup.index("return phy_address;")
    assert acquired < null_guard < read_address < release < returned
    assert lookup.count("dev_put(cur_dev_p);") == 1
    assert "return ei_local->mii_info.phy_id;" not in lookup

    # MII callbacks receive a requested PHY address. Do not silently pin every
    # operation to the default address selected during ethtool initialization.
    callbacks = (
        ("mdio_read", "int mdio_read(struct net_device *dev, int phy_id, int location)",
         "mii_mgr_read((unsigned int)phy_id,"),
        ("mdio_write", "void mdio_write(struct net_device *dev, int phy_id, int location, int value)",
         "mii_mgr_write((unsigned int)phy_id,"),
        ("mdio_virt_read", "int mdio_virt_read(struct net_device *dev, int phy_id, int location)",
         "mii_mgr_read((unsigned int)phy_id,"),
        ("mdio_virt_write", "void mdio_virt_write(struct net_device *dev, int phy_id, int location,",
         "mii_mgr_write((unsigned int)phy_id,"),
    )
    for name, signature, call in callbacks:
        body = function_body(source, signature)
        assert call in body, f"{name}: caller-supplied PHY address is not forwarded"
        assert "mii_info.phy_id" not in body, (
            f"{name}: callback ignores its requested PHY address"
        )

    for name, signature in (
        ("primary read", callbacks[0][1]),
        ("virtual read", callbacks[2][1]),
    ):
        body = function_body(source, signature)
        assert "if (!mii_mgr_read(" in body, f"{name}: MDIO failure must be checked"
        assert "return 0;" in body, f"{name}: failed MDIO read must be neutral"

    assert "ei_local->mii_info.mdio_read = mdio_read;" in source
    assert "ei_local->mii_info.mdio_write = mdio_write;" in source
    assert "p_pseudo_ad->mii_info.mdio_read = mdio_virt_read;" in source
    assert "p_pseudo_ad->mii_info.mdio_write = mdio_virt_write;" in source

    print("RAETH ethtool MDIO callbacks honor the requested PHY and release lookup references: PASS")


if __name__ == "__main__":
    main()
