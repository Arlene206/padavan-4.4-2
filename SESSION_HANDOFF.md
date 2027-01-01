# 2027-01-01 接力状态（恢复 boot mode 读取失败后的 AP listener runtime recovery）

- main parent：1d4d099c6a5f5f736e3f48042be46442e98a64fb；本提交将源码、GNU89 策略回归、firewall source contract、dev_log 和 handoff 原子更新到 main。冻结备份 backup/pre-plugin-overhaul-2026-11-14=72f4f157a084f8184b9597ca5bf334b8080e5807，未改。
- 新修复：启动时 AP/router NVRAM mode read 失败会采用 AP-safe 模式并完成 listener containment，但后续 runtime reconcile 过去直接因 boot read error 返回；即使 live mode 后来恢复为 AP，runtime state 仍为 UNVERIFIED，导致受保护的本地管理监听服务无法恢复。现允许 pre-dispatch reconcile 继续运行；只有 protected/remote/UPnP listener groups 全部 containment 成功才提升状态。已覆盖 AP 恢复 AP_CONTAINED、router 保持 ROUTER_DENIED、unknown live mode 缓存 UNKNOWN_CONTAINED、failed containment 保持 UNVERIFIED。VPN/UPnP 授权仍 fail-closed。
- 修改文件：services.c、firewall_startup_policy.h、tests/firewall_startup_policy.c、firewall-startup-stability.yml、dev_log.md、本文件、REFACTOR_ROADMAP.md。新增 GNU89 测试并将 source contract 放入既有 firewall workflow。
- 无本地 checkout/交叉编译器/路由器；不声明本地编译、固件 L3 或硬件 L4。提交后检查 exact-SHA Firewall Startup、AI handoff、Process inventory、XY-C1 和 DBDC Actions；PENDING 时继续独立任务。
- 当前提交以 parent SHA 1d4d099c6a5f5f736e3f48042be46442e98a64fb 原子更新完整 tree；备份分支 backup/pre-plugin-overhaul-2026-11-14=72f4f157a084f8184b9597ca5bf334b8080e5807 未改。

## 下一项

1. 检查本提交 exact-SHA Firewall Startup 和 AI handoff；若失败，读取完整首个失败 job log 后单独修复。
2. 继续追踪 service restart 与 DNSMasq live-process-dependent DHCP/DNS 数据收敛，或有明确调用链证据的 P1 RC/service-lifecycle 缺陷。

---

# 2027-01-01 接力状态（Samba restart 后 WINS DHCP 收敛）

- main parent：`03a57e2b50a153bef53e20f679a6fbe3c40066cc`；冻结备份 `backup/pre-plugin-overhaul-2026-11-14`=`72f4f157a084f8184b9597ca5bf334b8080e5807`，未改。
- 生产基线 SHA `949083aa53b003f736643635e22fead08aa43722`：XY-C1 Build/TRX/artifact PASS（artifact #18397282429，SHA-256 `ca4465db0a6f72e7e32c1e3f8d214e379d0d5325a897129f75686c5c4afae319`）；DBDC 两板 PASS（Q10Pro #18397702542 SHA-256 `c307c7fb1ef8a166ede7cdfdffdecdc2e2ee9901e8965f5512157f23fc8cf9b3`；836PRO #18396983439 SHA-256 `7e7cf25e677b018c195bb869da973e1980612085117d6f821d25d2400bc89d67`）。这些 artifact 属于旧生产 SHA，不代表 current main。
- `03a57e2...` exact SHA：22 个 push workflow 中 20 PASS、0 FAIL；XY-C1 #53131028171 和 DBDC #53131028104 仍 IN_PROGRESS（Q10Pro job PASS；XY-C1 Build 和 836PRO Build 进行中）。`03a57e2` 的 wireless radio state #53131028037、Process inventory #53131027939/#53131028099、NVRAM transaction boundary #53131028080、AI handoff #53131027981 均 PASS。
- `03a57e2` 修复导出的 legacy `timecheck_wifi()`：单一 NVRAM 事务读取日期/时段，snapshot 读或 close 错误 fail-closed；成功读取后空/坏配置及 system clock 失败保持历史默认行为。
- 本轮定位到 WINS DHCP 一致性缺口：DNSMasq 的本地 option 44 按实时 `nmbd` inventory 决定是否发布；`restart_smbd()` 会 stop 后重新启动 `nmbd`（`run_samba()` 或 `start_wins()`），但 PID1 的 `RCN_RESTART_SMBD` 原来只重启 Samba、不刷新 DNSMasq。若此前 nmbd 崩溃，restart 恢复后 option 44 仍被旧 DNSMasq 配置 omit；若 nmbd 重启失败，旧 option 也可能残留。当前修复在 WINS selector 读取为 enabled、或 selector 状态未知时，且实际 stop/restart 已尝试后，于释放 storage eject lock 后调用 `restart_dhcpd()`，无论 daemon restart 成败均按 post-restart inventory 收敛 DHCP；refresh 失败只在 restart 原本成功时覆盖最终结果，保留首错优先级。
- 无本地 checkout/compiler/router；回归测试与 source contract 由 exact-SHA Actions 执行，不声称本地构建或硬件验证。

## 下一项
1. 检查本提交 exact-SHA Samba share、XY-C1 和 DBDC Actions；FAIL 则按 job log 修复。
2. 继续审查其它 service restart 对 DNSMasq live-process-dependent 记录的收敛路径，不重复已完成 PID1/WAN/wireless 基线审计。

---

# 2027-01-01 接力更新（FRP cron fixture 路径格式修正）

- parent：`b2f9b4eacbe37027cd9056ee4c9a3aede2b3fbb5`。复核上个提交的测试源码时发现两个 resolver 用了双反斜杠 shell printf 格式，结果会在 executable pathname 后附加字面量 `\n`；这会让本应存在的 fixture 被判为不可执行/缺失。
- 已把 frpc/frps fixture resolver 调整为单反斜杠的 newline 输出。仅改测试夹具，不改生产代码；等待最终 exact-SHA FRP Actions。
- 上一个 SHA `a3bb27f9838e91231cd503fbb89e04ac37386ffc`：FRP asynchronous startup 步骤 PASS，但 managed crontab 步骤因缺少 binary fixtures 失败；`b2f9b4...` 新增 fixture 后的 Actions 尚未返回。Process inventory #53122976458 (a3bb27...) PASS，不能替代当前 SHA。
- 无本地 checkout/shell/Python runner；不声称本地测试或设备验证。

## 下一轮第一项

1. 查询当前 cron-fixture 修复 SHA 的 FRP lifecycle exact-head run 和 process inventory。
2. 继续查询旧 Dropbear #53122609565、ZeroTier #53122211635、FRP predecessor #53122851291 的 XY-C1 最终结果；固件 L3 只按同 SHA Build/TRX/artifact PASS 认定。
3. FRP 完整 PASS 后继续新的源码缺陷，不重复已完成的 FRP 可执行预检。

---

# 2027-01-01 接力更新（FRP crontab 测试夹具修复）

## 当前状态

- parent：`a3bb27f9838e91231cd503fbb89e04ac37386ffc`；上一提交的 asynchronous startup regression 已在 #53122976516 的第 10 步 PASS。
- 同一 SHA 的 FRP workflow #53122976516 在第 12 步 `Run FRP managed crontab regression` FAIL。日志表明 archive/extraction suites、lifecycle executable-preflight matrix、其余 asynchronous regression 均已 PASS；crontab suite 在首个有效 `frp_start` 时报 `failed launch did not follow exactly one successful prepare phase`。
- 根因是独立的 cron test harness 只 mock NVRAM 和脚本 runner，没有给新的 enabled-role binary preflight 提供二进制文件 fixture。生产预检正常 fail-closed，并非生产回归。新提交在 `frp_crontab.sh` 创建私有可执行 frpc/frps fixture、覆写路径 resolver；checker 约束两 fixture 和 resolver 存在。
- 同 SHA Process inventory #53122976458 PASS，AI handoff #53122976395 PASS；XY-C1 workflow 未触发到该测试修复提交，固件构建状态不能沿用到新 SHA。
- 无本地 checkout/shell/Python runner，未声明本地测试、固件 Build/TRX 或硬件 L4。

## 下一轮第一项

1. 检查本提交 FRP lifecycle exact-head push workflow 与 process inventory；失败时读取第一处日志修复。
2. 检查旧 Dropbear #53122609565、旧 ZeroTier #53122211635 以及 FRP source SHA 对应 XY-C1 的最终状态；仅同 SHA Build/TRX/artifact 全通过才能记录 L3。
3. FRP 全 suite PASS 后继续下一项独立源码缺陷。

