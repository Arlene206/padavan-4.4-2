<!-- SESSION-UPDATE-2026-12-11-R10 -->
# 2026-12-11 会话接力更新（R10；当前权威状态）

## Repository state
- Repository: `Arlene206/padavan-4.4-2`.
- 本次产品源码 HEAD：`647d114af7ef5a402d7c311f09250da8e13b20da`（`fix(rc): preserve firewall gate for MiniUPnP rollback`）。本次接力文档提交只更新文档，不改变固件源码。
- 冻结备份 `backup/pre-plugin-overhaul-2026-11-14`：`72f4f157a084f8184b9597ca5bf334b8080e5807`。未修改；禁止推进、重写或 force push。
- 本会话已依启动协议恢复一次：读取接力记录、开发协议、启动提示和 main/backup 状态。下一会话不要重复完整启动审计；只确认当前 main、备份引用和本节 exact-SHA CI。

## 本会话完成的源码修复
- `9b1d69e27cc2b7b81be9517cfaa9d9c60e416448`：LAN restart 只有在 DNSMasq stop 成功且完整进程扫描确认 ABSENT 后才允许拆除 bridge；RUNNING/UNKNOWN/stop-error 均 fail closed。
- `6337774573d42958e4543ecee855af48c634bde8`、`0b495ed62771d455b30bd637dbe43697885c243f`：修复新增 DNSMasq gate 和既有 WAN teardown checker 的断言范围，避免早期回滚分支被当作原始 LAN teardown 分支。
- `cfb0b0fcc75b5e6b66b45484651ebc5fc000c627`：MiniUPnP stop 未成功时禁止继续进入 DNSMasq/bridge teardown。
- `038102f6eb6819dfc7ccd1e6423efc753f906112`：logger（仅远程 syslog 时）、LLTD、infosvr、networkmap 的 stop 失败会在 LAN 改动前中止；新增 `lan_restart_policy.h`、GNU89/ASan/UBSan 回归测试，并纳入 DNSMasq workflow 的 push/PR path filters。
- `a1fed90c3e41fda951036c2963905d32c86771a6`：DNSMasq stop gate abort 时经 `restart_vpn_server()` 走既有 firewall/UPnP 生命周期恢复。
- `9c75490a9b6fd5cc0b31cac2ae7082d84735a096`：Process lifecycle checker 的 LAN rollback restore-gate 搜索范围改为限定在旧 LAN teardown VPN restore 之后。
- `647d114af7ef5a402d7c311f09250da8e13b20da`：移除一个多余的直接 `start_upnp()`。`restart_vpn_server()` 已经调用 `restart_firewall_with_upnp_lifecycle_lock_status()`，该路径仅在 firewall 成功时允许启动 MiniUPnP；不能用无条件直接启动绕过 firewall-success gate。DNSMasq source checker 同步锁定这一约束。

## Exact-head CI（production source SHA `647d114af7ef5a402d7c311f09250da8e13b20da`）
- DNSMasq lifecycle #48738812030：PASS。包含新增 LAN ancillary-stop GNU89/ASan/UBSan 测试和 LAN restart gate checker。
- Process inventory #48738812337：PASS。
- WAN DHCP callback #48738811943、WAN route #48738811878、HTTPD security #48738811927、Firewall Startup #48738812203、Wireless radio #48738812379、AP/router #48738811929、IPv6 service-type #48738811945、LAN bridge/wireless wait #48738812011、Manual LAN resolver #48738812169、RTL8367 VLAN #48738811951、Switch CLI #48738812207、watchdog #48738812008、detect_link #48738812360、detect_internet #48738812145、Samba #48738812474：PASS。
- Process lifecycle fail-closed #48738812281：最后一次检查时仍为 IN_PROGRESS；全部已执行测试步骤成功，作业已到 Complete job 收尾阶段，尚未取得最终 run conclusion。
- XY-C1 #48738811886：最后一次检查时 Build 步骤 55 为 IN_PROGRESS；步骤 52–54 PASS，TRX 步骤 56 和 artifact upload 步骤 57 尚未执行完成。
- NVRAM transaction audit #48738812217：最后一次检查时 IN_PROGRESS。
- 因 XY-C1 尚未完成同一 SHA 的 Build + TRX + artifact upload，当前 `647d114` 不得标记 L3 VERIFIED。物理路由器 L4 未执行。

## First tasks for next session
1. 先查询上面三个未决 exact-head runs（Process #48738812281、XY-C1 #48738811886、NVRAM #48738812217），严格按各自 SHA 记录结论；XY 只有 Build、TRX、artifact 三步对同一 production SHA 全部 PASS 才能记 L3，并记录 artifact ID/大小/SHA-256。
2. 如果 exact-head job FAIL，先看对应 job steps/logs，再修复失败根因并创建小步原子提交；不要把 checker-only descendant 的 PASS 当作原始源码 SHA 的 PASS。
3. 继续 P1 RC/PID 1 startup-result propagation 或 service lifecycle review，但只针对一个新的 caller-backed status loss / 可复现失败。已检查本轮 `init_main_loop()` 的 setsid/session gate、`init_console()` 失败处理和 `start_services_once()` 主要服务启动聚合，没有找到新的明确缺陷；不要重复这次审查。
4. 延续 LAN fail-closed 设计：不确定 stop 状态不得允许接口 teardown；MiniUPnP 必须通过 `restart_vpn_server()` 的 firewall-success gate 恢复，禁止无条件直接启动。

## Verification boundaries
- 没有本地 MIPS/uClibc 编译环境；所有声明的编译/回归 PASS 均来自上面列出的 GitHub Actions。
- 没有连接物理路由器；L4、无线射频、真实 LAN DHCP/DNS 和升级刷写验证均未声称完成。
