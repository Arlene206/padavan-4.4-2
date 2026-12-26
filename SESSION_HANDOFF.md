# Cross-session execution mandate

This repository is developed continuously across GPT conversations. Recover once, read this handoff and cited records, then execute source-backed work; do not stop at audit. Make small logical changes and atomic commits on main. Before context exhaustion, finish a safe slice, verify exact SHA and leave the next actionable task. Do not ask the user what to do next.

## Current repository state

- Repository Arlene206/padavan-4.4-2; branch main only.
- Parent SHA for current DHCPv6 rollback checker update: 52d9acabeb0b4fe8f0a1f4b636f879113240f0d3; read live main for resulting SHA.
- Frozen backup backup/pre-plugin-overhaul-2026-11-14 at 72f4f157a084f8184b9597ca5bf334b8080e5807; read-only.
- Recent work: 70c38bcf85aabf557b98180bb1c21129013b27f3 (callback primary errno); a4452a0cdbfd998f2b6fbe1f23fe91b2bc844724 (invalid IA lifetime options discarded); cae05499f0200491ba8aa4fb46f20ce1c1b92257 / 9e76f093030b125c180b49eadfa58ca3d981baff (callback unlock diagnostics); 60a8d450c2156af429eb3babb17f4bc0e31f6bdf (handoff checkpoint); 62ee71a7f106e6f607a13c1dfaf06888589c91e7 (stale DUID cleanup); 02c5fae854c5b74400388cc2e0247979a6d4fa56 and f56236454583aa20233aca2ae6b5b2dc86002703 (stale checker corrections); d693307ba366fbbdf16fe32b8894e46820254f21 (detached-daemon regression API fix); 52d9acabeb0b4fe8f0a1f4b636f879113240f0d3 (checker delimiter correction).
- Retained callback-lock path already has fault-injection tests for descriptor reuse, poison rejection, unlink-failure retention, waiter exclusion and generation recovery.

## Active task

1. Current commit corrects a stale DHCPv6 source-checker expectation: production invokes detached_daemon_start_rollback_with_grace_ops_and_errno(), but checker expected the old status-only helper. Exact-head DHCPv6 IA run 52019235520 on d693... compiled and ran the test binaries, including fixed detached-daemon rollback regression, but failed this source checker assertion.
2. Query exact-head Actions for the new live SHA, particularly DHCPv6 IA, WAN DHCP callback, IPv6 service-type and AI handoff. Inspect failed logs.
3. On parent SHA 62ee71a: IA workflow failed at the detached-daemon test before this fix, while earlier IA/pktinfo/DUID C tests passed; WAN callback failed in stale LAN IAPP checker; IPv6 service-type failed in C macro line-splice checker. Parent commits corrected those contracts. WAN 6rd and process inventory were PASS; XY-C1 was pending and AI handoff had been cancelled during the rapid commit sequence.
4. Once exact-head checker workflows pass, continue with a specific IPv6 startup/callback defect confirmed from source. Do not repeat the already-covered retained-lock audit.

## Verification boundary

- d693 SHA: detached-daemon C regression binary passed, but DHCPv6 start checker failed on the stale helper-name assertion; therefore whole IA workflow not PASS.
- No local C/Python checks, target MIPS/uClibc build, TRX/artifact verification or hardware/router test is claimed.
- Exact-head Actions for 52d9/follow-up not yet confirmed.

## Mandatory handoff checkpoint

The checkpoint is mandatory; editing this file is conditional.

Before ending, inspect live main, relevant exact-head Actions, current handoff, active task and verification boundary. Record material changes and next concrete task. PASS/FAIL transitions are checkpoint information. If everything is accurate, explicitly conclude no file change/no commit; never create a no-op commit.

## Exact first action for next GPT

Read live main and query exact-head push Actions for DHCPv6 IA, WAN DHCP callback, IPv6 service-type and AI handoff. Inspect failures. Then continue with the first confirmed IPv6 startup/callback defect. Re-fetch main before writes; create full blobs, one complete tree and commit, then update with force=false and exact expected_sha.

## Standing rules

- Source change -> test -> atomic commit -> exact-SHA Actions. PENDING does not block independent work; FAIL requires log-based repair.
- Never force-push, create development branches/PRs or touch backup.
- Do not claim tests, builds, artifacts or hardware validation unless actually completed.