---

# 2027-01-01 接力更新（FRP 回归夹具修复）

## 当前状态

- 当前 parent：`31e2e7acb061c67518f6d9921783064f1f7c17b2`；FRP 生产预检源码已在其上提交，下一提交仅修复测试夹具泄漏。
- Exact FRP workflow `#53122851254`（SHA `31e2e7acb061c67518f6d9921783064f1f7c17b2`）FAIL，失败步骤为第 10 步 `Run asynchronous startup regression`。日志显示新增加的 enabled-role executable matrix 已输出 PASS；随后既有双角色 restart 回归报 `valid restart did not relaunch FRPC`。
- 根因不是生产源码：新测试 loop 最后留下 `TEST_FRPC_ENABLE=0`、`TEST_FRPS_ENABLE=1` 的 server-only NVRAM mock，旧回归期望双角色，fixture 状态未复原。当前修复在旧回归前恢复两个 TEST selector 和内存开关为 1，并让 source checker 强制要求恢复。
- Exact Process inventory `#53122851285` 与 XY-C1 `#53122851291`（同 SHA `31e2e7ac...`）当时仍在运行；需继续查询，不能推断结果。旧 ZeroTier XY `#53122211635`、Dropbear process umbrella `#53122609590`、Dropbear XY `#53122609565` 也仍待最终状态。
- 没有本地 checkout/shell/Python runner；已依赖 Actions 的 shell syntax 和实际脚本输出定位失败。没有声称整套测试通过、固件构建或硬件 L4。

## 下一轮第一项

1. 查询夹具修复提交的 FRP lifecycle 和 Process inventory exact-head Actions。若仍 FAIL，按第一失败日志继续修正。
2. 查询 `#53122211635`、`#53122609590`、`#53122609565`、`#53122851291` 的最终状态；firmware L3 需同 SHA 的 Build/TRX/artifact 全部 PASS。
3. FRP 通过后继续其他独立源码缺陷，不重复已完成任务。

---

# 2027-01-01 接力更新（FRP 可执行文件预检）

> 本节优先于下方现有接力记录；源码基线和 CI 均按 exact SHA 记录，不将旧 SHA 结果转移到新 SHA。

## 当前 Git 与验证状态

- 本提交 parent：`d56dbb3e74a1aa1e8cbfa24e4bc385bca982e7e2`；冻结备份 `backup/pre-plugin-overhaul-2026-11-14` 仍为 `72f4f157a084f8184b9597ca5bf334b8080e5807`，只读。
- 启动协议及 main/备份分支恢复已完成一次，不重复全量审计。没有本地 repo checkout、shell/Python runner 或目标交叉工具链。
- 近期上一接力的 Process lifecycle `#53118303942`、Process inventory `#53118579719`、Redsocks restart `#53118579802` 均 PASS（各自 exact head）。
- ZeroTier 源码 SHA `00557127420b2cff41049c5eed223defe64af9c2` 的 ZeroTier #53122211650、Process inventory #53122211611、HTTPD #53122211676、WAN route #53122211655 均 PASS。该 SHA 的 XY-C1 #53122211635 在最后一次检查仍在 Build XY-C1，Build/TRX/artifact 未完成，不作 L3 声明。
- 并行提交 Dropbear `d56dbb3e74a1aa1e8cbfa24e4bc385bca982e7e2`：Dropbear lifecycle #53122609600、Process inventory #53122609577 PASS；Process umbrella #53122609590 与 XY-C1 #53122609565 当时仍 IN_PROGRESS。其源码是上一 parent 的 fast-forward，不在本 FRP task 中改写。

## FRP 可执行文件启动预检

- `trunk/user/frp/frp.sh` 在共享 `frp_prepare_start_config()` 入口最前面检查已启用角色的 binary；只检查 `frpc_enable=1` 的 FRPC 与 `frps_enable=1` 的 FRPS。拒绝 symlink、非普通文件和不可执行文件，失败返回 127，早于配置发布、watchdog removal、旧 daemon stop。
- `trunk/user/frp/tests/frp_lifecycle.sh` 覆盖 FRPC/FRPS 各自不可执行和 start/restart 两个入口；要求不 prepare、不 launch、不 stop、watchdog 不变，两个原 daemon 持续可验证。另测 disabled peer binary 不可执行时另一角色仍可 restart。
- `scripts/check_frp_lifecycle.py` 约束角色筛选、文件类型/执行位、127 状态传播和回归矩阵。现有 `.github/workflows/frp-lifecycle.yml` 已监听这几个文件。
- 本 FRP commit exact-head Actions 尚需检查；当前未执行本地 shell/Python，未构建固件，未做物理路由器 L4。

## 下一轮第一项任务

1. 先查询本 FRP commit 的 FRP lifecycle workflow 与 Process inventory exact-head push run；FAIL 时读取第一处失败日志并修复。
2. 查询 Dropbear #53122609590/#53122609565 和旧 ZeroTier XY-C1 #53122211635 的最终状态；只有对应同 SHA 的 Build、TRX、artifact 均 PASS，才记录该 SHA 的 firmware L3。
3. 然后继续下一项有源码证据的独立启动/回滚问题。不要重审本轮已完成的 FRP、Dropbear、Aria2、Redsocks、Transmission、AdGuardHome、ZeroTier、MentoHUST、ttyd 和 SCUTClient 切片。

## 提交纪律

每个逻辑任务使用完整 Git tree 和单个 commit；以提交前 live main SHA 为 parent，通过 `force=false`、`expected_sha` 更新 main。禁止 force push、功能分支或 PR；冻结备份绝不修改。

---

# 2027-01-01 接力更新（本节优先于下方历史记录）

> 本节记录本轮已提交的源码与当前验证状态。下方历史接力记录完整保留；发生冲突时以本节的 SHA、Actions 结论和下一项任务为准。

## 当前 Git 基线

- 仓库：`Arlene206/padavan-4.4-2`。
- 本轮代码基线（本次接力文档提交的父 SHA）：`00557127420b2cff41049c5eed223defe64af9c2`。
- 冻结备份 `backup/pre-plugin-overhaul-2026-11-14`：`72f4f157a084f8184b9597ca5bf334b8080e5807`；本轮未写入备份分支。
- 启动协议、接力记录及 `main` / 备份分支状态已在本轮开头恢复和确认一次；后续没有重复做全量恢复审计。
- 没有本地 checkout、shell/Python runner 或目标交叉工具链。本轮没有声称本地执行 shell、Python、GNU89、ASan/UBSan 或完整固件编译。

## 本轮源码切片

- `143229ec518fc201f3f9b0cfb350e21cf804a906`：IAPPD 在 firewall rule 发布后再次核验 daemon 身份；晚退出会触发启动回滚。
- `d50789d9145225a84b7bce58a8d547242227edef`，后由 `735e7f596914dd4489dd63ae8eea7a2690a1748a` 修正测试注入：Adbyby 在 DNS/firewall/hosts 依赖发布后重新核验 daemon，补充晚退出回归。
- `bde6ee815733231735c0bbe5760b3859be9a2686`：MentoHUST 增加 stop 返回失败时保留旧客户端且不启动替代进程的回归。
- Redsocks：`e97b0bee9cba02b961786b25cd2fd9c5cb99f7f6` 增加 restart 前的可执行文件检查；`b3a1658c34df5c4f418ac35baf069c21731bcedb`、`6cd5e4d0bebd465058d7ed3c2fd7106d40467627`、`3ebc48de9cfa7b68298c04470807ba4bc2ee56ee` 依次修正可执行测试夹具与 source checker。
- Aria2：`0b50043aba5b17466ed60bfaf76585c6d5933b6f` 增加直接启动及 restart 的二进制 `-f/-x` 前置检查；`666883c8956406eef46f04471a295f3af3f87862` 修正 fixture 初始化顺序。
- Transmission：`229d7e10dd7f36ff0013c76b0bed38c551215475` 在直接启动和 restart teardown 前检查替代二进制；`2de2a0a038766983abc9dbf561c10bcc05bd0ddd` 简化 source-contract 解析。
- AdGuardHome：`67d8306be1a3f362f0f8e04f06e7883f429c899b` 增加 restart/直接启动二进制预检；`bff0d168dbdbad666a5ead8be69565159d317a0b` 与 `5e0cf52d4a8f2e2f376204e926b54ecbd60178ac` 修正进程与配置安全测试夹具。
- `15d6650ec7dc9fc8ad9268ea93cbd83ea1548bff`：修正 ttyd restart source checker，使其验证真实的 `func_restart()` 事务，而不是旧的一行 dispatch 形式；未改 ttyd 生产源码。
- ZeroTier：`a8c096537eb3dfc66ee5421d422257e15d5dd456` 增加 `PROG` 可执行性预检；`f283ab82211ee9f5ab7bdda4c207359af9833be2` 修正非可执行进程身份夹具；`00557127420b2cff41049c5eed223defe64af9c2` 修复 `start_zero()` 把预检错误码归一化为 1 的问题，并增加缺失/非可执行二进制的 restart 回归。最终检查器同时约束 start 与 locked restart 保留原始状态码。

