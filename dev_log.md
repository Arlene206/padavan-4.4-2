## 2026-12-27 — 对齐 modem 与无线 hw_nat 的 CI source contracts

- Process regression #52088905991（SHA a9affd05）失败于 IAPP stop checker。checker 对 helper body 执行全 whitespace removal，再搜索含有 shell argument space 的 /usr/bin/iappd.sh stop 字面量；这是断言本身错误。本提交用原始 helper 验证 system 命令，等待状态/errno/normalization 的顺序继续在紧凑代码上断言。
- WAN DHCP callback #52089081602（SHA e6160c55）失败于 NDIS checker 的 combined require。C source 的 ifconfig string 与空白归一化方法不匹配；本提交在原始函数体中依次查 errno clear、wait-status call、errno capture、normalizer、failure gate，并独立确认原始 ifconfig format 和 diagnostics。
- Wireless radio state #52088628096（SHA bb81cd94）失败于 workflow 两处 inline guards 仍期望旧 raw hw_nat doSystem() assignment；本提交按产品代码当前的 hw_nat_wait_status / errno / wireless_radio_command_error_status / rollback order 更新。
- 无产品源码修改；Parent SHA：650f0ab1f6cfec790fb763eb509b2df9fe17b958；更新后的 Process、WAN、Wireless exact-head Actions 待验证。

---

## 2026-12-27 — 修正 Wireless hw_nat 与 NDIS checker 的过时源码预期

- bb81cd94 Wireless radio state #52088628096 FAIL：workflow 旧 inline guards 仍要求 int hw_nat_status = doSystem(...)，并要求后续紧凑 source check 直接包含裸 doSystem("iwpriv ...")。实际产品实现已保存 raw wait status/errno 并使用 wireless_radio_command_error_status() 归一化，再向回滚传递负 errno。本提交更新这两个 guard，保留 errno 顺序、诊断与回滚检查。
- bb81cd94 的 USB modem identity / Process 回归因旧 check_modem_wan_start_status.py 断言 raw ifconfig 调用失败；a9affd05 已更新为 normalized ifconfig sequence，USB modem identity #52088906039 SUCCESS。
- a9affd05 WAN DHCP callback #52088905995 进一步暴露 check_usb_modem_dev_wan_status.py 精确匹配 normalizer 空白的问题：C 函数调用跨行。本提交用 whitespace-compacted body 验证 call/capture/normalization/failure order，且仍要求命令字符串和三字段失败日志。
- Parent SHA：e6160c55208923ad25ecf9b7c67dd72873e80f8b；本提交无线、WAN 与 Process exact-SHA Actions 待验证。

---

## 2026-12-27 — 对齐 NDIS ifconfig wait-status checker 的多行调用契约

- `91f7e4bc...` 的 Process regression #52088313132、WAN DHCP callback #52088313140 和 USB modem identity #52088313083 均因 stale checker 停在 NDIS ifconfig 行匹配：产品实现已改为多行 `interface_wait_status = doSystem(`、保存 errno、调用 `rc_service_system_command_status()`，但两个 checker 仍寻找旧的单行 `interface_status = doSystem(...)`。
- 确认 `launch_wan_usbnet()` 在 MTU read、MiniUPnP migration、identity publish 之后执行 ifconfig normalizer，再进入 firewall/DHCP startup；失败时日志记录 normalized status、raw wait status 与 errno。
- 更新 `check_usb_modem_dev_wan_status.py` 和 `check_modem_wan_start_status.py`，按照函数体实际结构验证 errno clear/capture、wait-status normalization、diagnostic 与生命周期调用顺序；没有产品源码修改。
- Parent SHA：`bb81cd9488bf60ea993b129934cd1d26971db784`；本提交触发的 exact-head Actions 待验证。

---

## 2026-12-27 — 归一化 hw_nat 无线接口注册的 raw wait status

- 扫描 `net_wifi.c` 时发现 `wif_control()` 在接口 UP 后调用 `iwpriv ... hw_nat_register`，将 `doSystem()` 的 shell wait status 原样传入接口回滚 policy；例如子进程 exit 1 的 wait status 256 会作为错误状态外泄，而不是无线 RC 层的负 errno 状态。
- 现先清 errno、保存 raw wait status/errno，调用既有 `wireless_radio_command_error_status()`（system 调用失败保留具体 errno，子进程失败为 `-EIO`），再将 normalized status 交给原有 interface rollback。日志同时保留 normalized status、wait status、errno；回滚及日志之后恢复 errno。
- 更新 `scripts/check_wireless_radio_control_error.py`，要求检查实际 hw_nat 调用的清理/捕获/归一化顺序、传递至回滚的状态及 errno 恢复。既有 `wireless_radio_policy.c` 已覆盖 normalization helper 边界。
- Parent SHA：`91f7e4bcdb9e05f5b2f308c018d6b3c94cf4af49`；新 wireless-radio-state exact-SHA Actions 待验证。

---

## 2026-12-27 — 更新 IAPP stop helper 的 Process source contract

- Process regression #52087766049（exact SHA `2ee54af9c294fb94e8cf3894cecf2a5bf66141ca`）在 `scripts/check_process_lifecycle_integration.py:1693` 因检查 stop group 内直接出现 `system("/usr/bin/iappd.sh stop")` 而失败。
- 当前 `services.c` 已将命令封装为 `stop_ralink_iappd_script()`，helper 清除 errno、保存 raw wait status/errno，并用 `rc_service_system_command_status()` 归一化；`stop_services()` 通过该 helper 调用。产品实现正确，问题仅是 checker 落后。
- 更新 Process source contract 检查 helper 调用、命令本身和 errno/归一化顺序；未改变产品源码。
- Parent SHA：`f62b550e0c73cd80649dc4f993803935a80c87e7`；新 SHA Process regression 待验证。

---

## 2026-12-27 — 对齐 PID 1 dev_init wait-status source checker

- Process regression #52087312374（exact SHA `fbc4179d21b8dc259735152ef5686182d8ab2afd`）于 `scripts/check_process_lifecycle_integration.py:87` 抛出 `ValueError: substring not found`。
- `init.c::init_main_loop()` 实际用 `dev_init_wait_status = system(...)` 捕获 raw wait status、保存 errno，再调用 `rc_service_system_command_status()`；integration checker 仍按旧 `dev_init_status = system(...)` 和 `rc_service_start_status_with_errno()` 搜索。
- 将 checker 的命令、errno capture 及 normalization source contract 同步到当前 PID 1 实现；与 `scripts/check_dev_init_boot.py` 的既有断言一致。仅修改测试脚本，不修改 PID 1 产品代码。
- Parent SHA：`7958126e5a1e8026b101fa4a58222869860cdeb8`；新 SHA Process Actions 待验证。

---

## 2026-12-27 — 同步 storage checker 的 _eval 返回值文档契约

- USB storage #52086697707（SHA `3e4215530d057920f3230cd1bd365ed9150f59c0`）在前 64 个步骤成功后，于 caller-graph checker 第 1249 行因旧 `_eval()` 注释短语断言失败。
- 实际共享头文件 `trunk/user/shared/src/shutils.h` 的现行契约为 `command exit code, or errno if execution/waiting fails`；此前旧注释文本已更新，`_eval()` 实现与 errno 行为未被该断言覆盖或判定为有缺陷。
- 将 storage workflow 的 source-contract 断言更新为现行头文件文案；无产品源码修改。
- Parent SHA：`fbc4179d21b8dc259735152ef5686182d8ab2afd`；新 SHA 的 storage Actions 待验证。

---

## 2026-12-27 — 恢复 Process workflow 并修正 PID 1 MTD source contract

- Process lifecycle #52086564650（SHA `d365a19d4bda19f7b3c9baea26a9ede4c2cab085`）在 `scripts/check_process_lifecycle_integration.py:67` 因 MTD wait-status source assertion 过时而失败；`init.c::handle_sig_fatal()` 实际已使用 `mtd_unlock_wait_status`、errno capture 和 `rc_service_system_command_status()`。
- 原提交 `d24f15b7...` 的 Git tree 路径映射错误，把 Python checker 内容写入了 `.github/workflows/process-lifecycle-regression.yml`，未更新实际 checker；因此 Process run #52087021132 没有创建 job，AI handoff #52087023977 也因 workflow 缺少 push/pull_request filters 失败。
- 本提交从完整父版本恢复 process workflow YAML，并把 MTD contract 修改写入正确的 `scripts/check_process_lifecycle_integration.py`；路径过滤器对 push 和 pull_request 都保留。无产品源码修改。
- Parent SHA：`d24f15b7d8b908fe4cdb9569f43a4ddb49983205`。新 SHA Process 与 AI handoff Actions 待验证。

---

## 2026-12-27 — 对齐 PID 1 MTD fatal-handler wait-status checker

- Process lifecycle #52086564650（exact SHA `d365a19d4bda19f7b3c9baea26a9ede4c2cab085`）已通过此前的 firmware-update snapshot/selective-rollback 回归及相关源检查，最终在 `scripts/check_process_lifecycle_integration.py:67` 失败。
- `init.c::handle_sig_fatal()` 当前执行 `mtd_unlock_wait_status = system(...)`，捕获 `mtd_unlock_errno`，调用 `rc_service_system_command_status()`，并在日志中同时报告 normalized status、raw wait status 和 errno。integration checker 仍要求旧的 `mtd_unlock_status = system(...)` 与 `rc_service_start_status_with_errno()`。
- 将 source contract 与同仓库 `check_dev_init_boot.py` 的现行断言对齐，检查 errno 清零 → wait-status 调用 → errno 捕获 → system-command normalization → 完整诊断参数顺序。仅修改 checker，不修改 PID 1 产品代码。
- Parent SHA：`3e4215530d057920f3230cd1bd365ed9150f59c0`。新 SHA Process Actions 待验证；无本地 checkout，不声称本地执行 checker。
  
---

## 2026-12-27 — 统一 USB printer hook 顺序断言的索引坐标

- USB storage #52086291937（SHA `02806aad405c8a55b1706c2617785ff56114f944`）在 printer hook checker 最后顺序元组失败，前置声明、errno clear 检查均已通过。
- 失败原因是比较 `hook_errno_clear_at` / `hook_command_at`（相对完整 `printer_start`）与 `hook_launch.index(...)`（相对子切片 `hook_launch`）的偏移量，坐标基准不一致。
- checker 现在统一从完整 `printer_start` 计算 errno capture、normalization、failure gate、aggregation 的绝对位置，并在同一坐标系中比较；hook 子切片仍负责校验局部语句确实存在。无生产代码修改。
- Parent SHA：d365a19d4bda19f7b3c9baea26a9ede4c2cab085。当前 run fail 是 source-checker 索引逻辑问题，需新 SHA Actions 验证。

---

## 2026-12-27 — 修正 firmware-update rollback checker 的函数名参数

- Process inventory/lifecycle run #52086049989（SHA `7e7445422cd4ab04a12d4c193e349921fe9900c9`）中 firmware-update snapshot 和 selective rollback regression 本身 PASS，随后 inline checker 抛出 `AssertionError: missing function definition: flash_firmware(void)`。
- 根因已明确：`c_function_body(source, function_name)` 内部自行追加 `(` 搜索函数定义，调用端却传入了含括号的 `flash_firmware(void)`，实际搜索字符串成为 `flash_firmware(void)(`。`rc.c` 中 `static int\nflash_firmware(void)` 定义存在且无需改产品源码。
- 将 checker 参数改为裸函数名 `flash_firmware`，让 helper 匹配真实定义并保留前一行 `static` 声明校验。新 SHA 的 Process lifecycle workflow 待验证。
- Parent SHA：02806aad405c8a55b1706c2617785ff56114f944。此为 CI source-checker false failure，产品 rollback policy test 已经 PASS。

---

## 2026-12-27 — 修正 USB printer hook errno-clear 顺序检查边界

- USB storage #52085513995（SHA `7013c1cc085b5f52031da627fcd8792a25b1bb59`）继续在 caller graph step 失败。对照 traceback 行号与该 SHA 的 exact workflow/source 后，失败实际来自 `assert "errno = 0;" in hook_launch`，不是声明检查。
- `hook_launch` 子切片从 `hook_wait_status = doSystem(...)` 开始，因此不会包含该命令之前的 `errno = 0;`。生产 `exec_printer_daemons()` 在 hook 分支中先清 errno 再执行命令，逻辑正常。
- checker 改为在完整 `printer_start` 函数体定位 command 前最近的 errno clear，再断言 clear → wait-status call → errno capture → normalization → failure gate → aggregation 顺序。只改测试契约，不改产品代码。
- Parent SHA：7e7445422cd4ab04a12d4c193e349921fe9900c9。新 SHA storage workflow 待验证。

---

## 2026-12-27 — 归一化 VPN client up/down hook 的 shell wait status

- 检查确认 `ipup_vpnc_main()` / `ipdown_vpnc_main()` 是 RC applet `ip-up.vpnc` / `ip-down.vpnc` 的返回函数；RC dispatcher 将 applet 返回值经 `rc_timezone_command_result()` 返回。
- 两个 callback 曾将 `doSystem()` 的原始 `system(3)` wait status 传给 `route_status_accumulate()`；child exit 1 的 raw wait status 常见为 256，若作为 applet exit status 返回，会被低 8 位截断为 0，导致调用者误判成功。
- 新增 `vpn_client_callback_script_status()`：清空 errno、捕获 raw wait status 与 errno、经 `rc_service_system_command_status()` 归一化为 errno-style status；up/down 使用相同 helper，既有 down cleanup 次序不变。新增回归覆盖 0/256/15/-1+errno，并扩展 VPN source checker 与 workflow path filters。
- Parent SHA：7013c1cc085b5f52031da627fcd8792a25b1bb59。本提交尚未运行；无本地完整 checkout，不声称本地测试通过。

---

## 2026-12-27 — 修正 USB printer hook 声明检测的函数体切片误差

- USB storage #52084956111（SHA `468d5abf40aebd866f40243bc9f1a0022d7df3c2`）的 caller graph 检查在 line 491 失败；前置 RWFS/MTD、daemon 与 stop policy regression 均通过。
- 第二次检查表明 `services_usb.c` 中声明 `int hook_wait_status, hook_errno;` 确实存在，但 `function_body()` 生成的 `printer_start` 片段未稳定包含该局部声明（嵌套函数体抽取边界不适合检查作用域声明）。
- 将该声明断言改为在完整 `services_usb.c` 源文件文本中检查；命令调用及 errno normalization 顺序仍在 hook 子片段中检查。纯 checker 修复，不改产品代码。
- Parent SHA：cb0d4c9f4dc8fad6579da67655ed0e35b9987958。新 SHA USB storage workflow 待验证。

---

## 2026-12-27 — 同步 GPIO 与 firmware-update wait-status source contracts

