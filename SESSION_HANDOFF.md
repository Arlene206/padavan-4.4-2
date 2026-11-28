# Session Handoff

## 2026-11-29 — LAN DHCP malformed optional-option recovery

- 仓库 `Arlene206/padavan-4.4-2`，只在 `main` 开发。本次修复父 SHA：`5392b2c6fdeaf23d52b79579f5fbca4dbfad6db5`；结果为 THIS COMMIT。
- 冻结备份 `backup/pre-plugin-overhaul-2026-11-14` 保持 `72f4f157a084f8184b9597ca5bf334b8080e5807`，本轮未触碰。
- 确认缺陷：`udhcpc_lan_bound()` 把 malformed DNS/WINS/domain 变成空字符串并发布，擦除上一有效 lease 的 resolver/domain/WINS 值；共享 `dhcp_lease_optional_value_select()` 有正确策略，但 LAN 回调未使用。
- 本提交为三个字段增加新值和快照旧值的语法验证。缺失/合法空 option 仍是 withdrawal；畸形非空值回退到经验证的 last-known-good；旧值若损坏则清空。添加 GNU89 policy 回归和 checker 对三个生产 callsite 的契约断言。
- 本环境没有本地 checkout，未声称本地编译。WAN DHCP callback workflow 应编译运行新回归；`net_lan.c` 同时是 XY-C1 固件输入，需 exact-SHA Build/TRX/artifact 才能判断 L3。L4 实机验证 NOT VERIFIED。

## Current repository state

- 父 SHA `5392b2c6fdeaf23d52b79579f5fbca4dbfad6db5`，树 `b7cfce9c971deb829ef74658496cae3647e53178`；新提交结果 THIS COMMIT，恢复时从 live main 解析。
- Process workflow 对 `05d2e7b` 的 run `#46193719836` FAIL，原因是旧 checker 断言旧的 step label；当前 main 已将该检查改成核验实际执行命令，随后 exact SHA `5392b2c` 的 run `#46193887367` 当时仍 IN_PROGRESS。不要将旧 FAIL 套用于更新后的 checker，也不能提前声称 PASS。
- 上一父 SHA `8327215f` 的 WAN DHCP callback `#46193567505`、AI handoff `#46193567499`、HTTPD `#46193567472`、GPIO `#46193567518`、DNS Forwarder `#46193567516`、NVRAM `#46193567498` 均 SUCCESS；XY-C1 `#46193567475` 最后观察 IN_PROGRESS。它们都不是本提交的 exact-SHA 结果。
- 旧 XY-C1 `#46192972688`（`e373a443`）最后观察仍 IN_PROGRESS；不得将旧 SHA 结果移用到新提交。

## Active task

- 首先检查本提交 exact-SHA WAN DHCP callback、AI handoff 和 XY-C1 Actions。新 policy regression 必须实际执行；XY-C1 Build、TRX verification、artifact upload 三步都 SUCCESS 才可记为 L3。
- 若 Actions FAIL，读首个因果 job log 并修复；PENDING 时继续独立工程。完成本切片验证后，不重复 LAN option 检查。
- 后续完成 legacy PR #1 未合并工作保留审查（只 inventory/port 漏项到 main，不在 PR 分支开发）；然后推进 roadmap 中尚未审计的 P1/P2 稳定性问题，优先考虑 RAETH DMA/RX。

## Verification boundary

- L1：源码调用语义已修复 malformed optional option 擦除旧值的问题，同时保留 withdrawal 与 corrupt-old-value fail-closed 规则。
- L2：新 GNU89 回归和源契约已纳入提交；本地未运行，exact-SHA Actions 待确认。
- L3：新提交触碰 XY-C1 固件输入，Build/TRX/artifact 尚待 exact-SHA 结果。
- L4：physical-router LAN DHCP renewal/resolver 行为 NOT VERIFIED。

## Exact first action for the next GPT

1. Inspect exact-head Actions for this handoff commit and verify the WAN DHCP and AI handoff corrections. The WAN regression passed on `6b2c218`; AI handoff failed only because the required wording was missing. The XY-C1 run `#46194202225` on `6b2c218` was IN_PROGRESS at last observation; claim L3 only after Build, TRX and artifact upload all pass on one SHA.
2. PR #1 preservation inventory is complete: all non-document implementation/test/workflow/checker paths are present on main; the two Makefiles are identical and main's other copies contain subsequent hardening. Do not port stale PR documentation or reopen its closed branch.
3. Continue the unreviewed RAETH DMA/RX driver stability investigation. Fetch the exact driver and roadmap priorities, identify a concrete descriptor/ring ownership defect before editing, then add a focused regression. Keep backup `backup/pre-plugin-overhaul-2026-11-14` unchanged; each multi-file task is one complete tree and one atomic main commit with `force:false`/`expected_sha`.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.

Before ending, compare this checkpoint with live refs and exact-head Actions; update only when active task, source baseline, validation or blocker materially changes.

## Cross-session execution mandate

- Every multi-file logical task must land as one atomic main commit: create all blobs and one complete tree, commit once, then update main with non-forced expected-SHA compare-and-swap. Recover once, then implement. PASS continues; FAIL requires causal diagnosis and repair; PENDING permits independent work without waiting.
- Never fabricate tests, commits, Actions, firmware artifacts, target builds or physical-device checks.
