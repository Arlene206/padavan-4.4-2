<!-- SESSION-UPDATE-2026-12-11-R6 -->
## 2026-12-11 会话接力更新（R6；高于 R5）

### 分支和 SHA
- 当前 main 文档提交父提交 / 源码测试 HEAD：`cd2fba1011466228747e4a3df15c39bff19b11a6`（`fix(networkmap): retry refresh after daemon exit race`）。
- 本次接力更新只改 `SESSION_HANDOFF.md` 与 `dev_log.md`；提交后 main 会有一个新的文档 HEAD，源码 HEAD 仍为 `cd2fba1011466228747e4a3df15c39bff19b11a6`。
- 冻结备份 `backup/pre-plugin-overhaul-2026-11-14` 已再次确认仍为 `72f4f157a084f8184b9597ca5bf334b8080e5807`。不要推进、重写或 force push。
- 启动协议在本对话已执行一次，不要重复完整启动审计。继续使用完整 Git tree + 单 commit + `force:false` + 精确 `expected_sha`。

### 本对话新增源码修复
- `cd2fba1011466228747e4a3df15c39bff19b11a6` — `fix(networkmap): retry refresh after daemon exit race`。
- 修复前：networkmap restart 在初始扫描后，如所有 PID generation 均在身份复核时消失，或对所有候选发送 `SIGUSR1` 均遇到 `ESRCH`，signal helper 仍返回 success；结果是“没有任何 daemon 收到刷新信号”却向调用者报告刷新成功。
- 修复后：helper 只有真正至少发送成功一次才返回 success；零信号发送会以 `ESRCH` 返回。持有 lifecycle lock 的 restart 在 ESRCH 后最多重新扫描 3 次；确认 ABSENT 时走已有 checked start 路径，RUNNING 时重新做 PID/start-time identity-bound signal，UNKNOWN 或其它错误 fail closed，持续 generation churn 以 `EAGAIN` 返回。
- 回归覆盖全 ABSENT、全信号 ESRCH、混合 ESRCH + 至少一个真实成功信号。变更文件：`networkmap_daemon_policy.h`、其测试、`services.c`、`check_networkmap_signals.py`、`dev_log.md`。

### 精确 SHA Actions（源码 SHA cd2fba1）
- Networkmap signal lifecycle #48711590364：COMPLETED / SUCCESS。具体步骤包括 GNU89 signal deferral、identity-bound refresh、lifecycle lock、ARP/packet/atomic PID/lease/socket/http regressions 和 source-contract checker，均 SUCCESS。
- Process inventory/lifecycle #48711590795：COMPLETED / SUCCESS。
- NVRAM transaction boundary #48711590857：COMPLETED / SUCCESS；本次 exact-head 的 NVRAM node permission、lock/contension/crash release、checked integer parsing、raw-userland/kernel boundary audit 均 SUCCESS。
- AP/router mode checked-consumer #48711590408：COMPLETED / SUCCESS。
- AI handoff documentation contract #48711590534：COMPLETED / SUCCESS。
- XY-C1 Firmware Validation #48711590743：最后检查仍为 IN_PROGRESS，job `149735957639` 卡在/运行于 `Build XY-C1`；此前生产输入探测和 802.1x callback declaration checks 均 SUCCESS，`Verify TRX output` 与 artifact upload 仍 PENDING。曾尝试读取正在运行 job logs，但 GitHub artifact log endpoint 返回 BlobNotFound；因此不推断 build 失败或成功。必须继续检查最终 run conclusion、TRX 校验和 artifact 存在性，未完成前不得写固件 PASS。
- 这些 run 的 head SHA 都精确指向 `cd2fba1011466228747e4a3df15c39bff19b11a6`，不是文档更新后的新 SHA。
- 实机路由器 L4 仍未做，CI 不替代真实设备验证。

### 已审查但未提交的候选
- 继续检查了 WAN teardown、`stop_wan_locked()` 和 `full_restart_wan_with_start_status()`。这些路径有不少 checked NVRAM reads、callback identity fencing、error aggregation、route snapshot ownership 和 fail-closed rollback。对“协议读取失败时按静态路径进行 best-effort route cleanup”的候选，没有证据证明会删除不属于该 WAN 的路由；未做猜测性修改。
- WAN classless-route/route ownership、APCLI/WDS/DBDC rollback、PID-1 startup、NVRAM compaction 等已覆盖事项不要重复审计，除非 CI 失败或出现新的具体反例。
- Networkmap 修复的 exact-head Actions 已通过，不要重复同一问题或同一套测试。

### 下个 GPT 第一项任务
1. 立即重查 XY-C1 run #48711590743。若已结束，检查 job `149735957639` 的结论；若成功，确认 `Verify TRX output` 成功，artifact upload 成功且下载 artifact 列表中确实存在产物；若失败，查看日志定位实际编译错误。不要因为 workflow in_progress 或 build step started 就报 PASS。
2. 完成 firmware 状态核验后，继续从 `REFACTOR_ROADMAP.md` 中选择尚未关闭且可形成可复现回归的 P1 RC/WAN/service-lifecycle 缺陷；不要只写计划。
3. 新切片继续：源码修改 + 针对性回归 + 本地可执行验证/Actions → 完整 tree 原子 commit → 精确 SHA Actions；如果仅有文档推进，也单独原子提交 handoff 并验证。
4. 下次接力需保留 R5/R4 和其下历史，不得覆盖历史段落。

---

<!-- R5 and older handoff records are retained below for history; R6 above is authoritative. -->

<!-- SESSION-UPDATE-2026-12-11-R5 -->
## 2026-12-11 会话接力更新（R5；本节优先于下方 R4 及更早记录）

### 分支和项目状态
- 当前源码/测试 HEAD：`8a64a690e5d184ce75319d65c79cfe956801caa8`（`fix(nvram): preserve atomic kernel caller semantics`）。本次之后如仅有接力文档提交，必须同时注明源码 HEAD 与文档 HEAD。
- 冻结备份 `backup/pre-plugin-overhaul-2026-11-14`：`72f4f157a084f8184b9597ca5bf334b8080e5807`，复核未变；严禁推进、重写或 force push。
- 启动协议、接力记录和 main/backup 状态恢复已在本会话执行一次；新会话不要重复完整启动审计，直接按本节恢复。
- 所有多文件更改继续先创建完整 blobs + 单个完整 Git tree + 单个 commit，再用 `force:false` 与精确 `expected_sha` 更新 main。不要用逐文件 Contents API 制造半成品提交。

### 本会话源码修复
- `252cf49619c1fd55c1d19e8a8e746b6bf0545ba0` — `fix(nvram): allocate compaction snapshots outside spinlock`：修复 NVRAM append-only value arena 压缩在持有 `nvram_lock` 时申请大块 `GFP_ATOMIC` 缓冲的问题。先锁内采样 `nvram_offset`，解锁后分配 scratch，再锁内复核容量并完成验证/搬迁；并发增长时擦除、释放并重试。
- `57403668a15fd92c7b22b66f015d86876781efc0` — `test(nvram): verify sampled-size unlock before vmalloc`：修正静态源码合约，确保断言定位的是采样大小之后的实际解锁点。
- `8a64a690e5d184ce75319d65c79cfe956801caa8` — `fix(nvram): preserve atomic kernel caller semantics`：兼容性复核发现 `nvram_set()` 是导出的内核 API，不能无条件切换到可能睡眠的 `vmalloc`。现在只有进程上下文中的用户态 ioctl SET 明确允许使用 `vmalloc`；导出的内核 `nvram_set()` 仍使用 `kmalloc(..., GFP_ATOMIC)`。两个分配器路径都在锁外申请、锁内复核/搬迁，并在锁外擦除后通过匹配的 `vfree/kfree` 释放。增加分配器选择、并发容量和源代码顺序回归。
- 三个提交均按完整 Git tree + 单 commit + expected-SHA 快进更新 main；未更改冻结备份。

### 精确 SHA Actions 状态（源码 SHA 8a64a690）
- NVRAM transaction boundary audit #48710263454：completed / success。压缩与 flash-capacity policy、unlocked snapshot sizing/retry、并发 commit 等测试均 PASS；raw-userland/kernel boundary 审计输出 `RAW_USERLAND_BYPASS_COUNT=0`、`KERNEL_SOURCE_FILES_SCANNED=44150`、`KERNEL_NVRAM_API_REFERENCE_COUNT=0`、`KERNEL_NVRAM_WRITER_REFERENCE_COUNT=0`，最终审计 PASS。
- AI handoff documentation contract #48710263665：completed / success。
- XY-C1 Firmware Validation #48710263480：检查时仍 in_progress，当前停在 `Build XY-C1`；其之前的 host-side 检查均 completed / success。TRX output verification 和 artifact upload 尚 pending，不能声称固件构建已 PASS。后续必须按该 run 的 job/log 确认构建结论与 artifact。
- 实机路由器 L4 验证仍未完成；CI 不能替代实机验证。