- Exact SHA `468d5abf40aebd866f40243bc9f1a0022d7df3c2` 的 Shared `_eval` workflow #52084956026 SUCCESS：GNU89/ASan/UBSan 的 redirection、signaled-child normalization、synchronous wait cleanup 与 source contract 全部通过。
- GPIO lifecycle #52084956162 的 C policy binaries 全通过，最后 checker 失败于 `check_gpio_btn_lifecycle.py:205`：它仍要求 `WEXITSTATUS(status)` 直接出现在 `_eval()`，而产品现在正确委托给 `shutils_eval_wait_status_result()`。checker 改为验证 helper 集成以及 WIFEXITED/WEXITSTATUS/EIO policy；GPIO workflow path filter 同步新增 helper 头文件。
- Process lifecycle #52084462649（parent SHA `08969a061364341d5f1778264add9e835734b8a1`）在 firmware-update service snapshot regression 的 inline Python line 340 失败：checker 对 C 源先删除所有空格，再查找包含空格的 shell 字符串，导致 iappd/ddnsto 两个合法启动命令都匹配失败。改为在原始函数体检查 wait-status 命令和 normalization 顺序，保留命令参数内部空格。
- 本提交只修正两个 source checker/workflow contract，不改产品 C；准确 SHA Actions 待验证。未本地运行 checker。

---

## 2026-12-27 — 修复 _eval 被信号终止子进程返回 raw wait status

- 审查 `shutils.c::_eval()` 发现同步子进程退出处理仅对 `WIFEXITED` 解码；否则直接返回 `waitpid()` raw status。SIGTERM 的状态值通常为 15，会被调用者误认成 errno 15。
- 新增 `shutils_eval_wait_status_policy.h`：正常退出保留 `WEXITSTATUS`；子进程非正常终止统一返回并设置 `EIO`。`_eval()` 公共返回边界使用该策略，waitpid 本身错误仍保留实际 errno。
- 新增真实 fork/waitpid regression：正常 exit 0/7 保留，SIGTERM → EIO；扩展 shared-eval workflow 的 GNU89 + ASan/UBSan 步骤和 source checker，并更新 API 返回契约。
- Parent SHA：a2290586381568dee9c365f75372062cd7583bd3。无本地完整 checkout，未声称本地编译/运行；由新 SHA Actions 验证。

---

## 2026-12-27 — 修正 USB printer hook checker 的声明切片边界

- USB storage run #52084185922（SHA `122f000e08f0e168a35cdc415c095b6977fcea57`）的 storage caller graph 仍在 printer hook contract assertion 失败；前序 RWFS/MTD、Optware、storage eject、printer daemon regression 与 source graph assertions 均通过。
- 根因是 checker 先将 `hook_launch` 切片起点设为 `hook_wait_status = doSystem(...)`，随后错误地要求该切片包含位于命令之前的局部声明 `int hook_wait_status, hook_errno;`。
- 将声明断言改为检查完整 `printer_start` 函数体；wait-status command、errno capture、normalization、error gate 与 first-status aggregation 仍只在 hook 子切片中按顺序检查。不改生产源码。
- Parent SHA：`08969a061364341d5f1778264add9e835734b8a1`。Actions 已通过的独立步骤不因该 checker 修正重新解释；新 SHA storage workflow 待验证。

---

## 2026-12-27 — 对齐 Ralink IAPP stop checker 与 wait-status wrapper

- Process lifecycle #52084185863（SHA `122f000e08f0e168a35cdc415c095b6977fcea57`）通过 Process inventory、GNU89/ASan/UBSan policy tests 和 Ralink IAPP shell regression 后，失败于 `scripts/check_optional_app_start_status.py:218`。
- 产品 `services.c` 已将直接 `system("iappd.sh stop")` 放入 `stop_ralink_iappd_script()`，捕获 raw wait status 和 errno，再由 `rc_service_system_command_status()` 归一化；`stop_services()` 通过 `RECORD_SERVICE_STOP` 调该 helper。旧 checker 仍期望 macro 直接包含 system()，因此错误失败。
- 更新 checker 校验 stop_services 的 helper 调用以及 helper 的 errno 清零、wait-status 捕获、归一化、errno 恢复和返回顺序；不改产品实现。新 exact-head Process Actions 待运行。
- Parent SHA：`5d514fb1f76421eff5ca906e512d75085430dc52`。未本地执行 Python checker。

---

## 2026-12-27 — 对齐 OpenVPN TAP bridge checker 与命令状态归一化

- OpenVPN PID-file authority #52083738706（产品 SHA `2fdef56385d87273dc4cce09eb2418a63834de2b`）在 missing PID-file authority 和 shared procfs argv regression 后通过，但 TAP bridge step 的 checker 因 `openvpn_tapif_stop()` 已不再直接 `return doSystem(...)` 而抛出 ValueError。
- 生产函数现在先清零 errno，捕获 `doSystem()` 的 raw wait status 与 errno，再返回 `openvpn_command_wait_status(status, command_errno)`；该 helper 使用 `rc_service_system_command_status()` 将系统 wait result 转为 errno-style status。旧 checker 仍期待 raw direct return。
- 更新 `scripts/check_openvpn_tap_bridge_status.py`，保留 interface-down → bridge detach → failure propagation 顺序断言，并检查 remove-device command 的 errno clear、wait-status capture、normalized return 顺序；不改产品 C。
- Parent SHA：`122f000e08f0e168a35cdc415c095b6977fcea57`。无本地 checkout，未声称本地执行 Python checker。

---

## 2026-12-27 — 修正 PID 1 wait-status checker 的多行参数匹配

- `b949287...` 的 Process inventory/lifecycle #52083799440、PID 1 mdev #52083799409、AliyunDrive lifecycle #52083799396 均因同一条 checker 断言失败。
- `rc.c::init_router()` 的 copyscripts 日志参数跨多行排版；前次 checker fix 用连续原始字符串检查三项参数，Actions 抛出 AssertionError。wait-status/errno capture 和 `rc_service_system_command_status()` 顺序断言都已通过。
- 对 logger 参数片段去除空白后再比较，保留完整参数检查；不改 PID1 产品 C。由本提交重新触发相关 exact-head workflows。
- Parent SHA：1bfee51885e3c5f72e280fd09cd759a87206c98a。本地未运行 Python checker。

---

## 2026-12-27 — 修复 OpenVPN checker 函数体提取顺序

- VPN server lifecycle run #52083738802（产品 SHA 2fdef56385d87273dc4cce09eb2418a63834de2b）失败于 `check_vpn_server_lifecycle.py` 的 command normalization loop：`tap_stop` 未定义。
- TAP/TUN stop 函数体 extraction 原本放在 loop 之后，循环已引用这些变量。将 extraction 提前，并删除后续重复声明；不改产品 C/test。
- Parent SHA：3cf23073e66c3e8a7d53237431b5e5d82865c2aa。新 exact-head VPN Actions 待验证。

---
## 2026-12-27 — 对齐 USB printer hook wait-status source contract

- USB storage hotplug workflow #52083353836（SHA `8d56cca8f8dc5c0434215c2277c09b1af8dad5b6`）的 storage caller graph 已通过此前的 RWFS/MTD, reset_ss, restore-transaction, lock-boundary assertions，最终在 optional printer-hook source assertion 失败。
- `services_usb.c::exec_printer_daemons()` 已正确把 `doSystem()` 返回的 raw wait status 单独存入 `hook_wait_status`，捕获 `hook_errno`，通过 `rc_service_system_command_status()` 变成 errno-style `start_status`，失败时恢复 errno，再聚合 first status。旧 checker 仍查找 `start_status = doSystem(...)`，随后在 `printer_start.index()` 抛出 ValueError。
- 更新 `.github/workflows/storage-hotplug-stability.yml` 中的源契约，精确检查 wait-status、errno 捕获、normalization 与聚合的顺序；生产 C 逻辑没有改动。新 SHA 的 storage workflow 会重新运行该检查。
- Parent SHA：`b94928706110cfbc2d2b847ba551c323add0b078`。未本地运行 Python workflow checker。

---

## 2026-12-27 — 对齐 PID 1 copyscripts wait-status checker

- Process lifecycle regression #52083353545（源 SHA `8d56cca8f8dc5c0434215c2277c09b1af8dad5b6`）中 PID 1 clock C policy 测试本身 PASS、dev_init shell regression PASS、copyscripts CA/sensitive-publication tests PASS；最后的 `scripts/check_dev_init_boot.py` 在旧 copyscripts source assertion 抛出 ValueError。
- `rc.c::init_router()` 已使用 `copyscripts_wait_status = system(...)`，单独捕获 `copyscripts_errno`，再通过 `rc_service_system_command_status()` 归一化，并把结果汇入 boot first-error 状态。checker 仍要求旧式 `copyscripts_status = system()` + `rc_service_start_status_with_errno()`。
- 更新 checker 检查当前 wait-status/errno 捕获、system-command normalization、详细日志及 boot status aggregation 的顺序；不改产品逻辑。由新提交 exact-head Process workflow 重新验证。
- Parent SHA：`2fdef56385d87273dc4cce09eb2418a63834de2b`。未本地运行 Python checker；故不声称本地 PASS。

---

## 2026-12-27 — 归一化 OpenVPN TAP/TUN shell command wait status

- 审计确认四个 interface helper 将 `doSystem()` 原始 system(3) wait status 直接传播到 errno-style startup/rollback status。child exit(1) 会产生 256，可能被错误地当成 errno。
- 新增 `openvpn_command_wait_status()`，委托 `rc_service_system_command_status()`，将 child exit/signal 映射 EIO、保存 system() 自身 errno，并恢复规范 errno。TAP/TUN start/stop 所有直接 `doSystem()` 调用现在都清 errno、捕获 errno、归一化状态。
- `openvpn_start_rollback_policy.c` 新增 helper regression，覆盖 success、256、-1/ENOENT、-1/0；`check_vpn_server_lifecycle.py` 新增每个函数的精确调用计数/顺序契约。
- Parent SHA：ec3c282fbec229e4f873aeabde596d7ca8becbd7。无完整本地 checkout，未声称本地编译/测试通过。

---
## 2026-12-27 — 对齐 GPIO factory-reset checker 到 MTD erase 状态规范化

- GPIO button stability run #52082856552（SHA 6d1f16b...）在 `scripts/check_gpio_btn_lifecycle.py` 失败：checker 仍期待 `erase_storage()` 原始 `return doSystem(...)`。
- 产品 `erase_storage()` 已在 `0298dcf...` 标准化 raw wait status/errno，并由 MTD workflow #52081691437 的 GNU89 + ASan/UBSan helper regression 与 source checker 验证通过。
- GPIO checker 现在验证 errno reset、wait status 与 errno capture、`rc_service_system_command_status()`、失败 errno restore 和 normalized return 顺序；没有修改产品 C。
- Parent SHA：8d56cca8f8dc5c0434215c2277c09b1af8dad5b6。

---
## 2026-12-27 — 接受有界截断的长 procfs comm，修复 inventory 扫描误报

- `6d1f16b...` test diagnostics 定位到 Actions runner 的 PID 3 `pool_workqueue_release`：`/proc/3/stat` 的 comm 长于本地 16 字节 identity 字段，旧 parser 返回 EPROTO，进而让任意 daemon 的 process inventory 扫描失败。
- 移除超长 comm 的硬失败；仍只保存 `identity->comm` 固定缓冲区内的前缀，并标记 `comm_truncated`。现有匹配逻辑要求截断 comm 同时有精确 argv0 basename 或 argv1 证据，不能仅凭前缀判定 RUNNING。
- 回归将原 `rejects_more_than_task_comm_buffer` 改为“long comm + argv1 evidence 可判 RUNNING”，并增加 `pool_workqueue_release` 式 unmatched kernel worker（empty cmdline）不得中止针对 dnsmasq 的 scan 测试。
- Parent SHA：6d1f16b15ee31ac2591b03d58624b2a79edc5c73。未本地运行 C/ASan/UBSan；待 Actions exact-head 验证。

---
## 2026-12-27 — 定位 process inventory EPROTO 失败

- process-lifecycle exact-head run #52081944929 对 `d7fea819...` 的 attempt 1 和 attempt 2 均在 `test_process_pidfile_missing_file_requires_inventory()` 失败：`process_pidfile_read_identity()` 返回 UNKNOWN/EPROTO(71)，测试需要 UNKNOWN/EAGAIN。
- fail-closed 状态没有发生降级：仍然是 UNKNOWN，identity 输出保持未发布。现有日志只能看到错误码，无法定位 `/proc` 扫描中哪个 PID/解析阶段引发 EPROTO。
- 本提交在 `PROCESS_PIDFILE_TESTING` 编译时，记录失败 PID、process name、stat parse bytes，以及空 cmdline/argv0 或缺少 NUL 的匹配进程；非测试编译完全不启用诊断。
- Parent SHA：d7fea819213178d34e48a2d2df906dd3fe972250。本提交不改变扫描逻辑或生产行为，待 Actions 回传阶段诊断后立即修 root cause。

---
## 2026-12-27 — 修正 firmware notification IAPP stop source contract

- XY-C1 #52081136298（SHA feca1edbc4426ff33a37e988409137392c84b10e）在 `check_firmware_update_notification.py` line 408 失败：checker 期待 `stop_services()` 直接调用 `system("/usr/bin/iappd.sh stop")`。
- 源码实际通过 `RECORD_SERVICE_STOP()` 调用 `stop_ralink_iappd_script()`；此 helper 已捕获 wait status / errno、清除 stale errno、调用 `rc_service_system_command_status()`，失败时恢复 errno-style status。`stop_services()` 中 helper 的相对顺序是 mentohust → Ralink IAPP → vlmcsd。
- 更新 checker 验证新的真实 helper 和调用顺序，不改 services.c 行为；新 exact-head XY-C1 验证待完成。
- Parent SHA：8f182225e6679604a6e4ed5ec963da400e0a963e。

---
## 2026-12-27 — 对齐 MTD checker / workflow step 名称并确保触发

- `cd7a605b41abf1f7441d5933883ca788c2d4d19d` 修正了 MTD checker 的错误步骤名，但只修改脚本未见新 exact-head workflow run。
- 本提交将 MTD workflow 最后 checker step 明确命名为 `Verify MTD storage and RC shell-command status contracts`，并同步 checker 的 step-name expectation。Workflow YAML 在自身 path filter 内，更新后会为新的 complete tree commit 触发 run。
- Parent SHA：cd7a605b41abf1f7441d5933883ca788c2d4d19d。没有本地 checkout，待 exact-head Actions 验证。

---
## 2026-12-27 — 修正 MTD checker 的 workflow step 名称

