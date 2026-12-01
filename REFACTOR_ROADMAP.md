## 2026-12-01 — Preserve AP-client reconnect interface probe errors

- `reconnect_apcli()` now distinguishes an absent optional interface (ENODEV) from permission/socket/ioctl probe failures and returns unknown-state errors before NVRAM mode reads or `iwpriv` mutation.
- Wireless #46760219579, Process inventory/lifecycle #46760219152/#46760219593, NVRAM #46760219607 and HTTPD #46760219309 PASS on `84f450f`. Exact XY-C1 #46760219051 passed Build, TRX verification and artifact upload; artifact #15548222800 (12,893,277 bytes). APCLI L3 VERIFIED; physical-router L4 NOT VERIFIED.

---
## 2026-12-01 — Verify mdev pinned-parent publication

- Descriptor-pinned C regression and updated source contract passed all 11 steps in mdev-security run #46735051774 on 3ab4709fcc1baf46e3900ca07d6cb92c336ac404; the prior 1cd failure was stale pathname assertions.
- Checker correction changed no firmware inputs. XY-C1 #46734467082 on production SHA 1cd3c230cca7dcdf20806812d0f557143f828f5b remained in Build; no L3 claim yet.

---
## 2026-11-30 — Record exact L2/L3 evidence for BusyBox extraction, RAETH and infosvr

- Empty symlink-target guard SHA 7eb408b: storage hotplug #46532494245 and AI handoff #46532494251 PASS; XY-C1 #46532494287 Build, TRX and artifact upload PASS (artifact 15432697604, 12,878,002 bytes). Process inventory/fail-closed and HTTPD regression PASS; the independent NVRAM audit #46532494318 was cancelled, not counted as PASS.
- RAETH RX alignment/source slice SHA 4cc61a9: dedicated GE2/RX workflow #46397762008 PASS; same-SHA XY-C1 #46397761981 Build/TRX/artifact PASS (artifact 15368303062, 12,872,723 bytes).
- infosvr packet/source production SHA 90c5159: same-SHA XY-C1 #46477370694 Build/TRX/artifact PASS (artifact 15406412430, 12,876,018 bytes). A later test placement fix (65bf4a7) and source-contract output fix (0014f12) make exact infosvr workflow #46478006970 PASS. The initial #46477370721 test compile failure and #46477576334 stale checker assertion are both superseded by these exact corrected checks.

---

## 2026-11-30 — Reject empty symbolic-link targets during BusyBox archive extraction

- data_extract_all() retained a TODO for corrupted archives with a NULL symlink target. It passed the pointer to symlink(2), then formatted it with %s in the failure path, risking undefined variadic behavior.
- Reject NULL/empty targets before filesystem operations. Add GNU89 helper cases and a real empty-linkname USTAR fixture; extend Storage tests and exact XY-C1 production path coverage.

---

## 2026-11-30 — Bound BusyBox PAX record spans before advancing parser cursor

- process_pax_hdr() previously advanced its data pointer and subtracted the untrusted decimal record length before checking whether the record fit the remaining PAX buffer. The later unsigned-underflow check rejected the record, but the out-of-object pointer arithmetic was already undefined behavior.
- Length is now checked as nonzero and no greater than the remaining header bytes before either pointer or size changes. GNU89 boundary regression and an end-to-end malformed 4 GiB PAX-length archive followed by a valid member are added to the existing BusyBox storage workflow.

---

## 2026-11-30 — Include BusyBox libarchive sources in the XY-C1 firmware trigger

- Source fix SHA aa70d3224e35435e3f272a904c38e6fe9ba03036 launched the storage hotplug regression and AI handoff contract, but the XY-C1 workflow's explicit push path allowlist omitted libarchive tar production files. Therefore no exact-SHA firmware Build/TRX/artifact run was created; L3 is not claimed.
- Added the TAR parser and policy header to the firmware workflow path allowlist, plus detector tests proving both production paths require a firmware build. The workflow file itself is a build-triggering path, so this follow-up should run the full target build on its exact SHA.

---

## 2026-11-30 — Reject negative and unrepresentable BusyBox tar member sizes

- get_header_tar.c previously assigned getOctal(tar.size) directly to signed off_t. Its octal/base-256 parser can return unsigned representations of negative values; negative off_t lengths are overloaded by BusyBox copy helpers as absolute byte counts with write-error suppression. Convert only after checking against OFF_T_MAX, failing before extraction.
- Added a GNU89 size-conversion regression for zero, the 32-bit boundary, ULLONG_MAX, invalid limits and output preservation, plus real BusyBox tar fixtures for negative octal and base-256 headers. The storage workflow builds BusyBox, runs both checks and watches the existing recursive BusyBox path filter. Exact SHA results are pending.

---

## 2026-11-30 — Prevent BusyBox tar --overwrite from following symlink and hardlink leaves

- `tar --overwrite` used `ARCHIVE_O_TRUNC`, which bypassed `ARCHIVE_UNLINK_OLD` and opened existing leaves with `O_TRUNC`. A crafted archive could place a symlink before a same-name regular member and redirect a root extraction write; an existing hardlink could also share the truncated inode. `data_extract_all.c` now applies the unlink-old path to `ARCHIVE_O_TRUNC` too, then creates output with `O_EXCL`. Symlink/hardlink leaf deletion is non-following; a racing replacement is rejected.
- Regression covers symlink target contents, hardlink inode link-count/content preservation and missing paths. Exact SHA `070e6a8fe9bf35e5e4c7f60474a7fea368311c3c`: HTTPD security #46527247259, BusyBox/ash storage #46527247227, Process #46527247240, NVRAM #46527247281 and AI handoff #46527247125 all PASS. BusyBox action compiled `data_extract_all.o`.

---

## 2026-11-30 — Close VSFTPD upload, USB identity and HW NAT selector slices

- `bf9b5b3` / `728b79f`: descriptor-relative VSFTPD upload validation binds the opened regular file to the authorized leaf by device/inode and link count; hard-link and pathname-replacement regression is in the exact VSFTPD workflow. Follow-up retained direct regular-file/link-count gates; exact VSFTPD run #46519049451 PASS.
- `32f0b11`: SCSI/MMC hotplug names are validated before lock-name or swapoff side effects. USB storage, NVRAM, Process, HTTPD-security and fail-closed workflows passed; XY-C1 Build/TRX/artifact all PASS and artifact #15426622396 was published.
- `7d75d15`: HW NAT selector accepts only UI-defined modes 0, 1 and 2. WAN route #46521884834 and Process #46521884781 PASS; NVRAM #46521884595 was cancelled; XY-C1 #46521884630 was still building at last poll.
- `721ce2f`: rejects leading-zero SCSI/MMC device aliases. USB storage #46522107790, NVRAM #46522107892 and Process #46522107826 PASS; XY-C1 #46522108108 remains in progress at Build XY-C1.
- `4f68b9e`: process-lifecycle checker now protects the explicit MiniUPnP stop gate in `flash_firmware()`; Process run #46522609305 was in progress. No current-source L3 claim until the later production SHA has Build, TRX and artifact success.

---

## 2026-11-30 — Publish FRP archive extraction atomically

- FRP package extraction now stages the verified archive privately, rejects unexpected/traversal members, validates both role binaries and publishes with one same-filesystem rename. An injected mid-extraction failure leaves no visible partial package and can be retried.
- Local GNU/POSIX shell regression PASS; exact FRP workflow and same-source XY-C1 Build/TRX/artifact pending.

---

## 2026-11-30 — Restore AI handoff roadmap size headroom

- AI handoff docs #46301226107 failed on SHA `746a3978` because the live dashboard was 131,599 bytes (limit 131,072). Removed superseded post-matrix 2022/23 checkpoint notes; the module dashboard, priority queue, working rules and verification matrix remain, while legacy roadmap snapshots stay indexed and hash-checked.
- HTTPD source-checker ownership assertion was fixed on `3409133d`; exact HTTPD auth/security run #46301479544 PASS. Exact-head AI docs rerun pending.

---

## 2026-11-30 — Fix truncated HTTP discovery requests

- The networkmap HTTP probe used a 14-byte buffer although `GET / HTTP/1.1` itself is 14 bytes; its NUL terminator forced truncation before the final version digit, and the Host header was never sent. The probe now uses a checked bounded formatter and refuses partial requests before writing.
- GNU89/Werror ASan/UBSan policy coverage verifies complete request bytes, truncation handling and invalid inputs. Exact SHA `746a3978` networkmap #46301226138, Process #46301226064 and MiniUPnP #46301226134 PASS. XY-C1 #46301346243 on product SHA `d2c620c0` remained at Build; TRX/artifact pending. Router hardware interoperability remains unverified.

---

## 2026-11-30 — Require DHCPv6 interface-index ancillary data at socket startup

- DHCPv6 now fails startup if neither the modern nor supported legacy IPv6 packet-info socket option can be enabled. The receive path requires the ancillary interface index to accept valid Replies; the former generic helper silently ignored `setsockopt()` failures.
- Added GNU89/Werror ASan/UBSan fault-injection coverage, source-order contracts and the XY-C1 production-header path trigger. Exact-head DHCPv6 IA regression and firmware Build/TRX/artifact pending; hardware interoperability NOT VERIFIED.

---

## 2026-11-28 — Tighten USB storage hotplug and automount security

- Exact whole-disk eject and mdev action grammar; private automount placeholders and fsck logs; protect /media before mdev. Storage/Process/WebDAV/HTTPD/inventory L2 PASS on source `3693c17b`; exact-main XY-C1 Build/TRX/artifact pending on `e373a44`.

---

## 2026-11-28 — Reject SmartDNS NVRAM directive injection

- Validate base daemon tokens, numeric selectors and static upstream address/group/port before emitting generated directives; regress newline injection in the config generator.

---

## 2026-11-28 — Align checked NVRAM startup contracts

- Updated the optional-start NVRAM fixture and AliDDNS shared-autostart source checker for `nvram get_checked`; indexed the part-039 development-log shard using its full repository path.

---

## 2026-11-28 — Make DHCPv6 IA configuration publication crash-durable

- Fsync staged DHCPv6 config contents before close/rename and the containing directory after rename; propagate directory-sync errors. Regression covers success, missing/symlinked parents and injected post-rename sync failure.

---

## 2026-11-28 — Persist USB modem identity directory updates

- Sync the containing directory after successful modem identity metadata rename and unlink, and after metadata-directory preparation; regression covers successful, missing and symlinked parent paths.

---

## 2026-11-28 — Make OpenVPN file publication directory-durable

- OpenVPN credential and config publishers now fsync the containing directory after successful atomic rename, using no-follow parent-directory open. Tests cover successful, missing and symlinked parents.

---

## 2026-11-28 — Repair media-config directory sync CI contract

- Update the MiniDLNA/Firefly source assertion to require `O_DIRECTORY|O_NOFOLLOW`, matching the helper's strengthened no-follow parent-directory open. No production source rollback.

---

## 2026-11-28 — Make proxy config publications directory-durable

- MiniUPnP and IGMP proxy now fsync the containing directory after successful atomic config rename; shared barrier uses `O_DIRECTORY|O_NOFOLLOW`. Tests cover success, missing parent and symlink parent.

---

## 2026-11-28 — Make media-server config publication directory-durable

- MiniDLNA and Firefly now fsync the parent directory after successful atomic config rename; propagate directory-sync errors rather than claiming durable publication. Shared helper and C regressions cover successful and missing-parent sync.

---

## 2026-11-28 — Enable BusyBox ash command builtin for firmware lifecycle scripts

- The shared BusyBox 1.24 board config disabled `CONFIG_ASH_CMDCMD`, but Transmission, Aria2 and the shared process helper rely on `command -v`. Firmware ash reported `command: not found`, forcing fail-closed process checks to UNKNOWN despite the `stat` applet being present. Enabled `CONFIG_ASH_CMDCMD=y`; Storage CI asserts the option is enabled/not disabled and exercises `command -v stat` plus `stat -L -c` through the exact launcher PATH. Exact SHA `25b0f34`: USB storage #46081670821, Process #46081670853 and AI docs #46081670826 PASS; XY-C1 Build/TRX/artifact pending at last poll.


## 2026-11-28 — Block Aria2 storage symlink redirection

- Reject symlinked Aria2 config/download directories and config/session files before privileged file creation, secret migration or recursive permission changes; recheck directories created by the launcher. Host regression is wired into the USB storage workflow.

---

## 2026-11-28 — Reject symlinked Transmission storage directories

- Reject existing/dangling config, download, incomplete and watch directory symlinks before root writes or recursive permission/ownership changes; recheck created directories. Host regression covers production call sites and target preservation.

---

## 2026-11-28 — iperf3 fail-closed process discovery

- Replaced the pidof-only status-1/empty-output ABSENT shortcut with the shared complete-procfs tri-state scanner. Added regressions for omitted live daemons, stop postconditions, incomplete inventory refusal, and confirmed absence. Exact reruns pending after correcting the test's shell invocation.


## 2026-11-28 — Bind Shadowsocks watchdog health to executable identity

- Replaced ps/grep counts with per-role executable+argv identity; UNKNOWN fails closed.

---

## 2026-11-27 — Redsocks identity-bound stop signalling

- Replaced name-wide TERM/KILL with captured PID/start-time and `/proc/PID/exe` checks. Revalidate before each signal; fail closed on PID reuse and foreign same-comm processes.
- Regression covers foreign executables and PID reuse. Linux 4.4 lacks pidfd, so a check-to-signal race remains; router L4 is unverified.

---

## 2026-11-26 — Verify package-client absence with complete procfs inventory

- Optware teardown gates swapoff and /opt unmount on four full-command-line package-client patterns. The prior pgrep status-1/empty-output branch returned ABSENT without confirming that the procfs scan was complete.
- Shared process lifecycle now cross-checks a complete numeric procfs inventory, validates each live PID's stat and cmdline, matches NUL-separated argv, fails UNKNOWN on incomplete metadata, and re-runs pgrep for late arrivals. Exact shell regression covers false-negative pgrep, late start and incomplete cmdline.
- Exact-head Process lifecycle and XY-C1 Build/TRX/artifact checks remain required; no hardware L4 claim.

---

## 2026-11-25 — Adbyby memory-helper process inventory

- Process discovery reads command-line arguments before requiring an executable link, so empty/nonmatching proc entries are ABSENT non-candidates rather than UNKNOWN. Matching helper argv still requires a supported shell interpreter and, for relative invocation, verified cwd; unreadable candidate metadata remains fail-closed.
- Added empty-cmdline/no-exe regression coverage and repaired the stop-postcondition fixture boundary. Exact-head Actions and XY-C1 status are recorded in `SESSION_HANDOFF.md`.

---

## 2026-11-25 — AdGuardHome persistent working directory

- AdGuardHome v0.107.48 documents `-w` as the directory for filter data, query logs and other state. The launcher previously selected volatile `/tmp/AdGuardHome`, then deleted it after every successful stop; the already-created `/etc/storage/AdGuardHome` directory was unused.
- Startup now creates/validates the persistent directory, enforces owner-only mode 0700 before DNS/firewall mutation and binds process identity to the exact persistent `-w` argument. Stop retains all data across ordinary restarts.
- Regression covers mode, symlink/FIFO/type and permission failures, exact argv, and persistent sentinel retention after no-process/graceful/forced stop. Exact-head AdGuardHome/Process/XY-C1 validation pending; hardware L4 NOT VERIFIED.

---


## Current checkpoint — 2026-11-25

- DHCP route cleanup uses persisted owner manifest v2; unowned EEXIST remains untouched and failed deletes stay retryable. Sanitizer regression covers ownership, transitions and malformed/symlink state.
- Commits 33e219b/c91b7af/8caddb3/cc5cde0; firmware evidence requires exact-SHA verification.

## 2026-11-25 — VPN DNS replace mode

- Accept documented `vpnc_pdns=2` in PPTP/L2TP and OpenVPN callbacks; keep strict 0/1/2 validation.

---
## 2026-11-25 — Validate static and DHCPv6 WAN DNS server literals

- Static `ip6_dns1..3` slots now accept only individual IPv6 literals (empty optional slots remain valid). DHCPv6 `new_domain_name_servers` is bounded and every whitespace-delimited token is validated as an IPv6 literal; control characters and malformed tokens fail before NVRAM access/publication, preserving the last-known-good value.
- GNU89 ASan/UBSan positive and negative cases cover valid/empty lists, withdrawals, hostname/IPv4/prefix/malformed tokens, CR/LF injection and overlong values. `WAN IPv6 static DNS literal validation` #45710242187 PASS on exact source SHA `c0926c379f6f9774d4992ef550353a98a347a690`.
- Same-SHA WAN route #45710242121, WAN DHCP callback #45710242082, 6rd #45710242043, IPv6 service-type #45710241898, HTTPD #45710242155, Process #45710242116 and NVRAM #45710242112 also PASS. XY-C1 #45710242062 remained IN_PROGRESS at Build XY-C1; TRX/artifact pending.