## Exact-SHA Actions

- IAPPD：`#53119542597`，SHA `143229ec518fc201f3f9b0cfb350e21cf804a906`，PASS。
- Adbyby / Process inventory：`#53119814969`，SHA `735e7f596914dd4489dd63ae8eea7a2690a1748a`，PASS。
- MentoHUST：`#53120177485`，SHA `bde6ee815733231735c0bbe5760b3859be9a2686`，PASS；Process inventory `#53120177493` 同 SHA，PASS。
- Redsocks / Process lifecycle：`#53121013900`，SHA `3ebc48de9cfa7b68298c04470807ba4bc2ee56ee`，PASS。
- Aria2：`#53120782578`，SHA `666883c8956406eef46f04471a295f3af3f87862`，PASS；Process inventory `#53120782603` 同 SHA，PASS。
- Transmission：`#53121362726`，SHA `2de2a0a038766983abc9dbf561c10bcc05bd0ddd`，PASS；Process inventory `#53121299625`，PASS。
- AdGuardHome config security：`#53121786689`，SHA `5e0cf52d4a8f2e2f376204e926b54ecbd60178ac`，PASS；Process inventory `#53121786663` 同 SHA，PASS。
- ttyd checker 变更后的 storage hotplug：`#53121699790`，SHA `15d6650ec7dc9fc8ad9268ea93cbd83ea1548bff`，PASS；HTTPD `#53121699826` 同 SHA，PASS。
- ZeroTier：`#53122211650`，SHA `00557127420b2cff41049c5eed223defe64af9c2`，PASS（shell syntax、bounded lifecycle regression、lifecycle/RC source contracts、WAN-up status contract）；Process inventory `#53122211611` 同 SHA，PASS；HTTPD `#53122211676` 与 WAN route `#53122211655` 同 SHA，均 PASS。
- XY-C1 Firmware Validation `#53122211635` 针对 `00557127420b2cff41049c5eed223defe64af9c2` 仍为 IN_PROGRESS；最近一次轮询已完成大量 host regression，但仍在 “Verify atomic musl sys/queue.h installation”。Build XY-C1、TRX 验证及 artifact 上传尚未完成，当前不能宣称 firmware L3。

## 下一轮第一项任务

1. 先查询 `#53122211635` 的最终结果和 job steps。只有同一 SHA 的 `Build XY-C1`、`Verify TRX output`、artifact upload 都成功，才可标记该 SHA 的 firmware L3；host-only 成功不能替代。
2. 接着针对当前源码继续独立、可复现的生命周期/启动缺陷；优先读源码和现有回归，避免重复审计本轮已经修复的服务。
3. 每个逻辑任务仍执行“修改源码 → 相关测试 → 完整 tree/单原子 commit → expected-SHA 非强制更新 main → 检查 exact-SHA Actions”。PENDING 时推进其他独立任务。
4. 保持冻结备份 `72f4f157a084f8184b9597ca5bf334b8080e5807` 不变；无本地工具链时如实依赖 Actions，不得虚报本地测试、固件构建或硬件验证。

## 验证边界

- 本轮提交的是独立源码切片与其回归/检查器修复；没有部署到路由器，也没有做物理设备验证。
- 5e0 / 15d 上较早的 XY-C1 Actions 虽为 workflow SUCCESS，但 Build XY-C1、TRX、artifact 上传均 SKIPPED，仅 host-only；不属于 firmware L3。
- `#53122211635` 是当前唯一需继续查询的 exact-source XY-C1 目标构建流程；在完成前不作 L3 结论。

---

# SESSION HANDOFF — 2027-01-01 Aria2 restart continuation

## Current repository state
- Repository: `Arlene206/padavan-4.4-2`.
- Atomic Aria2 task parent: `a536cd6de97a681a29e5186ba12e9c45850a07d0`.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`; read-only.
- Startup protocol and branch state were recovered once; do not repeat that audit.
- Root `dev_log.md` contains 115 complete dated records after this slice; preserve the 20–119 window and do not truncate or rotate until 120.
- No local checkout/test runner is available. Do not claim local shell, Python, GNU89, ASan/UBSan or firmware tests.

## Aria2 restart preflight
- Found a service-availability defect in `trunk/user/aria2/aria.sh`: restart called `func_stop()` before reading checked NVRAM selectors `aria_pport`, `aria_rport`, and `http_proto`. A transient read failure could stop a healthy daemon and prevent replacement startup.
- Added `aria_prepare_start_settings()` / `func_restart()`: all three settings are captured before `func_stop()`, `func_start()` consumes the prepared snapshot without re-reading after teardown, and failure/completion clears cached values.
- Added active-daemon read-failure regressions for each selector plus a successful one-read snapshot reuse case. Wired `aria2_nvram_read_fail_closed.sh` into `.github/workflows/aria2-process-identity.yml` and the source checker.

## Exact-SHA CI boundary
- Exact `b667a793...` iperf3 lifecycle #53114816989 PASS, AI handoff #53114816968 PASS, and process inventory #53114816977 PASS.
- Concurrent Shadowsocks fix `bb52eb7...` received checker correction `a536cd6...`; poll its exact-head Shadowsocks/AI/process/XY-C1 Actions separately.
- This Aria2 SHA has no test/CI result until exact-head Actions finish. No local execution is claimed.
- XY-C1 firmware Build/TRX/artifact L3 remains proven only for `cd71a7c5106acbd397b2eeac8cd042b703566d8a`, artifact #18390307464 (13,093,641 bytes; SHA-256 `2badc90bffa2e247ddc055928aa05308cd36ab9d539f3caf6b45e318635622f6`). No physical-router L4 for later commits.

## First task next
1. Fetch live `main` and inspect the exact-head Aria2 process-identity workflow. Diagnose the first failed step/job log and fix only the actual cause in a new atomic commit.
2. Poll Shadowsocks, process inventory, XY-C1 and AI handoff runs on `a536cd6...`; do not transfer outcomes across SHAs.
3. Continue a distinct source-backed service lifecycle/rollback defect after Aria2 is closed; do not re-audit completed WireGuard, DDNSTO, DNS Forwarder or iperf3 work without new evidence.
4. Keep root `dev_log.md` at 20–119 complete dated entries; follow rotation only at 120.

## Commit discipline
One complete Git tree and one parent per logical task. Advance `main` only with `force=false` and the fetched expected SHA. Never force-push or modify the frozen backup.

---
# SESSION HANDOFF — 2027-01-01 continuation

## Current Git state
- Repository: `Arlene206/padavan-4.4-2`.
- Current main parent for Optware Aria2 restart fixture correction: `3cc995f4d46aa6ea214338f77a17cc8a9dafc4e6`.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`; read-only.
- Startup protocol/branch audit completed once; do not repeat without new evidence.
- No local checkout/test runner. Exact GitHub Actions provide shell/Python/GNU89/ASan/UBSan verification.

## Aria2 restart transaction
- Production change is in `8b2ba5b7fb467fd659095f1dbe2464d79c22d2f5`: restart checks and snapshots required NVRAM settings before stopping, then reuses the settings for startup.
- Checker follow-up `6eedb1cb794ee8c33a73a4c05840e9284be03c6a` removed a brittle blank-line dependency. Exact run #53115711238 then showed restart fixture assertions were read from `aria2_process_identity.sh`, while the new cases live in `aria2_nvram_read_fail_closed.sh`. Commit `3cc995f4d46aa6ea214338f77a17cc8a9dafc4e6` explicitly reads the correct fixture into `nvram_test`; exact run #53115847541 must confirm.
 
## Process-inventory failure and fixture repair
- Process inventory run #53115711236 on `6eedb1...` completed preceding C compilation, GNU89, ASan, UBSan, scanner and process regressions, then failed in the Optware controller lock test with `aria2.runner: 71: func_restart: not found`. Its isolated dispatcher fixture stubs start/stop/reload and extracts only the final dispatch; Aria2 now routes restart through a new standalone `func_restart()` and that stub was absent.
- This commit adds a deterministic fixture `func_restart()` which calls `func_stop || return $?` then `func_start`, so the existing stop-failure test can verify status preservation and no restart launch. The Python contract also requires the stub. Exact process-inventory run on this commit is required.


