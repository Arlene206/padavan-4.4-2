# SESSION HANDOFF — 2026-12-25

## Latest checkpoint — Correct GPIO signal regression path filters

- Source/test fix `c9a0022a8e2a520d911d1cf0b2ae558c4d3f574c` checks `sigemptyset()` and both `sigaction()` results before calling `daemon()`, and returns failure without daemonizing if signal setup fails.
- Follow-up review found the signal tests live in existing `gpio_btn_daemon_policy.c`, not a separate `gpio_btn_signal_policy.c`; the first workflow edit incorrectly listed a nonexistent test path and duplicated compilation. THIS COMMIT removes the invalid path from static and event filters and keeps one compile/run step for the combined regression.
- Exact Actions for `c9a0022a...` at last poll: GPIO button lifecycle `51714187784`, AI handoff `51714187814`, XY-C1 `51714187761`, Process inventory `51714187742` were IN_PROGRESS. This correction's own exact-SHA Actions remain pending.

# Cross-session execution mandate

Continue autonomous work across ChatGPT conversations. Preserve main's live advancement, use Git data APIs to create complete blobs, one tree, one commit, and update main using non-forced compare-and-swap. Never modify the frozen backup branch. Make one atomic main commit for each logical code or validation fix. Before context exhaustion, finish a safe slice, validate it, and leave an accurate next action.

## Current repository state

- Main source/test commit: `c9a0022a8e2a520d911d1cf0b2ae558c4d3f574c`; THIS COMMIT is its direct checker/workflow/docs correction child.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains read-only at `72f4f157a084f8184b9597ca5bf334b8080e5807`. Never update or force-push it.
- Startup protocol was restored once in this ongoing workflow. Re-fetch main and backup each session, but do not repeat already completed audits.
- Every logical change uses one complete Git tree and one commit, published through `update_ref(force=false, expected_sha=<live main>)`.

## Active task

1. Fetch exact push-event Actions for THIS COMMIT. Verify the GPIO button lifecycle checker and combined daemon/signal policy binary pass; inspect exact job logs before changing anything if a step fails.
2. Reconcile the exact runs on source commit `c9a0022a...`: GPIO `51714187784`, AI handoff `51714187814`, XY-C1 `51714187761`, Process inventory `51714187742`. Record the final status without attributing the build to a later descendant.
3. After exact-head validation, continue a distinct caller-backed P1 router/service issue. Do not reopen the completed PID-file, DHCP lease, L2TP, or wireless rollback audits without new evidence.

## Verification boundary

- Parent main `baa3be14991280c60cfd920e94ce668b3f0f37ca`: Process lifecycle `51713247085` PASS, VPN lifecycle `51713247124` PASS, AI handoff `51713247245` PASS.
- PID-file production SHA `4e7d03a21853f6e89ea2bd8856ec332e56fe558d`: XY-C1 `51712656122` completed SUCCESS with Build, TRX verification and artifact upload PASS on that exact SHA (host firmware L3 only; physical L4 remains unverified).
- GPIO source/test commit `c9a0022a...`: signal setup fix committed; its event paths initially included a nonexistent test path and duplicate compile, corrected here. Exact GPIO/AI/XY/Process run statuses listed above were IN_PROGRESS at last poll.
- No physical-router L4 or direct hardware test is claimed.

## Exact first action for the next GPT

1. Re-fetch live `main` and the frozen backup; do not modify the backup.
2. Resolve THIS COMMIT and inspect exact-SHA Actions, especially the GPIO button lifecycle workflow. Confirm the combined existing test executable runs the new signal failure-path cases and the checker no longer expects an absent file.
3. Continue a separate caller-backed P1 source fix after exact validation; preserve rotator progress and use atomic commits with non-forced expected-SHA updates.

## Mandatory handoff checkpoint

Mandatory handoff checkpoint: Every session MUST inspect the live repository state, main and frozen backup refs, relevant exact-head Actions, and the accuracy of this handoff before ending. The checkpoint is mandatory; a document edit is conditional. When a relevant exact-head Action changes from PENDING to PASS or FAIL, update the active task and verification boundary if that change affects the next action. If all checkpoint facts and the first action remain accurate, explicitly conclude the check with no file change and no commit.


