# Cross-session execution mandate

## Current repository state

- Live development branch: `main` = `74f0c7b785416cc0cb4f43777c423435b895d144`.
- Frozen backup: `backup/pre-plugin-overhaul-2026-11-14` = `72f4f157a084f8184b9597ca5bf334b8080e5807`; unchanged and read-only.
- Latest production change: `74f0c7b7` — `fix(rc): protect singleton monitor locks from shared-dir replacement`. The complete commit moves detect_link and detect_internet singleton lock files out of non-sticky, world-writable `/var/run` and provisions all three WAN/link/Internet monitor lock inodes in sticky `/tmp` during PID 1 setup, before `mdev -s`.
- `trunk/user/scripts/files/sbin/dev_init.sh` remains tracked executable mode `100755`.
- The last production-source SHA with completed XY-C1 firmware build/TRX/artifact evidence is `f5d4351592a0fb8903cb7bb8fe49bac893a9bb36`. Later source changes are not covered by that L3 result. No physical-router L4 test has been performed.
- No local checkout, cross-toolchain or router was available; validation claims below are only exact-head GitHub Actions results.

## Active task

- Completed this session: detect_wan's `/tmp/detect_wan.lock` was not PID1-provisioned, allowing pre-squatting before its first acquisition; detect_link and detect_internet used replaceable `/var/run/*.lock` files inside a world-writable non-sticky directory. Moved the latter two lock paths to `/tmp`, and provisioned all three root-owned 0600 lock files before coldplug. Their existing flock inode validation/concurrency semantics remain unchanged.
- The PID1 shell regression, static boot checker, and each detector's workflow now verify the root lock is provisioned before the first mdev scan. The exact-head host Actions for all three detector regressions and PID1 boot policy passed on `74f0c7b785416cc0cb4f43777c423435b895d144`.
- Completed review slices in earlier work included PID1 init/shutdown/notification status aggregation, service start/stop rollback, WAN/LAN/IPv6/PPP transitions, wireless 802.1X rollback, firmware-update background-service snapshot/restore, WireGuard/ZeroTier/FRP lifecycle locking, storage hotplug and Aria2. Do not repeat these audits without new evidence.
- Next independent investigation: inspect firmware-update abort restoration through `firmware_update_restore_eapol_service()`, `start_auth_eapol_if_configured()`, and `start_auth_kabinet_if_configured()`. Determine from the real caller/callee path whether protocol, interface and auth-mode NVRAM keys can be observed across different generations. Reproduce a torn-read scenario before changing C; do not invent a race from multi-key reads alone.

## Verification boundary

Exact production-source SHA `74f0c7b785416cc0cb4f43777c423435b895d144`:
- PASS: detect_link singleton launch race #53141591014, including PID1 lock provisioning, GNU C security/concurrency regression and daemon/PID publication order.
- PASS: detect_internet singleton launch race #53141591039, including PID1 lock provisioning, GNU C security/concurrency regression and production ordering.
- PASS: WAN gateway ARP/socket stability #53141591047, including PID1 WAN lock provisioning and all detector lock, socket, NVRAM and DHCP regressions.
- PASS: PID 1 mdev hotplug configuration security #53141590907, including `dev_init_boot_policy.sh` and static publication checks.
- PASS: GitHub Actions Workflow File Size Guard #53141590891; AI handoff documentation contract #53141590975; WAN IPv4 connectivity status #53141590922; AP/router mode checked-consumer #53141590965; Ralink IAPP lifecycle #53141590913; detect_internet signal lifecycle #53141590904; FRP asynchronous startup #53141590894; USB modem identity #53141590898; ZeroTier lifecycle #53141590925; Process lifecycle inventory #53141590881. Every listed run reports exact `head_sha=74f0c7b785416cc0cb4f43777c423435b895d144` and `success`.
- PENDING at last inspection: Wireless DBDC production cross-build #53141590976; AliyunDrive WebDAV lifecycle #53141590879; XY-C1 Firmware Validation #53141591140. XY-C1 had only begun dependency installation; Build XY-C1, TRX verification and artifact upload had not run. Do not claim L3 for `74f0c7b785416cc0cb4f43777c423435b895d144` unless all three pass on this exact SHA.
- No local compilation/test, standalone firmware build, artifact checksum, or physical-router L4 result is claimed.

## Exact first action for the next GPT

1. Refresh live `main` and frozen backup. Poll exact-source pending runs #53141590976, #53141590879 and #53141591140; inspect logs only for failures. Do not wait on pending checks before independent work.
2. Continue the EAPOL firmware-update rollback/NVRAM consistency investigation described in Active task. Fetch the current exact-source callers and their NVRAM transaction APIs; build a deterministic interleaving reproduction if a torn-generation read is plausible.
3. For a confirmed defect, change production source, add a focused regression and source/build contract, test it, then publish one complete Git tree and one atomic main commit with non-forced expected-SHA update. Check Actions attached to that exact new commit.


## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST compare live `main`, frozen backup, the source baseline, exact-head Actions, validation boundary and the exact next action before ending. If all facts remain accurate, leave the handoff untouched.

## Continuous execution rules

- Develop only on `main`. Each logical slice uses one atomic main commit: create all blobs, one complete tree, one commit, then update main with the expected parent SHA and a non-forced compare-and-swap. No per-file intermediate commits, force-pushes, branches or PRs.
- PENDING is not a blocker for independent work. On FAIL, inspect the complete job log before changing code or a checker. Never transfer a result between different SHAs.
- Before context exhaustion, finish a safe source/test slice, publish it atomically, inspect exact-SHA Actions and leave an accurate handoff. Do not start work that cannot be safely completed with the remaining context.
- Do not ask the user what to do next or request repeated authorization. Do not claim tests, commits, builds, firmware artifacts or hardware checks that were not actually performed.
- Recover old handoff history from Git history; preserve existing archives/indexes byte-for-byte and do not create routine snapshots.