- MTD run #52080882094（exact SHA 0298dcff23c46e710bc088841b23281306212b10）中此前的 MTD 专项 regressions 与 `service_start_status.c` GNU89/ASan/UBSan regression 均 PASS，源检查器最终因 workflow step-name 断言失败。
- `scripts/check_mtd_storage_save.py` 期待不存在的 `Verify RC MTD save/erase wrappers normalize system wait status`；对应 checker 实际由 `Verify MTD storage load/save and backup safety contracts` 执行。仅改为真实 step 名称。
- Parent SHA：663f748e110a85512f06594041fea6f9dd80cc57。

---
## 2026-12-27 — 修复 WAN IPv6 compact source contract 的字符串归一化

- WAN route #52081136308（SHA feca1edbc4426ff33a37e988409137392c84b10e）失败于完整函数 expected contract。定位到 `net6_compact = "".join(net6.split())` 会移除 C 字符串字面量内的空格，expected command 却仍保留 `ip -6 ...`，因此精确匹配必然失败。
- 现将 expected command 用相同的 whitespace compaction 规则处理，且将 raw-system 反断言改为 compact 形式；生产代码未改。
- Parent SHA：2923aa707f7b24b75bfa9a11682a33b2e0113908。

---
## 2026-12-27 — 对齐 AliDDNS CA bootstrap 的 RC status contract

- AliDDNS API transport run #52080881947（exact SHA 0298dcff23c46e710bc088841b23281306212b10）在 CA bootstrap compound source contract 失败。实际 shell implementation 的 stage extraction、trusted parent checks、CApath link identity、atomic publication、BusyBox mv -T 及 status tests 均满足 checker 的相关条件。
- 唯一不匹配是 checker 期待旧的 `int copyscripts_status = system(...)`。当前 `init_router()` 已正确清零 errno、单独捕获 `copyscripts_wait_status` 和 `copyscripts_errno`，以 `rc_service_system_command_status()` 规范化，并将错误并入 `boot_services_status`。
- 已更新 checker 检查真实 status capture/normalization/aggregation 顺序；不改产品 CA/RC 逻辑。新 exact-head AliDDNS workflow 待验证。
- Parent SHA：feca1edbc4426ff33a37e988409137392c84b10e。

---
## 2026-12-27 — 稳定 WAN IPv6 flush source contract

- WAN route #52080708139（exact SHA bd05be44f68b6abd52c05a897fe4178c5b54b055）在更新后的 inline checker 中仍 FAIL，Python 报 line 1267。独立读取相同 SHA 的 net6.c 已确认 `clear_all_addr6()` 和 `clear_all_route6()` 均有 errno reset、wait status/errno capture、`rc_service_system_command_status()`、失败 errno restore 与规范返回。
- 为绕开通用 `body()` 提取偏差，改成 whitespace-compacted full-function exact contract；仅修改 workflow source assertion，不更改网络 cleanup 产品逻辑。
- Parent SHA：bfbd91400b33a9862fcea0364ad1e4adaeefaf32；新 exact-head WAN route regression 待验证。

---
## 2026-12-27 — 修复 wireless source contract heredoc 缩进

- Wireless radio state exact-head run #52080367428（SHA 2b067d9ac0c4c6fc672a54681551747785e6c70c）在最后一段 Python source contract 报 `IndentationError: unexpected indent`。注入块首行保留原断言行前缀并再次添加 YAML 的 10 空格，首行错误多缩进一级。
- 仅去除该首行多余的 10 个空格；下一行仍是 heredoc 的顶层断言。未改 C 源码或策略逻辑。
- Parent SHA：0298dcff23c46e710bc088841b23281306212b10；新 exact-head Wireless regression 待验证。

---
## 2026-12-27 — 正规化 RC MTD save/erase 的 shell wait status

- 代码审查发现 `write_storage_to_mtd()` / `erase_storage()` 直接将 `doSystem()` 的 system(3) wait status 返回 RC 调用者；child exit(1) 的 256 会污染 errno-style startup status，且调用者可能继承之前操作的 stale errno。
- 两个 wrapper 现清零 errno，捕获 wait status 与 operation errno，调用 `rc_service_system_command_status()`；普通 child failure -> EIO，system() 自身失败 -> operation errno，失败时恢复 errno。
- MTD source checker 验证两个 wrapper 都按该顺序调用 helper；MTD workflow 额外执行 `tests/service_start_status.c` GNU89 + ASan/UBSan regression，其已有测试覆盖 child exit/signal 与 `system() == -1` errno 映射。
- Parent SHA：bd05be44f68b6abd52c05a897fe4178c5b54b055。没有本地 checkout，不声称本地编译通过。

---
## 2026-12-27 — 修正 WAN IPv6 global flush source contract

- WAN route run #52080039853（exact SHA f391953cd0666fc80d0202851c120d7d66fc14d6）在 inline Python 源码断言失败；`clear_all_addr6()` / `clear_all_route6()` 已捕获 `doSystem()` raw wait status 和 errno，调用 `rc_service_system_command_status()`，失败时恢复 errno，返回规范 status。
- 旧 checker 仍要求直接 `return doSystem("ip -6 addr/route flush...");`，与实际已标准化的实现冲突。现按两个函数分别校验 errno reset、wait-status capture、errno capture、normalizer、errno restore 与最终 return 顺序。
- 仅修 `.github/workflows/wan-route-status.yml` 静态契约，不改产品源码；新 exact-head WAN route run 待验证。
- Parent SHA：136433e7c61f90ac5e8684d16f22345ebfb6807a。

---
## 2026-12-27 — 对齐 firmware-update DDNS_TO source checker 到规范化 wait status

- XY-C1 run #52080100018（exact SHA 5b6a6707a787cc51e2888b51d17ec46e5295474d）在 source checker `scripts/check_firmware_update_notification.py` 第 240 行失败。前序 compile-time/policy regression 步骤通过；失败断言要求 `WIFEXITED(wait_status)` 出现在 DDNS_TO start wrapper。
- 生产 `firmware_update_start_ddnsto()` 用 `system()` 捕获 wait status 与 errno，调用 `rc_service_system_command_status()`，非零则恢复 errno 并快返；只有成功后才运行独立 process-presence 检查。子进程 0/1/3 语义由 `firmware_update_ddnsto_process_presence()` 单独处理。
- Checker 现检查实际规范化与顺序，不再错误要求启动 wrapper 重复解码 wait status。没有修改产品 C；新 exact-head XY-C1 待跑。
- Parent SHA：2b067d9ac0c4c6fc672a54681551747785e6c70c。无本地 checkout，未本地执行 checker/build。

---
## 2026-12-27 — 规范化 MLME RadioOn command wait status

- `wireless_mlme_radio_set_power()` 原样返回 `doSystem()` 的 system(3) wait status；上层 `wireless_radio_normalize_error()` 把 child exit(1) 的 256 转成 -256，污染无线控制 errno domain。`system() == -1` 的 errno 也未被单独捕获，且调用前未清除 stale errno。
- 现捕获 raw wait status 和 errno，调用 `wireless_radio_command_error_status()`；child exit/signal 映射 -EIO，system() 自身错误映射到对应负 errno，失败 errno 在日志前恢复。
- policy test 的名称改为通用 command wait-status test；workflow 增加 MLME callback source contract，要求 errno reset/capture、normalizer、errno restore 和规范返回。
- Parent SHA：5b6a6707a787cc51e2888b51d17ec46e5295474d。没有本地 checkout，未声称本地测试/编译通过；exact-head Actions 待验证。

---
## 2026-12-27 — 修复 wireless 802.1X source matcher 的首匹配歧义

- Wireless radio state run #52079381616（exact SHA 9bc7f0d2c95ef36af324b0b00a5307099a394971）在前序 policy regressions/source contracts 通过后，最终检查器的 802.1X `doSystem()` 命令计数断言失败。
- 根因是 `function_body(source, "start_8021x_wl(")` / `_rt` 首次命中更早的 peer-restore callback 调用表达式，函数提取范围不正确；真实 `start_8021x_wl(void)` 和 `start_8021x_rt(void)` 定义均有两处受检 command status。
- 使用四个完整函数定义签名检查 iNIC 两个 callback 各 1 处、802.1X 两个 band 各 2 处；不改产品源码。新 workflow exact-head Actions 待验证。
- Parent SHA：f391953cd0666fc80d0202851c120d7d66fc14d6。未本地运行 checker/build。

---
## 2026-12-27 — 同步 XUPnPD runtime Lua copy wait-status 检查器

- WAN route status run #52078566888（exact head 7880639391cb785f3b01760b26f9730accd69443）在 `scripts/check_xupnpd_startup.py` 失败，因为 source checker 仍寻找旧的 `copy_status = doSystem("cp -f ...")`。
- `net.c` 已将 runtime Lua copy 改为 capture `copy_wait_status/copy_errno` 并调用 `rc_service_system_command_status()`，普通非零 exit/signal → EIO，`system() == -1` 保留 errno，失败设置 `errno = copy_status`。本次检查器同步到实际新契约，并确认调用者在 checker 改动后也被 workflow push/PR path filters 覆盖。
- Parent SHA：34e73664018ff3420c0d00f045f3ace0e31684c3。未改生产 C，未本地运行 checker；新 WAN-route exact-head Actions 待验证。

---

## 2026-12-27 — 对齐 LAN DHCP callback IAPP wait-status source contract

- WAN DHCP callback run #52079381605（exact SHA 9bc7f0d2c95ef36af324b0b00a5307099a394971）在前两项 GNU89 回归与 LAN DHCP deconfig C policy tests 通过后，失败于 checker 对旧 IAPP 变量声明和旧 status helper 的断言。
- 生产 `udhcpc_lan_bound()` 已正确捕获 raw `system()` wait status，调用 `rc_service_system_command_status()`，并在失败后恢复规范化 errno；checker 的期望未随产品变更更新。
- 现契约验证 wait-status declaration/call、errno reset/capture、normalizer 参数、失败日志和 errno restore 顺序。未更改产品 C；本提交 exact-head WAN DHCP callback/Process/AI checks 待 Actions 验证。
- Parent SHA：f2b52d1de90a9ab2fbac24abe27513c15996a349。无本地 checkout，未声称本地 checker/build 通过。

---

## 2026-12-27 — 修正 XUPnPD wait-status checker 的字符串空格误报

- XUPnPD run #52078567447（exact head 7880639391cb785f3b01760b26f9730accd69443）中，XUPnPD storage trust regression 与 staged directory-copy wait-status regression 两项 GNU89 + ASan/UBSan 测试均 PASS；source checker 第 5 步失败。
- 根因：checker 对函数文本压缩空白时，也删除 shell command 字符串字面量内部空格，导致它不能匹配含空格的正确命令。生产 net.c 三处 command wait-status normalizer 均已存在；本次改为对原始函数文本匹配完整调用，再用 compact text 检查 errno capture/normalizer/return。
- Parent SHA：672fce6cf7c1c29827db594f49b0ce2dbb12980e。未改产品 C，未本地执行 checker；修复后的 XUPnPD exact-head workflow 待 Actions 证明。

---

## 2026-12-27 — 修正 IPv6 cleanup checker 的字符串空格误报

- IPv6 service-type run #52078764608（exact head cc073ca0de8e166f77f896a05c1aa6473c226ac9）前 9 个编译和回归步骤全部 SUCCESS；第 10 步 checker 对两个 clear_all_* helper 报断言失败。
- 根因：checker 删除整个 C 函数的所有空白字符时也删除了 shell command 字符串字面量内部的空格，然后与保留命令空格的 expected text 比较，造成误报。生产 net6.c 的两个 wait_status/doSystem 调用都正确。
- 现改成对原始源文本比较完整命令调用，其他 wait errno capture、normalizer、errno restore、return 仍使用 compact contract。未更改产品源码；新提交 exact-head IPv6 workflow 待验证。
- Parent SHA：9bc7f0d2c95ef36af324b0b00a5307099a394971。无本地 checkout，未声称本地 checker/build 通过。

---

## 2026-12-27 — 规范化 LAN restart 与 DHCP-bound IAPP restart wait status

- `full_restart_lan()` 和 `udhcpc_lan_bound()` 原先把 `system("/usr/bin/iappd.sh restart")` 的 raw wait status交给 `rc_service_start_status_with_errno()`；该 helper 保留正 status，因此子进程 exit(1) 会将 256 当成错误码向上返回。
- 两处现改用 `rc_service_system_command_status()`：普通 child nonzero exit/信号映射为 EIO，`system() == -1` 保留真实 errno。诊断日志同时报告 normalized status、raw wait status 和 captured errno；LAN restart status aggregation 与 DHCP lease callback继续流程保持不变。
- Process lifecycle workflow 增加两个生产 caller 的静态源契约；现有 service-start status regression 已覆盖 256、32512、signal 和 -1/ENOENT。
- Parent SHA：dce3831afb7723523b6e59599a790a05956e2627。无本地 checkout，未声称测试/构建通过；本次 Process/XY-C1/AI exact-head runs待验证。

---

## 2026-12-27 — 规范化 USB printer optional hook shell wait status

- `exec_printer_daemons()` 原先将 `doSystem("/opt/bin/on_hotplug_printer.sh ...")` 的 raw wait status直接存进 `first_status`；hook exit(1) 会将 256 作为服务启动错误返回，误入 errno-domain。
- 现捕获 hook wait status/errno，使用 `rc_service_system_command_status()`：非零 child exit/信号转换为 EIO，`system() == -1` 保留真实 errno；失败 errno 同步写回，日志保留 normalized status/raw wait status/errno。
- 可选 hook 失败后仍继续启动核心 printer daemon，first-failure aggregation 的语义保持不变。Process lifecycle source checker 新增 production caller contract；既有 `service_start_status.c` 已测试 normalizer 边界。
- Parent SHA：cc073ca0de8e166f77f896a05c1aa6473c226ac9。没有本地 checkout，未声称测试/编译通过；本次 Process/XY-C1/AI exact-head runs 待验证。

---

## 2026-12-27 — 规范化 IPv6 全局路由/地址清理 wait status

- `net6.c` 的 `clear_all_route6()` 与 `clear_all_addr6()` 原样返回 `doSystem()` 的 system(3) wait status；IPv6 disable 的 `rc_ipv6_disable_cleanup_apply()` 聚合回调以及 IPv6 enable 清理路径会把 raw exit(1)=256 当成 errno-style status 向上返回。
- 两个 helper 现清 errno、捕获 wait status/errno，并用 `rc_service_system_command_status()` 规范化：child nonzero/signal → EIO，`system() == -1` 保留真实 errno。错误状态写回 errno。
- `ipv6_cleanup_policy.c` 新增 status-normalizer 回归；IPv6 service-type workflow 增加 GNU89 + ASan/UBSan 执行步骤，并由 `check_ipv6_service_type_status.py` 静态检查两个生产 helper 确实使用统一 normalizer。
- Parent SHA：7880639391cb785f3b01760b26f9730accd69443。本地无完整 checkout，未声称测试/交叉构建通过；新 commit exact-head Actions 待验证，L3/L4 未验证。

