<!-- SESSION-UPDATE-2026-12-11-R8 -->
# 2026-12-11 会话接力更新（R8；当前权威状态）

## Current repository state
- Repository: `Arlene206/padavan-4.4-2`.
- 当前 main HEAD（本次 handoff 修正前）：`345a3b308a92113ce0da7ee3084cb5b52dbe6f62`（`docs(ai): refresh R8 handoff with verified USB and firmware status`）。其父提交 `128bc6cbaea942fadf12dbc32d5c5ad24d08234f` 是已验证的 checker/log-only HEAD；该提交只改 `SESSION_HANDOFF.md` 与 `dev_log.md`，不改变固件生产源码。本次修正再产生一个 docs-only HEAD。
- 冻结备份 `backup/pre-plugin-overhaul-2026-11-14`：`72f4f157a084f8184b9597ca5bf334b8080e5807`；保持不动，禁止推进、重写或 force push。
- 本对话已按启动协议恢复一次、检查 main/backup 并读取接力记录；下一对话勿重复完整启动审计。若 main 已变化，只核对新提交及其父子关系。
- 多文件逻辑切片必须先创建全部 blobs，再创建完整 Git tree 和单个 commit；通过 `force:false` + 精确 `expected_sha` 快进 main。严禁 Contents API 逐文件制造中间状态。

## Active task
### 已完成的源码修复
- `1b629d656bec08d1a346b7ac81be1c6276f48c07`：detached worker 子进程之前忽略 `setsid()` 失败，可能继承 PID 1 的 session/process group 运行。现在 session 建立失败通过 close-on-exec 错误握手返回 errno，并在 exec 前退出；新增注入 EPERM 的 GNU89 回归。
- `48e7892e93b6b8a68a6ee8064537547762bd4124`：USB printer 启动 close-on-exec pipe 遇到硬读错误时，之前只按进程名 rollback，未必能找到尚未 exec 的直接 child。现在对确切 child 执行 SIGKILL 和有界 EINTR wait/reap，再进行后续 daemon-name rollback；覆盖 ESRCH/ECHILD、权限错误、重试上限和真实运行 child。
- `0a20910c26c1a8679eb00ae68a16fc7b1d64652d`：进一步关闭 PID 1 SIGCHLD reaper 竞态。PID 1 的 SIGCHLD handler 会 drain `waitpid(-1, WNOHANG)`；如果先异步 reap USB launcher，之后按旧 PID 发送 SIGKILL 存在 PID 复用风险。launcher 现在在 fork 前保存调用者原 signal mask 并仅阻塞 SIGCHLD；子进程在 exec 前重置自己的 signal mask；父进程直到确认 exec 成功或 reap 精确失败 child 后，才恢复原 mask。增加精确恢复原始 mask（原先 blocked/unblocked）、kill/wait 回调在 SIGCHLD blocked 期间运行等回归。
- `72d0159adcb5731e4532e2c0017183d4a35d2f08` 补充成功 worker 的 session/process-group identity 断言（`getsid(child)==child`、`getpgid(child)==child`）；`d56de8cdaa9d10bd4ab0886b04562e0f928289de` 是中间 PID 1 源码/测试父提交。
- 后续 `d96df496a0d82dbcd67c9b930fc19d9a804c917d`、`67e8f5868b3161e7fb4d2ae49faa3fda7efa5d67`、`f51adafd058e09e6322663b1fb2055d147c08516`、当前 `128bc6c` 都是 checker / 开发日志修正，不改上述生产源码。期间 USB checker 依次暴露三个检查器问题：在空白归一化后的源码里匹配了带空格的 comment/token、把 `body()` 返回值误认为包含函数外层右花括号、最后一个 `return saved_exec_error;` 搜索仍带空格。当前 checker 使用紧凑 token `returnsaved_exec_error;`，并已在 exact-head USB storage workflow 验证通过，不要重做这些修正。

### 当前待处理
- 以上生产修复和本轮 checker 纠正已完成 exact-head Actions 验证，当前没有已确认的失败项。
- 继续 `REFACTOR_ROADMAP.md` 中尚有真实调用链的 P1 RC/service/network/router-state 工作。最近检查过 `init_router()` 首错误聚合、shared `process_inventory_scan_with_ops()` 快照初始化和部分 service start/stop 生命周期，没有发现可复现的新缺陷；不要将这些无缺陷审查重复当成新任务。选一个不同、可用回归证明的 caller/callee 切片再动手，不做猜测性修改。

