#!/usr/bin/env python3
"""Compile and exercise BCrelay interface-discovery validation policies."""

import shutil
import subprocess
import tempfile
from pathlib import Path


HEADER = Path("trunk/user/poptop/pptpd-1.4.0/bcrelay_discovery_policy.h")
SOURCE = Path("trunk/user/poptop/pptpd-1.4.0/bcrelay.c")

HARNESS = r'''#include <arpa/inet.h>
#include <errno.h>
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

        check(bcrelay_discovery_should_retry_eintr(EINTR, 0),
              "first interrupted discovery ioctl is retried");
        check(bcrelay_discovery_should_retry_eintr(EINTR, 7),
              "last permitted interrupted discovery ioctl retry is allowed");
        check(!bcrelay_discovery_should_retry_eintr(EINTR, 8),
              "interrupted discovery ioctl retry budget is bounded");
        check(!bcrelay_discovery_should_retry_eintr(EIO, 0),
              "non-interruption discovery ioctl errors are not retried");

        check(bcrelay_discovery_ioctl_error_is_transient(ENODEV),
              "removed interface is retried");
        check(bcrelay_discovery_ioctl_error_is_transient(ENXIO),
              "missing interface is retried");
        check(bcrelay_discovery_ioctl_error_is_transient(ENETDOWN),
              "link-down ioctl race is retried");
        check(bcrelay_discovery_ioctl_error_is_transient(EADDRNOTAVAIL),
              "not-yet-addressed interface is retried");
        check(!bcrelay_discovery_ioctl_error_is_transient(EIO),
              "unexpected discovery ioctl failure remains fatal");
        check(!bcrelay_discovery_ioctl_error_is_transient(EFAULT),
              "invalid ioctl memory remains fatal");

        check(!bcrelay_packet_socket_is_active(-1),
              "unbound interface socket is inactive");
        check(!bcrelay_packet_socket_is_active(-2),
              "all negative socket sentinels are inactive");
        check(bcrelay_packet_socket_is_active(0),
              "descriptor zero remains a valid packet socket");
        check(bcrelay_packet_socket_is_active(7),
              "positive packet socket descriptor is active");

        check(bcrelay_is_explicit_ipsec_interface("ipsec0", "ipsec0"),
              "explicit IPsec interface is identified");
        check(!bcrelay_is_explicit_ipsec_interface("ipsec1", "ipsec0"),
              "other interfaces are not treated as explicit IPsec");
        check(!bcrelay_is_explicit_ipsec_interface("ipsec0", NULL),
              "IPsec matching is disabled when no endpoint is configured");
        check(!bcrelay_is_explicit_ipsec_interface(NULL, "ipsec0"),
              "null discovered interface is rejected");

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

        check(bcrelay_ifconf_result_within_limit(0, sizeof(struct ifreq)),
              "empty interface inventory within the configured limit");
        check(bcrelay_ifconf_result_within_limit(
                  (int)(BCRELAY_DISCOVERY_MAX_INTERFACES * sizeof(struct ifreq)),
                  sizeof(struct ifreq)),
              "exact maximum interface inventory is accepted");
        check(!bcrelay_ifconf_result_within_limit(
                  (int)((BCRELAY_DISCOVERY_MAX_INTERFACES + 1) * sizeof(struct ifreq)),
                  sizeof(struct ifreq)),
              "one guard entry beyond the maximum is rejected");
        check(!bcrelay_ifconf_result_within_limit(
                  (int)(BCRELAY_DISCOVERY_MAX_INTERFACES * sizeof(struct ifreq) - 1),
                  sizeof(struct ifreq)),
              "partial interface record is rejected by the count policy");
        check(!bcrelay_ifconf_result_within_limit(-1, sizeof(struct ifreq)),
              "negative interface length is rejected by the count policy");
        check(!bcrelay_ifconf_result_within_limit(0, 0),
              "zero entry size is rejected by the count policy");

        if (failures != 0)
                return 1;
        puts("BCrelay IPsec endpoint, bounded interface count and SIOCGIFCONF policies: PASS");
        return 0;
}
'''

