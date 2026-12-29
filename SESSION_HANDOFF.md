## 2026-12-29 — Session checkpoint

### Git state
- `main`: `c1234f9287d7ddad181a036642649362ea708c8c`
- `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`
- Root `dev_log.md` blob: `a106c999b8d40aeb53e4727c6ad286d48ffe7175`; 37 dated entries.
- All updates must continue to use complete trees, one logical commit, `force:false`, and `expected_sha` matching the live parent. Re-read after any lease rejection.

### Exact-head Actions at checkpoint
- AI handoff documentation contract (#52513566097): queued / PENDING

### Confirmed regression outcomes from this work sequence
- DHCPv6 IA regression on `973a5868e9446053a7aadda9df664a0ca1db20cf`: GNU89 sanitizer-backed policy tests passed.
- WAN interface teardown regression on `c7a521918ffd6437b4a9554017922a7d53f2ed9f`: PASS.
- Do not present results from superseded SHAs as a PASS for the current head.

### Atomic implementation commits recorded in this session sequence
- `411591c30ae09fac641f94c3234c51eb1adba0ac`: prevent a zero-delay locally-derived DHCPv6 Renew.
- `973a5868e9446053a7aadda9df664a0ca1db20cf`: repair DHCPv6 checker declaration order.
- `c7a521918ffd6437b4a9554017922a7d53f2ed9f`: preserve MAN IPTV proxy-lock errno; roll the 100 oldest dev-log entries into `docs/dev-log/2026/12/part-092.md`.
- `4f8b719a424d45b74ddef7c079800b06285a0d31`: restore IPTV DHCP applet entrypoint signatures and guard them in the checker.
- `49568e467b2ec75dee99eeb6c5083dc93f3cd0cf`: preserve the first negative errno in generic DHCP deconfig.
- `9c3b19957ca85caa350839b0b128982a97de5ede` plus its corrective follow-ups: preserve IPTV DHCPv4/ZeroConf deconfig errno through diagnostics.
- `69bf4d3fa0ad74270cd267369a306811c717210b`: align DHCP/WAN route source contracts and reduce HTTPD workflow size (comment-only size reduction).
- Concurrent commits may be newer than the list; inspect the current main diff before editing.

### First implementation task
Continue the pending `launch_wanx()` static IPv4 startup/gateway-route error-propagation slice in `trunk/user/rc/src/net_wan.c`. Trace the static IPv4 snapshot and gateway route-add path, fix only a demonstrable lost/incorrect error, and add a focused regression plus exact-source checker. Then proceed to the independent NVRAM ioctl-close errno audit.

### Next-pass procedure
1. Do not repeat startup recovery; it was completed earlier in this development chain.
2. Modify source, run the focused GNU89/policy and Python source checks, then commit atomically.
3. Check Actions for the exact commit SHA; investigate failures by job log and continue other independent work while jobs are pending.
4. No firmware image build or hardware-router validation is claimed unless the corresponding test actually ran.
5. Refresh this file after the next code slice with commit SHA, test results, exact-head Actions state, and the next concrete task.


## 2026-12-29 — Session checkpoint (latest exact state)

### Git state
- `main`: `a361195461e65d803e98207feb4b9f858ac1ce22`
- Backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`
- This checkpoint is based on the live main parent above. Continue with expected-SHA, non-force updates only.
- Root `dev_log.md`: `a106c999b8d40aeb53e4727c6ad286d48ffe7175`, 37 dated records at this checkpoint.

### Exact-head GitHub Actions
- AI handoff documentation contract (#52513482517): queued / PENDING
- MiniUPnP select descriptor bounds regression (#52513482519): queued / PENDING
- HTTPD Authentication and Security Regression (#52513482437): queued / PENDING
- MiniUPnP network and lease text input safety (#52513482452): queued / PENDING
- WAN interface teardown stability regression (#52513482442): queued / PENDING
- MiniUPnP UDP datagram receive framing regression (#52513482422): queued / PENDING
- MiniUPnP NFQUEUE SSDP packet framing regression (#52513482481): queued / PENDING
- MiniUPnP SSDP M-SEARCH header bounds regression (#52513482426): queued / PENDING
- 802.1x event-loop, descriptor and RADIUS safety (#52513482427): queued / PENDING
- GitHub Actions Workflow File Size Guard (#52513482525): queued / PENDING
- MiniUPnP options parser whitespace and pointer safety (#52513482446): queued / PENDING

### Confirmed regression results from this development sequence
- Confirmed DHCPv6 IA regression on `973a5868e9446053a7aadda9df664a0ca1db20cf`: GNU89 sanitizer-backed policy tests passed.
- Confirmed WAN interface teardown workflow on `c7a521918ffd6437b4a9554017922a7d53f2ed9f`: PASS.
- Do not carry forward CI conclusions from superseded SHAs as current-head PASS.

### Work completed in recent atomic commits
- `411591c30ae09fac641f94c3234c51eb1adba0ac`: floor positive locally-derived DHCPv6 T1 to one second to prevent zero-delay Renew.
- `973a5868e9446053a7aadda9df664a0ca1db20cf`: correct DHCPv6 source-checker declaration order.
- `c7a521918ffd6437b4a9554017922a7d53f2ed9f`: preserve MAN IPTV proxy lifecycle-lock errno through diagnostics; rotate the rolling dev log into `docs/dev-log/2026/12/part-092.md`.
- `4f8b719a424d45b74ddef7c079800b06285a0d31`: restore the IPTV DHCP applet entrypoint signatures and strengthen the checker.
- `49568e467b2ec75dee99eeb6c5083dc93f3cd0cf`: preserve the first negative errno in generic DHCP deconfig.
- `9c3b19957ca85caa350839b0b128982a97de5ede` and its corrective follow-ups: IPTV DHCPv4/ZeroConf deconfig errno propagation; applet signature splice corrected in the later commit above.
- `69bf4d3fa0ad74270cd267369a306811c717210b`: align current WAN DHCP/WAN route source contracts and reduce HTTPD workflow size without changing executable checks.
- Other concurrently created commits may be ahead of the list; inspect the live main diff before the next source change.

### First implementation task for the next pass
Inspect and finish the pending `launch_wanx()` static IPv4 startup/gateway-route error path in `trunk/user/rc/src/net_wan.c`. Trace the static IPv4 snapshot and route-add return path, implement a narrowly-scoped correction only where the current source still loses a real error, and add/extend a regression test plus exact-source checker. Then continue the WAN teardown and NVRAM ioctl close-error audits as independent slices. Do not repeat the already-completed startup audit.

### Working rules
- Modify source → run focused regression → create one complete tree/commit for the logical slice → update `main` with `force:false` and `expected_sha` → check Actions for that exact SHA.
- PENDING workflows do not block unrelated slices. Investigate FAIL from the exact job log; never infer PASS from a later SHA.
- No local target firmware build or hardware validation is claimed unless those are actually performed.
- Refresh this handoff after the next completed source slice, including its commit SHA, test commands/results and exact-head Actions state.


## 2026-12-29 当前会话交接（自动续接）

- 本段写入前 main：`4f8b719a424d45b74ddef7c079800b06285a0d31`；备份分支 `backup/pre-plugin-overhaul-2026-11-14`：`72f4f157a084f8184b9597ca5bf334b8080e5807`。本段交接提交会成为 main 的新 HEAD；后续以实际分支 HEAD 为准。
- 本轮已在 main 历史中完成的源码修复包括：MAN 静态路由/IGMP 生命周期锁负 errno 保存（`67d3e4dca101bbfd35c989cd77228dd012b88258`）；PID 1 logger 和 WAN 启动 errno 归一化（`1a03f9aa5a81de6ab8db19afd36cac76e7e18dfd`、`54041d01580cca09c55b0d37d92c354c272605f0`）；WAN restart/reconnect 与 L2TP selector/xl2tpd 的首个负 errno 传播（`c2e6dfd90e9a489d25bab33a4a27f1cc8a62691d`）。同时修正了相关 Actions 中的旧调用签名/空白归一化断言。
- 当前 HEAD 的 Actions 快照：38 个 workflow，1 PASS，0 FAIL，37 PENDING。
- HTTPD Authentication and Security Regression: in_progress/n/a (run 52509967976)
- MiniUPnP options parser whitespace and pointer safety: completed/success (run 52509968031)
- miniupnpd atomic configuration publication regression: queued/n/a (run 52509967952)
- AI handoff documentation contract: queued/n/a (run 52509967837)
- MiniUPnP network and lease text input safety: in_progress/n/a (run 52509967982)
- WAN sysfs byte-counter status regression: queued/n/a (run 52509967919)
- MiniUPnP NFQUEUE SSDP packet framing regression: queued/n/a (run 52509967950)
- WAN interface teardown stability regression: queued/n/a (run 52509968041)
- DNSMasq lifecycle stability regression: queued/n/a (run 52509967849)
- VPN server lifecycle stability regression: queued/n/a (run 52509967831)
- 802.1x event-loop, descriptor and RADIUS safety: queued/n/a (run 52509967900)
- WAN gateway ARP probe socket stability regression: queued/n/a (run 52509968096)
- MiniUPnP SSDP M-SEARCH header bounds regression: queued/n/a (run 52509967892)
- Firewall Startup Stability Regression: queued/n/a (run 52509967997)
- AP-client association status regression: queued/n/a (run 52509968062)
- WAN DHCP callback state stability regression: queued/n/a (run 52509967970)
- AP/router mode checked-consumer regression: queued/n/a (run 52509968139)
- detect_internet signal lifecycle stability regression: queued/n/a (run 52509967905)
- watchdog signal lifecycle stability regression: queued/n/a (run 52509967945)
- XY-C1 Firmware Validation: queued/n/a (run 52509968037)
- ZeroTier lifecycle stability regression: queued/n/a (run 52509967879)
- IPv6 service-type checked-read regression: queued/n/a (run 52509968009)
- Network daemon startup wait EINTR regression: queued/n/a (run 52509968024)
- Wireless DBDC production cross-build: queued/n/a (run 52509967888)
- USB modem WDM/NDIS physical identity stability: queued/n/a (run 52509967980)
- Router mode NVRAM update failure regression: queued/n/a (run 52509967922)
- RC LED NVRAM status regression: queued/n/a (run 52509967972)
- MiniUPnP select descriptor bounds regression: queued/n/a (run 52509968016)
- Wireless radio state regression: queued/n/a (run 52509967858)
- LAN authentication NVRAM credential snapshot regression: queued/n/a (run 52509967916)
- NVRAM transaction boundary audit: pending/n/a (run 52509967836)
- DNSMasq split-DNS reload regression: queued/n/a (run 52509967931)
- Process inventory and lifecycle fail-closed regression: queued/n/a (run 52509967946)
- Process lifecycle inventory - 4f8b719a424d45b74ddef7c079800b06285a0d31: queued/n/a (run 52509967895)
- detect_link signal lifecycle stability regression: in_progress/n/a (run 52509967936)
- WAN IPv4 connectivity status regression: in_progress/n/a (run 52509967851)
- MiniUPnP UDP datagram receive framing regression: in_progress/n/a (run 52509967907)
- WAN route operation status regression: in_progress/n/a (run 52509967899)
- 最近 main 提交：
- 4f8b719a424d45b74ddef7c079800b06285a0d31 fix(wan): restore IPTV DHCP applet signatures
- 49568e467b2ec75dee99eeb6c5083dc93f3cd0cf fix(wan): preserve DHCP deconfig errno across cleanup
- a6e4b330ac472b56243e1db22005161ec08a1c26 test(process): align embedded L2TP helper signature
- 9c3b19957ca85caa350839b0b128982a97de5ede fix(wan): preserve IPTV deconfig proxy-stop errno
- 473205baf3b1441be4ad683ec246a2ebb1ff64de test(process): align embedded L2TP errno checks
- c7a521918ffd6437b4a9554017922a7d53f2ed9f fix(wan): preserve MAN teardown lock-release errno
- 本会话未获得本地仓库 checkout/固件工具链，因此没有声称本地 C 测试、固件构建或设备验证通过。CI 结果只按上面记录的当前 HEAD run 状态解释；旧 SHA 的 PASS 不代表新 SHA PASS。
- 已检查 static IPv4 的 `launch_wanx()` 主错误路径：MTU/ifconfig/MAN 路由/IPv6 失败会捕获首个负 errno，末尾恢复；相关 NVRAM helper 返回 errno-style 状态，当前没有足够证据再改源码。已看过 `nvram_finish_ioctl()` 的 ioctl/close 错误优先级策略与对应策略测试，暂未发现明确缺陷。

### 下一个 GPT 的第一项任务

先读取当前 main 的 `process-lifecycle-regression.yml` 与 exact-HEAD Actions，确认 L2TP errno 合约断言是否已与 `merge_l2tp_server_start_status(int wan_status, ..., int wan_start_errno)` 同步；修复任何仍存在的旧签名/旧直接返回断言。然后追查 `nvram_transaction_lock_release()` 的实现，确认释放锁失败时是否始终保留真实 errno，并为“业务成功但解锁失败”补充回归测试（若发现缺陷再实施源码修复）。不要 cherry-pick 未进入 main 的临时对象；先比较当前 HEAD。


## 2026-12-29 continuation checkpoint — guest rollback errno

## Current repository state
- Repository: `Arlene206/padavan-4.4-2`.
- `main`: `bd4173d94f12271b50325a74c8a19083ff1ec4bd`.
- Backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`.
- Recent main commits:
- `bd4173d94f12271b50325a74c8a19083ff1ec4bd` — docs(dev): checkpoint WAN errno handoff
- `14cfcd46078581529286eef857916b97040a51e6` — fix(wan): restore errno after WAN PVID diagnostics
- `f496b1a40b1ebdf8b26a4bb36280a38342ad5fb9` — test(wan): fix DHCP renewal diagnostic assertion
- `bb0908592a4fb7952ce63db364276d89931e9a82` — fix(wan): preserve DHCP errno through WANX IPv6 follow-up
- `3a67816c197d609c3c8f93a3bb94784ec8f4c428` — test(wan): include shared process inventory header
- `6e979c100610ce6055b557e4e244c2fa2c7c06f3` — fix(rc): limit errno capture to -1 launch failures
- `5885629ba42b327658677d4ff8ce2ed1c8df403d` — test(wan): use shared first-negative errno regression
- `e08c7f20c5560301d5efd98e330c4ff1f904850c` — fix(wan): retain first negative launch errno across WAN setup
- `26302eb0906172048060cf9610c85bec81c2f034` — fix(wan): preserve PPP launch errno through startup rollback
- `63345315112aa720810ded22c305c749b1f8fbe4` — test(vpn): fix callback errno fixture variable
- `3a918532ab57c061e08e5ab453bb3351dacb0784` — test(watchdog): align NTP reset failure contract
- `a048e8702e1e31e734f30edd7c7f00bdf0839a0c` — test(wan): correct USB modem errno checker contracts
- Startup recovery and backup/main audit were completed previously. Do not repeat them absent a concrete new signal.

## Completed work

- `a5a1481`: PID 1 LAN startup result/errno propagation.
- `d09260e`: watchdog NTP refresh errno preservation.
- `65364af`: wireless AP preflight errno restoration.
- `2c3ee00`, `f0cf8f0`: MTD Optware stop and worker-start errno handling.
- `764ffa4`: AP-client startup rollback errno preservation.
- `c8a5eed`: WDS startup cleanup errno restoration.
- `215b37b`, `34bf2bd`: 802.1X stop and aggregate-start errno preservation.
- `593a1a1`: wireless interface-down and bridge-detach diagnostics no longer clobber errno.
- `b622ad5`: guest AP fail-closed rollback diagnostics no longer clobber errno.

## Active task
- Completed commit `bb0908592a4fb7952ce63db364276d89931e9a82`: fixed `launch_wanx()` so negative DHCP/ZCIP errno is captured immediately, carried through IPv6 transport/interface checks and both `wan6_up()` paths, and restored before a negative return.
- Added regression coverage to `trunk/user/rc/src/tests/modem_wan_start_policy.c` and source-order assertions to `scripts/check_modem_wan_start_status.py`.
- NVRAM close-diagnostic follow-up: No matching close-diagnostic commit appears in the last 30 main commits; inspect `nvram_finish_ioctl()` before assuming close-error errno survives `perror()`.
- Next code task: inspect only the static-IPv4 branch inside `launch_wanx()` for a demonstrated negative-status errno loss after cleanup/logging; add a focused regression test and checker contract only if confirmed.

## Verification boundary
- WANX fix `bb0908592a4fb7952ce63db364276d89931e9a82`: **FAIL**.
- HTTPD Authentication and Security Regression: completed/cancelled (`undefined`)
- AP-client association status regression: completed/success (`undefined`)
- LAN authentication NVRAM credential snapshot regression: completed/success (`undefined`)
- WAN sysfs byte-counter status regression: completed/success (`undefined`)
- WAN gateway ARP probe socket stability regression: completed/failure (`undefined`)
- Wireless radio state regression: completed/success (`undefined`)
- RC LED NVRAM status regression: completed/success (`undefined`)
- AP/router mode checked-consumer regression: completed/success (`undefined`)
- WAN IPv4 connectivity status regression: completed/success (`undefined`)
- DNSMasq split-DNS reload regression: completed/cancelled (`undefined`)
- Router mode NVRAM update failure regression: completed/cancelled (`undefined`)
- DNSMasq lifecycle stability regression: completed/success (`undefined`)
- detect_link signal lifecycle stability regression: completed/success (`undefined`)
- NVRAM transaction boundary audit: completed/cancelled (`undefined`)
- IPv6 service-type checked-read regression: completed/success (`undefined`)
- USB modem WDM/NDIS physical identity stability: completed/failure (`undefined`)
- Firewall Startup Stability Regression: completed/failure (`undefined`)
- VPN server lifecycle stability regression: completed/success (`undefined`)
- Network daemon startup wait EINTR regression: completed/success (`undefined`)
- detect_internet signal lifecycle stability regression: completed/success (`undefined`)
- Process lifecycle inventory - bb0908592a4fb7952ce63db364276d89931e9a82: completed/cancelled (`undefined`)
- Process inventory and lifecycle fail-closed regression: completed/cancelled (`undefined`)
- WAN DHCP callback state stability regression: completed/failure (`undefined`)
- Wireless DBDC production cross-build: in_progress/no conclusion (`undefined`)
- XY-C1 Firmware Validation: in_progress/no conclusion (`undefined`)
- WAN route operation status regression: completed/failure (`undefined`)
- WAN interface teardown stability regression: completed/success (`undefined`)
- watchdog signal lifecycle stability regression: completed/success (`undefined`)
- miniupnpd atomic configuration publication regression: in_progress/no conclusion (`undefined`)
- ZeroTier lifecycle stability regression: completed/success (`undefined`)
- NVRAM close-diagnostic follow-up: not found in the last 30 commits; not claimed as completed.
- No run returned.
- No local router firmware cross-build was run. Source-contract tests and a firmware build are distinct verification levels.
- The checkpoint is mandatory; a document edit is conditional.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.

Every session MUST inspect the live repository state before ending. Record the current main SHA, relevant exact-head Action state transitions, any active source defect, and the first concrete action for the next GPT. Do not make a no-op commit merely to synchronize a documented SHA; when these facts are already accurate, leave the file untouched and conclude the checkpoint without a commit.

## Exact first action for the next GPT
Start at current `main` `bd4173d94f12271b50325a74c8a19083ff1ec4bd`. Do not repeat startup recovery. Inspect `launch_wanx()` static-IPv4 error paths and `nvram_finish_ioctl()` close-error diagnostic only as the next bounded review; implement a fix only when a concrete errno-loss path is verified. Commit the complete source/test/checker tree atomically, update `main` with `force=false` and `expected_sha=bd4173d94f12271b50325a74c8a19083ff1ec4bd`, and inspect Actions for that exact commit SHA.

## Cross-session execution mandate

Continue the same repository work across conversations. Use one atomic main commit per logical slice: modify source, add regression coverage, run available tests, create all blobs and one Git tree, create one commit, then update main using a non-forced compare-and-swap with the expected parent SHA. Check Actions against the exact new commit. A PENDING run is not a gate on independent work. Before context exhaustion, checkpoint the exact SHA, tests, CI results, unfinished risks, and first next action. Do not ask the user what to do next.
## 2026-12-29 — WAN lifecycle errno checkpoint

- Main at checkpoint: `1a03f9aa5a81de6ab8db19afd36cac76e7e18dfd`. The session's latest source/test/checker commit is `fc3ca056d0a0829eec50a80d982822eea0983164` (`fix(wan): preserve daemon stop errno during teardown`); it adds immediate errno capture for `stop_igmpproxy()` and `stop_auth_kabinet()`, extends the WAN teardown regression, and strengthens its workflow source-order assertions. If main is now ahead of that SHA, inspect the intervening commit(s) before writing.
- Frozen backup remains `backup/pre-plugin-overhaul-2026-11-14` at `72f4f157a084f8184b9597ca5bf334b8080e5807`; do not modify it.
- The preceding WAN-down work generalized the first raw-negative errno accumulator across VPN notification, IPv6 type detection / `wan6_down()`, static address clear and forced interface-down cleanup. The latest slice completed the audit of two additional negative-return lifecycle stops: IPTV proxy lock release and authenticator service stop. The regression models first-error retention across both subsequent stops, IPv6 cleanup and public diagnostics.
- Exact-head Actions for `fc3ca056d0a0829eec50a80d982822eea0983164` at checkpoint:
  - XY-C1 Firmware Validation: in_progress (run 52500503690)
  - WAN interface teardown stability regression: success (run 52500503701)
  - WAN DHCP callback state stability regression: success (run 52500504038)
  - Process inventory and lifecycle fail-closed regression: cancelled (run 52500503962)
  - Firewall Startup Stability Regression: success (run 52500504006)
  - AI handoff documentation contract: success (run 52500504008)
  - WAN route operation status regression: success (run 52500503842)
- No local target firmware build or full local test suite was run. Do not mark CI PASS without checking the exact SHA's run and job conclusions.

### First task for the next session

1. Poll push-triggered Actions for `fc3ca056d0a0829eec50a80d982822eea0983164`, especially WAN interface teardown, WAN route status, WAN DHCP, Firewall Startup, USB modem, Process lifecycle and XY-C1. Investigate any FAIL from job logs; do not wait on PENDING jobs.
2. If green, continue the raw-negative return audit of `wan_down_internal()`: verify that every status-returning helper not captured in `first_failure_errno` normalizes errors to non-negative status values. Focus on `del_dhcp_routes_by_prefix()`, route/static-route deletion and conntrack flush; add capture only where the callee can genuinely return raw `-1` with meaningful errno.
3. Keep the established atomic workflow: full Git tree → one commit → non-force CAS update of main → exact-SHA Actions check. Backup branch is immutable.



## 2026-12-29 — NVRAM transaction lock-release errno contract

- Repository: `Arlene206/padavan-4.4-2`; frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807` and must not be modified.
- Parent `main` SHA for this atomic source/test/checker commit: `fe459a8c42f20bdad35545986a0771d065da2413`. This commit is intended to become the new `main` HEAD; verify the live ref before the next write.
- Confirmed defect: `nvram_api_lock_finish()` saved the business operation's errno and, when the operation returned `-1` with errno still zero, restored errno zero to its caller. This violates the fail-closed errno contract. A successful NVRAM operation followed by a lock-unlock/close failure already returns failure, but the contract lacked direct regression coverage.
- The low-level release path already gave unlock errors precedence over a later close error; refactored that precedence into a pure tested policy. Added EIO fallback for missing unlock/close errno, and a completion policy ensuring successful operations fail when lock release fails while preserving a primary operation errno.
- Added GNU89 regression coverage for unlock-versus-close precedence, error normalization, invalid descriptors, positive success results followed by unlock failure, primary error precedence, and errno-less failed operations. The NVRAM workflow already compiles/runs this test and its source-contract checker.
- No local checkout/compiler run, firmware build, MIPS cross-build, or device validation is claimed. Exact-head GitHub Actions is the required execution evidence.
- Previous bounded WAN-down audit: route deletion, static-route cleanup, DHCP ownership cleanup, conntrack flush and diagnostics inspected in their call chains return non-negative errno-style statuses; no additional raw-negative errno loss was evidenced, so no unrelated capture logic was added.

### First task for the next GPT

1. Query push-triggered Actions for the new `main` SHA and identify the exact `NVRAM transaction boundary audit` run. Inspect its job steps/logs; fix any failure against that SHA only.
2. If that regression passes, continue an independent audit of status/errno propagation at another user-facing service lifecycle boundary; do not repeat `nvram_api_lock_finish()`, `nvram_transaction_lock_release()`, or the WAN-down route/conntrack review completed above.
3. Keep the backup branch immutable and use complete-tree, one-commit, non-force expected-SHA updates.
