# Cross-session execution mandate

This repository is developed continuously across GPT conversations. Recover once, read this handoff and cited records, then execute source-backed work; do not stop at audit. Make small logical source/test changes and atomic main commits. Before context exhaustion, complete the safe slice, verify the exact SHA and leave the next actionable task. Do not ask the user what to do next.

## Current repository state

- Repository Arlene206/padavan-4.4-2; development branch main only.
- Parent SHA for current source-checker delimiter correction: d693307ba366fbbdf16fe32b8894e46820254f21; read live main for resulting SHA.
- Frozen backup backup/pre-plugin-overhaul-2026-11-14 at 72f4f157a084f8184b9597ca5bf334b8080e5807; never modify.
- Recent commits: 70c38bcf85aabf557b98180bb1c21129013b27f3 (callback primary errno); a4452a0cdbfd998f2b6fbe1f23fe91b2bc844724 (invalid IA lifetime options discarded); cae05499f0200491ba8aa4fb46f20ce1c1b92257 / 9e76f093030b125c180b49eadfa58ca3d981baff (callback unlock diagnostics); 60a8d450c2156af429eb3babb17f4bc0e31f6bdf (handoff checkpoint); 62ee71a7f106e6f607a13c1dfaf06888589c91e7 (stale DUID cleanup); 02c5fae854c5b74400388cc2e0247979a6d4fa56 / f56236454583aa20233aca2ae6b5b2dc86002703 (IPv6/LAN checker corrections); d693307ba366fbbdf16fe32b8894e46820254f21 (fix detached-daemon rollback regression compile error).
- Retained callback-session lock handling already has fault-injection coverage; no additional defect was found in the prior pass.

## Active task

1. Query exact-head Actions for this live SHA: DHCPv6 IA publication and WAN DHCP callback (test file detached_daemon_start_policy.c is in both workflows), IPv6 service-type and AI handoff.
2. On SHA 62ee71a:
   - DHCPv6 IA workflow 52018695072 passed earlier IA policy, signal, DUID HW, packet-info and callback tests, then failed because test_pptpd_recovery_keeps_primary_errno_when_child_remains referenced undeclared stop_errno and used the status-only wrapper. Commit d693... fixes the test by declaring stop_errno and calling detached_daemon_start_rollback_with_ops_and_errno().
   - WAN callback 52018694989 failed only in checker because it expected the obsolete inline IAPP declaration.
   - IPv6 service-type 52018695038 passed all C steps but failed on unstripped C macro line continuations.
   - WAN 6rd 52018695014 and process lifecycle 52018695043 passed.
3. Parent f562... repaired LAN checker ordering and macro splice normalization. Its AI handoff 52019081490 and IPv6 service-type 52019081428 were queued when last checked; do not copy status to current SHA.
4. This follow-up fixes the function-delimiter string in checker introduced by d693...; now verify exact-head checks, then continue with a concrete IPv6 startup/callback defect.

## Verification boundary

- D693307ba366fbbdf16fe32b8894e46820254f21 changes the GNU89 rollback regression test and the source checker. No production C implementation changed in that slice.
- The test uses the explicit cleanup-errno-output API, so it still checks primary startup errno and separately checks stop errno.
- No local C/Python run, MIPS/uClibc build, TRX/artifact test or router test is claimed. Exact-head GitHub Actions are required.

## Mandatory handoff checkpoint

The checkpoint is mandatory; document changes are conditional.

Before ending, inspect live main, relevant exact-head Actions, current handoff, active task and verification boundary. Record material state changes and the next concrete task. PASS/FAIL changes are checkpoint information. If everything is accurate, explicitly conclude no file change/no commit; never create a no-op commit.

## Exact first action for next GPT

Read live main, query exact-head push Actions for DHCPv6 IA publication, WAN DHCP callback, IPv6 service-type and AI handoff, and inspect failed logs. Then continue with the first confirmed IPv6 startup/callback defect. Before each write re-fetch main, create all blobs and one complete tree/commit, then update with force=false and exact expected_sha.

## Standing rules

- Source change -> test -> atomic commit -> inspect Actions for same SHA. PENDING does not block independent work; FAIL means inspect logs and repair.
- Never force-push, create branches/PRs or touch frozen backup.
- Never claim tests, builds, firmware artifacts or hardware tests that did not actually run.