---

## 2026-12-27 — 规范化 XUPnD staging/runtime shell wait status

- `doSystem()` 返回 system(3) 原始 wait status。XUPnD 的 `cp -rf` stage callback 直接返回 raw status；`rm -rf` discard callback 把正 wait status当 errno；runtime Lua `cp -f` 也将 raw wait status传播给 startup caller。exit(1) 会产生 256，而不是 errno。
- 三处现在先清 errno、capture wait status/errno，再用 `rc_service_system_command_status()` 统一转成 errno domain。普通非零退出或 signal → EIO，`system() == -1` 保留 errno；失败后设置 errno并保留 primary copy failure，不让 cleanup unlink 覆盖。
- XUPnD staged directory-copy policy 测试新增 0、exit(1)、exit(127)、signal、-1/ENOENT、-1/no errno 覆盖；XUPnD config workflow 新增 ASan/UBSan 运行和静态源契约。未在本地运行测试。
- Parent SHA：43857919baac31eb55cfb1f46dcdb607a2d7e6ad。新提交 XUPnD/Process/XY-C1/AI handoff exact-head Actions 待验证；L3/L4 未验证。

---

## 2026-12-27 — 规范化 flash_firmware() 自定义关机脚本 wait status

- shutils.c 的 doSystem() 直接 return system(cmd_buf)，所以 flash_firmware() 的自定义关机脚本 exit(1) 会得到 raw wait status 256。旧代码将 script_status > 0 直接写入 saved_errno，错误地把 256 当 errno 传播。
- flash_firmware() 现捕获 script_wait_status/script_errno，并使用 rc_service_system_command_status()。普通非零退出或信号终止映射 EIO；system() == -1 保留实际 errno。失败路径继续恢复后台服务，最后恢复规范化 errno。
- 已扩展 Process lifecycle source-contract 检查调用顺序和日志字段；现有 firmware-update GNU89/ASan/UBSan policy regression 覆盖 exit(1)、exit(127)、signal、ENOENT，并在 workflow 中一起运行。未在本地执行测试。
- Parent SHA：1532404a9e11618687dbdbc07c8b41ecbbdbfe58。等待该提交 exact-head Actions；L3/L4 未验证。

---

## 2026-12-27 — 修复 PID 1 notification workflow 的 HDD tuning 过期断言

- PID 1 notification queue run #52077203890（exact head 8120749c77dad491662ee70c34f06b65106603c5）的前 9 个编译/测试步骤 SUCCESS；第 10 步 source contract 对 HDD tuning 的旧 system() 变量及旧 normalizer 假设触发 ValueError: substring not found。
- 当前生产源码使用 hddtune_wait_status = system(...)、捕获 errno、调用 rc_service_system_command_status()，并在日志输出 wait status。已同步 workflow checker，继续验证清 errno→调用→捕获→规范化→日志→action result 合并顺序。
- Parent SHA：d3cdfdce5c43ae7ff5096587ea7b65f49a4af7fd。未改产品 C；未在本地运行该 Actions heredoc。新 SHA exact-head regression 待 GitHub Actions 验证。

---

## 2026-12-27 — 同步 PID 1 dev_init/MTD wait-status 静态检查契约

- AliyunDrive WebDAV lifecycle run `#52076974426`（exact head `74753ba501abb36d6a599629d3fb1ea08a5831d4`）中，二进制 QEMU、WebDAV 生命周期和 shell policy regressions 均通过，随后 `scripts/check_dev_init_boot.py` 因仍断言旧的 `mtd_unlock_status = system(...)` 而失败。
- 父提交 `b680e67081649c7f6aea06efcb21fda75d9d6ed5` 已将 PID 1 dev_init/MTD unlock 转为独立 wait status 变量并使用 `rc_service_system_command_status()`。检查器尚有多处旧断言（包含后续不会执行到的 dev_init 和 MTD call/order/normalizer/log contracts）。
- 本次更新全部 11 处 dev_init 源码字符串、MTD wait-status 变量、normalizer 断言和日志格式顺序；未改产品源码。AliyunDrive 和 Process Actions 将在此修复 SHA 上重新验证。
- Parent SHA：`d5cc64b17054d79a00d34794deadab2182da33f8`。未在本地运行完整 checker；不声称测试/构建通过。L3/L4 未验证。

---

## 2026-12-27 — 修正 full-width comm 回归夹具缓冲区长度

- 在 `aa8ce4b5eb7f3c04a1fa9614372e9492154dfe78` 的新测试夹具中，comm 缓冲区终止符误用了 fake stat 文本缓冲区的 sizeof，导致写越界。立即改为明确的 17 字节本地数组：复制 16 个可见字节并在索引 16 终止；生产代码逻辑不变。
- 父 SHA：`aa8ce4b5eb7f3c04a1fa9614372e9492154dfe78`。后续 exact-head GNU89/ASan 检查将验证此夹具；前一提交不应视为已验证。
 
---

## 2026-12-27 — 接受 TASK_COMM_LEN 完整 16 字节字段，仍拒绝超界记录

- 后续真实 procfs PID-file 回归显示，之前把 comm 上限设为 15 个可见字节过于严格：task->comm 是 16 字节固定缓冲区，完整占用该缓冲区时 proc stat 字段可能呈现 16 字节。进程扫描会因为一个这样的任务而整体 UNKNOWN，阻止 PID-file 缺失路径继续确认当前服务身份。
- 现在仅拒绝超过 16 字节的 comm；15/16 字节都按截断身份处理，仍必须通过 argv0/argv1 证据匹配，不能仅凭前缀接受。测试增加完整 16 字节无 NUL 字段+argv1 的成功案例，并保留 17 字节字段 EPROTO / 不发布部分快照的拒绝案例。
- 父 SHA：`8120749c77dad491662ee70c34f06b65106603c5`。Process inventory 与 PID-file exact-head Actions 待验证；另保留 PID-file 测试失败时的 errno/state 诊断输出，以便识别是否还有其他 procfs 竞态。未声称本地编译或测试。
 
---

## 2026-12-27 — 规范化 stop_services() 中 iAPP shell wait status

- `stop_services()` 原先把唯一直接 system(3) stop hook `/usr/bin/iappd.sh stop` 的 raw wait status 直接作为服务停止结果返回；exit(1) 会产生 256，而不是 errno-style EIO，尽管外层 stop failure errno 聚合能兜底。
- 新增 `stop_ralink_iappd_script()`，统一通过 `rc_service_system_command_status(wait_status, wait_errno)` 将非零 child exit/signal 映射为 EIO，并在失败时把规范化结果写回 errno；`system() == -1` 保留真实 errno。stop_services 的 first-failure 逻辑未改变。
- service_start_status 回归覆盖 exit(1)、exit(127)、signal、ENOENT 在 stop 聚合中的错误码与 errno 传播；Process lifecycle workflow 增加静态源码契约。
- Parent SHA：`74753ba501abb36d6a599629d3fb1ea08a5831d4`。无本地 checkout，未声称本地执行测试或编译；等待本次 exact-head Actions。L3/L4 未验证。

---

## 2026-12-27 — 规范化固件更新回滚中 iAPP / DDNSTO shell wait status

- `firmware_update_start_ddnsto()` 与 `firmware_update_start_iappd()` 旧实现把 `WEXITSTATUS(system_wait_status)` 直接作为正数启动失败返回，虽然 `errno` 被设置为 EIO；例如 shell exit 1 会伪装为 errno EPERM，破坏启动错误的 errno 语义。
- 两个 wrapper 现统一调用 `rc_service_system_command_status(wait_status, wait_errno)`：成功返回 0，`system() == -1` 保留实际 errno，其余 child nonzero exit / signal 统一返回 EIO。原有进程 postcondition 检查仍在成功启动后执行。
- 新增 firmware-update policy 回归覆盖 wait status 256、32512、9 与 `system() == -1/ENOENT`，并验证错误传递到 restore postcondition；Process workflow 源码契约检查两个生产 wrapper 均使用 normalizer 且不再直接处理 WEXITSTATUS。
- Parent SHA：`b680e67081649c7f6aea06efcb21fda75d9d6ed5`。本次 Process lifecycle、AI handoff 和 XY-C1 exact-head Actions 待验证；无本地 checkout，未声称执行编译/测试；L3/L4 未验证。

---

## 2026-12-27 — 为真实 procfs PID-file 回归失败增加诊断信息

- Process lifecycle run `#52075992004`（head `fefb1ca53c82da290f1b62aa54bf6b1be960d5bc`）的进程扫描/GNU89/ASan 相关步骤通过，但 PID-file 缺失文件测试在 `errno == EAGAIN` 断言失败。该测试会扫描 runner 的真实 `/proc`，故目前不能仅凭失败断定是 comm 长度边界还是运行时进程竞态。
- 在失败断言前增加 state/errno/strerror 输出，保持原有严格断言不变，以便下一次 exact-head Actions 精确定位 UNKNOWN 错误来源；没有放宽产品行为或测试预期。
- 父 SHA：`aec96ced3bf059521dac240703d5eb65e9dafba0`。本诊断变更的 Process lifecycle Actions 待运行；未声称本地测试通过。
 
---

## 2026-12-27 — 修复 Wireless radio workflow 的未定义测试变量

- Wireless radio state run #52076218422（exact head `80e2134b14c9fa786581feb5c7d53e4fa9992919`）在 `Compile and verify radio state publication gates` 的 Python 源码契约阶段失败，日志为 `NameError: name 'tests' is not defined`。
- 该 heredoc 已将 `tests/wireless_radio_policy.c` 载入 `notification_test`；两个 iNIC 回归断言却引用未定义的 `tests`。本次将两处引用统一到已加载的 `notification_test`，保留原测试名称与断言，不改产品 C。
- Parent SHA：`89e99e93ce4a560195f363ad6d0e38af5c34c921`。新提交的 Wireless radio state 和 AI handoff Actions 必须按 exact head 验证；THIS COMMIT。无本地 checkout，未声称本地执行 checker/编译/测试；L3/L4 未验证。

---

## 2026-12-27 — 修复 Wireless radio workflow YAML 缩进

- 前一提交 `67b75f48cce1b69af928cf714c65ba1053942f5d` 更新 iNIC TxPower 源检查断言时，后两行没有保留 YAML `run: |` 的缩进，导致 Actions 将 workflow 文件本身标记为失败且没有创建 job（run `#52076116742`，jobs 为空）。
- 已把新增的两条断言缩进恢复到与同一 Python heredoc 其余语句一致；断言内容不变。接下来验证该修复的 Actions 是否重新启动实际 Wireless radio state workflow。
- 父 SHA：`67b75f48cce1b69af928cf714c65ba1053942f5d`。尚未宣称 YAML lint 或 Actions 通过。
 
---

## 2026-12-27 — 更新 iNIC TxPower 命令失败传播的源检查契约

- `wireless-radio-state` run `#52075818760` on `5b9fc9fc91a1fba0e74d057746d0ef7223886ab4` reached the final Python source-contract stage; its line 456 assertion still required `wireless_inic_radio_prepare_on()` to return the raw `system(3)` wait status.
- The parallel product fix correctly converts a failed `doSystem()` wait status via `wireless_radio_command_error_status(status, errno)`, restores errno from the normalized negative error, and returns `error_status`. Updated the workflow source contract to require this normalized behavior. Existing unit coverage `test_inic_command_wait_status_is_not_misreported_as_errno` remains required; no product source changed here.
- Parent SHA: `fefb1ca53c82da290f1b62aa54bf6b1be960d5bc`. Wireless radio exact-head Actions after this checker repair are pending.
 
---

## 2026-12-27 — procfs task comm 超过内核上限时 fail closed

- Linux 4.4 `fs/proc/array.c` 通过 `get_task_comm(tcomm, task)` 把固定大小 `task->comm` 输出为 `/proc/PID/stat` 的 comm；`TASK_COMM_LEN == 16`（含 NUL），因此可见字段最多 15 字节。现有 parser 把任意更长 comm 当作普通 15 字节截断候选，可能在 argv1 恰好匹配时将伪造/损坏 stat 记录接受为 RUNNING。
- `proc_parse_stat()` 现在明确拒绝 `comm_length > sizeof(identity->comm)-1`，返回 EPROTO；合法 15 字节截断名仍通过 argv 证据消歧。新增回归构造超长 comm 且提供匹配 argv1，必须得到 UNKNOWN、EPROTO 且不发布部分快照。
- 父 SHA：`5b9fc9fc91a1fba0e74d057746d0ef7223886ab4`。进程生命周期精确 SHA Actions 待验证；未在本地执行编译/测试。
 
---

## 2026-12-27 — procfs stat PID 字段拒绝符号与前导空白

- 发现 `proc_parse_stat()` 用 `strtol()` 比较 PID 数值，但未先限制 PID token 的词法格式；`+123 (comm) ...` 与 ` 123 (comm) ...` 会被转换为 PID 123 并接受，尽管 `/proc/PID/stat` PID 字段是无符号十进制 token。对强调 fail-closed 的进程身份扫描器，这会把格式损坏/伪造的 stat 记录误当作有效快照。
- 现在在转换前只允许 PID 数字段和其后的空格，拒绝符号、前导空白及其他字符；仍使用 `strtol` 做溢出检测和 expected PID 比较。新增回归覆盖 `+123`、` 123`、`-123`，并断言结果 UNKNOWN/EPROTO 且不发布部分快照。
- 父 SHA：`89d06b7ea40bd6fb06f2a10f3571e4caaf8b042d`。流程触发 `process-lifecycle-regression.yml` 与 `process-lifecycle-inventory.yml`；精确 SHA Actions 待验证。没有本地 checkout，未声称本地编译或执行测试。
 
---

## 2026-12-27 — PID1 reap-queue checker delimiter correction

- Follow-up to `628c62876082ec1c8dfd592c8f1708793fc0f2b3`: make the source checker delimit the queue helper at the literal `#endif` token. This avoids an escaped-newline mismatch in the checker while leaving the new queue validation, runtime tests, and fail-closed production behavior unchanged.
- Parent SHA: `628c62876082ec1c8dfd592c8f1708793fc0f2b3`. Re-run the BusyBox PID1 reap-queue workflow on this exact checker SHA; no local execution is claimed.
 
---

## 2026-12-27 — BusyBox PID 1 拒绝损坏的 deferred-reap PID 批次

