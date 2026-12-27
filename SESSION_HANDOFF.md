# 2026-12-27 接力检查点 — Samba errno regression 重跑

当前父 SHA：`8e1b3459694c350f8fdad39366e3406568d4b939`。冻结备份仍固定为 `72f4f157a084f8184b9597ca5bf334b8080e5807`，不修改。

## 近期提交与状态

- `3124122fb9c3261ff27a3b6560bbdff8f02fd885`：Storage unmount checker 定位修复；Exact-SHA Storage #52130739805 PASS。
- `c74abef3546330d2748eaa1b9835c39e13fe26b4`：Firefly/Transmission/Aria stop errno 修复；Storage #52131435388、Aria2 #52131435298、Transmission #52131435373 PASS。Process fail-closed #52131435407 的最终 checker 曾被旧 Inadyn assertion 阻断，现已更新。
- `8d1ad6be1d5f0c9973efa5a903697de1ec8aa840`：`restart_nmbd()` errno preservation 生产修复与回归；Samba #52131991856 因两个新增 Python assertion 多写一个右括号而 SyntaxError，未进入 assertion evaluation。
- `ee4ac936ec9e709c72531a32f15737da674580d6`：Process lifecycle Inadyn checker 已改为检查实际的 status/errno precedence contract；Process fail-closed #52132193561 在最后查询时仍 in_progress。
- `8e1b3459694c350f8fdad39366e3406568d4b939`：修正两处 Samba workflow checker Python 语法；该 SHA 的 push run 集合未出现 Samba run，因此追加一个有意义的 C regression test 更新来重新触发 suite。
- 历史 `92dea87` 的 WAN DHCP callback、WAN route、LAN bridge、AP/router、watchdog、NVRAM、Process inventory、XY-C1、Wireless DBDC suites 均已查到 PASS。c74 的 XY-C1/DBDC 仍须确认终态。

## 本次回归增强

- `samba_daemon_policy.c` 现在模拟 operation errno 被 snapshot release 与 storage lock release 连续覆盖，并确认最终 restore 回操作错误。
- 此提交本身不改生产行为；与修正后的 Samba source checker 一起触发 exact-SHA 重跑。

## 下一步

1. 检查新 SHA Samba share configuration exact-head Actions；若 SyntaxError 已消失，确认 GNU89/ASan regression 和所有 source-order assertions 完整 PASS。
2. 检查 `ee4ac93` Process fail-closed 的 exact-SHA 运行，确认 DDNS checker 修复后无后续旧断言。
3. 检查 `8d1ad6b` Process inventory / Process fail-closed / NVRAM / XY-C1 / DBDC 的终态；查询 c74 的 XY-C1/DBDC 终态。
4. 继续 caller-backed service lifecycle errno/rollback review，针对新发现的路径实施源码修复与回归，不重复已确认闭环的 Storage wrapper、MiniUPnP、DNSMasq、WAN DHCP 和 AP route。
5. 无完整 local checkout；不声称本地 GNU89/MIPS/TRX 或实机测试。无同 SHA Build + TRX verification + artifact upload，L3 不闭环；无实机证据时 L4 为 NOT VERIFIED。

---

# 2026-12-27 接力检查点 — Samba checker 语法修复 / DDNS checker 更新

当前本次提交的父 SHA：`ee4ac936ec9e709c72531a32f15737da674580d6`。备份分支 `backup/pre-plugin-overhaul-2026-11-14` 保持固定 SHA `72f4f157a084f8184b9597ca5bf334b8080e5807`，不修改。

## 已提交工作与 CI

- `3124122fb9c3261ff27a3b6560bbdff8f02fd885`：Storage unmount checker 函数定位修复，Exact-SHA Storage #52130739805 PASS。
- `c74abef3546330d2748eaa1b9835c39e13fe26b4`：Firefly/Transmission/Aria stop errno 修复。Storage #52131435388、Aria2 #52131435298、Transmission #52131435373 PASS；Process fail-closed #52131435407 最后失败于 Inadyn lock-finish 的 stale checker assertion，已由后续 checker 修复覆盖；XY-C1 #52131435305 与 DBDC #52131435353 后续仍需确认。
- `8d1ad6be1d5f0c9973efa5a903697de1ec8aa840`：`restart_nmbd()` errno preservation 源码修复、C regression、source checker；Samba #52131991856 FAILED at Python syntax before evaluating the assertions. 本提交仅修复两条 assertion 的额外右括号，不改产品源码。#52131991817 process fail-closed、#52131991849 process inventory 等在当时仍 running。
- `ee4ac936ec9e709c72531a32f15737da674580d6`：Process lifecycle checker 把 Inadyn `saved_errno` 旧断言改为当前 status/errno 归一化契约。Process fail-closed exact-SHA run #52132193561 刚触发，状态 Pending。
- 历史 `92dea87` 的 AP/router、WAN DHCP callback、WAN route、LAN bridge、watchdog、NVRAM、XY-C1 与 Wireless DBDC 已查到 PASS；Process fail-closed 旧 run #52130580603 属于 MiniUPnP checker 旧断言，现已由 helper-aware assertion 修复。

## 下一步

1. 检查此提交的 Samba workflow exact-SHA run；应先通过 Python 源码检查，再执行 C policy build/运行。若继续失败，按第一个失败步骤日志修复。
2. 检查 `ee4ac93` 的 Process lifecycle fail-closed 与其他 triggered runs，确认 Inadyn checker 修复是否闭环。
3. 重查 `8d1ad6b` 仍在跑的 process inventory / fail-closed / NVRAM / XY-C1 / DBDC 等精确 SHA 结果；PENDING 不算 PASS。
4. 继续 caller-backed service lifecycle errno/rollback 审查；不重复已完成的 Storage wrapper、MiniUPnP、DNSMasq、WAN DHCP/AP route 切片。
5. 无完整 local checkout，不得声称本地 GNU89、MIPS/TRX 或实机测试。无同 SHA Build + TRX verify + artifact upload，不标记固件 L3；无硬件证据，L4 为 NOT VERIFIED。

---

# 2026-12-27 接力检查点 — Samba errno / DDNS lifecycle checker

本节为当前有效检查点。当前提交父 SHA：`8d1ad6be1d5f0c9973efa5a903697de1ec8aa840`。冻结备份 `backup/pre-plugin-overhaul-2026-11-14` 固定在 `72f4f157a084f8184b9597ca5bf334b8080e5807`，保持只读。

## 最近源码提交与状态

- `3124122fb9c3261ff27a3b6560bbdff8f02fd885`：Storage unmount checker 使用函数完整定义签名；Exact-SHA Storage daemon stop errno #52130739805 PASS（GNU89 policy C binary + source checker）。
- `c74abef3546330d2748eaa1b9835c39e13fe26b4`：Firefly / Transmission / Aria public stop wrapper 修复 errno 经 storage lock release 丢失；Storage #52131435388、Aria2 #52131435298、Transmission #52131435373 PASS。Process lifecycle fail-closed #52131435407 的所有 C/host checks 通过，最终 integration checker 因 DDNS lock finish 旧断言失败；XY-C1 #52131435305、Wireless DBDC #52131435353 当时仍 pending。
- `8d1ad6be1d5f0c9973efa5a903697de1ec8aa840`：新增 `restart_nmbd()` operation errno 保存，跨 inventory/config/reload 日志、snapshot release 与 storage unlock 恢复；新增 Samba regression 和 checker 断言。Samba run #52131991856 和该 SHA 的其他 push Actions 在最后检查时均 queued/pending，尚无 PASS 结果。
- Process fail-closed 历史失败定位清楚：#52130580603（92dea）是 MiniUPnP checker 仍要求旧的 `int saved_errno=errno`，生产代码实际用 `miniupnpd_operation_errno(operation_status, errno)`；此 MiniUPnP checker 已在此前 helper-aware commit 修复。#52131435407 (c74) 则同类 stale check 位于 `inadyn_lifecycle_lock_finish()`，本次仅修 checker 断言，生产 Inadyn errno 逻辑保留。
- `92dea87adc20eb14c1744ab108025a38cfbcf5cf` 的 AP/router、WAN DHCP callback、WAN route、LAN bridge、watchdog、NVRAM 等关键 suite 均有 PASS 记录；XY-C1 #52130580203 与 Wireless DBDC #52130580518 在最后可见结果仍 pending，需要重查。此历史 SHA 的 Process fail-closed FAIL 为 stale checker，不能当产品逻辑失败。

## 本次 checker 修复

- `scripts/check_process_lifecycle_integration.py`：把 `inadyn_lifecycle_lock_finish()` 的旧 unconditional errno capture 断言替换为真实 contract：success/positive-status/negative-status precedence、capture-before-release、release failure fallback 和最终 errno restoration。
- 这是 checker-only 变更；新 exact-head Process lifecycle run 必须验证，不能将 c74 的旧 FAIL 直接标为 PASS。

## 下一步

1. 检查本次 DDNS checker 修复提交的 Process lifecycle fail-closed exact-SHA Actions；如 FAIL，读取首个失败日志并按新证据修。
2. 检查 `8d1ad6b` Samba share configuration stability exact-SHA run，确认 `restart_nmbd()` 回归与 source-order assertions PASS；不要以 queued/pending 当作完成。
3. 查询 c74 XY-C1 / Wireless DBDC 及 92dea XY-C1 / Wireless DBDC workflow 终态；有未完成 build 时继续独立调用点审查，不干等。
4. 继续从 RC/service lifecycle 的直接 stop caller 深挖可复现的 errno/rollback 问题；避免再审已确认闭环的 Storage wrappers、MiniUPnP、DNSMasq、WAN DHCP 与 AP route slices。
5. 当前无完整 local checkout；不声称本地 GNU89、MIPS/TRX 或实机测试。L3 需要同一 production SHA 的固件构建、TRX 验证与 artifact 证据；无设备证据时 L4 保持 NOT VERIFIED。

