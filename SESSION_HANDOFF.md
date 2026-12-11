<!-- SESSION-UPDATE-2026-12-11-R7 -->
# 2026-12-11 会话接力更新（R7；本节为当前权威状态）

## Current repository state
- Repository: `Arlene206/padavan-4.4-2`.
- 当前 main 源码/测试 HEAD：`a47eb65a44f8f599758f3cf4913dbe1c373d7bb1`，提交 `fix(httpd): reject malformed WAN NAT form values`。本次只做 handoff/log 压缩后，源码 HEAD 仍是该 SHA，main 文档 HEAD 会变成新的 docs commit。
- 冻结备份 `backup/pre-plugin-overhaul-2026-11-14`：`72f4f157a084f8184b9597ca5bf334b8080e5807`；保持不动，禁止推进、重写或 force push。
- 启动协议及分支恢复本对话已执行一次；后续 GPT 直接使用本节，不重复大范围启动审计。
- 多文件逻辑切片使用 Git Data API：所有 blobs → 一个完整 tree → 一个 commit → `force:false` + 精确 `expected_sha` 快进 main。不得逐文件制造半成品提交。

## Active task
- 最新源码修复 `a47eb65a44f8f599758f3cf4913dbe1c373d7bb1` 收紧 HTTPD WAN NAT 表单输入：旧逻辑用 `atoi()` 派生 `sw_mode`，却把未经规范化的 `wan_nat_x` 字符串持久化；例如 `1junk` 可能导致派生状态和原始 NVRAM 值不一致。新 parser 只接受规范布尔字符串 `0` / `1`，并在比较或写入原始值/派生 `sw_mode` 前完成验证；无效值不会部分修改 NVRAM。
- 该修复包含 GNU89 ASan/UBSan 回归和 HTTPD/router-mode source-order contract；本地回归在提交记录中标记 PASS。不要重复实现或改写这项修复，先看 exact-head Actions。
- 本对话之前的已通过源码切片：NVRAM compaction scratch allocation/atomic caller compatibility（R5）；networkmap refresh 的 ESRCH / generation race（R6）。除非有新的失败证据，不重审这些项目。

## Verification boundary
- 当前源码 SHA `a47eb65a44f8f599758f3cf4913dbe1c373d7bb1`：
  - Router mode NVRAM update failure regression #48712765355：COMPLETED / SUCCESS。
  - Process inventory and lifecycle #48712765637：COMPLETED / SUCCESS。
  - Process lifecycle inventory #48712765435、HTTPD security #48712765419、NVRAM transaction boundary #48712765472、USB storage hotplug #48712765412，以及本轮已检查到的 MiniUPnP、FRP、AdGuardHome、WAN sysfs、802.1x、HTTPD shared-file/command-safety 检查：COMPLETED / SUCCESS。
  - AI handoff documentation contract #48712765449：COMPLETED / FAILURE，唯一已读日志原因是 `SESSION_HANDOFF.md` 68,323 bytes 超过 65,536-byte hard limit；不是源码回归。本 R7 将压缩根 handoff，并保留旧记录在 Git 历史中。
  - XY-C1 Firmware Validation #48712765394：最后核对仍为 IN_PROGRESS，job `149739886853` 运行于 `Build XY-C1`，`Verify TRX output` 和 artifact upload 尚 PENDING；当前 run artifacts 列表为空。不得把 started/in-progress 写成固件 PASS。
- 最近一次完整固件 L3 证据是前一源码 SHA `cd2fba1011466228747e4a3df15c39bff19b11a6` 的 XY-C1 run #48711590743：Build XY-C1、TRX verification、artifact upload 均 SUCCESS；artifact #16486941472，`XY-C1-firmware-cd2fba1011466228747e4a3df15c39bff19b11a6`，12,999,904 bytes。该证据只对应 cd2fba SHA；a47 SHA 的 build 必须单独核实。
- 实机路由器 L4 验证从未在本会话执行，仍 NOT VERIFIED。CI/固件 artifact 不等于真实设备验证。

## Exact first action for the next GPT
1. 立即重查 XY-C1 run #48712765394：Build 是否完成；若成功，检查 Verify TRX output 和 artifact upload 的 step 结论，并通过 run artifacts 列表确认 artifact 非空；若失败，读取 job `149739886853` 的 logs 定位真正错误。
2. 检查本次 handoff docs commit 的 exact-head AI handoff validation；上一次 #48712765449 因 handoff 超过 64 KiB 失败，必须用新 SHA 确认 PASS。
3. 然后继续 `REFACTOR_ROADMAP.md` 中尚未关闭且有具体调用链/可复现后果的 P1 RC/WAN/service-lifecycle 缺陷；不要把审计本身当作终点，也不要重复本节已关闭的 NVRAM/networkmap 切片。

# Cross-session execution mandate
每次对话都是同一开发者的下一段连续工作时间。不要问用户下一步做什么，不要只写计划。清晰缺陷应执行源码修改、针对性回归、必要验证、one atomic main commit，并检查对应 SHA Actions。PENDING 不阻塞独立任务；FAIL 需要定位并修复。Before context exhaustion，提前提交安全切片并留下准确接力状态。Never force push。

## Mandatory handoff checkpoint
Mandatory handoff checkpoint: The checkpoint is mandatory; a document edit is conditional.

Every session MUST inspect the live repository state and compare it with this handoff before ending. A relevant exact-head Action changing from PENDING to PASS/FAIL is material checkpoint information. A PENDING run is not a gate on independent work. If all checkpoint facts and the first action are already accurate, explicitly conclude the check with no file change and no commit; do not create a no-op commit.

---

## Superseded checkpoint excerpts (R6/R5/R4 retained below)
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
 
# 
## Historical archive pointer
- The superseded historical body removed from this active root is preserved in Git history as the pre-compaction `SESSION_HANDOFF.md` blob `66753c8424b9c91fd09c68c6397581defb7f28c6` (present in the parent tree at `a47eb65a44f8f599758f3cf4913dbe1c373d7bb1`). Earlier handoff shards remain indexed by `docs/handoffs/INDEX.md`. No new routine snapshot archive was created.