## First task next
1. Check exact `shadowsocks-lifecycle.yml` and AI handoff Actions on this commit. Require lifecycle shell tests, source checker, and docs check PASS; inspect the first failure log if not.
2. Poll XY-C1 run #53114816917 on parent `b667a793...`; the build/TRX/artifact gate is per-source-SHA, so no L3 claim on later commits unless the full exact-source chain passes.
3. Continue one independent source-backed service-lifecycle defect after Shadowsocks closes. Do not re-audit already fixed DDNSTO/DNS Forwarder/WireGuard or the previous PID1/LAN/MiniUPnP work without fresh evidence.

## Firmware evidence boundary
- Exact-source XY-C1 Build/TRX/artifact L3 is verified only for `cd71a7c5106acbd397b2eeac8cd042b703566d8a`, artifact #18390307464, 13,093,641 bytes, SHA-256 `2badc90bffa2e247ddc055928aa05308cd36ab9d539f3caf6b45e318635622f6`.
- No later-source L3 transfer; physical-router L4 has not been performed.

## Commit discipline
One complete Git tree and one parent per logical task. Advance main only with `force=false` and expected SHA equal to current parent. Never modify the frozen backup.

---

# SESSION HANDOFF — 2027-01-01 iperf3 continuation

## Current repository state
- Repository `Arlene206/padavan-4.4-2`; parent for this source slice: `869e4425d50aada9b3fd63d40737f8d10da2adc8`.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807` and is read-only.
- Rolling log window was restored in `869e4425d50aada9b3fd63d40737f8d10da2adc8`; root `dev_log.md` now retains 112 complete dated records. This source task adds the 113th; do not truncate or rotate before 120.

## Active task — Aria2 checked-NVRAM restart preflight
- Source parent: `6eedb1cb794ee8c33a73a4c05840e9284be03c6a`; production behavior remains unchanged in this checker follow-up.
- Aria2 restart snapshots checked `aria_pport`, `aria_rport`, and `http_proto` before stopping a running daemon, then reuses the validated snapshot. Failed preflight clears partial settings and returns before stop/start.
- Exact run #53115521755 on the parent first failed in Python with a brittle function-end boundary; commit `6eedb1cb794ee8c33a73a4c05840e9284be03c6a` relaxed it and all shell syntax checks then passed.
- Exact run #53115711238 on `6eedb1...`: all shell syntax checks PASS; the source checker advanced past restart-body parsing but failed because it looked for the new restart regression marker in `aria2_process_identity.sh`. The marker and all `check_restart_failure` cases are actually in the separate `aria2_nvram_read_fail_closed.sh` fixture. The checker already declared that path in workflow path filters but did not load it as a separate input. Runtime test steps were skipped.
- This correction loads `aria2_nvram_read_fail_closed.sh` explicitly as `nvram_test` and directs the restart assertions to that fixture. Re-run exact-head workflow to close; no local shell/Python tests claimed.

## First task next
1. Verify the AI handoff documentation workflow on the log-recovery commit. The exact b48 run #53114445711 and exact 6767 run #53114533059 failed because root `dev_log.md` was reduced to one/two entries; this commit restores the previous 109-entry root log plus three current records, while preserving all 101 archived shards and `docs/dev-log/INDEX.md`.
2. DNS Forwarder source and test state: NVRAM snapshot preflight commit `b48de3068b3aaab6878b7ab5ef06668a54159163`, plus executable preflight `6767c9111bb2c8d46fa5509b1f12b8f329ad2bd6`. Exact DNS Forwarder workflow #53114445598 on b48 and #53114533113 on 6767 both PASS (shell syntax, lifecycle tests, and source checker).
3. Poll XY-C1 run #53114533058 and other exact-head actions. No firmware L3 unless Build, TRX verification, and artifact upload all pass on one exact source SHA; no physical-router L4 has been performed.
4. Continue another distinct source-backed P1 lifecycle/rollback defect after the handoff check passes. Avoid repeating PID1, LAN identity, MiniUPnP, WAN snapshot, procps, WireGuard, DDNSTO, or DNS Forwarder work without new evidence.

## Commit discipline
Use one complete Git tree and one parent per logical task. Advance `main` only with `force=false` and expected SHA equal to fetched parent. Keep the frozen backup untouched. Pending Actions do not block independent work.

---
# SESSION HANDOFF — continuation snapshot (2026-12-31)

This note supersedes older handoff details only where the current repository state below is newer. Do not repeat the already completed startup audit.

## Git state at this snapshot
- `main` before this handoff commit: `03695473f28f8fc33826bf7272e2af0f90bb8606`.
- Frozen backup branch `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`. Do not modify it.
- The following documentation update is an atomic child of the above main SHA; check the live ref after commit before starting work.

## Completed implementation in this development line
The LAN/DHCP startup identity work now captures the exact configured tuple used for successful LAN bridge setup (`lan_ipaddr`, `lan_netmask`, `wan_route_x`), invalidates stale identity before a new start attempt, and only publishes readiness after bridge interface-up succeeds. Runtime snapshot failures on the startup-bound path fail closed; the legacy NULL-tuple wrapper remains compatible. The live readiness gate rechecks the saved tuple against a consistent NVRAM snapshot and makes mismatch sticky.

Bridge-bound daemon startup paths have been tightened so an already-running process cannot bypass LAN readiness: infosvr, LLTD, networkmap, AP IPTV proxies, and MiniUPnP. MiniUPnP uses a shared live-identity preflight that checks startup NVRAM identity, current LAN IP/netmask/MAC/interface state, then rechecks the startup tuple to catch concurrent configuration changes. The preflight is used for MiniUPnP start, update, restart and firewall-table rebuild. A failed firewall preflight returns before listener suppression/table restore so active mappings are preserved.

Important implementation commits in this line include:
- `37242a0bd3ff8cfe1cff0f667ce5191b989c472e` — persist and revalidate LAN startup identity.
- `9ed860ba18bd73c088ea22d1947ba188ac462157` — move idempotent LAN-bound service checks before process-presence shortcuts.
- `97a6d0624b9b45e2c2718d9631fd6fe0d13a3b8f` — AP IPTV readiness gate and source regression.
- `29adc4290435078ebee3e465c4ba73470eedb76f` — shared MiniUPnP live LAN identity preflight.
- `692d0d30c9603d0c4f7c2460856dcf81f046febd` — preserve UPnP mappings when firewall rebuild preflight fails.
- `862a559fe6707b489a4aeed4b54054d76a87b3c9`, `a61184ebc1c92081edec7a2e217b95cb9159c2d8`, `a7e1c22c65689bedf732f7f841cd4b16a40ed1fc` — update the MiniUPnP/process/WAN source-contract checkers to the shared live-identity helper.
- `9c538876c0550e2d6482af3042d872f5c54f5b3d` — replace the fragile MiniUPnP restart-body parser assertion in the config-stability workflow with a stable function-boundary check.

Other concurrent main-branch work may exist after these commits; always inspect the actual current head and preserve all newer commits.

## CI state and immediate verification
Exact-SHA Actions visible for the main SHA above at snapshot time:
- AI handoff documentation contract: queued (run 53104675332)
- HTTPD Authentication and Security Regression: in_progress (run 53104675285)
- GitHub Actions Workflow File Size Guard: in_progress (run 53104675339)
- XY-C1 Firmware Validation: in_progress (run 53104675302)
- Wireless radio state regression: in_progress (run 53104675303)

A prior `miniupnpd-config-stability` run on `a7e1c22c65689bedf732f7f841cd4b16a40ed1fc` failed in the source-contract step around the restart-preflight assertion. The test was updated in `9c538876c0550e2d6482af3042d872f5c54f5b3d`; that correction must still be verified on an exact-SHA run if the workflow has not been triggered. Do not mark it PASS based on static inspection alone. Earlier failures from stale LAN/WAN/process checker contracts were repaired in follow-up commits; use the newest exact-SHA run logs, not old failures, as the current truth.

No local router firmware or hardware L4 validation was performed in this pass. Build/host regression evidence must come from GitHub Actions; real-device validation remains outstanding.

## First task for the next session
1. Re-read live `main` and poll Actions for the current main/documentation SHA. Confirm the MiniUPnP config-stability workflow actually runs after `9c538876...`; if it did not trigger, make the smallest relevant source/checker-path change that causes the workflow to run, then investigate any FAIL from its logs. Check XY-C1 target build, TRX creation and artifact upload separately; PENDING does not block independent work.
2. After CI triage, continue the P1 PID 1 / startup-recovery slice in `trunk/user/rc/src/init.c`, starting with the existing `pid1_sync_child_wait_policy.h` and `tests/pid1_sync_child_wait_policy.c`. Focus on the remaining process/session/wait contract; do not redo LAN identity or MiniUPnP audits already documented above.

Keep small atomic commits. For every source change, add/update its regression, run the narrow checks, commit one complete Git tree with one parent, advance `main` only with `force=false` and `expected_sha`, then inspect Actions for the exact new SHA. Never claim tests or CI passed without the result.

---

# Cross-session execution mandate

Continue repository work as one persistent developer. Each logical task uses one atomic main commit, tests before commit, and exact-SHA Actions after commit. Pending Actions do not block independent work.

## Current repository state — 2027-01-01

- Main was 3af18a1dd21efdf7cce4c4929569903d86bf10c4 immediately before this LAN startup identity fix. Frozen archive `backup/pre-plugin-overhaul-2026-11-14` remains at `72f4f157a084f8184b9597ca5bf334b8080e5807`; never modify it.
- WAN checker alignment is complete: exact WAN route #53098496633 PASS on SHA 3af18a1dd21efdf7cce4c4929569903d86bf10c4. AI handoff docs #53098496573 and 802.1x #53098496602 PASS. Recheck other exact 3af workflows rather than relying on an earlier PENDING snapshot.
- Exact XY-C1 #53098496607 on SHA 3af was SUCCESS, but Build XY-C1, TRX verification and artifact upload were all SKIPPED; no artifacts were produced. It is not firmware L3 evidence. Production source `4c51c6ac750b4f7335a1bf43005d61e3f728e44b` has DBDC #53095400263 PASS on both JCG boards, but XY-C1 L3 for 4c51 remains NOT VERIFIED until same-source Build/TRX/artifact pass. Older 72803 pass does not validate 4c51; hardware L4 NOT VERIFIED.
- New product defect addressed in this slice: `start_lan()` applies br0 address/netmask/route mode from one NVRAM transaction, then AP DHCP, AP manual and router paths refresh published metadata from a second transaction. An intervening config write could leave physical br0 on the old tuple while runtime `lan_ipaddr_t`/`lan_netmask_t` describes a new tuple. Startup-aware refresh now compares address/netmask/route mode; mismatch returns EAGAIN, marks `lan_interface_start_status` failed and blocks dependent LAN services. Public non-startup `update_lan_status()` and `lan_up_manual()` wrappers preserve their unpinned compatibility behavior.
- Added pure policy tests for exact match, address/netmask/route-mode mismatch, partial expected tuple, empty runtime tuple and legacy all-NULL behavior. `lan-bridge-init-waits.yml` now runs GNU89/-Werror/ASan/UBSan policy regression and `check_lan_runtime_snapshot.py` for the new files.
- Legacy PR #1 is closed/unmerged; OpenSSL3 EVP_MAC/OSSL_PARAM HMAC work needs target OpenSSL/uClibc and secret-handling verification before any port.

## Active task

1. Verify this commit's exact `lan-bridge-init-waits` and dependent Actions. Diagnose first exact failing step; don't claim C/Python success until that step passes.
2. Continue distinct P1 source-level startup/service lifecycle work after LAN snapshot consistency is validated; one reproducible defect and focused regression per atomic commit.
3. Keep XY-C1 L3 for production source 4c51 marked NOT VERIFIED until an exact-source Build, TRX verification and artifact upload pass; DBDC is already PASS both boards.
4. Review PR #1 only for independently verified target-compatible AliDDNS CA/HMAC changes.

## Verification boundary

- This commit changes `net_lan.c`, `lan_dhcp_callback_policy.h`, its C regression, `check_lan_runtime_snapshot.py`, `lan-bridge-init-waits.yml`, handoff and dev log in one complete Git tree/commit.
- In-memory preflight verifies coherent runtime snapshot → exact expected br0 address/netmask/route comparison → mismatch readiness failure → later runtime-mode/gateway metadata publication. Direct AP-DHCP/router refreshes and AP-manual resolver helper receive the original startup tuple. Local C/Python tests are unavailable without a working checkout/toolchain; exact-head Actions are the execution gate.
- WAN route #53098496633 PASS. DBDC L3 on source 4c51 PASS both boards. XY-C1 L3 for 4c51 and physical hardware L4 remain NOT VERIFIED.

## Exact first action for the next GPT

Fetch live main and frozen backup. Inspect exact push Actions for this LAN startup identity regression, especially GNU89/-Werror/ASan/UBSan and `check_lan_runtime_snapshot.py`. Fix the first exact failure, then continue another distinct P1 source defect. XY-C1 #53098496607 was host-only (Build/TRX/artifact skipped); do not call it a firmware build.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Before context exhaustion, every session MUST inspect live main, the frozen backup branch, exact-head Actions, the firmware/hardware validation boundary and the precise first action. A relevant exact-head Action changing from PENDING to PASS/FAIL is checkpoint information. If all checkpoint facts and the first action are already accurate, explicitly conclude the check with no file change and no commit. Do not create a no-op commit.

## Completed work to avoid repeating

- Exact main SHA `e9a7f6385a91637a6ff827dcf187cd0e41928dc1`: storage hotplug #53027855563 success; XY-C1 #53027855530 success; AI handoff #53027855582 success. XY-C1 build/TRX steps: Install build dependencies=success; Verify Firefly configure failures stop the build=success; Build XY-C1=skipped; Verify TRX output=skipped.
- The iperf3 restart source checker now models branch-local RUNNING/UNKNOWN returns correctly: only ABSENT may continue to `func_start`; single lifecycle lock and error preservation remain enforced.


- Exact d164 USB storage hotplug #53025450949 failed in `check_storage_safe_remove.py` at the generic iperf3 wrapper assertion, not in the production daemon. `restart_iperf3()` validates selector/listener policy and delegates to the already serialized `iperf3.sh` launcher, whose restart path performs complete tri-state process inventory before recovery. The current task updates this stale checker contract.

- Exact d164 DNSMasq #53025451274 and replacement 7fd DNSMasq #53026219939 each passed the GNU89 DNSMasq policy and startup regressions before a stale inline source assertion at line 498 required the old `else if (wins_enabled)` form. The live-nmbd DHCP option helper is the intended replacement; update the checker, not the production code.

- d1642d2 gates local WINS DHCP option 44 on a positive nmbd process inventory result, preserves explicit external WINS IPv4, and refreshes DNSMasq after boot WINS startup and `RCN_RESTART_NMBD`. Its GNU89 policy regression passed before a later stale workflow call-count assertion failed; see the active task.
- Exact d1642d22 Actions: Samba share config #53025451333 PASS; Firewall Startup #53025451269 PASS; Process lifecycle inventory #53025450838 PASS. DNSMasq #53025451274 failed only at the old five-refresh-notification count; earlier policy and lifecycle regressions, including the WINS policy unit, passed. Process inventory fail-closed #53025451214 and XY-C1 #53025450947 were IN_PROGRESS; Wireless DBDC #53025451281 and AI handoff #53025451301 QUEUED at last check.

- KMS `_VLMCS._tcp` advertisement is gated on a positive live `vlmcsd` process scan; DNSMasq refreshes after boot daemon gating and runtime firewall revocation. The exact checker-locator correction was validated by DNSMasq lifecycle #53024975776 PASS on f15ebdff.

- The runtime DNSMasq refresh after protected-listener revocation is committed in a71f728; the first exact prior-head DNSMasq run exposed a test-harness locator issue, not a C regression: the checker matched the earlier `start_services_once()` comment rather than its definition. Correct the locator to the full function signature and re-run.

- DNSMasq KMS SRV publication is now tied to a positive live VLMCSD process-inventory result, not merely `vlmcsd_enable`; `start_services_once()` refreshes DNSMasq after the protected-listener-gated daemon start/skip. Exact commit 71ac52e.
- Runtime protected-listener firewall revocation now refreshes DNSMasq after denied policy transitions so a daemon stopped by centralized containment cannot leave a stale `_VLMCS._tcp` SRV record. Refresh failure is propagated independently of containment state; exact replacement-SHA Actions still required.

- The Process lifecycle LAN/WAN restart contract now asserts the result-returning `switch_config_vlan_with_result(0, &switch_bridge_mode)` call and verifies that the selector is passed to `config_soft_bridge_lan()`. It landed in e4cb2d9; its exact Process run #53022722816 was later CANCELLED by the following main push, not PASS.
- The IPv6 sysctl read loop now uses an eight-retry EINTR budget with GNU89 regression coverage and a source contract. Commit fec900 passed exact-SHA WAN teardown #53023067674 and WAN route #53023067827.

- switch_config_vlan_with_result() returns the bridge selector applied by the hardware. The full WAN restart checks its status and passes the same selector to config_soft_bridge_lan().
- config_soft_bridge_lan() reads a coherent later NVRAM snapshot and rejects selector mismatch before interface probe or topology mutation.
- WAN PHY remains quiesced through switch VLAN and software-bridge topology setup; WAN PHY restore is checked before WAN startup.
- Existing WAN bridge setup rollback restores an already-existing bridge UP only when both attempted member detaches are confirmed safe; otherwise it explicitly keeps the bridge down. The GNU89 ASan/UBSan bridge-membership regression passed on 1fbd5f1.
- Existing source contracts cover selector function signatures and the switch/bridge/PHY execution order. The new bridge policy tests cover unsafe existing-bridge reactivation after failed WAN/VLAN detach.
- WAN bridge setup derives desired `isolate_mode` from the current isolation selector and writes it to both WAN and WAN-side VLAN bridge ports, clearing stale mode when BETWEEN is disabled.
- WAN bridge IPv6 rollback now snapshots prior member and secondary-bridge `disable_ipv6` values; local and batch rollback restore only existing interfaces with confirmed safe detach/membership, skip removed VLANs/new bridges, and leave ambiguous members disabled. The GNU89/ASan/UBSan policy test is covered by exact-SHA WAN teardown Actions #53021012479.
# SESSION HANDOFF — 2027-01-01 continuation

## Current Git state
- Repository: `Arlene206/padavan-4.4-2`.
- Parent for this Shadowsocks failover preflight fix: `b667a79376676eff6bfc6fdf2b2a4af618201d64`.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`; read-only.
- Startup protocol and branch inventory were recovered once; do not repeat startup audit.
- No local checkout/test runner available. Exact-SHA Actions are required for shell/Python verification.

