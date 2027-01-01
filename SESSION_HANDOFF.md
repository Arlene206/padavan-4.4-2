# Cross-session execution mandate

## Current repository state

- 当前 `main` 源码基线：`c7aadc0f89ccedff64925cbfe2939fd26b79f46e`（`fix(rc): gate VPN autostart on authorization publication`）。
- 冻结备份 `backup/pre-plugin-overhaul-2026-11-14` = `72f4f157a084f8184b9597ca5bf334b8080e5807`，只读。
- 已落地的关键源码修复：
  1. boot-mode NVRAM 读取失败后，live AP 恢复时可在所有 listener groups 完成 containment 后恢复本地 protected listeners；router grants、VPN/UPnP 继续 fail-closed（`66b14a7...`）。
  2. storage hotplug 的 Samba `run_samba()` 前后核对 nmbd tri-state；presence changed/UNKNOWN 时重新读 WINS selector 并按需排队 DNSMasq option 44 refresh，传播 first error、释放 snapshot（`ab29e77...`）。
  3. 用户 autostart hook 可绕开受保护的 `start_vpn_server()` gate；现在只有 VPN boot authorization marker 成功发布后，才把 allow=1 传给 `autostart.sh`（`c7aadc0...`）。VPN server lifecycle exact-SHA regression PASS。

## Active task

- USB storage hotplug checker 修复：SHA `8c1d58a...` 的 USB run `53133879944` 在全部 C/GNU89/ASan/UBSan regressions、BusyBox 1.24.2 ash lifecycle tests 及先前 source contracts 通过后，于 embedded Python line 890 抛 `ValueError: substring not found`。根因是 C 的 nmbd process inventory 函数实参跨行，checker 使用单行 `str.index(...)`，并非生产源码行为失败。
- 本提交把 `start_stor_apps()` 局部内容先做 whitespace compaction，再按无空白符的调用 token 检查 nmbd-before -> run_samba -> nmbd-after -> presence comparison -> wins_enable -> DHCP notification -> first-error aggregation -> 两个 snapshot release；同时保留 9 次聚合调用断言。已核实所有 token 均存在且顺序正确。新 exact-SHA USB workflow 必须 PASS 才算完成。
- 上一轮 USB run #53133879944 的执行细节：storage-hotplug job；GNU89、ASan/UBSan、BusyBox ash 等步骤 PASS；只有最后 whole storage caller graph source contract fail。此为 checker false negative。
- 不重复审计已关闭的 AP listener、Samba WINS、NFS、Aria2 或 Optware 切片。P1 下一方向继续具体 RC/service lifecycle caller/callee 追踪，确认缺陷后补回归。

## Verification boundary

针对源 SHA `ab29e773...` 的现有 PASS：Samba share #53133342729、Storage checked enable #53133342714、Process lifecycle fail-closed #53133342554、NVRAM transaction audit #53133342768、Firewall Startup #53133342542、NFS lifecycle #53133342644、Aria2 #53133342742、以及之前 handoff 记录中的其它 service/network regression。不要将旧 SHA 的结果转记到新 commit。
- SHA `8c1d58a...`：AI handoff #53133879984 PASS；Workflow size guard #53133880003 PASS；storage workflow syntax #53133879874 PASS；HTTPD #53133879822 PASS；MiniUPnP 六项 #53133879829/#53133879901/#53133879881/#53133879934/#53133879902/#53133879921 PASS；802.1x #53133879885 PASS；USB #53133879944 FAIL，唯一原因是上述 whitespace-sensitive checker locator。
- 源 SHA `c7aadc0...` exact-head actions：VPN server lifecycle #53134340643 PASS；DNS Forwarder #53134340753 PASS；802.1x #53134340617 PASS；Wireless radio #53134340793 PASS；iNIC #53134340756 PASS；storage leaf #53134340741 PASS；rstats #53134340830 PASS；networkmap #53134340754 PASS。USB #53134340800 was IN_PROGRESS at last poll; other NVRAM, MTD, Inadyn, DNSMasq, HTTPD, process inventory, WAN ARP, DBDC, XY-C1 and related jobs are still queued/in progress at last poll.
- 无本地 router/MIPS toolchain/checkout；不声明本地编译、固件 L3 或硬件 L4。生产构建以同一 SHA 的 Build/TRX/artifact 结果为准。

## Exact first action for the next GPT

1. 读取新 main SHA，检查该 SHA 的 exact-head `USB storage hotplug stability regression`。如 FAIL，先读完整 job log，修复真实错误。
2. 继续 poll 源 SHA `c7aadc0...` 的 pending Actions；不要把其结果误记到后续 SHA。
3. 回到 P1 RC/service lifecycle caller-backed 审查；一个确定性缺陷一个源码+回归原子提交，逐 SHA 核查 Actions。PENDING 不阻塞独立任务。

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. 每次结束前核对 live main、源码基线、exact-head Actions、验证边界和下一项；若仍准确则不改文档。

## Continuous execution rules

- 仅在 `main` 开发。每个逻辑切片必须使用 one atomic main commit：先完整创建所有 blobs 和一个 tree，再创建单一 commit，以 expected SHA + non-forced compare-and-swap 更新；禁止逐文件半成品提交和 force push。
- PENDING 不阻塞独立工作；FAIL 先读完整日志再查因。绝不虚报测试、提交、构建或硬件结果。
- Before context exhaustion，完成安全切片、验证、提交并准确记录下一项；不要询问用户下一步或要求重复授权。
- 历史 handoff 从 Git history 恢复；既有 archive/index 只读，不创建日常快照。
