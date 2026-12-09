# 2026-12-08 Continuation update — Transmission argv revalidation

## Branch snapshot
- `main` before this handoff update: `66dca62f1a8e54db4358028c46d4e5a40bb3c3ab`.
- Backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807` (read-only).
- Latest Transmission source commit: `303217bf1958a50164103b75f7b459836f062b89`.

## Transmission identity hardening
- The reload-status regression fixture now writes the daemon argv as NUL-delimited `/proc/PID/cmdline`, including the managed config/log/PID-file fd arguments. The related test/checker change is `12ea409201f100ce7a3a37fd594b975214a1425f`.
- The dedicated Transmission identity workflow includes `trunk/user/transmission/tests/reload_status.sh` and is configured to trigger on source, both process tests, checker, and workflow changes.
- The latest Transmission workflow result observed for the source commit:
- Run #48223952578 on `303217bf1958a50164103b75f7b459836f062b89`: failure; reload step: not-listed.
- Exact earlier Transmission identity run #48224680769 passed before the reload-status step was added, so it does not substitute for the new step.

## Current-head workflow snapshot
- No Actions runs are listed on the current head yet (PENDING).
- A green host-level workflow is not evidence of an XY-C1 TRX build. Inspect the build and artifact steps independently; no physical router/L4 result is claimed.

## Next concrete actions
1. Confirm that the new `Exercise Transmission reload status propagation` step actually ran and passed on the exact Transmission source/workflow SHA above; inspect logs and fix any FAIL.
2. Re-run or verify the Process inventory regression with the corrected reload fixture. The old failure #48224125750 is stale and must not be reported as current.
3. Confirm whether the XY-C1 firmware-build/TRX step ran (rather than skipped) for the BusyBox `--user` and pkill changes.
4. Continue to the next real PID/process-lifecycle defect after these checks; do not repeat passed UID/pgrep policy audits.

---

# 2026-12-08 Session handoff — process identity and reload regression

## Current Git state
- Current `main` at handoff preparation: `17289500e229db60ac534bd20853f8c13382a2e7`.
- Backup branch `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`; do not update it.
- This session resumed from the existing handoff; no broad re-audit was repeated.

## Work completed in this session
- BusyBox `start-stop-daemon --user`: double-read `/proc/PID` owner UID and fail closed with UNKNOWN/EAGAIN if credentials change between observations. Commit: `41dad9aa036bf280563e532a3a93fb1fdd9b919f`. The sanitizer-backed user-credential policy regression and BusyBox workflow passed on that exact SHA.
- BusyBox `pkill`: distinguish a process match from successful `kill(2)` delivery; return success only when at least one signal was delivered. Commit: `ee451473918344cb4116b3025722d13a545f2bd5`; its stale checker contract was corrected in `0d5acc2775db68215c9d489e1039c32eb04a164a`. Exact BusyBox and HTTPD security workflows passed on the corrected SHA.
- Transmission process identity: bind matching to both managed config fd 5 and the expected daemon argv tokens. Commit `303217bf1958a50164103b75f7b459836f062b89`; fixture/checker quote contract correction: `6921f310d78cdc1da097143d11f1262dfde81218`.
- Transmission reload fixture: add the NUL-delimited daemon cmdline, managed config fd 5, `-e /proc/self/fd/3`, and PID-file argv that the production identity check requires. Commit: `12ea409201f100ce7a3a37fd594b975214a1425f`. This addresses the observed process-inventory failure `#48224125750` at `Verify Transmission reload status propagation`, where the fixture had no `cmdline` and the now-stricter process identity correctly returned UNKNOWN.
- Transmission identity workflow was extended to run `trunk/user/transmission/tests/reload_status.sh` directly, so the corrected reload fixture has a dedicated exact-SHA CI path.
- Aria2 config-root/argv identity and startup fixture updates remain in the earlier handoff history; the startup fixture NUL-delimiter/continuation correction is in `abcf49d4c4c964fc7e098581cd160aedde80147e`.

## Latest exact-SHA verification
- Transmission executable-identity workflow run #48225036610 on `17289500e229db60ac534bd20853f8c13382a2e7`: success; reload-step=PASS.
- Earlier Transmission process-identity workflow on `12ea409201f100ce7a3a37fd594b975214a1425f` was recorded as PASS, but it ran before the reload test was added to that workflow; do not treat it as validation of the new reload step.
- XY-C1 firmware validation green runs observed in this work were not sufficient evidence of a real TRX build for the later BusyBox changes; inspect step conclusions (success vs skipped) before claiming firmware-build validation.
- Host-level PASS does not imply XY-C1 firmware L3 or physical-router L4 validation. No physical-router result is claimed.

## First task for the next GPT
1. Inspect the Transmission executable-identity workflow run for the exact commit that added the reload step. Confirm the `Exercise Transmission reload status propagation` step itself is PASS. If FAIL, read its job log and repair the fixture/source contract in one atomic commit.
2. Re-trigger or confirm the process-inventory regression against a commit containing the fixed Transmission reload fixture; its older failure run `#48224125750` is stale and must not be presented as current.
3. Check the XY-C1 run's actual firmware-build/TRX step outcomes for the BusyBox `--user` and `pkill` changes. Do not mark L3 unless the build and artifact are observed.
4. After these validations, continue with the next concrete PID/process-lifecycle defect; avoid repeating the already-passed start-stop-daemon user and pkill policy audits.

## Commit discipline
- Main only, fast-forward ref updates with `expected_sha`, `force=false`; never force-push.
- Multi-file source/test/checker changes must be one complete tree and one commit.
- Pending CI is not PASS; an Actions workflow PASS with a skipped firmware build is not firmware-build PASS.

---

# Current Session Handoff — 2026-12-08

## Branch state at handoff
- Main parent before this handoff-only commit: `43e5de3bc0f066e2e4fefdfe37092dc94b11bd27`.
- Backup branch `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807` (keep frozen; do not fast-forward it).
- The prior repository startup/handoff protocol was already read and restored earlier in this session. Do not repeat broad startup audits unless a concrete branch/ref discrepancy appears.

## Completed code slice
- `4df72ddee8ac17c05fc5277a6b1e2cc0ccd85efc` — `fix(xupnpd): revalidate PID generation before stale restart`.
- XUPnPD restart now centralizes stale restart decisions. The delayed helper re-reads the PID file and process generation before unlinking, confirms the PID file still names the expected PID, rechecks generation before cleanup, and verifies the PID file remains absent plus the expected generation remains gone before `system(cmd)`.
- The two paths that previously called `system(cmd)` directly after an earlier ENOENT/generation check now use the same guarded helper. The Lua restart function itself no longer directly executes the restart command.
- Added a fail-closed pure decision policy and regressions covering stale expected PID, confirmed missing PID file, live generation, reused PID generation, unknown generation, different PID, malformed/unconfirmed absence, and invalid expected PID.
- Added `.github/workflows/xupnpd-restart-pidfile-stability.yml` to compile/run the policy tests with ASan/UBSan and execute `scripts/check_xupnpd_restart_pidfile.py`.

