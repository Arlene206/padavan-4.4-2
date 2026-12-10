#!/usr/bin/env python3
"""Compile and exercise BCrelay interface-discovery validation policies."""

import shutil
import subprocess
import tempfile
from pathlib import Path


HEADER = Path("trunk/user/poptop/pptpd-1.4.0/bcrelay_discovery_policy.h")
SOURCE = Path("trunk/user/poptop/pptpd-1.4.0/bcrelay.c")

HARNESS = r'''#include <arpa/inet.h>
#include <net/if.h>
#include <netinet/in.h>
#include <stdio.h>
#include <string.h>
#include "bcrelay_discovery_policy.h"

static int failures;

static void check(int condition, const char *name)
{
        if (!condition) {
                fprintf(stderr, "BCrelay discovery policy failed: %s\n", name);
                ++failures;
        }
}

int main(void)
{
        char ifname[IFNAMSIZ];
        struct in_addr broadcast;
        int valid;

        memset(ifname, 0xa5, sizeof(ifname));
        memset(&broadcast, 0xa5, sizeof(broadcast));
        valid = bcrelay_parse_ipsec_option("ipsec0:192.168.1.255",
                                           ifname, sizeof(ifname), &broadcast);
        check(valid, "valid IPsec IPv4 broadcast accepted");
        check(strcmp(ifname, "ipsec0") == 0, "interface name extracted exactly");
        check(ntohl(broadcast.s_addr) == 0xc0a801ffU,
              "broadcast stored in network byte order");

        valid = bcrelay_parse_ipsec_option("ipsec12:10.0.3.255",
                                           ifname, sizeof(ifname), &broadcast);
        check(valid, "multi-digit IPsec interface number accepted");
        check(strcmp(ifname, "ipsec12") == 0, "multi-digit interface extracted");

        check(!bcrelay_parse_ipsec_option("ipsec:192.168.1.255",
                                           ifname, sizeof(ifname), &broadcast),
              "missing interface digits rejected");
        check(!bcrelay_parse_ipsec_option("ipsecx:192.168.1.255",
                                           ifname, sizeof(ifname), &broadcast),
              "non-numeric interface suffix rejected");
        check(!bcrelay_parse_ipsec_option("ipsec0-evil:192.168.1.255",
                                           ifname, sizeof(ifname), &broadcast),
              "interface separator injection rejected");
        check(!bcrelay_parse_ipsec_option("ipsec0:192.168.1.254",
                                           ifname, sizeof(ifname), &broadcast),
              "non-broadcast endpoint rejected");
        check(!bcrelay_parse_ipsec_option("ipsec0:999.168.1.255",
                                           ifname, sizeof(ifname), &broadcast),
              "out-of-range IPv4 octet rejected");
        check(!bcrelay_parse_ipsec_option("ipsec0:192x168x1x255",
                                           ifname, sizeof(ifname), &broadcast),
              "regex-style wildcard separators rejected");
        check(!bcrelay_parse_ipsec_option("ipsec0:localhost",
                                           ifname, sizeof(ifname), &broadcast),
              "hostname input rejected");
        check(!bcrelay_parse_ipsec_option("ipsec0:192.168.1.255",
                                           ifname, 4, &broadcast),
              "short output interface buffer rejected");
        check(!bcrelay_parse_ipsec_option(NULL, ifname, sizeof(ifname),
                                           &broadcast),
              "null option rejected");
        check(!bcrelay_parse_ipsec_option("ipsec0:192.168.1.255",
                                           NULL, sizeof(ifname), &broadcast),
              "null interface output rejected");
        check(!bcrelay_parse_ipsec_option("ipsec0:192.168.1.255",
                                           ifname, sizeof(ifname), NULL),
              "null address output rejected");

        check(bcrelay_ifconf_result_valid(0, 0, 4096, 32),
              "empty successful interface list accepted");
        check(bcrelay_ifconf_result_valid(0, 64, 4096, 32),
              "aligned successful interface list accepted");
        check(!bcrelay_ifconf_result_valid(-1, 64, 4096, 32),
              "ioctl failure rejected");
        check(!bcrelay_ifconf_result_valid(0, -1, 4096, 32),
              "negative returned length rejected");
        check(!bcrelay_ifconf_result_valid(0, 4097, 4096, 32),
              "reported length beyond allocation rejected");
        check(!bcrelay_ifconf_result_valid(0, 63, 4096, 32),
              "partial interface entry rejected");
        check(!bcrelay_ifconf_result_valid(0, 64, 4096, 0),
              "zero interface-entry size rejected");

        if (failures != 0)
                return 1;
        puts("BCrelay IPsec endpoint and SIOCGIFCONF result policies: PASS");
        return 0;
}
'''


def main() -> None:
    source = SOURCE.read_text(encoding="utf-8")
    required = [
        '#include "bcrelay_discovery_policy.h"',
        "bcrelay_parse_ipsec_option(value, ipsec_ifname",
        "if (ioctl(s, SIOCGIFCONF, &ifs) < 0)",
        "bcrelay_ifconf_result_valid(0, ifs.ifc_len",
        "if (ifs.ifc_req == NULL)",
        "if (regcomp(&preg, interfaces, REG_ICASE|REG_EXTENDED) != 0)",
        "if (ioctl(s, SIOCGIFINDEX, &ifr) < 0)",
        'strcmp(ifs.ifc_req[i].ifr_name, ipsec_ifname) == 0',
        "iflist[cntr].bcast = ipsec_broadcast.s_addr",
        "static void bcrelay_discovery_fatal(",
        "if ((s = socket(PF_PACKET, SOCK_DGRAM, htons(ETH_P_ALL))) < 0) {",
    ]
    for needle in required:
        if needle not in source:
            raise AssertionError(f"BCrelay discovery source contract missing: {needle}")
    if "gethostbyname" in source:
        raise AssertionError("IPsec endpoint must not dereference a nullable hostent")

    compiler = shutil.which("cc")
    if not compiler:
        raise SystemExit("C compiler is required for BCrelay discovery regression")
    with tempfile.TemporaryDirectory(prefix="bcrelay-discovery-policy-") as tmp:
        root = Path(tmp)
        harness = root / "bcrelay_discovery_policy.c"
        executable = root / "bcrelay_discovery_policy"
        harness.write_text(HARNESS, encoding="utf-8")
        build = subprocess.run(
            [compiler, "-std=gnu89", "-Wall", "-Wextra", "-Werror",
             "-fsanitize=address,undefined", "-fno-omit-frame-pointer",
             "-I", str(HEADER.parent), str(harness), "-o", str(executable)],
            text=True, capture_output=True, check=False)
        if build.returncode:
            raise AssertionError(build.stdout + build.stderr)
        run = subprocess.run([str(executable)], text=True, capture_output=True,
                             check=False)
        if run.returncode:
            raise AssertionError(run.stdout + run.stderr)

    print("BCrelay IPsec endpoint and discovery failure policies: PASS")


if __name__ == "__main__":
    main()