- 发现 `init_reap_queue_drain()` 只验证 count/capacity，却没有验证每个 queued PID。若队列内容损坏为 0/负数或无法往返转换的 pid_t，旧实现会把错误元素复制出去并清空队列；`mark_terminated()` 会忽略非正 PID，导致旧 action 的 PID generation 未被清除，后续 fork 可能复用 PID 时破坏 PID1 reap 边界。
- 修复先完整验证整个批次的 PID 为正数且 `sig_atomic_t -> pid_t -> sig_atomic_t` 可往返，再进行复制和清空。非法批次返回 -1、不修改输出缓冲区、不清队列；现有 `flush_pending_reaped_children()` 因此走 halt fail-closed 分支。
- 新增 GNU89-compatible 回归覆盖 0 和负 PID，并断言队列与输出均保持原样；源检查器验证校验发生在复制/清队列之前。父 SHA：`4cf09738fd057ee1f5596365de62ce3432671ab1`。精确 SHA Actions 待验证；无本地 checkout，未声称本地执行编译或测试。
 
---

## 2026-12-27 — 修复 DHCPv6 IA 多前缀清理检查器的换行误报

- 精确 SHA `95c9d90bfe76fef13226473a4b9527b2a8da9fe5` 的 DHCPv6 IA workflow #52073668038 中，GNU89/ASan 策略回归和 DHCPv6 运行时/状态测试均通过；最终 `check_dhcp6c_ia_publication.py` 在 line 472 因源码参数跨行而断言失败。
- `dhcp6c_ia_retry_timerless_prefix_cleanup()` 实际正确把 `ia->cleanup_pending`、`sp->cleanup_pending` 和 timer 状态传入新策略；checker 只在这一项参数匹配前规范化函数体空白，保留调用和遍历断言。没有删除断言，也未改变 DHCPv6 产品逻辑。
- 父 main SHA：`ed7a4bba953038e992ea9430b419d8da6b2d350a`。本次修复后的 DHCPv6 exact-head Actions 待验证；未声称本地运行完整 checker 或固件编译。
 
---

## 2026-12-27 — 修复 MTD restore 回归测试未加载生产进程身份函数

- 历史精确 SHA `0ea986ce0f442578b5f23462727197870e104ca7` 的 MTD storage workflow #51558433898 与 USB storage hotplug workflow #51558434152 均在 restore regression 失败；失败点是测试 shell 直接调用 `func_rstats_identity`，但该函数仅定义在子进程执行的 mtd_storage.sh 中，外层测试 shell 从未加载它。
- 在 restore fixture 中只提取经过路径重写的生产 `func_rstats_identity()` 函数体并 source 到测试 shell，使零 start_time 断言直接执行实际生产函数，同时继续使用 sandbox 的 procfs 和 rstats executable。未修改产品脚本或身份判断逻辑。
- 父 main SHA：`95c9d90bfe76fef13226473a4b9527b2a8da9fe5`。本次改动的 shell syntax 与 MTD/USB exact-head Actions 尚待验证；未声称本地执行测试。
- 该修复应同时恢复 MTD host regression 与 USB workflow 的 host/BusyBox 两种执行路径。
 
---

## 2026-12-27 — 修复 SkipDBv2 readiness checker 中函数作用域变量丢失

- SkipDBv2 run #52071314367（SHA e4d9e6a5a6440e956ef6de2a2120023f8a75838a）已完成 CMake build、63/63 CTest 和 daemon readiness runtime policy test，最后 checker line 68 因 NameError: skipdb_start 未定义失败。
- 前一轮为独立检查 APP_SKIPDBV2 caller boot block 引入 skipdb_boot，但没有保留 start_skipdbv2() 函数体提取；后续 process-presence retry 断言仍需检查函数体。
- 本次恢复 skipdb_start 函数体提取，并保留 skipdb_boot 的独立 status/errno/log contract。只改测试 checker，不改产品 C 或 SkipDBv2 daemon。

---

## 2026-12-27 — 修复 SkipDBv2 readiness checker 的字符串归一化错误

- SkipDBv2 Regression #52071022481（SHA 76b705879476711bf59b9ee3398c05e5468c2705）已越过 GPIO boot contract，随后在 check_skipdbv2_daemon_readiness.py 失败：checker 在 services_compact 中搜索包含空格的 C 日志字面量。
- 根因是 "".join(services.split()) 会删除 C 字符串内部空格，故 "SkipDBv2 boot startup failed (status=%d)" 无法在 compact 文本中匹配。真实 services.c 的 APP_SKIPDBV2 boot block 正确捕获 status/errno、输出失败日志并调用 rc_service_start_status_with_errno()。
- 本次将检查范围限定在 APP_SKIPDBV2 实际 boot block：紧凑序列检查不含字面量空格的 status/errno 结构，原始 source 单独验证完整日志文本；旧 first-error aggregation 防回归断言保留。未修改产品 C 或 SkipDBv2 算法。
- WireGuard checker 修复提交 4bbe00664ad7c1a737847d52b06481b6a817a090 的 exact-head #52071185740 PASS；本次 SkipDBv2 修复仍需 exact-head 验证。

---

## 2026-12-27 — 修复 WireGuard boot checker 对 C 字符串空格的错误定位

- 历史 WireGuard lifecycle run #52030405900（SHA 08b39b616c5e6e662b119026acf3b8e3a1e0dc13）在 shell regressions 已通过后，失败于 check_wireguard_boot_start.py 的 ValueError。
- 根因是 checker 搜索日志文本时错误使用 wireguard_boot_compact；该变量删除所有空白字符，也删除了 C 日志字符串内部的空格，因而不可能匹配原始日志 literal。
- 修复将 start/stop 调用、errno 保存和日志顺序比较改为在 raw wireguard_boot 文本中定位；compact source contract 保留不变。产品 C 未修改。
- 前一提交 76b705879476711bf59b9ee3398c05e5468c2705 修正 SkipDBv2 checker；run #52071022481 当时仍为 IN_PROGRESS，等待 exact-head 结果确认。

---

## 2026-12-27 — 修复 SkipDBv2 workflow 中过时的 GPIO startup contract

- 历史 SkipDBv2 Regression #52030405725 在 SHA `08b39b616c5e6e662b119026acf3b8e3a1e0dc13` 未能通过源码契约检查：checker 仍要求旧的 `rc_first_service_start_status(start_status, start_gpio_btn());`。
- 当前 `services.c` 已采用 `gpio_btn_start_status/gpio_btn_start_errno`，在 `start_gpio_btn()` 后立即保存 errno，并通过 `rc_service_start_status_with_errno()` 聚合；生产代码本身是更新后的实现。
- 本次仅将 `scripts/check_skipdbv2_regression.py` 的旧字符串替换为完整的新声明、启动、errno 保存和状态汇总代码块；未修改产品 C 或 SkipDBv2 数据库实现。新 SHA 的 SkipDBv2 Actions 待验证。

---

## 2026-12-27 — 802.1X boot rollback 专项 CI exact-head 全部通过

- 代码提交 `b7424f8100b7edc41f88504b54c423902828366d` 新增 `.github/workflows/wireless-auth-start-rollback.yml` 和 `scripts/check_wireless_auth_start_rollback.py`。专项 run #52069989959 PASS，编译/运行既有 GNU89 policy regression 与生产调用链 checker 两步均 PASS。
- 同一 exact SHA 的 AI handoff #52069989924、workflow size guard #52069989998、HTTPD #52069989887、802.1x event-loop #52069989933 及六项 MiniUPnP regression #52069989954/#52069989945/#52069989899/#52069989859/#52069989920/#52069989938 全部 PASS。
- 802.1X boot rollback coverage gap CLOSED；没有改动产品 C 或既有策略测试。未执行 firmware L3 或 router hardware L4。

---

## 2026-12-27 — 为 802.1X boot rollback 增加专用 fail-closed CI

- 新增 `.github/workflows/wireless-auth-start-rollback.yml`，在 push/PR 触及 boot start、PID 1 caller、整频段 stop retry、policy 或 regression test 时执行；使用 GNU89 + `-Wall -Wextra -Werror` + ASan/UBSan 编译并运行现有 `wireless_auth_start_rollback_policy.c`。
- 新增 `scripts/check_wireless_auth_start_rollback.py`，检查两个频段的 start errno 捕获、authenticator/整频段 cleanup 顺序、first-fatal-error 保留、5GHz→2.4GHz gate、剩余 boot service gate、PID 1 fatal return，以及 whole-band stop retry 语义。
- 审计确认缺口是专用 CI 未覆盖既有 C policy regression 和完整生产 caller 链；产品 C 与既有策略测试没有更改。
- parent SHA：`8acc23c4842396aaa118ab4e91eb1b0f2ca3d95a`。新提交 Actions 尚待 exact-head 验证；本环境无完整 checkout/toolchain，未声称已本地运行 C test/checker/MIPS build。L3/L4 未验证。

---

## 2026-12-27 — 修复 AliyunDrive WebDAV firewall gate source-checker 断言

- WebDAV lifecycle runs #52067371551（SHA `cd8efebf24b573f8fd5d25bb97e9525af89eaaf7`）与 #52067155424（SHA `e51444cba9ab1f8d609ccd4b14d2ebf0af4e63b7c`）重复在 `scripts/check_aliyundrive_webdav_lifecycle.py` 的 boot firewall gate contract 失败；此前 shell lifecycle、dev_init 和 RC integration 步骤均通过。
- 根因是 checker 仍要求旧声明 `int aldriver_start_status;`，但真实 `services.c` 已采用 `int aldriver_start_status, aldriver_start_errno;`。实际代码仍具备 protected-listener firewall gate、拒绝启动时 stop containment、分支 errno 捕获和 aggregate status 传播；公共 start/restart 入口也执行 protected-listener gate。
- 本次仅删除过时的单变量声明断言，保留配对声明、gate、stop containment、errno 和状态汇总检查；产品源码未修改。
- 修复提交 parent：`086a7d743e753e6a7e663891a586e9d66e9a5c3b`。新 SHA 的 WebDAV workflow 尚待检查；不得用历史 SHA 的 PASS 代替。
- 本地完整 checker、MIPS 固件 L3 与路由器硬件 L4 均未执行/未验证。

---

## 2026-12-26 — 最新持续开发记录

- 强化 Shadowsocks firewall/include、fplan/ipset、DNSMasq 双文件原子发布/回滚、GFWList 暂存与错误传播。
- 增补 DNSMasq 双文件 rollback（原文件有/无）和 GFWList 成功发布、rename 失败、symlink 路径安全回归。
- 修复 ADByBy 多位行号处理及 iptables 查询错误传播。
- DHCPv6 IA Release 失败时保留 IA，并扩展无 watchdog 场景的 retry policy。
- main 快照：`56eae48ce1cb18a9eb948df37180054f0d20bb98`
- 精确 SHA Actions：
  - #52064259222 XY-C1 Firmware Validation: in_progress/PENDING
    - Cross-build XY-C1 firmware: in_progress/PENDING
  - #52064259237 Process inventory and lifecycle fail-closed regression: in_progress/PENDING
    - process-lifecycle-regression: in_progress/PENDING
  - #52064259246 Process lifecycle inventory - 56eae48ce1cb18a9eb948df37180054f0d20bb98: completed/success
    - inventory: completed/success
  - #52064259263 Shadowsocks proxy process lifecycle regression: completed/success
    - shadowsocks-lifecycle: completed/success
- 下一任务：Recheck PENDING jobs for this exact SHA without idling; continue the DHCPv6 IA Release lifetime audit as independent work.
- 未进行本地交叉编译或实体路由器验证。


## 2026-12-26 — 继续修复与回归覆盖

- 增补 DNSMasq 双配置文件发布回滚：既有 blacklist 回滚到 last-good；原先无 blacklist 时第二个 rename 失败会移除刚发布的第一文件。
- 增补 GFWList 成功路径及持久/运行输出 rename 故障注入测试；失败场景验证不发布部分文件并清理 staging。
- 持续维护 Shadowsocks firewall/ipset/DNSMasq/GFWList 状态传播和原子发布检查。
- DHCPv6 Release retry policy 增加 timerless pending 的可再次准备条件，避免 watchdog 创建失败时 pending 位永久阻止后续尝试。
- 快照 main: `16b3d0c7a4b8bc8ff86f3ef1297ea684d9b24a8f`
- 当前快照 Actions:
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
- 下一项：First task: inspect the named failing job's complete log on this exact SHA, fix its source/test/checker cause in one atomic commit, and verify the resulting SHA.
- 未做本地交叉编译或硬件验证。


## 2026-12-26 — Continuous development checkpoint

- Hardened Shadowsocks firewall include snapshot/cleanup publication, rule deletion matching, fplan bypass status propagation, router ipset restore staging, domain-list generation, and GFWList source/runtime output staging.
- Added/extended failure-injection tests and static source contracts for the relevant shell lifecycle paths.
- Corrected ADByBy line-number truncation and propagated PREROUTING inspection failures.
- Hardened DHCPv6 IA Release preparation retry so IA resources are retained until a Release event is successfully prepared; extended the retry policy for the no-watchdog case.
- Main snapshot: `adbc40dfa85f3181a29f4fdf4647492201b88cc9`.
- Exact SHA Actions:
  - Run #52063749042 **Shadowsocks proxy process lifecycle regression** — completed/failure
    shadowsocks-lifecycle: completed/failure (failed: Verify Shadowsocks shutdown ordering and ROMFS integration)
  - Run #52063749049 **HTTPD Authentication and Security Regression** — completed/success
    HTTPD authentication and disclosure policy: completed/success
- Next task: First task: open the exact failing job log reported above, fix the failure in a minimal source/test commit, then recheck the new SHA. Do not treat PENDING jobs as a reason to idle.
- No local cross-compile or hardware/router runtime validation was performed.


## 2026-12-27 — Continue Shadowsocks firewall-stage failure propagation

- Fixed `ac_rule()`: all four OUTPUT/PREROUTING iptables operations now return immediately with the original failing status. Source/test/checker commit `879e8e5a406a1d52712c72670e0381e94e991699`.
- Fixed `fw_rule()`: chain creation, eight bypass rules and REDIRECT now preserve backend failures. Added a per-command fixture; corrected its command-count assertion and logger-output isolation in `4c0323f02ac90d8f6284e9bc3d4a2e566b198582`, `e2439eaf1583edd85cd133f2dae3ef26c421554a` and `b58976af509fb831cfcbd37ea77ed6a6eccec3a3`.
- Fixed TPROXY rule/route setup: each `ip rule add`, `ip route add` and iptables operation is guarded across router/gfw/oversea/all modes. Source/test/checker commit `70f5528d5fe4d0b09cb20f6b3bfd1cd0203acf01`.
- Fixed `ipset_r()` NAT command propagation (18 commands) and added dynamic failure tests for RUNMODE=all. Source/test/checker commit `357b27175e65af6b70138b1b71c563c12f56982f`.
- Fixed ipset member insertion status in `ipset_r()` gmlan/whitelist/blacklist loops and both `fw_rule()` fplan loops; arguments are now quoted. Added per-member failure fixtures and source contracts. Source/test/checker commit `b068ed3f3aefc5c61311f7d585ada970ac3d0d6c`.