---

# 2026-12-27 接力检查点 — Samba nmbd restart errno 修复

本节为当前有效基线。写入前 live `main` 为 `c74abef3546330d2748eaa1b9835c39e13fe26b4`；冻结备份 `backup/pre-plugin-overhaul-2026-11-14` 为 `72f4f157a084f8184b9597ca5bf334b8080e5807`，保持只读。源码只在 main 上通过完整 tree 原子提交。

## 最近完成与验证

- `3124122fb9c3261ff27a3b6560bbdff8f02fd885`：修复 Storage unmount source checker 用短签名 + `rindex()` 命中调用点的问题。Exact-SHA Storage daemon stop errno #52130739805：GNU89 policy binary PASS、source checker PASS。
- `c74abef3546330d2748eaa1b9835c39e13fe26b4`：修复 Firefly、Transmission、Aria 三个 public stop wrapper 在释放 storage lock 后丢失 stop errno 的问题；Storage daemon stop errno #52131435388 PASS，Aria2 #52131435298 PASS，Transmission #52131435373 PASS。其它已完成 Actions 见该 SHA 记录；XY-C1 #52131435305、USB hotplug #52131435313、Wireless DBDC #52131435353、Process fail-closed #52131435407 在最近检查时仍运行中。
- `92dea87adc20eb14c1744ab108025a38cfbcf5cf`：恢复 AP manual-mode gateway route cleanup。WAN DHCP callback #52130580556、WAN route #52130580540、LAN bridge #52130580646、AP/router #52130580406 均 PASS；Process inventory #52130580259 PASS。旧观察中的 Process fail-closed、watchdog、NVRAM、XY-C1、DBDC 终态待重新检查。
- 已检查 `services_ex.c` 的 DNSMasq、nmbd、MiniUPnP 直接 `kill_services()` 调用，既有 errno capture / cleanup policy 基本完整，无需重复修改。

## 本次源码与回归

- 发现 `restart_nmbd()` 的真实 errno 丢失：inventory/config/smbd reload 等失败路径先调用日志；统一出口释放快照和 storage lock 后直接返回，可能覆盖或清除原始 errno。
- 本次原子修复：各失败分支在诊断前捕获 errno；在 snapshot release 与 storage unlock 后恢复；storage lock acquire 诊断路径也恢复错误。新增 Samba C policy regression 与 exact-source 顺序检查。
- 新 SHA Samba Actions 尚待验证；不得提前宣称 PASS。未改变 restart 顺序或 daemon identity/postcondition gate。

## 下一步

1. 检查本次提交的 Samba share stability exact-head Actions；FAIL 时读取首个失败步骤和日志，按证据修复。
2. 查询 `c74abef` 的 Storage、Process inventory 和 Process fail-closed 相关 Actions 终态。
3. 重查 `92dea87` Process fail-closed、watchdog、NVRAM、XY-C1、Wireless DBDC 的最终状态；L3 只认可同一生产 SHA 的 Build + TRX verification + artifact upload 全 PASS；没有设备验证时 L4 保持 NOT VERIFIED。
4. 继续 caller-backed RC/service lifecycle 审查，从 Samba WINS/restart 和公共 stop wrapper 延伸至 `services.c` 中尚无专属 regression 的 direct `kill_services()` caller；追踪失败操作、日志、rollback 和资源清理后的 errno，仅修复执行路径证据明确的问题。
5. 当前无完整 local checkout；不声称本机执行 GNU89/MIPS/TRX/ASan。Host regression 以 exact-SHA Actions 为准；不外推旧 SHA 固件 L3 到当前整合树。

---

# 2026-12-27 接力检查点 — Storage checker 函数定位 / LAN route cleanup 验证

本节为当前唯一有效接力检查点。写入前 live `main` 为 `92dea87adc20eb14c1744ab108025a38cfbcf5cf`；当前产品源码基线为同一 SHA（该提交恢复了 AP manual-mode gateway route cleanup）。冻结备份 `backup/pre-plugin-overhaul-2026-11-14` 为 `72f4f157a084f8184b9597ca5bf334b8080e5807`，已核实且保持只读；没有触碰任何历史 work refs。

## 当前 main 与近期源码变化

- `92dea87` 是当前 main；它在 LAN stop errno 重构后恢复了 AP gateway route deletion，避免 AP manual-mode 在切换/teardown 时遗漏旧 default route。删除失败会在日志前保存 errno，并在 AP teardown rollback 中恢复原因。
- 该修复来自前一 SHA `1e37bea64f29b8e1b4db86a342d35caf08cbece7` 的 WAN DHCP callback 失败证据：GNU89/Werror/ASan/UBSan policy binaries 均通过，但旧 source contract 因预期 AP gateway route cleanup 而失败；源码审查确认 cleanup block 曾在前次控制流重构中丢失。当前 SHA #52130580556 的 WAN DHCP callback 和相关 LAN/WAN suites 正在运行，必须等 exact-head 结果确认后再关闭此项。
- 旧 PR #1 已 closed、未 merged；其有效 CA trust/HMAC helper 已包含在 main 更完整实现中，不从落后分支整批回灌。
- 冻结备份 SHA `72f4f157a084f8184b9597ca5bf334b8080e5807` 与主线不同，按用户要求永久保留；不得修改、合并、重命名或删除。

## 最近精确 SHA Actions

- Storage daemon stop errno #52130197567，HEAD `82945f006c7d665526fb814f1835cb179916b57e`：GNU89 policy binary PASS；source checker FAIL，定位到 `umount_stor_path_range()` 的 source block 提取错误。
- 根因已确认是 checker locator，不是产品源码：`body()` 使用 `source.rindex(signature)`；短签名 `umount_stor_path_range(` 最后命中下游调用，而不是定义。
- 本次原子修复改用唯一函数定义前缀 `umount_stor_path_range(disk_info_t *disks_info,`，只改 `scripts/check_storage_service_stop_errno.py` 中的 source-contract 定位；政策 C 测试和产品源码不变。新 SHA 的 Storage run 待检查。
- 当前 `92dea87` 其他相关 push Actions 在最近检查时仍为 PENDING：WAN DHCP callback #52130580556、WAN route #52130580540、LAN bridge settle #52130580646、AP/router #52130580406、Process inventory #52130580259、Process fail-closed #52130580603、XY-C1 #52130580203；其它已触发的 MiniUPnP/HTTPD/AI/802.1x workflows 也在队列或运行中。它们只对 `92dea87` 有效，不可用旧 SHA 结果替代。

## 下一步（严格顺序）

1. 检查 THIS COMMIT 的 Storage daemon stop errno push run；若 FAIL，读取首个失败 job log 并按实际 source-contract/测试原因修复；若 PENDING，不等待。
2. 检查 `92dea87` 的 WAN DHCP callback #52130580556、WAN route #52130580540、LAN bridge settle #52130580646 和 AP/router #52130580406。特别确认 AP gateway cleanup 恢复通过，不把旧 SHA 的 WAN DHCP FAIL 倒算成当前 SHA 失败或成功。
3. 恢复 P1 caller-backed RC/service lifecycle review：从 `trunk/user/rc/src/services_ex.c` 尚未有专属回归保护的 `kill_services()` / lifecycle-wrapper 调用点继续，追踪 stop status/errno 保存、日志、rollback 与返回值；只实施可由调用链和失败注入证明的缺陷。已完成 FTP/Samba、DNSMasq、WAN PPP 和 LAN teardown errno 切片不重复审计。
4. 当前环境没有完整本地 checkout；host regressions 以 exact-head Actions 为证据。当前整合源码树没有新的 MIPS/uClibc Build/TRX/artifact 证据，固件 L3 未验证；没有实机 L4 结果。旧 SHA `4310a2e` 的 L3 不能外推到当前整合树。

---

# 2026-12-27 最新接力检查点 — DNSMasq errno 回归 / RC service lifecycle

本节是当前唯一有效接力基线；live `main` 在本次原子修复前为 `566a4b6374d469d9975f31f01416edae774c219b`。冻结备份 `backup/pre-plugin-overhaul-2026-11-14` 保持 `72f4f157a084f8184b9597ca5bf334b8080e5807`，只读且未修改。

## Main 与近期源码进展

- 从上一检查点 `6d3bcc4ce6e9925b260bdb497f8eb72311aa7108` 到修复前 main 共前进 18 commits、0 behind；比较结果包含产品源码，不可沿用旧 `4310a2e4` 固件 L3 结论覆盖当前整合源码树。
- 最近已完成并有回归/契约保护的具体更改包括：logger 启动 errno 保存（`7ffb008`）、HTTPD stop/restart errno 保留（`5d96a7c`、`3a08ecc`）、telnetd restart stop errno（`62b19c0`）、MiniUPnP stop errno（`465ea2e`）、Inadyn stop errno（`b118911`）、DNSMasq stop/lock errno（`2d2c311`、`566a4b6`）；另含 WireGuard 未标记 orphan policy fail-closed 回归，以及 Shadowsocks NAT hook 顺序和 POSIX arithmetic 修正。相应 checker/fixture 绑定已在后续提交修正。除新证据显示回归外，不要重复打开这些已完成切片。
- 旧 handoff/roadmap 中的 DHCPv6 NoBinding、PID 1 SIGCHLD polling、802.1X saved errno、detect_internet EINTR 等完成项仍关闭；本轮不要重复审计。

## Exact-SHA Actions（修复前 main SHA 566a4b6）

