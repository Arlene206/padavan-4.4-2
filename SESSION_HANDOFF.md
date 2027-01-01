# Cross-session execution mandate

## Current repository state

- 当前 `main` 文档修复基线：`92753b070af0986c5de28e179f0b38db463a9dbd`。最近源码验证基线：`ab29e773721d024976deb931d6fb294d52d1d422`（storage hotplug Samba start 后 WINS DHCP refresh）。
- 冻结备份 `backup/pre-plugin-overhaul-2026-11-14` = `72f4f157a084f8184b9597ca5bf334b8080e5807`，只读。
- 源码修复回顾：boot-mode read error 后 protected AP listener 能在 live AP 恢复且全部 listener groups 已 containment 后转为 AP_CONTAINED；router 仍需可靠 grant，VPN/UPnP fail-closed。Storage hotplug 的 `run_samba()` 现在前后扫描 nmbd；presence changed/UNKNOWN 且 WINS enabled/selector unknown 时由 PID 1 排队 DNSMasq refresh，并聚合队列错误、释放 snapshots。
- Samba regression #53133342729 与 storage checked-enable regression #53133342714 均 PASS。

## Active task

- 已修复 AI docs contract 的两个实际失败：roadmap 大小从 131,135 压到 128,517 bytes；handoff 加入 checker 要求的确切字面规则 `one atomic main commit`。新文档 SHA `92753b07...` 的 AI handoff contract #53133720073 PASS（handoff 4,761 bytes）。
- 当前发现 USB storage hotplug workflow #53133342677 在源码 SHA `ab29e773...` 失败。所有该 job 的编译、GNU89/ASan/UBSan 回归和其它 source checks 均通过；唯一失败是 `storage_start.count("rc_first_service_start_status(") == 8`。新的 Samba/WINS hotplug error aggregation 正确增加第 9 次调用，因此旧断言未更新。本提交将计数修为 9，并检查 nmbd before/after -> run_samba -> wins selector -> DHCP refresh -> first-error aggregation -> both snapshot releases 的顺序。
- 不重复审计已关闭的 AP listener、NFS、Aria2 或 Samba restart slices。下一项 source work 继续 P1 caller-backed RC/service lifecycle；但先让当前 USB workflow 在新 exact-SHA CI 上 PASS。

## Verification boundary

源码 SHA `ab29e773...`：
- PASS：Samba share configuration stability #53133342729；Storage application checked enable #53133342714；Process inventory/lifecycle fail-closed #53133342554；NVRAM transaction boundary audit #53133342768；Firewall Startup #53133342542；Process lifecycle inventory #53133342683；AP/router checked consumers #53133342636；Storage daemon errno #53133342520；NFS lifecycle #53133342644；Aria2 #53133342742；Transmission #53133342591；HTTPD #53133342674；MiniDLNA #53133342595；vsftpd #53133342671；Firefly #53133342485；libdisk #53133342504；shared POSIX lock #53133342526；IPv6 checked-read #53133342758；workflow size guard #53133342806。
- FAIL：USB storage hotplug #53133342677，唯一失败为陈旧的 source-checker 调用次数断言（8 vs 新源码 9），不是编译、主机回归或真实 storage source behavior。修正后必须检查当前提交 exact-SHA USB workflow。
- PENDING：XY-C1 firmware validation #53133342635、Wireless DBDC production cross-build #53133342546；都针对旧源码 SHA `ab29e773...`，不能把结果转记到本 docs/checker SHA。Build/TRX/artifact 同 SHA 全 PASS 才能宣称固件 L3。
- 文档 SHA `92753b07...`：AI handoff #53133720073 PASS；802.1x safety #53133720074 PASS；六项 MiniUPnP/SSDP bounds/parser regression #53133720070/#53133720128/#53133720169/#53133720180/#53133720171/#53133720613 全 PASS。
- 无本地交叉编译器或物理路由器；未声明硬件 L4。

## Exact first action for the next GPT

1. 读取新 main SHA，确认 USB workflow source contract 对新的第 9 次 first-error aggregation 进行了精确检查；检查该 SHA 的 exact-head USB storage hotplug Actions。
2. 若 USB workflow FAIL，读完整日志并修真正因；PENDING 不阻塞独立工作。
3. 继续 P1 RC/service lifecycle，围绕一条明确 caller/callee 发现可复现缺陷后补回归、修源码、原子提交并核对 exact-SHA Actions。

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. 每次结束前核对 live main、源码基线、exact-head Actions、验证边界和第一项下一任务；若仍准确则不改文档。

## Continuous execution rules

- 仅在 `main` 开发。每个逻辑切片必须使用 one atomic main commit：先创建全部 blobs 和一个 tree，再创建单一 commit，以 expected SHA + non-forced compare-and-swap 更新；禁止逐文件半成品提交和 force push。
- PENDING 不阻塞独立工作；FAIL 先读完整日志再查因。绝不虚报测试、提交、构建或硬件结果。
- Before context exhaustion，完成安全切片、验证、提交并准确记录下一项任务；不要询问用户下一步或要求重复授权。
- 历史 handoff 从 Git history/既有索引恢复；archive/index 只读，不创建日常快照。
