# Cross-session execution mandate

## Current repository state

- 开发分支：`main`。当前源码验证基线：`66b14a7a2e04db4ec0284f015ea0f5323e3a9cfc`（`fix(rc): recover protected AP listeners after boot mode read failure`）。本文件只作必要的验证/接力更新，不追逐 docs-only SHA。
- 冻结备份：`backup/pre-plugin-overhaul-2026-11-14` = `72f4f157a084f8184b9597ca5bf334b8080e5807`；只读，绝不修改。
- 最近源码切片：启动时 boot AP/router NVRAM mode read 失败会采用 AP-safe 启动并完成 listener containment。旧 runtime reconcile 仍因 boot read error 提前返回，live mode 恢复为 AP 后 runtime state 永远停留 UNVERIFIED，本地受保护管理 listener 无法恢复。现允许 pre-dispatch reconcile；所有 protected/remote/UPnP listener groups 均 containment 成功后，verified AP -> AP_CONTAINED，unknown -> UNKNOWN_CONTAINED，router 只有在原 runtime grant 允许时才授权，否则 ROUTER_DENIED。失败 containment/无效 mode 仍为 UNVERIFIED；VPN/UPnP 保持 fail-closed。
- 源码提交改动：`services.c`、`firewall_startup_policy.h`、对应 GNU89 regression、`firewall-startup-stability.yml` source contract，并在当时的提交中更新了 dev_log/roadmap/handoff。

## Active task

- 先处理 SHA `66b14a7a...` 上 AI handoff docs contract 的硬限制失败。旧的重复 checkpoint 已从活跃 handoff 移除；以前版本由正常 Git 历史保存，既有 `docs/handoffs` 归档保持不变，不新建快照。原失败唯一原因是 root handoff 超过 64 KiB（runner 报 67,518 bytes），不是源码或归档完整性失败。
- 已检查 `init_router()` 与 `start_services_once()`（约 642 行）：service starts 纳入 first-error 聚合；LAN-bound 服务有 bridge readiness gate；802.1X rollback failure 阻断后续服务；protected/remote/UPnP listeners 启动前完成 containment。此范围未发现可证明的 status 漏记缺陷，不要重复整段审计。
- DNSMasq/WINS/VLMCSD restart、Samba/NMB、DHCP option 44 / KMS refresh 调用链刚复核，未发现新的确定性遗漏。下一工程方向：继续 P1 RC/service lifecycle，围绕具体 restart/rollback caller-callee 找可复现缺陷后再改源码和测试。

## Verification boundary

源码基线 `66b14a7a...` 的 exact-head push Actions：
- PASS：Firewall Startup Stability（run `53132817780`，含新增 GNU89 policy regression）、Process lifecycle inventory（`53132817862`）、AP/router checked consumers（`53132817401`）、workflow size guard（`53132817299`）、Telnetd lifecycle（`53132817139`），以及多个 daemon/network regression。
- FAIL：AI handoff documentation contract（`53132817115`），失败步骤唯一原因是 `SESSION_HANDOFF.md` 67,518 bytes > 65,536 hard limit；本 docs-only 修复将 root handoff 恢复为单一活跃 checkpoint。必须核对新 docs commit 的 exact-SHA AI workflow。
- PENDING（最近查询仍为 in_progress）：Wireless DBDC production cross-build `53132817200`、XY-C1 Firmware Validation `53132817834`、USB storage hotplug `53132817132`、NVRAM transaction boundary audit `53132817893`。只有同一 SHA 的 run 完成后才记录结论。XY-C1 的最终 build/TRX/artifact 步骤决定固件 L3 是否完成。
- 当前无可用的本地仓库 checkout/交叉编译器/路由器。没有声称本地编译、硬件 L4 或安装验证。

## Exact first action for the next GPT

1. 获取 live main，确认本 docs-only commit 已落地；查它的 exact-head push AI handoff documentation contract。若 FAIL，读取完整失败 job log 并修正真正原因。
2. 继续核对上述四个旧 SHA `66b14a7a...` pending runs；不要把它们误写成新 docs SHA 的检查，也不要等待 CI 才做独立代码工作。
3. 回到 P1 service lifecycle / RC restart rollback。优先小范围 caller-callee 追踪，添加有意义回归；修改源码 -> 测试 -> 单个原子 main commit -> 检查对应 SHA Actions。若无确定缺陷，继续下一个优先级，不制造虚假修复。

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. 每次结束前核对 live main、源码基线、exact-head Actions、验证边界和下一项。If it remains accurate, leave it untouched. 不因 docs-only commit 追逐 SHA，不重复提交空变更。

## Continuous execution rules

- 仅在 `main` 开发。一个逻辑任务使用 one atomic main commit：先完整创建所有 blobs 和一个 tree，再创建单一 commit，以 expected SHA + non-forced ref update 推进；禁止逐文件半成品提交及 force push。
- PENDING 不阻塞独立任务；FAIL 先读日志、查因、修复。绝不虚报测试、提交、构建或硬件结果。
- Before context exhaustion，完成安全切片、验证、提交，并准确记录第一项下一步。不要询问用户下一步，不要求重复授权。
- 既有 handoff 历史从 Git history 取回；既有 handoff/roadmap archive 只读。不要为日常更新创建新快照。