## Shadowsocks backup failover correction
- The locked `reserver` action stops the current Shadowsocks proxy and then starts the configured backup node. Previously it called `ssp_close` before `ressp`, which did not read `backup_server` until after teardown. Missing or unreadable backup settings therefore stopped a working primary without a valid replacement.
- Commit `bb52eb7d1e394ce47698407024641facbe36512d` added checked `ss_read_backup_server()` and moved selector capture before close; the immutable selector is passed to `ressp` so it is not read twice. Added regressions for successful snapshot reuse, NVRAM read failure before close, and close failure blocking backup launch.
- Exact run #53115176300 on `bb52eb7...`: shell syntax PASS; startup status, DNSMasq cleanup, process lifecycle, lifecycle-lock action regressions and adblock publication all PASS. The final Python source-contract step failed on one stale assertion that still expected the moved “Backup server is not configured” message inside `ressp`; it now correctly lives in `ss_read_backup_server()`. This follow-up moves only that checker assertion to the new helper. AI handoff #53115176356 PASS; process inventory #53115176319 PASS. Run #53115176314 and XY-C1 #53115176374 were still in progress at last poll.

## First task next
1. Check exact `shadowsocks-lifecycle.yml` and AI handoff Actions on this commit. Require lifecycle shell tests, source checker, and docs check PASS; inspect the first failure log if not.
2. Poll XY-C1 run #53114816917 on parent `b667a793...`; the build/TRX/artifact gate is per-source-SHA, so no L3 claim on later commits unless the full exact-source chain passes.
3. Continue one independent source-backed service-lifecycle defect after Shadowsocks closes. Do not re-audit already fixed DDNSTO/DNS Forwarder/WireGuard or the previous PID1/LAN/MiniUPnP work without fresh evidence.

