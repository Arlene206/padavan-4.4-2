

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
- Live `main` immediately before the ZeroTier Moon endpoint validation fix: `f15397580cc7bb6bf808d429bf7626b3f03a930e`.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807` (unchanged; do not modify).
- Root `dev_log.md` had 99 dated records before this commit and will have 100 after it.
- No local checkout/compiler is available; local shell tests and firmware builds are NOT RUN.

## Active task

- ZeroTier Moon IPv4 validation accepted a single quoted input containing multiple newline-separated valid IPv4 records because AWK only validated each record's four octets. The validator now requires exactly one record; lifecycle regression and source checker cover the same multi-line input.
- AP monitor empty-snapshot production fix on `f15397580cc7bb6bf808d429bf7626b3f03a930e` passed the Process lifecycle regression (#47736305408); exact XY-C1 firmware build remained in progress at last inspection.
- AdGuardHome process-identity runtime passed on `11a2231`; its config-security checker fix on `c43aedd55a3018d2f6dcb3a2c18936c5888037df` passed #47736068657.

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

- Exact main SHA `f15397580cc7bb6bf808d429bf7626b3f03a930e`: Process inventory and lifecycle regression #47736305408 **PASS**; AI handoff #47736305350 **PASS**; HTTPD #47736305385, LLTD #47736305397, MiniUPnP and 802.1x regression workflows **PASS**.
- XY-C1 Firmware Validation #47736305420 remained **IN_PROGRESS** on `f15397580cc7bb6bf808d429bf7626b3f03a930e`: Build running, TRX verification and artifact upload pending at last inspection. This is not yet an L3 PASS.
- ZeroTier Moon multiline-input fix in this commit requires exact-head ZeroTier lifecycle workflow validation.
- No local shell test, MIPS build or physical-router test was performed. Firmware L3 requires successful Build + TRX + non-empty artifact upload on one exact production SHA; L4 remains NOT VERIFIED.

## Cross-session execution mandate

Recover once, then execute. Use one atomic main commit per logical slice. For a multi-file change, create every blob, one complete Git tree and one commit, then update main with `force:false` and `expected_sha` equal to the fetched parent. Never force-push, never modify the frozen backup, and never split one logical change into partial file commits. On PASS continue; on FAIL inspect logs and repair; on PENDING continue independent work.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Before context exhaustion, inspect live main and the frozen backup, current production-source baseline, active task, exact-SHA Actions, validation boundaries and blockers. If the current facts and exact first action are already accurate, explicitly conclude the check with no file change and do not create a no-op commit.

## Exact first action for the next GPT

1. Fetch live `main` and frozen backup; verify backup remains `72f4f157a084f8184b9597ca5bf334b8080e5807`.
2. Inspect exact-head ZeroTier lifecycle Actions for the single-record Moon endpoint validator and regression. Fix any deterministic mismatch from its logs.
3. Revisit XY-C1 #47736305420 for final Build, TRX and non-empty artifact status on `f15397580cc7bb6bf808d429bf7626b3f03a930e`; do not infer L3 while any gate remains pending.
4. Continue a distinct caller-backed stability issue after these checks, using complete atomic trees and non-forced expected-SHA updates.
5. No local shell, firmware L3 or router L4 claims without actual evidence.

## Recent main-branch Actions

#47736305408 Process inventory and lifecycle fail-closed regression: completed/success on `f15397580cc7bb6bf808d429bf7626b3f03a930e`.
#47736305350 AI handoff documentation contract: completed/success on `f15397580cc7bb6bf808d429bf7626b3f03a930e`.
#47736305385 HTTPD, #47736305397 LLTD, MiniUPnP UDP/NFQUEUE/select, and 802.1x workflows: completed/success on `f15397580cc7bb6bf808d429bf7626b3f03a930e`.
#47736305420 XY-C1 Firmware Validation: in_progress on `f15397580cc7bb6bf808d429bf7626b3f03a930e`; Build running, TRX and artifact upload pending.
#47736068657 AdGuardHome config security: completed/success on `c43aedd55a3018d2f6dcb3a2c18936c5888037df`.


## 2026-12-06 GPT handoff checkpoint — AP lock regression

- Current `main`: `74ba211b8511cbed766dd9cbcd87a70876182fb7` (exact SHA at this checkpoint).
- Backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; do not modify this branch.
- Actions for this exact main HEAD:
- XY-C1 Firmware Validation: **in_progress** (run 47736900153)
- MiniUPnP UDP datagram receive framing regression: **completed/success** (run 47736900147)
- AI handoff documentation contract: **completed/success** (run 47736900123)
- ZeroTier lifecycle stability regression: **completed/success** (run 47736900101)
- MiniUPnP select descriptor bounds regression: **completed/success** (run 47736900097)
- WAN route operation status regression: **completed/success** (run 47736900080)
- MiniUPnP NFQUEUE SSDP packet framing regression: **completed/success** (run 47736900074)
- HTTPD Authentication and Security Regression: **completed/success** (run 47736900067)
- Process lifecycle inventory - 74ba211b8511cbed766dd9cbcd87a70876182fb7: **completed/success** (run 47736900056)
- 802.1x event-loop signal and descriptor safety: **completed/success** (run 47736900022)
- Latest main commits:
- `74ba211b8511cbed766dd9cbcd87a70876182fb7` — fix(zerotier): reject multiline Moon IPv4 endpoints
- `f15397580cc7bb6bf808d429bf7626b3f03a930e` — fix(ap): count empty process snapshots as zero
- `cf651f4dc4404f7b5cdec568f0091aa16e853d99` — test(ap): isolate process snapshot lock path consistently
- `c43aedd55a3018d2f6dcb3a2c18936c5888037df` — test(adguardhome): match BusyBox stat target quoting
- `6ce9b7555ec9a2ca0166cf8a29092ea004eaff91` — docs: checkpoint ongoing development session
- `f65e79a574c3da98a0eff5c0b78d190b1a153af6` — test(adguardhome): enforce BusyBox stat identity contract
- `2f42b1dab54b57c67a17f29a69c054d1c63654a2` — test(ap): invoke monitor snapshot helper in lock regression
- `11a2231eb952c9154b3672e1481614ca31f4f04a` — fix(adguardhome): keep stat identity patterns POSIX compliant
- Completed slice: `cf651f4dc4404f7b5cdec568f0091aa16e853d99` corrected the AP relay monitor regression fixture. Root cause: the fixture redirected only `rm -f /tmp/apc.lock` to its temporary lock path but left the helper's `[ -e /tmp/apc.lock ] || [ -L /tmp/apc.lock ]` probe targeting the real path; the helper therefore believed the test lock did not pre-exist and correctly retained it. The fixture now rewrites every `/tmp/apc.lock` occurrence to the isolated `$APC_LOCK_FILE` path, and the Python source checker asserts the rewrite. The helper's actual one-snapshot/fail-closed behavior is unchanged by this test-only correction.
- Previously submitted independent fixes remain in main: AliyunDrive unlinked executable identity handling; AliDDNS keeper UID/generation binding; SQM state serialization/atomic persistence; BusyBox-readlink-free CApath validation; FRP unlinked executable identity; AP checked process snapshot lock cleanup; AdGuardHome POSIX stat identity patterns. Do not redo these audits without a new failing test or defect.
- First next task: inspect the exact-HEAD Actions above, particularly process-lifecycle regression and XY-C1; if AP regression fails, inspect the failing job logs on this exact SHA rather than earlier runs. Then continue ZeroTier/Adbyby lifecycle hardening, starting from their current tests and only changing behavior when there is a reproducible defect.
- Verification boundary: GitHub Actions are the available automated validation; no physical router/firmware flash test was performed in this session.
