# SESSION HANDOFF

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`.
- Live `main` immediately before the AP monitor regression correction: `11a2231eb952c9154b3672e1481614ca31f4f04a`.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807` (unchanged; never modify).
- Root `dev_log.md` had 95 dated records before this commit and will have 96 after it.
- No local checkout/compiler is available; local shell tests and firmware builds are NOT RUN.

## Active task

- AP relay monitor lock regression had a false failure: it extracted and defined `ap_refresh_scan_process_counts()` in a subshell but forgot to invoke the function, so each case observed zero mock ps calls. The test now invokes it, and the Python source contract requires that invocation after `eval`.
- AdGuardHome now uses BusyBox `stat -c '%N'` instead of the firmware-disabled readlink applet. Its first exact Actions failed at shell syntax because the POSIX case alternatives were split after a pipe; `11a2231eb952c9154b3672e1481614ca31f4f04a` repairs that syntax, and the AdGuardHome process/config Actions on that SHA were queued.
- SQM lifecycle change `e4378e8440519a4de3d24ec61c94d481f4702d86` passed its dedicated workflow; shared firmware update checker repair `23d0e20837d5f76dc11ba98cd8648b86a0a46b05` corrected the stale rollback matcher.

## Completed engineering slices

1. WAN6 SIT route-record validation compile fix: `047c577624445491598709c9f8470250e8a3a3d8`.
2. DHCPv6 detached-launch readiness/rollback: `fed9ca408edae62aa60c668694d2e03575e739a6`, with checker repairs `8cdaabed5c223d40479e3ff009cc991d15df10c9`, `0c0cfa05e3bc6c48a45795d18468f75bb2dc27a6`, `8255d69ed0783caf140a25181df9d32eaed1e7cd`, `baf322733249633ea8a4bbd8c54e575ce6062b22`.
3. Bridge hotplug teardown race fix: `6f83d50a800c923b39ce81a0ac938210164e7d37`.
4. WAN teardown / IRQ / docs contract follow-ups: `78abf152542f485e5deec9236d80ecb773c5bb9a`, `3d5c3d68962995197cedbcddacb9263830b2c61d`, `ba908e959e0839ddc1c611194c7c34eb797c52b1`, `5bd1449e68ec919045f9a33c32e62e7667b5497b`.
5. DNS Forwarder strict NVRAM enable-selector validation and regression coverage: `2b0542f4d756e164471fd3f23ea1fe2ffa42ad95`, checker-scope correction `e4258f8cae4199a32542783b2d24ba60a3b914d4`, and exact loop-assertion correction `b5d12a981eca7bbd97d4d7227f9109464cbf9a2c`.
6. Mediatek Ethernet DMA teardown safety: `6d3a61eccd09ec14fa7de6752cbcc21d6f64032d`; if reset plus quiescence cannot be proven, DMA backing memory is not freed. The matching workflow checker count was corrected in `719a405616e7c81428e1646136d9de92ddae8982`.
7. SmartDNS process identity no longer depends on the unavailable BusyBox readlink applet: `9763c70a65dd931711924a06b63fa01506e1e2c9`, followed by checker/test updates `183a64805a75f935da56150b9b00df82a4d6bc4b`.
8. Wing/ipt2socks process identity now uses BusyBox-compatible stat-based executable identity rather than readlink: `fe39854e6c992ac0f53568e67eeaea7f331f7a85`.
9. FRP lifecycle implementation and regression follow-up: inspect the latest exact-head workflow for commit `bbd1df33c914244100ed18558ce606beaea2eb6c`; its subsequent fixture repair is `0b57b01ea7d12dc95955787e848ccc731490cf54`.

## Verification boundary

- SQM QoS lifecycle #47734468453, AI handoff #47734468501 and Process inventory #47734468472: **PASS** on `e4378e8`.
- AdGuardHome process identity #47735146836 and config security #47735146918 failed on `de3bd7a` due the initial POSIX case-pattern syntax error. The source syntax correction is on `11a2231`; AdGuardHome process #47735337619 and config #47735337613 were queued at last inspection.
- Process lifecycle #47734850971 failed on `23d0e20` because AP test's extracted monitor helper was not called. This commit adds the invocation and checker coverage; exact Process/XY runs are pending.
- Process inventory #47735146830 and AI handoff #47735147040 passed on `de3bd7a`. XY-C1 #47735146828 was still in progress; older #47734851999 on `23d0e20` also in progress. No L3 claim until same-SHA build/TRX/artifact passes.
- No local shell test, MIPS build or physical-router test was run. L4 remains NOT VERIFIED.

## Cross-session execution mandate

Recover once, then execute. Use one atomic main commit per logical slice. For a multi-file change, create every blob, one complete Git tree and one commit, then update main with `force:false` and `expected_sha` equal to the fetched parent. Never force-push, never modify the frozen backup, and never split one logical change into partial file commits. On PASS continue; on FAIL inspect logs and repair; on PENDING continue independent work.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Before context exhaustion, inspect live main and the frozen backup, current production-source baseline, active task, exact-SHA Actions, validation boundaries and blockers. If the current facts and exact first action are already accurate, explicitly conclude the check with no file change and do not create a no-op commit.

## Exact first action for the next GPT

1. Fetch live `main` and frozen backup; verify backup remains `72f4f157a084f8184b9597ca5bf334b8080e5807`.
2. Inspect exact-head Process lifecycle and XY-C1 runs triggered by this AP fixture/checker fix. Verify the one-ps lock cases truly run.
3. Inspect AdGuardHome process/config results for the POSIX correction `11a2231`; fix any identity fixture or BusyBox `stat %N` mismatch.
4. Recheck XY-C1 on latest exact source SHA; build/TRX/artifact must all pass on one SHA for L3.
5. Continue source-backed fixes in atomic commits; do not report local tests or router validation unless obtained.

## Recent main-branch Actions

#47735146836 AdGuardHome process identity: failed shell syntax on `de3bd7a`; POSIX case syntax corrected in `11a2231`, exact rerun queued.
#47735146918 AdGuardHome config security: same shell syntax gate failure on `de3bd7a`; exact rerun queued on `11a2231`.
#47735146830 Process inventory: PASS on `de3bd7a`; #47735147040 AI handoff: PASS on `de3bd7a`.
#47734850971 Process lifecycle regression: failed on `23d0e20` because AP fixture defined but did not invoke extracted monitor helper; fixed in current commit.
#47735146828 XY-C1: in progress on `de3bd7a`; #47734851999 XY-C1: in progress on `23d0e20`.