## Firmware evidence boundary
- Exact-source XY-C1 Build/TRX/artifact L3 is verified only for `cd71a7c5106acbd397b2eeac8cd042b703566d8a`, artifact #18390307464, 13,093,641 bytes, SHA-256 `2badc90bffa2e247ddc055928aa05308cd36ab9d539f3caf6b45e318635622f6`.
- No later-source L3 transfer; physical-router L4 has not been performed.

## Commit discipline
One complete Git tree and one parent per logical task. Advance main only with `force=false` and expected SHA equal to current parent. Never modify the frozen backup.

---

# SESSION HANDOFF — 2027-01-01 iperf3 continuation

## Current repository state
- Repository `Arlene206/padavan-4.4-2`; parent for this source slice: `869e4425d50aada9b3fd63d40737f8d10da2adc8`.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807` and is read-only.
- Rolling log window was restored in `869e4425d50aada9b3fd63d40737f8d10da2adc8`; root `dev_log.md` now retains 112 complete dated records. This source task adds the 113th; do not truncate or rotate before 120.

## Active task
- Found an iperf3 availability gap: `func_restart()` previously called `func_stop()` before `func_start()` checked whether `IPERF3_BIN` was executable. If the replacement binary was removed or lost execute permission, a working server was stopped and restart returned 127.
- This atomic slice adds a shared binary preflight helper used by start and restart, and an active-server regression asserting no signal/launch when the replacement is non-executable.

## Verification boundary
- AI handoff validation #53114678740 on parent `869e442...` PASS; process inventory #53114678739 PASS. DNS Forwarder lifecycle #53114533113 on `6767c911...` PASS. XY-C1 #53114533058 on `6767c911...` was still in progress at the last poll; no later firmware evidence assumed.
- No local checkout or shell/Python/build runner is available. The new iperf3 fixture and POSIX syntax still require exact-head Actions.
- XY-C1 source-build L3 has only been proven on `cd71a7c5106acbd397b2eeac8cd042b703566d8a`, artifact #18390307464 (13,093,641 bytes; SHA-256 `2badc90bffa2e247ddc055928aa05308cd36ab9d539f3caf6b45e318635622f6`). No physical-router L4.

## Exact first action for the next GPT
1. Check the exact-head `iperf3 process lifecycle regression` run for this commit. Inspect the first failed step/log and correct any test or source issue in a new atomic commit.
2. Check the AI handoff documentation workflow for the same SHA, preserving the 20–119 complete root-log entry window.
3. Poll XY-C1 #53114533058 on `6767c911...` to completion, but claim L3 only if Build, TRX verification and artifact upload all pass on that exact SHA.
4. Continue another source-backed lifecycle/rollback issue after iperf3 closes; do not re-audit completed WireGuard, DDNSTO or DNS Forwarder work without new evidence.

## Commit discipline
One complete tree and one parent per logical task; advance `main` only with `force=false` and the freshly fetched expected SHA. Never force-push or modify the frozen backup.

---
# SESSION HANDOFF — 2027-01-01 continuation

## Current Git state
- Repository: `Arlene206/padavan-4.4-2`.
- Current parent for the development-log recovery: `6767c9111bb2c8d46fa5509b1f12b8f329ad2bd6`.
- Frozen backup: `backup/pre-plugin-overhaul-2026-11-14` = `72f4f157a084f8184b9597ca5bf334b8080e5807`; unchanged.
- Startup protocol/branch audit completed once; do not repeat without new evidence.
- No local checkout/test runner is available. Exact-SHA Actions are required; do not claim local shell/Python/GNU89/ASan/UBSan/firmware results.

## WireGuard and DDNSTO status
- WireGuard lifecycle #53113624556 and AI handoff #53113624506 passed on `2b49aa6df1b1bd9fc0adf72cd7bb2f8475c5b0fa`; process inventory fail-closed #53113624731 later completed PASS.
- XY-C1 #53113624567 on `2b49aa6...` passed host-only validation, but Build XY-C1, TRX verification and artifact upload were SKIPPED. No firmware L3 evidence for that SHA.
- DDNSTO production fix `be976ce7b83bb29be90ae83e198b6f1ae9ca6498` preflights executable and identity before restart teardown. Exact lifecycle #53114044951 on `c6c8079bf6e57e19e00bb01ad60a9a0756a54d3c` passed shell syntax, lifecycle tests, and source checker; AI handoff #53114044912 passed.
- DDNSTO checker guard was refined in `bdc0873c6911bc1e6cd3556ce9a8fe491b7f39cc` and checker ordering fixed in `9da84ad127119d2732ac0c47fd6f2ae1d9ebe368`. Exact DDNSTO #53114290778 and AI handoff #53114290719 on `9da84ad...` PASS.

## DNS Forwarder restart preflight — current slice
- Found a service-availability defect in `trunk/user/dns-forwarder/dns-forwarder.sh`: locked `restart` checked `dns_forwarder_enable`, stopped the active daemon, then `func_start()` read `dns_forwarder_bind`, `dns_forwarder_port`, and `dns_forwarder_server`. A checked-NVRAM backend failure in any replacement setting could leave a previously running daemon stopped.
- The source change extracts a complete bind/port/server snapshot before restart teardown and reuses it after a successful stop. Direct start retains checked-read behavior; failed preflight preserves the active process; failed stop clears cached configuration and never starts a second daemon.
- Added lifecycle regressions injecting backend failure for each enable/bind/port/server selector while a daemon is active, asserting no signal and no replacement launch. Successful restart checks each selector is read exactly once. Updated `scripts/check_dns_forwarder_launch.py` to enforce preflight → stop → reuse and rollback function separation.
- The atomic commit changes DNS Forwarder launcher, shell lifecycle test, launch-path checker, `SESSION_HANDOFF.md`, and `dev_log.md`. Exact Actions are pending; no local execution is claimed.

## DNS Forwarder executable preflight follow-up
- Review found one remaining gap in the restart transaction: the prepared NVRAM snapshot did not verify that `/usr/bin/dns-forwarder` was still executable. A deleted or permission-damaged replacement binary could therefore still cause the active daemon to be stopped before `start-stop-daemon` failed.
- This follow-up moves the executable check into `dns_forwarder_prepare_start_config()`, ahead of all checked setting reads and, more importantly, ahead of restart's stop. It adds a regression that removes execute permission from the replacement image and verifies the existing process receives no signal and no replacement launch occurs.
- Exact b48 DNS Forwarder run #53114445598 was in progress at handoff time; poll it and this follow-up's exact-head run separately.

## First task next
1. Verify the AI handoff documentation workflow on the log-recovery commit. The exact b48 run #53114445711 and exact 6767 run #53114533059 failed because root `dev_log.md` was reduced to one/two entries; this commit restores the previous 109-entry root log plus three current records, while preserving all 101 archived shards and `docs/dev-log/INDEX.md`.
2. DNS Forwarder source and test state: NVRAM snapshot preflight commit `b48de3068b3aaab6878b7ab5ef06668a54159163`, plus executable preflight `6767c9111bb2c8d46fa5509b1f12b8f329ad2bd6`. Exact DNS Forwarder workflow #53114445598 on b48 and #53114533113 on 6767 both PASS (shell syntax, lifecycle tests, and source checker).
3. Poll XY-C1 run #53114533058 and other exact-head actions. No firmware L3 unless Build, TRX verification, and artifact upload all pass on one exact source SHA; no physical-router L4 has been performed.
4. Continue another distinct source-backed P1 lifecycle/rollback defect after the handoff check passes. Avoid repeating PID1, LAN identity, MiniUPnP, WAN snapshot, procps, WireGuard, DDNSTO, or DNS Forwarder work without new evidence.

## Commit discipline
Use one complete Git tree and one parent per logical task. Advance `main` only with `force=false` and expected SHA equal to fetched parent. Keep the frozen backup untouched. Pending Actions do not block independent work.

---
# SESSION HANDOFF — continuation snapshot (2026-12-31)

This note supersedes older handoff details only where the current repository state below is newer. Do not repeat the already completed startup audit.

## Git state at this snapshot
- `main` before this handoff commit: `03695473f28f8fc33826bf7272e2af0f90bb8606`.
- Frozen backup branch `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`. Do not modify it.
- The following documentation update is an atomic child of the above main SHA; check the live ref after commit before starting work.

## Completed implementation in this development line
The LAN/DHCP startup identity work now captures the exact configured tuple used for successful LAN bridge setup (`lan_ipaddr`, `lan_netmask`, `wan_route_x`), invalidates stale identity before a new start attempt, and only publishes readiness after bridge interface-up succeeds. Runtime snapshot failures on the startup-bound path fail closed; the legacy NULL-tuple wrapper remains compatible. The live readiness gate rechecks the saved tuple against a consistent NVRAM snapshot and makes mismatch sticky.

Bridge-bound daemon startup paths have been tightened so an already-running process cannot bypass LAN readiness: infosvr, LLTD, networkmap, AP IPTV proxies, and MiniUPnP. MiniUPnP uses a shared live-identity preflight that checks startup NVRAM identity, current LAN IP/netmask/MAC/interface state, then rechecks the startup tuple to catch concurrent configuration changes. The preflight is used for MiniUPnP start, update, restart and firewall-table rebuild. A failed firewall preflight returns before listener suppression/table restore so active mappings are preserved.

Important implementation commits in this line include:
- `37242a0bd3ff8cfe1cff0f667ce5191b989c472e` — persist and revalidate LAN startup identity.
- `9ed860ba18bd73c088ea22d1947ba188ac462157` — move idempotent LAN-bound service checks before process-presence shortcuts.
- `97a6d0624b9b45e2c2718d9631fd6fe0d13a3b8f` — AP IPTV readiness gate and source regression.
- `29adc4290435078ebee3e465c4ba73470eedb76f` — shared MiniUPnP live LAN identity preflight.
- `692d0d30c9603d0c4f7c2460856dcf81f046febd` — preserve UPnP mappings when firewall rebuild preflight fails.
- `862a559fe6707b489a4aeed4b54054d76a87b3c9`, `a61184ebc1c92081edec7a2e217b95cb9159c2d8`, `a7e1c22c65689bedf732f7f841cd4b16a40ed1fc` — update the MiniUPnP/process/WAN source-contract checkers to the shared live-identity helper.
- `9c538876c0550e2d6482af3042d872f5c54f5b3d` — replace the fragile MiniUPnP restart-body parser assertion in the config-stability workflow with a stable function-boundary check.

Other concurrent main-branch work may exist after these commits; always inspect the actual current head and preserve all newer commits.

## CI state and immediate verification
Exact-SHA Actions visible for the main SHA above at snapshot time:
- AI handoff documentation contract: queued (run 53104675332)
- HTTPD Authentication and Security Regression: in_progress (run 53104675285)
- GitHub Actions Workflow File Size Guard: in_progress (run 53104675339)
- XY-C1 Firmware Validation: in_progress (run 53104675302)
- Wireless radio state regression: in_progress (run 53104675303)

A prior `miniupnpd-config-stability` run on `a7e1c22c65689bedf732f7f841cd4b16a40ed1fc` failed in the source-contract step around the restart-preflight assertion. The test was updated in `9c538876c0550e2d6482af3042d872f5c54f5b3d`; that correction must still be verified on an exact-SHA run if the workflow has not been triggered. Do not mark it PASS based on static inspection alone. Earlier failures from stale LAN/WAN/process checker contracts were repaired in follow-up commits; use the newest exact-SHA run logs, not old failures, as the current truth.

No local router firmware or hardware L4 validation was performed in this pass. Build/host regression evidence must come from GitHub Actions; real-device validation remains outstanding.

## First task for the next session
1. Re-read live `main` and poll Actions for the current main/documentation SHA. Confirm the MiniUPnP config-stability workflow actually runs after `9c538876...`; if it did not trigger, make the smallest relevant source/checker-path change that causes the workflow to run, then investigate any FAIL from its logs. Check XY-C1 target build, TRX creation and artifact upload separately; PENDING does not block independent work.
2. After CI triage, continue the P1 PID 1 / startup-recovery slice in `trunk/user/rc/src/init.c`, starting with the existing `pid1_sync_child_wait_policy.h` and `tests/pid1_sync_child_wait_policy.c`. Focus on the remaining process/session/wait contract; do not redo LAN identity or MiniUPnP audits already documented above.

Keep small atomic commits. For every source change, add/update its regression, run the narrow checks, commit one complete Git tree with one parent, advance `main` only with `force=false` and `expected_sha`, then inspect Actions for the exact new SHA. Never claim tests or CI passed without the result.

---

# Cross-session execution mandate

Continue repository work as one persistent developer. Each logical task uses one atomic main commit, tests before commit, and exact-SHA Actions after commit. Pending Actions do not block independent work.

## Current repository state — 2027-01-01

- Main was 3af18a1dd21efdf7cce4c4929569903d86bf10c4 immediately before this LAN startup identity fix. Frozen archive `backup/pre-plugin-overhaul-2026-11-14` remains at `72f4f157a084f8184b9597ca5bf334b8080e5807`; never modify it.
- WAN checker alignment is complete: exact WAN route #53098496633 PASS on SHA 3af18a1dd21efdf7cce4c4929569903d86bf10c4. AI handoff docs #53098496573 and 802.1x #53098496602 PASS. Recheck other exact 3af workflows rather than relying on an earlier PENDING snapshot.
- Exact XY-C1 #53098496607 on SHA 3af was SUCCESS, but Build XY-C1, TRX verification and artifact upload were all SKIPPED; no artifacts were produced. It is not firmware L3 evidence. Production source `4c51c6ac750b4f7335a1bf43005d61e3f728e44b` has DBDC #53095400263 PASS on both JCG boards, but XY-C1 L3 for 4c51 remains NOT VERIFIED until same-source Build/TRX/artifact pass. Older 72803 pass does not validate 4c51; hardware L4 NOT VERIFIED.
- New product defect addressed in this slice: `start_lan()` applies br0 address/netmask/route mode from one NVRAM transaction, then AP DHCP, AP manual and router paths refresh published metadata from a second transaction. An intervening config write could leave physical br0 on the old tuple while runtime `lan_ipaddr_t`/`lan_netmask_t` describes a new tuple. Startup-aware refresh now compares address/netmask/route mode; mismatch returns EAGAIN, marks `lan_interface_start_status` failed and blocks dependent LAN services. Public non-startup `update_lan_status()` and `lan_up_manual()` wrappers preserve their unpinned compatibility behavior.
- Added pure policy tests for exact match, address/netmask/route-mode mismatch, partial expected tuple, empty runtime tuple and legacy all-NULL behavior. `lan-bridge-init-waits.yml` now runs GNU89/-Werror/ASan/UBSan policy regression and `check_lan_runtime_snapshot.py` for the new files.
- Legacy PR #1 is closed/unmerged; OpenSSL3 EVP_MAC/OSSL_PARAM HMAC work needs target OpenSSL/uClibc and secret-handling verification before any port.

## Active task

1. Verify this commit's exact `lan-bridge-init-waits` and dependent Actions. Diagnose first exact failing step; don't claim C/Python success until that step passes.
2. Continue distinct P1 source-level startup/service lifecycle work after LAN snapshot consistency is validated; one reproducible defect and focused regression per atomic commit.
3. Keep XY-C1 L3 for production source 4c51 marked NOT VERIFIED until an exact-source Build, TRX verification and artifact upload pass; DBDC is already PASS both boards.
4. Review PR #1 only for independently verified target-compatible AliDDNS CA/HMAC changes.

## Verification boundary

- This commit changes `net_lan.c`, `lan_dhcp_callback_policy.h`, its C regression, `check_lan_runtime_snapshot.py`, `lan-bridge-init-waits.yml`, handoff and dev log in one complete Git tree/commit.
- In-memory preflight verifies coherent runtime snapshot → exact expected br0 address/netmask/route comparison → mismatch readiness failure → later runtime-mode/gateway metadata publication. Direct AP-DHCP/router refreshes and AP-manual resolver helper receive the original startup tuple. Local C/Python tests are unavailable without a working checkout/toolchain; exact-head Actions are the execution gate.
- WAN route #53098496633 PASS. DBDC L3 on source 4c51 PASS both boards. XY-C1 L3 for 4c51 and physical hardware L4 remain NOT VERIFIED.

## Exact first action for the next GPT

Fetch live main and frozen backup. Inspect exact push Actions for this LAN startup identity regression, especially GNU89/-Werror/ASan/UBSan and `check_lan_runtime_snapshot.py`. Fix the first exact failure, then continue another distinct P1 source defect. XY-C1 #53098496607 was host-only (Build/TRX/artifact skipped); do not call it a firmware build.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Before context exhaustion, every session MUST inspect live main, the frozen backup branch, exact-head Actions, the firmware/hardware validation boundary and the precise first action. A relevant exact-head Action changing from PENDING to PASS/FAIL is checkpoint information. If all checkpoint facts and the first action are already accurate, explicitly conclude the check with no file change and no commit. Do not create a no-op commit.

## Completed work to avoid repeating

- Exact main SHA `e9a7f6385a91637a6ff827dcf187cd0e41928dc1`: storage hotplug #53027855563 success; XY-C1 #53027855530 success; AI handoff #53027855582 success. XY-C1 build/TRX steps: Install build dependencies=success; Verify Firefly configure failures stop the build=success; Build XY-C1=skipped; Verify TRX output=skipped.
- The iperf3 restart source checker now models branch-local RUNNING/UNKNOWN returns correctly: only ABSENT may continue to `func_start`; single lifecycle lock and error preservation remain enforced.


- Exact d164 USB storage hotplug #53025450949 failed in `check_storage_safe_remove.py` at the generic iperf3 wrapper assertion, not in the production daemon. `restart_iperf3()` validates selector/listener policy and delegates to the already serialized `iperf3.sh` launcher, whose restart path performs complete tri-state process inventory before recovery. The current task updates this stale checker contract.

- Exact d164 DNSMasq #53025451274 and replacement 7fd DNSMasq #53026219939 each passed the GNU89 DNSMasq policy and startup regressions before a stale inline source assertion at line 498 required the old `else if (wins_enabled)` form. The live-nmbd DHCP option helper is the intended replacement; update the checker, not the production code.

- d1642d2 gates local WINS DHCP option 44 on a positive nmbd process inventory result, preserves explicit external WINS IPv4, and refreshes DNSMasq after boot WINS startup and `RCN_RESTART_NMBD`. Its GNU89 policy regression passed before a later stale workflow call-count assertion failed; see the active task.
- Exact d1642d22 Actions: Samba share config #53025451333 PASS; Firewall Startup #53025451269 PASS; Process lifecycle inventory #53025450838 PASS. DNSMasq #53025451274 failed only at the old five-refresh-notification count; earlier policy and lifecycle regressions, including the WINS policy unit, passed. Process inventory fail-closed #53025451214 and XY-C1 #53025450947 were IN_PROGRESS; Wireless DBDC #53025451281 and AI handoff #53025451301 QUEUED at last check.

- KMS `_VLMCS._tcp` advertisement is gated on a positive live `vlmcsd` process scan; DNSMasq refreshes after boot daemon gating and runtime firewall revocation. The exact checker-locator correction was validated by DNSMasq lifecycle #53024975776 PASS on f15ebdff.

- The runtime DNSMasq refresh after protected-listener revocation is committed in a71f728; the first exact prior-head DNSMasq run exposed a test-harness locator issue, not a C regression: the checker matched the earlier `start_services_once()` comment rather than its definition. Correct the locator to the full function signature and re-run.

- DNSMasq KMS SRV publication is now tied to a positive live VLMCSD process-inventory result, not merely `vlmcsd_enable`; `start_services_once()` refreshes DNSMasq after the protected-listener-gated daemon start/skip. Exact commit 71ac52e.
- Runtime protected-listener firewall revocation now refreshes DNSMasq after denied policy transitions so a daemon stopped by centralized containment cannot leave a stale `_VLMCS._tcp` SRV record. Refresh failure is propagated independently of containment state; exact replacement-SHA Actions still required.

- The Process lifecycle LAN/WAN restart contract now asserts the result-returning `switch_config_vlan_with_result(0, &switch_bridge_mode)` call and verifies that the selector is passed to `config_soft_bridge_lan()`. It landed in e4cb2d9; its exact Process run #53022722816 was later CANCELLED by the following main push, not PASS.
- The IPv6 sysctl read loop now uses an eight-retry EINTR budget with GNU89 regression coverage and a source contract. Commit fec900 passed exact-SHA WAN teardown #53023067674 and WAN route #53023067827.

- switch_config_vlan_with_result() returns the bridge selector applied by the hardware. The full WAN restart checks its status and passes the same selector to config_soft_bridge_lan().
- config_soft_bridge_lan() reads a coherent later NVRAM snapshot and rejects selector mismatch before interface probe or topology mutation.
- WAN PHY remains quiesced through switch VLAN and software-bridge topology setup; WAN PHY restore is checked before WAN startup.
- Existing WAN bridge setup rollback restores an already-existing bridge UP only when both attempted member detaches are confirmed safe; otherwise it explicitly keeps the bridge down. The GNU89 ASan/UBSan bridge-membership regression passed on 1fbd5f1.
- Existing source contracts cover selector function signatures and the switch/bridge/PHY execution order. The new bridge policy tests cover unsafe existing-bridge reactivation after failed WAN/VLAN detach.
- WAN bridge setup derives desired `isolate_mode` from the current isolation selector and writes it to both WAN and WAN-side VLAN bridge ports, clearing stale mode when BETWEEN is disabled.
- WAN bridge IPv6 rollback now snapshots prior member and secondary-bridge `disable_ipv6` values; local and batch rollback restore only existing interfaces with confirmed safe detach/membership, skip removed VLANs/new bridges, and leave ambiguous members disabled. The GNU89/ASan/UBSan policy test is covered by exact-SHA WAN teardown Actions #53021012479.