FILTER_HARNESS = r'''#include <errno.h>
#include <regex.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "bcrelay_log_policy.h"

static int failures;

static void check(int condition, const char *name)
{
        if (!condition) {
                fprintf(stderr, "BCrelay interface filter regression failed: %s\n",
                        name);
                ++failures;
        }
}

static int matches(const char *pattern, const char *name)
{
        regex_t expression;
        int result;

        if (regcomp(&expression, pattern, REG_ICASE | REG_EXTENDED) != 0)
                return -1;
        result = regexec(&expression, name, 0, NULL, 0) == 0;
        regfree(&expression);
        return result;
}

int main(void)
{
        char *filter = NULL;

        check(bcrelay_create_interface_filter("ppp.*", "", &filter) == 0,
              "incoming-only filter is created");
        if (filter != NULL) {
                check(strcmp(filter, "ppp.*") == 0,
                      "incoming-only filter has no trailing empty alternative");
                check(matches(filter, "ppp0") == 1,
                      "incoming interface still matches");
                check(matches(filter, "eth0") == 0,
                      "empty outgoing option does not match every interface");
                check(matches(filter, "ipsec0") == 0,
                      "IPsec interface remains eligible for explicit broadcast handling");
                free(filter);
                filter = NULL;
        }

        check(bcrelay_create_interface_filter("", "eth.*", &filter) == 0,
              "outgoing-only filter helper remains well formed");
        if (filter != NULL) {
                check(strcmp(filter, "eth.*") == 0,
                      "outgoing-only filter has no leading empty alternative");
                check(matches(filter, "eth0") == 1,
                      "outgoing interface still matches");
                check(matches(filter, "wlan0") == 0,
                      "outgoing-only filter excludes unrelated interfaces");
                free(filter);
                filter = NULL;
        }

        check(bcrelay_create_interface_filter("ppp.*", "eth.*", &filter) == 0,
              "combined incoming and outgoing filter is created");
        if (filter != NULL) {
                check(strcmp(filter, "ppp.*|eth.*") == 0,
                      "both nonempty patterns are separated exactly once");
                check(matches(filter, "ppp0") == 1,
                      "combined filter matches incoming interface");
                check(matches(filter, "eth0") == 1,
                      "combined filter matches outgoing interface");
                check(matches(filter, "wlan0") == 0,
                      "combined filter excludes unrelated interfaces");
                free(filter);
                filter = NULL;
        }

        errno = 0;
        check(bcrelay_create_interface_filter("", "", &filter) == -1,
              "two empty interface patterns are rejected");
        check(errno == EINVAL, "empty patterns report EINVAL");
        check(filter == NULL, "failed construction leaves output NULL");

        errno = 0;
        check(bcrelay_create_interface_filter(NULL, "eth.*", &filter) == -1,
              "null incoming pattern is rejected");
        check(errno == EINVAL, "null pattern reports EINVAL");
        check(filter == NULL, "null-pattern failure leaves output NULL");

        if (failures != 0)
                return 1;
        puts("BCrelay interface-filter empty-alternative regression: PASS");
        return 0;
}
'''