- DNSMasq lifecycle stability regression #52125965617：FAIL，唯一失败步骤为 `Compile and run DNSMasq restart policy regression`。断言要求 `dnsmasq_stop_result_errno(0, EBADF, EIO, ENOSPC) == ENOSPC`，但 helper 的既定契约是正数 operation status 优先，因此正确结果为 `EIO`；这是错误测试期望，不是生产源码故障。前面同 job 的 DNSMasq staging、XUPnP pair、NVRAM option、DHCP integer、DNSMasq snapshot 等步骤均 PASS。
- 本次同一原子提交同时修正 `trunk/user/rc/src/tests/dnsmasq_restart_policy.c` 与 `.github/workflows/dnsmasq-lifecycle.yml` 中的同一断言契约，产品源码不变。提交后必须以 live main SHA 查找 push Actions，确认 DNSMasq suite 的完整回归与 source checker 均 PASS。
- 同 SHA 已完成 PASS：DNSMasq split-DNS reload #52125965346、Samba #52125965318、Inadyn #52125965576、Manual DDNS #52125965371、AI handoff #52125965339、LAN bridge settle #52125965654、MiniUPnP signal #52125965661、Workflow Size Guard #52125965394、miniupnp atomic config #52125965615、AP/router #52125965659、Firewall #52125965672、VPN server #52125965612、WAN route #52125965622、Process inventory #52125965662、WAN DHCP #52125965610、NVRAM audit #52125965411、Service ESRCH #52125965370。
- 修复前仍在运行：Process fail-closed #52125965620、HTTPD security #52125965726、XY-C1 firmware #52125965382、Wireless DBDC #52125965669。它们只对 SHA 566a4b6 有效；不能替代新提交 SHA 的对应验证。

## 下一项与边界

1. 先读取 live main，检查本次原子提交 exact SHA 的 DNSMasq lifecycle regression 和 source-contract Actions；FAIL 时读首个失败 job log 并修正，PENDING 不阻塞独立工作。
2. 然后继续 P1 caller-backed RC/service lifecycle review：从 `trunk/user/rc/src/services_ex.c` 中尚未有专属回归覆盖的 `kill_services()` / lifecycle wrapper 调用点继续，追踪 status 与 errno 从 stop helper 到上层 caller 的保存、日志、rollback 和返回值；只修复能由实际调用链和失败注入证明的缺陷。已修正的 logger/HTTPD/telnetd/MiniUPnP/Inadyn/DNSMasq 切片不要重复修改。
3. 当前环境没有完整本地 checkout；本轮只运行了聚焦的 GNU89 + `-Wall -Wextra -Werror` + ASan/UBSan errno-policy harness（PASS），完整仓库回归由 exact-head Actions 执行。未执行当前整合树的 MIPS/uClibc build、TRX artifact 或设备验证；旧 SHA `4310a2e` 的固件 L3 不能外推到当前树，未声明 L4。
4. 旧 PR #1 已 closed、未 merged；检查过的 AliDDNS CA trust bootstrap 与 HMAC helper/test 功能已存在于当前 main 的更完整实现中，不要从其严重落后的分支整批回灌。冻结备份保持只读。

---
---

# 2026-12-27 最新接力检查点 — DHCPv6 / PID 1 / RC service lifecycle

本节是最新状态，优先于本文后续历史检查点。当前 `main`：`72bc5ce2bf4d098cd44ef50eff54a5d345a4b0dc`。冻结备份 `backup/pre-plugin-overhaul-2026-11-14`：`72f4f157a084f8184b9597ca5bf334b8080e5807`（已核实只读、未修改）。

`main` 相对固件生产源码基线 `4310a2e4fedeb52cc4dded401c86cd278c70caac` 仅前进 2 个提交；Compare API 显示变更文件为 `SESSION_HANDOFF.md`、`dev_log.md`、`scripts/check_process_lifecycle_integration.py`。因此本检查点后的产品固件源码仍与 4310 完全一致；后续 CI checker 修复没有改变固件输入。

## 本轮原子提交

- `3ba4a7c7f0e95cdcbc0dcb56e2ef455dc583206e` — DHCPv6 NoBinding 恢复先确保 IA watchdog，再进入 `IAS_REQUEST` / queue Request；timer 分配失败时保留 RENEW/REBIND 状态，让 retained Reply 可重试。增加策略回归和 source-order checker。
- `dc28c4252e98ad3f3c39dac0befde59a759e1449` — SIGCHLD handler 安装失败时启用 PID 1 周期性 child reaping；只有 handler 已安装且 signal mask 恢复后才能关闭 polling。增加策略 helper、单测和源码契约。
- `e869dc6b5f9a1256216262a9a8bcc04e3c8c6ca4` — 修正 polling fallback 在无 console、wait mask 构造/恢复失败及 recovery shell 启动失败路径中可能 continue/starve child drain 的问题。
- `f178d76116f5f7c9fed604b9fda4938fc38b77e0`、`3288becffbe3d95cbccd309766cd3608a92f79da`、`c74f0ca3c14176dac80123adc45fa5b2aa06ef7f` — 修正 PID 1 boot/HTTPD/notification/RStats source-contract 的旧函数签名、源文件位置和多行空白匹配。
- `41e522dda49aa6bf724e2871d75c6bfbfab14efb` — 修复 `start_services_once()` 两个 802.1X startup failure diagnostic 传入常量 0、丢弃已捕获 errno 的问题；WL/RT 现在分别传入保存的 `wl_auth_start_errno` / `rt_auth_start_errno`。
- `4452aacec33985a38b45d5184d50ed05e92a15dd` — 为 `rc_service_start_failure_errno(-1, EACCES)` 增加负状态码 + 保存 errno 回归断言。
- `72bc5ce2bf4d098cd44ef50eff54a5d345a4b0dc` — 修复 `scripts/check_process_lifecycle_integration.py` 的过期断言：它仍期待 `rc_service_start_failure_errno(status_var,0)`，而生产代码已正确使用 `errno_var`。这是 CI contract 修复，不改产品 C 源码。
- 协作会话还提交了 `8cda801147d35551663769ff20ea8b84b48c8319`、`961ca68da22fabf4aa1bc7da82d371cef9fb45ae`（mdev workflow contract），以及 `4310a2e4fedeb52cc4dded401c86cd278c70caac`（detect_internet connect EINTR 时使用有界 fresh-socket retry）。这些都已包含在当前 main，不要覆盖。

## 精确 SHA Actions 结果

- `3ba4a7c`：WAN DHCP callback #52115828819、Process inventory #52115828756、DHCPv6 IA publication #52115828766、HTTPD #52115828765、NVRAM audit #52115828784、USB hotplug #52115828775、XY-C1 #52115828840 均 PASS。
- `3288bec`：RStats notifier、HTTPD、Workflow Size Guard、AI handoff 共 4 项全部 PASS。
- `41e522d`：802.1X boot rollback #52118859718、Process inventory #52118860027、HTTPD #52118860095、多项 daemon lifecycle/DNS/WireGuard/LLTD/FRP/ZeroTier 等均 PASS；XY-C1 #52118859741 和 DBDC #52118859964 也最终完整成功。
- `4452aace`：Process inventory #52119097978、AP/router #52119097986、WAN route #52119097998、HTTPD #52119097995、MTD #52119098008、NVRAM #52119098025、USB hotplug #52119098002 均 PASS。XY-C1 #52119097977 的 workflow 成功但只做 host-only，Build/TRX/artifact 步骤 SKIPPED。Process fail-closed #52119098038 总体 CANCELLED；但 job #161159660488 的 `Compile and run RC boot service status aggregation regression` 步骤在取消前已明确 SUCCESS，故 `service_start_status.c` 的 `(-1,EACCES)` 断言确实执行并通过。不要把 job 总体 CANCELLED 误记成该 C 测试未执行。
- `4310a2e`：WAN IPv4 #52119389162、AI handoff #52119389128、detect_internet singleton #52119389086、detect_internet signal #52119389119、NVRAM audit #52119389188、Workflow Size Guard #52119389133、AP/router #52119389067、Process inventory #52119389120、HTTPD #52119389140 均 PASS。Process fail-closed #52119389122 曾因旧的 errno source assertion 失败；该 checker 已在 72bc 修复，且 72bc exact-head 对应 workflow 已 PASS。
- 固件闭环：XY-C1 run #52119389186 在生产源码 SHA `4310a2e` 上完整 SUCCESS；Build XY-C1、TRX output verification、artifact upload 三步均 SUCCESS。产物 #17980109403，名称 `XY-C1-firmware-4310a2e4fedeb52cc4dded401c86cd278c70caac`，大小 13,050,123 bytes，尚未过期。这满足该板型本轮 firmware L3（源码构建 + TRX 校验 + artifact 归档）；未做实机 L4。
- Wireless DBDC run #52119389142：JCG-Q10Pro / `BOARD_MT7915_DBDC` build、TRX verify、artifact upload 全部 SUCCESS；JCG-836PRO / `BOARD_MT7615_DBDC` 截至本次检查仍在 Cross-build firmware，TRX/artifact 尚 pending。不要把整个 DBDC run 登记为完成。
- 当前 main exact SHA `72bc5ce`：Process inventory/lifecycle #52119872201、HTTPD #52119872022、Service lifecycle ESRCH #52119872045、LLTD daemon lifecycle #52119872112 全部 PASS。

## 验证边界与下一项

- 本环境没有完整本地 checkout；源码改动通过 GitHub Git Data API 以完整 tree/commit + expected SHA、force=false 更新 main。没有声称在本机完成 GNU89/ASan/UBSan、MIPS 构建或设备验证。上面提到的 C regression 执行来自所列 GitHub Actions 步骤。
- 下一位 GPT 第一动作：读取 live main 和备份 ref；检查 DBDC #52119389142 的 JCG-836PRO 是否结束，成功时确认 TRX verification 与 artifact upload 均 PASS，失败时先读该 job 首个失败日志。
- 随后继续 P1 RC/service lifecycle caller-backed 源码审查。已关闭的 DHCPv6 NoBinding watchdog、PID 1 SIGCHLD polling、RStats notifier、802.1X saved-errno 和其 source checker 不要重复审计。每个新缺陷按修改源码→测试→原子提交→exact-SHA Actions 推进。
- 无已确认的实机 L4 结果。保持冻结备份只读。


