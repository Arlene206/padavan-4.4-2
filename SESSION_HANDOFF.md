# Cross-session execution mandate

Recover once, then execute. Before context exhaustion, finish the current safe slice and update this handoff with source baseline, exact-SHA test evidence, and the next concrete task. Each logical task uses one atomic main commit: create all changed blobs and one complete Git tree before creating the commit, then advance `main` with a non-forced compare-and-swap using the expected SHA. Do not create development branches or PRs, and never alter the immutable backup.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect live main and backup, compare this handoff with the current main SHA and exact-head Actions, and record material changes before ending. If all checkpoint facts and the first action are already accurate, conclude the checkpoint with no file change and no no-op commit.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`.
- Current main: 7e2fc935d36d54ad5a5edab8dc57a6fdee405d50 (RWFS UBI sysfs-class fail-closed source and regression fix; parent 371369d238f6bae7fe01b82775023f7cbcfcc329).
- Immutable backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; unchanged and read-only.
- PR #1 remains closed/unmerged; valid prior work was ported directly to main at `74b66ff960457379518d13c723c44a3515e6a228`. No complete local checkout exists; use GitHub blobs/tree/commit/ref APIs.

## Completed work and exact-SHA evidence

- Dogcom CLI path hardening: `457dbc9efb1af94c7b67bf065f9dd2b7950c4e9e`; CLI host regression #52171229394 PASS.
- Dogcom DHCP/PPPoE parser guards plus fail-fast workflow: `1bef6e18e09bf041b94fd1322d5fb50d99827469`; exact Dogcom #52172811333 PASS (patch application, build/warning gate, CLI invalid-path cases, both parser modes).
- LAN DNS NULL normalization before legacy `foreach`: `4d33c54345cb68525323cc31bda157e9da22d77a`; WAN DHCP callback #52173463939 PASS; XY-C1 #52173463850 PASS and DBDC #52173464020 PASS for both JCG boards through firmware Build, TRX verification and artifact upload on that exact SHA. No physical L4.
- Aria2 extraction fail-fast: `95443ee499c9e240836310b118038915778d8034`; exact #52174695013 completed Make regression, upstream configure/compile, path-confinement runtime and shipped MIPS/uClibc helper link-check.
- Aria2 interrupted-extraction recovery: `43ddf51bbafd8f3273bf95698f28e455a4b3940c`; exact #52175051263 completed the make regression, configure/compile, safe nested outputs/traversal rejection and MIPS/uClibc helper link-check.
- Aria2 dependency-graph regression/docs follow-up: `21bc0e6063ec499f9372cb0418e28158188001d5`; exact Aria2 Action #52176174030 COMPLETED SUCCESS through parallel-make regression, upstream configure/compile, safe nested outputs/traversal rejection, and shipped MIPS/uClibc helper link-check. XY-C1 #52176173949 was host-only and correctly skipped production Build/TRX/artifacts because that commit changed only Aria2 tests/docs.
- Shadowsocks TPROXY cleanup hardening: `cce4a69e18c9daabec788fa8a1c92fe81d5a93e2`. Exact fixture corrections landed in `57a2444219b306107c043f5c52efb6893051622b` (line continuations) and `cfb474cbe136abc24d0e3476e8e7f1f0c67e34c4` (quoted-heredoc mock loggers). Exact Shadowsocks Action #52176334986 on cfb completed SUCCESS: shell syntax, full startup status regression including injected TPROXY policy-rule/route/ipset delete failures and successful cleanup, DNSMasq directive cleanup, bounded process lifecycle, lifecycle lock/action serialization, adblock publication, and shutdown ordering/ROMFS integration all PASS.
- AI handoff contract #52176334993 on cfb completed SUCCESS. Process inventory #52176334970 on cfb completed SUCCESS.


## Active task

- Source fix committed on exact main SHA 7e2fc935d36d54ad5a5edab8dc57a6fdee405d50: rwfs_ubi_attachment_presence() previously checked only /sys/class; if /sys/class/ubi itself was missing or unmounted, stat(/sys/class/ubi/ubiN) returned ENOENT and was incorrectly interpreted as a confirmed absent UBI device. During teardown this could let umount_rwfs_partition() report the UBI detach postcondition complete without a trustworthy sysfs observation.
- The fix validates /sys/class/ubi exists and is a directory before treating a missing per-device ubiN path as ABSENT. Class stat errors preserve errno (or EIO if missing); a non-directory class path returns ENOTDIR. Added GNU89 policy regression cases for class ENOENT/EACCES/missing errno/non-directory, and extended scripts/check_rwfs_mount_integration.py to require the class validation before the individual UBI probe.
- Changed files in 7e2fc935d36d54ad5a5edab8dc57a6fdee405d50: trunk/user/rc/src/common_ex.c, trunk/user/rc/src/storage_rwfs_mount_policy.h, trunk/user/rc/src/tests/storage_rwfs_mount_policy.c, scripts/check_rwfs_mount_integration.py. Existing Process Lifecycle and XY-C1 path filters already include all four paths; no workflow trigger weakening or workflow edits were needed.
- Exact-SHA Actions 7e2fc935d36d54ad5a5edab8dc57a6fdee405d50: USB storage-hotplug #52183576294 IN_PROGRESS, process lifecycle #52183576324 IN_PROGRESS, XY-C1 firmware #52183576254 IN_PROGRESS, wireless DBDC #52183576226 IN_PROGRESS. PID 1 mdev security #52183576135 PASS; crond lifecycle #52183576230 PASS. Other triggered checks were queued or in progress at last poll. Use only runs whose head_sha equals 7e2fc935d36d54ad5a5edab8dc57a6fdee405d50.
- No complete local checkout is available, so no local C/Python execution is claimed. The host regressions are delegated to the exact-SHA Actions above. No physical router runtime L3 or hardware L4 is claimed.
- Continue the P1 RC/PID1 startup-result queue with a distinct caller-backed defect; the reviewed init_router()/start_services_once() aggregation and existing PID1 conditional-poll/console recovery path were not changed in this slice. Do not reopen the completed PID-file ENOENT policy without new evidence.

## Verification boundary and outstanding Actions

- Exact source SHA 7e2fc935d36d54ad5a5edab8dc57a6fdee405d50: USB storage-hotplug #52183576294, process lifecycle #52183576324, XY-C1 #52183576254 and wireless DBDC #52183576226 were IN_PROGRESS at handoff. PID 1 mdev security #52183576135 and crond lifecycle #52183576230 were PASS. The other push workflows attached to this exact SHA were queued or in progress at last poll.
- The RWFS unit test trunk/user/rc/src/tests/storage_rwfs_mount_policy.c is compiled with GNU89, -Wall -Wextra -Werror, ASan and UBSan by the existing Process Lifecycle/XY-C1 validation workflows; the same runs execute scripts/check_rwfs_mount_integration.py. Results must be checked against exact head_sha 7e2fc935d36d54ad5a5edab8dc57a6fdee405d50.
- Earlier exact evidence remains unchanged: Aria2 FD9 process identity, inventory and handoff validation passed on 3f9f3a5a70de48513f20948ace04948dc713ed31; PID1 recovery-console correction passed process lifecycle and mdev security on 371369d238f6bae7fe01b82775023f7cbcfcc329. Do not treat unrelated/descendant green checks as validation of 7e2fc935d36d54ad5a5edab8dc57a6fdee405d50.
- No local shell test, local MIPS build, router runtime L3, or physical-router L4 was run in this environment. Firmware Build/TRX/artifacts and hardware validation remain separate gates.

## Exact first action for the next GPT

1. Inspect exact-7e2fc935d36d54ad5a5edab8dc57a6fdee405d50 Actions #52183576294 (USB storage), #52183576324 (process lifecycle), #52183576254 (XY-C1), and #52183576226 (DBDC). If any fail, inspect the failing job logs and fix the cause; do not wait on pending jobs before continuing independent work.
2. Continue P1 RC/PID1 startup-result propagation with a separate, reproducible caller-backed defect, preserving first-error and rollback semantics. The active source slice here was the RWFS UBI sysfs observation path.
3. Keep backup/pre-plugin-overhaul-2026-11-14 at 72f4f157a084f8184b9597ca5bf334b8080e5807 read-only. Do not reopen the completed PID-file ENOENT policy or the recovery-console conditional polling fix without new evidence.
