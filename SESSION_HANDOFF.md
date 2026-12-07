# SESSION HANDOFF

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`.
- Live `main` immediately before this POSIX syntax repair: `de3bd7a4c5c0395275ae10866d2f16dc8a859fb3`.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807` (unchanged; never modify).
- Root `dev_log.md` had 94 dated records before this commit and will have 95 after it.
- No local checkout/compiler is available; local shell tests and firmware builds are NOT RUN.

## Active task

- AdGuardHome process identity no longer calls the disabled BusyBox `readlink` applet. It uses the enabled `stat -c '%N'` format to validate both the procfs symlink path and executable target, with a second sample to reject execve races. The test simulates BusyBox output, asserts the XY-C1 applet config, and injects PID reuse and symlink changes.
- The first exact run exposed a POSIX syntax error in the new `case` alternatives: the line break after `|` had no continuation. This checker-only source syntax correction keeps both alternatives together; rerun of the AdGuardHome shell syntax and process identity Actions is required.
- SQM state preservation is covered by exact-SHA dedicated workflow PASS on `e4378e8440519a4de3d24ec61c94d481f4702d86`; a follow-up corrected the shared firmware-update/SQM checker in `23d0e20837d5f76dc11ba98cd8648b86a0a46b05`.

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

- SQM QoS lifecycle #47734468453, AI handoff #47734468501 and Process inventory #47734468472: **PASS** on exact SHA `e4378e8440519a4de3d24ec61c94d481f4702d86`.
- The shared firmware-update checker follow-up `23d0e20837d5f76dc11ba98cd8648b86a0a46b05` has Process #47734850971 **FAIL** on the AP monitor test (the test defined but never invoked its extracted snapshot function); XY-C1 #47734851999 was still running at last check.
- AdGuardHome process identity #47735146836 and config security #47735146918 **FAIL** on `de3bd7a` at POSIX shell syntax check; this commit repairs the invalid multiline case pattern and must be verified by exact-head reruns.
- Process inventory run #47735146830 **PASS** on `de3bd7a`; AI handoff #47735147040 and unrelated MiniUPnP/802.1x workflows also passed. XY-C1 #47735146828 was still running; do not claim L3 until build/TRX/artifact gates all pass on one SHA.
- No local shell test, MIPS build or physical-router test was run. L4 remains NOT VERIFIED.

## Cross-session execution mandate

Recover once, then execute. Use one atomic main commit per logical slice. For a multi-file change, create every blob, one complete Git tree and one commit, then update main with `force:false` and `expected_sha` equal to the fetched parent. Never force-push, never modify the frozen backup, and never split one logical change into partial file commits. On PASS continue; on FAIL inspect logs and repair; on PENDING continue independent work.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Before context exhaustion, inspect live main and the frozen backup, current production-source baseline, active task, exact-SHA Actions, validation boundaries and blockers. If the current facts and exact first action are already accurate, explicitly conclude the check with no file change and do not create a no-op commit.

## Exact first action for the next GPT

1. Fetch live `main` and the frozen backup; confirm backup remains `72f4f157a084f8184b9597ca5bf334b8080e5807`.
2. Inspect AdGuardHome process-identity and config-security exact-head Actions after the POSIX case correction; repair any deterministic failure from their job logs.
3. Continue fixing the AP monitor regression-test invocation: the extracted `ap_refresh_scan_process_counts` function must be explicitly invoked inside the simulated bash subshell so the one-`ps` assertion measures an actual scan, then rerun Process lifecycle regression.
4. Check XY-C1 #47735146828 and #47734851999 for same-SHA build/TRX/artifact completion; do not wait idle for pending builds.
5. Keep later work source-backed, atomic, and validated on exact SHAs; no L3/L4 claims without evidence.

## Recent main-branch Actions

#47735146836 AdGuardHome process identity: completed/failure on `de3bd7a4c5c0395275ae10866d2f16dc8a859fb3`; POSIX shell syntax issue in case alternatives, corrected in this commit.
#47735146918 AdGuardHome config security: completed/failure on `de3bd7a4c5c0395275ae10866d2f16dc8a859fb3`; same initial shell syntax gate.
#47735146830 Process inventory: completed/success on `de3bd7a4c5c0395275ae10866d2f16dc8a859fb3`.
#47735147040 AI handoff documentation: completed/success on `de3bd7a4c5c0395275ae10866d2f16dc8a859fb3`.
#47735146828 XY-C1 Firmware Validation: in_progress on `de3bd7a4c5c0395275ae10866d2f16dc8a859fb3`; build/TRX/artifact not yet confirmed.
#47734850971 Process lifecycle regression: completed/failure on `23d0e20837d5f76dc11ba98cd8648b86a0a46b05`; AP one-ps snapshot test failed because extracted helper was not invoked.
