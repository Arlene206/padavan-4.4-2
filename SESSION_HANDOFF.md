# Cross-session execution mandate

This repository is being developed continuously across GPT conversations. Recover the project once, read this handoff and cited records, then execute the first source-backed task. An audit is a means, not the default endpoint. Use one logical slice, one atomic main commit. Before context exhaustion, finish the safe slice, commit and verify the exact SHA, then leave the next concrete task here. Do not ask the user what to do next.

## Current repository state

- Repository: Arlene206/padavan-4.4-2; development ref main only.
- Parent SHA for the current DHCPv6 rollback regression fix: f56236454583aa20233aca2ae6b5b2dc86002703. Read live main for resulting SHA.
- Frozen backup backup/pre-plugin-overhaul-2026-11-14: 72f4f157a084f8184b9597ca5bf334b8080e5807; read-only.
- Recent commits: 70c38bcf85aabf557b98180bb1c21129013b27f3 (DHCPv6 callback primary errno); a4452a0cdbfd998f2b6fbe1f23fe91b2bc844724 (invalid IA option discard); cae05499f0200491ba8aa4fb46f20ce1c1b92257 and 9e76f093030b125c180b49eadfa58ca3d981baff (callback unlock diagnostics/checker); 60a8d450c2156af429eb3babb17f4bc0e31f6bdf (handoff checkpoint); 62ee71a7f106e6f607a13c1dfaf06888589c91e7 (stale DHCPv6 DUID cleanup); 02c5fae854c5b74400388cc2e0247979a6d4fa56 and f56236454583aa20233aca2ae6b5b2dc86002703 (CI source checker corrections).
- Callback retained-lock recovery review has existing fault-injection coverage; no new issue established.

## Active task

1. Current commit repairs an actual test compile error exposed by DHCPv6 IA workflow 52018695072 on SHA 62ee71a. That job passed the preceding IA C regressions, then failed because a test referenced undeclared stop_errno and called an API without that output. It now declares the output and calls detached_daemon_start_rollback_with_ops_and_errno().
2. The parent f562364... only has queued AI handoff run 52019081490 and IPv6 service-type run 52019081428 at last check; query exact-head Actions for the current SHA, especially DHCPv6 IA and WAN DHCP callback (both workflows include detached_daemon_start_policy.c).
3. Parent 62ee runs: IPv6 service-type failed only in a checker due C macro line splice handling (fixed on main by explicit chr construction in f562...); WAN callback failed only in LAN checker with an obsolete IAPP inline declaration (fixed in f562...); WAN 6rd run 52018695014 passed; process lifecycle run 52018695043 passed; IA workflow failed at detached daemon regression compile (fixed by this commit); AI documentation run 52018695080 cancelled; XY-C1 52018695018 was in progress at last poll.
4. Continue with independently confirmed IPv6 startup/callback defects after exact-head CI triage; do not re-audit retained callback-lock behavior without new evidence.

## Verification boundary

- Parent 62ee DHCPv6 IA tests passed: IA publication policy, DHCPv6 signal snapshot/source contract, DUID HW identity, packet-info socket, ancillary bounds, before detached-daemon rollback test compile failed.
- Parent 62ee WAN IPv6 C policy tests passed before checker failure; WAN 6rd and process inventory passed.
- f562364 fixes two checker assumptions but no local script execution is claimed.
- No local C/Python tests, MIPS/uClibc firmware build, TRX artifact validation or physical-router test is claimed for current changes. New exact-head Actions must validate.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.

Before ending a session inspect live main, relevant exact-head Actions, current handoff, active task and verification boundary. Record material changes and the first actionable next task. Relevant PASS/FAIL transitions are checkpoint information. If all information is already accurate, explicitly conclude no file change/no commit; never create a no-op commit. If a handoff edit is required, combine it atomically with relevant work where practicable.

## Exact first action for the next GPT

Read the live main SHA, query exact-head push Actions for DHCPv6 IA publication, WAN DHCP callback, IPv6 service-type and AI handoff; inspect failed job logs. Then continue with the first confirmed source-backed IPv6 issue. Re-fetch main before every write; build all changed blobs, one complete tree and commit, update with force=false and exact expected_sha.

## Standing rules

- Modify source, add regression, atomic commit, then inspect Actions for that exact SHA. PENDING does not block independent work; FAIL requires log-based repair.
- Never force-push. Never create dev branches or PRs. Never modify backup.
- Do not claim tests/builds/artifacts/hardware validation unless completed.
