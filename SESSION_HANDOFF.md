# Cross-session execution mandate

This repository is developed continuously across GPT conversations. Recover once, read this handoff and cited records, then execute source-backed work; do not stop at audit. Make small logical changes and atomic commits on main. Before context exhaustion, finish a safe slice, verify the exact SHA and leave the next actionable task. Do not ask the user what to do next.

## Current repository state

- Repository: Arlene206/padavan-4.4-2; development branch main only.
- Parent SHA for current CI contract corrections: 599f328cf0b36661c8cd5320f03cf0b563128c50; read the live main ref for the resulting commit SHA.
- Frozen backup backup/pre-plugin-overhaul-2026-11-14: 72f4f157a084f8184b9597ca5bf334b8080e5807; read-only.
- Recent source fixes:
  - 70c38bcf85aabf557b98180bb1c21129013b27f3: preserve primary DHCPv6 callback errno across session unlock failure.
  - a4452a0cdbfd998f2b6fbe1f23fe91b2bc844724: discard malformed IAADDR/IAPREFIX options with preferred lifetime > valid lifetime.
  - cae05499f0200491ba8aa4fb46f20ce1c1b92257 and 9e76f093030b125c180b49eadfa58ca3d981baff: callback early-exit unlock diagnostics and source contract.
  - 62ee71a7f106e6f607a13c1dfaf06888589c91e7: clear stale DHCPv6 DUID before optional WAN MAC override.
  - d693307ba366fbbdf16fe32b8894e46820254f21: fix detached-daemon rollback regression to use errno-aware API.
- Subsequent checker corrections are in 02c5fae854c5b74400388cc2e0247979a6d4fa56, f56236454583aa20233aca2ae6b5b2dc86002703, 52d9acabeb0b4fe8f0a1f4b636f879113240f0d3, f95cd5ad8423d49ac3295f1fe683ee7221f1940f and 599f328cf0b36661c8cd5320f03cf0b563128c50. The current commit additionally corrects two error-propagation checker assumptions described below.
- Callback retained-lock recovery already has fault-injection coverage for descriptor reuse, poison rejection, unlink-failure lock retention, waiter exclusion and generation recovery; no new defect confirmed in that area.

## Active task

1. Verify exact-head Actions for the current commit: WAN DHCP callback, AI handoff documentation, XY-C1, IPv6 service-type and DHCPv6 IA if triggered.
2. Latest parent exact-head statuses at last poll for SHA 599f328...:
   - WAN DHCP callback run 52019587311: QUEUED.
   - AI handoff run 52019587298: IN_PROGRESS.
   - XY-C1 run 52019587398: QUEUED.
3. Newly diagnosed stale checker failures:
   - IPv6 service-type run 52019081428 on f562364... failed because its callback check still expected `errno = saved_errno;`, but the implementation uses `dhcp6c_callback_primary_errno(saved_errno, unlock_errno)` after capturing/logging unlock failure. Corrected in this commit.
   - XY-C1 run 52019235660 on d693307... failed because firmware checker expected inline errno restoration, but current firmware preparation correctly calls `rc_service_lifecycle_restore_errno(saved_errno > 0 ? saved_errno : EIO)`. Checker now verifies the call and helper's EIO fallback.
   - WAN DHCP callback run 52019235493 on d693... and DHCPv6 IA run 52019235520 had checker-only failures that were fixed on main by later checker commits.
4. After exact-head CI settles, continue with a concrete source-backed IPv6 startup/callback defect. Do not repeat retained-lock audit without new evidence.

## Verification boundary

- On d693 SHA, DHCPv6 IA regression C binaries passed through detached-daemon rollback before the checker rejected an obsolete caller-helper name; fixed in f95cd5a...
- On d693 SHA, WAN DHCP C binaries passed before a stale LAN PID errno checker; fixed in 599f...
- On f562 SHA, the IPv6 teardown/service C regressions passed before the callback-error checker used a retired errno ordering.
- On d693 SHA, XY-C1 validation passed earlier compiled policy tests but its firmware update notification checker failed on the outdated inline errno assertion.
- The current commit changes checker contracts only. No local checker/C execution, MIPS/uClibc firmware build, TRX artifact verification or physical-router test is claimed. The latest current-main Actions were queued/in progress as listed above; they do not yet validate this commit.

## Mandatory handoff checkpoint

The checkpoint is mandatory; document changes are conditional.

Before ending, inspect the live main ref, relevant exact-head Actions, current handoff, active task and verification boundary. Record material changes and the next concrete task. A relevant PASS/FAIL transition is checkpoint information. If all checkpoint facts and the first action are already accurate, explicitly conclude no file change/no commit; never create a no-op commit. If a handoff edit is necessary, include it atomically with related work where practicable.

## Exact first action for next GPT

Read live main and query exact-head push Actions for WAN DHCP callback, AI handoff, XY-C1, IPv6 service-type and DHCPv6 IA. Inspect failed job logs. Then continue with the first confirmed source-backed IPv6 startup/callback issue. Re-fetch main before every write; create all blobs, one complete Git tree and one commit, then update main with force=false and exact expected_sha.

## Standing rules

- Source change -> regression -> atomic commit -> inspect Actions for exact SHA. PENDING does not block independent work; FAIL requires diagnosis and repair.
- Never force-push. Never create development branches or PRs. Never modify the frozen backup.
- Do not claim tests, builds, firmware artifacts or hardware checks unless actually completed.