## 2026-12-24 session checkpoint — Optware daemon lifecycle

本节是下一次对话的直接恢复点。启动协议已经执行；不要重复审计 main/backup 或重做已完成的工作。先刷新 main HEAD 和本节记录的 Actions，再继续第一项任务。

- 本节提交前 main：`bfcdc60de43c1bf9fecc4c9145c3757c8bd7cf32`
- 备份分支 `backup/pre-plugin-overhaul-2026-11-14`：`72f4f157a084f8184b9597ca5bf334b8080e5807`（未修改）
- 最近提交：
- `bfcdc60de43c` docs: refresh Optware lifecycle handoff
- `61e3d4de8364` test(optware): assert descriptor close on daemon exec
- `51fc1f65c07e` test(optware): inspect the current shell fd table
- `b6b432470537` test(daemons): align lifecycle contracts and lock fixtures
- `c77bbabe98c0` test(daemons): exclude launcher argument validation from fixtures
- `277c70585886` test(optware): align daemon lifecycle source contracts
- `ef7a401c5f04` test(storage): exclude daemon argument validation from sourced fixtures
- `31a4c4911e98` fix(optware): pass lifecycle lock to managed S/K daemon hooks

### 本轮已实施
- 修复 MiniUPnP 重启顺序：在停止运行中的守护进程之前，先检查启用配置、进程清单、完整 LAN 身份以及实时接口/地址；增加 preflight policy 和 C 回归测试。
- 修复 IPTV/IGMP/UDPXY/XUPNPD 重启顺序：先确认新 bridge/config readiness，再停止旧代理；增加回调策略及回归测试。
- Aria2 和 Transmission 的 start/stop/reload/restart/status 已接入共享 `/tmp/optware-lifecycle.lock`。直接调用非阻塞获取锁；竞争/锁不可用以 UNKNOWN（2）返回，不等待，避免和 storage.lock 形成反向死锁。
- daemon 长驻子进程通过 `9>&-` 关闭继承的 fd 9；restart 不再在 stop 失败时直接 exit，而是记录状态并统一释放生命周期锁。
- Optware hook runner 仅将 fd 9 传给显式标记的 hook 及受管的 `S??aria2`、`S??transmission`、`K95aria2`、`K95transmission`；其他 hook 仍关闭 fd 9。
- 扩展 `optware_lifecycle_lock.sh` 测试：直接 service lock、父锁继承/所有权、S95/K95 hook、普通 hook fd 隔离和竞争快速失败。修正了此前错误的 `/proc/$/fd/9` 测试路径。
- 新增/更新 Aria2、Transmission 静态 checker 与 Actions workflow，挂接共享 lock helper 和 shell regression。

### 当前 main SHA 的相关 Actions
- 当前 main SHA 没有返回 push Actions run；不把祖先 SHA 的结果算作当前验证。

### 验证边界
尚未在真实 Padavan 路由器上执行实际 daemon start/stop、mount/unmount 或热拔压力测试。没有出现在本节当前 SHA Actions 结果中的测试，不得记为 PASS。祖先 commit 上的成功结果不等于当前 main 已验证。

### 下一任务
1. 先读取当前 main SHA 上 Aria2 / Transmission 两条 Actions 的实际 job/log；优先修复当前 SHA 的失败。重点检查 checker 是否定位到真实的 `start-stop-daemon` 命令（不能从前面的 file-ops wrapper 开始切片），以及 Transmission status 分支断言是否匹配新的锁保护 dispatcher。
2. 给两个真实 controller 加隔离式 shell 行为测试（fake PATH、临时锁文件）：争锁时返回 2；stop 失败后释放自身 fd 9；daemon 子进程不会继承 fd 9；继承父锁的 S/K hook 不会错误释放父锁。静态字符串断言不能代替这些行为测试。
3. 复核 Optware storage lifecycle 锁顺序与所有 `S??aria2` / `S??transmission` / `K95aria2` / `K95transmission` 调用链，确认没有其他直接调用绕过同一锁或把 fd 9 泄漏给长驻进程。

交接结束。下一位开发者从第 1 项开始，不要重新启动项目审计。
