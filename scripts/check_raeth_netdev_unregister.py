#!/usr/bin/env python3
"""Verify RAETH dependent-netdev teardown never recurses into RTNL from ndo_uninit."""

from pathlib import Path
import re

RAETH = Path("trunk/linux-4.4.x/drivers/net/ethernet/raeth/raether.c")
NET_CORE = Path("trunk/linux-4.4.x/net/core/dev.c")


def function_body(source: str, signature: str) -> str:
    start = source.index(signature)
    brace = source.index("{", start)
    depth = 0
    for pos in range(brace, len(source)):
        if source[pos] == "{":
            depth += 1
        elif source[pos] == "}":
            depth -= 1
            if depth == 0:
                return source[brace + 1:pos]
    raise AssertionError("unterminated function: " + signature)


def ordered(source: str, tokens: tuple[str, ...], message: str) -> None:
    positions = [source.index(token) for token in tokens]
    assert positions == sorted(positions), message


def main() -> None:
    driver = RAETH.read_text(encoding="utf-8")
    core = NET_CORE.read_text(encoding="utf-8")

    assert '#include <linux/rtnetlink.h>' in driver
    uninit = function_body(driver, "static void ei_uninit(")
    uninit_code = re.sub(r"/\*.*?\*/|//[^\n]*", "", uninit, flags=re.S)
    for call in ("unregister_netdev", "unregister_netdevice", "free_netdev"):
        assert re.search(rf"\b{call}\s*\(", uninit_code) is None
    assert "netif_napi_del(" in uninit

    teardown = function_body(driver, "static struct net_device *raeth_unregister_devices(")
    ordered(teardown, (
        "rtnl_lock();",
        "dev_close(netdev);",
        "pseudo_dev = ei_local->pseudo_dev;",
        "ei_local->pseudo_dev = NULL;",
        "unregister_netdevice(pseudo_dev);",
        "unregister_netdevice(netdev);",
        "rtnl_unlock();",
    ), "primary quiesce and both unregister operations must share one RTNL section")
    assert "unregister_netdev(" not in teardown
    assert "return pseudo_dev;" in teardown

    remove = function_body(driver, "static int raether_remove(")
    ordered(remove, (
        "pseudo_dev = raeth_unregister_devices(netdev);",
        "if (pseudo_dev)",
        "free_netdev(pseudo_dev);",
        "free_netdev(netdev);",
    ), "pseudo netdev storage must be freed after unregister and before primary storage")
    assert "unregister_netdev(netdev)" not in remove

    rollback = function_body(core, "static void rollback_registered_many(")
    ordered(rollback, (
        "ASSERT_RTNL();",
        "dev->netdev_ops->ndo_uninit(dev);",
    ), "Linux netdev core must retain its RTNL-held ndo_uninit contract")
    unregister = function_body(core, "void unregister_netdev(")
    ordered(unregister, (
        "rtnl_lock();",
        "unregister_netdevice(dev);",
        "rtnl_unlock();",
    ), "unregister_netdev wrapper must continue to acquire RTNL")

    print("RAETH pseudo-netdev RTNL teardown regression: PASS")


if __name__ == "__main__":
    main()