### 已完成事项 / 避免重复
- NVRAM compaction 的锁外分配、容量复核、分配器兼容和 scratch 擦除已在当前 SHA 有针对性回归与静态审计；除非出现新的失败证据，不要重复重做这项审计。
- 本会话也检查了 PID 1 启动结果、WAN/firewall gate、service start/stop 结果聚合和 VPN server restart gate；没有基于猜测提交额外修改。
- VPN server restart 在 AP mode 会提前返回成功。本会话未将其认定为缺陷：还没有证明切换 AP mode 是运行时操作或该转换没有其它服务 teardown。若后续继续该方向，先追踪实际 mode-change caller/重启边界和已有 stop 调用，再决定是否需要修复。

### 下个会话第一项任务
1. 首先只轮询精确源码 SHA `8a64a690e5d184ce75319d65c79cfe956801caa8` 的 XY-C1 run #48710263480：若失败，查看对应 job logs 并确认是当前补丁引起；若成功，确认 TRX 验证和上传的 artifact 确实存在。不要把 in-progress 当作 PASS。
2. 随后继续 REFACTOR_ROADMAP 的 P1 RC/WAN/service-lifecycle 工作，优先选择有真实调用链与可复现失败后果的事项；不要重复本节已关闭的 NVRAM compaction、singleton monitor、ESRCH generation 或旧启动审计。
3. 下一次源码切片仍需修改 → 回归 → 单 commit → exact-SHA Actions；结束前再更新本接力文件，并保留 R4 及其历史内容供追溯。

---

<!-- R4 and older handoff records are retained below for history; R5 above is authoritative. -->

<!-- SESSION-UPDATE-2026-12-10-R4 -->
## 2026-12-10 会话接力更新（R4；优先于 R3）

### 分支和当前状态
- 当前 `main` 实际 HEAD：`15e2cbc51f2cfbdefaf37518066bdd5b31e290d1`，这是仅更新 `SESSION_HANDOFF.md` 的文档检查点；源码/测试 HEAD 仍为 `14ede2bdceb9b1953f0274777c66405504fc086d`（`test(rc): expect replacement generation to block stop success`）。文档提交 AI handoff contract #48706796307 已 completed/success。
- 冻结备份 `backup/pre-plugin-overhaul-2026-11-14`：`72f4f157a084f8184b9597ca5bf334b8080e5807`，本轮复核仍未变化。不要推进或改写备份分支。
- 已按完整 Git tree + 单 commit + `force:false` + 精确 `expected_sha` 更新 `main`；未做 force push；未改动现有 `work/*` 分支。
- 启动协议和 main/backup 状态恢复在本会话只执行一次；勿重复全仓库启动审计。

### 本轮完成的源码修复
- `3977e60ea8d655d672118bc69f0042a83bcfc54c` — `fix(detect-internet): serialize monitor startup`：在 daemonize 后、任何初始化和 PID 发布前，对 `/var/run/detect_internet.lock` 获取非阻塞独占 flock，阻止并发 monitor 启动；锁 FD 留存至进程退出。锁文件安全检查、symlink/hardlink 和 fork 争用回归均已加入。
- `202e142abe3c1142fe519d343edd4d7f9d3057f5` — `fix(detect-link): serialize monitor startup`：对 `/var/run/detect_link.lock` 实施相同的启动串行化，避免 PID 文件发布前多个 monitor 同时通过瞬时 process inventory 检查。
- `f30305222a2bdf9ab2fbc7d84adf9fcd40b75197` — `fix(detect-internet): reject autorun integer overflow`：将 detect_internet CLI 的 `atoi(optarg)` 改为 `rc_atoi_checked`；超出 int 范围时返回错误，不继续 daemonize。补充正负溢出单元回归、源码顺序契约和 path filter。
- `becabcfa358369022e730d6b5f9e289e017a19dc` — `fix(usb-modem): parse ppp debug flag safely`：将 pppd 配置中的 `atoi(modem_dbg_value)` 替换为 `rc_wan_nvram_parse_int_value`；只有解析成功且值正好为 1 才写入 `debug`，损坏/溢出值 fail closed 为不启用 debug。补充有效值、空白、尾随字符、溢出回归。
- USB Modem 修改后的兼容性/CI 合约也修正了：`f402925b3a59d2318ed9e3b32208a889fb27d32d` 将源码提取断言移动到 `body()` 定义之后，并为 WAN workflow 增加测试所需 include 路径；`12d028c02f6e510cb6bf9d1335b3767671dc7752` 更新过时的 `atoi` 源码断言；`04c82e75efd7c9a7980695810c923c0c9064299d` 对跨 workflow 的函数体断言统一去空白后检查。最终精确 SHA `04c82e7` 的 USB modem、workflow-size、AI handoff、HTTPD 四个 workflow 均 PASS。
- `14ede2bdceb9b1953f0274777c66405504fc086d` 修正了另一会话新增的 ESRCH replacement-generation 测试期望：当旧进程信号竞争返回 ESRCH、但同名新 PID generation 仍运行时，`service_lifecycle_stop()` 应返回 `SERVICE_LIFECYCLE_CHANGED` 且 `errno=EAGAIN`，不能报告 STOPPED；测试确认没有对替代 generation 发信号或等待。此逻辑符合 `service_lifecycle_wait_for_exit()` 对快照外新 generation 的安全检测，不需要修改生产策略。

### 精确 SHA Actions 状态
- 当前 SHA `14ede2bdceb9b1953f0274777c66405504fc086d`：
  - Service lifecycle ESRCH race regression #48706525872：completed/success（ASan/UBSan 编译运行与 ESRCH 代际重验证契约均通过）。
  - Process lifecycle inventory #48706525860：completed/success。
  - AP/router mode checked-consumer #48706525995：completed/success。
  - watchdog signal lifecycle #48706525979：completed/success。
  - HTTPD security #48706526009：completed/success。
  - XY-C1 Firmware Validation #48706525977：completed/success；host-only validations 全部通过。但 Build XY-C1、TRX 验证和 artifact upload 均 skipped（该测试 SHA 没有 firmware production input change），因此不是新的固件 L3 构建证据。
  - Process inventory and lifecycle fail-closed #48706525929：completed/success。
  - NVRAM transaction boundary audit #48706526033：检查时仍 in_progress，正在审计 raw userland ioctl / kernel NVRAM 调用；不可记为 PASS。
- `f3030522` 精确 SHA：detect_internet signal #48705322578、singleton launch #48705322567、Process lifecycle inventory #48705322653、AI handoff #48705322532、workflow-size #48705322672、WAN IPv4 #48705322490、AP/router #48705322568、HTTPD #48705322483、NVRAM #48705322626、XY-C1 #48705322552 均 completed/success；Process inventory fail-closed #48705322625 为 cancelled（不是 failure）。
- `202e142a` 精确 SHA：detect_link singleton #48704855114、signal #48704855156、Process lifecycle #48704855056、Process inventory fail-closed #48704855001、HTTPD #48704855048、AP/router #48704855112、WAN IPv4 #48704855089、NVRAM #48704855161、USB modem #48704855146、USB storage #48704855115、workflow-size #48704855100、AI handoff #48704855079、XY-C1 #48704855192 均 completed/success。
- `3977e60e` 精确 SHA 的 detect_internet singleton #48704247143 与 signal lifecycle #48704247374 均 PASS；XY-C1 #48704247223 后续查询为 completed/success。
- `12d028c` 的 XY-C1 #48706109038 在检查时仍 in_progress；USB run #48706108991 的失败来自该 SHA 尚未完成空白归一化的旧断言，已由 `04c82e7` 修复，不要把它记成当前 head 回归。WAN DHCP #48706108962、WAN route #48706109203、Firewall startup #48706109028 均 PASS。
- 测试回归阶段曾在 `be7e887dc2f50a8a6230bdfff6a253c055633a0e` 的 Service lifecycle ESRCH workflow #48706360946 失败，原因是测试错误地期望 STOPPED；正确的 CHANGED/EAGAIN 期望已在 `14ede2b` 修复，当前精确 SHA 对应 workflow #48706525872 PASS。
- 所有未结束任务必须按 PENDING/IN_PROGRESS 记录，不得将 Post action / 尚未结束的 job 推断为 PASS。物理路由器实机 L4 验证仍未做。

### 已关闭事项 / 避免重复审查
- 不要重复做 detect_internet 或 detect_link 单实例锁审查；两者已有独立锁与 exact-SHA CI。
- WDS/APCLI/DBDC 恢复路径审查、PID 1 notification queue lost-event race 审查与修复、GPIO button 并发单实例猜测均已在先前 handoff 记录；没有新证据不要重开。
- 已检查 `services.c` 中 `start_frp` / `start_ddnsto` / `start_adbyby` void wrapper；在 `rc.c` 未发现真实调用点，尚不足以据此改变 ABI。不要仅凭存在 void wrapper 就改为 int。
- 检查 `get_param_int_hex()` 时，只定位到 `common_ex.c` 中的定义；已扫描的 RC 源文件中未发现调用点，当前不足以当成在用的输入处理缺陷。不要做无调用链的猜测性改动。