---

## 2026-11-25 — VSFTPD HTTP response ordering and WAN 6RD relay-list support

- VSFTPD HTTP GET now sends 200 only after RETR completes ACL validation, descriptor-relative no-follow open, regular-file and anonymous-read checks; pre-transfer failures return HTTP 400/403/404 with an empty body. The exact source-order/error-contract regression passed VSFTPD #45707415023 on `6534ff95`; Process inventory #45707415097 passed. The workflow does not emulate a live HTTP client.
- DHCPv4 OPTION_6RD is now selected by exact option type rather than overlapping route flags, validates the RFC 5969 header and complete relay tuples before formatting, and bounds relay iteration. WAN IPv6 validates all advertised relays and selects the first for the current single-relay route/NVRAM model; GNU89 regression #45706623877 PASS on `360ccb32`.
- CA trust-store installation/startup rejects empty, non-regular and symlinked bundle paths; mocked and real-tar regressions include empty/directory/symlink entries and preserve unrelated optional-service startup. AliDDNS API transport #45705446010 PASS on `22b2a943`.
- STOU candidate lookup is limited to 128 probes and reports EAGAIN when exhausted rather than repeating the bounded scan; VSFTPD workflow #45705011734 PASS on `8522ac96`. Current XY-C1/NVRAM checks for `6534ff95` were still pending at checkpoint; no current-source L3 claim.

---

## 2026-11-25 — Prevent shell injection in AdGuardHome daemon config argument

- The background launch interpolated `ADG_CONFIG_FILE` into an `eval` string, causing the path to be reparsed as shell syntax. A path containing shell metacharacters could append commands to the root-launched service operation.
- Replaced eval with a direct command invocation and separately quoted config argument. The adversarial regression passes a path containing spaces, semicolon, marker command and comment delimiter; it asserts exact argv preservation and no marker creation.
- Existing AdGuardHome lifecycle/security suite and source checker are extended. Exact-head AdGuardHome/Process/NVRAM/AI/XY-C1 validation pending; MIPS/physical-router L3/L4 NOT VERIFIED.

---

## 2026-11-25 — Propagate DHCPv6 NoBinding re-establishment failures

- On a NoBinding Status Code during Renew/Rebind, `update_ia()` previously discarded `reestablish_ia()`'s result. That helper removes the current IA timer before preparing the replacement Request and may fail while building IA options or copying authentication data. A dropped error could leave the IA without a timer or queued Request while the client acknowledges the Reply.
- The NoBinding path now captures the status, clears stale errno before the operation, maps errno-less failure to EIO, and returns the first IA error through the existing delayed Reply retry path. Added a GNU89 policy regression and Python source-order contract.
- Local GNU89 ASan/UBSan error-normalization tests PASS; parent exact-head DHCPv6 IA workflow #45700172634 PASS. This commit's exact-head checks remain pending. MIPS/physical-router L3/L4 NOT VERIFIED.

---

## 2026-11-25 — Avoid 32-bit overflow in DHCPv6 IA default timer ratios

- DHCP lifetimes are unsigned 32-bit values; `0xffffffff` is reserved for infinity, leaving very large finite lifetimes valid. `update_ia()` previously computed default T2 as `duration * 4 / 5` and adjusted T1 as `t2 * 5 / 8`. Multiplication overflowed before division and could schedule premature Renew/Rebind exchanges.
- Added exact quotient/remainder helpers for 4/5 and 5/8, applied to default T2 and both T1 correction sites. No 64-bit division or rounded-up result is introduced.
- GNU89 ASan/UBSan boundary tests cover zero/small inputs, normal values, 2,000,000,000 seconds and maximum finite lifetime; the Python source checker prevents reintroduction of either overflowing expression. Focused local test PASS; exact-head Actions pending. MIPS/physical-router L3/L4 NOT VERIFIED.

---

## 2026-11-25 — USB modem driver unload postcondition

- Unload verifies module absence; held-reference/UNKNOWN states block driver-family and QMI/cache transitions. Delay occurs only after confirmed removal.
- GNU89 regression covers postcondition/removal accounting; exact USB workflow #45677107277 PASS on `ed0c1d9`. Latest-source L3 still requires Build/TRX/artifact; physical L4 NOT VERIFIED.

---

## 2026-11-25 — DHCPv6 IA lease expiry before kernel publication

- Fixed a partial-publication timeout gap: update_prefix6() previously updated per-prefix expiry only after every downstream address add succeeded. A later failure could leave earlier installed addresses without their updated expiry timer while Reply retry continued.
- Finite valid-lifetime expiry is now armed/reset before any fallible PD/NA add; infinite lifetime disarms an older finite timer; zero lifetime performs cleanup and returns before additions. GNU89 policy boundary fixture and source-order assertions added. Exact DHCPv6 IA #45647751899 and Process inventory #45647752064 PASS on cb8f014; WAN DHCP callback #45647751951 and USB storage #45647752298 PASS. AI handoff #45647751963 failed only because roadmap exceeded its 131072-byte hard limit; XY-C1 #45647751940 and NVRAM #45647752146 remain in progress.

---

## 2026-11-25 — WAN / DHCPv6 checkpoint

- WAN gateway parser uses strict `inet_pton(AF_INET)`; GNU89 fixture rejects ambiguous legacy forms. Focused ASan/UBSan harness PASS; exact Actions pending.
- DHCPv6 IA #45639743488 and #45641451632 PASS (`541c65d`/`5de975b`); XY-C1 #45641159900 on `98b5503` still building at last poll (TRX/artifact pending). Callback rollback #45620475975 PASS (`4180e4d`).

---

## DHCPv6 IA (2026-11-25)
- IA add/remove and PD publication failures retain retryable state; GNU89 sanitizer regressions cover retry boundaries.

---

## 2026-11-25 状态增量：跨模块网络与打印数据边界

- WAN ARP：拒绝非空非法网关；#45565621317 PASS（583576a）。
- MiniUPnP：单一严格 Content-Length、拒绝 TE/重复长度、限制 8KiB header / 64KiB body；#45566912855 PASS（019f005）。
- SmartDNS：刷新失败保留 last-good adblock；#45568556249 PASS（1817dd6）。
- U2EC：完整 TCP I/O、MSG_NOSIGNAL、校验实际收到的 IRP/URB 长度；#45569202180 PASS（e5d039b）。
- p910nd：双向 FD_SET 前校验 FD_SETSIZE；Makefile 跟踪策略头文件；#45569803535 PASS（e487703）。XY-C1 #45569803520 仍在 Build，TRX/产物待证。

---
## 2026-11-24 状态增量：Redsocks NAT 规则一致性

- 移除旧文本行号解析；以精确 -C/-D 清理重复跳转，检查 -S/-F/-X/-A 状态并回滚部分安装。REMOTE_IP 在清理前按十进制 IPv4 校验；回归覆盖重复重建、检查/删除失败和部分发布回滚。

---

## 2026-11-24 状态增量：SmartDNS 启动回滚计数

- DNSMasq 源码合同将 Start rollback 调用预期数从 7 更新为 8，纳入新增 firewall 安装失败回滚分支。

---

## 2026-11-24 状态增量：同步 DNSMasq SmartDNS 停止合同

- `check_smartdns_dnsmasq_config.py` 改为要求先清理 NAT redirect，再停止 SmartDNS daemon，避免遗留重定向指向已停止服务。

---

## 2026-11-24 状态增量：SmartDNS 现有 DNSMasq 回归适配

- 更新 `dnsmasq_config_preservation.sh`，同时加载新增 firewall add/delete helper 与 dispatcher；源码合同禁止 dispatcher 绕过状态包装器直接调用 iptables。

---

## 2026-11-24 状态增量：SmartDNS 停止顺序修正

- 停止 SmartDNS 时先完成 NAT redirect 清理，再停 daemon；清理失败保持 daemon 与持久状态以供重试。源码合同固定该顺序；首轮 firewall shell 回归已在 exact SHA 运行通过。

---

## 2026-11-24 状态增量：SmartDNS NAT 状态传播

- `Change_iptable()` 增加规则检查/删除 helper：缺失规则幂等，检查/删除错误保留首个状态；启动失败进入回滚，停止仅在 NAT 清理成功后删除持久状态。新增 IPv4/IPv6 回归与源码合同。

---

## 2026-11-24 状态增量：PPPoE-MWAN 按实际 LAN mask 生成源匹配

- `detect.sh` 不再假设 LAN 永远为 /24：读取 `ifconfig br0` 的当前 netmask，校验连续前缀后将 CIDR 用于 mangle 与 NAT；回归覆盖 /16 生效及非连续掩码在清理旧规则前拒绝。

---

## 2026-11-24 状态增量：PPPoE-MWAN IPv4 前导零歧义

- `detect.sh` 的 IPv4 校验现在拒绝多位前导零 octet：bundled iptables 1.8.7 的 `xtables_strtoui(..., base=0, ...)` 会将 `010` 解析为八进制。回归在旧规则清理前注入歧义静态源地址，并确认 firewall/route 保持不变。

---

## 2026-11-24 状态增量：AP hosts.static 分支绑定

- 修复 `create_hosts_lan()` 缺失花括号导致 `else` 绑定错误、成功读取时可能误报跳过静态 hosts；workflow 源码合同固定安全检查/加载失败/不安全文件三条分支。

---

## 2026-11-24 状态增量：DNSMasq static-ARP 地址解析一致性

- BusyBox 1.24 `arp` 使用 `INET_resolve()`/`inet_aton()`；多位前导零 octet 会按八进制解释。静态 ARP 地址校验现在拒绝这类十进制/八进制歧义，GNU89 回归和 workflow 源码合同覆盖该解析链。

---

## 2026-11-24 状态增量：DHCPv4 subnet mask 前缀校验

- 修复 `mton()` 将任意掩码的置位数量误当作 CIDR 前缀长度的问题；非连续掩码（例如 `255.0.255.0`）此前会被导出为 `mask=16`，误导配置脚本。
- 新增严格 host-order 连续前缀校验；非法 DHCPACK 在脚本执行/租约发布前重试并保留 renewal lease，回归覆盖 /0、/1、/24、/32 和非连续掩码。另修复 DHCPv6 expired-timer unsigned-underflow，并同步更新回归输出标签检查。

---

## 2026-11-24 状态增量：BusyBox udhcpc 选项位图 UB

- `fill_envp()` 对任意 DHCP option code 计算位图掩码，旧宏 `1 << 31` 是 signed `int` 符号位移位，属于未定义行为；option 31/63/…/255 可经远端 DHCP 响应触发。
- 新增 unsigned `1U` 位掩码策略并让 `BMASK` 统一调用；GNU89 回归覆盖 bit 30/31、32/63 跨 word 和 option 255；脚本源合同确保 `fill_envp` 不回退到有符号移位。 同一重试策略现在也将合法 `-A 0` 的 leasefail 与成功 DECLINE 重试延迟限制为至少 1 秒，避免忙循环。
- 父 SHA `bccbe535` 的 Process/Lifecycle、Process inventory、HTTPD、WAN DHCP、NVRAM boundary 与 AI docs 均 PASS；XY-C1 Build 仍 PENDING，L3 未验证。

---

## 2026-11-23 状态增量

- JS 输出安全基线：`51bd80e`；HTTPD 51/51、Process 5/5 PASS；XY-C1 待覆盖此 SHA。


---

## 2026-11-23 状态增量：DDNS JavaScript 输出上下文

- 修复 `ddns_hostname_x` 被 `nvram_get_x()` 放入单引号 JavaScript 字符串而造成的存储型 XSS：新增 `nvram_get_js`，复用现有 JS 字符串转义器，纳入 direct-EJ escaped-output 分类和回归合同。
- 生产源码提交 `edc313cdf61b4c888ead94e019cc1f4c87f02ffa`；HTTPD 工作流检查随后在 `6cb5c168`、`2a50ce0c` 两个原子修正提交中完成校准。精确当前 main `2a50ce0c` 的 HTTPD 安全回归及 AI handoff contract 均 PASS；NVRAM audit `#45295392634` PASS。
- XY-C1 run `#45295392702` 对应生产源码 SHA `edc313cd`，最近观察仍在 Build（37/44），TRX 与 artifact 尚未确认；不宣称 L3。备份分支保持只读。

---

## 2026-11-23 状态增量：HTTPD NVRAM group / AiDisk 输入边界

- Group compaction 在事务锁内复核调用方 count snapshot；Group Add 已改为单事务、全列 snapshot、count 最后发布、失败回滚，并将失败返回给 HTTP 500。回归覆盖 count 读取失败、目标列写入失败、count 已写入后报告失败，以及回滚不完整。
- AiDisk 文件夹名在树视图的文本节点与 title 属性全部 HTML 转义；移除组索引解析不再静默截断长值后只接受数字前缀，保持精确 `-1` 终止符。HTTPD 精确 SHA `c7bcd00d` 的 51 步回归全部 PASS。
- 当前 main `c7bcd00d`：Process inventory PASS；NVRAM transaction-boundary audit PENDING（12/14）；产品源 SHA `96431bbd` 的 XY-C1 Build/TRX/artifact 尚在 Build 阶段，故 L3 暂不宣称。备份分支只读未动。

---

## 2026-11-23 状态增量：RAETH MDIO / Switch 初始化

| 子系统 | 当前进展 | 验证/风险 | 下一步 |
|---|---|---|---|
| IGMPproxy multicast routing | L2 SOURCE + HOST/ACTIONS VERIFIED — FD_SETSIZE + VIF CAPACITY + MRT INIT FAILURE + ZERO-UPSTREAM FAIL-CLOSED STARTUP | The pinned 0.3 patch bounds raw-socket descriptors before every fd_set use, rejects out-of-range VIF slots before kernel publication, checks addVIF/MRT_INIT errors and closes failed multicast-router sockets. `igmpProxyInit()` now rejects zero configured upstream VIFs, disables multicast routing and returns failure before IGMP/route/timer initialization. Host policy covers zero/positive upstream counts. | Patch-application regression was corrected; the zero-upstream production guard, policy tests and source contract pass exact IGMPproxy workflow #46353316448 on `4505bfc4fd97e7b7179d8d5bede228018e99f851`. Target multicast interfaces, membership routing and router hardware L4 remain NOT VERIFIED. |
| RAETH MII manager | MDIO timeout 改为单调纳秒；所有 timeout 点由可测策略函数覆盖 | 精确 SHA Actions 必须独立确认；硬件总线行为仍需设备实测 | 核对最新 Switch CLI / XY-C1 build 结果 |
| RAETH DMA/RX | P1 — GE2 RX fail-closed/length/budget + RTNL teardown + RX_2B_OFFSET alignment guard (L2/L3 VERIFIED) | Six PDMA/HW-LRO/RSS paths reject unavailable GE2 targets, validate DMA-backed skb lengths and enforce NAPI budgets; pseudo-netdev teardown avoids recursive RTNL locking. Hardware RX_2B_OFFSET is enabled only when NET_IP_ALIGN equals 2. | Exact RAETH RX policy/source contract #46397762008 PASS on `4cc61a9`; exact XY-C1 #46397761981 Build/TRX/artifact PASS (artifact `15368303062`, 12,872,723 bytes). MIPS runtime, physical GE2 behavior and L4 remain unverified. |
| MTK ESW MIB | 计数器通过临时 snapshot 聚合，任一读失败不发布半成品 | 已有逐寄存器故障注入回归 | 保留回归并关注寄存器清零语义 |
| MTK PHY / switch init | page-select、reset-ready、VLAN busy、PHY config、TRGMII 与 GE PHY 初始化加入失败传播 | 多处 legacy API 仍以 0/void 表示失败；调用链需要持续检查 | 清理兼容 wrappers，审查 link state 和 teardown 路径 |
| XY-C1 firmware | 构建只能由仓库 Actions 执行 | 不能用 host-only C policy test 代替固件构建 | 逐 SHA 检查构建、TRX、artifact 上传 |

本记录对应代码基线 `638dd487b626b0aac718eec046573dcd1393274c`；远端 `main` 可能有并发提交，任何操作前必须重新读取 HEAD。保护分支 `backup/pre-plugin-overhaul-2026-11-14` 保持只读。