- Exact source SHA `b068ed3...` host workflow was checked PASS after correcting the earlier firewall fixture failures. Exact current-head run states are in `SESSION_HANDOFF.md`; do not infer PASS for a newer SHA from older runs.
- Local tests NOT RUN (no checkout/toolchain); target firmware L3 and physical-router L4 NOT VERIFIED.

---

## 2026-12-27 12:50 Beijing — Gate DHCPv6 Release exit on outstanding IA cleanup

- Found a shutdown race in `dhcp6c.c`: Release MRC timeout and valid Release Reply both remove the Release event then call `check_exit(0)`. The old non-forced gate checked shutdown signalling and the event list but not the IA list. If `remove_ia()` retained an IA while kernel address/delegated-prefix deletion retried, an empty event list could exit before the IA cleanup timer completed, bypassing `client6_check_shutdown()`.
- Production/test commit `85a765334f9886bbdb79dbe6f243948d064f71c5` now makes non-forced exit require `dhcp6c_ia_shutdown_ready(client6_has_pending_ia_cleanup(), pending_events)`. Added a GNU89 policy regression for Release completion with pending IA cleanup; both IA and signal source checkers enforce the guard.
- Checker-only follow-ups `3145c38c21e752157eb8c3b4cb683be16efe8978`, `015a8f9fb920b037a8d0cb99e538e3e1a2e34868`, `dc3f25920c4526d9935bb8ee1816df9343075b86` and `9e3723f162cbe5f95e3747b7afb1135dfcd5c5f7` align function-boundary and forward-declaration checks. Earlier attempts failed only at those stale checker boundaries; final exact main run #52057403823 PASS and HTTPD #52057403816 PASS.
- On source SHA `85a7653...`, Process inventory #52057221982, WAN DHCP callback #52057222167, udhcpc status #52057222149, DHCPv6 script retry #52057222098, DHCPv6 config durability #52057221951 and storage hotplug #52057222047 PASS. XY-C1 #52057222101 remained at Build and NVRAM #52057221994 at raw ioctl/kernel-caller audit at last poll; old XY-C1 #52056641281 on `762c234...` also remained at Build.
- Local tests NOT RUN; firmware L3 and hardware L4 NOT VERIFIED.

---

## 2026-12-27 12:38 Beijing — Preserve Shadowsocks firewall cleanup failure statuses

- Production commit `762c234324a662f90120acdaa5c07237f5ccb55c` fixes two status-masking paths in `trunk/user/shadowsocks/scripts/ss-rules`: `-f` no longer reports success when `flush_r` fails, and the six-stage firewall startup pipeline preserves the failed stage status even when logging succeeds.
- Added shell regression coverage for successful/failing `-f` cleanup and every startup stage, plus source-checker assertions. First exact workflow #52056641231 failed only because a checker variable was read before initialization; checker fix `7282685d970b81e067e12b86fdaf4363f26a3710` moved the read ahead of use.
- Corrected Shadowsocks #52056718065 PASS and HTTPD #52056718049 PASS on `728268...`. Process fail-closed #52056641236, Process inventory #52056641271 and DNSMasq #52056641239 PASS on `762c234...`. XY-C1 #52056641281 remained IN_PROGRESS at Build; no firmware L3/hardware L4 claim.

---

## 2026-12-27 12:06 Beijing — Reduce roadmap below handoff validator hard limit

- Exact AI handoff run #52054057754 on source/test SHA `83614ec7795233c89e5402ebe1ce48031dabca09` failed at its sole validator: `REFACTOR_ROADMAP.md` was 131,243 bytes, 171 bytes above the 131,072-byte limit. No other failure was reported.
- THIS docs-only commit removes two superseded PID-file work checkpoints already represented by the active handoff/development log, plus one duplicate 2026-12-10 PID 1 queue-race entry. It retains the full repository module matrix and one complete PID 1 validation record; the roadmap now measures 127629 UTF-8 bytes.
- Source/test Process fail-closed #52054057712 and NVRAM #52054057745 were still IN_PROGRESS; Process inventory #52054057761 PASS. Exact-head AI validation and the Process regression result remain required. No local test, firmware L3 or hardware L4 claim.

---

## 2026-12-27 12:03 Beijing — Correct authorized-sibling PID-file regression aggregate expectation

- Exact Process fail-closed run #52053730484 on parent `ad628c4d9643ce00ea04d1acd9128f1dad6e3515` compiled the GNU89/ASan/UBSan PID-file regression, then failed at `test_process_pidfile_batch_recheck_allows_authorized_sibling()` because the test expected `PROCESS_PRESENCE_RUNNING`.
- The set-reader contract aggregates each configured PID-file member: when a stale member is confirmed absent, the complete set is ABSENT even if another same-name process is authorized by a separate validated PID-file entry. That sibling authorization avoids a false UNKNOWN/EAGAIN caused by the shared inventory; it does not make the stale member RUNNING. The earlier untracked-generation regression already exercises the allowed sibling plus late-generation rejection.
- Corrected the dedicated authorized-sibling test to expect ABSENT and made the aggregate distinction explicit. Production C and workflow code are unchanged. Exact-head Process validation is required; no local test execution, firmware L3 or router L4 is claimed.

---

## 2026-12-27 11:57 Beijing — Match Process PID-file checker to parenthesized NULL guard

- Exact Process run #52053251285 on `0b305e79d73721a1d296cd0370a401c697ad7b80` failed only at `scripts/check_process_lifecycle_integration.py:1282`, where the whitespace-compacted source assertion expected `entries==NULL&&entry_count!=0`. The production guard is `(!entries && entry_count != 0)`, so the compact representation is `(!entries&&entry_count!=0)`. THIS commit fixes that checker contract; product source is unchanged.
- The Process job completed all 156 steps; the C PID-file regression had completed before the final source-integration checker failure. Do not count the whole workflow as PASS.
- Previous Process inventory #52052839209 on `1fd00c5` PASS and VPN lifecycle #52053008663 on `dac7f98` PASS, but both predate the current source/checker chain. Exact-head Process/VPN Actions remain required.
- No local tests were run; no firmware L3 or physical-router L4 verification is claimed.

---

## 2026-12-27 11:53 Beijing — Restore YAML block indentation in Process source contract

- The updated inline Process source contract in `6d44048eafa56b4508b1ce1d051945eda27363d2` correctly changed the function boundary from the relocated `struct process_pidfile_read_entry` to `process_pidfile_read_identity_set_internal()`, but the two continuation lines were inadvertently dedented outside the workflow's YAML `run: |` block.
- GitHub Actions run #52053159052 therefore failed before creating any jobs; it is a workflow syntax/indentation failure, not a test result. THIS commit restores the Python continuation indentation under the YAML block. Exact-head Process Actions must be checked after the repair.
- VPN server lifecycle #52053008663 on parent `dac7f98fd46e4062120a7fd168645c44d952b3f1` PASS. The Process PID-file C regression on `1fd00c5` compiled/executed successfully before its final inline source-contract step failed at the old boundary. No local run; firmware L3/router L4 NOT VERIFIED.

---

## 2026-12-27 11:52 Beijing — Align Process Actions with relocated PID-file entry declaration

- Exact Process inventory #52052839209 on `1fd00c590616509ed857fd5ca19e6083f66c5131` PASS. Process fail-closed #52052839243 on that SHA failed at the final inline Python structural check with `ValueError: substring not found`: the workflow expected `struct process_pidfile_read_entry` after `process_pidfile_read_identity()`, but the production fix intentionally moved the entry type before `process_pidfile_confirm_identity_absent()`. The preceding GNU89 `-Werror`, ASan/UBSan PID-file binary compiled and executed successfully, reporting `process PID-file record regression: PASS`.
- THIS commit changes the inline Process workflow boundary to the next batch-reader function, preserving the single-path and batch recheck assertions and new regression coverage.
- VPN server lifecycle #52053008663 on exact parent `dac7f98fd46e4062120a7fd168645c44d952b3f1` PASS after fixing the checker binding in `scripts/check_vpn_server_lifecycle.py`. Parent Process inventory/fail-closed and Service ESRCH, LLTD, HTTPD checks on `c381708` were PASS. Fresh exact-head Process validation is still required. Local tests were not run; firmware L3/router L4 NOT VERIFIED.

---

## 2026-12-27 11:50 Beijing — Fix VPN checker scope after batch PID authority change

- VPN lifecycle #52052792377 on `d3061031f03cb744bc725a7d93f7739543e83165` failed at the added source assertion with `NameError: pidfile_source is not defined`; the shared PID-file source is already loaded as `process_pidfile`. THIS checker commit corrects the existing binding and retains the helper-name and compact policy assertions.
- The preceding test patch added batch-only authorization of same-name procfs generations by exact PID/start-time entries already validated RUNNING, while single-path reads remain PID-specific. Follow-up `1fd00c590616509ed857fd5ca19e6083f66c5131` removed duplicate fake-procfs declaration prefixes before compile validation.
- Exact Process #52052839243 and Process inventory #52052839209 on `1fd00c5` were IN PROGRESS at last poll. Parent Process #52051779417 on `c381708` passed 156/156; Service ESRCH #52051779407, LLTD #52051779405 and HTTPD #52051779412 also passed. Fresh exact-head Process/VPN runs are required. Local tests not run; firmware L3/router L4 NOT VERIFIED.

---

## 2026-12-26 — Gate manual radio-toggle ON on watchdog readiness; repair firmware include dependency

- Production commit bbbf53080a402b5d3827d8d8cbceef00a6f02b7b fixes a caller-backed gap in manual_toggle_radio_operation(): the function previously discarded notify_watchdog_wifi() status and could proceed with radio activation after watchdog notification failed. ON now requires a successful notification before the radio-control functions; OFF remains available despite notification failure.
- Added watchdog_wifi_toggle_notification_error() policy, GNU89/ASan/UBSan regression coverage for ON/OFF and invalid selectors, and Process/watchdog/Wireless source-order contracts.
- Exact bbbf firmware builds uncovered a real compile/link failure: net_wifi.c used the static-inline policy helper without including watchdog_signal_policy.h. XY-C1 run 52042795822 and DBDC run 52042795765 failed in firmware build with an implicit declaration and undefined reference. This was a source dependency defect, not a checker failure.
- Production commit 63e344767ef62f6615fc1cddf87cdadd0766a1df adds the missing include. Exact current-SHA Process 52043588497 PASS (156/156), Wireless radio 52043588457 PASS (26/26), watchdog signal 52043588534 PASS (17/17), and NVRAM transaction audit 52043588486 PASS (25/25). XY-C1 52043588469 and DBDC 52043588507 remained IN_PROGRESS at Build (XY: 56/63 steps, each DBDC board: 8/14); logs are not downloadable until jobs complete. Firmware L3 NOT VERIFIED for 63e344; physical-router L4 NOT VERIFIED; full local C/Python suite NOT RUN.
- The earlier Python checker formatting failures on bbbf530 (multi-line C call expected as a single-line string) were corrected by whitespace-normalized source assertions in 2b92a8a867d1f11657b0b9f5f53571c9100c617e; exact reruns on that SHA passed.

---

## 2026-12-26 — Recover dropped watchdog Wi-Fi state notifications

- Found a caller-backed lifecycle gap: notify_watchdog_wifi() silently discarded ENOENT/ESRCH from the identity-bound PID-file signal. A stopped/missing watchdog therefore missed manual radio/guest state changes, while callers continued their transition without first restoring the monitor.
- notify_watchdog_wifi() now returns normalized errno-style status. On ENOENT/ESRCH it invokes the existing start_watchdog() tri-state/process-identity/readiness path, then retries the same band notification against the published PID/start-time identity. Other errors remain fatal and visible.
- Manual radio/guest ON transitions now require successful watchdog notification before NVRAM writes or runtime activation. Direct runtime radio toggle remains best-effort so an OFF request can still shut hardware down when watchdog recovery fails.
- Added watchdog_wifi_notification_error() policy and GNU89/ASan/UBSan cases for valid/invalid bands, stale identity recovery, start/retry errors and errno normalization. Extended Process source integration checks and the Process workflow path filters/test step.
- Exact Process 52041623371 PASS (156/156), Wireless radio 52041623200 PASS (26/26), LAN/settle 52041623161 PASS (9/9), detect_link 52041623505 PASS (14/14). Stale checker-only expectations were corrected in 94d0a7c, 74f6b63, and b7cf009; exact watchdog signal workflow 52042133318 on b7cf009 PASS (17/17), AI handoff 52042133307 PASS (7/7), HTTPD auth 52042133282 PASS (59/59), and workflow-size guard 52042133285 PASS (5/5).
- XY-C1 52041623440 and DBDC 52041623241 are still IN_PROGRESS on production SHA fa4c30e129343c70d11de918972ab9fcfabe54f2; no L3 claim yet. Earlier exact ac2c44e firmware validation has since completed: XY-C1 52040177088 and both-board DBDC 52040177318 PASS, so L3 is verified for ac2c44e only. Physical-router L4 NOT VERIFIED; local full C/Python suite NOT RUN.

---

## 2026-12-26 — Record DHCPv6 IA checker and WAN-renew validation checkpoints

- DHCPv6 IA publication checker follow-up `fee7d3a9c969128f0c7c51e508b8e69d59f96b23` corrected a coordinate-space mismatch: the ifindex-close offset and the surrounding source-order offsets now all refer to the compacted source string. Exact workflow run `52024447515` completed SUCCESS; the change was checker-only.
- Exact WAN DHCP callback run `52040177390` on production SHA `ac2c44e915e593ce5a3f81db55ab7bb5a989f91e` completed SUCCESS, including GNU89 ASan/UBSan policy tests and the DHCP deconfig/source-order checker.
- Exact Process lifecycle `52040177223` and NVRAM transaction audit `52040177051` on `ac2c44e` also completed SUCCESS. XY-C1 firmware `52040177088` and DBDC cross-build `52040177318` were still IN_PROGRESS at this checkpoint; no L3 claim is made for `ac2c44e` yet.

---

## 2026-12-26 — Require checked WAN identity before DHCP renewal metadata namespace selection

