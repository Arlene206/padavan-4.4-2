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

本节记录本轮新工作，作为下一对话的首个恢复点。不要重做已完成的启动审计；先读取本节并直接继续第一项任务。

- 本节提交前 main: `61e3d4de8364400245512593462deea5589037e7`
- 备份分支 `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`（本轮未改动）
- 最近主线提交：
- `61e3d4de8364` test(optware): assert descriptor close on daemon exec
- `51fc1f65c07e` test(optware): inspect the current shell fd table
- `b6b432470537` test(daemons): align lifecycle contracts and lock fixtures
- `c77bbabe98c0` test(daemons): exclude launcher argument validation from fixtures
- `277c70585886` test(optware): align daemon lifecycle source contracts
- `ef7a401c5f04` test(storage): exclude daemon argument validation from sourced fixtures
- `31a4c4911e98` fix(optware): pass lifecycle lock to managed S/K daemon hooks
- `f54cc41577f5` fix(optware): inspect inherited descriptors in current shell

### 本轮实现
- 为 `aria.sh` 与 `transmission.sh` 的 start/stop/reload/restart/status 统一接入 `/tmp/optware-lifecycle.lock`；直接调用使用非阻塞锁，冲突/锁不可用返回 UNKNOWN（2），避免 storage.lock 与 lifecycle lock 反向等待。
- 受管的 `S??aria2`、`S??transmission`、`K95aria2`、`K95transmission` hook 可继承父 hook 的 fd 9；未标记且不在白名单内的 hook 仍关闭 fd 9。
- daemon 启动命令关闭继承的 fd 9，避免常驻进程意外持有生命周期锁；restart 路径捕获 stop 状态，确保退出前释放锁。
- 扩展 `optware_lifecycle_lock.sh` 回归测试，覆盖直接服务锁、继承锁所有权、S95/K95 hook 转发、普通 hook fd 关闭及锁竞争快速失败；修正普通 hook 的 /proc fd 检查路径。
- Aria2/Transmission 静态检查和 Actions workflow 已加入共享 helper/test 的验证；push 与 pull_request 都应追踪 helper 和 regression test。

### 当前 HEAD 的 Actions 状态（只针对上述提交前 SHA）
- No push Actions run was returned for this exact main SHA.

### 验证边界
本轮没有在目标路由器上执行实际 daemon start/stop 或存储热拔；任何未出现在上述当前 SHA Actions 结果中的测试均不得标记为 PASS。祖先提交的 USB/UPnP/IPTV PASS 不代表当前 HEAD 已 PASS。

### 下一项任务（从这里直接开始）
1. 查询当前 main 的最新 SHA 和该 SHA 的 Aria2 / Transmission Actions；遇到失败先读 job log，修复精确失败的 checker 或 shell 回归，不要重做已完成的 branch 启动审计。
2. 在实际 Aria2/Transmission controller 上补充隔离式 shell 回归（fake PATH / 临时锁文件），验证 lock contention 返回 2、stop failure 后 fd 9 被释放、daemon 子进程不继承 fd 9；现有静态 checker 不能替代行为测试。
3. 独立核查 storage lifecycle 的锁顺序与 S/K hook 调用链；确认 `optware_lifecycle_run_service` 只向受管 hook 传递锁描述符，且 `aria.sh` / `transmission.sh` 不会因嵌套调用错误释放父锁。

交接结束。下一位开发者应先刷新 HEAD 和 Actions，再从上面第一项继续。
