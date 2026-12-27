# 2026-12-27 最新接力检查点

## Git 状态
- 本次 wireless 802.1X command caller checker 修复父 SHA：f391953cd0666fc80d0202851c120d7d66fc14d6；workflow、handoff、dev log 以一个完整 Git tree + 单一 commit + expected-SHA non-force 更新 main。
- 冻结备份分支 `backup/pre-plugin-overhaul-2026-11-14` 只读；启动协议恢复与 main/备份状态核对已在本对话开始时完成一次。
- 最近产品修复：`9bc7f0d2c95ef36af324b0b00a5307099a394971` LAN IAPP restart wait status；`dce3831afb7723523b6e59599a790a05956e2627` USB printer optional-hook wait status；`cc073ca0de8e166f77f896a05c1aa6473c226ac9` IPv6 global cleanup wait status。

## 本轮 CI 失败与修复
- Wireless radio state run `#52079381616`（exact SHA `9bc7f0d2c95ef36af324b0b00a5307099a394971`）前序 regression/source steps 成功，最后 Python source contract 在 802.1X 命令计数断言失败。
- 根因：checker 使用 `function_body(source, "start_8021x_wl(")` / `_rt`，首个匹配位于 `wireless_restart_peer_restore_authenticator()` callback 的调用表达式，提取的是 callback 而非函数定义，造成 false failure。真实 `start_8021x_wl(void)` 和 `start_8021x_rt(void)` 定义各包含两处带 errno reset 的 `doSystem()` command。
- 现用四个完整函数定义签名（iNIC RadioOn、TxPower 各 1 处；802.1X 两个 band 各 2 处），避免首个调用点遮蔽真实函数。仅修 checker，无产品 C 变化。

## 近期提交状态
- `34e73664018ff3420c0d00f045f3ace0e31684c3` 更新 LAN DHCP callback checker；其 WAN DHCP callback #52079791087、AI handoff #52079791107 最近一次查询为 QUEUED。
- `f391953cd0666fc80d0202851c120d7d66fc14d6` 更新 XUPnD startup checker 与 WAN route workflow path；提交后未见对应 push run 返回。
- XUPnPD raw-command checker `f2b52d1...` 的 trusted-storage #52079690703 曾为 QUEUED；AI handoff #52079690567 SUCCESS。IPv6 checker `672fce6...` 的 service-type #52079626561 曾为 QUEUED，后续 handoff 报告其 SUCCESS，需 live 确认。

## 下一步第一项
1. 查询本次 wireless checker commit 的 exact-head Wireless radio state 和 AI handoff Actions；FAIL 读取 job log。
2. 确认 `34e7366...` WAN DHCP callback #52079791087、AI handoff #52079791107；核对 `f2b52d1...` XUPnPD #52079690703 与 `672fce6...` IPv6 #52079626561 最终状态。
3. 继续审查 RC `system()` / `doSystem()` callers 的 errno-domain 传播，只修确证 raw wait-status 泄漏，不改变进程状态探测的 0/1/3 业务语义。

## 验证边界
- 无本地完整 checkout；未声称本地运行 Python checker、GNU89/ASan/UBSan 或 MIPS 交叉构建。本次只修 workflow source matcher，等价验证需 exact-head Actions。
- L3 仅在同一产品 SHA 的 XY-C1 build、TRX verification、artifact upload 全部 PASS 后成立；实体路由器 L4 NOT VERIFIED。
---

# 2026-12-26 接力检查点（最新）

## Git 状态
- 当前快照 `main`: `16b3d0c7a4b8bc8ff86f3ef1297ea684d9b24a8f`
- 提交信息：test(shadowsocks): cover atomic GFWList rename failures
- 启动协议恢复和备份分支检查已在本开发链前段完成；不要重复启动审计。
- 冻结备份分支 `backup/pre-plugin-overhaul-2026-11-14` 未被写入。
- 所有多文件变更均通过完整 Git tree + 单一 commit；main 更新使用 expected SHA 且不 force。

