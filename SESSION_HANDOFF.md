# Cross-session execution mandate

## Current repository state

- 开发分支：`main`；当前源码提交：`ab29e773721d024976deb931d6fb294d52d1d422`（storage hotplug Samba start 后 WINS DHCP refresh）。
- 冻结备份：`backup/pre-plugin-overhaul-2026-11-14` = `72f4f157a084f8184b9597ca5bf334b8080e5807`；只读，未修改。
- 本次修复：`start_stor_apps()` 直接调用 `run_samba()`，可能改变 live `nmbd` 状态，但原路径不像 `restart_smbd()` 那样刷新 DNSMasq。现在在启动前后扫描进程身份；状态改变/UNKNOWN 时，若 WINS 已启用或 selector 读取失败，则安全排队 `RCN_RESTART_DHCPD` 给 PID 1。队列失败进入 first-error 聚合；两个 process snapshot 均释放。稳定且完整的 ABSENT/RUNNING 不触发刷新。
- 回归：新增 `samba_nmbd_presence_may_have_changed()` GNU89 policy cases，并在 Samba workflow 加入调用顺序、通知及清理 source contract。

## Active task

- 按 exact-SHA Actions 核验提交 `ab29e773...`；Samba policy/source-contract 已 PASS。继续处理真正失败的 workflow，PENDING 时推进独立检查。
- AI handoff workflow 的失败原因已定位：`REFACTOR_ROADMAP.md` 为 131,135 bytes，超过 131,072-byte hard limit。当前 docs 修复压缩已完成项并更新本文件/日志；必须检查这个 docs commit 的 exact-SHA AI workflow。
- 不重复审计已经关闭的 NFS、Aria2、Samba restart WINS refresh 和 AP listener slices，除非新证据改变结论。

## Verification boundary

源码 SHA `ab29e773721d024976deb931d6fb294d52d1d422`：
- PASS：Samba share configuration stability #53133342729（含 GNU89/Werror/ASan/UBSan process-policy regression 与新增 source contract）；Firewall Startup #53133342542；Process lifecycle inventory #53133342683；Workflow File Size Guard #53133342806；Storage daemon start/stop errno #53133342520；NFS start/reload #53133342644；Aria2 executable identity #53133342742；AP/router checked consumer #53133342636；HTTPD #53133342674；Firefly #53133342485；MiniDLNA #53133342595；vsftpd #53133342671；libdisk #53133342504；shared POSIX lock #53133342526；IPv6 service type #53133342758。
- FAIL：AI handoff documentation contract #53133342740；日志确认唯一失败是 roadmap 131,135 bytes > 131,072，不是 archive integrity。
- PENDING：USB storage hotplug #53133342677、Storage application checked enable #53133342714、Process inventory/lifecycle #53133342554、NVRAM transaction audit #53133342768、Wireless DBDC #53133342546、XY-C1 Firmware Validation #53133342635。
- 之前 SHA `66b14a7...` 的 Firewall Startup #53132817780、Process lifecycle #53132817862、USB hotplug #53132817132、NVRAM #53132817893 均 PASS；其 DBDC #53132817200 和 XY-C1 #53132817834 当时仍在运行，不能转记为本 SHA 结果。
- 无本地 checkout/交叉编译器/路由器；未声明本地构建、固件 L3 或硬件 L4。

## Exact first action for the next GPT

1. 读取 live `main` 和冻结 backup；检查本次 docs commit 的 exact-head AI handoff workflow。若失败，读完整 job log 并修复实际原因。
2. 查询上述 `ab29e773...` pending Actions，特别是 USB storage、storage-enable、Process inventory、NVRAM、DBDC 和 XY-C1；XY-C1 Build/TRX/artifact 必须在同一 production SHA 全部 PASS 才能标 L3。
3. 继续 P1 RC/service lifecycle 与网络一致性追踪，优先检查有明确 caller/callee 证据的缺陷。小步完成源码、测试、原子提交和 exact-SHA CI。

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. 每次结束前核对 live main、源码基线、exact-SHA Actions、验证边界和第一项下一任务。If it remains accurate, leave it untouched.

## Continuous execution rules

- 仅在 `main` 开发。一个逻辑任务先完整创建 blobs/one tree/one commit，再用 expected SHA 和 non-forced ref update；禁止逐文件半成品提交、force push、分支和 PR。
- PENDING 不阻塞独立工作；FAIL 先读日志查因。绝不虚报测试、提交、构建或硬件结果。
- Before context exhaustion，完成安全切片、验证、提交并留下准确第一项任务。不要询问用户下一步或要求重复授权。
- 既有历史通过 Git history 和索引归档恢复；不要为日常编辑创建新快照。