## CI
- Dedicated XUPnPD workflow run: [`48222529538`](https://github.com/Arlene206/padavan-4.4-2/actions/runs/48222529538), head `4df72ddee8ac17c05fc5277a6b1e2cc0ccd85efc`, state: `success`.
- Do not treat older failures on earlier SHAs as current failures; always inspect runs attached to the exact commit under test.
- The process-lifecycle inventory workflow is a lexical candidate inventory, not proof that every reported occurrence is defective.

## Recent service process-identity work already on main
- Transmission and Aria2 process identity are fenced by their inherited config-directory descriptors (Transmission fd 5; Aria2 fd 7), including same-binary/different-config negative cases and unreadable-descriptor fail-closed cases.
- The storage app startup fixture models these inherited descriptor targets so delayed daemon identity checks do not reject valid test processes.
- Aggregate process-lifecycle workflow path filters include the Aria2 source/checker/regression files.

## Next task for the next developer
1. Read this handoff and inspect the live `main` ref; do not re-audit completed work.
2. Check the latest Actions for the live main SHA. Investigate only failures belonging to that SHA; keep unrelated independent work moving while jobs are pending.
3. Continue targeted review of remaining process lifecycle candidates, prioritizing production daemons that still identify targets by PID/name or numeric pidfiles without a generation fence. Add a narrow regression before changing behavior.
4. Keep commits atomic: complete Git tree + one commit, then non-force `update_ref` with `expected_sha`; never overwrite a moved main.

---

# 2026-12-08 接力更新（优先于下方旧记录）

## 当前仓库状态
- main（本次 handoff 提交的 parent）：`7374be1e4eda78ba98881637b3000a7ab3c8d3c9`；最近提交：ci(process): run aggregate lifecycle checks for Aria2 identity changes。
- 备份分支 `backup/pre-plugin-overhaul-2026-11-14`：`72f4f157a084f8184b9597ca5bf334b8080e5807`；本轮未修改备份分支。
- 本次读取到的 main HEAD 对应 Actions：
- AI handoff documentation contract: completed / success (run 48218433698)

## 已完成源码/回归推进
- FRP：补正二次 PID-generation sweep 期间的 PID 复用回归夹具。
- Storage services：同步 DMS/iTunes/Torrent/Aria/FTP stop 的 errno 与 final-presence 快照检查契约。
- Shared process inventory：空 procfs、仅 PID 1 的目录快照改为 UNKNOWN/EIO；加入 GNU89 + ASan/UBSan 回归。
- ZeroTier、SmartDNS、AdGuardHome、DNS Forwarder：区分明确的无关 executable/argv 与 generation/readability UNKNOWN；新增晚期 PID 复用用例。
- Transmission：把 definite image mismatch 和 changed PID generation 分开处理；stop/reload 对 stale generation fail closed。专用 Transmission workflow 在 `f5d8f63f7331addb52b1bd9442e7be5b21dec7f9` 曾 PASS。
- Aria2：应用相同四态身份语义和 late-scan 回归；早期测试 hook 未触发的问题随后修正，专用 Aria2 workflow 在 `6b4c46ff1171cb9041182e1c855a0309ae4151e4` 曾 PASS。
- 早期失败 run 不可替代当前 HEAD 的 Actions 状态；所有旧 PASS 均以所列 SHA 为边界。

## 下个 GPT 的第一项任务
1. 只检查上面当前 HEAD 的 Actions。对 FAIL 拉取失败 job log，修复第一个真实失败；对 PENDING 不等待，继续独立工作。
2. 继续核验 Aria2/Transmission 的身份约束是否同时绑定服务启动参数（config dir / 固定 fd 参数），避免把同一二进制启动的其他实例识别为固件托管服务。先精确核对 launch argv 和现有测试 fixture，再做最小原子修复。
3. 回归 PASS 后选取下一项独立缺陷；仍按“源码→测试→原子提交→对应 SHA Actions”循环。

## 提交与验证纪律
- 本次 handoff 只更新 main；不 force push，不修改 backup branch。
- 多文件变更先一次性建立 blobs/tree/commit，再用 expected SHA 更新 main。
- 没有在精确 SHA 上观察到 PASS，不得写 PASS；没有 job log，不得猜失败原因。

---

# 2026-12-08 接力状态（当前更新）

- 当前 main 父提交：`908dc2f4728088c8cef22a7ebdd31464cca44ad7`。FRP 两阶段进程快照的状态语义不一致：`frp_process_matches()` 返回 1 表示身份明确不匹配（包括 PID generation 已变化），返回 2 才表示身份信息未知；二次验证原先把两者一律作为 UNKNOWN，导致 PID reuse regression 失败。当前修复只跳过明确不匹配的旧 generation；仍存活但元数据不可读时返回 UNKNOWN 并且不发信号。
- `frp_stop.sh` 增加第二阶段状态缺失注入：保留 proc 目录并删除 status 文件，要求 inventory 失败且 signal log 为空；既有 identical-command PID reuse 测试要求成功跳过替换 PID。checker 锁定 1/2/其他状态分支顺序。
- FRP 历史失败证据：`4a7e7e80` exact SHA 的 FRP lifecycle #48016213763 因 “PID reuse made FRP signal inventory UNKNOWN” 失败；对应源逻辑仍存在于本次 parent。尚未对本修复 SHA 声称任何 Actions 结果。
- 最近已验证：`8d54007d` PoPToP signal setup regression #48206524125 PASS、PID file #48206524044 PASS、Process inventory #48206524091 PASS、AI handoff #48206524380 PASS；`7aa46dc7` XY-C1 #48207194557 后续 PASS。DHCPv6 IA control-socket retry 和 errno logger 顺序在 `79f4228e` exact SHA PASS；Firefly signal mask checker 修复 `e3b4e85d` exact job PASS。
- 冻结备份 `backup/pre-plugin-overhaul-2026-11-14` 保持 `72f4f157a084f8184b9597ca5bf334b8080e5807`，不得修改。新改动只在 main，以完整 tree/commit + expected-SHA 非强制更新。
- 下一项：验证本提交 FRP lifecycle、Process inventory、AI handoff 和 XY-C1 exact-SHA Actions；若失败读取 job log 并修复。PASS 后继续 roadmap P1 中未关闭的 service/network state 缺陷。固件 L3 仅根据同 SHA Build/TRX/artifact 记录；实体设备 L4 未验证。

---

# Padavan 4.4 — SESSION HANDOFF

## Current repository state

- Live main at errno-fence slice start: d71587f9d6c6a76191cde8d719086a73dc1fd9c2. Frozen backup backup/pre-plugin-overhaul-2026-11-14 remains unchanged at 72f4f157a084f8184b9597ca5bf334b8080e5807.
- BusyBox find_pid_by_name() now stages PID/start_time and revalidates each candidate after the full procps_scan. This follow-up clears errno immediately before enumeration so a stale caller errno cannot be misclassified as a scan failure at EOF.
- Shared pids.c now also delegates find_pid_by_name() to process_inventory_scan(), preserving the sentinel-terminated PID-list API.
- Exact-head tests for this errno-reset addition are pending. Firmware L3 and physical-router L4 remain NOT VERIFIED.

## Active task — Fence BusyBox PID-list enumeration against stale errno

- Parent main: d71587f9d6c6a76191cde8d719086a73dc1fd9c2. Reset errno to zero immediately before the initial procps_scan loop; the loop uses errno to distinguish normal EOF from a directory/read failure.
- The source checker now requires this reset to occur before enumeration, alongside PID/start_time staging, full-scan completion and candidate revalidation.
- Next: inspect exact-head BusyBox procps/Process inventory/XY-C1 Actions, diagnose any failure from logs, and continue independent process-lifecycle review while builds are pending.


## Active task — Validate PoPToP signal-pipe descriptor setup

- Parent main: `5063ed890ff202eabe6dc8c517df71121fa06566`. New GNU89 policy tests cover both descriptor flag preservation and every fcntl failure stage; source contract checks setup failure cleanup.
- Next: inspect exact-head PoPToP control-select run. Independently poll XY-C1 and inspect the Firefly configure/Build result.


## Active task — Validate Firefly configure and PoPToP self-pipe regressions

- Parent main: `ec4174d7f55b156f54436f230d916374fafbdead`. Confirm XY-C1 static configure guard passes, then inspect Build/TRX/artifact.
- PoPToP: the implementation and GNU89/ASan/UBSan test compilation/execution are in place; source assertion now matches the runner's quoted full source path. Verify the exact-head suite and source contract.


## Active task — Revalidate Firefly configure and XY-C1 build

- Parent main: `a28c214a50488609d97d377bffc804c1cdd812e3`. Static regression must reflect the fifth `AC_CHECK_LIB` argument for ID3's dependent zlib library.
- Next: inspect exact-head Firefly static regression; if it passes, follow Build and inspect the real ID3 link outcome. Do not disable ID3 support.


## Active task — Validate Firefly configure and XY-C1 build

- Parent main: `1ea62e3839d7c6dd0a21e351b8211d5603efd26f`. XY-C1 is in progress; keep resolving the true ID3 tag link/build staging issue if it persists.
- Independent PoPToP self-pipe async-safety fix is now committed in this slice; inspect its dedicated GNU89/ASan/UBSan workflow and exact-head XY-C1 run after commit.


## Active task — Validate Firefly configure and XY-C1 build

- Parent main: `5efd19c2152c932998163c637aca1515f2e687c2`. The new static checker must execute cleanly before the full XY-C1 build.
- Next: inspect exact-head static test and build; if the ID3 link still fails, use the resulting link diagnostics to fix the genuine staged library integration.


## Active task — Fix ID3 tag configure link ordering and validate XY-C1

- Parent main: `64140eb8fb96f2d3c26e6ffb7853e37ad92a83bc`. Keep zlib after libid3tag in Autoconf's link test; do not remove ID3 support or make the dependency optional.
- Next: validate the source/configure static contract and the exact-head XY-C1 build. If libid3tag still fails, inspect the actual link command and package stage rather than assuming the library is absent.


## Active task — Validate fail-closed Firefly Autoconf and XY-C1 build

- Parent main: `4aeb0f4d4d905a5ad9b968289fcdf2cf5f5cb2be`. All remaining generated `echo;exit` failure branches are being removed; the static test now protects active and legacy generated dependency probes.
- Next: inspect the exact-head static step and XY-C1 Build. If it now correctly fails at missing id3tag, resolve the staging/link dependency rather than bypassing the check.


## Active task — Verify Firefly configure fail-closed behavior and rebuild XY-C1

- Parent main: `40ea56e9b745ec9d01ea43199b14bb69e39e73f8`. Dependency failures must be non-zero, and a stale `config_done` must not suppress regeneration if `mt-daapd-svn/Makefile` is absent.
- Next: inspect the new exact-head static regression and XY-C1 run. If configure now fails with the genuine missing id3tag library, trace its staging/build dependency; do not weaken the required ID3 tag dependency simply to get past configuration.


## Active task — Finish Firefly PID-generation stop-path validation

- Parent main: `ce9296e02b5f86a06e88f34779933a4fc92ba850`. The production code and max-width test are passing; two source-checker expectations have been corrected in sequence (conditional whitespace, then rollback count).
- Exact-head `#48176529019`: sanitizer unit tests PASS; checker FAIL only because seven valid rollback paths were compared against the old count six.
- Next: validate this exact checker correction on Actions; inspect the remaining integration assertions only if a new failure is reported.

## Verification boundary

- `#48176529019` on `ce9296e02b5f86a06e88f34779933a4fc92ba850`: all Firefly GNU89/ASan/UBSan C regression binaries PASS; source integration checker FAIL at one stale rollback-count assertion.
- The count correction is not yet Actions-validated. No L3/L4 claim.

## Active task — Bind Firefly stop requests to the recorded process generation

- Parent main: aa0d2eec5236c24a1b5d94f0e948b6486d7860ed; changes are limited to Firefly PID policy, os-unix.c, GNU89/ASan/UBSan tests and source checker, plus handoff/dev log.
- New pidfiles use `PID STARTTIME`, with start time read/formatted by the shared process_pidfile_record helper. PID-only files remain readable for upgrade compatibility.
- The stop path keeps the executable-inode check for all records. For new records it additionally checks the recorded start time after parsing and again immediately before kill().
- Next: validate Firefly policy tests and source contract on exact SHA, and check pending XY-C1 Build/TRX/artifact results. Do not claim L3 without all three passing on the same SHA.

## Verification boundary

- Firefly process-generation hardening is not yet committed or Actions-validated.
- Legacy wrapper run #48175325831 and docs contract #48175407970 passed on prior exact SHAs. Physical-router L4 remains NOT VERIFIED.

## Active task — Validate legacy PID-file pathname revalidation

- Implementation parent: `fdc78d296574c0c2d71951ddc5a27fe5a20b4334`. The policy helper requires the path remain a regular, same-device/inode, private, single-link file; production checks it before privileged signal delivery.
- Regression covers unchanged inode success, a newly added hard link (EPERM), and pathname replacement (ESTALE), while preserving both files.
- Next: inspect the exact-head `legacy-wrapper-pidfile-safety.yml` run and fix any test/source-contract issue before starting another lifecycle slice.

## Verification boundary

- Legacy PID-file path-revalidation code/test/checker have been committed but have not yet completed exact-head Actions.
- p910nd #48174885340 PASS on cd7238a. XY-C1 on e7fc1ee was host-only, because Build/TRX/artifact steps were skipped. No L3/L4 claim.

## Active task — Finish p910nd PID-file inode cleanup validation

- Parent main: `bf9bc2e10a6e7669eb8629ee0083c188aad382a0`; this is a checker-only correction plus handoff/dev log.
- The prior exact-head workflow proved the sanitizer C suite and integration script pass. Remaining failure was six whitespace-preserving substring checks against production C, which must include the comma-space after `pidfilename`. These are now normalized to the source's actual formatting.
- Next: inspect the next exact-head p910nd workflow and XY-C1 Build/TRX/artifact state. Continue independent work while builds are pending.

## Verification boundary

- `#48173064816` on `bf9bc2e`: runtime C and inetd tests PASS; source checker failed only on a whitespace-sensitive source assertion.
- Current correction not yet Actions-validated. XY-C1 `#48173064620` was still building; no L3/L4 claim. Physical-router L4 remains NOT VERIFIED.

## Active task — Finish p910nd PID-file inode cleanup validation

- Parent main: `981180fed0a82163ab2c3add4cfe819b09d9ff30`; this follow-up changes only `scripts/check_p910nd_sigpipe.py`, handoff and dev log.
- The prior p910nd run confirms GNU89/ASan/UBSan PID-file/socket tests and real inetd status integration pass. The remaining static assertion now checks the identity-aware callback signature `(path, opened_status, context)`.
- Next: validate exact-head p910nd Actions and check XY-C1 Build/TRX/artifact result. Continue other source-backed work while builds are pending.

## Verification boundary

- `52f9145`: p910nd GNU89/ASan/UBSan C regression and inetd integration PASS; checker failed on the stale callback-parameter assertion only.
- `981180fed0a82163ab2c3add4cfe819b09d9ff30`: checker correction not yet Actions-validated. XY-C1 `#48172801865` pending at last poll; no L3/L4 claim. Physical-router L4 remains NOT VERIFIED.

## Active task — Finish p910nd PID-file inode cleanup validation

- Parent main: `52f9145ae431a5f5e05db5001bf33b8f93118847`; production behavior is in `p910nd.c` and `p910nd_pidfile_policy.h`; this follow-up corrects the regression test declaration and checker call signature.
- The lifecycle contract is: capture `st_dev/st_ino` at open; verify pathname identity before truncation; pass identity to failure cleanup; recheck after successful publication; and use `p910nd_pidfile_unlink_if_same()` for every server teardown.
- Next: rerun exact-head p910nd tests/source contract; inspect XY-C1 and process-inventory results. Do not claim PASS until compile/test/checker completes.

## Verification boundary

- Parent `52f9145ae431a5f5e05db5001bf33b8f93118847`: p910nd run `#48172458338` failed at compile due to test-source declaration errors; the static checker did not run. This correction requires a fresh exact-head run.
- XY-C1 `#48172458545` pending at last poll; no L3/L4 claim. Physical-router L4 remains NOT VERIFIED.

## Active task — Retire only the PID inode published by p910nd

- Parent main: `6afe051aef8a010a39de8c457acee90adb32c1ea`; source changes are limited to `p910nd.c`, `p910nd_pidfile_policy.h`, its existing sanitizer regression and source checker, XY-C1 workflow path coverage, and handoff/dev log.
- `p910nd_open_pidfile()` now returns the validated descriptor identity and checks the pathname still resolves to that inode immediately before truncation.
- `p910nd_finish_pidfile()` passes the identity to its cleanup callback. The production callback uses `p910nd_pidfile_unlink_if_same()`; after successful write+close, the daemon revalidates the path before starting the listener.
- All post-publication startup/listener/accept failure paths use identity-checked cleanup, including fdopen failure. Regression covers replacing the path with a different inode, preserving the replacement, and idempotent removal of an owned/missing inode.
- Next: inspect exact-head p910nd Actions and XY-C1 Build/TRX/artifact status. Continue independent source-backed work while firmware build is pending.

## Verification boundary

- Parent `6afe051aef8a010a39de8c457acee90adb32c1ea`: BusyBox PID cleanup exact-head workflow `#48170222592` PASS; process inventory, HTTPD, AI docs, MiniUPnP UDP and NVRAM checks PASS.
- p910nd inode-bound cleanup slice not yet committed or Actions-validated. XY-C1 `#48170222398` still pending at last poll; no L3/L4 claim. Physical-router L4 remains NOT VERIFIED.

## Current BusyBox pkill generation-fence checker correction

- Base main: `e021038b9b8281c49051195c0b8b4f0dbd1fb962`; resulting checkpoint: THIS COMMIT.
- Exact-head BusyBox run #48045162683 compiled and passed the stat-parser, interrupted-read, nullable PID-list and fuser policy C regressions. It failed only in step 11, `scripts/check_busybox_pidlist_scan.py`: line 151 searched for the obsolete literal `if (errno != 0`, while generation-aware pkill now uses `if (identity_error || (errno != 0 ...)`. This is a stale checker, not a C regression.
- The checker now locates and asserts the full current guard and preserved errno fallback. Parent exact-head Process inventory #48045162712 and HTTPD security #48045162705 passed; USB storage #48045162732 and NVRAM #48045162806 were in progress at the last poll.
- No local checkout/compiler is available. Exact-head Actions for this correction are pending; no L3/L4 validation is claimed.
- Next: verify exact-head BusyBox and umbrella runs, then implement fail-closed per-PID I/O handling in BusyBox `procps_scan()` (only ENOENT/ESRCH are skippable disappearance races; zero-length cmdline remains valid).

## Current BusyBox pkill -n checker follow-up

- Base main: `6060ec1e8f808ac27b3ed920bc657cf18d393b80`; resulting checkpoint: THIS COMMIT.
- Exact-head BusyBox run #48045629882 passed all four standalone GNU89/ASan/UBSan C regressions and then failed the source checker: an older assertion still expected `if (!pkill || last_generation_valid)`. A later production commit had strengthened `pkill -n` by re-reading the selected PID generation immediately before signal, so the old checker assertion was stale.
- Updated the contract to require the `-n` candidate to store its start_time, then verify the immediate pre-signal generation re-read, positive-status signal gate, and fail-closed identity error return. The previously fixed stale pgrep error-guard assertion remains.
- On `6060ec1e8f808ac27b3ed920bc657cf18d393b80`: AI docs #48045629596, 802.1x #48045629406, MiniUPnP UDP #48045629584, NFQUEUE #48045629694 and select bounds #48045629575 passed; HTTPD #48045629355 remained in progress. BusyBox #48045629882 failed only in the source-checker step after four host tests passed.
- No local checkout/compiler; exact-head Actions for this correction pending. No L3/L4 validation.
- Next: verify exact-head checker, then repair BusyBox `procps_scan()` per-PID error propagation.

## Current BusyBox procps per-PID inventory error slice

- Base main: `5f8596ebf26540dd7b6108ce24a64d2c889c82ba`; resulting main checkpoint: THIS COMMIT.
- Exact-source review found BusyBox `libbb/procps.c:procps_scan()` silently skipped every UID/GID `stat()` failure, failed/empty/malformed `/proc/PID/stat` records, FAST_TOP tail failures and slow-parser failures. Its cmdline branch conflated negative read errors with a valid empty file. The shared scanner in `trunk/user/shared/src/pids.c` already fails closed for all but ENOENT/ESRCH disappearance races.
- Updated BusyBox to skip only ENOENT/ESRCH, abort and free both procfs iterators on other errors, return EPROTO for empty or malformed stat data, and distinguish negative cmdline errors from zero-length kernel-thread cmdlines. Reset `argv_len` before every cmdline read to prevent stale length after an empty or vanished process. `read_to_buf()` preserves the primary read errno across `close()` and propagates close failures.
- Added host unit coverage for the disappearance classifier (ENOENT/ESRCH versus EACCES/EPERM/EIO/EINTR/ENOMEM/zero), and strengthened the stat source contract to verify UID/GID, stat, FAST_TOP, slow parser, cmdline, teardown and errno preservation. Dedicated BusyBox workflow already watches each modified source/test/checker path on push and pull_request; process-lifecycle workflow watches these BusyBox files too.
- No local checkout/compiler is available. Exact-head Actions for this source commit are pending at commit creation. No MIPS firmware build (L3) or physical-router validation (L4) is claimed.
- Next: inspect exact-head BusyBox and process-lifecycle runs. Then review the remaining optional per-PID `status`, `exe` and `smaps` reads for the same error-classification gap, and handle them in a separate bounded slice.

## Current BusyBox procps checker integration correction

- Base main: `ca2eb8273ce0a0a82991e5d0ea3be0b41bffcb66`; resulting checkpoint: THIS COMMIT.
- Exact-head BusyBox run #48046344221 passed all four GNU89/ASan/UBSan host C regressions and the PID-list source checker, then failed `check_busybox_procps_stat.py` with ValueError on line 74. The newly added Python checker used `"\\\\nvoid FAST_FUNC read_cmdline"` and `"\\\\n#if ENABLE_FEATURE_TOPMEM"`, which search for literal backslash-n rather than line breaks. Replaced these boundaries with `chr(10)`; production C and policy tests were not implicated.
- Exact-head process-lifecycle inventory #48046343983 passed. MiniUPnP select/NFQUEUE/UDP, AI handoff docs and 802.1x runs #48046343788/#48046343816/#48046343859/#48046343892/#48046344060 passed. BusyBox #48046344221 is failed only at source-contract integration; process-lifecycle umbrella #48046343769, HTTPD #48046343855, USB #48046343684, NVRAM #48046343838 and XY-C1 firmware #48046343790 were in progress at last poll.
- No local checkout/compiler or firmware artifact validation is claimed. Exact-head Actions for this checker correction pending. No L3/L4 validation.
- Next: verify the newline-corrected scanner checker, then audit optional `PSSCAN_RUIDGID` status, exe and smaps reads.

## Current BusyBox optional procps metadata failure slice

- Base main: `48a04472c666028c1226a020b00462bdbb605ff2`; resulting checkpoint: THIS COMMIT.
- Follow-up source audit found three optional fields that could still look complete after per-PID failures: `PSSCAN_RUIDGID` silently returned zero IDs on status open/read/parse failures; `PSSCAN_EXE` ignored failed `readlink` results; and `PSSCAN_SMAPS` ignored its reader return code, while `procps_read_smaps()` ignored stream read and close errors.
- Added explicit UID/GID field-presence and numeric-parse checks, ferror/fclose propagation for status and smaps, and fail-closed handling for unexpected executable readlink errors. For smaps or exe ENOENT, the scanner verifies the proc task directory still exists: an existing task may legitimately have no address space or executable image; a vanished task is skipped; other errors abort the snapshot. ESRCH remains a disappearance race.
- Static source-contract coverage now checks those paths alongside the UIDGID/stat/cmdline scanner fixes. Existing BusyBox and process-lifecycle workflow path filters cover the changed production source and checker; BusyBox host C policy tests remain the regression suite for the error classifier.
- No local checkout/compiler is available. Exact-head Actions for this source commit are pending at commit creation. No L3 MIPS build or L4 router validation is claimed.
- Next: inspect exact-head BusyBox/umbrella checks and repair any regression. If clean, continue auditing SELinux context lookup, task-directory open failures and other direct consumers of `procps_scan()`.

## Current BusyBox optional metadata and thread-directory follow-up

- Base main: `8708ac7e4860cbb00b8a5487af1246ba3bc00fdd`; resulting checkpoint: THIS COMMIT.
- The immediately preceding optional-reader slice passed dedicated BusyBox host-regression #48047479965, process-lifecycle inventory #48047479971, AI handoff docs #48047480135, HTTPD #48047480383, USB #48047480025, NVRAM #48047479950, MiniUPnP select/NFQUEUE/UDP #48047480072/#48047479952/#48047480009, and 802.1x #48047480012. Process lifecycle umbrella #48047480040 and XY-C1 firmware cross-build #48047479984 were still running at the last poll; do not infer their result from the inventory PASS.
- The new source follow-up addresses an additional incomplete-snapshot path: `PSSCAN_TASKS` previously ignored all `opendir("/proc/PID/task")` failures. It now skips only ENOENT/ESRCH disappearance and aborts on permission/I/O errors. Also free and reset the previous PID's SELinux context before each new lookup to prevent per-process context allocations leaking as the iterator is reused; retain the existing NULL-on-unavailable-label behavior for compatibility.
- Static source checker now covers task-directory failure gating and SELinux context pointer reuse. No local checkout/compiler, MIPS firmware build or target-router verification is claimed. Exact-head Actions for this checkpoint are pending.
- Next: inspect exact-head Actions; then audit all direct `procps_scan()` callers for NULL/error/EOF semantics and confirm the SELinux behavior against the target libselinux version before changing its error policy.

## Current BusyBox process iterator and thread-directory checkpoint

- Base main: `8d9eb358213feda7731c87107f2fd30fbef064ae`; resulting checkpoint: THIS COMMIT.
- On parent `8708ac7e4860cbb00b8a5487af1246ba3bc00fdd`, dedicated BusyBox host regression #48047479965 PASS and process-lifecycle inventory #48047479971 PASS; umbrella process lifecycle #48047480040 later PASS. HTTPD #48047480383, USB #48047480025, NVRAM #48047479950, MiniUPnP select/NFQUEUE/UDP #48047480072/#48047479952/#48047480009, AI handoff docs #48047480135 and 802.1x #48047480012 PASS. XY-C1 firmware run #48047479984 was still in progress at the last direct poll; no final MIPS build/firmware conclusion was available then.
- The task-directory fix now skips only ENOENT/ESRCH and aborts on EACCES/EIO/etc.; the SELinux context pointer is freed/reset before each per-PID getpidcon call while retaining the old NULL-on-unavailable-label behavior. This avoids both silent partial thread inventories and context leaks.
- A caller audit found most procps_scan consumers already distinguish NULL+errno from successful EOF (ps, top, pgrep/pkill, pstree, find_pid_by_name/pidof, mdev, sestatus). BusyBox `lsof` was the exception: it silently ignored `/proc/PID/fd` open/read failures and readlink errors, potentially returning partial listings with success.
- This slice makes lsof report fd-directory, readdir, readlink and closedir failures; only ENOENT/ESRCH process or descriptor disappearance is treated as a normal race. Added static contract coverage to the BusyBox checker.
- No local checkout/compiler; exact-head Actions pending. No physical-router verification claimed.
- Next: verify exact-head BusyBox/workflow results, inspect any caller issue revealed by Actions, and continue auditing other procfs consumers outside direct `procps_scan()` callers.

## Current lsof source-checker follow-up

- Base main: `bbdbf3b4103b93b837149e60113251df223471b0`; resulting checkpoint: THIS COMMIT.
- The lsof production change correctly distinguishes ENOENT/ESRCH process/fd races from permission/I/O failures. Review of the new Python source contract caught an incorrect newline escape: the checker searched for a backslash-n sequence rather than asserting the order of `errno = 0` and `readdir(d_fd)`. No workflow result is needed to identify this deterministic checker bug; the checker now uses positional ordering checks.
- Exact-head BusyBox workflow #48048325835 was still in progress at last poll, after its four host C tests and source contracts had started. Other workflow runs for `bbdbf3b` were also in progress; inspect them by exact head SHA after this correction.
- No local checkout/compiler or target firmware/router validation claimed.
- Next: verify exact-head BusyBox run and process inventory checks, then review additional procfs readers outside lsof.

## Current lsof checker helper-scope correction

- Base main: `4f51a2346999ab186f16d70c8f3cf1719a41bb47`; resulting checkpoint: THIS COMMIT.
- Exact-head BusyBox run #48048325835 for parent `bbdbf3b4103b93b837149e60113251df223471b0` passed all four GNU89/ASan/UBSan C tests and `check_busybox_pidlist_scan.py`. It then failed only the new lsof checker assertion because `lsof_body` begins at the `lsof_main` prototype, while `lsof_proc_error_is_gone()` is intentionally defined immediately before that prototype. The checker searched the helper's errno body in the wrong substring.
- Adjusted the contract to verify the helper's ENOENT/ESRCH return in the whole `lsof_source`, while retaining checks within the lsof_main body for open/readdir/readlink/closedir and cleanup ordering. No production source change.
- Parent process-lifecycle inventory #48048326090 PASS; HTTPD #48048325728 and AI docs #48048325993 PASS; MiniUPnP and 802.1x runs #48048325986/#48048325897/#48048325836/#48048325752 PASS. USB #48048325675 and NVRAM #48048325743 were in progress at last poll.
- Exact-head Actions for this checker-only correction pending. No local compiler, MIPS firmware or router validation claimed.
- Next: verify corrected exact-head BusyBox and umbrella runs; fix any remaining checker/production issue.

## Current lsof kernel-thread display correction

- Base main: `bba774131ef7657f67873359a652a59f37f718ba`; resulting checkpoint: THIS COMMIT.
- The parent BusyBox run #48048325835 failed only because the lsof source checker looked for the ENOENT/ESRCH helper definition within the body substring after the prototype. That scope assertion has been corrected in this commit.
- A separate review of the lsof output call found that `PSSCAN_EXE` legitimately yields `proc->exe == NULL` for kernel threads. Passing that NULL through `printf("%s")` is undefined and may crash on the target libc. lsof now also requests `PSSCAN_COMM` and prints `proc->comm` as the safe command-name fallback when no executable image exists.
- Extended the checker to require both the stat-derived comm field and the non-NULL display fallback. Exact-head actions for the preceding checker correction were not yet visible at this update; latest source commit actions must verify both assertions.
- No local compile, MIPS image or router validation claimed.
- Next: confirm BusyBox source/host checks and audit further procfs consumers for nullable executable/context values.

## Current pmap smaps error-path cleanup

- Base main: `f1122f97833885d71294a1c31bb7dec61ea637f7`; resulting checkpoint: THIS COMMIT.
- Source review found `procps_read_smaps()` is consumed by both the procps scanner and the standalone `pmap` applet. Its callback path allocates `currec.smap_name`; the newly added ferror/fclose error returns bypassed the normal cleanup at function end, leaking the current mapping name whenever a mid-stream read or close failed.
- Error branches now free the current callback-owned name before closing/returning, preserving the first read/close errno. The source checker verifies cleanup occurs before each error return.
- Exact-head runs for parent `f1122f97833885d71294a1c31bb7dec61ea637f7` were in progress at last poll, including BusyBox #48048788532 and process inventory #48048788525. Check those results and this follow-up's Actions.
- No local compile, MIPS image or physical-router validation claimed.
- Next: verify exact-head source/host checks and continue audit of smaps consumers and procfs read helpers.

## Current procfs iterator close-error handling

- Base main: `46940e34803be4dc3c7a0a4e36d1bcd8fb8442ae`; resulting checkpoint: THIS COMMIT.
- The scanner already preserved readdir errors, but ignored `closedir()` results at normal EOF on both `/proc/PID/task` and the root `/proc` directory. A close failure could therefore be reported as a successful complete enumeration.
- Both EOF paths now check close return codes. Task-directory ENOENT/ESRCH at teardown remains a vanished-process race; other failures abort. Root procfs close errors become the primary error only when readdir itself reached clean EOF; if readdir already failed, its earlier error is retained. Directory pointers are nulled before common cleanup to avoid double-close.
- Exact-head BusyBox and process-lifecycle Actions for prior lsof/smaps cleanup slices were in progress at last poll; inspect their final outcomes as well as this commit.
- No local compile, MIPS firmware build or physical-router validation claimed.
- Next: verify exact-head checks, then audit the remaining procps iterator cleanup and error precedence.

## Current procfs iterator teardown guard

- Base main: `091f08f2477d5aa061da57b450da0b0b8084955d`; resulting checkpoint: THIS COMMIT.
- Reviewing the just-added EOF close checks exposed an interaction with common cleanup: `free_procps_scan()` unconditionally called `closedir(sp->dir)`. The root-EOF path correctly nulls the already-closed pointer before calling common cleanup to prevent double-close, but required the common helper to tolerate NULL.
- Added a guarded root-directory close in `free_procps_scan()`. This allows the EOF path to free the remaining iterator allocations without calling `closedir(NULL)`; task_dir was already guarded.
- Parent Actions: process-lifecycle inventory #48049270528 and XY-C1 cross-build #48049270444 were queued; BusyBox dedicated workflow did not appear in the initial list and needs verification. Parent exact Actions also showed the earlier lsof/smaps work passing their dedicated BusyBox checks on SHA `f1122f9`/#48048788532 and `bba7741`/#48048590548.
- No local compile, target MIPS build or router verification claimed.
- Next: inspect exact-head workflows and ensure close-error paths compile under all thread/feature configurations.

## Current BusyBox mdev notification generation-fence slice

- Base main: `62c5812a06de2d8bb0f69b615f86f6ee995719da`; resulting main checkpoint: THIS COMMIT.
- Exact-head SHA `62c5812a...`: BusyBox host regression #48049411810 PASS; process-lifecycle inventory #48049411920 PASS; full process inventory/lifecycle umbrella #48049411703 PASS; USB #48049411764 PASS; NVRAM #48049411892 PASS; AI docs #48049411832 PASS; HTTPD #48049411967 PASS; MiniUPnP UDP/NFQUEUE/select #48049411874/#48049411895/#48049411831 PASS; 802.1x #48049411761 PASS. XY-C1 firmware validation #48049411840 remained IN_PROGRESS at the last poll; no final firmware/build result is claimed.
- Direct consumer audit found `mdev::signal_mdevs()` sent SIGCHLD while still enumerating `/proc`. A later scanner error caused failure to be returned after earlier peer processes had already been signalled. The code also ignored kill errors and did not fence PID reuse.
- This slice moves bounded, PID-bound `/proc/PID/stat` start_time reads into shared libbb procps code so pgrep/pkill and mdev use one implementation. mdev stages (PID,start_time) candidates, refuses to signal on an incomplete procfs snapshot, revalidates each captured generation immediately before SIGCHLD, skips only vanished/replaced tasks (ENOENT/ESRCH/EAGAIN), and reports unexpected identity/kill failures.
- Updated the PID-list source contract. Existing BusyBox workflow path filters cover `procps.c`, `libbb.h`, `pgrep.c`, `mdev.c` and the checker on push and pull_request.
- No local checkout/compiler. No L3 MIPS build or L4 router validation claimed. Exact-head Actions for this mdev slice pending.
- Next: inspect exact-head BusyBox and process-lifecycle Actions; if green, audit other applet process-side effects performed before a process scan is known to be complete.

## Current shared PID-generation symbol correction

- Base main: `676fd17986fff357a7e90314a678fe15903ecf7d`; resulting checkpoint: THIS COMMIT.
- Source review of the shared-helper extraction caught one stale internal symbol: the moved `procps_pid_generation_is_current()` body still called `pgrep_read_pid_start_time()`, even though the reader definition had been renamed to `procps_read_pid_start_time()`. This would fail to link. Corrected the call and strengthened `check_busybox_pidlist_scan.py` to assert it explicitly.
- The candidate main SHA `676fd179...` had process lifecycle inventory #48050788301, umbrella #48050788248, NVRAM #48050788358, XY-C1 #48050788398 and MiniUPnP UDP #48050788374 queued at the first poll. No test/build result is claimed for that SHA; the corrected symbol is committed before relying on Actions.
- No local checkout/compiler; exact-head Actions for this correction pending. No L3/L4 validation.
- Next: inspect exact-head process lifecycle/BusyBox Actions for the symbol correction and complete mdev generation fence.

## Current mdev expected-race errno cleanup

- Base main: `2eaec538ac213e511f28704e400766a52465966c`; resulting checkpoint: THIS COMMIT.
- The previous mdev snapshot change correctly skipped stale PID generations (EAGAIN) and vanished fd/process races (ESRCH), but could leave one of those expected-race values in `errno` while returning success. Clear errno after each ignored EAGAIN/ESRCH race and explicitly restore errno=0 before a successful function return. Unexpected identity/kill errors retain the first error.
- Exact-head Actions on `2eaec538...` were polled after the shared-helper symbol correction; keep the full result as pending until the run snapshots are directly confirmed. No local C compilation or target firmware/router validation.
- Next: inspect exact-head mdev run and continue process-control audit.

## Completed Redsocks slice

- `trunk/user/redsocks/redsocks.sh` previously published each validated PID/start_time immediately, so later pidof/procfs candidate inspection could recycle an earlier PID after its first check. Both pidof-success and procfs-fallback paths now stage candidate pairs and share a complete second identity pass before publishing.
- Any extant changed/unreadable generation returns UNKNOWN with empty public PID arrays; only vanished/zombie candidates can be dropped. The regression deliberately changes PID 12345 while PID 23456's executable is inspected in both inventory paths and requires UNKNOWN with no partial arrays.
- Existing `.github/workflows/redsocks-lifecycle.yml` includes the source, lifecycle test and checker for push/pull_request.
- Exact Redsocks lifecycle #48018944016, Process lifecycle inventory #48018943898 (artifact #16149260801, revision `ebdb160c4b677f655eb9025264d8cc3d06657356`) and AI handoff #48018943890 passed on that exact SHA. HTTPD Authentication/Security #48018943916 also passed; XY-C1 #48018943906 remained in progress at last poll.

## Completed Adbyby slice

- Inventory artifact #16149260801 records source SHA `ebdb160c4b677f655eb9025264d8cc3d06657356`. The scanner now stages `PID:start_time` records and publishes only after complete second-pass identity validation; extant changed/unreadable candidates remain UNKNOWN with empty public arrays.
- Stop regression on source SHA `091fe1584cc32d663a3c1a32326df1a45a809614` proved PID 123 reuse while PID 456 was inspected blocks TERM/killall and DNS/firewall/cron cleanup. Checker and roadmap follow-up corrected the static contract and size cap.
- Exact follow-up SHA `533787c5f1521266f22206b22ceac041cb53c8a6`: Adbyby config #48020500720 and AI handoff #48020500801 PASS; 802.1x #48020500836, HTTPD security #48020500757 and MiniUPnP #48020500742/#48020500735/#48020500663 also PASS.
- Process lifecycle umbrella #48019893732 and inventory #48019893784 passed on Adbyby source SHA `091fe1584cc32d663a3c1a32326df1a45a809614`. XY-C1 #48019893845 remained in progress at the last poll; check separately and do not infer L3.

## Completed ZeroTier slice

- Inventory artifact #16147989998 is tied to source revision `091fe1584cc32d663a3c1a32326df1a45a809614`. It identifies `trunk/user/zerotier/zerotier.sh:zerotier_process_pids()` as still emitting each PID immediately after its individual identity check.
- This slice buffers each matched PID and `zt_match_start_final`, then performs a second complete identity pass before emitting any PID. Only a vanished original candidate can be dropped; a still-present changed/unreadable generation returns UNKNOWN without a partial PID list.
- A deterministic test mutates earlier PID 4321's `stat` generation and executable while later PID 4322 is inspected; `kill_z` refuses to signal either PID or wait/escalate from a mixed snapshot. Exact ZeroTier lifecycle #48021706308, Process inventory #48021711767 (artifact #16149948900) and AI docs #48021706294 passed on SHA `21916f5466a52762face4f694aa4d7c133fb5c84`. XY-C1 #48021706306 remains in progress; other concurrent current-head regressions #48021712014/#48021711544/#48021706304/#48021706446/#48021706262/#48021706282 passed.




## Completed SmartDNS slice

- Exact-source inventory artifact #16149948900 was generated by Process lifecycle inventory run #48021711767 for SHA `21916f5466a52762face4f694aa4d7c133fb5c84`.
- It identifies `trunk/user/smartdns/smartdns_process_lifecycle.sh:smartdns_process_scan_procfs()` as publishing each validated PID/start_time during the first procfs walk, without revisiting earlier generations after later executable/argv inspection.
- The fix stages private `PID:start_time` candidates and performs a full second identity pass before publishing `smartdns_process_ids` / `smartdns_process_pids`. An extant changed/unreadable candidate returns UNKNOWN with both public arrays empty; only vanished candidates can be dropped, and a scan whose entire original candidate set vanished remains UNKNOWN.
- The first SmartDNS commit `251ccec2827d091544cf41503ab790070826673a` contained an over-escaped Python checker delimiter; a follow-up corrects the checker to use actual newline escapes. Product source/test content is unchanged by that checker-only correction.
- A deterministic regression injects replacement of earlier PID 2355's start_time and executable while later PID 2356 is inspected. The required outcome is UNKNOWN with no partial public snapshot. The existing process lifecycle workflow includes SmartDNS source/test/checker paths for push and pull_request.
- Source/test commit `251ccec2827d091544cf41503ab790070826673a`; checker newline-escape correction `ea177d36ecf880a4540207f1f9df3f7dc6c7a21b`. On the latter SHA, AI handoff docs #48022869394 passed; SmartDNS lifecycle regression completed successfully within process-lifecycle job #48022869398, which remained in progress on its unrelated later checks.



## Completed Shadowsocks slice

- `trunk/user/shadowsocks/scripts/shadowsocks_process_lifecycle.sh:ss_process_identity_snapshot()` already bracketed each candidate's executable/argv reads with a stable start_time, but it did not revalidate earlier accepted PIDs after later candidates were inspected.
- The current slice keeps the original `PID START_TIME` candidates private and performs a second full identity pass before publishing the snapshot. An extant changed/unreadable candidate produces UNKNOWN; only vanished candidate directories can be dropped, and all-candidate disappearance remains UNKNOWN.
- The deterministic regression changes earlier PID 5208's start_time while the later PID 5209 executable is inspected. It requires status UNKNOWN and verifies that the process snapshot did not publish the stale generation. The existing `.github/workflows/shadowsocks-lifecycle.yml` covers source/test/checker on push and pull_request.

- Exact Shadowsocks lifecycle workflow #48023476713 passed on source SHA `fbadae640409371c7426858f7f7c27341f87ccc9`. The exact-source process inventory #48023476545 also passed for this SHA and produced artifact #16151352044.

## Completed shared package-client pattern slice

- `trunk/user/shared/scripts/process_lifecycle.sh:pl_process_pattern_procfs_state()` is the procfs fallback used when `pgrep -f` returns status 1. It inspected one stat record and one cmdline record per PID, without proving that the PID generation or argv stayed stable during the read.
- The new slice stages task state/start_time, reads cmdline twice, then revalidates the same stat generation before allowing a RUNNING/ABSENT decision. PID reuse or same-PID exec changes return UNKNOWN rather than a false ABSENT.
- The first implementation commit `a4125786275f991c4cc4671e5a3089e5b1552fce` over-escaped the AWK/tr/printf backslashes; this follow-up corrects those literal escapes without changing the scan design. Treat the first commit as superseded and inspect the corrected-head CI.
- Regression fixtures 460/461 inject PID reuse with identical argv and a same-generation execve argv change. On corrected SHA `0ce32c3e7cca692470a3085b5b8244d2ef1355ee`, Process lifecycle umbrella #48025053153, inventory #48025052760 (artifact #16151432423) and AI docs #48025052792 passed. The inventory confirms exact source SHA `0ce32c3e7cca692470a3085b5b8244d2ef1355ee`.

## Completed MiniUPnP PID-file slice

- `trunk/user/miniupnpd/miniupnpd-2.x/daemonize.c:checkforrunning()` used `kill(pid, 0)` as sufficient proof that a PID-file owner was another MiniUPnP instance. A stale PID file whose numeric PID has been reused by an unrelated live process could block startup.
- The current slice verifies the live `/proc/<pid>/exe` device/inode against `/proc/self/exe`. A different or vanished executable makes the PID file stale; unreadable identity remains UNKNOWN/fail-closed; only the same executable is considered already running.
- Regression tests cover same/different executable, vanished PID, actual procfs self identity and unreadable self path. The existing `.github/workflows/miniupnpd-config-stability.yml` compiles/runs the pidfile policy test and now also runs a static integration checker on push and pull_request. The NFT Makefile dependency is updated too.

- MiniUPnP follow-up SHA `24ae4dcc0d96167dfdfefd34eb249b4e36c99923` passed exact-head PID policy test/integration run #48027740961, 802.1x #48027741059, MiniUPnP UDP #48027740970, select bounds #48027741108, NFQUEUE #48027740960, inventory #48027741066, AI docs #48027740997, XY-C1 #48027740953 and NVRAM audit #48027741073. The original #48027386884 failure was only the renamed test-output marker; it was restored in the follow-up.
## Completed XL2TPD PID-file slice

- Exact-source inventory artifact #16151993650 for SHA `74a0bf0033d39b0679681ac866d11d75d2c3b01d` identified `trunk/user/xl2tpd/src/xl2tpd.c:consider_pidfile()` as trusting `kill(pid, 0)` alone.
- Production changes through `2f6e28d8aed5f8d846be3b436d2ae532858fcc60` strictly parse PID values, compare `/proc/<pid>/exe` device/inode, use `O_NOFOLLOW|O_NONBLOCK|O_CLOEXEC`, require a regular file, retry bounded reads on EINTR, and fail closed for non-ENOENT open errors, malformed and oversized files.
- `330a272a14672f24fd94edc3f05a9e11568a153b` removed `-D_GNU_SOURCE` from the wrong compile step; exact run #48030869112 still failed at the XL2TPD test. Commit `cda9a3b805aeb904e67e79dbd5af44bcf82081c0` removed the duplicate definition from the actual XL2TPD compile invocation. On exact SHA `cda9a3b805aeb904e67e79dbd5af44bcf82081c0`, Process lifecycle #48031709923 passed all 143 steps, including XL2TPD ASan/UBSan compile/run (step 140) and static integration checker (step 141).

## Completed Firefly PID-file identity/read/startup slice

- `a400de52457e2fb4a536195f9433def6518e071a` replaced the unchecked `fopen`/`fscanf`/unconditional SIGTERM path with descriptor validation, strict PID parsing and `/proc/self/exe` device/inode matching before the requested signal.
- `34b7f530e8554ec6735bbc4f067ec53b6180d48f` added an eight-consecutive-EINTR bounded PID-file reader and aligned the new source/test/checker paths in both push and PR path filters; `d29ad562e6689ddb8083f9da17812e09bfcb5124` removed an obsolete local read variable.
- `8eaf348849940a146ff2076ca0e95fe96d1b263e` made startup PID-file setup fail closed: open without `O_TRUNC`, validate the descriptor before truncation, and check setup/fork/write/close errors. Dedicated Firefly run #48033617983 and Process inventory #48033617935 passed. `fc27ca6167fc618919c7c157fc77637498b6e0d8` added static contracts for descriptor/truncation/fork order; Firefly workflow #48033809439 passed.
- Review found the startup `write()` loop retries EINTR forever, and the CLI `kill_server` branch still exits 0 even when `os_signal_server(S_STOP)` fails. This follow-up bounds the writer, adds deterministic injected-write tests, propagates stop status, and adds `main.c` to both Firefly path filters.

## Firefly bounded-write/CLI slice (superseded by later main commits)

- `os_init()` validates its pidfile descriptor before truncating and checks setup, fork, write and close paths, but the current `write()` loop retries EINTR without a bound. A prolonged stream of caught signals can keep daemon startup stuck.
- `main.c` ignores the Boolean result of `os_signal_server(S_STOP)` and unconditionally exits 0, masking stale/malformed pidfiles and signal failures from service-control callers.
- This follow-up extracts an eight-consecutive-EINTR bounded writer with progress-reset semantics, tests both successful partial progress and interruption exhaustion, and maps the stop CLI result to `EXIT_SUCCESS`/`EXIT_FAILURE`. `main.c` is added to both push and pull-request filters; exact-head Actions are pending.

## Verification boundary

- xl2tpd code SHA `45df173778d94c33edefb73192806efddc5c215f`: dedicated PID-file lifecycle workflow #48138157499 PASS; no XY-C1 build was triggered because `trunk/user/xl2tpd/**` was absent from the XY-C1 push path filter. Current slice adds that path plus a regression test; exact-head Actions are pending at commit creation.
- LPRng: dedicated exact-head workflow #48130511800 PASS on `95caffccbc16ba74f094e5449a6f9bce2b9665f2`. XY-C1 full Build, TRX and artifact PASS on `f0061c566873a0150fef52dca65ff233ae2568ba` (#48128647601); its later test-only changes did not require a new firmware build.
- Live main before current slice: `e3157746211ebaaf87375a1e926f0cded47a6126`; AI docs #48138805106 PASS. 45df process inventory/umbrella, process regression, NVRAM and HTTPD PASS. MiniUPnP UDP/NFQUEUE/select and 802.1x on e315 PASS.
- XY-C1 #48135489042 PASS on `04c3709f233fed3dddc7b61c57072b45556949d5` only, not on xl2tpd SHA 45df. Physical router L4 NOT VERIFIED.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect live repository state and compare it with this handoff. Verify source baseline, active task, relevant exact-head Actions, validation boundary, blockers and exact first action. If all facts remain accurate, leave this file untouched and make no no-op commit.

# Cross-session execution mandate

Recover once, then continue the same authorized engineering task across conversations. Use one atomic main commit per logical slice: create all blobs, one complete tree and one commit, then update main with a non-forced expected-SHA compare-and-swap. Inspect exact-head Actions, continue independent tasks while checks are pending, and finish a safe slice before context exhaustion. Before context exhaustion, leave an accurate first action and verification record. Do not ask the user what to do next.
## Session checkpoint — 2026-12-08 (America/New_York)

### Live repository state
- Main at checkpoint: `2c5c2289f2962e81c5df99f961baeb54907ddd32` (`ci(xy-c1): validate BusyBox pidof production changes`).
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; unchanged.
- The XY-C1 workflow previously omitted the new production BusyBox pidof source and policy header from its push path filter. Commit `2c5c2289f2962e81c5df99f961baeb54907ddd32` adds both paths, so the current main head now schedules a firmware cross-build for this pidof change.

### Completed source slices in this session
- Aria2 and Transmission service process identity now checks their managed daemon argv contracts through NUL-delimited procfs cmdline snapshots, checks stability across two reads, and fails closed on unreadable/changed cmdline. Regression fixtures/checkers cover mismatched and unreadable cmdline; Transmission reload revalidation is tested separately.
- Watchdog executable identity is sampled around PID/argv checks; the signal loop no longer adds a weaker stat/argv-only revalidation between the executable-aware check and `kill(2)`. Unit/source contracts were aligned.
- BusyBox `pgrep -o/-n` and `pkill -o/-n` now select by kernel process start_time rather than procfs enumeration/PID order, require a complete inventory, and revalidate the selected PID generation/current command before signal.
- BusyBox `pidof -s` now stops the outer NAME loop only after the first non-omitted PID was emitted. New policy helper, sanitizer test, testsuite regression using repeated NAME arguments, and source contracts were added.
- A checker guards `find_pid_by_name()` clearing stale `errno` before scanning and checking scan errors.
- Main commits for the most recent slices: `66dca62f1a8e54db4358028c46d4e5a40bb3c3ab` (watchdog final-check/signal adjacency), `87df3de47cd9f437fe6c690d5ac52fafce77ad92` (pgrep source checker), `5fa66f6c2aa9f06f2f7508616382bd3244f71ec1` (pidof source/policy), `de079d140521ea321c02bcd5cf443e781517601c` (pidof BusyBox testsuite regression), and current `2c5c2289f2962e81c5df99f961baeb54907ddd32` (XY-C1 trigger coverage).

### Verified CI (exact SHA boundaries)
- On `de079d140521ea321c02bcd5cf443e781517601c`: BusyBox procps regression #48227340474 PASS (43/43 steps); process inventory #48227340401 PASS; USB storage hotplug #48227340428 PASS; HTTPD #48227340429 PASS; AI handoff contract #48227341254 PASS; workflow-size guard #48227340443 PASS.
- On `87df3de47cd9f437fe6c690d5ac52fafce77ad92`: BusyBox procps regression #48226870300 PASS, including the corrected pgrep complete-scan/source contract.
- On `66dca62f1a8e54db4358028c46d4e5a40bb3c3ab`: watchdog signal stability #48225703027 PASS (17/17); process inventory/lifecycle #48225703003 PASS (146/146); process inventory artifact #48225703039 PASS; XY-C1 firmware validation #48225703016 PASS (55 steps), including Build XY-C1, Verify TRX output and artifact upload. Artifact ID `16247324246`, 12.98 MB, named `XY-C1-firmware-66dca62f1a8e54db4358028c46d4e5a40bb3c3ab`. This proves host cross-build/TRX/artifact for that SHA, not the later pidof-source SHA.
- On `2c5c2289f2962e81c5df99f961baeb54907ddd32` at checkpoint: XY-C1 #48227707854, process inventory/lifecycle #48227707873, AI handoff #48227707898 and HTTPD #48227707813 were still in progress; workflow-size #48227707886 had all five steps completed but had not yet reported a final run conclusion. Poll these exact run IDs before marking current-head CI complete.
- Transmission identity dedicated run #48224079568 PASS; Transmission reload regression #48225036610 PASS. The earlier USB run #48227073250 on `5fa66...` was cancelled by a subsequent push; the later `de079...` USB run passed.
- No physical-router test was performed. Physical hardware L4 remains NOT VERIFIED.

## Exact first action for the next GPT

1. Refresh main and backup; confirm main still descends from `2c5c2289f2962e81c5df99f961baeb54907ddd32` and backup is still frozen.
2. Poll exact-head runs #48227707854 (XY-C1), #48227707873 (process lifecycle), #48227707898 (handoff contract), #48227707886 (workflow size), and #48227707813 (HTTPD). For XY-C1, require Build XY-C1, Verify TRX output and artifact upload all PASS on the same SHA; inspect the artifact ID.
3. Continue with the next concrete source-backed lifecycle defect. Do not re-audit completed Aria2/Transmission/watchdog/pgrep/pidof slices. Keep physical-router L4 marked NOT VERIFIED until actually tested.
