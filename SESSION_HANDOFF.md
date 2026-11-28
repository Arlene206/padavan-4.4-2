# Session Handoff

## 2026-11-28 持续开发接力

- 本次接力的实时 main HEAD：`2f73e7e598c8c08f6011645dfcf44034f99a0d91`；冻结备份分支 `backup/pre-plugin-overhaul-2026-11-14` 仍为 `72f4f157a084f8184b9597ca5bf334b8080e5807`，未改动。
- 重点完成了多个 userland shell 生命周期脚本的 `/proc/PID/cmdline` 身份边界修复：NUL 转 LF 后若 argv 本身包含 LF，行匹配会把一个 argv 元素误认成多个元素，可能误判服务进程/错误向不相关进程发信号。AliDDNS、ZeroTier、Adbyby、SmartDNS、Shadowsocks 现均在转换前拒绝含 LF 的 cmdline；对 procfs 不可读区分 UNKNOWN，不能误当 ABSENT。
- 本轮源代码原子提交：`aeb89f8f1eb88f99e64be2ca5231d860df92dfbb`（AliDDNS keeper 对不可读 cmdline fail-closed）；`511b13ca7764db2615f0ac0986482cf946cc50a7`、`d3973822a7adbf48b5c59acd27fcb27f95df0637`、`d1dbc81ac682ed67277af4eddb855e374abe540d`（相应 checker/模拟 procfs 测试修正）；`fe4870012eafcfc1d11dd50c20af4d6ac4ed47ff`（AliDDNS LF argv 防伪）；`598f98c37a644cc7a6fdb85c5a39357fbd8ca70e`（ZeroTier）；`9070b55cea564121b651d59d5011cb40e8093734`（Adbyby）；`50f2b5c4f8e418d67e229f428501ac7c76c13064`（SmartDNS）；`2f73e7e598c8c08f6011645dfcf44034f99a0d91`（Shadowsocks）。
- 本轮没有修改冻结备份分支，没有 force push；所有多文件源代码切片均通过完整 Git tree + 单次 commit + `expected_sha` 非强制更新 main。
- 本轮后续检查了 USB modem hotplug 的 TTY/NET/WDM 移除顺序，但尚未证实缺陷；不要把怀疑当成已修复问题。

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; branch `main`; current source HEAD at this checkpoint: `2f73e7e598c8c08f6011645dfcf44034f99a0d91`.
- Frozen backup branch `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; read-only and unchanged.
- PR/branch history must not be used to infer a different live HEAD; inspect refs before every write.
- No production source changes are made by this documentation checkpoint.

## Active task

- This continuation fixed ambiguous shell argv identity caused by converting NUL-delimited `/proc/PID/cmdline` to LF-delimited text. Embedded LF bytes inside an argv element could otherwise spoof exact argument/path matches. The fixes and regressions are recorded in the dated continuation section above.
- AliDDNS also now fails closed when a live process's cmdline cannot be read and propagates UNKNOWN across bounded stop attempts.
- Current next source investigation: verify whether `mdev_tty_main()` / `mdev_net_main()` querying USB modem WAN identity after removing per-node metadata can suppress unplug notification. No code change is justified until the actual identity function and event semantics are traced.

## Exact-head Actions checkpoint

- Current source SHA `2f73e7e598c8c08f6011645dfcf44034f99a0d91`:
  - Shadowsocks process lifecycle #46187407375: SUCCESS.
  - Process lifecycle inventory #46187407273: SUCCESS.
  - XY-C1 Firmware Validation #46187407301: IN_PROGRESS at last check. Build XY-C1 was still running; TRX verification and artifact upload were pending.
- Relevant earlier exact-SHA PASS results: AliDDNS #46185602590 on d1dbc81; ZeroTier #46186148540 and process inventory #46186148523 on 598f98c; Adbyby #46186789715 / process inventory #46186789824 / process fail-closed #46186789746 on 9070b55; SmartDNS #46186952078 / process inventory #46186952057 on 50f2b5c.
- Do not transfer those earlier PASS results to another SHA without matching exact-head evidence.

## Verification boundary

- L1: fixed shell process-identity false matches from lossy NUL-to-LF argv parsing in AliDDNS, ZeroTier, Adbyby, SmartDNS and Shadowsocks; AliDDNS additionally treats live unreadable cmdline as UNKNOWN.
- L2: corresponding source-specific lifecycle regressions and source-contract checks passed on their respective exact SHAs; Shadowsocks lifecycle and process inventory passed on current source SHA 2f73e7e.
- L3: current SHA 2f73e7e XY-C1 build/TRX/artifact is NOT YET VERIFIED; exact run #46187407301 was IN_PROGRESS at last query. Previous source SHA XY-C1 runs #46185551948 and #46186148553 passed.
- L4: physical-router USB hotplug/unplug behavior and all hardware-specific modem transitions remain NOT VERIFIED. No local checkout/build/test was run.

## Exact first action for the next GPT

1. Recheck exact run #46187407301 (head SHA `2f73e7e598c8c08f6011645dfcf44034f99a0d91`). If pending, keep working independently; if failed, diagnose its job log; if passed, record the exact Build XY-C1 / TRX / artifact result.
2. Trace the implementation of `get_usb_modem_wan_status()` and the unplug lifecycle in `trunk/user/rc/src/hotplug_usb.c`. Current concern: `mdev_tty_main()` and `mdev_net_main()` remove node metadata before checking WAN modem identity. Prove whether the subsequent read uses the removed metadata and whether notification could be skipped. Do not reorder without proof and add a focused test if a real defect is confirmed.
3. If this does not prove a bug, continue with the USB storage hotplug regression source path. Do not repeat the five completed shell process identity fixes absent new evidence.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Before ending, inspect live refs, current main, exact-head Actions, verification limits and the first action. If the handoff facts are still accurate, do not create a no-op commit.

## Cross-session execution mandate

Before context exhaustion, finish the current bounded source slice, commit atomically, inspect Actions for that exact SHA, and leave the next GPT an accurate first action.

- The mandatory execution rule is one atomic main commit per logical task: create all blobs, one complete Git tree and one commit, then update main with force:false and the expected parent SHA. Always provide base_tree_sha; preserve executable file modes.
- PASS continues; FAIL requires causal diagnosis and repair; PENDING permits independent work without waiting.
- Never fabricate tests, commits, Build/TRX/artifact results or physical-device checks. L4 remains NOT VERIFIED without hardware evidence.
