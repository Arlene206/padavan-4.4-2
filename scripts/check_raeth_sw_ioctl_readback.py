#!/usr/bin/env python3
"""Verify successful RTL8367C raw-register reads are copied back to userspace."""

from pathlib import Path


ROOT = Path("trunk/linux-4.4.x/drivers/net/ethernet/raeth")


def extract_block(source: str, marker: str) -> str:
    """Return a C brace-delimited block, including nested blocks."""
    start = source.find(marker)
    assert start >= 0, f"missing source marker: {marker}"
    assert source.find(marker, start + len(marker)) < 0, (
        f"ambiguous source marker: {marker}"
    )
    opening = source.find("{", start + len(marker))
    assert opening >= 0, f"missing opening brace after: {marker}"

    depth = 0
    for index in range(opening, len(source)):
        if source[index] == "{":
            depth += 1
        elif source[index] == "}":
            depth -= 1
            if depth == 0:
                return source[start:index + 1]
    raise AssertionError(f"unclosed C block: {marker}")


def self_test() -> None:
    sample = "if (ready) { if (ok) { read(); } publish(); }"
    block = extract_block(sample, "if (ready)")
    assert block.endswith("publish(); }")
    assert "read();" in block


def main() -> None:
    self_test()
    driver = (ROOT / "raether.c").read_text(encoding="utf-8")
    switch = (ROOT / "ra_switch.c").read_text(encoding="utf-8")
    hal = (ROOT / "rtl8367c" / "rtk_hal.c").read_text(encoding="utf-8")
    uapi = (ROOT / "ra_ioctl.h").read_text(encoding="utf-8")

    dispatch = driver.split("case RAETH_SW_IOCTL:", 1)[1].split(
        "case RAETH_QDMA_IOCTL:", 1
    )[0]
    input_copy = dispatch.index(
        "copy_from_user(&ioctl_data, ifr->ifr_data, sizeof(ioctl_data))"
    )
    call = dispatch.index("ret = sw_ioctl(&ioctl_data);")
    readback = extract_block(
        dispatch,
        "if (ret == 0 && (ioctl_data.cmd == SW_IOCTL_READ_REG ||",
    )
    assert "ioctl_data.cmd == SW_IOCTL_GET_PHY_REG" in readback
    output_copy = readback.index(
        "copy_to_user(ifr->ifr_data, &ioctl_data,"
    )
    unlock = readback.index("spin_unlock_irq(&ei_local->page_lock);")
    copy_fault = readback.index("ret = -EFAULT;", output_copy)
    relock = readback.index(
        "spin_lock_irq(&ei_local->page_lock);", copy_fault
    )
    readback_marker = (
        "if (ret == 0 && (ioctl_data.cmd == SW_IOCTL_READ_REG ||"
    )
    readback_at = dispatch.index(readback_marker)
    assert input_copy < call < readback_at
    assert unlock < output_copy < copy_fault < relock
    assert readback.count("copy_to_user(") == 1
    assert "sizeof(ioctl_data)" in readback
    assert "ret == 0" in readback
    assert "ioctl_data.cmd == SW_IOCTL_READ_REG" in readback
    assert "ioctl_data.cmd == SW_IOCTL_GET_PHY_REG" in readback

    switch_handler = switch.split(
        "int sw_ioctl(struct ra_switch_ioctl_data *ioctl_data)", 1
    )[1].split("int ephy_ioctl(", 1)[0]
    read_case = switch_handler.split("case SW_IOCTL_READ_REG:", 1)[1].split(
        "break;", 1
    )[0]
    assert "ret = rtk_hal_read_reg(ioctl_data);" in read_case
    phy_case = switch_handler.split("case SW_IOCTL_GET_PHY_REG:", 1)[1].split(
        "break;", 1
    )[0]
    assert "ret = rtk_hal_get_phy_reg(ioctl_data);" in phy_case

    hal_read = extract_block(
        hal, "int rtk_hal_read_reg(struct ra_switch_ioctl_data *data)"
    )
    smi_read = hal_read.index("retVal = smi_read(data->reg_addr, &value);")
    failed = hal_read.index("if (retVal != RT_ERR_OK)", smi_read)
    failed_return = hal_read.index("return retVal;", failed)
    publish = hal_read.index("data->reg_val = value;", failed_return)
    assert smi_read < failed < failed_return < publish, (
        "register output must only be published after a successful SMI read"
    )

    phy_read = extract_block(
        hal, "int rtk_hal_get_phy_reg(struct ra_switch_ioctl_data *data)"
    )
    phy_get = phy_read.index(
        "status = rtk_port_phyReg_get(data->port, data->reg_addr, &value);"
    )
    phy_failed = phy_read.index("if (status != RT_ERR_OK)", phy_get)
    phy_failed_return = phy_read.index("return status;", phy_failed)
    phy_publish = phy_read.index("data->reg_val = value;", phy_failed_return)
    assert phy_get < phy_failed < phy_failed_return < phy_publish, (
        "PHY register output must only be published after a successful SDK getter"
    )

    assert "#define SW_IOCTL_READ_REG" in uapi
    assert "#define SW_IOCTL_GET_PHY_REG" in uapi
    assert "unsigned int reg_val;" in uapi
    assert "struct ra_switch_ioctl_data" in uapi
    print("RAETH SW_IOCTL_READ_REG copies successful register values to userspace outside the IRQ spinlock: PASS")


if __name__ == "__main__":
    main()
