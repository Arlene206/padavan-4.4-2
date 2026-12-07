

## 2026-12-06 GPT handoff checkpoint

- Main HEAD: `f65e79a574c3da98a0eff5c0b78d190b1a153af6`（本记录生成时的精确 SHA）；backup branch `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`，保持只读。
- Main HEAD Actions: MiniUPnP NFQUEUE SSDP packet framing regression: completed/success; MiniUPnP UDP datagram receive framing regression: completed/success; HTTPD Authentication and Security Regression: completed/success; MiniUPnP select descriptor bounds regression: completed/success; AI handoff documentation contract: completed/success; 802.1x event-loop signal and descriptor safety: completed/success; AdGuardHome config security regression: completed/failure。下个会话必须针对该 SHA 重新核对，不要把祖先 SHA 的 PASS 当作当前 HEAD 的 PASS。
- 本轮已完成的逻辑修复（按提交历史核验）：AliyunDrive WebDAV 进程身份对未链接可执行映像 fail-closed；AliDDNS keeper 身份绑定运行 UID 并复核 PID generation；SQM 状态文件安全 quoting/原子写入；CApath 校验去掉禁用的 BusyBox readlink；FRP 未链接可执行映像保持 UNKNOWN；AP 扫描锁只依据单次成功的 ps 快照回收，并保留扫描期间新建的锁；AdGuardHome 进程身份校验修正为目标 BusyBox 可用的 stat 形式。
- 本轮需要避免的误判：此前 AP 回归提取了 `ap_refresh_scan_process_counts()` 函数定义，却未调用；后续测试修正应确认 helper 被实际执行且 ps 调用计数为 1。此前 AdGuardHome 的 case 模式换行写法触发 POSIX `sh -n` 错误，已在后续修订中简化为独立期望字符串变量；必须以最新 CI 结果为准。
- 最近 main commits:
- f65e79a574c3da98a0eff5c0b78d190b1a153af6 test(adguardhome): enforce BusyBox stat identity contract
- 2f42b1dab54b57c67a17f29a69c054d1c63654a2 test(ap): invoke monitor snapshot helper in lock regression
- 11a2231eb952c9154b3672e1481614ca31f4f04a fix(adguardhome): keep stat identity patterns POSIX compliant
- de3bd7a4c5c0395275ae10866d2f16dc8a859fb3 fix(adguardhome): use BusyBox stat for executable identity
- 23d0e20837d5f76dc11ba98cd8648b86a0a46b05 test(sqm): align rollback ordering contract with start script
- 4e7b1ba00cbc4bff00361833eabab61991822c7a fix(ap): preserve scan lock on incomplete process snapshots
- e4378e8440519a4de3d24ec61c94d481f4702d86 fix(sqm): retain recovery state after failed startup rollback
- 83247cda9e3e5c32a3a9bebb4ddd5ca82d1ef362 fix(frp): keep deleted executable identity unknown
- 9b6f1d54607ae26b8b9ffcbb0924667d491254d8 test(aliddns): align CA trust contract with readlink-free validation
- fd7766e941b4995d0880ea8f198aa7854cc8fa63 fix(boot): avoid disabled readlink in CApath validation
- First next task: 检查 `f65e79a574c3da98a0eff5c0b78d190b1a153af6` 上所有失败/待处理 Actions 的具体 job 与日志；优先修复 AdGuardHome/Process lifecycle 的剩余 CI 回归，然后继续 ZeroTier 进程身份/停止路径。每个切片按源码、回归测试、完整 tree/commit、expected-SHA 非强制更新、精确 commit Actions 的顺序执行。
- 目标 BusyBox 使用 1.24.x 源码；已检查 `coreutils/mv.c`，支持 `-T`，因此 SQM 原子状态文件写入中的 `mv -fT` 与此构建版本兼容。仍需通过固件构建和实际设备验证。
# SESSION HANDOFF

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`.
- Live `main` immediately before the AdGuardHome checker repair: `2f42b1dab54b57c67a17f29a69c054d1c63654a2`.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807` (unchanged; never modify).
- Root `dev_log.md` had 96 dated records before this commit and will have 97 after it.
- No local checkout/compiler is available; local shell tests and firmware builds are NOT RUN.

## Active task

- AdGuardHome runtime process-identity regression passed on `11a2231eb952c9154b3672e1481614ca31f4f04a`; the POSIX pattern syntax correction worked, including PID reuse and execve symlink-switch cases.
- The AdGuardHome config-security suite on that same SHA passed all shell/runtime steps but its Python source checker still required the removed `readlink` call. This commit updates the checker to require exactly two BusyBox `stat -c '%N'` samples in the correct order around argv verification, validates exact procfs path/target matching including `(deleted)`, and rejects any readlink use in the identity function.
- AP test fixture now invokes its extracted process-snapshot helper after eval; Process/XY exact-head reruns for that AP correction were running at last check.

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

- AdGuardHome process identity #47735337619: **PASS** on exact SHA `11a2231eb952c9154b3672e1481614ca31f4f04a`.
- AdGuardHome config security #47735337613: shell/runtime regressions passed; the final Python checker failed only because it still expected readlink. The checker is corrected here; exact-head rerun pending.
- AP test/checker fix #2f42b1d has Process lifecycle #47735441172 and XY-C1 #47735441190 in progress; verify their final conclusions on that exact SHA.
- Process inventory #47735146830 and AI handoff #47735147040 **PASS** on `de3bd7a`; SQM dedicated workflow #47734468453 **PASS** on `e4378e8`. Earlier Process/XY failures were diagnosed as stale source/test assertions and corrected in later commits.
- No local shell execution, MIPS firmware build or physical-router validation was performed. Firmware L3 requires Build + TRX verification + non-empty artifact on one exact source SHA; L4 remains NOT VERIFIED.

## Cross-session execution mandate

Recover once, then execute. Use one atomic main commit per logical slice. For a multi-file change, create every blob, one complete Git tree and one commit, then update main with `force:false` and `expected_sha` equal to the fetched parent. Never force-push, never modify the frozen backup, and never split one logical change into partial file commits. On PASS continue; on FAIL inspect logs and repair; on PENDING continue independent work.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Before context exhaustion, inspect live main and the frozen backup, current production-source baseline, active task, exact-SHA Actions, validation boundaries and blockers. If the current facts and exact first action are already accurate, explicitly conclude the check with no file change and do not create a no-op commit.

## Exact first action for the next GPT

1. Fetch live `main` and frozen backup; verify backup remains `72f4f157a084f8184b9597ca5bf334b8080e5807`.
2. Inspect the new exact-head AdGuardHome config-security workflow; the preceding run passed all runtime steps and failed only on its obsolete readlink source matcher.
3. Poll Process #47735441172 and XY-C1 #47735441190 on `2f42b1d`; diagnose any failed step from exact job logs.
4. Continue with a separate source-backed defect. Keep each logical task atomic and check its Actions on the exact resulting SHA.
5. Do not claim local tests, L3 firmware, or L4 hardware without actual evidence.

## Recent main-branch Actions

#47735337619 AdGuardHome process identity race regression: completed/success on `11a2231eb952c9154b3672e1481614ca31f4f04a`.
#47735337613 AdGuardHome config security: completed/failure on `11a2231`; only the final Python checker still expected readlink; repaired here.
#47735441172 Process lifecycle regression: in_progress on `2f42b1dab54b57c67a17f29a69c054d1c63654a2` after AP fixture invocation fix.
#47735441190 XY-C1 Firmware Validation: in_progress on `2f42b1d`; build/TRX/artifact pending.