---
Current implementation checkpoint (2026-11-23; parent main 5a43b18722b9d2f3f864ef6bd1025084ff1edb85):
- AliyunDrive executable-inode guard on ba0dfca: lifecycle #45230625667, Process #45230625920 and AI docs #45230625723 PASS; shell/QEMU CLI/lifecycle/lock/RC checks passed; target router shell runtime remains unverified.
- Shared process inventory PID-reuse guard on 9ebc579: Process #45227637642, fail-closed #45227637610 and AI docs #45227637592 PASS; XY-C1 #45227637594 passed Build/TRX/artifact on identical SHA (L3).
- Shadowsocks backup-server startup fix on 7e81b11: lifecycle #45228682477, Process #45228682072 and AI docs #45228682265 PASS; XY-C1 #45228682113 passed Build/TRX/artifact on identical SHA (L3).
- DNSMasq split-DNS contract fix on 53c6f66: DNSMasq #45229862631 and AI handoff #45229862614 PASS.
- Shadowsocks DNS preflight updates: latest lifecycle #45235046114 PASS and Process #45235046275 PASS on 5a43b18. AI docs #45235046184 failed because handoff section headings/checkpoint sentence did not match validator literals; this documentation correction addresses that exact failure.
- RStats history selector implementation on 601ad73: checked `rstats_dev_dm` read/cache copy and fail-closed publication; exact RStats workflow #45234873403 PASS; Process #45235046275 PASS on follow-up 5a43b18. AI docs #45235046184 failed on 5a43b18 and is being rerun on this correction SHA. No same-SHA XY-C1 Build/TRX/artifact evidence confirmed; L3 is not claimed.

Current implementation checkpoint (2026-11-23):
- APCLI startup fail-closes on unknown SSID/WISP state; pure GNU89 policy regression passes in Wireless radio state #45217541665. USB modem/Process/Firewall/XY checker consumers were blocked by an undefined `WIRELESS_TEST` variable in `check_modem_wan_start_status.py`; the declaration is being added. XY-C1 Build/TRX/artifact did not run on the first attempt.

Current implementation checkpoint (2026-11-23):
- APCLI startup now uses checked SSID and band-specific WISP settings. UNKNOWN configuration prevents interface start, forces best-effort APCLI shutdown/LAN bridge detach, and propagates an error for retry. GNU89 policy tests cover unknown/missing/valid SSID/WISP states. Exact-head wireless-radio-state, USB modem, Firewall, Process, AI docs and XY-C1 Build/TRX/artifact verification pending.

Current implementation checkpoint (2026-11-23):
- AP-client WISP detection now uses checked per-band NVRAM reads for mode, radio-enable, WISP flag and SSID. USB modem auto-start/device selection and AP-client WAN recovery paths propagate UNKNOWN WISP identity rather than treating it as absent. USB modem #45213624031 and #45213993738 plus Process #45213993599, Firewall #45213993561 and XY-C1 preflight #45213993569 were blocked by the same new checker expected-string whitespace mismatch; corrected literals and exact-SHA reruns pending.



Current implementation checkpoint (2026-11-23):
- Raw USB printer startup checks the detached p910nd child as `p9100d`. Exact Process #45210393886, USB storage #45210396834, Process inventory #45210393909, AI docs #45210393826, USB modem #45210393790 and NVRAM #45210393769 all PASS on `bea2a85`; XY-C1 #45210393797 was still at Build, with TRX/artifact pending.

Current implementation checkpoint (2026-11-23):
- Added the XUPNPD `xport_text[16]` checked-selector declaration assertion to the Process source checker. This mirrors the updated inline workflow contract and re-triggers the Process CI path. No production source changed; exact run pending.
Current implementation checkpoint (2026-11-23):
- Fixed Python heredoc indentation in the XUPNPD inline Process workflow contract. The previous workflow-only commit `8bac506` had inconsistent indentation in the injected Lua assertions and failed before jobs were runnable; exact Process rerun pending.
Current implementation checkpoint (2026-11-23):
- Updated stale inline Process workflow assertions for checked XUPNPD startup and IPTV Lua-config NVRAM selectors. Historical jobs #45189655889, #45190394210 and #45190706662 failed only in the obsolete final source contract; exact rerun pending.
Current implementation checkpoint (2026-11-23):
- RC boot now reads `lan_stp` with the checked NVRAM adapter before mutating bridge STP/forward-delay settings. Missing-key behavior remains compatible; backend/invalid reads skip both bridge changes and propagate a boot status. Added GNU89 firewall NVRAM policy cases and Process integration ordering assertions. Production/test source: `2a9f7fe`; checker whitespace-only correction: `a9053a0`. Exact Firewall Startup #45190708304 passed; Process rerun and same-product-SHA XY-C1 Build/TRX/artifact verification pending.

Current implementation checkpoint (2026-11-23):
- XUPnP Lua config stages both files before rollback-capable pair publication; checked NVRAM, mode retention and GNU89 rollback regression added. Exact-head CI pending.
Current implementation checkpoint (2026-11-23):
- USB printer `start_u2ec()` now propagates failure to write `apps_u2ec_ex` after successful exec instead of masking it as success. The retryable hotplug action can re-run the printer start/stop transaction. Added errno-preserving policy tests and a source-order contract; exact USB policy + XY-C1 Build/TRX/artifact checks pending.
Current implementation checkpoint (2026-11-23):
- `start_udpxy()`'s APP_MSD_LITE path now checks the `msd_lite_enable=1` NVRAM state write and blocks daemon launch if publication fails. The Process integration checker pins the status gate before `eval`; existing WAN NVRAM policy tests cover errno and errno-less write failures. Exact-head Process and XY-C1 Build/TRX/artifact checks pending.
## Whole-repository module status

- WAN route startup/teardown status aggregation includes optional post-WAN hooks, DDNS result, VPN-client start enqueue (`816146a`) and VPN-client stop enqueue (`21b5da97`); the exact `21b5da97` WAN route regression `44205041253` PASSes, and XY-C1 build for this new source change is pending.
### P1 process inventory / service lifecycle — Shared tri-state procfs and PID/start-time gates cover router daemons; exact Process suite passed.

- `start_xupnpd()` now applies the same checked-copy/strict-parse gate to `xupnpd_enable_x` before interface, LAN identity, procfs or storage work. Missing/empty remains port 0 (disabled); backend/malformed values fail startup, and ports above 65535 are rejected before configuration side effects. Exact Process/XY-C1 validation pending.
- `start_udpxy()` now snapshots `udpxy_enable_x` with the checked NVRAM reader and strict integer parser before the disabled-service gate. A backend error can no longer collapse to port 0 and report an intentional no-op; missing/empty still preserves the legacy disabled default, and enabled ports above 65535 are rejected before process/config changes. The Process lifecycle integration checker pins the read/parse → disabled gate → process inventory order (ba688 baseline; exact-head Process/XY-C1 pending).
- THIS COMMIT fixes two more launcher/daemon mismatches: rstats daemonizes before allocation/PID-file publication; LLTD double-forks and calls setsid before PID publication/event loop. RC now preflights tri-state presence and verifies detached child RUNNING with bounded polls. Exact-head Process and XY-C1 pending.

- Added shared RUNNING / ABSENT / UNKNOWN process snapshots with separately reported count and PID/start_time identity; procfs and memory operations are injectable. Incomplete or failed scans discard partial PID lists and return UNKNOWN. `pids_main()` reports UNKNOWN as an error; legacy `pids()` is intentionally unchanged until all direct callers are migrated.
- Central `kill_services()` now preflights the configured service-name set before TERM, rescans before first signal, validates identities before each signal, and signals captured PIDs rather than executing name-wide `killall`. UNKNOWN/changed/timeout/failure does not report STOPPED.
- New L2 workflow and production-linked host tests are in `.github/workflows/process-lifecycle-regression.yml`; parent SHA `6f683b421bd62b4d229a2206a62e239189cd4cb9` exact-head run `43596037745` passed all steps. The XY-C1 workflow `43596037729` first failed because the Makefile used `proc_inventory.o`; the object name was corrected. The next real build `43598951803` confirmed `process_inventory.o` and `libshared.so` build and staged `process_inventory.h`, then failed compiling RC because `service_lifecycle_policy.h` used a source-relative include not valid from the staging build tree. The current correction uses the installed `<process_inventory.h>` header; host workflows add the source include directory. The d395 exact-head MIPS retest run `43600235493` succeeded through Build XY-C1, Verify TRX output and artifact upload (artifact `14116152532`, 12,582,629 bytes). The HTTPD regression workflow's prior zero-job failure `43599909724` was caused by a duplicate `pull_request:` key; current-main HTTPD run `43600235494` now passes. Do not repeat the full firmware build solely because later commits change documentation only. Also fixed stat start_time to token 20 and added an explicit value regression.
- The shared PID/start_time helper covers detect_internet/detect_link/rstats/watchdog/PPPD/udhcpc/INICD/LPD; identity-bound stop gates and WAN/LAN/USB/networkmap/infosvr/Telnetd lifecycle regressions are tracked in dev_log.md.