## 本轮实现覆盖
- Shadowsocks firewall include：抓取完整、nat、mangle 快照，真实错误状态向上传播；同目录临时文件原子发布；清理时空 include 也通过暂存和 rename 发布。
- Shadowsocks firewall cleanup：规则删除限定到实际 `-A` 规则，避免误把链声明当作规则；清理失败不会悄悄截断旧 include。
- fplan/ipset：LANCON=all 新增 bypass 失败传播；ipset restore 保留真实错误；router restore 输入先暂存并验证 gen_iplist/sed 再调用 ipset。
- DNSMasq 自定义 domain list：私有暂存生成；两个配置文件作为一组发布；第二个 rename 失败会尝试恢复第一个 last-good 文件；覆盖既有和先前不存在两种回滚情况。
- GFWList：检查 mkdir/copy/Lua 错误；持久列表和运行列表先写私有 staging 再 rename；Lua 通过 `GFWLIST_OUTPUT` 指定暂存输出，同时保留原路径默认值。
- ADByBy：按完整数字处理 PREROUTING 行号，并传播 iptables 列表查询错误。
- DHCPv6 IA Release：构造 Release event 失败时保留 IA 数据；有 IA timer 时定时重试；policy 允许无 watchdog 时由后续调用重新准备，避免错误地把 pending 状态视为永久阻止重试。

## 当前源码/测试快照检查
- Shell regression file length: 2129 lines.
- Orphaned router-batch assertion fragments: 0.
- DNSMasq pair rollback when prior blacklist exists: test missing.
- DNSMasq pair rollback when prior blacklist is absent: test missing.
- GFWList staged success + rename failure tests: present.
- GFWList persistent/runtime private staging source: not detected.
- GFW Lua staged-output checker: present.
- DHCPv6 timerless Release retry gate: present.
- DHCPv6 Release preparation checks timer availability: not detected.

## 当前快照的 Actions（仅此 SHA）
- #52064071077 XY-C1 Firmware Validation: in_progress/PENDING
  - Cross-build XY-C1 firmware: in_progress/PENDING
- #52064070991 Process inventory and lifecycle fail-closed regression: in_progress/PENDING
  - process-lifecycle-regression: in_progress/PENDING
- #52064070956 Process lifecycle inventory - 16b3d0c7a4b8bc8ff86f3ef1297ea684d9b24a8f: in_progress/PENDING
  - inventory: completed/success
- #52064071002 Shadowsocks proxy process lifecycle regression: completed/failure
  - shadowsocks-lifecycle: completed/failure (failed: Run required startup status regression)
- #52064070940 HTTPD Authentication and Security Regression: completed/success
  - HTTPD authentication and disclosure policy: completed/success

## 下一轮第一项
First task: inspect the named failing job's complete log on this exact SHA, fix its source/test/checker cause in one atomic commit, and verify the resulting SHA.

## 验证边界
以上 CI 结果只对应列出的精确 SHA。未执行本地固件交叉编译、实体路由器启动、真实 DHCPv6 网络交换或硬件回归；不得将这些描述为已通过。

# Session handoff — 2026-12-26

## Repository state
- Snapshot main SHA: `adbc40dfa85f3181a29f4fdf4647492201b88cc9`
- Snapshot commit: test(shadowsocks): verify GFWList Lua staged output
- The startup recovery and backup-branch confirmation were completed once earlier in this development chain. Do not repeat the startup audit.
- Backup branch `backup/pre-plugin-overhaul-2026-11-14` remains frozen; no writes were made to it.
- All source changes used complete Git trees and single commits; `main` was advanced only by non-force expected-SHA ref updates.