### 下个会话第一项任务
1. 当前 `main` 为文档-only SHA `15e2cbc...`，其 AI handoff contract #48706796307 已 PASS；源码/测试 SHA `14ede2b...` 上只剩 NVRAM audit #48706526033 仍 PENDING（正在检查 raw userland ioctl/kernel NVRAM 调用），完成后若失败再看 log。XY-C1 #48706525977 与 Process inventory fail-closed #48706525929 已分别 success；XY build/TRX 在此测试 SHA 被正确跳过。不要等待 NVRAM audit 而停止独立开发。
2. 然后选择一个有真实调用链的 RC/WAN/服务生命周期缺陷，做源码修复 + 回归；避免重做已经关闭的 singleton、ESRCH、WDS/APCLI、通知队列工作。
3. 修改多文件时仍先创建完整 blobs/tree/commit，再用精确 expected SHA、force:false 更新 main；每个逻辑切片原子提交并查 exact-SHA Actions。最终更新本文件，不覆盖下方 R3 和历史接力记录。

# Latest session handoff — 2026-12-10

## Branch and repository state
- Repository: `Arlene206/padavan-4.4-2`.
- `main` immediately before this checkpoint: `3f03ff21f688c0be0100fed100d396897f76eeed`; this update is documentation-only.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`. It remains unchanged. Never advance or rewrite it.
- Existing `work/*` branches were left untouched. All changes remain direct commits to `main`, built as complete Git trees and advanced with `force:false` plus exact expected parent SHAs.
- Startup recovery and the branch audit were completed once. Do not repeat them or reopen completed slices without new evidence.

## Completed work in this continuation
- Reviewed WDS/APCLI startup cleanup and per-interface DBDC restoration in `net_wifi.c`, including RT/WL AP, WDS, APCLI and rollback paths. Existing changes cover the identified failure cases; no additional reproducible defect was found. This review slice is closed absent new evidence.
- `4a76ac4ced37e667e73154d4a958b7e11c374e58` — production fix for an RC notification lost-event race. PID 1 previously checked and unlinked a queue marker without the same `DIR_RC_INCOMPLETE` flock used by `notify_rc` producers. A producer could coalesce a new request into the still-present marker between the check and unlink, after which PID 1 dispatched only one action. `handle_notifications()` now locks before validating/removing the event marker, holds the lock through dequeue, releases before dispatch, and fails closed on lock/probe/unlink errors.
- `95c3467f4baa491ac524aa4bcec8c10491865859` — regression-only follow-up. Adds a forked producer/consumer contention test proving an enqueue blocked behind the consumer's dequeue lock publishes a fresh queue and incomplete marker after the old event marker is removed. The workflow also checks production lock → validation → unlink → unlock → dispatch ordering.
- Existing WAN restart status separation, VPN/WAN readiness gates, wireless fail-closed rollback and first-error chronology remain intact.

## Exact-SHA Actions and firmware evidence

Production source SHA `4a76ac4ced37e667e73154d4a958b7e11c374e58`:
- PID 1 notification queue #48692477971 PASS; HTTPD security #48692477991 PASS; Process lifecycle #48692478096 PASS; NVRAM boundary #48692478005 PASS; Wireless radio #48692478112 PASS.
- AI handoff documentation #48692478130 PASS; workflow-size guard #48692477518 PASS.
- XY-C1 Firmware Validation #48692477634 COMPLETED/SUCCESS. `Build XY-C1`, `Verify TRX output` and artifact upload all PASS on this exact production SHA.
- TRX: `trunk/images/TurBoTse-XY-C1-4.4-mipsel-linux-musl-20261211.trx`, 13,045,423 bytes. Artifact #16477182677, `XY-C1-firmware-4a76ac4ced37e667e73154d4a958b7e11c374e58`, 12,998,452 bytes; artifact SHA-256 `00c6ec005a9ef75a12c93e476fae9491a9d0f54c7174af9766297f9d269993b2`; expires 2026-12-18.
- Firmware L3 is VERIFIED for production-source SHA `4a76ac4` only. The subsequent `95c3467`, `1be7c0d` and `3f03ff2` descendants changed only tests/workflows and documentation, not firmware production inputs. No physical router/hardware L4 test was performed.

Test-only source tree SHA `95c3467f4baa491ac524aa4bcec8c10491865859`:
- PID 1 queue #48692938427 PASS, including the forked enqueue/dequeue race regression.
- HTTPD #48692938375, Process lifecycle #48692938319, process-inventory umbrella #48692938228, NVRAM #48692938234, AI handoff #48692938298 and workflow-size guard #48692938278 all PASS.
- XY-C1 #48692938456 completed host validation successfully; Build/TRX/artifact were SKIPPED because the commit changed only regression/workflow files. This run is not firmware L3 evidence.

Documentation checkpoint SHA `1be7c0d791ae213b8bb9006098d19de6e1c780e9`:
- AI handoff contract #48693521202 PASS.
- 802.1x #48693521153 PASS.
- MiniUPnP text-input #48693521145, UDP receive #48693521126, config parser #48693521176, select bounds #48693521252, NFQUEUE framing #48693521179 and SSDP header bounds #48693521226 all PASS.

Latest documentation checkpoint SHA `3f03ff21f688c0be0100fed100d396897f76eeed`:
- AI handoff contract #48693806703 PASS.
- 802.1x #48693806887 PASS.
- MiniUPnP text-input #48693806917, UDP receive #48693806704, config parser #48693806803, select bounds #48693806733, NFQUEUE framing #48693806712 and SSDP header bounds #48693806633 all PASS.

## First task for the next session
1. Re-fetch the current `main` SHA and inspect its exact-head Actions, including the AI handoff workflow triggered by this documentation-only commit. Diagnose any failure; a passing documentation check does not validate unrelated firmware inputs.
2. Confirm the frozen backup remains `72f4f157a084f8184b9597ca5bf334b8080e5807`.
3. Continue with a distinct caller-backed service-lifecycle or network/router-state defect. Do not repeat the closed WDS/APCLI review or notification queue race review without new evidence.

## Safe handoff constraints
- Preserve the legacy WAN restart API wrapper for compatibility.
- Keep VPN startup fail-closed on nonzero core WAN start status and on failed core firewall rules.
- Preserve first-error chronology in wireless cleanup.
- For multi-file changes, create all blobs, then one complete tree and one commit; update `main` only with `force:false` and `expected_sha`.
- Do not treat skipped, pending, or host-only checks as firmware build success.
 
# Historical handoff archive — 2026-12-10 (superseded snapshots)

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`.
- Source-validation main before this handoff update: `607e355b7481246a7f76aa5d48379459b3a37abb`.
- Frozen backup branch `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`. It was confirmed unchanged during the session and must remain untouched.
- Startup recovery and branch audit were completed once. Do not repeat broad startup audits or reopen completed slices without new evidence.
- Preserve GNU89 compatibility, fail-closed security boundaries, board compatibility, targeted regressions, complete-tree atomic commits and non-forced expected-SHA ref updates. Never force-push.
- Physical-router L4 validation has not been performed.

## Active task — Samba 3.6.25 patch application integrity

The initial review found three defects in the Samba 3.6.25 vendor patch series and two build-system defects that could hide or retain broken patch state:

1. `lib/crypto/hmacsha256.h` declared a 20-byte digest while `hmac_sha256_final()` writes SHA-256's 32-byte digest, and the header's `#ifndef _HMAC_SHA256_H` had no matching `#define`.
2. `source3/registry/reg_perfcount.c` allocated a UCS-2 buffer for the four-character `PERF` signature, then reused it for `global_myname()` with `sizeof(temp)` as the destination capacity. On 32-bit MIPS, this only allows a four-byte conversion buffer and truncates the published system hostname.
3. `lib/tsocket/tsocket_bsd.c` formatted a `uint16_t` service port into a six-byte buffer using `sizeof(port_str) - 1`, making port `65535` truncate. The old context-heavy patch 503 did not apply to the vendored source and the build continued silently.
4. The Samba package Makefile did not stop when tar extraction, patch application, configure or output-directory creation failed, allowing a partially patched or unchanged Samba tree to compile.
5. The package's `config_done` marker allowed an existing extracted source directory to bypass re-extraction when patches changed or the marker had been removed. New patch content could therefore remain unapplied in incremental builds.

## Completed production changes in this continuation

### HMAC-SHA256 header contract

- `2b467df368cbffb556ffddb4434fba322a4041c9` — patch 504 now defines its include guard and declares `digest[SHA256_DIGEST_LENGTH]` (32 bytes), matching the implementation and SMB2 signing callsites.
- `704e156a5fa018b28458f7795db5dc23b3612bf2` — fixed the unified-diff hunk counts and extended `scripts/check_samba_hmacsha256_api.py` to validate the guard, declaration and hunk structure.

### Perf-counter system hostname

- `b97c8934f23169c576b382fb9a266fd78b8753ec` — added patch 505. It frees the signature buffer after copying `PERF`, allocates the actual NetBIOS hostname using `rpcstr_push_talloc()`, checks allocation/conversion failure, and computes the byte length using `sizeof(*temp)`.
- Added `scripts/check_samba_perf_counter_hostname.py` and the Samba workflow path/step contract.

### TSocket service-port formatting

- `397d983e83254fc70cec9cef005625de675900e7` — reduced patch 503 to a context-free one-line replacement, so it applies to the actual vendored `snprintf` line. Expanded `scripts/check_samba_tsocket_port.py` to validate the single-line hunk, run GNU `patch --dry-run` and actual application, and retain uint16/getaddrinfo boundary coverage including 65535.
- The earlier 704/b97 firmware logs established that the original context-heavy patch failed and the old five-byte formatting limit remained. Do not use those builds as evidence for the corrected patch.

### Fail-closed Samba package build and patch cache

- `d447b15aa6e349b110e62238746a4c58bfccb619` — added explicit nonzero exit handling for tar extraction, patch application, configure and bin-directory creation, plus a host checker. Intermediate checker/Makefile escaping defects from this commit were corrected in later commits; do not treat its early CI result as final.
- `9f4e50401c6ad5486b5b25f915eb563d2d1ebf2c` — uses literal `exit 1` guards and a deterministic failing-`patch` fixture; exact-SHA Samba host workflow passed.
- `5bc00af00c5d90eb76457652a164868ef3f3f1d9` — invalidates `config_done` and removes the extracted Samba source when the marker is absent, the source directory is missing, the package Makefile or source archive is newer, or any patch file is newer. The next configure therefore extracts a clean vendor tree and reapplies the full patch series. The host checker also exercises stale-patch invalidation, unchanged-cache reuse and marker-removal recovery.
- `a4ff83d6fa9242ade2552a9c0612c576efe868f0` — closes the deletion/rename gap in the timestamp cache: the recipe also compares the `patches/` directory mtime with `config_done`, while per-file mtimes continue to detect modified patch contents. The regression removes one patch while retaining an older patch and proves the unpacked source is rebuilt.
- `8cb038441c3dcf38de16140c1511610a3ead3259` — replaces the unchecked `cat patches/*.patch | patch` pipeline with a sorted shell-glob loop applying each patch file individually. A failure reading/applying any file now aborts; an empty patch set also fails closed.
- `607e355b7481246a7f76aa5d48379459b3a37abb` — checker-only follow-up: normalize Make's doubled dollar when executing the extracted patch command and require the failing stub to record that it was actually invoked, preventing an input-redirection failure from producing a false-positive test.

## Verification boundary

### Exact-SHA verification

- Exact `607e355b7481246a7f76aa5d48379459b3a37abb` Samba host run #48643864797 PASS, including the corrected patch-command stub execution and source-cache deletion regression.
- Exact `8cb038441c3dcf38de16140c1511610a3ead3259` Samba host run #48643771509 PASS; however, its first version of the patch-command checker did not prove the stub invocation. The checker-only correction at `607e355` is the authoritative host regression for this path.
- Exact `a4ff83d6fa9242ade2552a9c0612c576efe868f0` Samba host run #48643449211 PASS. Process inventory #48643449576, 802.1x #48643449099, HTTPD #48643449096 and the listed MiniUPnP regressions also PASS.
- Exact `8cb038441c3dcf38de16140c1511610a3ead3259` process inventory #48643771585, 802.1x #48643771421 and the listed MiniUPnP regressions PASS; HTTPD #48643771668 was CANCELLED.
- Exact `607e355b7481246a7f76aa5d48379459b3a37abb` other regression runs and AI handoff check were still IN_PROGRESS at this checkpoint; no XY-C1 build was triggered by this checker-only commit.
- Exact `5bc00af00c5d90eb76457652a164868ef3f3f1d9` XY-C1 run #48642314885 completed SUCCESS: Build XY-C1, Verify TRX output and artifact upload all passed. Artifact #16454611272 (`XY-C1-firmware-5bc00af00c5d90eb76457652a164868ef3f3f1d9`) is 12,995,785 bytes and expires 2026-12-17. The build log shows patching `lib/tsocket/tsocket_bsd.c`, `lib/crypto/hmacsha256.h` and `source3/registry/reg_perfcount.c`, with no `tsocket_bsd.c` truncation warning. This is L3 evidence for `5bc00af`, not for later Makefile changes.
- Exact `8cb038441c3dcf38de16140c1511610a3ead3259` XY-C1 run #48643771711 and exact `a4ff83d6fa9242ade2552a9c0612c576efe868f0` XY-C1 run #48643449160 remained IN_PROGRESS at last poll. These are the relevant pending firmware builds for the later cache-deletion and per-file patch-loop changes. The corrected patches 503/504/505 have earlier L3 verification on `397d983e83254fc70cec9cef005625de675900e7` as recorded below.
- Local shell simulation of the exact source-cache invalidation conditions passed modified-patch detection, unchanged-cache reuse, marker-removal recovery and patch-deletion invalidation.
- On exact `5bc00af00c5d90eb76457652a164868ef3f3f1d9`, Samba host run #48642315049 PASS. It includes the Samba configuration regression suite, TSocket port test, HMAC and perf-counter source contracts, fail-closed patch-application test, and source-cache invalidation test.
- On exact `5bc00af00c5d90eb76457652a164868ef3f3f1d9`, process lifecycle #48642314925, 802.1x #48642314883, MiniUPnP options #48642314879, NFQUEUE SSDP #48642314756, UDP receive #48642314712, M-SEARCH #48642314713, network/lease #48642314861, HTTPD #48642314868, select bounds #48642314834 and AI handoff #48642314846 all PASS.
- Exact `5bc00af00c5d90eb76457652a164868ef3f3f1d9` XY-C1 workflow #48642314885: dependency installation PASS; at the last poll, Build XY-C1 was IN_PROGRESS and TRX verification/artifact upload were PENDING. This is not yet an L3 PASS.
- Exact `397d983e83254fc70cec9cef005625de675900e7` XY-C1 workflow #48640179332 completed PASS: Build XY-C1, TRX output verification and artifact upload all succeeded. Artifact #16453438203 (`XY-C1-firmware-397d983e83254fc70cec9cef005625de675900e7`) is 12,995,419 bytes and expires 2026-12-17. Uploaded artifact ZIP SHA-256: `4817b1d6c02f1c34c5e4c6a2d42a2c7ed189d56669a38b752a0a993c0d6a64a0`. The 397 source SHA includes corrected patches 503/504/505; its build log shows patch 503 processing and no recurrence of the `tsocket_bsd.c:386` truncation warning. This is L3 build/TRX/artifact evidence for `397d983`, not for the newer Makefile/cache changes at `5bc00af00c5d90eb76457652a164868ef3f3f1d9`.
- Local fixture execution of the expanded `scripts/check_samba_patch_application.py` passed both the fail-closed patch pipeline and source-cache invalidation checks. The exact-SHA `5bc00af00c5d90eb76457652a164868ef3f3f1d9` host workflow independently passed the same checker.
- Physical-router L4 remains unverified. Artifact ZIP SHA-256 is not the TRX file's SHA-256.

## Exact first action for the next GPT

1. Poll exact-`8cb038441c3dcf38de16140c1511610a3ead3259` XY-C1 run #48643771711. Inspect Build XY-C1, Verify TRX output and artifact upload; only claim L3 for that exact SHA if all three pass and the log shows the per-file Samba patch series applied.
2. Reconcile exact-`a4ff83d6fa9242ade2552a9c0612c576efe868f0` XY-C1 run #48643449160 if it completes. The older `5bc00af` build is already L3 PASS; PENDING does not block independent source review and results must not be transferred between SHAs.
3. Exact-`607e355b7481246a7f76aa5d48379459b3a37abb` Samba host #48643864797, AI handoff #48643864946 and the listed regression workflows all completed PASS. The current handoff doc contract #48644100071 also PASSed.
4. Continue with a bounded source review only when a concrete defect can be reproduced. Do not repeat the completed Samba HMAC/perf-counter/TSocket fixes or the already-reviewed APCLI bridge ownership, WDS interface count, DBDC peer-interface recovery, 802.1X stop-postcondition, DHCP classless-route lifecycle or guest-isolation slices without new evidence.
5. Re-fetch live `main` immediately before every write. Keep atomic Git trees/commits and non-forced compare-and-swap updates.
 
## Mandatory handoff checkpoint

Before ending a session, compare live `main`, exact-SHA Actions, verification limits and blockers with this snapshot. PENDING is not PASS. Record exact SHAs and the first concrete next action. If all facts remain accurate, do not create a no-op handoff commit.

## Cross-session execution mandate

Continue the same development line across conversations. Implement reproducible defects with production source changes, targeted regressions and necessary validation. Use one complete Git tree and one atomic commit per logical task, then non-forced compare-and-swap update. Finish or accurately record the bounded slice before context exhaustion.

### 802.1x receive-path hardening


### 802.1x receive-path hardening

- `5cfe7c365fde2ee889bc0baf5a3c74582f83dda4` — validate EAP packet length and EAPOL-Start/Logoff payload shape before station allocation.
- `0df1522610c6c1e162141c5ad08fb6a51d49f68e` — move type-specific payload preflight ahead of both existing-station lookup and station allocation; a malformed frame cannot reach either path.
- `538984017a44053f07f70c90ec026627cd2d196d` — require supplicant EAP-Response code and its Type byte, as well as a complete declared EAP length; Ethernet padding remains accepted.
- Added regression cases in `trunk/user/802.1x/src/tests/rtdot1x_frame_bounds.c` and tightened `scripts/check_rtdot1x_eloop_safety.py`. Exact EAPOL receive-hardening #48590882168 PASS on `5389840`; process lifecycle #48590881981 PASS. The preceding ordering correction #48590609433 also passed on `0df1522`.

### XY-C1 TRX verification workflow correction

- `a025e2a35b449b9a6f91c1afe009a3bd7dbe0203` — corrected `.github/workflows/xy-c1-firmware-validation.yml` to run `trunk/tools/mkimage/mkimage -l`, the path where the staged build actually installs the executable.
- Exact-head XY-C1 run #48591459707 completed SUCCESS on `a025e2a`; Build XY-C1, Verify TRX output and artifact upload all succeeded. Artifact #16426854539, `XY-C1-firmware-a025e2a35b449b9a6f91c1afe009a3bd7dbe0203`, 12,994,067 bytes, expires 2026-12-17. L3 verified for this SHA only; physical-router L4 remains unverified.
- Exact-main checks: process lifecycle #48591459446 PASS; HTTPD security #48591459118 PASS; AI handoff #48591459184 PASS; workflow size guard #48591459338 PASS.

### Bounded DHCP classless-route review — closed with no new defect

- Reviewed `control_dhcp_routes()`, normal `udhcpc_bound()`, IPTV `udhcpc_viptv_bound()`, route-owner snapshot cleanup/restore, and BusyBox `udhcpc` callback handling.
- The route parser preflights the whole legacy/classless input before mutation; RFC3442 option 121 takes precedence over option 249, and classless options suppress legacy option 33. Individual add failures are accumulated and returned; successful installs remain owner-manifest tracked, and WAN/IPTV callback route errors flow into retry-marker publication.
- BusyBox treats a failed RENEW callback as a retryable renewal/rebind rather than deconfiguring the active lease; a failed initial BOUND callback follows its normal deconfig path. No additional reproducible defect was found in this bounded slice, so no speculative route rollback was added.
- Relevant source is on `main` at the checkpoint above. The existing WAN DHCP route/ownership and retry-intent workflows are the regression gates for any follow-up changes.

### Historical next-action note (superseded by the current snapshot)

1. Continue the P1 wireless rollback review in `trunk/user/rc/src/net_wifi.c`, focusing on WDS/APCLI startup cleanup and per-interface DBDC restoration. Trace `start_wifi_wds_wl()/start_wifi_wds_rt()`, `start_wifi_apcli_wl()/start_wifi_apcli_rt()`, `wireless_apcli_start_fail()` and callers. Implement only a reproducible state/ownership mismatch; keep the two wireless workflows as regression gates.
2. Do not repeat the already-completed one-time startup branch audit, EAP receive-path review, or bounded DHCP classless-route review. A pending workflow never blocks independent work.
3. Keep physical-router L4 explicitly unverified. Do not invent a synchronous ZeroConf callback contract or add an arbitrary timeout.

## Mandatory handoff checkpoint

Every session MUST inspect live `main`, compare it with this handoff, record the exact SHA, relevant exact-SHA Actions, verification boundary, blockers, and the first next action before context exhaustion. If all facts are current, do not create a no-op commit.

## Cross-session execution mandate

Continue the same development line across conversations. Implement reproducible defects with source changes, regressions and necessary validation; use one complete Git tree and one atomic commit per logical slice, then non-forced compare-and-swap update. Finish or accurately record the bounded slice before context exhaustion.

## Completed production work

#### WAN IPv6/SIT recovery and ZeroConf callback safety

- `986e36395c9b2dabc2cb0e9831c2facbde1be5b5`: preserve `ifname6=sit1` recovery identity if failed SIT tunnel removal leaves the tunnel behind.
- `1d96cc963b20d1a1b451042b648233f66afcfecf`: align native/SIT recovery source contracts with the shared identity helper.
- `1e346e230748894048fea6108ee0be0d888f7dc2`: add a forward declaration for `wan6_identity_set_value()` before `start_sit_tunnel()`, fixing an actual XY-C1 compile error; checker pins declaration-before-use.
- `b130e8f33dfb71f2d9f7b623c3853fbf193d1715`: execute the SIT identity integration checker from the WAN6 route rollback workflow.
- `ed86414d5cd29fc3c73aeada149b3189d1474492`: when BusyBox zcip's config callback rejects, do not call generic `deconfig`. WAN/IPTV callbacks may reject a previous-route preflight before changing interface state; generic deconfig would erase a valid previous address/routes/lease metadata. Callback-local rollback owns partial changes; ARP-conflict teardown remains explicit and fail-closed.
- `20bb2f2a8036a7c6506d189a7fe5b2ad33b409f2` and `95091bb4e449f759e87c0f97ae892005fdbde79b`: source contract and embedded checker corrections; add zcip source to XY-C1 firmware path filters.

#### WAN/IPTV ZeroConf process separation

- `d01d195d160431e0c6f93203c06a643a66bff51b` and `a5bddb7c3ea1c71b054132cfd6fcd88873c09865`: distinguish IPTV ZeroConf as `zcip-viptv` in both Linux `comm` and proc cmdline argv0; update argv0 in place with a buffer-length check. IPTV startup passes `-i`; its dynamic rollback stops only `zcip-viptv`; normal WAN continues to use `zcip`. BusyBox callback commands use a private argv array so callback setup does not overwrite the process command line.
- Process inventory matches either argv0 basename or `comm`; changing only one field would leave cross-kill possible. The C regression fixture proves WAN `zcip` and IPTV `zcip-viptv` scans select only their own fake PID.
- `1c708d22388dfe7e44cdfe57f06b0e27152c0ac2`: full WAN teardown includes both process identities in its tracked service inventory, so WAN stop cannot leave the IPTV client orphaned.
- `f38d2e89fcef8c5347327bd5912066f89c8cc272`, `9050dcb58873876652879829b2a82f069c9e15c5`, `dcfc752bfef8d56b020de2a82c6ebfff2103c439`, `0a4856c9d179cdc83a1b1cc2bd94128a2701069e`: checker boundary/identity corrections. They do not revert the production process isolation.
- One-shot IPTV zcip uses `eval()` with `-q`. `eval()` waits for the exec'd zcip parent; zcip daemonizes before ARP negotiation and runs the callback in the child. The caller therefore knows daemon-launch status, not later callback status. This resembles other asynchronous client start patterns and is not yet proven to violate the intended lifecycle contract. Do not add a random foreground timeout; interruption could cut through an interface/NVRAM transaction. Revisit only with a concrete, tested synchronous/IPC contract.

#### BusyBox start-stop-daemon exact executable matching

- `609dace69505c19829329da8b2ed863c31039b5d`: replace the `-x` cmdline fallback's synthetic terminator + `strcmp` with `start_stop_daemon_exec_cmdline_snapshot_result()`. The helper accepts a match only when the NUL is exactly at the expected argv[0] boundary; a full bounded prefix without NUL is a definite longer-argv0 nonmatch, while an unexpectedly short unterminated read returns `EAGAIN` (unknown/fail closed). Adds exact, longer-prefix, shorter, empty, truncated and invalid-argument GNU89 regressions plus production source assertions.
- `f03e014356fb5c9ac0bce596e6a559defc5ca8ff`: correct four NUL escapes in the C fixtures after run #48563971470 exposed that the initial test source contained literal backslash characters. Production logic is unchanged from `609dace`.
- `ad8f6839c3f403ebea21447f374cc896a398af3d`: separate test-only WAN teardown source contract now explicitly requires both `zcip-viptv` and `zcip`; production WAN source unchanged.

## Verification boundary

### Exact-SHA Actions

- On `f03e014356fb5c9ac0bce596e6a559defc5ca8ff`: start-stop-daemon executable-path regression #48564103136 PASS (GNU89/ASan/UBSan policy test and production `-x` source check); BusyBox procps #48564103022 PASS; process lifecycle inventory #48564103085 PASS; HTTPD security #48564103203 PASS; NVRAM transaction audit #48564103209 PASS; USB hotplug #48564103307 PASS.
- XY-C1 firmware run #48563971694 on production source SHA `609dace69505c19829329da8b2ed863c31039b5d` completed PASS: 56 steps, zero failures; Build XY-C1, TRX output verification and artifact upload all succeeded. Artifact #16414279354, `XY-C1-firmware-609dace69505c19829329da8b2ed863c31039b5d`, 12,994,579 bytes, SHA-256 `c31a03c8672e2525f2f4e9601cb2517ddb184d846e6cefc71ce542e38d29e44d`, expires 2026-12-17. L3 VERIFIED for `609dace`; physical-router L4 NOT VERIFIED.
- Exact `ad8f6839c3f403ebea21447f374cc896a398af3d`: WAN interface teardown #48565233919 PASS; AI handoff #48565233775 PASS; HTTPD security #48565233800 PASS; associated MiniUPnP/802.1x checks PASS.
- AdGuardHome private-snapshot checker correction `845f4bca508b7b6d4791b69ad8395317d7c32a11`: exact config-security #48239307895 PASS. Earlier #48238984700 failed on stale checker SHA at `c78c480`, which incorrectly expected direct public PID-list appends rather than the implemented private staging and complete-generation revalidation.
- AI handoff documentation contract #48567666632 PASS on exact parent main `340d43948dde49acd0a6acd139835a3e10d5307b`; the roadmap dashboard retains the required `AUDITING` marker while recording completed XY-C1 L3 verification and the unperformed router L4 check.
- Exact `ce848e55437a229112e9a79b7cf4c6b4c664bb92`: BusyBox procps stat/parser workflow #48568942686 PASS (all 43 steps, including fuser GNU89/`-Werror`/ASan/UBSan policy execution and production source contract); process lifecycle inventory #48568942456 PASS; AI handoff #48568942480 PASS; associated HTTPD, MiniUPnP, NVRAM, USB, 802.1x and procps checks completed successfully.
- Exact killall5 source commit `a202b14f2840366d923a4e6e9563eee7688bd934`: initial BusyBox procps run #48571282603 FAIL only in the Python source checker (`SyntaxError` from a C-style comment); the new GNU89/`-Werror`/ASan/UBSan killall5 policy compile and execution had already passed. Checker-only follow-up `3b45e82100a817b4382fe099bab80be6b53ee893`: BusyBox procps rerun #48571557314 PASS (45/45 steps); HTTPD #48571557461 PASS. Process lifecycle inventory #48571282498, AI handoff #48571282587, NVRAM transaction audit #48571282668, USB hotplug #48571282524, 802.1x #48571282557 and the listed MiniUPnP regressions PASS. XY-C1 firmware run #48571282517 was still running `Build XY-C1` at this checkpoint; build/TRX/artifact verification remains pending.
- Exact deferred-reap production SHA `0a35476eb4c1fb316a7047bb0d7611999faf7f0d`: PID1 run #48580659853 initially failed only at a brittle checker assertion; checker-only follow-up `0d9358aaf49f338098fe1fbf188664366bcbe67c` corrected the fork-call match and PID1 run #48580861288 PASS (9/9 steps).
- PID1 delayed-KILL cancellation hardening in this commit adds a typed exact-child wait helper, urgent-event service after EINTR, and fail-closed SIGTSTP mask plus direct queue-drain ordering. Exact-SHA Actions pending after commit.
- PID1 timer-cancellation production SHA `7ed866c91cd8e4841ccbaf91db77bdf2f281f16f`: local GNU89/`-Werror`/ASan/UBSan waitpid-injection fixture PASS; first exact PID1 run #48581472574 failed at a stale checker assertion only; checker follow-up `9f77e8c24df74ec610d63c286dddac7660b8eabe`, exact PID1 #48581801064 PASS.
- Process inventory #48581472776: inventory: success. AI handoff #48581472690: validate-handoff-records: success. BusyBox tar #48581801335: host-regression: success.
- HTTPD #48581801191: HTTPD authentication and disclosure policy: success. XY-C1 firmware #48581472880: Cross-build XY-C1 firmware: in_progress.
- Physical-router L4 has not been performed.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect the live repository state, record the exact current main SHA, first next action, relevant exact-SHA CI status, and any unresolved blocker before context exhaustion. If those facts are already accurate, explicitly conclude the check with no file change and no commit. Do not create a no-op commit merely to refresh timestamps or synchronize a documented SHA.

# Cross-session execution mandate

Continue the same development line across conversations. Use Git data APIs to create all blobs, one tree, one atomic main commit for each logical slice; use a non-forced compare-and-swap update. Before context exhaustion, finish or record the bounded slice, exact SHA, tests, CI results and next action. Do not ask the user what to do next.

## Source commits completed in this session

- `b0013cc31e22584e8a49c5613c32e6e03aad3699` — `fix(wifi): stop partial 802.1X daemons during DBDC rollback`; exact wireless marker/radio-state, AI handoff and related regression workflows PASS. XY-C1/process matrix still pending at last poll.
- `c53a6da83684a164457c52ed8dc91970f1d66a49` — `fix(wifi): keep DBDC radios down when auth stop is unconfirmed`; exact wireless marker and radio-state workflows PASS.
- `538984017a44053f07f70c90ec026627cd2d196d` — `fix(802.1x): require valid supplicant EAP responses`; final EAP code/length gate and response-Type regression.
- `0df1522610c6c1e162141c5ad08fb6a51d49f68e` — `fix(802.1x): validate frames before existing-station routing`; preflight before station lookup and allocation.
- `5cfe7c365fde2ee889bc0baf5a3c74582f83dda4` — `fix(802.1x): validate EAP payloads before station allocation`; initial payload validation and regression scaffolding.
- `a025e2a35b449b9a6f91c1afe009a3bd7dbe0203` — `fix(ci): use the staged mkimage path for TRX verification`; exact XY-C1 build, TRX verification and artifact upload passed in #48591459707.


- `9a3a8d216228c6438b21c9d2040477485c6e80f0` — `fix(mkimage): fail listing corrupted firmware images`; `mkimage -l` returns nonzero for header or payload CRC corruption, with a host-generated valid/corrupt-image regression and XY-C1 workflow integration. Exact XY-C1 #48586987191 passed the new checksum test (step 45); its build/real-image verification/artifact stages were still pending at checkpoint.
- `b22e4439fa8f23587b5731e910ab8f5e70a5be12` — `fix(ci): resolve sestatus contract paths from repository root`; corrected the new sestatus source-contract checker after the first workflow failed with `NameError: BUSYBOX is not defined`. Exact procps run #48585107644 PASS.
- `55d39d1c202b9d4295f983ce19b52afc9aa819db` — `fix(busybox): handle sestatus without a controlling tty`; avoid `puts(NULL)`, print `(none)`, and guard/free tty-dependent state. Its C regression compile/exercise passed; initial source checker failed before the b22 correction.
- `8e2ea476d313160e2df5990a39e61fb34f122d7b` — `fix(busybox): preserve timeout countdown across signals`; use a remainder-aware full-interval sleep helper in the timeout grandchild. Exact timeout test #48583339644 PASS; its XY-C1 build #48583339613 later completed PASS and produced the artifact recorded above.

- `8e2ea476d313160e2df5990a39e61fb34f122d7b` — `fix(busybox): preserve timeout countdown across signals`; use a remainder-aware full-interval sleep helper in the timeout grandchild, with injected repeated-interruption tests and production source assertions. Exact BusyBox timeout #48583339644 PASS; process inventory #48583339583, procps stat #48583339496, HTTPD #48583339623, NVRAM #48583339711 and USB hotplug #48583339791 PASS. XY-C1 #48583339613 remained in `Build XY-C1` at checkpoint; TRX and artifact steps pending.

- `bc5303290c419731e724f3b76837ac29e4bd6fe5` — `fix(busybox): cancel stale init kill timers on reload`; track the delayed SIGKILL timer child in PID 1, cancel/reap it before the next inittab parse, clear tracking on every reaped child, and add GNU89/`-Werror`/ASan/UBSan policy tests plus production source contracts.
- `8135f6a0deaa7b7739993452fd9857b3a7571552` — `fix(ci): use Python comments in init timer contract`; checker-only correction after exact-SHA run #48577405402 exposed a Python syntax error.
- `89fca5df89caa4f8b0d1c6d76df0b19127dbfa72` — `fix(ci): match wrapped init timer PID assignment`; checker-only whitespace-tolerant assertion correction; exact PID1 run #48577752470 PASS (7/7 steps).
- `609dace69505c19829329da8b2ed863c31039b5d` — `fix(busybox): reject truncated start-stop-daemon argv matches`; production bounded cmdline parser, helper policy, GNU89 regression and source contract.
- `f03e014356fb5c9ac0bce596e6a559defc5ca8ff` — `test(busybox): fix cmdline NUL fixtures`; four C test literal corrections after exact CI caught the fixture issue.
- `ad8f6839c3f403ebea21447f374cc896a398af3d` — `test(wan): require both zeroconf identities in full teardown`; checker-only follow-up, WAN teardown run #48565233919 PASS.
- `ce848e55437a229112e9a79b7cf4c6b4c664bb92` — `fix(busybox): resolve fuser network targets via lowercase procfs paths`; mapped TCP/UDP/TCP6/UDP6 enum values to lowercase procfs table names, added a four-protocol regression and integration source contract; exact BusyBox procps run #48568942686 PASS.
- `a202b14f2840366d923a4e6e9563eee7688bd934` — `fix(busybox): resume killall5 cohort only after successful stop`; gated recovery SIGCONT on a successful invocation-local SIGSTOP and added policy/source-contract coverage. The first checker run exposed a Python comment-marker typo after the C regression passed.
- `3b45e82100a817b4382fe099bab80be6b53ee893` — `fix(ci): correct Python comment in killall5 source contract`; checker-only `//` → `#` correction. Exact BusyBox procps rerun #48571557314 PASS (45/45 steps); HTTPD #48571557461 PASS.











- 27b048e74717d1934ea313a72e332d4608771191 — fix(wan): retain MAN route tuple on incomplete snapshots. MAN teardown now requires a valid persisted address/netmask alongside a non-direct unicast gateway before considering legacy host/DNS route cleanup complete. Incomplete tuples fail closed, metadata is retained for retry, and independent safe cleanup remains attempted. Exact-SHA callback #48549292012 PASS; route operation #48549291819 PASS; HTTPD #48549291913 PASS; WAN interface teardown #48549291776 PASS. XY-C1 #48549291907 still IN_PROGRESS at last inspection.
- 61ecb1d59d6691c3095cf35de2e22f1e474f2f11 — test(wan): normalize gateway preflight source checks. Finalized the multiline C call checker using whitespace normalization. Exact-SHA callback #48548630077 PASS and HTTPD #48548629959 PASS.
- 35c7c53dc3fa2f94df6b2fbaa0b9e88ed7397d07 — test(wan): match multiline gateway preflight calls. Intermediate checker-only correction; callback #48548547569 FAIL and HTTPD #48548547538 CANCELLED. Superseded by 61ecb1d.
- 9b9869547e2c676816b12499e4a490bbf2b2a440 — fix(network): reject malformed persisted DHCP gateways before cleanup. Validates saved MAN/WAN/IPTV gateways before BOUND, DECONFIG or teardown route operations. Exact-SHA route operation #48548192787 PASS, HTTPD #48548192676 PASS and WAN interface teardown #48548192695 PASS; callback #48548192792 failed only at a stale one-line assertion for a wrapped C call and was resolved by 61ecb1d.


- `e42ccf683be6d156b58f75d81e810865c2c96f3f` — `test(network): fix LAN rollback checker extraction`. Corrected the HTTPD inline LAN gateway checker to extract the exact function body without relying on a nonexistent helper. HTTPD #48545917465 PASS; handoff validator #48545917455 PASS; workflow-size guard #48545917457 PASS.
- `b7c33b526b1a2df71cc7f0e602444df73250b3b1` — `test(network): align DHCP rollback source contracts`. Updated the HTTPD and WAN DHCP callback source assertions to require raw delete status and confirmed-removal flags. Callback #48545669065 PASS. The HTTPD job #48545669156 exposed a checker-only NameError in the first HTTPD assertion edit; fixed in `e42ccf6`.
- `cae648b6babd3656cd458b8bb1958be50c51f471` — `fix(network): restore only deleted WAN gateway routes`. Added host/default route removed flags; rollback restores legacy route tuples only when the exact raw delete returned 0, while restoring manifest entries from the locked ownership snapshot. Exact-SHA WAN route operation #48545119842 PASS; callback #48545120353 first stopped at a stale inline assertion, then callback #48545669065 PASS after checker alignment.
- `d0e6915b154047913ba7ba6d713170fddca319f8` — `fix(network): preserve absent LAN gateway during rollback`. The LAN gateway delete adapter now preserves raw `ESRCH`, preventing publication rollback from recreating an old gateway that was already absent. GNU89 fixture covers `ESRCH` followed by resolver publication `ENOSPC`. Callback #48544481606 and route status #48544481668 PASS; the legacy HTTPD assertion was corrected later and passed in #48545917465.
- `4935e862533634138a9fefa0e785bdcdc5f5f4bc` — `docs: record verified DHCP rollback checks and next audit`. Updated the session handoff after the LAN manifest rollback checks passed.
- `be6285147155d4925021b64d6308469263df90bc` — `docs: checkpoint DHCP route ownership rollback progress`. Updated the live handoff and development log after exact-head LAN rollback Actions were verified; AI handoff documentation contract #48543153016 PASS.
- `0dcfc53949d2d632c8ef00fb403beca2b13eb1b6` — `fix(network): restore LAN DHCP routes from ownership snapshot`. Replaced LAN BOUND rollback of old option strings with exact `lanv_` owner-manifest capture/restore for partial route cleanup and NVRAM publication errors; added API declarations/implementation and updated the embedded callback workflow source contract. Exact-SHA WAN DHCP callback #48542574361 PASS; WAN route status #48542574451 PASS, including the owner-manifest GNU89/Werror/ASan/UBSan fixture.
- `14fa2f180672202a84c44f5a380e874492f50d3a` — `fix(network): exclude absent DHCP routes from rollback snapshot`. A manifest row whose delete returned `ESRCH`/`ENOENT` was removed from cleanup state but remained in the rollback image, so a later delete failure could resurrect a previously absent route. The snapshot now excludes that row and the C fixture covers ENOENT followed by EIO. Exact-SHA WAN route status #48541967257 PASS and WAN DHCP callback #48541966864 PASS.
- `366f93df270a473897e5afc03dc486b38a96f751` — `fix(wan): restore DHCP routes from owner manifest snapshot`. Added a lock-protected owner-manifest snapshot API; WAN/IPTV rollback now restores only routes previously recorded for that owner. Added a direct-default capture/delete/re-add C regression and callback workflow/source-checker updates. Exact child CI exposed two stale Python source assertions, being corrected in the follow-up.
- `6fac5c4073162b6d3e3f066c34171469b292dd93` — `fix(wan): validate previous DHCP gateway before route rollback`. Normal WAN saved host/default route cleanup and rollback now require a usable unicast gateway. Added invalid/malformed gateway regression cases.
- `071abab623eb38260ec791b7f9c033c8939523a5` — `fix(wan): validate persisted IPTV DHCP gateways`. Extended strict saved-gateway checks to IPTV BOUND old-default cleanup and IPTV deconfig.
- `16c9de608373164192b1b79b6fa221ade82c05d7` — `fix(wan): validate stored MAN gateway before route cleanup`. MAN teardown validates the persisted gateway before deleting routes.
- `8a1ed24b52a72ee305f8436adf5ced091af8c7a6` — `fix(network): reject unusable static route gateways`. Static routes accept exact `0.0.0.0` as direct/on-link or canonical usable unicast; reject malformed, loopback, multicast, class-E/reserved, limited broadcast and abbreviated aliases. Regression and workflow source contracts were added.
- `2b21b1912383f37f6fc7ecce495cc3aa2e45970a` — `test(network): align gateway regression contracts`. Reconciled the WAN/firewall checkers with the new strict configured/fallback gateway predicate.
- `0d9d70931ea03231e5de1bb1163a92ba332989c0` — `fix(wan): clean up IPTV direct default routes`. Found and fixed a concrete RFC3442 lifecycle bug: IPTV BOUND can install a direct default route with next hop `0.0.0.0`, but strict saved-gateway validation had blocked its later deconfig and failed-transition rollback. Added `dhcp_wan_route_transition_old_gateway_is_valid_or_direct()` and an explicit `allow_direct_gateway` route-context flag. The exception is enabled only in IPTV; normal WAN sets the flag to zero.
- `168482c8d2d2cb48b990e4e0821887d81058850e` — `test(wan): cover IPTV direct gateway cleanup contract`. Checker-only correction: require the direct-aware helper in IPTV BOUND. This fixed the stale source assertion that had failed the preceding commit's WAN DHCP workflow.
- `64838d143f361fc8c39194da3ece41131677dcab` — `fix(wan): preserve MAN classless direct default gateway`. On dynamic MAN, the validated classless route list is installed under the `wanx_` manifest before the separate gateway helper. RFC3442 permits the exact direct next hop `0.0.0.0` for /0; the old helper subsequently rejected that valid snapshot as non-unicast and made BOUND/renew route status fail. Added a checked gateway-route-required policy that skips only the separate unicast gateway/host/DNS route for empty or exact zero, while rejecting malformed/non-unicast non-empty values. Added a GNU89/Werror/ASan/UBSan regression, workflow step and ordering source contract.

- `d7b24bac9353c4cb091b14eec0b41e3c09440167` — `fix(ci): correct WAN gateway test shell continuations`. Corrected escaped shell continuations in the WAN route regression compile step after its first exact-SHA run exposed the malformed command.
- `7685e420f3df58805a35a6b2700940bea4efb8ff` — `test(wan): fix MAN gateway checker function lookup`. Corrected MAN gateway checker function extraction; a subsequent exact-SHA run identified a separate compaction-helper invocation issue, fixed in the following checker alignment.
- `79677b62d731601f40472c2f9a756e511a3ddebf` — `fix(wan): restore old DHCP routes after snapshot failure`. Captured old normal-WAN and IPTV route-option strings in the transition context and replayed them using `control_dhcp_routes()` after incomplete NVRAM rollback. Added a route snapshot restore policy and C regression.
- `8af2ae053bbb130a548058651f083dba91487271` — `test(wan): align DHCP rollback and MAN gateway contracts`. Fixed the MAN gateway checker normalization and extended callback integration assertions for immutable route restoration and normal-WAN/IPTV snapshot wiring.
- `2aaa55a627be0641bb190a1a6303018ecd4b3965` — `fix(lan): restore DHCP routes from pre-transition snapshot`. Added `add_dhcp_routes_from_snapshot()` and changed LAN cleanup/publication failure recovery to replay the captured previous route tuple even when NVRAM rollback was incomplete. Extended the callback integration contract.
- `393b724bfc0f65c3fbf6637b9efdf08f0a27efcb` — `fix(wan): keep IPTV direct defaults with DHCP route owner`. During IPTV rollback, skip the legacy metric-10 default restore if the captured RFC3442/option-249 list already contains direct `0.0.0.0/0`; replay it once through the `manv_` route owner manifest. Added precedence, invalid-input and direct-default regressions plus source integration checks.
- `b4543e49148ee4090267151dc885ec4d51fc6e0c` — `fix(wan): keep classless defaults under shared route ownership`. Retained fix for shared DHCP classless routes: cleanup follows owner manifests and must not remove routes still referenced by another owner. Exact-SHA WAN DHCP callback, WAN route operation and WAN IPv4 tests passed; its XY-C1 job failed before build at ccache package installation (apt could not locate ccache).
- `66b91c82230dc302aaaa31e30114363f06c7fde2` — `fix(wan): restore DHCP routes despite live feature toggle`. Reverted by `816e0e4`: its snapshot-only bypass ignored `dr_enable_x` and could install saved DHCP route strings that had never been installed while the setting was disabled. This is not an accepted source fix.
- `2db4434da559ecf096d262526f7eb341dbe1fa16` and `f404c90c2420cd45e32cd416a33b02eb4a194245` — checker/workflow adaptations to the temporary internal-function split; reverted together with that split.
- `816e0e46d231be42c65367a18b942e93a39fa959` — `revert(wan): preserve DHCP dynamic-route disable semantics`. One atomic eight-file restore to the exact `b4543e4` versions of the WAN source, DHCP policy/test and dependent checker/workflow files. This retains the shared-route-ownership fix while removing the force-replay bypass and its dependent test contracts.
- `313a5a3c1c260081aedba5889b8c62852d3195fa` — `fix(ci): refresh apt index before ccache setup`. Set `update-package-index: true` on the XY-C1 ccache action after exact b454 Actions showed package installation failing before firmware compilation because apt could not locate ccache.
- `f94f2d9b8280156df26ce98ca8e9178ece0d9ded` — `fix(wan): retain unicast classless gateway route lifecycle`. Tightened the helper so only a direct `0.0.0.0/0 via 0.0.0.0` suppresses the separate legacy gateway route. Unicast classless defaults can coexist with metric-1/2/10 gateway routes alongside the metric-0 DHCP manifest route; WAN/IPTV rollback and IPTV deconfig must continue deleting/restoring the distinct legacy route. Added C coverage for matching unicast vs direct defaults.
- `0be2a2b5f781159d5c6470084056df2ce654778a` — `fix(ci): correct direct default helper source boundary`. Removed a stale broad comment and corrected a Python source-checker newline boundary; no route behavior changed.
- `877adb1b08c60159737b2fb8352609092c09d8d2` — `fix(ci): assert direct IPTV default ownership guard`. Updated the stale IPTV deconfig assertion to require the direct-only manifest guard while retaining cleanup of separate unicast defaults.
- `422a360f23afd079f8fdb1dcb7366cbcefc0f679` — `fix(lan): preserve shared direct DHCP default on deconfig`. After `del_dhcp_routes_by_prefix("lanv_", ...)` cleans the owner manifest, skip the second legacy raw `route_del()` only for the exact direct `0.0.0.0` gateway sentinel. This prevents LAN deconfig from bypassing shared-owner accounting while retaining legacy cleanup for valid unicast and upgrade-compatible gateway values. Added policy C regression and checker assertion.


## Verification boundary

### Exact-SHA Actions

- On `f03e014356fb5c9ac0bce596e6a559defc5ca8ff`: start-stop-daemon executable-path regression #48564103136 PASS (GNU89/ASan/UBSan policy test and production `-x` source check); BusyBox procps #48564103022 PASS; process lifecycle inventory #48564103085 PASS; HTTPD security #48564103203 PASS; NVRAM transaction audit #48564103209 PASS; USB hotplug #48564103307 PASS.
- XY-C1 firmware run #48563971694 on production source SHA `609dace69505c19829329da8b2ed863c31039b5d` completed PASS: 56 steps, zero failures; Build XY-C1, TRX output verification and artifact upload all succeeded. Artifact #16414279354, `XY-C1-firmware-609dace69505c19829329da8b2ed863c31039b5d`, 12,994,579 bytes, SHA-256 `c31a03c8672e2525f2f4e9601cb2517ddb184d846e6cefc71ce542e38d29e44d`, expires 2026-12-17. L3 VERIFIED for `609dace`; physical-router L4 NOT VERIFIED.
- Exact `ad8f6839c3f403ebea21447f374cc896a398af3d`: WAN interface teardown #48565233919 PASS; AI handoff #48565233775 PASS; HTTPD security #48565233800 PASS; associated MiniUPnP/802.1x checks PASS.
- AdGuardHome private-snapshot checker correction `845f4bca508b7b6d4791b69ad8395317d7c32a11`: exact config-security #48239307895 PASS. Earlier #48238984700 failed on stale checker SHA at `c78c480`, which incorrectly expected direct public PID-list appends rather than the implemented private staging and complete-generation revalidation.
- AI handoff documentation contract #48567666632 PASS on exact parent main `340d43948dde49acd0a6acd139835a3e10d5307b`; the roadmap dashboard retains the required `AUDITING` marker while recording completed XY-C1 L3 verification and the unperformed router L4 check.
- Exact `ce848e55437a229112e9a79b7cf4c6b4c664bb92`: BusyBox procps stat/parser workflow #48568942686 PASS (all 43 steps, including fuser GNU89/`-Werror`/ASan/UBSan policy execution and production source contract); process lifecycle inventory #48568942456 PASS; AI handoff #48568942480 PASS; associated HTTPD, MiniUPnP, NVRAM, USB, 802.1x and procps checks completed successfully.
- Exact killall5 source commit `a202b14f2840366d923a4e6e9563eee7688bd934`: initial BusyBox procps run #48571282603 FAIL only in the Python source checker (`SyntaxError` from a C-style comment); the new GNU89/`-Werror`/ASan/UBSan killall5 policy compile and execution had already passed. Checker-only follow-up `3b45e82100a817b4382fe099bab80be6b53ee893`: BusyBox procps rerun #48571557314 PASS (45/45 steps); HTTPD #48571557461 PASS. Process lifecycle inventory #48571282498, AI handoff #48571282587, NVRAM transaction audit #48571282668, USB hotplug #48571282524, 802.1x #48571282557 and the listed MiniUPnP regressions PASS. XY-C1 firmware run #48571282517 was still running `Build XY-C1` at this checkpoint; build/TRX/artifact verification remains pending.
- Physical-router L4 has not been performed.

## Mandatory handoff checkpoint

Mandatory handoff checkpoint: The checkpoint is mandatory; a document edit is conditional.

Every session MUST inspect the live repository state and compare it with this handoff before ending. Record any material change in the active task, source baseline, relevant exact-head Actions, verification boundary, blockers, or exact first action. A PENDING run is not a gate on independent work. Re-fetch live `main` and validate the exact SHA; do not infer success from an earlier commit. If every checkpoint fact and the first action are already accurate, conclude the check with no file change and no commit; do not create a no-op commit.
