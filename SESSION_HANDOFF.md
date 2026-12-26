# Cross-session execution mandate

This repository is developed continuously across GPT conversations. Recover once, read this handoff and cited records, then execute source-backed work; do not stop at audit. Make small logical changes and atomic commits on main. Before context exhaustion, finish a safe slice, verify exact SHA and leave the next actionable task. Do not ask the user what to do next.

## Current repository state

- Repository Arlene206/padavan-4.4-2; branch main only.
- Parent SHA for current LAN DHCP checker correction: f95cd5ad8423d49ac3295f1fe683ee7221f1940f; read live main for resulting SHA.
- Frozen backup backup/pre-plugin-overhaul-2026-11-14: 72f4f157a084f8184b9597ca5bf334b8080e5807; read-only.
- Recent source commits: 70c38bcf85aabf557b98180bb1c21129013b27f3 (callback primary errno); a4452a0cdbfd998f2b6fbe1f23fe91b2bc844724 (invalid IA lifetime discard); cae05499f0200491ba8aa4fb46f20ce1c1b92257 / 9e76f093030b125c180b49eadfa58ca3d981baff (callback unlock diagnostics); 60a8d450c2156af429eb3babb17f4bc0e31f6bdf (handoff checkpoint); 62ee71a7f106e6f607a13c1dfaf06888589c91e7 (stale DUID reset); 02c5fae854c5b74400388cc2e0247979a6d4fa56 / f56236454583aa20233aca2ae6b5b2dc86002703 (stale checker fixes); d693307ba366fbbdf16fe32b8894e46820254f21 (detached-daemon regression API fix); 52d9acabeb0b4fe8f0a1f4b636f879113240f0d3 and f95cd5ad8423d49ac3295f1fe683ee7221f1940f (checker corrections).
- Callback retained-lock recovery already has deterministic fault-injection coverage; no further defect confirmed.

## Active task

1. Current commit updates LAN DHCP deconfig checker: actual stop_udhcpc_lan() captures errno in signal_errno, normalizes it to EIO if missing, then compares signal_errno to ENOENT/ESRCH. The checker had expected raw errno and is now aligned.
2. Exact-head run d693307ba366fbbdf16fe32b8894e46820254f21:
   - DHCPv6 IA run 52019235520 compiled and ran C regressions including detached-daemon rollback, then failed source checker because it expected old status-only grace rollback helper; corrected on f95cd5ad8423d49ac3295f1fe683ee7221f1940f.
   - WAN DHCP callback run 52019235493 compiled/ran DHCP lease and LAN callback policy tests, then failed checker at raw errno predicate; fixed in current commit.
   - XY-C1 run 52019235660 was in progress; process lifecycle 52019235706 was queued.
3. Exact-head f95... runs were empty at last poll; do not claim any validation for it. Poll the new SHA actions after commit, especially WAN callback, DHCPv6 IA, IPv6 service-type and AI handoff.
4. Prior parent 62ee: WAN 6rd run 52018695014 PASS; process lifecycle 52018695043 PASS; IPv6 service-type and WAN DHCP checker failures were source-contract-only and now addressed; IA exposed/fixed the regression compile bug. AI handoff and XY status must be checked on current SHA.
5. Once these checker/workflow failures resolve, continue with concrete IPv6 startup/callback error-propagation only; do not re-audit retained-lock path without evidence.

## Verification boundary

- d693 DHCPv6 IA C regression binaries passed, including detached-daemon startup rollback, before stale checker failure.
- d693 WAN DHCP lease and LAN callback policy binaries passed before stale checker failure.
- f95 fixed IA caller checker; current commit fixes LAN PID errno checker. No local Python or C test run is claimed.
- No MIPS/uClibc build, TRX/artifact check, physical router validation claimed.

## Mandatory handoff checkpoint

The checkpoint is mandatory; document changes are conditional.

Before ending, inspect live main, exact-head Actions, current handoff, active task and verification boundary. Record material changes and next action. PASS/FAIL transitions are checkpoint information. If all are accurate, conclude no file change/no commit; never make a no-op commit.

## Exact first action for next GPT

Read live main; query exact-head push Actions for WAN DHCP callback, DHCPv6 IA, IPv6 service-type and AI handoff. Inspect any failed logs and repair actual issues. Then continue with the first confirmed source-backed IPv6 startup/callback defect. Re-fetch main before writes; create all blobs, one complete tree/commit and update with force=false and exact expected_sha.

## Standing rules

- Source change -> regression -> atomic commit -> exact-SHA Actions. PENDING does not block independent work; FAIL requires log-based correction.
- Never force-push, create branches/PRs, or touch frozen backup.
- Do not claim tests, builds, artifacts or hardware checks unless performed.