---

# 2026-12-27 接力更新 — DHCPv6 IA、无线 AP、Shadowsocks 与精确 SHA 状态

本记录的代码验证基线为 `3207259f3e556cbfd9d6b027d374ebf82943a2da`；本次接力文档将以单个 Git tree/commit 原子更新，下一位 GPT 启动时仍须重新读取 main ref。冻结备份 `backup/pre-plugin-overhaul-2026-11-14` 保持 `72f4f157a084f8184b9597ca5bf334b8080e5807`，只读、不移动、不覆盖。

## 本轮逻辑提交
- `64b38c47188ed0895e64ae2ffcfac364af3218de` — 修复 RStats compact-source guard 的不可满足断言。
- `aac43c87fe2b56e2b5a561aee7849b9c7c57a5db`、`5bf4bf5535eda1555ad748f870413bdcb4b3b99c`、`755f4cd4d764986aadd1933239a8925074f351da` — 主 AP M2U/不确定 bring-up 失败时执行接口 down 回滚；MLME 状态发布失败时不启动主 AP；guest 与无线 workflow source contract 跟进。
- `66daf8c22cce61b82bb71fdc5b5bc14cf7311e91` — 修复 Shadowsocks `gen_include()` 从全表快照和 nat/mangle 专用快照重复收录规则的问题；加入 AWK 错误注入、last-good 文件保留及 runtime restore 唯一性检查。
- `e9b91d027d088c797a763c683f8f4dae6ad26af5` — 对齐 Process checker 的 RStats SIGHUP compact-source assertion。
- `dddea3da19b1aa046f8ad8e189af01ca8f816b6b` — `update_ia()` 不再忽略 authentication 参数更新失败和 invalidated IA 的 `remove_ia()` cleanup 失败；将错误合入 Reply 结果，令失败 Reply 保持可重试。
- `3207259f3e556cbfd9d6b027d374ebf82943a2da` — 修复 DHCPv6 source-order checker 的多行调用匹配；产品 C 源码相对 `dddea3d` 未改变。

## 精确 SHA 验证
- `3207259f`: DHCPv6 IA publication/delegated-prefix regression #52114707610 PASS（GNU89/Werror、ASan/UBSan C 回归及 source checker）；AI handoff docs #52114707651 PASS。
- `dddea3d`: Process inventory/lifecycle #52114566322 PASS；USB storage hotplug #52114566410 PASS；NVRAM transaction audit #52114566305 PASS。
- `dddea3d`: XY-C1 Firmware Validation #52114566284 仍 IN_PROGRESS，停留在 Build XY-C1；TRX verification 与 artifact upload 尚未完成，不能声称 L3。
- `755f4cd4`: Wireless radio state #52112653858 PASS。
- `66daf8c2`: Shadowsocks process lifecycle #52113125398 PASS。
- 当前没有实机 L4 结果。代码测试来自 GitHub Actions；本环境没有完整本地 checkout，未声称本地 MIPS/TRX 编译。

## 下一项第一任务
1. 继续检查 XY-C1 #52114566284（head `dddea3d`）直到结束；若 FAIL，读取失败 job log 修复；只有 Build、TRX verification、artifact upload 同一生产 SHA 全部 PASS 才能登记 L3。
2. PENDING 不阻塞其他独立工作。下一项代码审查从 roadmap P1 的 RC/PID 1 / service lifecycle 调用链继续，寻找新的可复现 caller-backed 错误，不重复审计本轮已关闭的 AP rollback、Shadowsocks nat/mangle restore 和 DHCPv6 `update_ia()` 两条错误路径。
3. 每项仍按完整 tree + 单一原子 commit + `expected_sha`、`force=false` 更新 main；备份分支始终只读。无明确缺陷时不要为凑提交改代码。

## 验证边界
- DHCPv6 首轮 `dddea3d` run #52114566318 仅因 checker 对多行 helper 调用使用 raw literal 断言而 FAIL；checker 在 `3207259` 归一化后，最终 exact-head run #52114707610 PASS。不能把首轮 FAIL 隐去，也不能把修 checker 的 PASS 倒算成产品代码新编译。
- Storage/NVRAM/Process 通过的是 `dddea3d`；`3207259` 仅更新 checker 与文档，没有改变该生产代码。
- L3/L4 按同一生产 SHA 的真实 Build/TRX/artifact 和实机证据分别认定。

## Mandatory handoff checkpoint
The checkpoint is mandatory; a document edit is conditional. Re-read live refs and exact-head Actions, record the first concrete next action, and leave accurate files unchanged when no material information has changed.

---
---

# 2026-12-27 最新接力检查点

## 当前 main / CI
- 当前父 SHA：`dc0cc5bc67869d0be61183cdb938d64ae66ae94b`；上一项 DHCPv6 IA cleanup race 修复已通过 DHCPv6 IA publication #52098933715、Process lifecycle #52098933690、AI handoff #52098933716、WAN DHCP callback #52098933749、HTTPD #52098933896、802.1x #52098933755、MiniUPnP 六项及 NVRAM audit #52098933713。
- XY-C1 Firmware Validation #52098933752 当时仍在运行；USB storage hotplug stability #52098933759 已报 failure，待读取 job log 定因，未当作本轮源码失败或成功。
- 冻结备份 `backup/pre-plugin-overhaul-2026-11-14` SHA `72f4f157a084f8184b9597ca5bf334b8080e5807`，未触碰。

## 本次 APCLI rollback fail-closed 修复
- 明确缺陷：APCLI startup 后置步骤失败时，`wireless_apcli_start_fail()` 会尝试 bring-interface-down；若 down 失败，策略保留 bridge membership，避免在 interface 仍 up 时提前 detach。但 `init_bridge()` 只记录 APCLI startup failure，不把 rollback completeness 计入 `bridge_setup_status`；桥 up gate 因而仍可能通过。guest rollback 管理 guest AP，不保证清理 APCLI。
- 修复区分“APCLI 启动失败但 rollback 已完成”和“rollback 未完成”：内部 APCLI startup 实现独立返回 interface-down/detach cleanup status，原 public API 保持兼容；`init_bridge()` 仅当 cleanup status 非零时阻止 br0 up。可选 APCLI startup 失败但成功清理，不会阻断有线 LAN。
- 增加 policy regression 和无线 workflow source-contract assertions。新 SHA exact-head Wireless/XY-C1 Actions 待检查。无本地 MIPS/TRX/硬件验证。

## 下一项第一任务
1. 检查新 SHA 的 Wireless radio state、XY-C1 和父提交 USB hotplug failure 的具体 job log；PENDING 时继续其他独立任务。
2. Wireless host regression PASS 后，review LAN bridge bootstrap 其他 optional-interface rollback paths，只修有明确证据的 failed cleanup exposure。
3. XY-C1 Build/TRX artifacts 才能标记 firmware L3；实机 L4 独立。备份分支只读。

## 验证边界
- 无本地完整 checkout；本次做源码/策略/CI 静态契约修改与 pre-commit checks。未声称 GNU89、ASan/UBSan、MIPS Build/TRX 或硬件通过。
- 本次 exact-head Actions 待运行。

---

# 2026-12-27 最新接力检查点

## 当前 main / exact-SHA CI
- 当前父 SHA：`beed5a48a9d76981d4582a7aa72fe65166f1611b`（`test(rc): preserve IAPP stop return assertion`）。
- 父 SHA 所有 11 个触发的 Actions 工作流均 PASS，包括 Process lifecycle #52098145388、AI handoff #52098145408 和 Workflow Size Guard #52098145404；MiniUPnP 相关六项、802.1x、HTTPD 也均 PASS。
- 冻结备份 `backup/pre-plugin-overhaul-2026-11-14` 仍为 `72f4f157a084f8184b9597ca5bf334b8080e5807`，未触碰。

## 本次 DHCPv6 IA cleanup 缺陷与修复
- 明确缺陷 A：`remove_ia()` 因内核地址/委派前缀删除失败而保留 IA，并将 `ia->cleanup_pending` 置 1；但 `get_ia()` 原先仍会按相同 IAID 复用此 IA，`update_ia()` 可接受迟到 Reply、重新发布前缀。其后 `iapref_timo()` 会因父 IA 的旧 cleanup 标记再次调用 `remove_ia()`，把新租约也清理掉。现在 cleanup-pending IA 在 `get_ia()` 被拒绝复用，返回 EBUSY 使 client6_recvreply 保留/重试 Reply，直到旧 IA teardown 完成。
- 明确缺陷 B：独立前缀删除失败设置 `sp->cleanup_pending`；若后续 Reply 成功重新安装/协调同一前缀，旧标记原先从未清零。尤其无限 valid lifetime 会移除旧 retry timer，使 main-loop timerless cleanup 把已恢复租约当作残留对象删除。现在仅在所有 downstream/NA 地址协调成功后清除该前缀的旧 cleanup 标记；失败仍保留标记。
- 新增策略与回归：拒绝复用 teardown 中 IA；验证失败的 lease apply 保留 cleanup 标记、成功 apply 清除标记。Process/AI 父 SHA 已 PASS；本次 DHCPv6 IA workflow 将由生产源、policy test 和 checker 改动触发。没有完整本地 checkout；本地 GNU89/ASan/UBSan 与 MIPS/TRX 尚未执行/验证。