def main() -> None:
    source = SOURCE.read_text(encoding="utf-8")
    required = [
        '#include "bcrelay_discovery_policy.h"',
        "bcrelay_parse_ipsec_option(value, ipsec_ifname",
        "if (ifin == empty || ifin[0]",
        "if (ifout[0]",
        "bcrelay_create_interface_filter(ifin, ifout, &interfaces)",
        "bcrelay_discovery_ioctl_retry(s, SIOCGIFCONF, &ifs)",
        "#define MAXIF BCRELAY_DISCOVERY_MAX_INTERFACES",
        "size_t ifconf_capacity = (MAXIF + 1U) * sizeof(struct ifreq);",
        "bcrelay_ifconf_result_valid(0, ifs.ifc_len",
        "bcrelay_ifconf_result_within_limit(ifs.ifc_len, sizeof(struct ifreq))",
        'bcrelay_discovery_fatal("interface count exceeds relay capacity"',
        "if (ifs.ifc_req == NULL)",
        "if (regcomp(&preg, interfaces, REG_ICASE|REG_EXTENDED) != 0)",
        "bcrelay_discovery_ioctl_retry(s, SIOCGIFINDEX, &ifr)",
        "bcrelay_is_explicit_ipsec_interface(",
        "iflist[cntr].bcast = ipsec_broadcast.s_addr",
        "static void bcrelay_discovery_fatal(",
        "if ((s = socket(PF_PACKET, SOCK_DGRAM, htons(ETH_P_ALL))) < 0) {",
    ]
    for needle in required:
        if needle not in source:
            raise AssertionError(f"BCrelay discovery source contract missing: {needle}")
    if "gethostbyname" in source:
        raise AssertionError("IPsec endpoint must not dereference a nullable hostent")
    for needle in (
        "bcrelay_is_explicit_ipsec_interface(",
        "if (regex_status == 0 && !is_ipsec_interface)",
        "if (regex_status != 0 && regex_status != REG_NOMATCH)",
        "if (is_ipsec_interface)",
        "memcpy(iflist[cntr].ifname, ipsec_ifname",
    ):
        if needle not in source:
            raise AssertionError("explicit IPsec discovery precedence missing: " + needle)
    if source.count("bcrelay_discovery_ioctl_error_is_transient(saved_errno)") < 5:
        raise AssertionError("expected transient interface-race handling for all discovery ioctls")
    if source.count("bcrelay_discovery_ioctl_retry(s,") != 6:
        raise AssertionError("all six interface-discovery ioctls must use bounded EINTR retry")
    if "if (!bcrelay_discovery_should_retry_eintr(errno, retries))" not in source:
        raise AssertionError("discovery ioctl wrapper must stop retrying after the shared budget")
    if "static int bind_to_iface(int fd, int ifindex)" not in source:
        raise AssertionError("interface packet-socket binding must report recoverable failures")
    bind_start = source.rfind("static int bind_to_iface(int fd, int ifindex)")
    bind_body = source[bind_start:]
    if "bcrelay_discovery_ioctl_error_is_transient(saved_errno)" not in bind_body:
        raise AssertionError("transient bind races must not terminate the BCrelay process")
    if "bcrelay_discovery_should_retry_eintr(saved_errno, retries)" not in bind_body:
        raise AssertionError("interrupted packet-socket binds must use the bounded EINTR policy")
    if source.count("bcrelay_bind_interface_socket(&cur_ifsnr[i].sock_nr,") != 3:
        raise AssertionError("initial and both rediscovery paths must handle bind status")
    if source.count("if (bind_status < 0)") != 3 or source.count("if (bind_status > 0)") != 3:
        raise AssertionError("bind callers must distinguish fatal errors from interface churn")
    if source.count("if (cur_ifsnr[i].sock_nr < 0)") < 3:
        raise AssertionError("unbound interfaces must be excluded from active-interface logs")
    if "bcrelay_packet_socket_is_active(cur_ifsnr[j].sock_nr)" not in source:
        raise AssertionError("outgoing relay must skip interfaces without a successfully bound packet socket")
    send_loop_start = source.index("/* going to relay a broadcast packet on all the other interfaces */")
    send_loop_end = source.index("if (vnologging == 0 && relayed_any)", send_loop_start)
    send_loop = source[send_loop_start:send_loop_end]
    skip_unbound = "if (!bcrelay_packet_socket_is_active(cur_ifsnr[j].sock_nr))"
    send_call = "sendto(cur_ifsnr[j].sock_nr"
    if skip_unbound not in send_loop or send_call not in send_loop:
        raise AssertionError("broadcast relay must skip discovered interfaces without a bound socket")
    if send_loop.index(skip_unbound) > send_loop.index(send_call):
        raise AssertionError("unbound interface guard must precede sendto")
    if source.count("continue;") < 5:
        raise AssertionError("transient discovery errors must skip only the current interface")
    if '#include "bcrelay_daemon_policy.h"' not in source:
        raise AssertionError("uClinux daemon argv policy must be shared with the main program")
    if "bcrelay_build_daemon_child_argv(argc, argv, BCRELAY_BIN," not in source:
        raise AssertionError("uClinux re-exec must use a bounded, NULL-terminated argv")
    if '{"bcrelay-daemon-child", 0, 0, \'D\'}' not in source:
        raise AssertionError("re-exec child marker must use a distinct long-option value")
    if "case 'D':" not in source or "if (!daemon_child)" not in source:
        raise AssertionError("daemon child marker must bypass recursive daemonization")
    if "execve(BCRELAY_BIN, new_argv, environ);" not in source or "_exit(127);" not in source:
        raise AssertionError("failed vfork exec must terminate with _exit")
    if "pipe(status_pipe)" not in source:
        raise AssertionError("daemon re-exec must report child startup status")
    if "fcntl(status_pipe[1], F_SETFD, status_flags | FD_CLOEXEC)" not in source:
        raise AssertionError("successful exec must close the status pipe")
    if "bcrelay_daemon_read_child_status(status_pipe[0]," not in source:
        raise AssertionError("daemon parent must distinguish exec success from failure")
    if "bcrelay_daemon_write_child_status(status_pipe[1], child_errno)" not in source:
        raise AssertionError("daemon child must report pre-exec failures")

    daemon_failure_call = "daemon_status = bcrelay_daemonize_checked(daemon, &daemon_error);"
    if daemon_failure_call not in source:
        raise AssertionError("HAVE_DAEMON must route through the checked daemon wrapper")
    if "if (daemon(0, 1) == -1)" in source:
        raise AssertionError("daemon() failure must not be logged and ignored")
    daemon_failure_start = source.index("if (daemon_status != 0)")
    daemon_failure_end = source.index("/* returns to child only */", daemon_failure_start)
    daemon_failure = source[daemon_failure_start:daemon_failure_end]
    for required in ("errno = daemon_error;", 'syslog_perror("daemon");', "closelog();", "return 1;"):
        if required not in daemon_failure:
            raise AssertionError("HAVE_DAEMON failure path must exit before mainloop: " + required)
    daemon_status_pos = source.index(daemon_failure_call)
    openlog_pos = source.index('openlog("bcrelay", LOG_PID, PPTP_FACILITY);', daemon_status_pos)
    if not (daemon_status_pos < openlog_pos < daemon_failure_start):
        raise AssertionError("syslog must be reopened before reporting daemonization failure")
    mainloop_pos = source.index("mainloop(argc,argv);", daemon_failure_end)
    if source.index("return 1;", daemon_failure_start) > mainloop_pos:
        raise AssertionError("failed daemonization must return before entering mainloop")

    vfork_start = source.index("if ((pid = vfork()) == 0)")
    fork_start = source.index("#else\n        int status_pipe[2];", vfork_start)
    fork_end = source.index("\n#endif\n}\n#endif", fork_start)
    fork_body = source[fork_start:fork_end]
    for required in (
        "if (pipe(status_pipe) < 0)",
        "bcrelay_daemon_read_fork_status(status_pipe[0],",
        "bcrelay_daemon_write_child_status(status_pipe[1], child_errno)",
        "bcrelay_daemon_write_child_status(status_pipe[1], 0)",
        "if (setsid() < 0)",
        "if (chdir(\"/\") < 0)",
        "close(status_pipe[1]);",
    ):
        if required not in fork_body:
            raise AssertionError("fork daemon setup handshake is incomplete: " + required)
    vfork_body = source[vfork_start:fork_start]
    if "bcrelay_daemon_read_child_status(status_pipe[0]," not in vfork_body:
        raise AssertionError("uClinux vfork daemon must retain the close-on-exec status reader")
    if "FD_CLOEXEC" not in vfork_body:
        raise AssertionError("uClinux vfork daemon must keep close-on-exec success signaling")
    if fork_body.index("bcrelay_daemon_read_fork_status") > fork_body.index("if (status_result == 0)"):
        raise AssertionError("fork daemon parent must read explicit child setup status before reporting success")
    if fork_body.index("if (status_result == 0)") > fork_body.index("_exit(0);"):
        raise AssertionError("fork daemon parent must not exit successfully before child setup confirmation")
    for setup in ("if (setsid() < 0)", "if (chdir(\"/\") < 0)"):
        setup_start = fork_body.index(setup)
        setup_end = fork_body.index("_exit(1);", setup_start)
        if "bcrelay_daemon_write_child_status(status_pipe[1], child_errno)" not in fork_body[setup_start:setup_end]:
            raise AssertionError("fork daemon must propagate each child setup failure")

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

        filter_harness = root / "bcrelay_interface_filter.c"
        filter_executable = root / "bcrelay_interface_filter"
        filter_harness.write_text(FILTER_HARNESS, encoding="utf-8")
        filter_build = subprocess.run(
            [compiler, "-std=gnu89", "-Wall", "-Wextra", "-Werror",
             "-fsanitize=address,undefined", "-fno-omit-frame-pointer",
             "-I", str(HEADER.parent), str(filter_harness), "-o", str(filter_executable)],
            text=True, capture_output=True, check=False)
        if filter_build.returncode:
            raise AssertionError(filter_build.stdout + filter_build.stderr)
        filter_run = subprocess.run(
            [str(filter_executable)], text=True, capture_output=True, check=False)
        if filter_run.returncode:
            raise AssertionError(filter_run.stdout + filter_run.stderr)

    print("BCrelay IPsec endpoint and discovery failure policies: PASS")
    print("BCrelay interface-filter empty-alternative regression: PASS")


if __name__ == "__main__":
    main()