## Implemented slices in this development chain
- Shadowsocks firewall include generation now captures full/nat/mangle snapshots into private staging and publishes a complete include via same-directory rename; real command failures are propagated and the last-good file is retained.
- Shadowsocks cleanup now extracts only actual appended rules for deletion and publishes the empty include atomically.
- fplan and router ipset paths propagate backend statuses; router restore input is assembled and filtered in a private stage before invoking ipset.
- DNSMasq user domain-list configuration is generated in private staging. The two-output publication path snapshots last-good versions and attempts rollback of the first output if publishing the second fails.
- GFWList persistent source and generated runtime list use checked preparation; the Lua generator has a staged-output override via `GFWLIST_OUTPUT`.
- ADByBy PREROUTING placement handles full multi-digit rule numbers and propagates iptables listing errors.
- DHCPv6 IA Release event setup failure keeps the IA data alive and schedules a retry when possible. Release is not considered started until event preparation succeeds. Retry policy was extended to allow another preparation attempt when the watchdog timer could not be allocated.

## Current source/test spot checks
- `ss-rules` private GFW copy staging: absent.
- `ss-rules` private GFW Lua output staging: absent.
- GFW Lua honors `GFWLIST_OUTPUT`: not detected in rules.
- DNSMasq two-file rollback: not detected.
- Router ipset batch failure regression marker: present.
- ADByBy full-line-number regression marker: present.
- Start-status suite lines: 2064; orphan router assertion count: 0.
- DHCPv6 timerless Release retry policy: present.
- DHCPv6 Release timer guard call: not detected.

## Exact-SHA Actions
- Run #52063749042 **Shadowsocks proxy process lifecycle regression** — completed/failure
  shadowsocks-lifecycle: completed/failure (failed: Verify Shadowsocks shutdown ordering and ROMFS integration)
- Run #52063749049 **HTTPD Authentication and Security Regression** — completed/success
  HTTPD authentication and disclosure policy: completed/success

## First task for the next session
First task: open the exact failing job log reported above, fix the failure in a minimal source/test commit, then recheck the new SHA. Do not treat PENDING jobs as a reason to idle.

## Verification limits
- GitHub Actions are the authoritative remote CI evidence listed above; check each exact SHA rather than projecting PASS across commits.
- No local firmware cross-compile, physical router boot, packet-level validation, or hardware regression was performed in this session. Do not claim those checks passed.

# Cross-session execution mandate

This repository is developed continuously across GPT conversations. Recover once, read this handoff and cited records, then execute source-backed work; do not stop at audit. Make small logical changes and atomic commits on main. Before context exhaustion, finish a safe slice, verify the exact SHA and leave the next actionable task. Do not ask the user what to do next.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; development target: `main` only.
- Code baseline before this handoff update: `b068ed3f3aefc5c61311f7d585ada970ac3d0d6c` (`unknown`). The documentation commit will become the new main head; fetch live refs before further writes.
- Frozen archive `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`; read-only forever.
- Legacy PR #1 is already merged; do not repeat the startup audit.
- Process PID-file fail-closed #52056641236 PASS and inventory #52056641271 PASS on `762c234...`; DNSMasq #52056641239 PASS on the same source lineage.
- Shadowsocks `-f` and startup pipeline status propagation source/test `762c234...`; exact corrected Shadowsocks #52056718065 PASS and HTTPD #52056718049 PASS on `728268...`.
- DHCPv6 Release/IA cleanup exit race source/test `85a7653...`; final exact-head DHCPv6 IA #52057403823 PASS and HTTPD #52057403816 PASS on `9e3723f...`.
- Continued Shadowsocks rule error-propagation work includes `ac_rule()`, `fw_rule()`, all TPROXY rule/route commands, the 18-command `ipset_r()` NAT stage, and member insertion loops for `gmlan`, `whitelist`, `blacklist`, and `fplan`. See the newest `dev_log.md` entry for individual source/test commits.
- Shadowsocks `ac_rule()` now stops on each of its four OUTPUT/PREROUTING rule creation errors (source `879e8e5...`).
- `fw_rule()` now preserves chain/bypass/redirect rule failures; TPROXY `ip rule`/`ip route`/iptables operations stop on first failure across all run modes (`70f5528...`).
- `ipset_r()` now guards its 18 NAT iptables calls (source `357b271...`); the `fw_rule()` success/failure fixture count assertions were corrected in `4c0323f...`, `e2439ea...` and `b58976a...`.
- `ipset_r()` and both `fw_rule()` fplan member loops now preserve `ipset -! add` failures with quoted member arguments and regression tests (source/test/checker `b068ed3...`).
- Prior exact Shadowsocks status: `b068ed3...` passed its host lifecycle workflow after the fixture correction commits; the current exact-head status is listed in Verification boundary.
- Local checkout/toolchain is unavailable in this session; local tests are NOT RUN. Firmware L3 is NOT VERIFIED without exact-source target Build/TRX/artifact pass. Physical-router hardware L4 remains NOT VERIFIED.