## 下一项第一任务
1. 首先检查本次提交 SHA 的 DHCPv6 IA publication workflow、AI handoff docs 和 exact-head 相关 Actions；对失败按首条 traceback 修复。
2. 如果 host Actions PASS，继续 DHCPv6 callback/renew/rebind 与 WANv6 生命周期中未关闭的独立缺陷；不要重复已修复的 IA expiry timer、DUID、pktinfo、release cleanup、shutdown drain 或 DHCP route ownership。
3. 随后需要同一生产源码 SHA 的 XY-C1 Build、TRX verification、artifact upload 才能标记 L3；实机仍单独是 L4。保持 backup 分支只读、每个任务单独原子提交。

## 验证边界
- 当前父 SHA Process/AI 等 11 个 Actions 均 PASS；新 SHA exact-head CI 待运行。
- 本次修改按真实控制流静态验证：get_ia 在更新 serverid/IA 状态前拒绝 cleanup-pending 对象；update_ia 对 EBUSY 保留 Reply；prefix cleanup 标记只在成功完成全部 lease reconciliation 后清除。
- 无本地完整 checkout；未声称 GNU89/ASan/UBSan、MIPS Build/TRX 或硬件验证通过。

---

# 2026-12-27 最新接力检查点

## 当前 main 与 CI
- 当前父提交：f2d040ea7d99d7d15963196f148710e262b9f1cf（test(rc): preserve IAPP stop command literal in CI）。
- 精确 SHA Process lifecycle run #52097604483（job 161090803232）在 step 132 的 LAN startup error propagation 检查失败，首个 traceback 为内嵌 Python line 322。
- 前一项 line 318 的命令断言已被父提交修正并通过；新失败是另一个同类断言：iappd_stop_compact = "".join(iappd_stop.split()) 删除了全部空白，checker 随后仍在 compact 字符串中查找含空格的 "return status;"。生产函数 services.c::stop_ralink_iappd_script() 确实执行 return status;，其 errno capture 和 system wait-status normalizer 顺序正确。
- 本次仅将 return statement 断言改为检查原始函数体 iappd_stop，保留 errno capture / normalizer / errno publication 等 compact 检查；未改产品 C 源码。对从 GitHub 取得的真实函数体执行同等静态断言检查通过；不代表本地编译或 Actions 已通过。
- 父 SHA AI handoff #52097604568 PASS；Workflow file size guard #52097604475 PASS；MiniUPnP、HTTPD、802.1x 等本 SHA 独立回归工作流均 PASS。Process 失败只在嵌入式 Python source assertion。
- 冻结备份 backup/pre-plugin-overhaul-2026-11-14 SHA 72f4f157a084f8184b9597ca5bf334b8080e5807 未触碰。

## DHCP route ownership caller 审查
- 已检查 route_add()/route_del() positive errno-style 返回、control_dhcp_routes()、MAN/WAN teardown、wan_dhcp_delete_old_dhcp_routes()、wan_dhcp_restore_old_routes()、IPTV bound/deconfig 与 transition rollback。
- 这些已查看的主要 caller 都读取 helper 返回的 status 并以 first-error 聚合；cleanup 失败保留 manifest row/lease metadata，transition 删除失败时恢复旧地址和 route inventory。当前没有证据证明 caller 忽略 positive status 或错误依赖 ambient errno。
- 未将未经证实的 IPTV EEXIST / default-route ownership 假设改成 idempotent success：DHCP owner manifest 明确不认领 untracked pre-existing route；非 manifest 的 metric-10 default route 还由后续 teardown 独立删除，贸然吞掉 EEXIST 会改变 route ownership 语义。暂不做 speculative change。

## 下一项第一任务
1. 检查本次新 SHA 的 Process lifecycle 与 AI handoff exact-head Actions；如 Process 再失败，读取首条因果 traceback，按真实源码修 checker 或产品缺陷。
2. 若 Process 通过，转向 REFACTOR_ROADMAP 尚未关闭的下一项网络/生命周期缺陷；不要再重复 DHCP route ownership 主路径审计和已关闭的 WDS/APCLI/DBDC、PID1 wait/reap、PID-file ENOENT/procfs UNKNOWN、setsid identity、shutdown storage gate。
3. 每个源码逻辑任务先测试，再以完整 Git tree + 单一 commit、expected SHA 与 force=false 更新 main。备份分支始终只读。

## 验证边界
- 无完整本地 checkout；本轮无本地 GNU89 / ASan / UBSan / MIPS/TRX build 或实机结果。
- 本次只验证从 GitHub 源码提取的 IAPPD function body：raw return status; 与 compact errno/normalizer 断言一致；新 SHA exact-head Actions 待核验。
- Firmware L3 / 硬件 L4 未验证。

---
# 2026-12-27 最新接力检查点

## 当前提交与 CI
- 当前开发父提交：`3fa0e60aa930e14724a5695633c3fac470d3ef69`。
- Process lifecycle run #52097067727（job `161089085863`，head SHA 精确匹配）在 156 steps 的最终集成脚本中失败，traceback 指向内嵌 Python line 318。
- 根因：`services.c::stop_ralink_iappd_script()` 实际代码将原始 `system("/usr/bin/iappd.sh stop")` wait status 保存为 `wait_status`，立即捕获 `wait_errno`，使用 `rc_service_system_command_status()` 归一化；workflow checker 却对 `iappd_stop_compact` 检查仍含空格的 C 字符串字面量 `"/usr/bin/iappd.sh stop"`。压缩删掉了字面量内部空格，属于 checker 过时断言。
- 本次只把这条命令检查改为对原始 `iappd_stop` 精确匹配；errno capture、normalizer、return status 的 compact 断言保持。没有产品 C 源码修改。
- 同 SHA 独立 AI handoff run #52097067677 PASS；其他独立工作流也均 PASS（见 Actions）。Process 其余前序步骤已通过，失败只在该检查断言。
- 冻结备份 `backup/pre-plugin-overhaul-2026-11-14` 未修改。

## WAN6 / DHCP route ownership 检查进度
- 已复核 `net.c::route_manip()` 和 `route_add()/route_del()`：错误时以正 errno-style status 返回（包括 socket/ioctl/参数错误）；成功返回 0。调用者应读取返回 status，而不是依赖 `errno` 副作用。
- `dhcp_route_ownership_cleanup_snapshot_ex()` 中 shared owner 只移除当前 owner reference；route delete 失败保留 manifest entry；manifest pre-publish save 失败会逆序 restore 已删除 route；parent-dir fsync 在 rename 后失败会返回错误，不能假设旧 manifest 仍在。WAN transition wrapper 会检查返回 status 并走 rollback；目前未确认产品行为缺陷。
- 下一步继续逐个检查 WAN / IPTV cleanup 调用是否忽略 route helper 返回状态、或者错误用 `errno` 取代返回值；若无可观察缺陷，继续其他独立网络生命周期任务。

## 下一项第一任务
1. 检查本次新 SHA 的 Process lifecycle 与 AI handoff exact-head Actions；如果 Process 仍失败，读取首个 traceback/log 并按实际 C source 修正。
2. 完成 DHCP route ownership cleanup caller 审查：确认 `wan_dhcp_delete_old_dhcp_routes()`、`wan_dhcp_restore_old_routes()`、`control_dhcp_routes()` 及 IPTV route teardown 都传播 positive status；没有确证不改产品代码。
3. 继续 REFACTOR_ROADMAP 中尚未完成的网络状态/路由边界；不要重审已关闭的 WDS/APCLI/DBDC、PID1 wait/reap、PID-file ENOENT/procfs UNKNOWN、setsid identity、shutdown storage gate。
4. 每次写入前刷新 live `main`，以完整 Git tree + 单一 commit，expected SHA + `force=false` 更新；冻结备份只读。

## 验证边界
- 当前没有完整本地 checkout；没有本地 Python/C/GNU89、ASan/UBSan 或 MIPS build 结果。
- 父 SHA Process 失败只由 IAPP stop checker 对命令字符串内部空格的错误压缩匹配触发；本修复的新 SHA exact-head Actions 待核验。
- 没有本轮 XY-C1 Build/TRX/artifact 或实机证据；Firmware L3 / 硬件 L4 未验证。


---

# 2026-12-27 最新接力检查点