| Module | Status | Verified bounded work | Open reliability / security work |
|---|---|---|---|
| LAN DHCP | PARTIAL / DHCPv4 MULTI-WAN + DHCPv6 + DUID FAIL-CLOSED + IPV6-ONLY/DUAL-STACK UDP PACKET-INFO + BOUNDED CALLBACK STATE I/O (CALLBACK L3 VERIFIED) | Regressions cover lease deadlines, option bounds, interface-bound renew/release, ARP-conflict identity, AP/PID ordering, DHCPv6 pktinfo scope and DUID fail-closed. Callback state-file reads/writes now have an eight-consecutive-EINTR budget, reset only after positive progress. | DHCPv6 IA #46692706361, Process #46692706100, NVRAM #46692706448 and corrected WAN callback #46694667455 PASS on source `47ddd727504b8cf1a425ada7e8b9ef01f4131aaa`; XY-C1 #46692706261 passed Build/TRX/artifact. Callback I/O L3 VERIFIED; MIPS/uClibc, live DHCPv6 and hardware L4 unverified. |
| WAN link / gateway monitoring | ARP HARDENING + PID-IDENTITY READINESS | Strict ARP identity/parsing, EINTR deadline and local-error separation retained. WAN-up requires `/var/run/detect_wan.pid` PID/start-time identity to match a live `detect_wan`; UNKNOWN/timeout fail closed. GNU89/ASan delayed/absent/UNKNOWN tests pass; exact WAN route #46155166807 and ARP #46154974007 PASS on source containing the identity gate. | XY-C1 #46156530715 Build/TRX/artifact and physical gateway-loss/router L4 remain unverified. |
| WAN DHCP / route lifecycle | PARTIAL / CHECKED WAN STATE + ROUTE-SCOPED DHCP ACK STATUS + BOUNDED DHCPv6 CALLBACK STATE I/O (CALLBACK L3 VERIFIED) | WAN/LAN snapshots and rollback; checked IPoE/PPPoE setup; generation/interface-fenced DHCPv6 callbacks; callback state-file I/O has a bounded consecutive-EINTR budget; route/tunnel operations and cleanup remain fail-closed. | DHCPv6 IA #46692706361, Process #46692706100, NVRAM #46692706448, corrected WAN callback #46694667455 and source XY-C1 #46692706261 Build/TRX/artifact PASS. Callback slice L3 VERIFIED; physical WAN/L4 remains open. |
| PPPoE-MWAN / multi-WAN policy routing | PARTIAL — MULTI-WAN SELECTOR PREFLIGHT + FINAL-SERIALIZED PPP TOKEN GUARD (QUOTE/SEPARATOR REGRESSIONS PASS) | Missing `/sys/class/net/pppN` remains a normal reconvergence event; live-interface ifconfig failures preserve status and peer reconciliation continues. Custom PPP text is serialized first, then scanned with PPPD 2.4.7 token boundaries: quote only at word start, close-quote ends word, and `key=value` remains blocked. | On exact source SHA `6652aac33d0a48981c09771b34a3e8a59de5a7cc`, WAN route #46704265224, VPN #46704265127, HTTPD #46704265119 and Process inventory #46704265091 PASS. Process umbrella #46704265452 and NVRAM #46704265102 in progress; XY-C1 #46704265107 at dependency installation. Require same-source Build/TRX/artifact for L3; hardware L4 open. |
| USB modem metadata node identity | L3 VERIFIED — SHARED NO-FOLLOW READER INTEGRATION | USB WDM/TTY identity discovery uses the bounded descriptor-relative metadata reader rather than duplicate stdio parsing; only ENOENT is skippable, unsafe/malformed metadata is UNKNOWN, and manual selection remains pinned. Host fixture covers unknown keys, symlink/hard-link/FIFO, owner/mode, size and EINTR bounds. | USB #46697595606, WAN #46697595475, Process inventory #46697595159, Process umbrella #46697595296, NVRAM #46697595208, AI #46697595217, repaired HTTPD #46698186224 and XY-C1 #46697595444 Build/TRX/artifact PASS on source \`66acf84a3035812be001469ae00a4689887365f5\`. Physical device L4 not verified. |
| DNSMasq DHCP/DNS service | PARTIAL — CHECKED NVRAM + ATOMIC CONFIG/HOST/RESOLVER + FAILED-START ROLLBACK | Startup retains host/ARP snapshots until dnsmasq is positively RUNNING. On launch failure, restore only after complete ABSENT inventory; otherwise retain matched files and recovery links. Preserve launch error and report rollback errors separately. Checked NVRAM, pool bounds and overlays remain. | #45814219448 passed on checker 3147c02; current #46666874065 PASS on a578. | DHCP hardware L4 unverified. |
| SmartDNS resolver / managed DNSMasq integration | L3 VERIFIED — PROCFS FALSE-NEGATIVE FIX | If pidof returns 1/empty, consult shared procfs tri-state; incomplete/unreadable inventories stay UNKNOWN, while a complete no-match scan is ABSENT. | Process #46509647242 and DNSMasq #46509646986 PASS on checker/docs descendant `cb0fd2f`; XY-C1 #46509315446 Build/TRX/artifact PASS on production helper SHA `aa3b133` (artifact `15421639088`, 12,876,727 bytes). | Target MIPS firmware/TRX L3 verified for `aa3b133`; physical router L4 remains NOT VERIFIED. |
| Shadowsocks / DNSMasq domain integration | L3 VERIFIED — PRIVATE CONFIG/GFWLIST STAGING WITHOUT DISABLED MKTEMP | The board disables CONFIG_MKTEMP; all six production staging sites now use bounded exclusive 0700 sibling directories, caller-umask restoration, named cleanup, same-filesystem atomic publication and rollback. | Production source SHA d205e1e9381f49f48056e59099bf2fb605fbe126: Shadowsocks #46647533204, Process inventory #46647533104, AI #46647533113 and XY-C1 #46647532866 PASS; XY Build/TRX/artifact #15490046524. DNSMasq checker-only follow-up ce735fdf20550c96f083147bf9d6e98407807aaf passed #46648072599 after its predecessor exposed a stale mktemp expectation. | MIPS firmware/TRX L3 verified for the production source; physical-router L4 NOT VERIFIED. |
| ZeroTier add-on lifecycle | L2 / OWNED ROUTE + FIREWALL CHECKPOINTS | Private atomic manifests pin firewall/NAT tuples and only newly installed routes; pre-existing exact routes stay external, conflicts fail closed. Stop/restart replay pinned state; corrupt checkpoints fail closed; legacy cleanup keeps checked-NVRAM fallback. | ZeroTier/AI docs PASS @ 8700dab; XY-C1 Build IN_PROGRESS @ abcda13, TRX/artifact pending; live overlay/L4 unverified. |
| AdGuardHome add-on / config and lifecycle | PARTIAL / AUDITING — CONFIG + DUAL-STACK REDIRECT + FIREWALL/RESOLVER TRANSACTIONS + CONCURRENT RC/UI LIFECYCLE L1/L2 CLOSED ON `7b803954013582c3d3027a1a83982e03150dc378` | Exact-head Actions all 15 SUCCESS, including AdGuard [43178440734], infosvr/other module checks and AI docs [43178440766]; HTTPD umbrella [43178440996] also green. Full suite covers private config publication, transactional dnsmasq rollback, IPv4/IPv6 route-derived redirect reconciliation, bounded/error-aware firewall cleanup, stable-inode `flock -n 9` serialization, stale-owner recovery and concurrent transition tests; HTTPD UI → RC notification path and BusyBox `CONFIG_FLOCK`/descriptor mode are source-checked. | Production BusyBox/ash/flock runtime, MIPS/uClibc, live router resolver/firewall, complete firmware and L3/L4 remain unverified. |
| AliyunDrive WebDAV add-on lifecycle | PASS / EXACT-PID LIFECYCLE; XY-C1 FIRMWARE TRIGGER ADDED (DUPLICATE PATH ENTRY FIXED IN THIS FOLLOW-UP) | Exact-head lifecycle #45563131218 passed shell syntax, QEMU CLI, host stop regression, early private lock and source/RC contracts. Added ROMFS package to XY-C1 push filter; first workflow edit duplicated its pre-existing self-trigger, causing Samba path-contract failure before build. Duplicate removed; exact-head firmware build/TRX/artifact still pending. | Narrow PID-reuse window remains without pidfd; remote readiness and physical router L4 unverified. |
| AliDDNS dynamic DNS / AliDNS API | PARTIAL / HTTPS + HMAC + IDENTITY-BOUND STOP; CHECKED NVRAM AND PRIVATE CONFIG PUBLICATION | Inadyn snapshots provider/endpoint/credential/numeric keys under checked NVRAM transactions and preserves last-known-good config. AliDNS success-state writes propagate NVRAM errors. CA extraction validates non-symlink `/etc/ssl` and `certs`; persistent DNSMasq seeds are restricted to checked direct children of `/etc/storage`. Privileged default-file staging uses bounded exclusive `mkdir` allocation because firmware `CONFIG_MKTEMP` is disabled. | Product SHA `34d071c` shell syntax/CA bootstrap passed; one CA status fixture failure was due to stale negative-case state and was corrected separately. Exact current-head AliDDNS checks and same-SHA XY-C1 Build/TRX/artifact remain pending; physical L4 unverified. |
| DNS Forwarder add-on lifecycle | PARTIAL / CWD-SAFE SERIALIZED START/STOP/RESTART + RC SHUTDOWN REGISTRATION L1/L2 VERIFIED ON `8b63b6ea` | The add-on validates lock paths, confirms ambiguous pidof absence via shared procfs inventory, and keeps start/stop fail-closed. RC `stop_services()` registers the existing stop wrapper under `APP_DNSFORWARDER`; failure reaches shutdown persistence and firmware-update abort gates. | Process `44006695435`, launch-path `44006695180`, and same-source XY-C1 `44006695535` passed through Build/TRX/artifact. XY-C1 path filter now covers DNS Forwarder; Build/TRX/artifact, BusyBox MIPS, live DNS and hardware L4 remain unverified. |
| Ralink IAPP daemon | L2 HOST VERIFIED / TCP FD 0 CLEANUP + SIGNAL-SAFE TERMINATION; XY-C1 L3 PENDING | Process stop is bound to executable identity/start time; TCP frames use absolute deadlines and bounded SIGUSR2 pipe records. `select` validates fd bounds, datagrams reject truncation, and event logging uses monotonic time with bounded append/error propagation. Three TCP send handlers use `-1` as absent `SocketPeer` and close fd 0 on cleanup; lifecycle/worker MIPS validation passed. | Exact head `ae148514211eb53deb2d39723beeee0fde3dcdf8`: IAPP lifecycle #46571658979 (including optional event-log MIPS compile), signal termination #46571658418, AI #46571658359 and Process #46571658355 PASS; XY-C1 #46571658373 is building. Physical roaming L4 unverified. |
| USB / storage / hotplug / filesystem | L3 VERIFIED / SYSTEM-TIME DURABILITY + MTD RESTORE DECOMPRESSION CAP | SCSI/MMC identifiers are validated before lock-name derivation or swapoff; system-time publication syncs file and parent directory. MTD restore stages decompressed BZ2 privately under 8 MiB POSIX file-size limits, verifies expanded size, and extracts under the same per-file limit before stopping rstats or replacing live settings. | MTD source SHA `e91678b7c2a2b768f93dc40b552d8ead21268fd4`: host + BusyBox restore tests PASS (#46682276258 step 23), AI #46682276139, Process #46682276143, XY-C1 #46682276231 Build/TRX/artifact PASS. HTTPD archive-safety workflow #46684572654 PASS. Exact storage checker-only rerun pending after quote syntax correction. Physical hotplug L4 unverified. |
| Firewall / NAT / Netfilter | P1 — CORE RESTORE TRANSACTION + FAIL-CLOSED VTS READS + CONNTRACK FLUSH GATE | Core restore snapshots changed tables and attempts reverse-order rollback; incomplete rollback disables forwarding. VTS required NVRAM read failures abort staging rather than silently omitting rules. `RCN_RESTART_NETFILTER` now flushes conntrack only after router-mode refresh, NAT-helper reload and firewall/UPnP refresh all succeed. | VTS Firewall #46550876213 PASS; conntrack C regression on #46552362699 PASS. Firewall #46552362475 and USB modem #46552362481 on `6f053e7` failed only at a stale shared NAT-helper call-count assertion; checker follow-up pending. XY-C1 #46552362493 was IN_PROGRESS at checkpoint; same-source Build/TRX/artifact required for L3. Physical L4 NOT VERIFIED. |
| GPIO buttons / front-panel input | L2 STARTUP + SHORT-PRESS TIMING + GRACEFUL SHUTDOWN VERIFIED; XY-C1 L3 VERIFIED ON `e5d3cdfd` | `start_gpio_btn()` confirms daemon survival; button timing keeps the 700–799 ms/800 ms boundary and long/reset thresholds. The existing SIGTERM-aware loop is now registered in `stop_misc()`, so it is included in checked teardown and firmware-update abort gates. GPIO regression `44013229820`, Process inventory `44013229755` and Process lifecycle `44013229793` passed; same-source XY-C1 `44013905031` passed Build/TRX/artifact. | Physical GPIO behavior, MIPS/uClibc and router L4 remain unverified. |
| Wireless / Wi-Fi drivers | PARTIAL — CHECKED RADIO/MODE/WDS/802.1X/GUEST; HISTORICAL PRODUCT L3 | AP/WDS/AP-client/802.1X use checked state; WDS snapshots and rollback are bounded; guest activation preflights radio/mode; DBDC rolls back both bands/auth on errors. | Wireless #45158308492 host PASS; XY-C1 #45160010405 Build/TRX/artifact PASS through edeb. | RT3352/RTL8367 and hardware L4 unverified. |
| iNIC MII health monitor | L2 SOURCE FIX + EXACT iNIC POLICY PASS; XY-C1 HEADER TRIGGER FIXED | MII recovery checked-reads radio state/mode before force-off; unknown state defers recovery. Guest AP restart checked-reads enable/date/weekdays/weekend/clock. Shared policy validates schedule fields and evaluates overnight carry-over with the previous day's window class, preventing Sunday-daytime→Monday and Friday-daytime→Saturday false positives. GNU89 regressions cover valid Fri→Sat/Sat→Sun/Sun→Mon carry and both rejected false positives. Exact iNIC #46281050502 PASS. XY-C1 path filter now covers `wireless_guest_schedule_policy.h` with a detector test. | Exact-head XY-C1 Build/TRX/artifact pending; RT3352 hardware L4 NOT VERIFIED. |
| ASUS infosvr discovery daemon | P1 — UDP FRAME BOUNDS + READ-ONLY OPCODE DISPATCH + TRANSACTION CORRELATION + BOUNDED LIFECYCLE (L2/L3 VERIFIED) | `open_socket4()` rejects descriptors outside `[0, FD_SETSIZE)`; receive uses bounded `MSG_TRUNC` datagrams and EINTR retries; sends reject NULL/zero/oversized frames; dispatcher uses aligned local headers, whitelists GETINFO/GETINFO_MANU and echoes the request `Info` transaction id. PID publication/read/EOF retry budgets remain bounded and daemon failure preserves errno. | Production source SHA `90c5159` exact XY-C1 #46477370694 Build/TRX/artifact PASS (artifact `15406412430`, 12,876,018 bytes). Corrected GNU89 packet-policy test and source contract on `0014f12`; exact infosvr workflow #46478006970 PASS. MIPS/uClibc runtime, live broadcast discovery and physical L4 remain unverified. |
| Shared service wait policy | PARTIAL / BOUNDED EINTR WAIT + FAIL-CLOSED NANOSLEEP + WAITFOR FD_SETSIZE GUARD (PROCESS/AI PASS; XY-C1 PENDING) | `service_wait_seconds_with()` and `service_wait_timespec_with()` preserve unslept time after EINTR and cap consecutive interruptions at eight. The timespec adapter maps errno-less failures and invalid positive return values to EIO. `waitfor()` rejects descriptors outside `[0, FD_SETSIZE)` before `FD_SET`; GNU89/Werror/ASan/UBSan regressions are wired into Process lifecycle. | Shared waitfor exact-head Process #46566913337 and AI handoff #46566912969 PASS on `1595ec5eca0e2253c52d58e6e766d146c4a865d2`. Descendant XY-C1 #46567476963 on `805c5e7032eb3a4b4351b2700e08d862c62e51b8` was still building; target scheduler/signal timing and physical-router L4 remain unverified. |
| UDPXY stream relay and recorder | L3 VERIFIED — FD 0 PRESENCE + BOUNDED HTTP REQUEST BUFFER TERMINATION | Descriptor 0 is accepted consistently; `read_command()` reserves a terminator byte beyond the 2048-byte payload and explicitly NUL-terminates received data before diagnostics. GNU89/Werror/ASan/UBSan and source contract pass. | UDPXY host/source #46681521777, AI docs #46681522746, and production XY-C1 #46680927680 Build/TRX/artifact PASS on source `cd228372b84c18b3ac50a2e3f5bdff9a67b1f32c`; physical multicast L4 unverified. |
| Shared POSIX file-lock helper | L2 VERIFIED / REENTRY ERRNO CORRECTION IN CURRENT SLICE | A process-local path registry rejects recursive reentry before open; the refusal now sets deterministic `EDEADLK` instead of leaking stale caller errno. `F_SETLKW` remains interprocess authority; forked children reset inherited registry descriptors. | Combined POSIX/SysV GNU89/ASan/UBSan regression #46474889827 PASS on predecessor `ab25db`; 128 stale-errno reentries, fd counts, stale PID and fork exclusion pass. New exact-head rerun pending. |
| Shared process inventory /proc scanner | PARTIAL / FAIL-CLOSED PROCFS, PID-FILE AND MTD FLASH I/O EINTR RETRIES + NEGATIVE-ONLY READ ERRORS IMPLEMENTED; PROCESS SOURCE-CONTRACT RERUN PENDING  Exact 15-byte comm names now use the non-truncated boundary, with an injected GNU89 regression in this slice; exact-head Process/XY-C1 validation pending.| Procfs reads, process PID-file read/write and MTD `read_safe()`/`write_safe()` loops use the eight-consecutive-EINTR policy; short-I/O and EOF semantics remain intact. Process workflow positive assertions require the wrappers; negative checks now distinguish actual raw syscall assignment from wrapper names. | d7 Process inventory and RStats regressions PASS; umbrella failed only on false-positive checker and has a workflow-only correction. NVRAM and XY-C1 Build/TRX/artifact were in progress at checkpoint; target MIPS/uClibc and physical-router L4 unverified. |
| Networkmap daemon, signal lifecycle, snapshots, UDP peers and PID ownership | L3 VERIFIED — ARP/IBOX/NBNS ALIGNMENT + DNSMASQ LEASE O_NOFOLLOW/NONBLOCK + RFC 3021 /31 PEER SCAN + COMPLETE BOUNDED LEASE-ROW PARSING | Packet buffers remain aligned; dnsmasq lease files are opened without following symlinks and as regular files only. Complete lease rows are read within a fixed buffer; overlong rows are drained/skipped, following-row boundaries are preserved, and scan-width-truncated fields are rejected. The full scan explicitly probes the opposite endpoint on RFC 3021 /31 LANs; ordinary subnet and /32 behavior is unchanged. | Exact Networkmap signal/lifecycle workflow #46690143777 and NVRAM audit #46690143794 PASS on `3039157fa8972b480400eddc46863f357b5f9501`. Exact XY-C1 #46690143852 passed Build, TRX verification and artifact upload; artifact `XY-C1-firmware-3039157fa8972b480400eddc46863f357b5f9501` size 12,890,790 bytes. L3 VERIFIED; router L4 NOT VERIFIED. |
| HTTPD authentication / CGI / storage uploads | SHARED-/TMP LEASE O_NOFOLLOW/NONBLOCK + NAT OUTPUT PIPE + SYS_SCRIPT PATH LIFETIME | DNSMasq/VPN views use opened-inode regular-file streams; NAT listing uses a pipe; `sys_script()` now copies the restricted PATH with `setenv()` instead of retaining a stack pointer through `putenv()`. | Lease and NAT host regressions PASS; new syscmd exact-source contract and HTTPD action pending. XY-C1 for `ada72019` pending; hardware L4 unverified. |
| miniupnpd / UPnP IGD / NAT-PMP | PARTIAL — SERIALIZED LIFECYCLE, STRICT PID, ATOMIC PID/CONFIG, FIREWALL COMPENSATION | Stable lock; no-follow owned PID/config; checked NVRAM; netfilter partial-failure compensation; peer cleanup by source port; redirect metadata after firewall success; strict timeout parse and saturating time_t. | MiniUPnP #45092211012 and Process #45092211001 PASS on a4e7170d; timeout test passed b81ac781. | MIPS and hardware L4 unverified. |
| NVRAM / persistence / startup | PARTIAL / DEVICE PERMISSIONS + SHARED LOCK + KERNEL SNAPSHOT + SECRET ERASURE + MTD ERROR PROPAGATION | PID 1 enforces root-owned 0600 device access; profile restore is serialized. Kernel GET validates and snapshots userspace pointers under bounded revalidation; CLI save/restore/show wipes secret buffers, and `set`/`settmp` share a wiped ABI workspace. MTD save/backup preserve first-error status, including failure to remove a verified plaintext archive. | MTD retry/source checks #46344413835 and backup cleanup regression #46345174714 passed on their recorded SHAs. Exact later USB caller-graph rerun and fresh same-source XY-C1 Build/TRX/artifact remain required; pointer-returning `nvram_get()` lifetime/global atomicity are out of scope. |
| RStats / bandwidth statistics / history | L3 VERIFIED / ATOMIC JSON + CHECKED SELECTORS + TRANSACTIONAL `/proc/net/dev` SNAPSHOT + BOUNDED SPEED-RING + IFINDEX-EPOCH COUNTER BASELINE | JSON publication is atomic and preserves modes/umask. Checked NVRAM selectors avoid persisting fallback values on UNKNOWN; history selector data is copied into bounded owned storage before publishing. `/proc/net/dev` rows are staged and applied only after validated headers, complete read and successful close. Interface recreation establishes a fresh counter baseline, contributes zero rate for one sample and skips WAN history; 32-bit wrap includes the rollover byte. | Exact SHA `1f7512222029765fbf8d8453d65c484d38230249`: RStats #46677862628, AI #46677862796, Process #46677863263/#46677863556 and XY-C1 #46677863274 all PASS including Build/TRX/artifact. Physical MIPS/uClibc runtime and L4 unverified. |
| PID-1 wireless radio notifications and radio CLI | PID-1 NOTIFICATION L2 PASS; CHECKED MLME/ENABLE READS + STATUS-BEARING CONTROL/NOTIFICATIONS; FALSE-OFF NO-OP FIXED (EXACT-HEAD VALIDATION PENDING) | Six scheduled and explicit PID-1 radio events use a state-aware adapter; failures retain the incomplete marker and true no-ops succeed. The `radio2_*`/`radio5_*` CLI applets now convert legacy changed/not-changed results to shell exit status, preserving watchdog wait errors rather than returning false success. | PID-1 queue `44472557326`, wireless radio `44472557258`, process inventory `44472557323` and AI docs `44472557416` PASS on prior SHA `1d1a839cab45ea4db21d2fec1ba74028baa44338`; current CLI follow-up needs exact-head Wireless/Process/XY-C1 checks. |
| Switch / PHY / MDIO / link state | L3 VERIFIED / FE/GE ANALOG, EPHY, IOCTL + STRICT 0/1 POWER SELECTORS | FE/GE analog and EPHY use checked I/O, bounded waits, fallback and cleanup; MTK PHY power UAPI selectors reject non-boolean aliases before MDIO; MT7628 page CLI input matches register 31's 3-bit field. | Switch CLI/ASan/UBSan #46676526436, AI docs #46676526301 and exact XY-C1 #46676527195 PASS on production SHA `55af6af7805a0876ebb3a19f56cdbcb70d21e9ec`, including Build/TRX/artifact. Hardware L4 unverified. |
| Samba share service / accounts | PARTIAL / TRANSACTIONAL CONFIG + PASSDB; CHECKED IDENTITY, CREDENTIALS AND SELECTORS | Checked NVRAM reads validate WINS mode, share cap, account count, router identity, usernames, passwords, workgroup and hostname before staging. Read/close/parse/length failures abort publication and preserve the live passdb/config; duplicate/unsafe identities are rejected. Daemon lifecycle remains tri-state and fail-closed. | Samba cache-overwrite/WINS-read regression #45091972529 passed on `4ecc2877`. Later source-contract fixes are documented in `dev_log.md`; exact-head Samba/VSFTPD/HTTPD/Process/NVRAM checks and same-SHA XY-C1 Build/TRX/artifact are required. SMB/WINS hardware behavior and L4 remain unverified. |
| VPN server / PPTP / L2TP / OpenVPN | L3 SERIALIZED-GENERATION BASELINE; CERTIFICATE SIGNER ATOMIC PUBLICATION ADDED (EXACT-HEAD VALIDATION PENDING) | Transactional config/ACL snapshots, private PPP/OpenVPN config publication, lifecycle locks and lease/PID fencing remain. `sign_cert()` now stages beside the destination, validates X.509 output, preserves existing mode and rejects changed destinations before atomic rename. | Prior source `072096f8c12336cba38380598e6b3e3bfc605b0aed` passed XY-C1 #46656497100 Build/TRX/artifact; certificate-lock workflow #46656662706 PASS on test descendant `2119fc1`. New signer workflow/AI docs and same-source XY-C1 checks pending. | MIPS/uClibc runtime, live authentication and physical L4 remain unverified. |
| DDNSTO lifecycle | L2 HOST REGRESSION + EXACT-HEAD DDNSTO/PROCESS/AI PASS; XY-C1 L3 PENDING | Start/restart perform one checked enable-state NVRAM preflight under the lifecycle lock; restart reads before stopping the existing daemon and propagates the original NVRAM error. Status-9 regression proves existing daemon remains running, with no signal/launch, for both actions. Exact-source DDNSTO `44385101598`, Process inventory `44385101669` and AI docs `44385101578` PASS; XY-C1 `44385101749` was still building at last poll (TRX/artifact pending). | XY-C1 Build/TRX/artifact for this source SHA, BusyBox/MIPS runtime, live DNS readiness and physical-router L4 remain unverified. |
| PID 1 notifications / firmware update | P1 / STATUS PROPAGATION + MINIUPNPD STOP GATE + FIRST-ERROR PRESERVATION | `flash_firmware()` explicitly invokes checked `stop_upnp()` because MiniUPnPd is outside `stop_services(0)`; failure aborts before storage persistence/MTD. The process-lifecycle source contract now requires stop ordering, sticky first errno and the pre-persistence gate. | Process inventory on `721ce2f` PASS; updated source contract #46522609305 on `4f68b9e` was in progress. XY-C1 #46522108108 still building the later production source; physical flash/L4 NOT VERIFIED. |
| Legacy RC wrappers (scutclient / mentohust) | L2 VERIFIED — PRIVATE ATOMIC MENTOHUST CONFIG + LF/CR INJECTION REJECTION PASS ON `4f54d9f0b861091c884459bd178ab4b966439719`; XY-C1 L3 PENDING | PID-file wrappers use shared tri-state lifecycle helpers. MentoHUST configuration generation now uses umask 077, fixed literal key/value serialization, mode-0600 same-directory temporary files, atomic rename, current-UID ownership validation and symlink/directory refusal; reused regular configs are restricted before launch. Exact-head legacy wrapper `44415470631`, AI handoff docs `44415470654`, process inventory `44415470822` and process lifecycle fail-closed regression `44415470569` all SUCCESS on production source SHA `4f54d9f`. | XY-C1 run `44415470536` on that exact SHA was still IN_PROGRESS at last poll; no L3 claim until Build, TRX and artifact succeed. BusyBox target runtime and physical-router L4 remain NOT VERIFIED. |
| ttyd web terminal service | L3 VERIFIED — TRI-STATE LIFECYCLE + DETACHED-CHILD START ROLLBACK | Shared helper tri-state RUNNING/ABSENT/UNKNOWN gates duplicate starts and stop/restart. After detached launch, failed readiness triggers `pl_stop_named ttyd 3 2`; UNKNOWN is never signalled, RUNNING is stopped with a fresh ABSENT postcondition, and cleanup status is logged separately while the original readiness error is preserved. | Process lifecycle umbrella #46688427649 PASS on descendant test SHA `d8f9c95e78c9e0ef712fc7489c354864a79423e9`. Production-source XY-C1 #46686358116 PASS on exact source SHA `7638c3e328c91c106e0aeb945b69a3c7f3b36910`, including Build, TRX verification and artifact upload (12,890,676 bytes). L3 VERIFIED; BusyBox/MIPS live terminal behavior and physical L4 unverified. |
| BusyBox archive extraction | PARTIAL / TAR SIZE + PAX SPAN HARDENED; NULL/EMPTY SYMLINK TARGET REJECTION ADDED | TAR octal/base-256 sizes are bounded by OFF_T_MAX before signed off_t conversion. PAX record lengths are checked against remaining allocated header bytes before cursor arithmetic. This source slice rejects NULL/empty symbolic-link targets before filesystem operations and before invalid %s diagnostics; GNU89 policy tests and archive fixtures cover negative sizes, malformed 4 GiB PAX spans followed by a valid member, and empty-linkname symlinks. | TAR size storage #46529490827 PASS and XY-C1 #46529788102 Build/TRX/artifact PASS (artifact 15432201817). PAX storage #46530587423 PASS and exact XY-C1 #46530587338 Build/TRX/artifact PASS (artifact 15432975651). The empty-target slice is the next exact-SHA validation. |
| BusyBox telnetd remote terminal | DETACHED-CHILD STARTUP POSTCONDITION HOST/ACTIONS VERIFIED ON `989409e` / `b00ff` | BusyBox `telnetd_main()` daemonizes before bind/listen when not started with `-F`; RC `start_telnetd()` now applies a one-second initial wait and four RUNNING/ABSENT/UNKNOWN process-inventory probes. Only RUNNING succeeds; UNKNOWN fails closed with scan errno; missing child times out; launcher status is preserved. Process integration checker verifies daemonize-before-bind and launch→wait→inventory ordering; exact-head Process run `44165568972` passed after the checker marker repair. | XY-C1 `44164998281` for product-source `989409e` was still IN_PROGRESS; target BusyBox/MIPS behavior and physical L4 remain unverified. |
| Redsocks proxy service | PARTIAL / TRI-STATE STOP/RESTART + DETACHED START READINESS + ATOMIC COUNTRY-ZONE DOWNLOAD/PUBLICATION (EXACT-HEAD L2 PENDING) | Both launch paths preserve launcher errors and require bounded RUNNING confirmation after `daemon=on`; five tri-state probes, four bounded ABSENT waits, fail-closed UNKNOWN/sleep errors, and regression for delayed start/timeout/errors/generated config. `func_iptables()` now downloads an absent/empty `cn.zone` to a unique same-directory `mktemp` file, rejects empty output, removes failed staging files and atomically renames only a successful nonempty download, allowing later runs to retry after a partial transfer. | Exact run #46343548517 failed at shell syntax in the generated test fixture (line 514) before runtime; the fixture and matching source-checker marker are corrected in this commit. Exact rerun must verify failed partial download, staging cleanup, retry and atomic publication. BusyBox wget/mktemp and storage behavior plus physical L4 remain NOT VERIFIED. |
| FRP reverse-proxy add-on | HISTORICAL L3 / CURRENT TARGET-RUNTIME STAGING FIX (THIS SLICE) | Checksum-pinned v0.60.0 acquisition, archive-path validation/atomic extraction, process identity, lifecycle lock, boot, private credentials and rollback remain covered. Target BusyBox disables `CONFIG_MKTEMP` while both runtime scripts used `mktemp`; this slice replaces it with bounded exclusive `mkdir`-allocated mode-0700 stage dirs and mode-0600 config files, retaining same-filesystem rename/rollback. | Earlier FRP #46467615360 and XY-C1 #46466701169 passed only on prior SHA/source `efd37cde924b523317c09f55387f9e5599875d81`; exact current-head FRP and same-source XY-C1 Build/TRX/artifact must rerun. Target BusyBox/MIPS/uClibc runtime and router L4 remain unverified. |
| Adbyby add-on / dnsmasq hosts policy | L3 VERIFIED / IDENTITY-BOUND MEMORY-HELPER STOP + TRANSACTIONAL USER-RULE AND FIVE-FILE CONFIG PUBLICATION | Remote user-rule grep/sort commands and local base-rule filters are individually checked; partial output cannot replace last-good user.txt or compiled cache. Five custom inputs are filtered in private staging and published as one recoverable journaled generation; hard errors/rename failures roll back all prior files, interrupted transactions recover before startup. | User-rule filter regression #46659401860 PASS on checker follow-up a23f38abe3ff30d42dbf0ea4afdcd33e2a0fc63f. Five-file transaction Adbyby #46662803435 PASS on checker/test descendant eb0c12090bf2c7833172587046ba4edcfe6d184b; Process #46662476646, Process umbrella #46662477039, HTTPD #46662476614 and DNSMasq #46662476526 PASS on source 8c65317a506593fa5eb5f585bd73833fc6faa032. XY-C1 #46662476520 on the same production-source SHA passed firmware input detection, Build, TRX verification and artifact upload (#142695466302). | Adbyby L3 verified; BusyBox procfs and physical-router L4 NOT VERIFIED. Next P1: VSFTPD stop/restart cleanup and final-ABSENT firewall/UPnP refresh gate. |
| Shadowsocks proxy / add-on lifecycle | L3 VERIFIED — TRI-STATE PROCESS, DNS PREFLIGHT, RC-LOCKED DNSMASQ AND PRIVATE STAGING | Board BusyBox disables CONFIG_MKTEMP; DNSMasq/Adblock rewrite, profile, config/rules and remote-list staging use bounded private 0700 sibling directories, exact cleanup, atomic rename and rollback. | Production source SHA d205e1e9381f49f48056e59099bf2fb605fbe126: Shadowsocks #46647533204, Process inventory #46647533104, AI handoff #46647533113 and XY-C1 #46647532866 PASS; Build/TRX/artifact completed. DNSMasq checker-only descendant ce735fdf20550c96f083147bf9d6e98407807aaf #46648072599 PASS. | Target MIPS/uClibc and XY-C1 L3 verified for d205; physical-router L4 NOT VERIFIED. |
| FTP service / vsftpd | L2 ACTIVE — ACL/UPLOAD IDENTITY, PTRACE REAP, FINAL-ABSENT STOP FIREWALL/UPNP GATE | Upload checks are descriptor-relative and inode-revalidated. Ptrace cleanup bounds EINTR and reaps children. Stop/restart re-samples procfs after stop; firewall/UPnP refresh is allowed only for confirmed ABSENT, never RUNNING/UNKNOWN. | VSFTPD #46666874767 and Process #46666875180 PASS on a578; Firewall #46668808516, USB modem #46668808126, WAN route #46668808087 and Process #46668808132 PASS on 151d. Storage #46669740290 PASS on 85a after caller-contract correction; XY-C1 #46668809228 was still running. L3 not claimed. | Hardware FTP/UPnP L4 unverified. |
| Dropbear SSH daemon / host-key persistence | L2 HOST/ACTIONS VERIFIED — PRIVATE STORE + DAEMON-ARGS + CRASH-RECOVERABLE HOST-KEY ROTATION; BUSYBOX-APPLET COMPATIBILITY CORRECTED | Host-key rotation generates and validates all replacements in a private owned staging directory before publication; a manifest and started/committed markers permit rollback or startup recovery after interrupted rename. Failure injection covers partial key generation, second-publish rollback, full rotation, interrupted rollback and committed-transaction cleanup. Firmware disables CONFIG_MKTEMP, so stage allocation uses bounded exclusive mkdir retries rather than the unavailable applet. | Process lifecycle regression #46350972560 and inventory #46350972512 PASS on bb7a04e26bd98360f61349c55f24e873c0f03b60; XY-C1 #46350972529 was IN_PROGRESS at Build XY-C1 when checked. Live SSH and router L4 NOT VERIFIED. |
| Cron scheduler / BusyBox crond | PARTIAL — DETACHED READINESS + TRI-STATE DUPLICATE-START PREFLIGHT L1/L2 VERIFIED | Detached-child readiness uses RUNNING/ABSENT/UNKNOWN inventory: only RUNNING satisfies startup, ABSENT gets bounded retries, UNKNOWN aborts. `start_crond()` performs a full process-inventory preflight before `_eval()`: RUNNING is a logged idempotent no-op, UNKNOWN blocks launch, and only ABSENT starts the scheduler. GNU89 policy regression covers ABSENT/RUNNING/UNKNOWN/invalid-state; Process umbrella `44419048581` and AI docs `44419048640` PASS on exact main `b26b59b2`; dedicated crond lifecycle `44417198647` and inventory `44417198657` also passed. | XY run `44418643024` passed host tests but skipped Build/TRX/artifact because its head changed no firmware inputs. A production-source-triggered XY-C1 Build/TRX/artifact is still required for L3; scheduled-job execution and physical L4 remain NOT VERIFIED. |
| Init / PID 1 / service supervision | FAIL-CLOSED BOOT + FATAL/READY/DEGRADED + CLOCK/SYSCTL STATUS + EXACT CONSOLE PID/RESPAWN + CHECKED SIGNAL MASKS + DEFERRED CHILD REAP + BOUNDED SIGCHLD | `storage_load_time()` now propagates persisted-clock restore errors into boot DEGRADED status; expected first-boot ENOENT remains benign. Earlier PID 1 sysctl, console identity, signal-mask and bounded SIGCHLD fixes remain in place. | Process lifecycle umbrella #46263661376 PASS; PID 1 clock and persisted-time policy tests PASS on code carried by product SHA `63d97c75ddb6496a75a7f96f3b633eceee2538c6`. XY-C1 #46262878673 PASS for Build, TRX and artifact upload on that exact product SHA (L3 VERIFIED); L4 hardware NOT VERIFIED. |
| Watchdog scheduled wireless radio/guest state | L2 VERIFIED / CHECKED RADIO+GUEST SCHEDULE READS, TRI-STATE NOTIFICATION CACHE, STRICT CHECKED RELOAD MARKER; XY-C1 L3 PENDING | Radio/guest NVRAM and clock errors preserve prior cache state; failed guest reads never create an ON notification in watchdog or RC. The reload_svc_wl/rt marker is read through the checked integer API and accepts only 0/1 before cache invalidation. | Exact ea68 SHA: watchdog #46770973809, NVRAM #46770973896, Process inventory #46770973909, Process umbrella #46770973901, DNSMasq #46770973752, HTTPD auth #46770973808 and AI #46770973827 PASS. XY-C1 #46770973779 is building; TRX/artifact pending. Physical router L4 unverified. |
| CPU watchdog module hot-restart notification | TRI-STATE SYSFS POSTCONDITION FIX + GNU89/Werror/ASan/UBSan POLICY REGRESSION THIS COMMIT; LEGACY PROCESS CHECKER ASSERTION CORRECTED IN THIS FOLLOW-UP; CHECKED `watchdog_cpu` NVRAM READ NOW FAILS CLOSED BEFORE START/STOP (THIS COMMIT; EXACT-HEAD L2/L3 PENDING) | `RCN_RESTART_WDG` now distinguishes module state 1=loaded, 0=absent, negative errno=UNKNOWN. Restart propagates probe errno; boot startup uses the strict probe and preserves errno. The previous Boolean wrapper could treat sysfs failure as ABSENT and incorrectly report successful disable. | The previous `10380657` product source passed same-SHA XY-C1 Build/TRX/artifact; this `services.c` correction needs a fresh exact-head build. Router sysfs/module behavior and physical-router L4 remain unverified. |

- CI source-contract formatting follow-up: Process `44654418758` on `775ef93` passed the GNU89 ASan/UBSan account transaction host test but exposed a line-wrapped transaction call in its whitespace-sensitive Python assertion; HTTPD `44654002532` on `740c82c` similarly exposed line-wrapped locked UID-99 account initializers. Both workflow contracts now normalize whitespace without weakening required tokens/order. Exact-head Process and HTTPD reruns pending; XY-C1 `44654005725` on `740c82c` still building at last poll.

- Account replacement regression depth: a review of the missing-original case found its metadata had not been reset with the cleared backup path, causing early argument validation rather than the intended rollback. The fixture now covers the missing-original deletion path and a failed third (shadow) rename after passwd/group publication, asserting reverse-order restoration and no backup-link leaks. Exact Process validation pending.

- ZeroTier identity publication follow-up: found a second-rename failure/signal window that could leave `identity.public` from a new identity paired with the old `identity.secret`. The writer now keeps hard-link recovery points, rolls back partial file publication on EXIT, retains a private recovery directory when rollback fails, and persists newly generated NVRAM identity only after both file renames. Added injected second-rename, rollback-failure/manual-recovery, and NVRAM-failure regression cases; exact-head Actions pending.

- ZeroTier NVRAM planet writer: replaced predictable `planet.tmp` redirection and unchecked `base64 -d` with a private same-directory stage, strict decode/nonempty checks, symlink/non-regular target refusal, mode 0600 and rename. Uploaded `/etc/storage/planet` import is also rollback-capable; THIS FOLLOW-UP closes its two-read consistency race by deriving both the published file and NVRAM Base64 from one private snapshot. An injected concurrent-upload mutation regression and source-order contract are added; exact L2 shell/source/WAN integration PASS on SHA `2db8f2afc34cfa133e8f0940d3f99f90d99a43ba` (Action `45010582528`); same-SHA XY-C1 Build/TRX/artifact still pending.

- ZeroTier planet host-regression placement correction: exact lifecycle run `44657068683` on `bf53b1c` stopped before exercising the helper because the new block preceded `TEST_CONFIG` initialization. The test block now runs beside the existing identity/config writers after fixture setup; production code and assertions are unchanged. Process inventory and WAN route passed on `bf53b1c`; exact ZeroTier/XY reruns pending.

- ZeroTier planet checker wording fix: exact shell regression completed PASS on `1977137`; source contract alone failed because its expected diagnostic reversed the actual test message's two words. The checker now matches `planet symlink referent was modified`; no source/test behavior changed. WAN route and Process inventory passed; exact ZeroTier rerun and XY-C1 build verification pending.

- Uploaded ZeroTier planet import: replaced direct `cp -f`/unconditional upload deletion and ignored NVRAM status with a private staged writer plus hard-link rollback. Symlink/nonregular input is refused; disk and NVRAM updates now roll back together on persistence failure, empty uploads remove both values, and upload deletion follows success only. Exact-host regressions cover success, empty file, symlink source, failed NVRAM commit and rename failure. Exact Actions pending.

- Uploaded planet rollback: preserve the previous NVRAM value in a mode-0600 recovery snapshot and retain the transaction directory if compensation fails; regressions cover snapshot content/permissions. Parent `ab6c532` ZeroTier run `44659276399` PASS; exact checker/XY-C1 follow-up pending.



- VERIFIED L2 — ZeroTier planet import: cleanup failures return nonzero; committed file/NVRAM and old snapshots preserved. ZeroTier/AI/Process/WAN PASS on `b585247`; XY-C1 pending.

## Priority queue
- VERIFIED L3 — WAN GPIO button state probe: ez_action_wan_toggle() distinguishes verified UP/DOWN from UNKNOWN; only ENODEV/ENXIO preserve reconnect-as-absent behavior. GPIO #46766447922, NVRAM #46766447952, Process inventory #46766448254 and exact XY-C1 #46766447773 all PASS; the same production SHA 80877f2e07f699e9ebfd52d95ebf81832bce968c passed Build/TRX/artifact. Physical-router L4 unverified.
- P1 — Watchdog scheduled wireless radio/guest state: production SHA ea68cca2d211c0edba5694b0312503c51e1b0f56 uses checked radio/guest schedule reads, tri-state cache/notification decisions and a checked strict-boolean reload marker. Watchdog #46770973809, NVRAM #46770973896, Process inventory #46770973909, Process umbrella #46770973901, DNSMasq #46770973752, HTTPD auth #46770973808 and AI #46770973827 PASS. Exact XY-C1 #46770973779 is IN_PROGRESS at Build; TRX/artifact pending, so L3 is not yet claimed.
- CLOSED — ttyd detached-start rollback: the tri-state `pl_stop_named ttyd 3 2` rollback and stubborn-child cleanup regression are L3 VERIFIED in the module matrix above. Do not reopen without a new failing case; physical terminal behavior remains a hardware/runtime boundary.
- VERIFIED L3 — MTD restore BZ2 expansion resource bound: production SHA `e91678b7c2a2b768f93dc40b552d8ead21268fd4` passed host + firmware BusyBox bomb/failure regressions (#46682276258 step 23), AI #46682276139, Process #46682276143 and XY-C1 #46682276231 Build/TRX/artifact. HTTPD bounded-extraction contract #46684572654 PASS. Storage checker-only follow-up #46683242822 exposed a malformed test matcher quote, fixed in this commit; exact rerun pending. Physical router L4 unverified.
- VERIFIED L3 — MTK ESW PHY power ioctl boolean selectors: strict exact-0/1 validation in PHY/UAPI boundaries with GNU89/ASan/UBSan regression; Switch CLI #46676526436 and AI docs #46676526301 PASS, and exact XY-C1 #46676527195 completed Build/TRX/artifact on SHA `55af6af7805a0876ebb3a19f56cdbcb70d21e9ec`. Physical hardware L4 unverified.
- VERIFIED L3 — RStats interface recreation false-spike and 32-bit rollover fix: exact RStats #46677862628, AI docs #46677862796, Process #46677863263, inventory #46677863556 and XY-C1 #46677863274 all PASS on `1f7512222029765fbf8d8453d65c484d38230249`; Build, TRX and artifact upload completed. Physical MIPS/uClibc runtime and L4 unverified.
- VERIFIED L3 — VSFTPD ptrace ECHILD PID reuse: GNU89/ASan/UBSan regression and cleanup guard PASS; exact VSFTPD/Process/NVRAM + XY-C1 Build/TRX/artifact PASS on `41fc5b7`.
- VERIFIED L2 — RC NVRAM integer parsing: unchecked `atoi()` paths are replaced by bounded `strtol()` validation for legacy selectors and LED CLI, preserving decimal-prefix behavior and retaining original keys on overflow. GNU89/Werror/ASan/UBSan regression; NVRAM transaction audit #46525067124 PASS on exact source SHA `8eb11cabb2ce04bd1955350886da144a5fa5e9f6`; the current HTTPD-only descendant's audit #46525447996 was still running.
- VERIFIED L2 — COMGT numeric, timer and serial-I/O safety: checked `strtol()` conversions, finite durations, bounded delay math, wrap-safe CLOCK_MONOTONIC deadlines, and one-byte serial writes that retry EINTR without swallowing real errors. Host GNU89/Werror/ASan/UBSan regressions; COMGT #46525067135 and Process inventory #46525067261 PASS on exact SHA `8eb11cabb2ce04bd1955350886da144a5fa5e9f6`.
- VERIFIED L2 — HTTPD upload header bounds: firmware image bytes are decoded without unaligned structure access; legacy `HDR1` profile lengths above signed `long` bounds are rejected while `HDR2` 24-bit lengths retain compatibility. HTTPD #46525448176 and AI handoff #46525448215 PASS on `4529f804a9b66a2617013c563cafe4c482a11dd2`.
- VERIFIED L2 — COMGT baud: cap 4,000,000; preserve B0/suffix; bound output. Host ASan/UBSan + COMGT #46512227068 PASS; XY-C1 remains pending on production source.
- VERIFIED L3 — Networkmap default executable target restored: exact XY-C1 #46456926718 passed Build/TRX/artifact. HTTPD `sys_script()` PATH lifetime fixed: HTTPD #46458077853, security #46458077716, AI docs #46458077779 and XY-C1 #46458077712 all PASS.
- VERIFIED L2 — SysV `bin_sem_init()` initializes only newly created sets; attaching to an existing held semaphore never resets a live lock. Public-API same-process and fork-attach regression #46506352955 PASS on `4d7ce9346336a72d319e9cb8740ca61ead727369`.
- VERIFIED L2 — Samba passdb child wait bounded EINTR and fenced exact-child cleanup; regression #46217580750 and AI #46217580689 PASS on 30d502. XY-C1 L3 still pending.
- VERIFIED L3 — UQMI/libubox reaper: exact source e83e2155 passed USB WDM/NDIS #46218657303, Process #46218657159, NVRAM #46218657172 and XY-C1 Build/TRX/artifact #46218657178; AI docs #46218797319 passed on docs-only descendant bdcb90c.
- VERIFIED L3 — LPRng signal/lifecycle/I/O safety: SIGCHLD defers child work; PID and raw stream reads/writes use bounded EINTR retries; unsafe signal-handler exits are removed; wait/listener descriptors are range-checked before FD_SET; raw printing propagates partial-write errors; malformed READ requests fail closed; and printer-lock/busy reservations are transactional. LPRng #46476148512 and XY-C1 #46476148548 PASS on source SHA `6f32a27ef3d1eb18ce4d6bf1f19c0631dfaf6121`; Build, TRX and artifact upload all completed successfully. Physical printer behavior L4 remains unverified.
- VERIFIED L2 — OpenVPN process-identity and server callback PID-file reads use bounded EINTR retries; VPN server lifecycle #46216461748 and OpenVPN client-secret #46216461712 PASS on c6fb3cc, and AI handoff #46216592426 PASS on e3d809c. Firmware L3 remains tied to a single exact-SHA Build/TRX/artifact result.
- P2 — L3 backlog: main 30d502 Samba/AI/Process/inventory/NVRAM/USB PASS; XY-C1 #46217580687 was still building. Continue cross-userland lifecycle/I/O review.

- Follow-up 2026-11-26: USB storage hotplug #45764010116 on `87cfc6c7983710d5a85af2a8cd5fb68948f22c5d` failed only on an obsolete FTP source-contract expectation after the implementation switched to `ftp_storage_stop_needs_firewall_refresh()` and tri-state startup reconciliation. Checker correction committed separately; exact-head rerun pending. The same SHA's XY-C1 Build/TRX/artifact all PASS.
- VERIFIED L2 — Ralink IAPP: FD_SET bounds, MSG_TRUNC packet detection, event-log timer restoration and checked log writes/closes. IAPP #45746217559, Process #45746217368, AI #45746217386 PASS on `27568b72`; XY-C1/NVRAM pending; L4 unverified.
- P1 — VSFTPD ACL paths reject separator/truncation usernames, pin parent directories and safely open ACL leaves; traversal/symlink regressions cover it.
- P1 — VSFTPD stop/restart cleanup: final ABSENT is the only firewall/UPnP refresh gate, including storage-stop callers; preserve the original stop result and first group-stop failure. VSFTPD host regression #46106551633 PASS on `4dd43a9`; storage-hotplug umbrella had one stale checker assertion and is rerunning after correction. XY-C1 pending.
- P1 — VSFTPD EPSV ALL cleanup: VSFTPD #45393626354, AI/Process/NVRAM PASS on `aa3d55b`; XY-C1 Build running, TRX/artifact pending. L3 open.
- P2 — VSFTPD hidden-share truncation fix: VSFTPD #45392889702 PASS; included in `aa3d55b` XY-C1 Build (running; TRX/artifact pending).
- L2 — detect_link UNKNOWN guard: detect/AI/Process/NVRAM/USB/HTTPD PASS on `18af4fb`; exact-SHA XY-C1 Build/TRX/artifact not yet recorded.
- VERIFIED L3 — WAN `wan_src_phy` rejects unsupported IDs >5 before switch ioctl; negative legacy fallback preserved. Exact production SHA `d3733ec`: detect-link regression, AI/Process/NVRAM descendants and XY-C1 Build/TRX/artifact #45390205170 PASS; physical L4 unverified.
- VERIFIED L3 — HTTPS-build HTTPD `http_proto` is limited to 0/1/2. SHA `659b91b`: HTTPD #45388114470, AI #45388114468, Process #45388114507 and XY-C1 #45388114515 (Build/TRX/artifact) PASS; physical L4 unverified.
- VERIFIED — MTK AP private-ioctl safety: APD/STA/IAPP/WAPI, selector/SSID, APCLI 802.1X, 802.11r Boolean/R0KH-ID, WPA PSK and deauth fail closed. PSKs cap at 64 and are not logged; APCLI deauth allocates once and bounds-checks before table access. Exact-main SHA `d33fcf0`: MTK #45384680997, NVRAM #45384681048, AI docs #45384680982 and XY-C1 #45384680986 PASS; Build/TRX/artifact all PASS (L3). Physical-router L4 remains unverified.
- P1 — RC WLAN SSID percent-encoding stack overflow: char_to_ascii() had no capacity argument, used signed bytes with %X and strcpy while advancing by three bytes; rc.c supplied only 64 bytes although a 32-octet escaped SSID can require 97. THIS slice adds unsigned-byte %HH encoding, a checked 97-byte capacity and fail-closed NVRAM publication, with GNU89 ASan/UBSan coverage and exact-source CI contracts. Follow-up finding on SHA 8082469: rc.h still declared the legacy void/two-argument API despite the bounded implementation; THIS commit corrects the public prototype and locks the contract against regression.
- P1 — LLDT PID-file race/identity safety: sidecar flock spans check/publish; lock and PID descriptors require regular type, euid ownership, one hard link and no group/world write. Interface names are validated to 1–15 chars, slash rejected, and full names retained in `/var/run/<program>-<if>.pid`, avoiding 10-char collisions. Parser/metadata/path fixtures and dedicated LLDT #45376256149 PASS on `0b53257`; Process #45376256143 exposed a stale old-path checker assertion, corrected next. XY #45376256112 building; L4 unverified.

- P2 — LLTD config parser memory safety: L2 + XY-C1 L3 VERIFIED for shipped `lld2d` parser integration. Exact LLDT #45238664960 PASS on `38d3732` (GNU89/Werror/ASan/UBSan fixture + Python source contract); Process #45239229205 PASS on `79f4d53`; XY-C1 #45237411963 PASS on production source SHA `eef4417` with Build, TRX and artifact upload. Optional `lld2test` receives strict parsing too but is not part of firmware ROMFS. AI docs #45239229201 exposed only a push/pull path-filter mismatch, corrected in this commit; await exact docs PASS. Physical router L4 remains unverified.
- P1 — LLTD PID-file safety: strict length-aware parsing, overflow/zero/malformed-input rejection, regular-file/no-follow checks and fail-closed ESRCH-only stale detection are implemented. Parent exact-SHA LLTD parser regression passes; first Process run then exposed a formatting-sensitive pathname assertion, corrected in this checker-only commit. Exact-head Process rerun pending.
- Verification — Moon creator SHA 380a9a9...: ZeroTier run 45134470465 failed due to same-inode mv rollback; THIS correction uses ln -f and adds stage-cleanup assertions. AI docs 45134470452 failed due to dev_log truncation; THIS correction restores the full log archive. WAN route 45134470540 and Process 45134470473 passed; XY-C1 45134470507 pending.
- Verified — ZeroTier startup fail-closed on Moon errors: commit `ca77d85...`; exact-SHA ZeroTier 45135591928 PASS, AI 45135591868 PASS, WAN route 45135591880 PASS, Process 45135591888 PASS. XY-C1 45135591873 was still building at last poll; no L3 claim.
- Verification — Watchdog NTP SHA 4b1880a...: exact-head run 45136255417 failed on missing stddef.h/string.h declarations in the new reusable policy header; THIS correction makes the header self-contained. AI docs 45136255104, Process inventory 45136255039, DNSMasq 45136255161 and HTTPD lifecycle 45136255105 PASS; exact Watchdog rerun pending.
- P1 — Watchdog NTP read-before-stop snapshot: `refresh_ntp()` previously stopped ntpd before reading NTP server settings through `nvram_safe_get()`. A backend error could collapse both values to empty, replace the configured peer with pool.ntp.org and stop the last-good daemon. THIS slice uses a checked pair snapshot under one NVRAM transaction and returns before stopping ntpd on read/close/length failures; exact-head Actions pending.
- P1 — ZeroTier startup failure cleanup: Moon create/remove ran after daemon/firewall startup; a failure returned 1 but left zerotier-one and network state active. THIS slice moves Moon management before daemon startup and pins this ordering in CI.
- P1 — ZeroTier planet-import rollback: the same-inode hard-link restore in the import EXIT trap used mv, which failed on injected first-publication failure and leaked .planet-import.* recovery state. THIS slice uses ln -f and asserts cleanup; exact-head ZeroTier/AI Actions pending.
- P1 — ZeroTier Moon creation atomicity: `creat_moon()` ignored initmoon/endpoint-edit/signature/publish failures and could report success without a usable Moon. THIS SLICE stages and validates generation, then restores previous files/ID after partial publication or NVRAM failure; exact-head CI pending.
- P1 — ZeroTier Moon removal: preserve file/NVRAM rollback on transaction failure; report final private-stage cleanup errors and retain snapshots.
- Verified — WAN IPTV DHCP mandatory-option handling: commit `efe5115...`; exact-head WAN DHCP callback `45133320373` PASS and AI handoff `45133320565` PASS. Same-source XY-C1 remains separate L3 verification.
- Verification — Moon shell regression on `d3f3aedd...` passed; the Python contract failed before assertions because `function_body()` could not parse legacy backtick command substitutions in `creat_moon()`. THIS checker-only commit switches Moon function extraction to explicit neighboring function boundaries; no production source changes.
- P1 — ZeroTier Moon NVRAM/read and cleanup reliability: Moon address and identity reads used legacy `nvram get`, allowing backend errors to collapse into empty values; `remove_moon()` also had a malformed test expression and did not remove a present identity correctly. THIS SLICE uses checked reads, prevents WAN fallback on address-read errors, validates a 10-hex identity before constructing the signed-file path, makes absent ID idempotent, checks file/NVRAM cleanup and propagates Moon operation failures. Exact-head ZeroTier validation pending.
- Verification — ZeroTier `45131839631` shell regression PASS; Python contract failed only because its NAT validation matcher still expected the `case` inside `rules()`. THIS checker-only commit moves that assertion to `zerotier_read_nat_enabled()`; exact-head rerun pending.
- Verification follow-up — ZeroTier lifecycle run `45131686076` shell regression PASS; Python contract failed only its stale inline NAT getter expectation, fixed in THIS checker-only commit. Exact-head ZeroTier rerun pending.
- P1 — ZeroTier runtime NAT/static-route and rollback selector reliability: firewall and shutdown paths previously used error-collapsing `nvram get` for `zerotier_nat` and the static-route count/enabled/network/gateway tuple; planet import also used an unchecked old-value rollback snapshot. Backend errors could be mistaken for disabled NAT/no configured routes, allowing incomplete network policy or persistent identity deletion while a route remained. THIS SLICE switches these reads to `nvram get_checked`, validates NAT and the whole enabled route table before daemon stop/restart, and aborts/aggregates route add/delete read failures. Exact-head ZeroTier/XY-C1/WAN/Process/AI validation pending. Follow-up: bound both route preflight and executor iteration to the UI-supported maximum of 64 entries; malformed, overflowing and oversized counts now fail before `seq` or route side effects. Follow-up: both route preflight and add/delete now accept only the UI's explicit 0/1 enable values; unexpected numeric values no longer silently enable a route.
- P1 — ZeroTier startup identity/configuration preservation: `start_instance()` used error-collapsing `nvram get` for the permanent identity secret and four other startup selectors. A transient read failure could be mistaken for an empty secret, causing identity regeneration/publication; other failures could silently omit a configured planet, moon or network join. THIS SOURCE SLICE adds a five-key `nvram get_checked` preflight in `start_zero()` before the prior daemon is stopped; no consumer-visible value is published until all reads succeed, and missing keys keep legacy empty defaults. Lifecycle regressions cover all five failure positions, missing-key compatibility and atomic settings publication; exact-head ZeroTier/XY-C1/AI validation pending. Follow-up: validate the Moon enable selector against empty/0/1 and the optional network ID as exactly 16 hexadecimal characters before stopping the current daemon; invalid values now preserve the active service and leave the five-value snapshot unpublished.
- Verification gate — integrated NAT/HNAT/SFE source tree: confirm exact-head XY-C1 Build, TRX and artifact upload actually execute and pass; do not treat a checker-only green workflow or skipped build steps as L3 evidence.


- P1 — Hardware/software offload selectors: `reload_nat_modules()` uses a checked tuple for `sw_mode`, `hw_nat_mode`, `ip6_lan_auto`, `sfe_enable`; failed reads abort before module changes, missing defaults remain. IPv6 NAT accepts only 0/1; SFE only 0/1/2. Modem-WAN/HTTPD contracts assert snapshot/local selectors; exact WAN/HTTPD/Process/XY-C1 verification pending.

- P1 — NAT helper module reload resilience: `reload_nat_modules()` now snapshots `wan_nat_x`, FTP ports and PPTP/H.323/SIP flags transactionally before touching helpers; NVRAM read/close failures preserve the current helper set. GNU89/Werror/ASan/UBSan binaries passed in run `45127938295` on `a408ef...`, but its Python checker failed because workflow header parsing crossed into `jobs:`. The parser was bounded in `9e8e8ae...`; subsequent `849edf...` runs still failed on the separate stale HW NAT selector assertion described above. The current checker follow-up also updates that shared assertion; obtain a fresh exact-head NAT/WAN run before closing L2/L3.

- P1 — Runtime TCP SYN-cookie policy: digit-prefix guard rejects `strtol()` whitespace/sign aliases; GNU89 regression/source contract, AI/Process/NVRAM PASS on `5a7b2c4`; XY-C1 Build pending.

- P2 — Wireless MLME runtime-state publication: `6deab04...` couples classic 5GHz/non-MII 2.4GHz power and NVRAM publication; follow-up `2d5f218...` adds a checked snapshot of `mlme_radio_wl/rt` and restores the exact prior state on failure, including an already-ON same-state request. The initial source-contract run `45129983626` failed only because assertions referenced undefined `policy` instead of loaded `notification_policy`; checker fix `c79bb0c...` made exact-head Wireless run `45130357263` PASS. XY-C1 `45130357194` skipped Build/TRX/artifact because it was a checker-only descendant; no L3 claim.

- P2 — Ralink regulatory SKU and country selectors: `regspec_code` uses checked NVRAM status; missing preserves fallback and backend errors abort. `gen_ralink_config()` now normalizes a missing/non-two-character WLAN `country_code` to the legacy `GB` default before region lookup and output, preventing NULL `strcasecmp()`/`strlen()` faults. GNU89/Werror/ASan/UBSan country-region regression and source contracts PASS in Wireless #45767215573 on exact SHA `0699812f6d9cf1934c9206bd3d10dc73e2a206ac`; same-SHA Process, inventory, HTTPD and AI handoff checks also PASS. XY-C1 Build/TRX/artifact and NVRAM transaction audit remain pending.

- P2 — PID 1 kernel console loglevel: a failed `console_loglevel` NVRAM read previously collapsed to zero and silenced kernel console output before the remaining boot checks. The boot path now skips `klogctl` on backend errors, preserves the kernel default, and keeps the legacy missing-key and integer parsing behavior. GNU89 sanitizer regression and source contract added; exact-head validation pending.

- P2 — RC/PID 1 timezone reliability: both `rc.c:setenv_tz()` and `init.c:run_shell()` previously collapsed checked NVRAM errors into empty `TZ=` data. Both now use the bounded checked-read policy; the rescue shell omits TZ on failures while preserving the missing-key compatibility behavior. GNU89 sanitizer regression and source integration checks cover both paths; exact-head validation pending.

- P1 — RC switch front-end packed ioctl aliasing fixed in this source slice. Both RTL8367 and MTK ioctl wrappers mask the low command bits and shift the third CLI argument into the remaining request bits; previously over-width command/parameter values were accepted and silently aliased/truncated (MTK command 297 becomes command 41, the port-power operation). This slice bounds both values using the actual UAPI bit widths and adds GNU89 sanitizer boundary tests plus exact source contracts. Exact-head Switch CLI/XY-C1 validation pending; target/hardware unverified.

- P1 — MTK/RAETH ioctl safety: `/dev/mtk_esw` and RTL8367 nodes are 0600; both RAETH ndo handlers require `CAP_NET_ADMIN`. Clause-45/rate ioctls propagate MDIO errors; PHY dumps abort on MDIO faults; `SET_LAN_IP` rejects unterminated strings and restores `page_lock` before common cleanup on rejection. GNU89 ASan/UBSan + source contracts; hardware L4 unverified.

- P1 — MTK ESW PHY programming now fails closed on MDIO read/write timeouts. `change_port_link_mode_uapi()` previously ignored the 1-success/0-failure result from `mii_mgr_read()` and every `mii_mgr_write()`: a failed GigaPHY read left the temporary register at zero and could clear existing 1000Base-T advertisement; failed writes were hidden and the port cache was still advanced, preventing retry. A status-bearing policy now checks the Giga register read plus every subsequent write, preserves negative callback errno (legacy false returns map to `-EIO`), aborts on the first failure and updates `g_port_link_mode[]` only after all required writes succeed. GNU89 ASan/UBSan host tests cover register ordering, forced-mode power cycling, power-off, each failure boundary and error propagation. Exact-head Switch CLI and XY-C1 Build/TRX/artifact verification pending; target/hardware unverified.

- P1 — MTK bridge isolation now treats a failed MT7530 MAC-table command/status read as an incomplete topology transition. The old ATC poll zero-initialized the status word, ignored `mii_mgr_read()` errors, and read a failure as an idle table; the command write result was also ignored. A status-bearing poll now requires a successful command write and successful readback of the busy bit, returning `-EIO` for MDIO errors and `-ETIMEDOUT` if the table remains busy after 200 polls. The status propagates through `esw_mac_table_clear()` / `esw_vlan_bridge_isolate()` / `change_bridge_mode()` to the ioctl caller; bridge-mode cached state is restored on failure so the requested transition remains retryable. Follow-up failure analysis found that WAN PHYs were nevertheless re-enabled after a later VLAN/mask/IGMP/MAC-table operation failed, potentially exposing partially-applied forwarding state. The bridge transition now powers WAN PHYs down for bridge-mode, bridge-isolation and VLAN-rule changes, . On a topology error it temporarily restores the last committed VLAN rules, replays the previous bridge port masks and VLAN/IGMP/MLD configuration, then restores the pending requested rules for retry. WAN PHYs return only when that replay succeeds; if rollback fails they stay quiesced. This is best-effort policy replay, not a register-level hardware snapshot: rollback itself can fail, dynamic learned MAC entries are not restored, and external PHYs remain down on incomplete recovery. GNU89 ASan/UBSan tests cover MDIO errors, timeout and the WAN-PHY restore decision. Exact-head Switch CLI / XY-C1 Build/TRX/artifact and hardware L4 verification pending.

- P1 — MTK PHY power sequencing now propagates MDIO read/write errors instead of inferring state from a zero-initialized register. `esw_port_phy_power()` previously treated a failed control-register read as powered-off, could skip the WAN link-down settle delay, ignored failed writes and updated its cached power selector anyway. A shared status-bearing helper now reads control register 0, reports `-EIO`/the callback errno on failure, and only reports the power transition as changed after a successful write; the cached selector is updated only after success. `change_wan_lan_ports_power()` returns status separately from the changed flag, and `change_bridge_mode()` stops before VLAN/bridge mutation when power-down fails, best-effort restores any possibly changed WAN PHYs and propagates the first error to ioctl. A failed power-up is also surfaced and leaves the requested bridge transition retryable. GNU89 ASan/UBSan regressions cover power-up/down, forced reapply, no-op, read/write failures, errno normalization and invalid callbacks. New exact-SHA Actions pending; hardware L4 unverified.

- P1 — PHY power MDIO failure propagation now reaches each direct ioctl: PORTS_POWER and PORTS_WAN_LAN_POWER return hardware status instead of silently succeeding, and MAC_TABLE_CLEAR returns the checked ATC result. `change_ports_power()` attempts all selected ports and preserves the first error; the WAN/LAN helper stops at the first error so the bridge transition can restore state. The XY-C1 compiler exposed a missed third argument in the direct WAN/LAN ioctl call; that caller now passes the changed-state output. Both Switch and XY-C1 path filters explicitly track `ioctl.c`.

- P1 — DNSMasq split-DNS routing failure fixed in source; exact-head verification pending. fill_dnsmasq_servers() previously collapsed reads of vpnc_pdns, vpnc_dom_t, vpnc_dns_t, wanx_domain and wanx_dns. A backend fault could remove VPN/MAN domain routing rules and leak those queries to the default resolver. One bounded NVRAM transaction now snapshots the five inputs and aborts before file staging/publication on read/close/parse/truncation errors. Host regression and source contract are added. Exact DNSMasq/Process/XY-C1 Actions pending; target build and hardware remain unverified.
- P1 — DNSMasq static-ARP selector safety: the DHCP static-ARP toggle is exposed as a strict 0/1 UI choice; invalid NVRAM values previously evaluated as truthy and enabled ARP binding. Source snapshot validation and regression now reject all values except 0/1; exact-host and XY-C1 verification pending.

- WAN DHCP renew callbacks previously used error-collapsing NVRAM reads for previous lease/route/MTU status and stored MTU. THIS SLICE switches physical and IPTV renew paths to checked reads, returns first read errors before renewal side effects, and adds GNU89 policy/source regressions. Exact-head WAN DHCP/route validation pending.

- Full WAN restart restores static LAN routes if the checked runtime WAN-protocol snapshot fails after the earlier route flush. A route-recovery failure is logged and merged without masking the primary protocol-staging error; WAN activation remains aborted. Semantic checker coverage requires retry-before-return and first-error ordering. Exact-head checks pending.

- WAN `ifname_t` publication is fail-closed during PPP-start fallback and before initial RAS/PPP/IPoE activation. The checked writer records errno; failed publication attempts physical-WAN recovery and prevents the failed protocol from continuing. Existing NVRAM helper GNU89/Werror/ASan/UBSan regression passed. The three new failure paths add six first-error merges, so the shared WAN startup checker now expects 28 (not 22) and explicitly verifies RAS/PPP/IPoE recovery+abort ordering; exact-head reruns pending.

- SD/MMC mass-storage event publication now uses checked `notify_rc_status()` and propagates PID 1 queue-marker failure. Exact-head Storage run `44646517796` PASS on `d246ddf`; XY-C1 run `44646517924` reported workflow success but skipped Build/TRX/artifact because the checker-only head changed no production firmware input. L3 remains verified only for production SHA `61cbc6b` (`44644448761`).
- ZeroTier stop interface capture `255334d0`: exact test run `44476582735` found its missing-NAT case failed to set `TEST_NAT_ENABLE=1`; this test-only correction pins that setup.


- Confirmed `init_bridge()` boot-result loss: its six `gen_ralink_config_2g/5g()` callers previously discarded atomic wireless-configuration publication failures (`-1`). This slice captures and records all four compile-time preparation branches and both post-start restores in `rc_bridge_init_status_t`, adds a GNU89/ASan/UBSan regression, extends the Process source contract and workflow path filters, and requires exact-head Process + XY-C1 Build/TRX/artifact validation.

- Confirmed privileged password-staging vulnerability: `change_passwd_unix()` used predictable `/tmp/tmpchpw` and `fopen("w")`, allowing a pre-created `/tmp` symlink to redirect a root credential write; helper, account database caller and PID 1 discarded errors. This slice adopts exclusive mode-0600 `mkstemp()` staging, prepares passwd/group/shadow contents before replacement, keeps root locked until `chpasswd` succeeds, and propagates provisioning status into PID 1 DEGRADED readiness. GNU89 ASan/UBSan temporary-file test and Process source contract are added; exact-head validation pending.

- Confirmed multi-file account database partial-publication defect: the previous sequential passwd/group/shadow `rename()` sequence could leave a mixed live state if a later replacement failed. This slice creates hard-link recovery points before publication, rolls earlier replacements back in reverse order on failure, retains any backup whose restoration fails, and tests second-rename failure, rollback failure and missing-original cleanup with injected host regressions. Exact-head Process/XY-C1 validation pending.
- Password transaction follow-up: initial Process regression `44654002485` on `740c82c` exposed an orphaned hard link in the missing-original test fixture (the fixture reused a backup path created by setup). The test now discards that old link and allocates a fresh backup template; production transaction logic is unchanged. Exact-head rerun pending.

1. **P0 — Verify exact-SHA CI after each source/handoff commit.** Resolve any FAIL at the corresponding SHA; treat runs without a conclusion as PENDING and work on independent tasks.

   - Product-source SHA `a0cb9aad4844f7d044ce79efad6c417857c95972`: VPN, Firewall, DNSMasq, HTTPD, Process inventory, Process lifecycle, NVRAM boundary and XY-C1 all PASS (`44260005390`, `44260005246`, `44260005238`, `44260005241`, `44260005245`, `44260005256`, `44260005237`, `44260005493`); XY-C1 Build, TRX verification and artifact upload are complete on that exact source SHA. Docs-only SHA `6330828fca8a4d6f091e07e468732f40991e0909` AI handoff check `44260635743` failed because the root log reached 120 records; this commit archives the oldest 100 complete records losslessly and reruns the contract.

2. **P1 — Continue broad RC startup-result propagation.**
- Newly confirmed wireless AP startup status-loss: `start_wifi_ap_wl()` and non-iNIC `start_wifi_ap_rt()` ignored `mlme_state_*()` NVRAM-write errors; THIS COMMIT aggregates both into startup status and tests sticky failure.
   - USB boot selection now reads `modem_rule`, `modem_type` and XHCI `usb3_disable` through checked NVRAM APIs, preserves absent-key defaults, and aggregates backend/malformed-value errors while continuing independent host-module loading. GNU89/ASan/UBSan policy tests and Process/USB source contracts cover read, fallback and reload ordering; exact-head validation is pending. `prepare_dns_dhcpd()` rolls back a failed DHCP range pair; `write_inadyn_conf()` aborts on a failed DDNS fallback write.
   - Newly confirmed PID 1 hotplug-status loss: a failed initial `init_mdev()` was logged and deferred for retry but omitted from `router_init_status`, so boot could be labeled fully READY without a kernel hotplug handler. THIS COMMIT merges `mdev_status` as an optional boot component: READY becomes DEGRADED, FATAL/unknown states remain unchanged, and the deferred retry/event loop stays active. GNU89/Werror/ASan/UBSan tests and boot-source checker are wired into the mdev workflow; exact-head Actions and XY-C1 Build/TRX are pending.
   - Newly confirmed PID 1 sysctl status-loss defect: `init_sysctl()` discarded five integer kernel writes, IPv4 `rp_filter`, and IPv6 global-disable status. THIS COMMIT logs each failed operation while continuing independent writes, preserves first error, and folds it into READY/DEGRADED without masking FATAL prerequisites. The Process workflow runs the existing GNU89/ASan/UBSan policy binary and `check_dev_init_boot.py`; exact-head Process/AI docs/XY-C1 validation pending. Both `set_tcp_tweaks()` and `set_libc_gai()` now return status and their failures are consumed by `init_sysctl()`; do not repeat this interface-conversion slice.
   - Newly confirmed SCUT boot defect: `check_crontab.sh` exit 1 means a successful append, while exit 2+ means update failure; `init_crontab()` previously ORed the raw `system()` wait status and `init_router()` treated all nonzero statuses as changes. MTD save errors were diagnostic-only and lost from boot status. THIS COMMIT decodes wait status/errno, fails closed on grep/append/path errors, gates persistence on an actual append, and aggregates script/MTD failures while still attempting crond activation. GNU89/ASan/UBSan policy and isolated shell regressions passed locally; exact-head Process and XY-C1 Actions pending.
   - Exact-head Crond lifecycle `44620322749` passed its C policy regression, then its Python contract failed on the stale `if (init_crontab())` caller. THIS COMMIT updates the contract to validate the new tri-state status and persistence/error ordering; exact-head rerun pending.
   - Process umbrella `44620322615` completed all earlier source, host-policy, SCUT crontab, lifecycle and service checks, then its aggregate integration checker hit the same stale `if (init_crontab())` source split. THIS COMMIT updates `check_process_lifecycle_integration.py` to validate tri-state crontab status, MTD persistence-error ordering, crond continuation and boot-error aggregation; exact-head umbrella rerun pending.
   - Further edge-case review found Linux `EPERM` is errno 1, which collided with the crontab helper’s exit 1 “changed” sentinel when `system()` itself returned -1. THIS COMMIT converts invocation errors to negative errno and adds `EPERM` C/persistence-gate regressions, ensuring an `EPERM` launch failure cannot trigger storage persistence or a crond restart. Exact-head verification pending.

   - Newly confirmed USB modem-eject defect: `safe_remove_usb_device()` discarded `try_wan_reconnect(0, 0)`'s nonzero stop/start/L2TP result after modem removal and returned success. THIS COMMIT now normalizes/propagates that outcome and pins the call/return/error ordering in both Process and storage source contracts; exact-head CI pending.
   - WAN `start_wan()` chronological first-error work: USB NDIS/RAS outcomes now join the same accumulator as earlier NAT/sysctl failures. This follow-up also fixes all three fail-fast preflight exits (`create_cb_links()`, `config_vinet_wan()`, `config_apcli_wisp()`) that could still mask an earlier error. GNU89 regression and exact source contracts cover these paths; exact-head CI for the follow-up is pending.
   - APCLI/WISP callsite coverage: `reconnect_apcli()` exposes `iwpriv` failures; `start_wan()` aggregates them and manual reassociation logs them. `check_apcli_wan()` returns WAN recovery status into both radio restart accumulators; exact Wireless/Process `f2e8147` reruns passed policy binaries and APCLI source assertions but stopped on a checker NameError (`rc` instead of defined `RC`). THIS checker correction fixes that typo; exact reruns pending.
   - Newly confirmed radio-restart WAN recovery status loss: `check_apcli_wan()` was `void` and discarded `full_restart_wan()` / `try_wan_reconnect(1, 0)` failures after either radio restart. THIS COMMIT returns/logs that result and merges it into both 2.4GHz/5GHz restart accumulators; GNU89 policy and source-contract checks cover failure normalization and first-error preservation (exact-head Wireless / Process / XY-C1 pending).
   - Firewall caller fix in THIS COMMIT: RAS/PPP clients are blocked until a complete firewall rebuild; failed physical-WAN recovery forces the interface down, and IPoE static/DHCP startup is withheld until policy is ready.

   - Inadyn DDNS restart dispatch: `rc_ddns_restart_run()` now rejects non-boolean AP-mode/enable selectors with `EINVAL` before any stop/start side effect; GNU89 + ASan/UBSan regression is wired into the Inadyn workflow for the first time. Its compile/run step passed on `e72ef47`; the final source checker exposed a literal-\\n assertion typo, fixed in THIS COMMIT; exact-head rerun pending. Existing `wan_up_internal()` result propagation and 22-key checked config snapshot remain in place.

   - Completed prior slice `ba893707`: PPPoE-MWAN `detect.sh` distinguishes a genuinely absent `/sys/class/net/pppN` from an `ifconfig` failure on an existing peer, preserves the exact error/first failure, and continues reconciling independent PPP peers. Host regression and source contract are already recorded in the module table. Do not repeat this candidate without a new failing case.
   - Completed caller-graph audit: the `void start_adguardhome()`, `start_ddnsto()`, `start_adbyby()`, `start_aliddns()` and `start_frp()` wrappers have no C callers; dispatch uses the separate `int restart_*` entry points. No prototype-only cleanup or speculative caller conversion is justified; do not repeat this closed audit.
   - Autostart production SHA `51596e1acf6b4842b80e1246911aac59e9dd2baf`: Process lifecycle `44386912755`, DNSMasq `44386912932`, AI docs `44386912783`, Process inventory `44386913112`, HTTPD `44386912691`, XY-C1 `44386912939` all PASS; exact Build/TRX/artifact completed (L3). Static-contract repair SHA `e0e24637fcb2901bef453812747a5f2e7b74f864` passed AI docs/Process inventory but failed AliDDNS/FRP checks due to stale parser/read expectations; correction SHA `d8b5e9206024ba45208d95fbb1ff4dc5d73d0b4d` passed AliDDNS `44388958868`, FRP `44388958846` and AI docs `44388958941`.

   - CI repair: ZeroTier lifecycle `44027996550` and Process lifecycle `44027996499` passed on `d2a41360`; the WAN route workflow had zero jobs due malformed pull_request path placement. The path-filter entries were moved inside `on.pull_request.paths` without altering production code. Continue after the exact-SHA rerun.
3. **P1 — Extend lifecycle and rollback coverage across independent services.**
   - ZeroTier lifecycle: firewall append checking (`3ff`), static-route add failure/rollback (`67a`), pre-stop interface retention (`255`), missing-NAT fixture correction (`7cc`) and fail-closed static-route teardown (`d45`) are on main. Exact ZeroTier `44483203855` and AI docs `44483203814` PASS on d4; Process inventory (`44482870006`) and WAN route (`44482869891`) PASS on d45. XY-C1 `44482869903` on d45 was still in progress at last check; inspect Build/TRX/artifact before claiming L3.

   - ZeroTier firewall teardown uses checked `iptables -C/-D`, bounded duplicate draining, first-error aggregation and a private interface/NAT-segment checkpoint for retries after daemon exit (`151d757`, NAT table-order correction `b1b621`). Historical run `44518868454` failed at the successful-stop five-delete count after fake firewall state was emptied. This test follow-up now requires each of the three filter and two NAT delete commands individually, while retaining the empty-state and exactly-five count postconditions; exact-head ZeroTier rerun is pending.
   - New legacy ZeroTier cleanup status-loss defect: `zerotier_kernel_route_segment()` masked `ip route` failure through a POSIX pipeline, allowing an unreadable route inventory to appear empty and skip source-NAT cleanup. This slice preserves command status, aborts legacy no-checkpoint stop/deletion on UNKNOWN, and fault-injects the no-mutation/no-signal behavior. Exact ZeroTier #46598413312, WAN route #46598413055, Process #46598413100, 802.1x, MiniUPnP and AI docs #46598641790 passed; descendant production-source XY-C1 #46599713545 passed Build/TRX/artifact.
   - USB modem metadata liveness: `modem_node_file_write()` bounds consecutive `write(2)` EINTR retries at eight and resets on positive partial-write progress. The GNU89/Werror/ASan/UBSan regression covers 8×EINTR success, ninth consecutive EINTR failure, and two full retry windows separated by one byte of progress. Production-source XY-C1 #46599713545 on `a3cceba280480766da91167d23575bc275b1bae7` passed Build, TRX and artifact upload; exact USB/Process/AI tests on descendant `4804301` passed.
   - Adbyby anti-AD cleanup failure propagation is closed: `add_dns()` continues after optional `anti_ad()` failure only when the persistent include path is absent; a remaining symlink or unexpected directory aborts before sibling publication. The caller-level symlink/directory regression is exact-head PASS on test parent `c0b46cec6237525099f8dc900e160eb5a60bcf2f` (Adbyby #46708817554, Process inventory #46708817722, AI docs #46708817642). Production SHA `31c2119a6cdcd7a3c16cc1e6f17f20f3b11877f2` also passed XY-C1 #46706984560 Build/TRX/artifact and host Adbyby/DNSMasq/HTTPD/USB/Process suites; L3 VERIFIED for that Adbyby production slice. Hardware L4 NOT VERIFIED.
 Preserve process-identity checks, bounded waits, fail-closed UNKNOWN handling, and rollback semantics; prioritize network/service availability and privilege boundaries.
   - New ZeroTier privileged-writer defect fixed in this source slice: `add_join()` previously used the NVRAM network ID as an unquoted path component (path traversal), while identity keys were directly redirected without private-mode or symlink protections. The join writer now accepts only optional 16-hex-digit IDs; config directories are mode 0700, identity files are staged and published mode 0600, and unsafe paths fail closed. Host regression and source contract were extended; exact-head ZeroTier L2 and XY-C1 Build/TRX/artifact are pending.
   - Exact ZeroTier run `44652711847` initially failed because the test's `rm` double left a staging-cleanup event in the shared action log; the stop regression then misattributed that fixture residue to production behavior. The test-only follow-up resets the log before stop cases. Process inventory `44652711855` and WAN route `44652711813` PASS on source SHA `bfe6342`; rerun ZeroTier and inspect XY-C1 Build/TRX/artifact. AI docs `44652852687` PASS after restoring the complete 20+ entry root development log.

4. **P2 — Continue storage/configuration boundary hardening.** Inspect other privileged writers for predictable temp names, symlink substitution, unchecked file operations, and unsafe config interpolation; add host regressions where practical.
   - AP relay privileged-writer hardening also fixes daemon refresh liveness: both setup/daemon publishers atomically replace the existing regular non-symlink profile from private mode-0600 staging, while rejecting symlinks/directories/special files and preserving last-good data on injected move failure. Regression covers repeated refresh, failed move and stage cleanup. Production SHA `a04f747aa7e3fa5e0afc26a5eb4f78631e0a1af2` is L3 VERIFIED: AP shell regression and Process inventory #46711848854 PASS; XY-C1 #46711849261 completed Build, TRX verification and artifact upload. Process checker correction #46712787705 and docs contract correction #46714160055 PASS. Physical-router L4 is not verified.
   - Strict SD/MMC partition inventory parser L2 PASS on f873 (`44480440427`); staged public-header correction is covered by storage hotplug `44486117414` on 2a and the duplicate HTTPD compile fix by HTTPD `44487439944` on bc4. Current corrected storage target still needs a fresh XY-C1 Build/TRX/artifact run; d82 failure predates the include fix.
5. **P2 — Keep handoff state current.** Update `SESSION_HANDOFF.md`, this roadmap, and `dev_log.md` after material commits; do not duplicate verified work.

## Working rules

- Trace complete caller/callee paths, state changes, error returns and cleanup before editing.
- Prefer focused GNU89 host policy tests plus semantic source contracts; avoid brittle symbol-only checks.
- Every path-filtered workflow watches production files, helper, tests and workflow for push and pull_request.
- Actions evidence is valid only for the exact head SHA. Inspect logs for failures.
- Let root dev_log.md accumulate from 20 to 119 newest-first records. When the next entry would make 120, archive the oldest 100 complete records verbatim and retain the newest 20; use 384 KiB as an earlier batch-rotation target and 512 KiB as the hard limit.
- Treat SESSION_HANDOFF.md and REFACTOR_ROADMAP.md as live single-copy files: update in place only when their information materially changes; use Git history for previous versions. Do not create new routine handoff/roadmap archive snapshots.
- Preserve existing handoff/roadmap archive snapshots and indexes byte-for-byte as legacy history. Continue validating their inventory and hashes; do not add new snapshots for ordinary edits.
- Run scripts/check_ai_handoff_docs.py when a local checkout is available, then inspect the documentation workflow on the exact pushed SHA. Do not create a follow-up docs-only commit solely to write completed CI results into the files.

- Completed P1 validation integration — IPTV proxy altnet: strict IPv4 octets, CIDR range 0–32, rejection of octal/broadcast aliases, and empty-only legacy 0/0 default are source-checked. Existing NVRAM snapshot and atomic IGMP config regressions plus the source contract now run in `wan-dhcp-callback-stability.yml`; exact-head Actions pending. Hardware L4 NOT VERIFIED.
- Completed P1 — PPP callback generation state: stable fcntl sidecar lock, callback-generation fencing and same-directory staged/fsync/close/rename publication are implemented. Added a GNU89/Werror/ASan/UBSan runtime step for the existing state-file fixture; WAN DHCP callback #45779441563 executed it and printed `PPP callback stable lock and atomic generation-state publication: PASS`, while AI handoff #45779441622 also PASS on exact SHA `7f94feaabb326b9cdc2fa0294d045d6a7de07560`. Production source baseline `a18496e1b8e5ca06a705f7268d19fdab278873dc` has XY-C1 Build/TRX/artifact PASS; physical L4 remains NOT VERIFIED.
## Verification matrix

| p910nd USB print server | L3 VERIFIED / BIDIRECTIONAL SIGPIPE + BOUNDED EINTR + STRICT TIMEOUT + INETD FAILURE STATUS PROPAGATION | Peer disconnect no longer kills `-b`; idle timeout stops new reads but drains accepted printer-bound bytes unless output fails. Stream I/O, select, accept and singleton-lock waits bound consecutive EINTR retries. `-t` requires a complete positive decimal not exceeding INT_MAX. Inetd `one_job()` propagates lock, stream and printer-close errors as nonzero status; real TCP-inetd coverage rejects a planted lock symlink, accepts `/dev/null`, and rejects `/dev/full`. | p910nd #46570059611 and AI #46570059588 PASS on validation head `3eae6290c822413cdd42ef277e134cf160bd63b0`; exact-source XY-C1 #46569724153 PASS including Build, TRX and artifact upload. Physical printer/hotplug L4 unverified. |
| USB printer daemons (u2ec / LPRng lpd) | L2 VERIFIED / POST-EXEC READINESS + NO-FOLLOW SPOOLING + DESCRIPTOR/LOCK SAFETY + FD 0 ACCEPTANCE + POSIX PTHREAD CALLBACK ABI; XY-C1 L3 PENDING | U2EC sockets accept fd 0; discovery worker uses POSIX `void *(*)(void *)`, returns `NULL` from every early exit, and passes the callback directly. U2EC validates product identity and uses no-follow/nonblocking spool descriptors. | Exact head `3487b42116fe65e0f84940c436ca5d22c2431ea0`: U2EC #46570767915, AI #46570767837 and Process #46570767791 PASS; XY-C1 #46570767823 remains in Build XY-C1 (TRX/artifact pending). Printer hardware L4 unverified. |
| wsdd2 WSD / HTTP request and response reliability | PARTIAL / BOUNDED HTTP, LLMNR, XML AND BOOT-INFO; XML ESCAPING; TCP SEND-ALL; ASYNC-SIGNAL-SAFE HANDLER, HOSTNAME BOUNDARY AND BOUNDED SIGNAL WAKEUP | HTTP framing/body reads are bounded; LLMNR validates bounded questions and length-prefixed unicast TCP; SOAP RelatesTo/metadata are escaped; Action/MessageID use a bounded lexical scanner. Boot-info parsing avoids signed-char ctype UB for UTF-8 bytes and now safely ignores empty lines when its optional continuation pointer is NULL. | WSDD2 host regressions #46434971534, #46435759380 and corrected #46437431373 passed; Process/AI checks passed. Production-source XY-C1 runs #46434971554, #46435759629 and #46436662119 all passed Build, TRX and artifact. Fixture/docs-only #46437431751 skipped target build. MIPS/uClibc runtime and physical L4 remain unverified. |
| Level | Evidence | Limits |
|---|---|---|
| L1 source review | PASS for AliyunDrive lifecycle/argv redaction and QEMU-verified v1.2.1 env interface; upstream source audit identified token-file mode dependence and token-bearing INFO logging. This commit adds private workdir/token modes, owner/symlink/hardlink checks, umask 077 and INFO suppression. | Static review cannot prove target filesystem/procfs behavior or conceal env from privileged root. |
| L2 host / Actions | L2 CLOSED — FRP WATCHDOG, BOOT SELECTION, CRON, DISABLED-BOTH CLEANUP, PRIVATE STAGING, BOUNDED STOP, LAUNCH SERIALIZATION | FRP #43399797821 and AI #43399798215 PASS on 7787210e670b74184d0326f1e8e68efa9063c65c. Docs SHA 252f328f48b8e4ee6bf8b9bfdc18ab8bd574311f: AI #43400944647, AliyunDrive #43400944593, AliDDNS #43400944683, AdGuardHome #43400944684, infosvr #43400945908 PASS. | Broad killall, complete readiness and paired-config rollback remain open; no MIPS/L4 claim. |
| L3 MIPS/uClibc production objects / firmware/TRX | VERIFIED on `760ecfa9d1ff115e62b2df45afb9fda398229ba6`: XY-C1 run [43831778029] passed Build XY-C1, TRX verification and artifact upload. | This proves the early `init_router()` source slice at this SHA; THIS COMMIT changes `services.c` and requires fresh target build. No L4 router behavior is implied. |
| L4 router/physical hardware | NOT VERIFIED. | Requires target-device boot and subsystem-specific runtime checks. |