## Engineering baseline and changes completed in this work series

1. DHCPv6 callback error precedence — commit `70c38bcf85aabf557b98180bb1c21129013b27f3`.
   - Path: `trunk/user/rc/src/net_wan6.c`, function `dhcp6c_main()`.
   - A failed callback-settings snapshot or failed LAN/DNS lease publication could previously be masked by a later session-unlock failure.
   - The code now captures/normalizes the unlock errno separately, logs cleanup failure, and preserves the first snapshot/lease errno via `dhcp6c_callback_primary_errno()`. If callback work succeeded but unlocking fails, that cleanup failure remains fatal.
   - Regression coverage uses the shared primary-errno helper in `trunk/user/rc/src/tests/dhcp6c_callback_generation.c`; the WAN callback source contract is in `scripts/check_dhcp6c_start_presence.py`.

2. DHCPv6 malformed IA lifetime handling — commit `a4452a0cdbfd998f2b6fbe1f23fe91b2bc844724`.
   - Paths: `trunk/user/busybox/busybox-1.24.x/networking/udhcp/dhcp6c_ia.c`, `dhcp6c_ia_policy.h`, `tests/dhcp6c_ia_publication_policy.c`, and `scripts/check_dhcp6c_ia_publication.py`.
   - The shared IA_NA/IA_PD option parser now discards only the malformed IAADDR/IAPREFIX option when preferred lifetime exceeds valid lifetime, rather than reporting a local `EINVAL` and asking the Reply path to retry the entire packet.
   - GNU89 policy regression cases cover finite, equal, zero, infinity and malformed lifetime combinations.

3. Callback early-exit unlock diagnostics — commits `cae05499f0200491ba8aa4fb46f20ce1c1b92257` and `9e76f093030b125c180b49eadfa58ca3d981baff`.
   - The stale-generation and non-DHCPv6 branches in `dhcp6c_main()` now report failed session unlocks and normalize an empty errno to `EIO`.
   - The source checker validates both early-exit ordering and exact diagnostic strings.

4. Stale DHCPv6 DUID cleanup — commit `62ee71a7f106e6f607a13c1dfaf06888589c91e7`.
   - Path: `trunk/user/rc/src/net_wan6.c`, WAN IPv6 start preparation before optional WAN-MAC override.
   - BusyBox `get_duid(DUID_FILE,...)` reuses any existing DUID file before examining the current hardware identity. Removing the previous file only inside a valid-MAC-override branch left a stale identifier reusable after override removal/invalidity.
   - The bounded, symlink-safe staged unlink now happens before the optional override branch; startup aborts on unlink failure. A config-file regression covers removal of a prior identifier and idempotent missing-file cleanup.