## 当前提交与 CI
- 当前父 SHA：`84ef1978255cfb715769e1d23156c3054a7459d1`（`test(rc): compare lifecycle source offsets consistently`）。
- Process lifecycle run #52096048743（job `161085785317`）在 156 steps 中仅最后的共享库/RC integration boundary 检查失败；首个 traceback 位于 `scripts/check_process_lifecycle_integration.py:5508`：检查器寻找 `hddtune_status = system(...)`。实际 `rc.c::notify_rc()` 保存 `hddtune_wait_status = system(...)`，立即捕获 errno，通过 `rc_service_system_command_status(wait_status, errno)` 归一化，再以三字段日志记录并合并 action result。
- 根因是另一条遗留 checker 契约错误地把 `system(3)` 的 raw wait status 当作普通 service-start return status；不是产品 C 源码缺陷。本次修正 HDD tuning 调用变量、command normalizer、三字段诊断及参数顺序断言。
- 同 SHA AI handoff run #52096048806 PASS。Process 155 个前序步骤均通过，只有最后一项旧 checker 断言失败。
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14` 保持原 SHA `72f4f157a084f8184b9597ca5bf334b8080e5807`；本轮没有触碰备份。

## WAN6 路由状态审查
- 已检查 `net_wan6.c` 的 DHCPv6/native route、6rd prefix 和 SIT endpoint route cleanup 主路径，以及 `wan6_native_route_policy.h`、`wan6_sit_route4_policy.h`、`dhcp_route_ownership.h`、`wan6_teardown_policy.h` 等 helper 和相应 tests。
- 当前没有已证实的产品路由残留/错误删除问题：native route rollback 逆序清理、保留失败 entry 供重试、保存 first status/errno；SIT endpoint route 记录仅在成功 delete/已不存在后清除，删除失败保留记录；DHCP manifest 按 service owner 严格持久化，shared route 只解除单 owner reference，失败 delete 保留行，manifest publish 失败则回滚已删 route。
- 下一轮可继续深入 `dhcp_route_ownership_cleanup_snapshot_ex()` 的清理失败/manifest publish rollback errno 传播及其 WAN/IPTV caller；当前没有对该问题作出缺陷结论，不要凭推测改代码。

## 下一项第一任务
1. 检查本次新提交 exact-head Process lifecycle 和 AI handoff push Actions；如 Process 失败，读取最先 traceback，继续修正 stale checker 或真实 defect。
2. 继续审查 WAN6 route ownership cleanup 的 first-error/errno 语义和 caller transaction；重点检查 cleanup 的 delete callback、manifest save/publish 失败、restore callback、unlock 错误之间 primary status 与 errno 是否保持一致，以及上层是否按 errno 进行后续决策。只有证明有可观察错误后，才补回归测试与源码修复。
3. 不重复已关闭的 WDS/APCLI/DBDC、PID1 wait/reap、PID-file ENOENT/procfs UNKNOWN、setsid identity、shutdown storage gate 项目。
4. 每次写入前重新获取 live `main`，以完整 Git tree + 一个 commit 发布，使用 expected SHA 和 `force=false`；冻结备份只读。

## 验证边界
- 当前环境没有完整本地 checkout；没有本地 Python/C/GNU89、ASan/UBSan 或 MIPS 构建结果。
- 父 SHA Process 155 个前序 steps 全部通过；最后一步只因旧 HDD tune source assertion 失败。新提交 exact-head Actions 待核验。
- 无本轮 XY-C1 MIPS Build/TRX/artifact 或硬件实机结果；Firmware L3 / 硬件 L4 未验证。

---

# 2026-12-27 接力检查点更新

## 当前基线与精确 SHA CI
- 当前父提交：`55d6fec9e3e8420730f641d1f49d67437ec98896`。
- Process run #52095568411（job `161084253534`）在 156 步结束时仅最后的 RC integration checker 失败，traceback 为 `scripts/check_process_lifecycle_integration.py:4162`。
- 根因是 checker 把 `iappd_boot` 原始源码偏移 `normalize_at` 与去空白后的 `iappd_boot_compact` 偏移 `aggregate_at` 比较，两个索引空间不同，并非产品源码顺序错误。实际 `start_services_once()` 三条 system 命令均在 diagnostic 后调用 `rc_first_service_start_status()`，保留首次启动错误。
- 本次改为对原始 `iappd_boot[log_end:]` 使用空白容忍的正则寻找 aggregation，并统一比较 raw-source offsets；依旧检查精确函数、实参和顺序，不放宽聚合断言。
- SHA `55d6fec9e3e8420730f641d1f49d67437ec98896` 的 AI handoff run #52095568314 PASS；LLTD #52095568346、MiniUPnP select #52095568286、HTTPD #52095568315、802.1x #52095568361、SSDP #52095568339、MiniUPnP network/lease #52095568343、MiniUPnP options #52095568243、UDP framing #52095568304、NFQUEUE #52095568298、ESRCH race #52095568426 均 PASS。Process 失败仅是上面的 checker 索引比较。
- 冻结备份 `backup/pre-plugin-overhaul-2026-11-14` SHA `72f4f157a084f8184b9597ca5bf334b8080e5807` 未修改。

## 无线恢复审查结论
- 已复核 WDS/APCLI/DBDC 主要启动/停止和恢复路径，当前没有可复现的产品缺陷，未修改产品 C 源码。
- WDS 的 radio-off / 非 WDS 路径并非直接返回：控制流自然落入紧随 active-mode 分支之后的 `cleanup_wds:`，遍历并 down 全部 WDS VIF。RT3352 MII 显式传 `bridge_managed=0`，避免错误 detach；非 MII 与 5GHz 使用 down-success 后 detach。
- APCLI inactive 分支使用共同 disable helper；失败启动通过 rollback helper，bridge-managed interface 在确认 down 前保持附着。DBDC restore mask 只恢复已确认 authenticator stop 的频段；peer restore 失败清 partial VIF，authenticator cleanup 失败触发 fail-closed。相关 policy/tests 已存在。
- 不要再按旧 handoff 的错误判断修改 WDS cleanup；本次审查结论为 no defect found。

## 下一项第一任务
1. 检查本提交 exact-head Process lifecycle 与 AI handoff Actions；Process 若再失败，读取第一处 traceback 和 job log，区分 checker 契约错误与产品功能缺陷。
2. Actions PENDING 时继续独立审查，不等待。下一条具体路径：沿 `net_wan6.c` 的 DHCPv6 / 6rd / SIT route transition 调用链，核对 route ownership manifest 的读写、默认路由及 prefix cleanup 的 rollback 和 first-error 传播；历史上只做过聚焦检查，不要重复已关闭的 gateway canonicalization 和 SIT interface token 项目。找到明确状态残留或错误路由清理问题后，再补 policy regression 并修复。
3. 不重复已核对的 PID1 wait/reap、PID-file ENOENT/procfs UNKNOWN、shutdown storage gate、WDS/APCLI/DBDC stop/restore 审查。
4. 每次写入前重新获取 live `main`，以完整 Git tree + 单一 commit 发布，expected SHA + `force=false`；冻结备份只读。

## 验证边界
- 当前没有完整本地 checkout；本轮没有本地 Python/C/GNU89、ASan/UBSan 或 MIPS build 结果。
- 父 SHA Process 前 155 步已通过；最后一步失败原因是 raw/compact offset 混比。本提交 exact-head Actions 待核验。
- 没有本轮 XY-C1 Build/TRX/artifact 或实机证据；Firmware L3 与硬件 L4 未验证。


---

# 2026-12-27 最新接力检查点

## Cross-session execution mandate
启动恢复与备份审计已完成一次；继续 main-only、源码/回归/原子提交/精确 SHA Actions 循环。冻结备份 backup/pre-plugin-overhaul-2026-11-14 只读。

## Current repository state
- 本检查点基于 main parent SHA: 7832016f60fc3e26e898bc44ef096865963ae095；本次提交会在其上快进。下次恢复先读取 live main ref，不要假设此 parent 仍是 HEAD。
- 产品生命周期路径已统一多个 raw wait-status 边界：firmware-update/router shutdown hooks、Ralink IAPP 停止与启动、LAN DHCP lease callback IAPP restart、LAN full restart IAPP restart、USB modem NCM/Sierra/NDIS、wireless hw_nat registration。
- Rolling log archive docs/dev-log/2026/12/part-087.md 保留最旧的 100 条；root dev_log.md 当前 25 条，本次记录后 26 条，仍在 20–119 滚动窗口内。

## Active task
- Process regression #52090390835 在 SHA 7832016f60fc3e26e898bc44ef096865963ae095 执行完 156 steps 后，仅在最后的 RC integration checker scripts/check_process_lifecycle_integration.py:2103 失败。
- 根因是 full_restart_lan() 的 checker 仍要求旧的 iappd_restart_status = system(...) 与 rc_service_start_status_with_errno()。实际 net_lan.c 已使用 iappd_restart_wait_status、errno clear/capture、rc_service_system_command_status()，并输出 normalized status/raw wait status/errno；本提交只修正该回归契约，没有更改产品 C 代码。
- 已按真实源码顺序增加断言：errno 清零 → system raw wait → errno capture → wait-status normalization → 三字段诊断 → first-error aggregation。

## Exact-SHA CI
- SHA 7832016f60fc3e26e898bc44ef096865963ae095: Process #52090390835 FAIL，仅因上述旧 IAPP checker；156-step job 的此前检查已执行，需在本次修复 commit 上重新验证。
- SHA 7832016f60fc3e26e898bc44ef096865963ae095 的其余精确 HEAD 工作流均 PASS：HTTPD #52090390841、MiniUPnP options #52090390794、SSDP #52090390823、AI handoff #52090390851、network/lease #52090390816、select bounds #52090390837、ESRCH race #52090390845、NFQUEUE #52090390772、LLTD #52090390729、802.1x #52090390791、UDP framing #52090390809。
- SHA 39714e047397ffe77af0c831ff05ccec17d5a754 的 Wireless radio state #52090074947 与 AI handoff #52090074950 均 PASS，其余同 SHA 的 8 项 MiniUPnP/HTTPD/802.1x/LLTD 也均 PASS。不要把父 SHA 的结果当成本次新提交的 CI 结果。

## Verification boundary
- 当前环境没有完整本地 checkout / firmware toolchain；不要声称本地 Python/C/GNU89、ASan/UBSan、MIPS、TRX 或物理路由器测试已执行。
- LAN DHCP lease callback 的 IAPP restart 是 lease/kernel/NVRAM commit 后的 ancillary 操作，失败只记录诊断并恢复 errno；full LAN restart 的 IAPP restart 则通过 lan_restart_record_status() 进入 restart first-error aggregate。
- Firmware L3 需要同一 SHA 的 XY-C1 build、TRX verification、artifact upload 全部成功；physical L4 仍未验证。

## Exact first action for the next GPT
1. 检查本次 IAPP wait-status checker 修复提交对应的 Process exact-head Actions；若有新失败，依据精确 traceback 修改下一处过时断言或发现真实源码缺陷。
2. 继续 RC/PID 1 和服务生命周期调用链审查，优先追踪状态传播、PID/start-time 身份、停止事务与 first-error；不要仅机械增加 token assertion。
3. 只有在当前任务有实质变化时更新 SESSION_HANDOFF.md；提交前再次读取 live main 并使用 expected SHA、force=false。

## Mandatory handoff checkpoint
会话结束前再次检查 live main、对应 SHA Actions、活动任务及验证边界；只在有实质变化时更新，不创建 no-op commit。

---

# 2026-12-26 接力检查点（最新）

## Git 状态
- 当前快照 `main`: `16b3d0c7a4b8bc8ff86f3ef1297ea684d9b24a8f`
- 提交信息：test(shadowsocks): cover atomic GFWList rename failures
- 启动协议恢复和备份分支检查已在本开发链前段完成；不要重复启动审计。
- 冻结备份分支 `backup/pre-plugin-overhaul-2026-11-14` 未被写入。
- 所有多文件变更均通过完整 Git tree + 单一 commit；main 更新使用 expected SHA 且不 force。

## 本轮实现覆盖
- Shadowsocks firewall include：抓取完整、nat、mangle 快照，真实错误状态向上传播；同目录临时文件原子发布；清理时空 include 也通过暂存和 rename 发布。
- Shadowsocks firewall cleanup：规则删除限定到实际 `-A` 规则，避免误把链声明当作规则；清理失败不会悄悄截断旧 include。
- fplan/ipset：LANCON=all 新增 bypass 失败传播；ipset restore 保留真实错误；router restore 输入先暂存并验证 gen_iplist/sed 再调用 ipset。
- DNSMasq 自定义 domain list：私有暂存生成；两个配置文件作为一组发布；第二个 rename 失败会尝试恢复第一个 last-good 文件；覆盖既有和先前不存在两种回滚情况。
- GFWList：检查 mkdir/copy/Lua 错误；持久列表和运行列表先写私有 staging 再 rename；Lua 通过 `GFWLIST_OUTPUT` 指定暂存输出，同时保留原路径默认值。
- ADByBy：按完整数字处理 PREROUTING 行号，并传播 iptables 列表查询错误。
- DHCPv6 IA Release：构造 Release event 失败时保留 IA 数据；有 IA timer 时定时重试；policy 允许无 watchdog 时由后续调用重新准备，避免错误地把 pending 状态视为永久阻止重试。

## 当前源码/测试快照检查
- Shell regression file length: 2129 lines.
- Orphaned router-batch assertion fragments: 0.
- DNSMasq pair rollback when prior blacklist exists: test missing.
- DNSMasq pair rollback when prior blacklist is absent: test missing.
- GFWList staged success + rename failure tests: present.
- GFWList persistent/runtime private staging source: not detected.
- GFW Lua staged-output checker: present.
- DHCPv6 timerless Release retry gate: present.
- DHCPv6 Release preparation checks timer availability: not detected.

## 当前快照的 Actions（仅此 SHA）
- #52064071077 XY-C1 Firmware Validation: in_progress/PENDING
  - Cross-build XY-C1 firmware: in_progress/PENDING
- #52064070991 Process inventory and lifecycle fail-closed regression: in_progress/PENDING
  - process-lifecycle-regression: in_progress/PENDING
- #52064070956 Process lifecycle inventory - 16b3d0c7a4b8bc8ff86f3ef1297ea684d9b24a8f: in_progress/PENDING
  - inventory: completed/success
- #52064071002 Shadowsocks proxy process lifecycle regression: completed/failure
  - shadowsocks-lifecycle: completed/failure (failed: Run required startup status regression)
- #52064070940 HTTPD Authentication and Security Regression: completed/success
  - HTTPD authentication and disclosure policy: completed/success

## 下一轮第一项
First task: inspect the named failing job's complete log on this exact SHA, fix its source/test/checker cause in one atomic commit, and verify the resulting SHA.

## 验证边界
以上 CI 结果只对应列出的精确 SHA。未执行本地固件交叉编译、实体路由器启动、真实 DHCPv6 网络交换或硬件回归；不得将这些描述为已通过。

# Session handoff — 2026-12-26

## Repository state
- Snapshot main SHA: `adbc40dfa85f3181a29f4fdf4647492201b88cc9`
- Snapshot commit: test(shadowsocks): verify GFWList Lua staged output
- The startup recovery and backup-branch confirmation were completed once earlier in this development chain. Do not repeat the startup audit.
- Backup branch `backup/pre-plugin-overhaul-2026-11-14` remains frozen; no writes were made to it.
- All source changes used complete Git trees and single commits; `main` was advanced only by non-force expected-SHA ref updates.

## Implemented slices in this development chain
- Shadowsocks firewall include generation now captures full/nat/mangle snapshots into private staging and publishes a complete include via same-directory rename; real command failures are propagated and the last-good file is retained.
- Shadowsocks cleanup now extracts only actual appended rules for deletion and publishes the empty include atomically.
- fplan and router ipset paths propagate backend statuses; router restore input is assembled and filtered in a private stage before invoking ipset.
- DNSMasq user domain-list configuration is generated in private staging. The two-output publication path snapshots last-good versions and attempts rollback of the first output if publishing the second fails.
- GFWList persistent source and generated runtime list use checked preparation; the Lua generator has a staged-output override via `GFWLIST_OUTPUT`.
- ADByBy PREROUTING placement handles full multi-digit rule numbers and propagates iptables listing errors.
- DHCPv6 IA Release event setup failure keeps the IA data alive and schedules a retry when possible. Release is not considered started until event preparation succeeds. Retry policy was extended to allow another preparation attempt when the watchdog timer could not be allocated.

## Current source/test spot checks
- `ss-rules` private GFW copy staging: absent.
- `ss-rules` private GFW Lua output staging: absent.
- GFW Lua honors `GFWLIST_OUTPUT`: not detected in rules.
- DNSMasq two-file rollback: not detected.
- Router ipset batch failure regression marker: present.
- ADByBy full-line-number regression marker: present.
- Start-status suite lines: 2064; orphan router assertion count: 0.
- DHCPv6 timerless Release retry policy: present.
- DHCPv6 Release timer guard call: not detected.

## Exact-SHA Actions
- Run #52063749042 **Shadowsocks proxy process lifecycle regression** — completed/failure
  shadowsocks-lifecycle: completed/failure (failed: Verify Shadowsocks shutdown ordering and ROMFS integration)
- Run #52063749049 **HTTPD Authentication and Security Regression** — completed/success
  HTTPD authentication and disclosure policy: completed/success

## First task for the next session
First task: open the exact failing job log reported above, fix the failure in a minimal source/test commit, then recheck the new SHA. Do not treat PENDING jobs as a reason to idle.

## Verification limits
- GitHub Actions are the authoritative remote CI evidence listed above; check each exact SHA rather than projecting PASS across commits.
- No local firmware cross-compile, physical router boot, packet-level validation, or hardware regression was performed in this session. Do not claim those checks passed.

# Cross-session execution mandate

This repository is developed continuously across GPT conversations. Recover once, read this handoff and cited records, then execute source-backed work; do not stop at audit. Make small logical changes and atomic commits on main. Before context exhaustion, finish a safe slice, verify the exact SHA and leave the next actionable task. Do not ask the user what to do next.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; development target: `main` only.
- Code baseline before this handoff update: `b068ed3f3aefc5c61311f7d585ada970ac3d0d6c` (`unknown`). The documentation commit will become the new main head; fetch live refs before further writes.
- Frozen archive `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`; read-only forever.
- Legacy PR #1 is already merged; do not repeat the startup audit.
- Process PID-file fail-closed #52056641236 PASS and inventory #52056641271 PASS on `762c234...`; DNSMasq #52056641239 PASS on the same source lineage.
- Shadowsocks `-f` and startup pipeline status propagation source/test `762c234...`; exact corrected Shadowsocks #52056718065 PASS and HTTPD #52056718049 PASS on `728268...`.
- DHCPv6 Release/IA cleanup exit race source/test `85a7653...`; final exact-head DHCPv6 IA #52057403823 PASS and HTTPD #52057403816 PASS on `9e3723f...`.
- Continued Shadowsocks rule error-propagation work includes `ac_rule()`, `fw_rule()`, all TPROXY rule/route commands, the 18-command `ipset_r()` NAT stage, and member insertion loops for `gmlan`, `whitelist`, `blacklist`, and `fplan`. See the newest `dev_log.md` entry for individual source/test commits.
- Shadowsocks `ac_rule()` now stops on each of its four OUTPUT/PREROUTING rule creation errors (source `879e8e5...`).
- `fw_rule()` now preserves chain/bypass/redirect rule failures; TPROXY `ip rule`/`ip route`/iptables operations stop on first failure across all run modes (`70f5528...`).
- `ipset_r()` now guards its 18 NAT iptables calls (source `357b271...`); the `fw_rule()` success/failure fixture count assertions were corrected in `4c0323f...`, `e2439ea...` and `b58976a...`.
- `ipset_r()` and both `fw_rule()` fplan member loops now preserve `ipset -! add` failures with quoted member arguments and regression tests (source/test/checker `b068ed3...`).
- Prior exact Shadowsocks status: `b068ed3...` passed its host lifecycle workflow after the fixture correction commits; the current exact-head status is listed in Verification boundary.
- Local checkout/toolchain is unavailable in this session; local tests are NOT RUN. Firmware L3 is NOT VERIFIED without exact-source target Build/TRX/artifact pass. Physical-router hardware L4 remains NOT VERIFIED.

## Engineering baseline and changes completed in this work series

1. DHCPv6 callback error precedence — commit `70c38bcf85aabf557b98180bb1c21129013b27f3`.
   - Path: `trunk/user/rc/src/net_wan6.c`, function `dhcp6c_main()`.
   - A failed callback-settings snapshot or failed LAN/DNS lease publication could previously be masked by a later session-unlock failure.
   - The code now captures/normalizes the unlock errno separately, logs cleanup failure, and preserves the first snapshot/lease errno via `dhcp6c_callback_primary_errno()`. If callback work succeeded but unlocking fails, that cleanup failure remains fatal.
   - Regression coverage uses the shared primary-errno helper in `trunk/user/rc/src/tests/dhcp6c_callback_generation.c`; the WAN callback source contract is in `scripts/check_dhcp6c_start_presence.py`.

2. DHCPv6 malformed IA lifetime handling — commit `a4452a0cdbfd998f2b6fbe1f23fe91b2bc844724`.
   - Paths: `trunk/user/busybox/busybox-1.24.x/networking/udhcp/dhcp6c_ia.c`, `dhcp6c_ia_policy.h`, `tests/dhcp6c_ia_publication_policy.c`, and `scripts/check_dhcp6c_ia_publication.py`.
   - The shared IA_NA/IA_PD option parser now discards only the malformed IAADDR/IAPREFIX option when preferred lifetime exceeds valid lifetime, rather than reporting a local `EINVAL` and asking the Reply path to retry the entire packet.
   - GNU89 policy regression cases cover finite, equal, zero, infinity and malformed lifetime combinations.

3. Callback early-exit unlock diagnostics — commits `cae05499f0200491ba8aa4fb46f20ce1c1b92257` and `9e76f093030b125c180b49eadfa58ca3d981baff`.
   - The stale-generation and non-DHCPv6 branches in `dhcp6c_main()` now report failed session unlocks and normalize an empty errno to `EIO`.
   - The source checker validates both early-exit ordering and exact diagnostic strings.

4. Stale DHCPv6 DUID cleanup — commit `62ee71a7f106e6f607a13c1dfaf06888589c91e7`.
   - Path: `trunk/user/rc/src/net_wan6.c`, WAN IPv6 start preparation before optional WAN-MAC override.
   - BusyBox `get_duid(DUID_FILE,...)` reuses any existing DUID file before examining the current hardware identity. Removing the previous file only inside a valid-MAC-override branch left a stale identifier reusable after override removal/invalidity.
   - The bounded, symlink-safe staged unlink now happens before the optional override branch; startup aborts on unlink failure. A config-file regression covers removal of a prior identifier and idempotent missing-file cleanup.

5. Detached daemon rollback regression — commit `d693307ba366fbbdf16fe32b8894e46820254f21`.
   - Path: `trunk/user/rc/src/tests/detached_daemon_start_policy.c`, test `test_pptpd_recovery_keeps_primary_errno_when_child_remains()`.
   - The test now declares and asserts the separate stop errno and uses `detached_daemon_start_rollback_with_ops_and_errno()`, preserving the primary startup error while proving the child remains registered/running on stop failure.
   - This corrected a real regression-binary compile failure; subsequent checker fixes aligned the source contract with the errno-aware caller.

6. CI-only source-checker corrections:
   - `02c5fae854c5b74400388cc2e0247979a6d4fa56` and `f56236454583aa20233aca2ae6b5b2dc86002703`: update the LAN IAPP ordering contract and normalize C macro line-splices in the IPv6 checker.
   - `52d9acabeb0b4fe8f0a1f4b636f879113240f0d3`: replace a double-escaped newline boundary in the detached-daemon test checker.
   - `f95cd5ad8423d49ac3295f1fe683ee7221f1940f`: expect the errno-aware grace rollback helper.
   - `599f328cf0b36661c8cd5320f03cf0b563128c50`: align LAN PID stop errno checking with the captured `signal_errno`.
   - `44e6c8f913abacbbcbc9701ad7ea57dc62d0a76d`: align DHCPv6 callback primary-error checking with `dhcp6c_callback_primary_errno()`; align firmware stop errno checking with `rc_service_lifecycle_restore_errno()`.
   - Previous checker-only corrections are recorded in the commit history; current exact-head failures are tracked below.

7. Callback retained-lock audit:
   - Existing fault-injection coverage in `dhcp6c_callback_generation.c` addresses retained descriptor reuse, unowned poison rejection, failed-unlink lock retention, waiter exclusion and successful generation recovery.
   - No further retained-lock defect was established in the prior investigation. Do not repeat it without new source or CI evidence.

## Active task

The current Shadowsocks lifecycle slice hardens error propagation across the firewall rule stages and cleanup:

- `ac_rule()` now returns the first failed iptables operation instead of only the final OUTPUT/PREROUTING status.
- `fw_rule()` now propagates chain creation, bypass-rule and redirect failures; TPROXY route/rule and mangle operations stop at the first error in each run mode.
- `ipset_r()` now guards its NAT iptables operations, and its gmlan/whitelist/blacklist member loops preserve actual ipset failures. Both fplan insertion branches do the same.
- A regression suite exercises each failure position and checks exact backend exit-status preservation. Some earlier workflow attempts failed in fixture assertions (mode output, mocked command counting, and test logger output); those were corrected in follow-up test-only commits. The current exact-head workflow result is recorded below.

Next independent source task: inspect `gen_include()` and the remaining teardown/restore path. It still needs a focused audit of `iptables-save` pipeline failures and output publication semantics unless the current source already contains the private staged/atomic implementation. Do not change restore format or table ordering without a regression that proves equivalence.

## Verification boundary

Current code baseline before this handoff update: `b068ed3f3aefc5c61311f7d585ada970ac3d0d6c`.

Exact current-head Actions:
- #52058839427 Process lifecycle inventory - b068ed3f3aefc5c61311f7d585ada970ac3d0d6c: completed/success (head b068ed3f3aefc5c61311f7d585ada970ac3d0d6c)
- #52058839424 XY-C1 Firmware Validation: in_progress/PENDING (head b068ed3f3aefc5c61311f7d585ada970ac3d0d6c)
- #52058839437 DNSMasq domain directory security regression: completed/success (head b068ed3f3aefc5c61311f7d585ada970ac3d0d6c)
- #52058839396 HTTPD Authentication and Security Regression: completed/success (head b068ed3f3aefc5c61311f7d585ada970ac3d0d6c)
- #52058839415 Shadowsocks proxy process lifecycle regression: completed/success (head b068ed3f3aefc5c61311f7d585ada970ac3d0d6c)
- #52058839452 Process inventory and lifecycle fail-closed regression: completed/success (head b068ed3f3aefc5c61311f7d585ada970ac3d0d6c)

Exact `b068ed3f3aefc5c61311f7d585ada970ac3d0d6c` Actions:
- #52058839427 Process lifecycle inventory - b068ed3f3aefc5c61311f7d585ada970ac3d0d6c: completed/success (head b068ed3f3aefc5c61311f7d585ada970ac3d0d6c)
- #52058839424 XY-C1 Firmware Validation: in_progress/PENDING (head b068ed3f3aefc5c61311f7d585ada970ac3d0d6c)
- #52058839437 DNSMasq domain directory security regression: completed/success (head b068ed3f3aefc5c61311f7d585ada970ac3d0d6c)
- #52058839396 HTTPD Authentication and Security Regression: completed/success (head b068ed3f3aefc5c61311f7d585ada970ac3d0d6c)
- #52058839415 Shadowsocks proxy process lifecycle regression: completed/success (head b068ed3f3aefc5c61311f7d585ada970ac3d0d6c)
- #52058839452 Process inventory and lifecycle fail-closed regression: completed/success (head b068ed3f3aefc5c61311f7d585ada970ac3d0d6c)

- Prior Shadowsocks run #52058839415 on `b068ed3f3aefc5c61311f7d585ada970ac3d0d6c`: completed/success.
- DHCPv6 Release/IA regression #52057403823 PASS and HTTPD #52057403816 PASS on `9e3723f...`.
- Earlier Shadowsocks/Process/DNSMasq evidence remains in the historical entries below; do not relabel a run from an older SHA as current-head verification.
- Host Actions are not a substitute for target firmware validation. Local tests NOT RUN; no new MIPS/uClibc firmware L3 or physical-router L4 claim.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.

Before ending a session, inspect the live main ref, relevant exact-head Actions, current handoff, active task and verification boundary. Record any material state change and the first actionable next task. A relevant exact-head Action changing from PENDING to PASS/FAIL is checkpoint information. If all checkpoint facts and the first action are already accurate, explicitly conclude the check with no file change and no commit; do not create a no-op commit. If a handoff edit is needed, update it in the same atomic commit as related work where practicable.

## Exact first action for the next GPT

1. Fetch live `main` and the exact-head Actions once; do not repeat the full repository startup audit.
2. Resolve any current-head PENDING/FAIL Actions before adding more changes. If they remain pending, continue an independent task rather than waiting.
3. Continue with `gen_include()` restore-snapshot/error propagation and publication semantics, unless the current source already contains the private staged/atomic version. Add a fixture that proves table snapshots, restore-file format/order, original error status and no replacement on failure.
4. Keep small source→regression→atomic commit→exact-SHA Actions loops. Update this handoff and the newest-first dev log after material changes.

No firmware L3 or hardware L4 claim without exact-SHA target build artifacts or physical-router evidence.

## Standing rules

- Modify source, add or extend the focused regression, commit one logical slice atomically, then inspect Actions for that exact SHA. If PASS, continue. If FAIL, read the job log and correct the cause. If PENDING, continue independent work.
- Every multi-file change must be assembled as a complete Git tree and a single commit; each logical change lands as one atomic main commit, never as file-by-file half-state commits.
- Re-fetch main immediately before every write. Use the expected SHA with non-forced update. On rejection, inspect the live ref and rebuild on the new parent; never force.
- Do not create or use branches/PRs. Never modify the frozen backup.
- Keep `SESSION_HANDOFF.md` as one current checkpoint. The checkpoint is mandatory, but document edits are made only for materially changed next-session facts; no no-op commits.
- Do not log routine recovery or repeated polls. Add a concise newest-first dev-log entry for coherent engineering/checker milestones.
- Do not claim tests, commits, Actions, firmware builds, artifacts or hardware checks unless they actually completed.
- User direction prioritizes implementation over repeated audit, planning and documentation. The next GPT should start with exact-head CI triage above, then move into code promptly.