- `udhcpc_renew()` used boolean `is_ifunit_man()` to choose between `wanx_` and `wan%d_`. That helper intentionally classifies an unreadable WAN protocol as manual PPP to preserve a conservative cleanup ABI; using that fallback for a metadata write can redirect an ordinary DHCP lease renewal into the unrelated MAN namespace.
- Mirror the checked identity path used by `udhcpc_bound()`: validate USB-modem identity, then read WAN protocol only for non-modem interfaces. Use `wanx_` only after a successful protocol read that identifies PPPoE/PPTP/L2TP. Modem identity remains WAN-unit scoped. Any identity/protocol read failure returns before lease snapshot or publication.
- Added a pure policy helper and GNU89 regression cases for MAN/IPoE, modem bypass, protocol read error, modem identity read error and invalid output; extended `check_lan_dhcp_deconfig.py` to enforce probe/classify/error-gate/prefix/snapshot order.
- Previous production SHA `96db3124c412adefc89d8843d52d26c004cd492c` is independently L3-validated: DBDC `52038728718` and XY-C1 Build/TRX/artifact `52038728750` all PASS on that exact SHA. Exact WAN DHCP callback run `52040177390` on this commit `ac2c44e915e593ce5a3f81db55ab7bb5a989f91e` completed SUCCESS; GNU89 ASan/UBSan policy compile/run and `check_lan_dhcp_deconfig.py` source-order checks passed. Separate XY-C1/DBDC/Process/NVRAM runs on `ac2c44e` are tracked in `SESSION_HANDOFF.md` and were pending at this checkpoint.

---

## 2026-12-26 — Verify Process lifecycle umbrella after bridge quiesce checker correction

- Exact Process fail-closed run `52039254036` on `6b8c90d3ca5fbdbbe3e621fd2ae272b884edb954` completed SUCCESS. This includes the final shared-library/RC integration boundary check that failed on the prior production SHA `96db312` due to a stale bridge gate expectation.
- The corrected source checker confirms `rc_first_service_start_status(bridge_setup_status, radio_quiesce_status)` is evaluated after guest rollback and before the final bridge-up gate, and confirms both radio main-interface quiesce calls.
- No production C changes in this follow-up; exact Process failure was a stale source assertion. Continue polling DBDC and XY-C1 exact-source build runs on production SHA `96db312`.

---

## 2026-12-26 — Align Process bridge source contract with temporary-radio quiesce gate

- Exact Process fail-closed run `52038728807` on production SHA `96db3124c412adefc89d8843d52d26c004cd492c` passed its first 128 steps and failed at step 129 in `scripts/check_process_lifecycle_integration.py:2302`.
- The checker still expected `bridge_setup_status` as the direct input to `rc_bridge_init_bridge_up_block_status_after_guest_rollback()`. Production now merges the required bridge setup result with `radio_quiesce_status` through `rc_first_service_start_status()`, then supplies `bridge_required_status`. The independent LAN bridge workflow already passed this exact ordering on checker SHA `3896157`.
- Update the Process checker to assert the intermediate merge, its order after guest rollback and both radio-band quiesce calls. No production change indicated. Exact Process rerun pending.

---

## 2026-12-26 — Correct stale bridge gate source assertions after radio quiesce integration

- Exact `lan-bridge-init-waits` run `52038728996` on `96db3124c412adefc89d8843d52d26c004cd492c` completed FAIL only in `scripts/check_bridge_init_waits.py:111`. All preceding compile/runtime steps passed: GNU89 ASan/UBSan bridge policy, shared service-wait, LAN restart policy, and LAN DHCP-stop integration.
- Two older checker assertions (lines 111 and 389) still expected the bridge-up helper to consume `bridge_setup_status` directly. The production change deliberately merges `bridge_setup_status` and the new errno-preserving `radio_quiesce_status` into `bridge_required_status` first. Updated both stale expectations to assert the new gate input; the dedicated ordered source check continues to validate both radio shutdown paths and the merge order.
- Production source unchanged in this checker-only follow-up. Exact rerun `52038890837` on `3896157469e9ac764f6e12cd73c851fd202eed77` completed SUCCESS; AI handoff contract `52038890833` on the same SHA also completed SUCCESS.

---

## 2026-12-26 — Block LAN bridge when temporary radio interface shutdown is unconfirmed

- Reviewed `init_bridge()`: in both 2.4GHz and 5GHz temporary-driver setup paths, `ifconfig(IFNAME_*_MAIN, 0)` was attempted after radio settle and logged, but its failure never entered the final bridge-up prerequisite. The later `rc_bridge_init_radio_config_restore_allowed()` only skips config restoration; it does not prove the temporary main interface is down.
- Added an errno-aware first-error radio-quiesce status and made it part of the required bridge gate. A positive status is preserved; a negative return uses captured errno or falls back to EIO. A failed shutdown on either band now keeps `br0` down even if guest rollback and Ethernet setup succeed.
- Added GNU89 policy regressions for success/stale errno, positive errors, negative EINTR, errno-less failure, first-error precedence and the final bridge block; extended the bridge source checker to assert both band call orders and the required gate.
- Exact Process fail-closed run `52037981273` on parent `44ec588` PASS. New exact `lan-bridge-init-waits` Actions pending. No local compile, current-source firmware build, or router L4 test is claimed.

---

## 2026-12-26 — Match VPN startup diagnostic before boot error aggregation

- Exact Process fail-closed run `52036734287` on `384e82a53bfa729270ffb6677fdaf595c0b2868f` passed the first 128 checks, then failed at step 129 / `scripts/check_process_lifecycle_integration.py:4496`. The checker expected the VPN start call, errno capture and aggregate helper to be contiguous.
- Production `start_services_once()` correctly emits a conditional `VPN server boot startup failed (status, errno)` diagnostic between errno capture and `rc_service_start_status_with_errno()`. Replace the adjacency assertion with an ordered contract for errno reset/launch → errno capture → guarded diagnostic → first-error aggregation. Production source unchanged.
- Source-order simulation against the live `services.c` passed. Full local Python checker NOT RUN (no local checkout); exact-head Process Actions after this checker-only correction pending.

---

## 2026-12-26 — Normalize infosvr failure-branch ternary in Process checker

- Exact Process fail-closed run `52036192846` on `fc85ba9` reached the infosvr launch contract and failed because the checker searched for the entire errno-capture ternary as one literal line. Production `start_infosvr_enabled_unlocked()` intentionally wraps the conditional expression across two lines; the status/errno capture, diagnostic, and rollback order are correct.
- Normalize whitespace only for the ternary assertion, retain raw-source ordering checks for the log and rollback call, and keep the no-raw-start-status-return assertion. This is checker-only; exact Process rerun pending. Local Python suite NOT RUN.

---

## 2026-12-26 — Update wireless workflow contract for fail-closed guest activation

- Exact Wireless run `52036441468` on `c58339f` passed earlier checks, including watchdog errno restoration, then failed at inline source assertion line 733. The assertion still required the removed early `return wireless_guest_isolation_control_result(0, ...)`; the guest-radio fix now routes unreadable radio/mode state into rollback and checks stale/UNKNOWN guest VIFs before treating disabled radio/non-AP mode as a no-op.
- Replaced the obsolete return/mode-gate contract with ordering assertions for radio/mode errno capture, the activation-policy rollback gate, the disabled-mode guest interface probe, and the blocked-state rollback gate. Production source unchanged. Local workflow script execution NOT RUN; exact-head Wireless CI pending.

---

## 2026-12-26 — Align watchdog wait contract with negative-errno return

- Exact Wireless Radio State run `52036192712` on `fc85ba9` passed the guest-isolation host regression but failed the broader inline contract script at its watchdog wait assertion: it expected `return -1;`, while `wait_wifi_watchdog_update()` deliberately restores the failure errno and returns `-status` to PID 1. The production implementation matches the repository's negative-errno status convention; the workflow assertion was stale.
- Update the workflow contract to require both `rc_service_lifecycle_restore_errno(status)` and `return -status;`. The Process checker tuple-order correction is in `fc85ba9`; Process inventory `52036192726` PASS, Process fail-closed regression `52036192846` IN_PROGRESS at last poll. This workflow-only correction awaits exact-head CI.

---

## 2026-12-26 — Correct guest-policy test expectation and protected-boot source order

- Exact Wireless Radio State run `52035999670` on `f7e0573` compiled and ran the preceding wireless suites, then the new guest policy test failed because it incorrectly expected an UNKNOWN guest link to trigger the blocked-policy helper while radio/mode still allowed AP operation. The helper is deliberately scoped to blocked/unreadable activation policy; the normal allowed-policy path performs its existing guest-state check. Correct the test to exercise UNKNOWN state with radio disabled and assert allowed-policy cases are not classified as blocked.
- Exact Process run `52035263682` on `147e737` failed the protected optional-daemon checker ordering assertion. Production startup order is DNS Forwarder → AdGuardHome → AliyunDrive → Shadowsocks → ttyd → vlmcsd → iperf3; the checker tuple had vlmcsd/iperf3 too early. Reorder the expected matrix to source order. Both fixes are test/checker-only; exact-head reruns pending.

---

## 2026-12-26 — Fail closed when guest-radio activation policy is disabled or unreadable

- Review of `control_guest_wl()` and `control_guest_rt()` found both enable paths returned early when radio/mode NVRAM reads failed, or when the radio was OFF / mode_x was 1 or 3. Those returns bypassed guest VIF state inspection and down/detach/verify rollback, allowing stale-UP or UNKNOWN guest APs to remain bridged while activation policy was unverified or disallowed. The 2.4GHz mode-read error also recorded `radio_status` instead of `mode_status`.
- Added a shared policy helper and host regression cases: read failures always require rollback; a blocked radio/mode is a no-op only when the guest VIF is confirmed DOWN; UP or UNKNOWN state enters fail-closed rollback. Applied to 5GHz and 2.4GHz paths; RT3352 MII retains dual-candidate bridge cleanup when AP/router mode is unknown. Source-order simulation PASS; local C compiler/checker NOT RUN. Exact-head Wireless Radio State and Process Actions pending.

---

## 2026-12-26 — Align ttyd protected-boot diagnostic contract

- Exact Process run `52034711451` on `dbc7bdb` passed the function-definition and compact SkipDBv2 corrections, then failed the protected optional-listener source assertion at line 4026. The APP_TTYD production branch logs both `status=%d` and `errno=%d` with `ttyd_start_status, ttyd_start_errno`; the checker still expected a status-only diagnostic.
- Updated the expected diagnostic and added an explicit assertion that both values are passed. Production code unchanged. A source simulation against the live `start_services_once()` definition confirms exact message and arguments; exact-head Process rerun required. Full local Python checker execution NOT RUN.

---

## 2026-12-26 — Update USB per-daemon errno isolation handoff

- Current source/checkout main at checkpoint: `dbc7bdb215facc46ac51e81c33f96c37bdfacb28`.
- Exact-head Process status: no matching exact-head run; Storage checker parent `93f9bdf`: #52034017273 completed/success.
- XY-C1 prior run #52033300845: completed/success; DBDC prior run #52033300944: in_progress/null.
- The USB group-stop follow-up resets errno before each independent daemon stop and records the fresh operation errno while retaining the first failure. Local compiled C tests were not run; exact-head Actions and router hardware remain the validation boundary.
---
## 2026-12-26 — Anchor Process boot matcher to the actual function definition

- Exact Process run `52033876191` on `d374870` passed the earlier SkipDBv2 extraction stage, then failed at the IAPP/TProxy boot contract because `c_function_body(..., "start_services_once("` matched the preceding documentation comment and extracted the unrelated `services_protected_listener_start_status()` body.
- Anchor the checker to the complete definition signature `start_services_once(int is_ap_mode, int *fatal_rollback_status)`. The next compact-token assertion also contained spaces inside the diagnostic literal even though its source block is whitespace-compacted; align that one expected literal to its compact representation. A source-level simulation confirms IAPP restart → TPROXY load → IAPP test order and the complete SkipDBv2 errno/status contract. Production C unchanged; exact-head Process rerun required. Full local checker/test execution NOT RUN.

---

## 2026-12-26 — Align USB modem reconnect errno checker to production ternary

- Storage hotplug run `52033300838` on `ff3e2ac` failed at step64 in `scripts/check_storage_safe_remove.py:1040`. The checker expected separate `if (status > 0) errno = status; else errno = errno-or-EIO` statements, but live `safe_remove_usb_device()` uses the equivalent ternary `wan_reconnect_errno = wan_reconnect_status > 0 ? wan_reconnect_status : (errno > 0 ? errno : EIO);`.
- Updated only the checker to assert the exact ternary. The order contract still requires reconnect call → nonzero failure gate → errno mapping → status+errno diagnostic → `rc_service_lifecycle_restore_errno()` → failure return, followed by the independent success return. A normalized source simulation against current `services_usb.c` confirmed the exact token and order.
- Process checker full-function extraction repair is `d374870`; exact-head Process and Storage Actions are pending. No product source changed in this slice; local tests NOT RUN; XY-C1 L3/L4 NOT VERIFIED.
---
## 2026-12-26 — Use brace-aware extraction for SkipDBv2 boot contract

- Exact Process run `52033300816` on `ff3e2ac` failed at step129 / `scripts/check_process_lifecycle_integration.py:3952`, after the IAPP/TProxy startup assertions passed. The SkipDBv2 matcher failed because `iappd_boot` used `.split("\\n}\\n", 1)`, truncating `start_services_once()` at the first nested closing block rather than the end of the C function.
- Replaced that extraction with the existing `c_function_body(services_source, "start_services_once(")` parser, which tracks C braces while respecting comments and string/character literals. The source-level intent and SkipDBv2 errno/status assertions are unchanged; Process exact-head rerun required.
- Storage hotplug exact run `52033300838` separately failed step64 because the checker expects an `if/else` errno mapping while current source uses the equivalent ternary; queued as a separate checker-only fix. Local tests NOT RUN; XY-C1 L3/L4 NOT VERIFIED.
---
## 2026-12-26 — Correct USB errno fix checkpoint SHA and Actions frontier

- Corrected the active `SESSION_HANDOFF.md` source/test baseline from a placeholder to exact commit `ff3e2ac758a887b85ccba04e9b61b2af7cb8669a`.
- At this checkpoint, exact-head Process run `52033300816` was in progress with 74 successful steps and step75 running; XY-C1 `52033300845` and storage hotplug `52033300838` were still in progress.
- DBDC matrix `52033300944` had one JCG-836PRO cross-build failure caused solely by repeated HTTP 503 fetching `sys/queue.h` from raw.githubusercontent.com; its sibling build remained in progress. A rerun request for job `160884675860` returned 403 because the parent matrix workflow had not yet completed. Retry after completion; no source change is warranted for this external outage.
- The USB first-errno implementation and candidate-source checker simulation passed. Local C compile/test NOT RUN; XY-C1 L3 and hardware L4 remain unverified at this checkpoint.
---
## 2026-12-26 — Preserve the first errno in USB printer group teardown