5. Detached daemon rollback regression — commit `d693307ba366fbbdf16fe32b8894e46820254f21`.
   - Path: `trunk/user/rc/src/tests/detached_daemon_start_policy.c`, test `test_pptpd_recovery_keeps_primary_errno_when_child_remains()`.
   - The test now declares and asserts the separate stop errno and uses `detached_daemon_start_rollback_with_ops_and_errno()`, preserving the primary startup error while proving the child remains registered/running on stop failure.
   - This corrected a real regression-binary compile failure; subsequent checker fixes aligned the source contract with the errno-aware caller.

6. CI-only source-checker corrections:
   - `02c5fae854c5b74400388cc2e0247979a6d4fa56` and `f56236454583aa20233aca2ae6b5b2dc86002703`: update the LAN IAPP ordering contract and normalize C macro line-splices in the IPv6 checker.
   - `52d9acabeb0b4fe8f0a1f4b636f879113240f0d3`: replace a double-escaped newline boundary in the detached-daemon test checker.
   - `f95cd5ad8423d49ac3295f1fe683ee7221f1940f`: expect the errno-aware grace rollback helper.
   - `599f328cf0b36661c8cd5320f03cf0b563128c50`: align LAN PID stop errno checking with the captured `signal_errno`.
   - `44e6c8f913abacbbcbc9701ad7ea57dc62d0a76d`: align DHCPv6 callback primary-error checking with `dhcp6c_callback_primary_errno()`; align firmware stop errno checking with `rc_service_lifecycle_restore_errno()`.
   - Previous checker-only corrections are recorded in the commit history; current exact-head failures are tracked below.

7. Callback retained-lock audit:
   - Existing fault-injection coverage in `dhcp6c_callback_generation.c` addresses retained descriptor reuse, unowned poison rejection, failed-unlink lock retention, waiter exclusion and successful generation recovery.
   - No further retained-lock defect was established in the prior investigation. Do not repeat it without new source or CI evidence.

## Active task

The current Shadowsocks lifecycle slice hardens error propagation across the firewall rule stages and cleanup:

- `ac_rule()` now returns the first failed iptables operation instead of only the final OUTPUT/PREROUTING status.
- `fw_rule()` now propagates chain creation, bypass-rule and redirect failures; TPROXY route/rule and mangle operations stop at the first error in each run mode.
- `ipset_r()` now guards its NAT iptables operations, and its gmlan/whitelist/blacklist member loops preserve actual ipset failures. Both fplan insertion branches do the same.
- A regression suite exercises each failure position and checks exact backend exit-status preservation. Some earlier workflow attempts failed in fixture assertions (mode output, mocked command counting, and test logger output); those were corrected in follow-up test-only commits. The current exact-head workflow result is recorded below.

Next independent source task: inspect `gen_include()` and the remaining teardown/restore path. It still needs a focused audit of `iptables-save` pipeline failures and output publication semantics unless the current source already contains the private staged/atomic implementation. Do not change restore format or table ordering without a regression that proves equivalence.

## Verification boundary

Current code baseline before this handoff update: `b068ed3f3aefc5c61311f7d585ada970ac3d0d6c`.

Exact current-head Actions:
- #52058839427 Process lifecycle inventory - b068ed3f3aefc5c61311f7d585ada970ac3d0d6c: completed/success (head b068ed3f3aefc5c61311f7d585ada970ac3d0d6c)
- #52058839424 XY-C1 Firmware Validation: in_progress/PENDING (head b068ed3f3aefc5c61311f7d585ada970ac3d0d6c)
- #52058839437 DNSMasq domain directory security regression: completed/success (head b068ed3f3aefc5c61311f7d585ada970ac3d0d6c)
- #52058839396 HTTPD Authentication and Security Regression: completed/success (head b068ed3f3aefc5c61311f7d585ada970ac3d0d6c)
- #52058839415 Shadowsocks proxy process lifecycle regression: completed/success (head b068ed3f3aefc5c61311f7d585ada970ac3d0d6c)
- #52058839452 Process inventory and lifecycle fail-closed regression: completed/success (head b068ed3f3aefc5c61311f7d585ada970ac3d0d6c)

