#!/usr/bin/env python3
"""Guard the Samba 3.6 TSocket numeric-service port formatting patch."""

from pathlib import Path


PATCH = Path(
    "trunk/user/samba36/patches/"
    "503-fix-tsocket-service-port-format.patch"
)
TEST = Path("trunk/user/samba36/tests/tsocket_port_format.c")


def main() -> None:
    patch = PATCH.read_text(encoding="utf-8")
    test = TEST.read_text(encoding="utf-8")

    assert "--- a/lib/tsocket/tsocket_bsd.c" in patch
    assert "char port_str[6];" in patch
    assert (
        '-\tsnprintf(port_str, sizeof(port_str) - 1, "%u", port);'
        in patch
    )
    assert (
        '+\tsnprintf(port_str, sizeof(port_str), "%u", port);'
        in patch
    )
    assert "uint16_t port" in test
    assert "getaddrinfo(" in test
    for boundary in ("9999", "10000", "49152", "65535"):
        assert boundary in test
    print("Samba TSocket port patch and uint16 regression contract: PASS")


if __name__ == "__main__":
    main()