- `usb_printer_kill_services()` returned the identity-bound `service_lifecycle_stop()` result but logged before restoring its errno. `record_usb_printer_stop_status()` then retained only the first status; later u2ec/lpd/p910nd stop attempts and their logs could replace the originating errno. The start transaction also logged an abort before `usb_printer_lifecycle_finish()` captured errno.
- The wrapper now clears stale errno before stop, normalizes the result with `service_lifecycle_result_errno()`, includes status+errno in the diagnostic, and restores errno before returning. The group recorder captures the first status+errno pair, continues all independent stop attempts, restores the first errno after each log, and publishes it from the aggregate. The start transaction captures/maps that errno before its abort log and restores it before lock cleanup.
- Added Process source-contract checks for all four preservation boundaries. Candidate-source compact-order simulation passed. Exact `738ce21` Process run `52033145997` remained IN_PROGRESS at the last poll; this commit triggers new exact-head Actions. Local C compilation/tests NOT RUN; XY-C1 L3/L4 NOT VERIFIED.
---
## 2026-12-26 — Normalize IAPP command literals in Process checker

- Exact Process run `52032733755` on `f2e9a97` passed the LLTD and rstats contracts, then failed step129 at `scripts/check_process_lifecycle_integration.py:3890`. The IAPP checker compares an operation string against `iappd_boot_compact`, which strips whitespace from the entire C block; expected command literals still contained spaces inside shell-command string literals.
- Updated the checker to normalize each expected `command` literal before constructing the errno-reset → command → errno-capture matcher. A source simulation against live `start_services_once()` verified the three IAPP/TProxy operation sequences and their later `rc_service_start_status_with_errno()` aggregation order.
- No production source changed; exact-head Process rerun required. The next source task is USB printer stop first-errno preservation across logging and sequential daemon stops. Local tests NOT RUN; XY-C1 L3/L4 NOT VERIFIED.
---
## 2026-12-26 — Normalize rstats launch rollback source-order matcher

- Exact Process run `52032343792` on `82d4b09` passed the LLTD multiline launch/errno/log/rollback contract and the preceding 127 assertions, then failed at `scripts/check_process_lifecycle_integration.py:3768`. The next raw matcher missed the wrapped `optional_daemon_rollback_failed_start("rstats", start_status, start_errno)` call in `start_rstats_enabled_unlocked()`.
- Updated the checker to compare the rstats launch call, errno normalization, full diagnostic call and rollback call in the already whitespace-compacted function body. The corresponding compact-token sequence was simulated against live `services.c` and all four offsets matched in order. Production C unchanged.
- LLTD daemon lifecycle run `52032343756` and service-lifecycle ESRCH race run `52032343784` both PASS on exact `82d4b09`; detect_internet exact `52032122213` PASS on `0c7e043`. Exact-head Process rerun required; local tests NOT RUN; XY-C1 L3/L4 NOT VERIFIED.
---
## 2026-12-26 — Normalize LLTD launch rollback source-order matcher

- Exact Process run `52031838269` on `9678426` failed step129 at `scripts/check_process_lifecycle_integration.py:3627`. The checker searched the raw function for a one-line `optional_daemon_rollback_failed_start("lld2d", start_status, start_errno)` call, but production formats the return call across two lines.
- Changed the checker to match the launch call, errno normalization, complete diagnostic call and rollback call in the whitespace-compacted function body. The compact diagnostic token accounts for whitespace removal inside string literals; a simulation against live `start_lltd_enabled_unlocked()` confirmed all four tokens and their exact order. No production code changed.
- Detect_internet exact run `52032122213` on `0c7e043` PASS. PID1 `52031319289`, SSH `52031583511`, networkmap `52031695061` PASS on exact ancestors. New exact-head Process run required; local tests NOT RUN; XY-C1 L3/L4 NOT VERIFIED.
---
## 2026-12-26 — Fix detect_internet checker assertion initialization order

- Exact detect_internet run `52031905228` on `c439a28` passed all four GNU89 compile/runtime regression steps, then failed step7 with `NameError: lan_release_wait is not defined`. The new scoped-errno order assertion referred to that offset before its subsequent assignment.
- Moved the `lan_release_wait` offset lookup immediately before the assertion. This is a checker-only ordering repair; the enforced source sequence remains release signal → capture scoped `signal_errno` → absent/stale identity gate → diagnostic → errno restore → return → grace wait. Production C unchanged; new exact-head workflow required.
- Process run `52031838269` on `9678426` was still in progress at last poll. PID1 `52031319289`, SSH `52031583511`, and networkmap `52031695061` exact ancestor runs PASS. Local tests NOT RUN; XY-C1 L3/L4 NOT VERIFIED.
---
## 2026-12-26 — Correct detect_internet LAN DHCP identity gate matcher

- Parent detect_internet signal run `52030405813` failed at inline Python line 502 in `.github/workflows/detect-internet-signal-stability.yml`. The checker searched for `errno != ENOENT && errno != ESRCH`, but `stop_udhcpc_lan()` stores `errno > 0 ? errno : EIO` in `signal_errno` and gates against `signal_errno != ENOENT && signal_errno != ESRCH`.
- Updated the workflow contract to match `signal_errno` and strengthened it to assert signal errno capture → ENOENT/ESRCH identity gate → diagnostic → `rc_service_lifecycle_restore_errno(signal_errno)` → return, all before the separate 300ms deconfig grace wait. Source-order simulation against current `net_lan.c` passed. No production C changed.
- Exact PID1 `52031319289` on `b71f056`, SSH `52031583511` on `607bc9c`, and networkmap `52031695061` on `1cf014c` PASS. Process `52031838269` on `9678426` QUEUED at last poll. Exact-head detect-internet run required. Local tests NOT RUN; XY-C1 L3/L4 NOT VERIFIED.
---
## 2026-12-26 — Fix Process checker initialization order

- Exact Process run `52031441041` on `707666d` passed its previous IAPP multiline matcher and then failed at checker line 3365 with `NameError: service_status_test is not defined`. The fixture file was loaded only later in the same top-level script.
- Moved the single `service_start_status.c` fixture read immediately after root-path initialization and removed the late assignment. This preserves marker assertions while ensuring the variable exists before its first use. No production source changed; new exact-head Process CI required.
- Exact SSH run `52031583511` on `607bc9c` PASS; exact PID1 run `52031319289` on `b71f056` PASS. Networkmap exact `1cf014c` run `52031695061` was IN_PROGRESS at last poll. Local tests NOT RUN; XY-C1 L3/L4 NOT VERIFIED.
---
## 2026-12-26 — Align networkmap launch errno diagnostic checker

- Parent `08b39b6` networkmap signal run `52030405531` failed at `scripts/check_networkmap_signals.py:507`: the checker expected `networkmap launch failed (status=%d)` with only `launch_status`, while live `start_networkmap_unlocked()` logs `networkmap launch failed (status=%d, errno=%d)` with both `launch_status` and `launch_errno` before the targeted rollback.
- Updated the source contract to match the actual diagnostic, assert `launch_errno` is present in the log arguments, and retain eval → errno normalization → diagnostic → rollback ordering. A source-order simulation against current `services.c` passed; no product source changed.
- PID 1 run `52031319289` on `b71f056` PASS. Process run `52031441041` on `707666d` and dedicated SSH run after `607bc9c` were still pending/in progress at last poll. Local tests NOT RUN; networkmap exact-head Action required. XY-C1 L3/L4 NOT VERIFIED.
---
## 2026-12-26 — Align SSH startup inventory diagnostic checker

- Parent `08b39b6` SSH detached startup workflow `52030405735` failed only at `scripts/check_sshd_start_rollback.py:56`: checker expected `cannot verify SSH startup (scan_error=%d)` but live `start_sshd_with_mode()` intentionally logs `cannot verify SSH startup (errno=%d)` with the normalized `start_errno`, then restores the same errno before targeted rollback.
- Updated the checker to match the production diagnostic and assert `start_errno` is passed to the log call. This preserves the check that log → errno restore → rollback recovery remain ordered; no product C/test behavior changed. Source snippet was checked directly.
- PID 1 notification queue Action `52031319289` on exact `b71f056` PASS. Process run `52031441041` on exact `707666d` IN_PROGRESS at last poll. SSH checker is in its dedicated workflow path filter; local test execution NOT RUN. XY-C1 L3/L4 NOT VERIFIED.
---
## 2026-12-26 — Fix remaining multiline IAPP presence assertion

- Exact Process run `52031038732` on `0076f6c` failed at step 129 / `scripts/check_process_lifecycle_integration.py:3017`. The previous checker follow-up compacted the ordering offsets but still asserted the multiline `wireless_restart_system_status()` token against the raw C block; the first presence assertion therefore still failed.
- Updated the presence assertion to normalize whitespace in both the expected call and live function block. A source-order simulation against both `restart_wifi_wl()` and `restart_wifi_rt()` confirmed errno clear → system() → errno capture → normalized status call → failure gate → status merge → return.
- PID 1 notification queue run `52031319289` on exact `b71f056` was IN_PROGRESS at last poll; its ttyd matcher was fixed separately in parent `b71f056`. Exact `dd3f14a` Firewall Startup run `52030565631` PASS. No product C changed; local host tests NOT RUN. Current-source L3/L4 NOT VERIFIED.
---
## 2026-12-26 — Normalize PID 1 ttyd status aggregation checker

- Exact product-source parent `08b39b6`, PID 1 notification queue run `52030405708`, reached the final inline source contract and failed at line 449 with `ValueError: substring not found`. `start_services_once()` formats the `rc_service_start_status_with_errno()` aggregation call across two lines; the checker concatenated its expected string fragments but searched the raw source block.
- Production captures both ttyd start/stop errno values and aggregates the result. Updated only the workflow checker to compare stop capture, failure diagnostic and aggregation in a whitespace-normalized view; raw log argument checks remain. A JS simulation against the current `services.c` confirmed the expected order.
- Exact current-head Process run `52031038732` on `0076f6c` was IN_PROGRESS at last poll. Exact `dd3f14a` Firewall Startup Stability run `52030565631` PASS. Local shell/C workflow tests NOT RUN; this commit triggers the PID 1 workflow. XY-C1 L3 and router L4 NOT VERIFIED.

---

## 2026-12-26 — Fix multiline IAPP restart status checker

- Exact Process run `52030405745` on parent `08b39b6` passed steps 1–128, then failed step 129 in the IAPP restart source-contract check. The checker compared a raw source block against a normalizer token with all whitespace removed; the production call is intentionally split across two lines.
- Updated the order check to compact the entire block and each token before computing offsets. The enforced order remains errno clear → system call → errno capture → status normalization → failure log → sticky status merge → return. Raw source spelling and diagnostic assertions remain.
- Exact `dd3f14a` Firewall Startup Stability run `52030565631` PASS. Parent Process steps 130–153 were skipped after the step-129 failure; exact-head Process rerun is required. Local tests NOT RUN.

---

## 2026-12-26 — Lock in runtime firewall revocation errno contract

- Extended `check_firewall_remote_service_revocation.py` to assert that the runtime policy wrapper captures errno from the protected-listener group before invoking the remote-VPN group, captures the second group separately, and restores errno for whichever nonzero status is returned first after logging.
- The checker also verifies each policy callback runs with errno cleared, the first failing callback errno is retained across later hooks, negative status with missing errno maps to EIO, and successful cleanup restores the caller's incoming errno.
- Parent `08b39b6` Firewall Startup run `52030405929` and Process run `52030405745` were queued; this checker follow-up triggers fresh exact-head runs. Local C/Python tests NOT RUN.

---

## 2026-12-26 — Preserve first errno during runtime firewall listener revocation

- `firewall_startup_policy_stop_protected_listeners_if_denied()` attempted every stop hook but let later callbacks overwrite errno from the first failed hook. A first `-1/EACCES` could therefore return `-1` with unrelated `ENOENT` or success-hook errno.
- It now clears errno before each callback, records the first failure’s errno, restores it after the full best-effort loop, uses EIO if a negative status had no errno, and restores the caller’s original errno on complete success.
- `services_refresh_protected_listeners_runtime_policy()` now captures the protected and remote-VPN stop groups independently and restores errno corresponding to the first nonzero status after logging both outcomes.
- Added tests for first errno surviving later failures/success and for incoming errno surviving all-success cleanup. Wired ASan/UBSan compile/run and path triggers for push + pull_request. Local tests NOT RUN.
- Previous a02 Process run `52029739265` failed at step 128 on stale 802.1x diagnostic text; checker correction was committed in `1117cbd`, exact-head validation still needed.

---

## 2026-12-26 — Align compact 802.1x failure diagnostic matcher

- Exact a02 SHA Process run `52029739265`, job `160873041925`, failed at source-contract step 128. The checker compacted `services.c` but its expected diagnostic literal used `802.1X authenticator launch failed`; actual code logs `802.1X startup failed`, which the same checker already asserted in its readable form.
- Corrected the compact diagnostic literal for both radio bands. No production C or test behavior changed; the existing launch errno capture, normalization and rollback-order checks remain intact.
- Exact a02 parallel PASS: 802.1x event loop `52029739358`, AI handoff `52029739268`, HTTPD `52029739441`, service ESRCH `52029739294`, LLTD `52029739288`, MiniUPnP options `52029739266`, select `52029739274`, UDP `52029739347`, SSDP M-SEARCH `52029739402`.
- Process steps 129–152 were skipped after step 128. Local tests NOT RUN; exact-head Process rerun required.

---

## 2026-12-26 — Fix compact 802.1x checker launch token

- Exact production SHA `42216747759c87ce0faf5b1d56b7b99f492f358a`, Process workflow `52029321631`, failed step 128. The Python checker removes all whitespace from the function body but its expected compact launch token retained spaces after the commas in `eval(...)`; that assertion could never match either band.
- Corrected expected 5GHz and 2.4GHz launch tokens to the whitespace-free representation. The required order (eval → errno capture → normalize → diagnostic) remains asserted; no product C source changed.
- Exact e20 SHA `e20e8e41bdcba746f1d676e40d61c3902ceee155`: DNSMasq lifecycle `52029455615` PASS (26/26); AI handoff, 802.1x event loop, MiniUPnP SSDP/UDP/options/select/network/lease/NFQUEUE and HTTPD checks all PASS. Process workflow did not trigger on e20 because its checker was unchanged.
- Exact 422 Process inventory `52029321704` PASS; XY-C1 `52029321652` was still building at last poll. Process steps 129–152 were skipped after step 128. Local tests NOT RUN.

---

## 2026-12-26 — Align SmartDNS startup rollback call-count checker

- Exact SHA `42216747759c87ce0faf5b1d56b7b99f492f358a`, DNSMasq lifecycle run `52029321712`, failed Python source assertion `start.count("smartdns_start_config_rollback") == 11` at line 468. The MD5 digest-read error branch correctly added one transactional rollback call, so actual count is 12.
- Updated checker to require 12 and match the new digest-read startup rollback diagnostic. Runtime helper/status/format tests and the full runtime snapshot shell regression had completed successfully before this checker assertion.
- Exact SHA Process run `52029321631` and XY-C1 run `52029321652` were still in progress at last poll. Local tests NOT RUN.

---

