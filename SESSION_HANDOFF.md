# Session Handoff

## 2026-11-28 — USB storage/hotplug 安全切片接力

- 当前仓库：`Arlene206/padavan-4.4-2`，分支 `main`，本次文档提交之前的 HEAD：`e373a443bdbf2d283cd8622f2af7fe5829d4f859`。
- 冻结备份 `backup/pre-plugin-overhaul-2026-11-14`：`72f4f157a084f8184b9597ca5bf334b8080e5807`，保持只读、未修改。
- 本轮围绕 USB storage/hotplug 完成了多个小步修复：SD/MMC remove 仅对精确 whole-disk 名称触发全局 eject；SCSI 派生磁盘名校验拒绝畸形节点；所有八个 USB/storage mdev action 调用点只接受精确 `add`/`remove`，未知 action 在副作用前拒绝；automount 挂载点只允许 /media 下单层子目录、拒绝符号链接并使用 0700 权限；FAT/NTFS/ext fsck 日志改用随机临时文件与私有权限发布，避免 /tmp 可预测文件名符号链接攻击；PID 1 执行 mdev 扫描前将 /media tmpfs 固定为 0755，阻止普通用户预建 mountpoint。
- 主要原子提交：`d527dd234743d5dfe7a7dce9361db8af71ed386f`（精确 whole-disk eject）；`9a699d836bd8ad4c1a6fc15f8681a7b6cabf5f19`（拒绝畸形 SCSI base identity）；`b8d38e56b9accdc87855252e374dd55a313563bc`（私有 mountpoint）；`41070ade5d22ef5979f5c2068e2100067d0a9ee9`（修正 umask 测试假设）；`40f2a7f2abd01106781441dc2c651b16f42611ec`（fsck 私有日志）；`c36d560190e842829557c929cf64b8163be4c35a`（严格 mdev action parser）；`f9ea52b3a58b37899b1536c92a633c84bdd05d6b`（补齐策略头文件 include 与 workflow filter）；`817b3aa23436473cfeec1cfcba20aed810563842`（更新 modem action source contract）；`beecbd8e11db4bacd437f81294a87e7c56ea5861`（modem workflow 追踪共享策略）；`9d25d83a4fbe8de701ac3228fbd0ab6fc2368148`（storage checker action 顺序）；并包含并行 main 更新 `1f4e567c42faaa0a520c0b6fb6b8f679c3ef36ac`（修正 safe-remove checker）；`3693c17b6b0826ee80a155cac20e1bc180eed17e`（/media 根权限）；`e373a443bdbf2d283cd8622f2af7fe5829d4f859`（XY-C1 workflow 增加 hotplug action policy 构建触发路径）。
- 期间未修改冻结备份，没有 force push；每个多文件切片均通过完整 Git tree 与单次 commit，使用 `force:false` + `expected_sha` 更新 main。并行出现的 `1f4e567c` 已保留，没有覆盖其提交。

## Current repository state

- 文档检查前 main HEAD：`e373a443bdbf2d283cd8622f2af7fe5829d4f859`；其父提交 `3693c17b6b0826ee80a155cac20e1bc180eed17e` 包含本轮 production source 改动。最新提交 `e373a443` 只更新 XY-C1 workflow 路径过滤，令新增的 `hotplug_action_policy.h` 变化也触发固件构建。
- 冻结备份分支：`backup/pre-plugin-overhaul-2026-11-14` = `72f4f157a084f8184b9597ca5bf334b8080e5807`，未改动。
- 本轮 docs commit 之前工作树未发现本地未提交状态；所有写入直接走 Git object/tree/ref API。

## Active task

- USB storage/hotplug 稳定性切片已落地，CI 的 exact-source storage、Process、HTTPD、WebDAV 与 inventory 检查均已通过（详见下面的 SHA/Actions）。
- 当前唯一未完成验证为 XY-C1 target build。最新 exact-main run `#46192972688` 对应 SHA `e373a443bdbf2d283cd8622f2af7fe5829d4f859`，状态为 IN_PROGRESS；Build XY-C1 仍在执行，TRX 与 artifact 尚未确认。不得把早前仅跑 host-only checks 或跳过 build 的 workflow 记作 L3。
- 独立后续方向：继续检查 LAN DHCP leasefail/live-transition 边界（roadmap 中仍标记 PARTIAL），或 RAETH DMA/RX 的 exact-SHA target 状态；对每一个新问题先追踪真实调用语义，再补最小回归测试，不做推测性修改。