Exact `b068ed3f3aefc5c61311f7d585ada970ac3d0d6c` Actions:
- #52058839427 Process lifecycle inventory - b068ed3f3aefc5c61311f7d585ada970ac3d0d6c: completed/success (head b068ed3f3aefc5c61311f7d585ada970ac3d0d6c)
- #52058839424 XY-C1 Firmware Validation: in_progress/PENDING (head b068ed3f3aefc5c61311f7d585ada970ac3d0d6c)
- #52058839437 DNSMasq domain directory security regression: completed/success (head b068ed3f3aefc5c61311f7d585ada970ac3d0d6c)
- #52058839396 HTTPD Authentication and Security Regression: completed/success (head b068ed3f3aefc5c61311f7d585ada970ac3d0d6c)
- #52058839415 Shadowsocks proxy process lifecycle regression: completed/success (head b068ed3f3aefc5c61311f7d585ada970ac3d0d6c)
- #52058839452 Process inventory and lifecycle fail-closed regression: completed/success (head b068ed3f3aefc5c61311f7d585ada970ac3d0d6c)

- Prior Shadowsocks run #52058839415 on `b068ed3f3aefc5c61311f7d585ada970ac3d0d6c`: completed/success.
- DHCPv6 Release/IA regression #52057403823 PASS and HTTPD #52057403816 PASS on `9e3723f...`.
- Earlier Shadowsocks/Process/DNSMasq evidence remains in the historical entries below; do not relabel a run from an older SHA as current-head verification.
- Host Actions are not a substitute for target firmware validation. Local tests NOT RUN; no new MIPS/uClibc firmware L3 or physical-router L4 claim.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.

Before ending a session, inspect the live main ref, relevant exact-head Actions, current handoff, active task and verification boundary. Record any material state change and the first actionable next task. A relevant exact-head Action changing from PENDING to PASS/FAIL is checkpoint information. If all checkpoint facts and the first action are already accurate, explicitly conclude the check with no file change and no commit; do not create a no-op commit. If a handoff edit is needed, update it in the same atomic commit as related work where practicable.

## Exact first action for the next GPT

1. Fetch live `main` and the exact-head Actions once; do not repeat the full repository startup audit.
2. Resolve any current-head PENDING/FAIL Actions before adding more changes. If they remain pending, continue an independent task rather than waiting.
3. Continue with `gen_include()` restore-snapshot/error propagation and publication semantics, unless the current source already contains the private staged/atomic version. Add a fixture that proves table snapshots, restore-file format/order, original error status and no replacement on failure.
4. Keep small source→regression→atomic commit→exact-SHA Actions loops. Update this handoff and the newest-first dev log after material changes.

No firmware L3 or hardware L4 claim without exact-SHA target build artifacts or physical-router evidence.

## Standing rules

- Modify source, add or extend the focused regression, commit one logical slice atomically, then inspect Actions for that exact SHA. If PASS, continue. If FAIL, read the job log and correct the cause. If PENDING, continue independent work.
- Every multi-file change must be assembled as a complete Git tree and a single commit; each logical change lands as one atomic main commit, never as file-by-file half-state commits.
- Re-fetch main immediately before every write. Use the expected SHA with non-forced update. On rejection, inspect the live ref and rebuild on the new parent; never force.
- Do not create or use branches/PRs. Never modify the frozen backup.
- Keep `SESSION_HANDOFF.md` as one current checkpoint. The checkpoint is mandatory, but document edits are made only for materially changed next-session facts; no no-op commits.
- Do not log routine recovery or repeated polls. Add a concise newest-first dev-log entry for coherent engineering/checker milestones.
- Do not claim tests, commits, Actions, firmware builds, artifacts or hardware checks unless they actually completed.
- User direction prioritizes implementation over repeated audit, planning and documentation. The next GPT should start with exact-head CI triage above, then move into code promptly.

