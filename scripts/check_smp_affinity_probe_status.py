#!/usr/bin/env python3
"""Verify SMP affinity interface discovery preserves unknown probe failures."""

from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]


def function_body(source: str, signature: str) -> str:
    start = source.index(signature)
    opening = source.index("{", start)
    depth = 0
    for position in range(opening, len(source)):
        if source[position] == "{":
            depth += 1
        elif source[position] == "}":
            depth -= 1
            if depth == 0:
                return source[opening + 1:position]
    raise AssertionError("unterminated function: " + signature)


def main() -> None:
    source = (ROOT / "trunk/user/rc/src/smp.c").read_text()
    policy = (ROOT / "trunk/user/rc/src/smp_affinity_policy.h").read_text()
    regression = (ROOT / "trunk/user/rc/src/tests/smp_affinity_policy.c").read_text()
    netutils = (ROOT / "trunk/user/shared/src/netutils.c").read_text()

    assert '#include "smp_affinity_policy.h"' in source
    assert "smp_affinity_interface_probe_result" in policy
    assert "probe_errno == ENODEV || probe_errno == ENXIO" in policy
    assert "return probe_errno > 0 ? probe_errno : EIO;" in policy
    for case in (
        "test_interface_probe_distinguishes_absence_from_unknown",
        "smp_affinity_interface_probe_result(-1, ENODEV, &exists) == 0",
        "smp_affinity_interface_probe_result(-1, ENXIO, &exists) == 0",
        "smp_affinity_interface_probe_result(-1, EACCES, &exists) == EACCES",
        "smp_affinity_interface_probe_result(-1, EPERM, &exists) == EPERM",
        "smp_affinity_interface_probe_result(-1, 0, &exists) == EIO",
        "smp_affinity_interface_probe_result(-1, ENOENT, &exists) == ENOENT",
    ):
        assert case in regression, "missing SMP affinity regression: " + case

    probe = function_body(source, "smp_affinity_probe_interface(const char *ifname")
    compact_probe = "".join(probe.split())
    assert (
        "errno=0;flags=get_interface_flags(ifname);probe_errno=errno;"
        "status=smp_affinity_interface_probe_result(flags,probe_errno,interface_exists);"
        "errno=status;returnstatus;"
    ) in compact_probe

    affinity = function_body(source, "set_cpu_affinity(void)")
    compact_affinity = "".join(affinity.split())
    assert "is_interface_exist(" not in compact_affinity
    for array, writer in (("mt7621a_rps", "rps_queue_set("),
                         ("mt7621a_xps", "xps_queue_set(")):
        probe_call = (
            f"smp_affinity_probe_interface({array}[i].ifname,&interface_exists)"
        )
        assert compact_affinity.count(probe_call) == 1
        call_at = compact_affinity.index(probe_call)
        fail_at = compact_affinity.index("if(probe_status!=0)", call_at)
        record_at = compact_affinity.index(
            "status=smp_affinity_record_status(status,probe_status);", fail_at
        )
        error_continue_at = compact_affinity.index("continue;", record_at)
        absent_at = compact_affinity.index("if(!interface_exists)", error_continue_at)
        absent_continue_at = compact_affinity.index("continue;", absent_at)
        writer_at = compact_affinity.index(writer, absent_continue_at)
        assert (
            call_at < fail_at < record_at < error_continue_at
            < absent_at < absent_continue_at < writer_at
        )

    flags = function_body(netutils, "get_interface_flags(const char *ifname)")
    ioctl_at = flags.index("if (ioctl(sockfd, SIOCGIFFLAGS, &ifr) < 0)")
    errno_clear_at = flags.rindex("errno = 0;", 0, ioctl_at)
    errno_capture_at = flags.index(
        "saved_errno = interface_probe_ioctl_errno_status(-1, errno);", ioctl_at
    )
    errno_restore_at = flags.index(
        "errno = netutils_errno_after_close(iflags, saved_errno);", errno_capture_at
    )
    assert errno_clear_at < ioctl_at < errno_capture_at < errno_restore_at

    print("SMP affinity checked-interface probe source contract: PASS")


if __name__ == "__main__":
    main()