## Exact-head Actions checkpoint

- 生产源码 SHA `3693c17b6b0826ee80a155cac20e1bc180eed17e`：
  - USB storage hotplug `#46192825342`: SUCCESS。
  - Process inventory/lifecycle fail-closed `#46192825367`: SUCCESS。
  - AliyunDrive WebDAV lifecycle `#46192825349`: SUCCESS。
  - HTTPD authentication/security `#46192825322`: SUCCESS。
  - Process lifecycle inventory `#46192825353`: SUCCESS。
  - XY-C1 `#46192825335`: IN_PROGRESS at last query; Build step still running; TRX/artifact pending.
- 当前 main SHA `e373a443bdbf2d283cd8622f2af7fe5829d4f859`（workflow-only 子提交）：
  - AI handoff documentation contract `#46192972684`: SUCCESS。
  - Process inventory/lifecycle fail-closed `#46192972690`: SUCCESS。
  - XY-C1 `#46192972688`: IN_PROGRESS; Build pending, TRX/artifact pending.
- 严格 action parser 对应的 USB modem WDM/NDIS workflow `#46192485845` 在 SHA `beecbd8e11db4bacd437f81294a87e7c56ea5861` PASS；不能将该结果误标为当前 SHA 的 exact-head 结果。
- 旧 SHA 上已修复的 checker-only 失败/取消不代表当前状态；优先看当前 SHA 的工作流。

## Verification boundary

- L1: exact SD/MMC whole-disk eject grammar、SCSI 派生名称检查、严格 add/remove action parser、私有 automount mountpoint、私有 fsck 日志及 /media root mode hardening 已进入 main。
- L2: source-specific regression 与 exact-source storage/Process/HTTPD/WebDAV/inventory Actions 在 SHA `3693c17b` PASS；当前 main 的 AI handoff 与 Process workflow PASS。
- L3: XY-C1 Build/TRX/artifact 尚未确认。最新 run `#46192972688` 是当前 main 的 exact SHA；旧 run `#46192611240` 中构建与 TRX/artifact 步骤被 SKIPPED，不能算产品构建通过。
- L4: 真实路由器 USB 热插拔、外接盘故障注入、QMI/NDIS 实体 modem 以及其他硬件行为均 NOT VERIFIED。没有声称做过物理设备验证。

## Exact first action for the next GPT

1. 查询当前 main 与备份分支 refs，随后检查 XY-C1 run `#46192972688`（SHA `e373a443bdbf2d283cd8622f2af7fe5829d4f859`）。若仍 PENDING/IN_PROGRESS，不要等待，继续独立任务；若 FAIL，读取 job log 并修复根因；若 PASS，必须确认 Build XY-C1、TRX verification、artifact upload 三步均 SUCCESS，记录 artifact id。
2. 若构建仍在排队/执行，继续 LAN DHCP leasefail/live-transition 源码路径与测试，优先检查回调失败、lease expiry 及状态回滚边界；不重复本轮已通过的存储审计。
3. 以 Git tree + 单次 commit 更新源码或文档；每次写 ref 前重读 main 并用 `expected_sha`、`force:false`。

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Before ending, inspect live refs, current main, exact-head Actions, verification limits and the first action. If the handoff facts are still accurate, do not create a no-op commit.

## Cross-session execution mandate

Before context exhaustion, finish the current bounded source slice, commit atomically, inspect Actions for that exact SHA, and leave the next GPT an accurate first action.

- The mandatory execution rule is one atomic main commit per logical task: create all blobs, one complete Git tree and one commit, then update main with force:false and the expected parent SHA. Always provide base_tree_sha; preserve executable file modes.
- PASS continues; FAIL requires causal diagnosis and repair; PENDING permits independent work without waiting.
- Never fabricate tests, commits, Build/TRX/artifact results or physical-device checks. L4 remains NOT VERIFIED.