## Verification boundary
### 当前 main SHA `128bc6cbaea942fadf12dbc32d5c5ad24d08234f`
以下 11 个 exact-head workflows 均 COMPLETED / SUCCESS：
- USB storage hotplug stability #48719398444（含 USB printer exec-pipe bounded I/O regression step #53）。
- AI handoff documentation #48719398504。
- XY-C1 workflow #48719398449：workflow COMPLETED / SUCCESS，但该提交未改生产输入，Build XY-C1、TRX verification、artifact upload 均 SKIPPED；这不是新的固件 L3。
- HTTPD security #48719398408。
- MiniUPnP config parser #48719398409、UDP receive #48719398473、SSDP header #48719398471、NFQUEUE framing #48719398454、text/lease #48719398395、select bounds #48719398579。
- 802.1x event-loop/descriptor/RADIUS #48719398384。
USB storage #48719398444 与 AI handoff #48719398504 已在本 SHA 验证成功，之前 checker 边界错误已关闭。

### 生产源码 SHA `0a20910c26c1a8679eb00ae68a16fc7b1d64652d`
- Process inventory/lifecycle fail-closed #48717985905：COMPLETED / SUCCESS。
- XY-C1 Firmware Validation #48717985965：COMPLETED / SUCCESS；Build XY-C1、TRX verification、artifact upload 均 SUCCESS。Artifact #16489023892，文件 `TurBoTse-XY-C1-4.4-mipsel-linux-musl-20261211.trx`，13,047,623 bytes；artifact ZIP 13,000,824 bytes，SHA-256 `bd44c36332dbd96924793aa2a45343ac9b5382ff525791b35edda38216accf28`；TRX 内容 SHA-256 `25e5a2124e6796b3c238ba7d05990cff3ed58afe1cd5615fdb0acb0cba6042be`。ZIP CRC test completed with no errors.
- 因此 L3 VERIFIED 只适用于生产源码 SHA `0a20910...`。其后 `d96df4` / `67e8f5` / `f51ada` / `128bc6` 为 checker/log-only，不改变固件生产输入。
- 早期 detached-exec production SHA `1b629d6...` 的 process lifecycle #48716317773 和 process inventory #48716317814 均 PASS。
- 实机路由器/物理设备 L4 没有执行，仍 NOT VERIFIED；CI 和 TRX artifact 不替代硬件验证。

## Exact first action for the next GPT
1. 获取当前 live main 和 exact-head Actions。上一文档 SHA `345a3b308a92113ce0da7ee3084cb5b52dbe6f62` 的 AI handoff #48719835410 FAILED：重写后 handoff 缺少验证器要求的精确标记 `Mandatory handoff checkpoint` 与 `The checkpoint is mandatory; a document edit is conditional.`。本次修正已补齐，但修正后新 SHA 的 AI handoff 结果尚待确认。该 345 SHA 上的其它 802.1x/MiniUPnP workflows 当时 QUEUED/IN_PROGRESS，必须检查最终结论。
2. 从 `REFACTOR_ROADMAP.md` P1 中选一个不同、未被上述切片覆盖且有明确调用者/副作用的 RC service 或 network/router-state 路径；先追踪整个调用链与回滚，再仅在能定义确定性回归时实施修复。不要重复 USB printer SIGCHLD、detached session、networkmap 或已通过的旧切片。
3. 源码改动配套 GNU89/ASan/UBSan 回归和生产源码顺序合约，完成逻辑切片后一次性 tree/commit，expected-SHA 非强制快进 main，再核对 exact-SHA Actions；PENDING 时继续独立任务，FAIL 时读取日志并修复。
4. 上下文结束前更新此文件，记录真实 SHA、测试和 CI，不虚报 L3/L4。

# Cross-session execution mandate
每个对话是同一持续开发者的下一段工作时间。少做重复摘要，多做已验证的源码修复。清晰缺陷必须实现、测试、原子提交并检查对应 SHA；不得只写计划、不得等待 PENDING、不得询问用户下一步、不得 force push。每个逻辑切片必须形成 one atomic main commit；Before context exhaustion，必须留下准确接力并记录测试/CI事实。

## Mandatory handoff checkpoint
Mandatory handoff checkpoint
The checkpoint is mandatory; a document edit is conditional.
Every session MUST inspect the live repository state and compare it with this handoff before ending. Relevant exact-head Actions changing from PENDING to PASS/FAIL are checkpoint information. If all checkpoint facts and the first action are already accurate, explicitly conclude the check with no file change and no commit; do not create a no-op commit. PENDING is not a gate on independent work.

## Historical record
- R7 及更早接力正文保存在 Git 历史中；旧 handoff shard 索引仍由 `docs/handoffs/INDEX.md` 管理。此根文件只保留当前权威状态，避免重复堆叠旧章节和超过 64 KiB 限制。
- 详细连续开发记录仍在 `dev_log.md`；roadmap 的模块状态矩阵与 P1 队列仍以 `REFACTOR_ROADMAP.md` 为准。
