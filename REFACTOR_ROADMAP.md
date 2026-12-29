## 2026-12-29 — XY-C1 firmware tree verified after IPv6 LAN snapshot and storage restore fixes (CLOSED — L3 PASS)

- Product tree at `f136062044c0036fb9c47c73511f474293c11923` includes the IPv6 LAN snapshot-before-global-flush fix (`427451dd978f811feeb4530c4e04b98cf59d290a`) and the whole-disk plus partition restore fix (`829844baef69806bf786dd87caf06c915cb2f96c`). The IPv6 service-type GNU89/Werror/ASan/UBSan suite and source-order contract passed on descendant `debc7b940bda81ab3761264a52476971739e4d48` (#52620670124).
- Exact XY-C1 run #52621553025 on f136 SUCCESS: Build XY-C1 and TRX verification succeeded; artifact #18187921158 (`XY-C1-firmware-f136062044c0036fb9c47c73511f474293c11923`, 13,070,264 bytes, SHA-256 `eda837c434607e7a1430b4c8868c971d0943319cded2b390f23572374069df6b`) was uploaded and is not expired. This closes same-source L3 build/package evidence for the product tree.
- Current main `870824e58fc564b4aa91f738094b1a521f78154f` is three commits ahead of f136, and compare shows only `SESSION_HANDOFF.md`, `dev_log.md` and `scripts/check_wireless_radio_control_error.py` changed. No product C/source tree changed after the successful firmware build.
- Exact 870 push Actions: 10/10 workflows completed SUCCESS (Wireless radio state, AI handoff documentation, HTTPD security, 802.1x, and all six MiniUPnP regression workflows). Physical-router hardware validation L4 remains NOT VERIFIED.

## 2026-12-28 — Firmware-abort storage restore includes independently active whole-disk nodes (CLOSED — XY-C1 L3 PASS)

- Product SHA `829844baef69806bf786dd87caf06c915cb2f96c` restores active whole-device nodes as well as each active child partition; the regression covers success and first-error aggregation. The exact descendant f136 XY-C1 Build/TRX/artifact passed (#52621553025); see the 2026-12-29 record above for artifact identity and current product-tree equivalence. Physical-router L4 remains unverified.

## 2026-12-28 — Removable-storage rollback retry and safe-eject errno isolation (CLOSED — HOST CI PASS)

- PID 1 now retries a failed synchronous storage-app rollback after releasing storage.lock; eject-all errno stages are isolated. Exact 8c065c1: 11/11 push workflows PASS and storage hotplug 66/66; XY-C1 ran host checks only. Bounded physical/targeted eject review closed.

## 2026-12-27 — LAN bridge callback status and multicast selector validation

- Bridge callback status/errno normalization preserves the first failure; invalid ether_igmp/ether_m2u selectors are rejected before side effects. Exact GNU89/ASan/UBSan host tests passed; XY-C1/DBDC were pending then, with no L3/L4 claim.

## 2026-12-27 — APCLI and main-AP rollback completeness gates LAN bridge activation

- Bridge activation remains gated unless APCLI/main-AP rollback succeeds. Wireless radio-state host regression passed; same-source XY-C1 was pending then. No L3/L4 claim.

## 2026-12-27 — DHCPv6 IA teardown and Reply error propagation

- Cleanup-pending IAs reject late Replies; authparam and invalidated-IA cleanup errors propagate while preserving the primary error. GNU89/Werror/ASan/UBSan regression passed; XY-C1 remained pending then.

## 2026-12-27 — SkipDBv2 daemon readiness checker scope restored (CLOSED — EXACT-SHA PASS)

- Restored a separate start_skipdbv2() function extraction in the source checker. Exact SkipDBv2 run 52071546230 passed after 63/63 CTest cases; no product C change was needed.

## 2026-12-10 — PID 1 notification queue race fixed; XY-C1 L3 verified


- Production fix `4a76ac4ced37e667e73154d4a958b7e11c374e58` serializes PID 1 queue-marker validation/removal under the `DIR_RC_INCOMPLETE` producer flock, preventing a new enqueue from being coalesced into a marker just before PID 1 removes it. Lock is released before dispatch; failures fail closed.
- Regression commit `95c3467f4baa491ac524aa4bcec8c10491865859` adds a forked enqueue/dequeue contention test and source-order contract. Queue #48692938427 PASS; HTTPD #48692938375, Process lifecycle #48692938319, Process inventory fail-closed #48692938228, NVRAM #48692938234, AI handoff #48692938298 and workflow-size guard #48692938278 PASS.
- Production SHA `4a76ac4`: PID 1 queue #48692477971, HTTPD #48692477991, Process lifecycle #48692478096, NVRAM #48692478005, wireless-radio #48692478112 and AI handoff #48692478130 PASS. XY-C1 #48692477634 completed PASS on the same source SHA: Build, TRX verification and artifact upload all succeeded. Artifact #16477182677, 12,998,452 bytes, SHA-256 `00c6ec005a9ef75a12c93e476fae9491a9d0f54c7174af9766297f9d269993b2`; TRX size 13,045,423 bytes. L3 VERIFIED for `4a76ac4` only; physical-router L4 remains NOT VERIFIED.
- The `95c3467` test-only XY-C1 #48692938456 had Build/TRX/artifact skipped and is not a separate firmware build. Documentation SHA `1be7c0d` passed AI handoff #48693521202, 802.1x #48693521153 and six MiniUPnP regressions (#48693521145, #48693521126, #48693521176, #48693521252, #48693521179, #48693521226). The next docs checkpoint `3f03ff2` also passed AI handoff #48693806703, 802.1x #48693806887 and the same six MiniUPnP suites (#48693806917, #48693806704, #48693806803, #48693806733, #48693806712, #48693806633).
- The WDS/APCLI/DBDC startup and rollback review is closed without another reproducible defect. Next queue: verify this new documentation commit's exact-head checks, then pursue a distinct caller-backed process/service lifecycle or network/router-state defect.

---

## 2026-12-10 — Validate WAN DHCP route cleanup and static next-hop safety

- Product-source sequence on `main`: `6fac5c4` strict validation of persisted WAN gateways; `071abab` and `16c9de6` extend safe cleanup to IPTV and MAN; `8a1ed24` rejects invalid static-route next hops while retaining the exact direct-route sentinel; `0d9d709` scopes RFC3442 `0.0.0.0` direct-default cleanup/rollback to IPTV; `168482c` aligns the final WAN DHCP source contract.
- The direct route was a real lifecycle defect: IPTV BOUND could install the RFC3442 on-link default route `0.0.0.0`, but teardown and route-transition rollback rejected that saved gateway as invalid and left the route behind. The direct-aware predicate is explicitly opt-in on the IPTV route context; normal WAN remains restricted to usable unicast gateways.
- Static route validation now accepts either exact `0.0.0.0` (on-link route) or a canonical usable unicast next hop. Loopback, multicast, class-E/reserved, limited broadcast, malformed and abbreviated inet_aton aliases are rejected before route changes.
- Exact-head host regression evidence: WAN DHCP callback #48508488370 PASS (33/33 steps) and HTTPD security #48508488343 PASS (59/59) on `168482c8d2d2cb48b990e4e0821887d81058850e`. WAN route #48508250280 and Firewall Startup #48508250252 PASS on `0d9d70931ea03231e5de1bb1163a92ba332989c0`. The WAN DHCP failure #48508250240 on that source SHA was a stale source-check assertion; corrected by `168482c` and its exact-head rerun passed.
- Exact-source XY-C1 build #48508250287 and NVRAM audit #48508249889 were still in progress at the last poll; prior XY-C1 #48507416638 was also in progress. No physical-router L4 test was performed. A bounded follow-up review of classless DHCP route application and partial-failure cleanup around `control_dhcp_routes()`, `udhcpc_bound()` and `udhcpc_viptv_bound()` is complete on main `a025e2a35b449b9a6f91c1afe009a3bd7dbe0203`. Whole-list preflight, option precedence, ownership-manifest cleanup, callback error propagation and BusyBox renew retry behavior were traced; no additional reproducible defect was found, so no source change was warranted. Next queue: P1 wireless paired-radio rollback has since exposed and fixed an authenticator fail-open path: an unconfirmed stop no longer authorizes interface restoration; a DBDC peer-stop failure restores only the confirmed primary; and a failed primary-auth restart triggers another daemon-stop attempt plus radio cleanup. Exact wireless marker and radio-state workflows PASS on `b0013cc31e22584e8a49c5613c32e6e03aad3699`. Next queue: inspect WDS/APCLI startup cleanup and per-interface DBDC restoration; exact XY-C1 build on `b0013cc` is still pending.

---
## 2026-12-10 — LPRng queue-owner lifecycle: exact firmware validation complete

- Product source SHA `20926c9aafc79437132d727b2085e8251aee8f11` completes generation-aware LPRng ownership: job/destination generations are checked, live or UNKNOWN workers survive restart, done-job retention uses the shared probe, completion clears PID+generation atomically, malformed metadata fails closed, and only ESRCH proves disappearance.
- Legacy `SERVER` parsing is strict decimal with full-string/range checks and errno preservation; leading-zero decimal remains compatible, while signs, whitespace, base aliases and malformed values are rejected.
- Exact PASS: LPRng #48434791057; corrected SIGCHLD #48434967629 (initial checker TypeError fixed in `06becb8`); Process #48434791175; HTTPD #48434791099 and checker follow-up #48434967535; NVRAM #48434791025.
- Exact-source XY-C1 #48434791046 passed Build, TRX verification and artifact upload for the same source SHA. Artifact ID `16350215915`, 12,989,019 bytes, SHA-256 `6eb53a90cf630ade155b488bf616fa689e9d1b71ab20bddf3625ed57215e37a6`. L3 is verified for this SHA only; physical-router L4 is not verified.
- Next queue: P1 network/wireless/router-state consistency, starting with `trunk/user/rc/src/net_wifi.c` restart/reload and rollback paths. DHCPv6 `net_wan6.c` had a focused no-defect review and remains closed absent new evidence.
---

## 2026-12-10 — BusyBox runsvdir signal and child lifecycle

- Control signals use masked `volatile sig_atomic_t` pending bits. During `-s SCRIPT`, `wait()` can reap a runsv service child; a callback now clears its `sv[].pid` and schedules a rescan. Script-wait EINTR retries are bounded to eight.
- GNU89/Werror/ASan/UBSan runsvdir workflow #48406884304 PASS on `55410e690bf839c26e85738ef246621ec4ad7a62`; both policy binaries and source checker passed. Process inventory #48406884279 and HTTPD #48406884413 PASS; USB #48406884623 PASS. NVRAM #48406884330 was in progress at last check. No firmware/TRX/L4 claim.


## 2026-12-08 — Revalidate PID generations after full daemon scans

- IAPP, Redsocks, Adbyby and ZeroTier now stage PID/start_time identities and revalidate complete candidate sets before publishing. Extant changed/unreadable candidates return UNKNOWN with no partial snapshot.
- Deterministic late-PID reuse regressions block signals and cleanup; IAPP/Redsocks/Adbyby host CI passed. ZeroTier host and XY-C1 L3 checks PASS on exact SHAs; physical-router L4 remains unverified.

## 2026-12-07 — Reject non-unicast IPv6 SIT tunnel addresses and 6rd prefixes

- Reuse the shared IPv6 unicast policy in both 6IN4/6RD preflight and direct SIT startup. 6RD masks ignored host bits before classifying its canonical delegated prefix; invalid values are rejected before stopping the previous DHCPv6 client.
- GNU89 ASan/UBSan address-policy regression and production source-order contracts added to the WAN 6rd workflow. Exact-head Actions pending; L3/L4 not yet verified.

## 2026-12-06 — Validate persisted SIT route interface tokens

- WAN6 SIT route record format/parse now share canonical bounded WAN interface-name validation; malformed metadata cannot reach route deletion. GNU89 sanitizer regression and source contract added; Actions pending, L4 NOT VERIFIED.

## 2026-12-06 — Remove disabled-mktemp dependency from AdGuardHome

- Firmware disables BusyBox `CONFIG_MKTEMP`, but AdGuardHome used it for first-run YAML and DNSMasq edits. Both now use bounded exclusive mode-0700 sibling-directory staging; host regression forces `mktemp` unavailable. Actions pending; L4 NOT VERIFIED.

## 2026-12-06 — Journal WINS-only Samba configuration publication

- `start_wins()` journals passdb/config publication under account → Samba locks with PREPARED rollback. GNU89 + source contract PASS #47716033114 on `750e4f26885993cff254bae7bbe0588e610bdfed`; XY-C1 pending, L4 NOT VERIFIED.

## 2026-12-06 — Reject unsupported explicit DHCPv6 DUID type arguments

- BusyBox `dhcp6c -D` advertises only LL/LLT but silently retained default LLT for every unrecognized value. Extract the accepted-value mapping into a shared tested policy and fail fast on invalid explicit arguments; cover staged header lookup, GNU89 sanitizer behavior and firmware source contract.

## 2026-12-06 — DHCPv6 and single-MAC WAN readiness validation

- DHCPv6 automation switches reject non-boolean values; DUID hardware probing retries read-only `SIOCGIFHWADDR` queries on `EINTR` with a four-retry per-interface bound, while preserving hard ioctl failures and expected interface churn. Single-MAC router startup also blocks WAN when its CPU VLAN2 cannot be provisioned. Focused GNU89 sanitizer regressions and production contracts cover the bounded retry; the new exact-source XY-C1 gate is pending.

## 2026-12-06 — Firmware image identity alignment

- HTTPD's stale 12-byte product limit disagreed with mkimage's 23-byte field; prefix-only matching could authorize a different board's image. The maker also used the board-folder name instead of the selected `BOARD_PID`, breaking JDCLOUD IDs.
- Align mkimage's `-n` with `BOARD_PID`, match all 23 zero-padded bytes, and add boundary/prefix/suffix regression plus exact-head HTTPD and XY-C1 gates.

## 2026-12-06 — Complete netutils ioctl errno coverage

- All 27 `netutils.c` ioctl calls clear errno first, preserving legacy status ABI, EIO fallback and first-error semantics. GNU89/source-order and host regressions PASS; XY-C1 #47611464945 pending, no L3.

## 2026-12-05 — Normalize errno-less ifconfig ioctl failures

- ifconfig() returned zero after an ioctl failed without setting errno because its legacy positive-errno status ABI copied raw errno into the result. Normalize all five ioctl failure sites to EIO when errno is unset; preserve positive errno returns and the -1 socket/name failure convention.
- GNU89 sanitizer policy and exact source matcher added; exact-head host and firmware validation pending.

## 2026-12-05 — Refresh bridge errno process source contract

- The process-lifecycle source checker retained pre-hardening errno literals for bridge create/delete and membership mutation. It now validates EIO fallback and source ordering across bridge create/delete, member and bridge names, ifindex lookup, inventory failure and final mutation.
- Host regression and same-source firmware validation pending; no behavior assertion weakened.

## 2026-12-05 — Network interface and bridge errno hardening

- Normalized errno across interface flag/IPv4/MTU queries, setters, VLAN and bridge operations; preserved primary failures across descriptor cleanup and use EIO when a failing operation supplies no errno.
- Bridge membership rechecks remain fail-closed and retain the most relevant error; public sentinel/status ABIs and ownership/idempotency behavior are unchanged. GNU89 sanitizer policy tests and production source-order contracts cover the changed paths; exact-head validation is recorded below.

## 2026-12-05 — Preserve IPv6 interface-probe errors in sysctl and cleanup paths

- Five IPv6 call sites used is_interface_exist() to decide whether to skip per-device sysctl writes, the bridge neighbor GC sysctl, and address/route/neighbor flushes. The boolean helper collapsed EACCES/EIO/unknown interface-index failures into “absent”, causing successful no-ops.
- Reuse the tested wan6_interface_presence_status() policy: only ENODEV/ENXIO are optional absence; all other probe failures propagate (and errno-less failures become EIO). Apply it before every sysctl/flush operation and preserve the legacy clear-helper return convention.
- Extend the existing IPv6 source contract to verify all five caller gates. Exact-host and firmware validation pending.

## 2026-12-05 — Preserve tri-state iNIC interface probe before clearing switch isolation

- Runtime VLAN reconciliation treated `is_interface_up(IFNAME_INIC_MAIN)` false as confirmed-down. That helper collapses permission/socket/ioctl failures into false; the caller then skipped `mlme_radio_rt` and could clear switch isolation based on an unknown interface state.
- Replace the boolean probe with checked `get_interface_flags()`: only successful flags or ENODEV/ENXIO optional absence allow continuation; EACCES/EPERM/EIO and errno-less failures block the isolation transition.
- Add GNU89 policy regressions and source-order checks in the existing LAN bridge initialization workflow. Exact-head validation pending.

## 2026-12-05 — Preserve ifconfig ioctl errno across socket cleanup

- `ifconfig()` returns positive errno values for ioctl failures, and the required LAN bridge bring-up path passes both that status and global errno into its failure normalizer. Its common error exit called `close(sockfd)` without restoring errno, allowing cleanup to mask the original ioctl failure.
- Restore errno after close while retaining the legacy status return ABI. A focused policy helper/runtime regression and production source-order assertion are added to the interface errno workflow. Exact-head validation pending.

## 2026-12-05 — Preserve membership recheck errno after bridge mutation races

- After Linux returns the idempotent duplicate-add/delete error, `br_add_del_if_internal()` verifies the requested membership by querying the bridge's port inventory. If that recheck fails, the old code restored the earlier EBUSY/EINVAL and hid the inventory failure (for example EACCES or EIO).
- The new policy keeps recheck errno when inventory is UNKNOWN, uses EIO if errno is missing, and retains the original mutation errno when a complete recheck proves the desired state was not reached. Successful idempotent rechecks remain unchanged.
- Added regression cases to the GNU89/ASan/UBSan bridge policy test and wired that executable and source-order contract into the focused network errno workflow. Exact-head validation pending.

## 2026-12-05 — Preserve errno across bridge membership and teardown cleanup

- `br_add_del_if_internal()` now preserves both member-name and bridge-name validation errors across socket close.
- `br_del_all_ifs()` preserves bridge-name and initial port-inventory ioctl failures, then retains the first errno across partial detach/down/VLAN cleanup and final descriptor close.
- The interface errno workflow's source contract now verifies both bridge paths and every first-error aggregation site. Exact-head Actions and XY-C1 Build/TRX/artifact checks for this child are required.

## 2026-12-05 — Preserve errno in legacy interface and VLAN mutators

- `ifconfig()` and `vconfig_add_if()/vconfig_egress_map()/vconfig_del_if()` could have the primary interface-name or ioctl errno overwritten by `close(sockfd)`.
- These paths now preserve the saved failure through cleanup using the shared policy. `vconfig_add_if()` also reports `EINVAL` for VID values above 4095.
- The focused source contract covers each save/close/restore sequence and VLAN range validation; exact-head host Actions and XY-C1 Build/TRX/artifact checks remain pending.

## 2026-12-05 — Preserve MTU/MAC setter errors across descriptor cleanup

- `set_interface_mtu()` and `set_interface_hwaddr()` did not save ioctl errno before `close(sockfd)`; close could overwrite the operation error. The MAC setter also returned `-1` for malformed text without setting `EINVAL`.
- Added a shared errno-after-close policy and applied it to both setters' interface-name, parse and ioctl error paths; the IRQ adapter now reuses the helper.
- GNU89/`-Werror` ASan/UBSan coverage and source-order assertions are included in the focused workflow. Exact-head regression and XY-C1 Build/TRX/artifact validation remain pending.

## 2026-12-05 — Fix interface IRQ source-contract locator

- The interface IRQ source contract initially searched for an escaped newline literal rather than the C function name. It now anchors on `get_interface_irq(const char *ifname)` and retains the errno save/close/restore ordering checks.
- GNU89/`-Werror` ASan/UBSan policy runtime passed locally. Exact-head focused regression and XY-C1 Build/TRX/artifact checks remain pending.

## 2026-12-05 — Preserve interface IRQ errno across socket cleanup

- `get_interface_irq()` did not preserve the primary `copy_ifname()` or `SIOCGIFMAP` failure across `close(sockfd)`; a close error could mask the actual interface-query failure.
- Both failure paths now save errno before cleanup and restore it afterward, with `EIO` as a defensive fallback. IRQ zero remains a successful result.
- GNU89/`-Werror` ASan/UBSan policy test passed locally; exact-head interface IRQ and XY-C1 Build/TRX/artifact checks remain pending. Hardware L4 is NOT VERIFIED.

## 2026-12-05 — Align SW-LRO declaration with propagated status

- XY-C1 Build #47550014449 exposed a real compiler error: the implementation returned `int`, but `raether.h` still declared `void`. The header now declares the status-returning helper, and the Switch CLI contract checks the public declaration alongside the definition.
- Corrected source needs fresh exact-SHA XY-C1 Build, TRX verification and artifact upload. Firmware L3 not yet verified.

## 2026-12-05 — Propagate SW-LRO LAN identity validation failures

- SW-LRO startup's setter rejected invalid addresses but had a void return type; `ei_open()` then continued. Convert it to an error-returning helper and route failures through `fail_open`. The LAN-IP ioctl now runs it against the validated temporary value before publishing the NVRAM mirror string.
- Switch CLI source contract verifies start rollback and ioctl validate/set/publish ordering. Exact-head validation pending; hardware L4 remains NOT VERIFIED.

## 2026-12-05 — Reject invalid boot LAN identity before HW-LRO ring setup

- The first parser fix made the HW-LRO address setter fail closed, but auto-learn startup ignored that void setter's failure and continued marking RX rings valid and enabling LRO. This could leave HW LRO active without a valid configured LAN destination.
- Validate the boot LAN IPv4 before relinquish wait, secondary RX-ring allocation and register writes. Force-port mode remains exempt because it uses hard-coded addresses. Switch source contract now asserts validation-before-side-effects.
- Parent main `af4be901b0568934a50c53143d59162af35b7333`; exact-head firmware L3 still pending. Hardware L4 NOT VERIFIED.

## 2026-12-05 — Fix RAETH LAN IPv4 parsing before LRO conversion

- `ra_mac.c::str_to_ip()` cast pointers to individual bytes as `unsigned long *` for `kstrtoul()`, overwriting adjacent stack memory. SW/HW LRO setters ignored parse errors and could use an invalid or uninitialized address.
- Centralized bounded decimal dotted-quad validation for ioctl, procfs and LRO conversion; parser output remains unchanged on failure and setters reject before state/register writes. Regression covers octet bounds, component framing and error paths.
- Parent main `da927fde15f13199be4dc6fd298dc8ec336baf1b`; Switch CLI and XY-C1 exact-SHA validations pending. Hardware L4 remains NOT VERIFIED.

## 2026-12-05 — Fail closed on required factory EEPROM NVRAM publication

- The initial `d9d0951ecbc4d56a4e9517a77b52a7b9abc721de` fix normalized required `regspec_code` and `secret_code` setter failures; exact EEPROM MTD #47470615579 PASS and exact XY-C1 #47470615730 completed detector, Build, TRX verification and artifact upload (L3 for that source).
- Follow-up `21a022d35ae9dfdc447995338d14da8e1d752d21` extended immediate errno normalization to all four factory MAC setters through `eeprom_nvram_set_temp_checked()`. Its initial EEPROM checker failure #47471870827 was stale checker coverage, not a C regression; exact corrected checker/MTD #47471927827 PASS on `4c8df95520ad9e610c3aebc536af3d07ab5e67b4`.
- Exact-source XY-C1 #47471870874 for product source `21a022d35ae9dfdc447995338d14da8e1d752d21` completed successfully: firmware-input detection, Build XY-C1, TRX verification and artifact upload all PASS. L3 is verified for that EEPROM source; hardware L4 remains NOT VERIFIED.

## 2026-12-05 — Preserve primary errno across firewall restore rollback

- `firewall_restore_transaction_apply()` previously called rollback and snapshot cleanup directly on invalid input, snapshot callback failure/invalid output, duplicate snapshot paths, capacity exhaustion and command/apply failure. Those secondary callbacks can overwrite `errno`, although the transaction layer already provides `firewall_restore_transaction_abort_preserving_errno()`.
- Route all apply-path aborts through the preserving helper. Set deterministic EINVAL/ENOSPC/EEXIST statuses for invalid arguments, capacity exhaustion and duplicate paths; clear errno before callbacks and map callback failures without errno to EIO. Preserve callback-provided primary errno across rollback and unlink.
- Add fault-injection tests for apply and snapshot errno precedence when rollback/cleanup callbacks overwrite errno, plus deterministic EINVAL for malformed successful snapshot output. Extend the firewall workflow source contract to require the helper calls and regression tests.
- Source fix commit: `5d9a228f172d769151965d73b24b096c8b14866c`; XY-C1 #47427259062 PASS on that exact source SHA. FULLCONENAT lifecycle #47427664214 PASS on checker-only descendant `82d63b7aabd54011570bf82475b1e304f287846d`. The descendant comparison changes only the workflow and continuity docs; no production source changed. Hardware L4 remains NOT VERIFIED.

## 2026-12-05 — Scope Ralink SKU transaction activation to the 5 GHz band

- `gen_ralink_config_2g()` calls the shared generator with `is_aband=0`. The 5 GHz block had an unbraced `if (is_aband)`: only `symlink_sku_file()` was conditional, while `sku_transaction_active = 1` ran for 2.4 GHz as well. The 2.4 GHz path then attempted to commit a zeroed/inactive transaction, received EINVAL, and returned failure after publishing its .dat file.
- Added braces around the complete 5 GHz operation and extended the Ralink source checker to parse both band gates and require each SKU selection and activation flag to remain inside the matching branch.
- The Ralink workflow already runs the checker and GNU89/ASan/UBSan publication regression; the XY-C1 path filter already includes `ralink.c`. Exact-head Ralink #47424161244 and XY-C1 #47424161206 Build/TRX/artifact passed on source SHA `b9f423797a2b76471b2415fe80c9b3ec95795673`; physical wireless hardware L4 remains NOT VERIFIED.
- Parent main SHA: `7c43a763f0d3b7f3e462497aeb87bc98b7a4be19`. Frozen backup remains `72f4f157a084f8184b9597ca5bf334b8080e5807`; hardware/router L4 NOT VERIFIED.

## 2026-12-04 — Entware bootstrap optional ash builtin compatibility

Parent main: `8d89b59eed67f1850d47391a8316c087d8d9cb8e`. Removed the optional `command -v` preflight from `trunk/user/optware/opt-opkg-upd.sh`. On firmware ash without `CONFIG_ASH_CMDCMD`, the probe aborted Entware bootstrap even when all required applets were installed. Actual checked invocations and verified-transport controls remain fail-closed.

- Added an offline real-entrypoint test with fixture /opt and CA paths, successful mountpoint stub, failing wget stub and shadowed command builtin. It asserts that wget is reached and the expected failure is logged; no network request occurs.
- Updated the static security checker to forbid command-v and pin the integration regression. Existing Process workflow path filters cover all touched files.
- DDNSTO #47386596936 and FRP #47386652580 fixture follow-ups PASS; current main's more recent service changes need exact-SHA status checks.
- Hardware/router L4 remains NOT VERIFIED.

Next: validate Entware exact-SHA Process and XY-C1 Actions, then proceed to another caller-backed fix.

## 2026-12-02 — Cross-daemon identity hardening checkpoint

- Shared process management tightened PID/start_time and executable/argv checks across daemon lifecycle paths; ZeroTier also serializes route/firewall ownership changes. Exact per-daemon commits and host Actions evidence remain in Git history and `dev_log.md`.
- Treat procfs UNKNOWN as fail-closed. XY-C1 firmware L3 and physical-router L4 require their own same-source evidence; neither follows from host tests alone.

## 2026-12-02 — Close MiniUPnP prerequisite gating and non-reentrant restart

- Production source `b8a6b34d70fe41712040b5cb928d868ab459dee0` prevents absent miniupnpd from auto-starting after WAN/firewall prerequisite failure while preserving refresh of a running daemon. It also keeps `restart_upnp()` under one process-associated fcntl lock across stop/firewall/start by using a rules-only firewall helper and the locked start primitive.
- `bde13f9e4266128dc0c1c04560878fb140af005a` removes a misleading restart-failure log attribution and source-checks the neutral message. Exact-source Actions on production SHA `bde13f9`: MiniUPnP #47012487434, Process #47012487463, WAN route #47012487405, AI docs #47012487600 and workflow-size guard #47012487432 PASS.
- Exact current-source XY-C1 #47012487464 on `bde13f9`: Build in progress; TRX/artifact pending. Firmware L3 and hardware L4 NOT VERIFIED.
- AI handoff documentation contract #47013273661 PASS on latest documentation main `256f7e6e34aea530c77a1ff8b87382990f47c177` (the prior missing-heading failure was corrected and rerun #47013159504 PASS).

## 2026-12-02 — Close JFile sync and UDB record-rollback stream-pair gaps

- Production commits `4377edb04ac30660ef054dd088c5ce9926019e80` and `19332feb1739a76e9ad0ac210c7914fa35571f43` close both FILE streams when journaled JFile durability barriers or UDB record/journal rollback operations cannot complete. Non-journal behavior is preserved.
- Added linker-fault regressions for both JFile sync entry points and direct `UDBRecord_saveWithDatum_()` rollback failure, plus source-checker and CMake wrapper contracts. Commit `32305b017ced5eeaa3dc41e6e87994707257916d` fixes only the diagnostic newline escapes.
- Exact-SHA Actions for these descendants were not exposed; no local configure/build/CTest was available. The source/test slices remain CI PENDING. XY-C1 Build/TRX/artifact and physical-router L4 are not verified on these SHAs.

## 2026-12-02 — Update remaining consumers of switch WAN-readiness status

- Production SHA `4b109ad4e0f9735a41235686ad194a3846218088` renamed `init_bridge()`'s exported status and firewall policy argument from VLAN-only `switch_vlan_status` to `switch_wan_status`, published only after VLAN setup and PHY reconciliation.
- Exact source-SHA Wireless #46934381983 and WAN DHCP #46934381980 failed at the old function signature; HTTPD security #46934381815 retained old firewall gate/argument assertions. Firewall Startup's inline policy argument was corrected by checker-only commit `cb5b1c52c001805dc638ca66816394ebc8e7429a`. This repair updates the remaining consumers without weakening the status/order contract.
- Rerun Wireless, WAN DHCP and HTTPD checks on this exact commit. XY-C1 #46934381965 was pending at last poll; no firmware L3 or physical-router L4 claim.

## 2026-12-02 — Repair PID 1 source contracts and roadmap size

- The PID 1 checker mixed whitespace-normalized call matching with raw source ordering, missing wrapped calls; ordering now uses a normalized loop view. Host policy tests passed.
- The handoff guard found an oversized roadmap (131300 UTF-8 bytes); stale run snapshots were compressed while keeping the module dashboard. Earlier exact XY-C1 artifacts passed Build/TRX upload on `fee39ff8f081722e317936b261590cf8ac056039` and `9a8aae2685c3c53b8079b61e5f82465c29774187`; physical L4 remains unverified.
- Follow-up `020d59b632ec791758adce98d3cc807fe7dff9ab`: process and handoff checks passed; mdev source-checker follow-ups are recorded in `dev_log.md` and Git history. Host-only results do not establish L3.


## 2026-12-02 — Preserve chronological PID 1 boot initialization errors

`init_main_loop()` now preserves the first nonzero boot status in operation order: clock setup, optional device nodes, then early sysctls. Previously, an optional node failure could be overwritten by a later sysctl failure. The new first-error policy has GNU89 regression coverage and PID 1 source/workflow assertions. Source/test/checker/workflow commit `c25c40deedf068de323c571fbf23ec87bf7a891b`; exact-head Actions pending. NVRAM and required device-init fatal gates, mdev retry and independent initialization remain unchanged.

## 2026-12-02 — Report detached PID 1 boot-script exec failures

- `init_router()` now checks actual exec success for the persistent user startup script and packaged `autostart.sh` through the close-on-exec pipe helper, instead of treating a successful background intermediary shell as proof that the script started.
- `execvp()` preserves the legacy shell fallback for executable text scripts without a shebang; the GNU89 helper regression covers that compatibility path. The PID 1 workflow also source-checks both boot call sites.
- Exact-head PID 1/Process/NVRAM/XY-C1 results are PENDING at commit creation. No local test, firmware L3 or hardware L4 result is claimed.

## 2026-12-02 — Treat incomplete automount mount-owner snapshots as UNKNOWN

- `mount_from_device()` now checks a retained final newline before parsing `/proc/mounts`; empty or unterminated inventories fail closed with status 3.
- Regression covers an empty mount table and an otherwise well-formed six-column record whose final newline is missing. Workflow inline source assertions were updated after the old `cat`-assignment contract caused a real CI failure.
- Exact main at handoff preparation: `20c8b3bc3b210e971dd874960f695f62bc40b74b`. CI evidence: USB run #46881909088 completed/success; Verify disk spindown fails closed when mount inventory is unavailable=success; Verify automount mount-owner inventory fails closed=success; Verify filesystem-check NVRAM reads fail closed=success; Verify whole storage caller graph, operation locks and failure propagation=success; Verify checked storage eject and firmware persistence gates=success. XY-C1 evidence: XY-C1 #46881073145 on 5d42cd6 completed/success; Build XY-C1=skipped; Verify TRX output=skipped; Run actions/upload-artifact@cf430e030ddbb5b0abf93d22962f4752f3646cd9=skipped; do not infer L3 from a skipped firmware build or a run on a different SHA.

## 2026-12-02 — Canonical removable block-device aliases in safe-eject inventory

- Safe-eject mount and raw-swap matching now share canonical `sd*` / `mmcblk*` validation; zero and leading-zero partition aliases fail closed. Regression covers both families.
- Exact USB storage, AP/router mode, HTTPD, Process inventory and NVRAM audits on `014f40f` PASS. XY-C1 Build is IN_PROGRESS; TRX/artifact are pending, so L3 is not claimed.

## 2026-12-02 — Validate automatic filesystem-check selector values

- `automount.sh` uses checked NVRAM reads when an applicable checker is present; backend read errors abort before filesystem repair or mount, while a missing key preserves legacy empty/default-on semantics. Strict validation accepts only empty, `0`, or `1`; malformed values (`2`, `-1`, `yes`, `01`) return 22 and fail closed.
- Regression covers disabled/enabled/missing/backend failure/invalid arguments and malformed selector values. Storage workflow push and pull-request path filters both include the policy and test; HTTPD static contract tracks the common preflight.
- Exact source/test chain: `ef020e0` strict parser; `b418c52` shell fixture newline correction; `99603d9` private temporary test state; `76220d1` umbrella checker marker correction. USB storage #46870809478 PASS on `76220d1` (FSCK step 47 and caller-graph/eject gate step 49); HTTPD #46870431705 and Process #46870431601 PASS on `99603d9`. XY-C1 #46870809316 skipped firmware Build/TRX/artifact; no L3 claim.
- Latest production SHA `a893a1e` adds JFile journal-position fail-closed handling; exact SkipDB #46871224267, NVRAM #46871224217, Process #46871224299 and XY-C1 #46871224292 were pending at the latest checkpoint.

## 2026-12-02 — Fail closed on existing Entware feeds and updater failures

- `opt-opkg-upd.sh` now validates existing `opkg.conf` before its installed-opkg success return. Only HTTPS and local `file:/` feeds are accepted; HTTP/FTP, malformed/unknown directives, missing/empty feeds and symlinked configs fail closed.
- `opt-start.sh` mode 2 previously skipped validation when opkg already existed and discarded updater errors. It now validates existing installs and fails startup on updater failures. The shared updater adapter closes lifecycle fd 9 and preserves the updater status.
- On `fba2756`, the updater status/descriptor test passed; USB hotplug #46861056588 passed with firmware BusyBox ash tests. Current Process #46861709557 is pending; inventory #46861709436 PASS; XY-C1 #46861709420 is building. No L3/L4 claim.

## 2026-12-02 — Bound repeated EINTR during JFile durability barriers

- `JFile_hardSyncFileDescriptor_()` previously retried `fsync()`/Apple `F_FULLFSYNC` indefinitely on repeated EINTR. Shared policy allows eight consecutive retries; the next interruption fails, and existing callers close the failed persistence stream so UDB aborts rather than claiming durability.
- Exact main `6cf878cd9397ff5111d9d52af92868dfa7bce5ea`: SkipDBv2 Configure/build and CTest 59/59 PASS, including the journal fsync fault-injection test; Scheduler Restore PASS. XY-C1 #46850284864 remains in Build with TRX/artifact pending; NVRAM audit #46850284636 is in progress.

## 2026-12-02 — Reject duplicate unindexed live physical UDB PIDs during startup

- Startup accepted valid caller-assigned unindexed physical rows, but did not reject two live rows sharing the same PID when both lacked nonzero index mappings.
- Startup now gathers only unindexed PIDs with overflow-checked allocation, sorts once and rejects duplicates; indexed PID-to-position validation and O(1) runtime lookup remain unchanged. Regressions cover duplicate PID 64 beyond index EOF and duplicate PID 1 in a released hole.
- Exact main `e54e512d5c7deb9f2cf713af18b7534f85cd9402`: SkipDBv2 build/CTest 59/59 PASS, including `udb_record_storage_test`; AI handoff, Process inventory, NVRAM, MiniUPnP and 802.1x PASS. XY-C1 #46848756486 remains in Build; TRX/artifact pending. L3/L4 not claimed.

## 2026-12-02 — Reject malformed and negative MTD numeric options

- Replaced permissive `strtoul(optarg, 0, 0)` handling for `-s/-p/-l/-o/-c` with strict base-0 parsing, complete input consumption, negative rejection and destination-width validation.
- `-s` now rejects values above INT_MAX rather than silently truncating. Added host regression for syntax and integer/size overflow boundaries; exact MTD and XY-C1 checks are pending.

## 2026-12-02 — Bound consecutive MTD writer I/O interruptions

- Shared MTD policy caps no-progress EINTR retries at eight and resets after positive I/O progress. Image-input reads retain bounded legacy EAGAIN retries; other synchronous paths retry EINTR only.
- Applied to image input, NAND dump, image verification, JFFS2 source open/read and write-all helpers. Exact-host MTD and XY-C1 verification is pending; L3/L4 are not claimed.

## 2026-12-02 — Reserve unindexed physical UDB PIDs during startup allocator reconstruction

- Startup reconciliation now reserves caller-assigned PIDs from valid low-level physical rows even when they have no index mapping: advance the PID high-water mark and remove a same-PID reusable hole. Managed indexed runtime lookups remain O(1).
- Regression covers a PID beyond index EOF and a PID occupying a released in-range hole; both paths close/reopen, allocate PID 2, reopen again, and verify the raw physical payload survives.
- Exact predecessor `85700d4`: SkipDBv2 Configure/build/CTest 59/59 PASS; MiniUPnP select/NFQUEUE/UDP and 802.1x PASS. AI handoff #46842657768 had a historical checkpoint omission, subsequently repaired.
- Exact `0c0d030`: AI handoff #46842994099 failed only because root dev_log reached 122 records; this commit archives 103 records and retains 20. No product-source or firmware validation is inferred.

## 2026-12-02 — PID-index startup reconciliation

- Added a startup-only physical-record/PID-index bijection check in `UDBRecovery.c` to reject stale or forged mappings into payloads while preserving O(1) indexed runtime access (`ed68179`).
- Exact-head tests exposed compatibility requirements: allow a truly empty index (`pid_count == 0`), avoid mutating the live record cursor during validation, and keep low-level test rows indexed when reopening a UDB.
- Source checkpoint `123dca840734a646f4a368b5548820941d1a255a`; exact-head Actions are recorded in `SESSION_HANDOFF.md`. L3 is not claimed without same-SHA Build, TRX verification, and artifact upload; L4 remains NOT VERIFIED.

## 2026-12-02 — Harden JFile and UDB free-list persistence boundaries

- `JFile_fwrite` now fails closed if a failed partial journal write cannot be flushed before rollback; `JFile_needsSync` treats `ftell` failure as dirty. Both have injected stdio failure regressions (`f6ae775`, `8e65e9f`).
- UDB public first-empty pointer writes now require an actual EMPTY physical extent; persisted offsets are revalidated against the record chain, and trusted compaction/removal writes use a private internal helper (`b6b49a7`, `31b60ba`, `c458ed2`, `145ab84`).
- Exact current SHA `145ab842`: SkipDBv2 regression/build PASS and Process inventory PASS. XY-C1 Build/TRX/artifact and NVRAM audit were still pending; L3 and L4 are not claimed.

## 2026-12-02 — Close SkipDBv2 dirty-queue OOM propagation gaps

- Added length-delimited byte-prefix APIs while preserving CString compatibility; regression covers a binary prefix ending in NUL and adjacent nonmatching keys (`fa5aed26`).
- Fixed insert/update/replace false-success after dirty-record queue allocation failure, with injected realloc-failure coverage and reopen verification (`2285629`).
- Extended the OOM regression to fresh database root creation and fixed `SkipDB_open()` to return failure whenever root loading closes UDB (`ebe1144`).
- Exact `ebe114472c5d41e67cd1cffeb68bd9f4e2e7b700` host regression: Build PASS, CTest 59/59 PASS; Process inventory, NVRAM audit and handoff contract PASS. XY-C1 Build was still running; TRX/artifact pending, so L3 is not claimed.

## 2026-12-02 — Restore AI roadmap size headroom after watchdog handoff update

- AI handoff check #46771549111 failed only because REFACTOR_ROADMAP.md grew to 132,070 bytes, above the 131,072-byte limit. Compact redundant historical P1 narratives and remove the superseded 2026-11-25 checkpoint while retaining the module dashboard and priority queue.
- Revised roadmap size: 125,348 bytes. The exact corrected AI handoff validation is triggered by this documentation commit; no L3/build claim is changed.

---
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

## 2026-11-30 — Reject empty symbolic-link targets during BusyBox archive extraction

- data_extract_all() retained a TODO for corrupted archives with a NULL symlink target. It passed the pointer to symlink(2), then formatted it with %s in the failure path, risking undefined variadic behavior.
- Reject NULL/empty targets before filesystem operations. Add GNU89 helper cases and a real empty-linkname USTAR fixture; extend Storage tests and exact XY-C1 production path coverage.

## 2026-11-30 — Bound BusyBox PAX record spans before advancing parser cursor

- process_pax_hdr() previously advanced its data pointer and subtracted the untrusted decimal record length before checking whether the record fit the remaining PAX buffer. The later unsigned-underflow check rejected the record, but the out-of-object pointer arithmetic was already undefined behavior.
- Length is now checked as nonzero and no greater than the remaining header bytes before either pointer or size changes. GNU89 boundary regression and an end-to-end malformed 4 GiB PAX-length archive followed by a valid member are added to the existing BusyBox storage workflow.

## 2026-11-30 — Include BusyBox libarchive sources in the XY-C1 firmware trigger

- Source fix SHA aa70d3224e35435e3f272a904c38e6fe9ba03036 launched the storage hotplug regression and AI handoff contract, but the XY-C1 workflow's explicit push path allowlist omitted libarchive tar production files. Therefore no exact-SHA firmware Build/TRX/artifact run was created; L3 is not claimed.
- Added the TAR parser and policy header to the firmware workflow path allowlist, plus detector tests proving both production paths require a firmware build. The workflow file itself is a build-triggering path, so this follow-up should run the full target build on its exact SHA.

## 2026-11-30 — Reject negative and unrepresentable BusyBox tar member sizes

- get_header_tar.c previously assigned getOctal(tar.size) directly to signed off_t. Its octal/base-256 parser can return unsigned representations of negative values; negative off_t lengths are overloaded by BusyBox copy helpers as absolute byte counts with write-error suppression. Convert only after checking against OFF_T_MAX, failing before extraction.
- Added a GNU89 size-conversion regression for zero, the 32-bit boundary, ULLONG_MAX, invalid limits and output preservation, plus real BusyBox tar fixtures for negative octal and base-256 headers. The storage workflow builds BusyBox, runs both checks and watches the existing recursive BusyBox path filter. Exact SHA results are pending.

## 2026-11-30 — Prevent BusyBox tar --overwrite from following symlink and hardlink leaves

- `tar --overwrite` used `ARCHIVE_O_TRUNC`, which bypassed `ARCHIVE_UNLINK_OLD` and opened existing leaves with `O_TRUNC`. A crafted archive could place a symlink before a same-name regular member and redirect a root extraction write; an existing hardlink could also share the truncated inode. `data_extract_all.c` now applies the unlink-old path to `ARCHIVE_O_TRUNC` too, then creates output with `O_EXCL`. Symlink/hardlink leaf deletion is non-following; a racing replacement is rejected.
- Regression covers symlink target contents, hardlink inode link-count/content preservation and missing paths. Exact SHA `070e6a8fe9bf35e5e4c7f60474a7fea368311c3c`: HTTPD security #46527247259, BusyBox/ash storage #46527247227, Process #46527247240, NVRAM #46527247281 and AI handoff #46527247125 all PASS. BusyBox action compiled `data_extract_all.o`.

## 2026-11-30 — Close VSFTPD upload, USB identity and HW NAT selector slices

- `bf9b5b3` / `728b79f`: descriptor-relative VSFTPD upload validation binds the opened regular file to the authorized leaf by device/inode and link count; hard-link and pathname-replacement regression is in the exact VSFTPD workflow. Follow-up retained direct regular-file/link-count gates; exact VSFTPD run #46519049451 PASS.
- `32f0b11`: SCSI/MMC hotplug names are validated before lock-name or swapoff side effects. USB storage, NVRAM, Process, HTTPD-security and fail-closed workflows passed; XY-C1 Build/TRX/artifact all PASS and artifact #15426622396 was published.
- `7d75d15`: HW NAT selector accepts only UI-defined modes 0, 1 and 2. WAN route #46521884834 and Process #46521884781 PASS; NVRAM #46521884595 was cancelled; XY-C1 #46521884630 was still building at last poll.
- `721ce2f`: rejects leading-zero SCSI/MMC device aliases. USB storage #46522107790, NVRAM #46522107892 and Process #46522107826 PASS; XY-C1 #46522108108 remains in progress at Build XY-C1.
- `4f68b9e`: process-lifecycle checker now protects the explicit MiniUPnP stop gate in `flash_firmware()`; Process run #46522609305 was in progress. No current-source L3 claim until the later production SHA has Build, TRX and artifact success.

## 2026-11-30 — Publish FRP archive extraction atomically

- FRP package extraction now stages the verified archive privately, rejects unexpected/traversal members, validates both role binaries and publishes with one same-filesystem rename. An injected mid-extraction failure leaves no visible partial package and can be retried.
- Local GNU/POSIX shell regression PASS; exact FRP workflow and same-source XY-C1 Build/TRX/artifact pending.

## 2026-11-30 — Restore AI handoff roadmap size headroom

- AI handoff docs #46301226107 failed on SHA `746a3978` because the live dashboard was 131,599 bytes (limit 131,072). Removed superseded post-matrix 2022/23 checkpoint notes; the module dashboard, priority queue, working rules and verification matrix remain, while legacy roadmap snapshots stay indexed and hash-checked.
- HTTPD source-checker ownership assertion was fixed on `3409133d`; exact HTTPD auth/security run #46301479544 PASS. Exact-head AI docs rerun pending.

## 2026-11-30 — Fix truncated HTTP discovery requests

- The networkmap HTTP probe used a 14-byte buffer although `GET / HTTP/1.1` itself is 14 bytes; its NUL terminator forced truncation before the final version digit, and the Host header was never sent. The probe now uses a checked bounded formatter and refuses partial requests before writing.
- GNU89/Werror ASan/UBSan policy coverage verifies complete request bytes, truncation handling and invalid inputs. Exact SHA `746a3978` networkmap #46301226138, Process #46301226064 and MiniUPnP #46301226134 PASS. XY-C1 #46301346243 on product SHA `d2c620c0` remained at Build; TRX/artifact pending. Router hardware interoperability remains unverified.

## 2026-11-30 — Require DHCPv6 interface-index ancillary data at socket startup

- DHCPv6 now fails startup if neither the modern nor supported legacy IPv6 packet-info socket option can be enabled. The receive path requires the ancillary interface index to accept valid Replies; the former generic helper silently ignored `setsockopt()` failures.
- Added GNU89/Werror ASan/UBSan fault-injection coverage, source-order contracts and the XY-C1 production-header path trigger. Exact-head DHCPv6 IA regression and firmware Build/TRX/artifact pending; hardware interoperability NOT VERIFIED.

## 2026-11-28 — Tighten USB storage hotplug and automount security

- Exact whole-disk eject and mdev action grammar; private automount placeholders and fsck logs; protect /media before mdev. Storage/Process/WebDAV/HTTPD/inventory L2 PASS on source `3693c17b`; exact-main XY-C1 Build/TRX/artifact pending on `e373a44`.

## 2026-11-28 — Reject SmartDNS NVRAM directive injection

- Validate base daemon tokens, numeric selectors and static upstream address/group/port before emitting generated directives; regress newline injection in the config generator.

## 2026-11-28 — Align checked NVRAM startup contracts

- Updated the optional-start NVRAM fixture and AliDDNS shared-autostart source checker for `nvram get_checked`; indexed the part-039 development-log shard using its full repository path.

## 2026-11-28 — Make DHCPv6 IA configuration publication crash-durable

- Fsync staged DHCPv6 config contents before close/rename and the containing directory after rename; propagate directory-sync errors. Regression covers success, missing/symlinked parents and injected post-rename sync failure.

## 2026-11-28 — Persist USB modem identity directory updates

- Sync the containing directory after successful modem identity metadata rename and unlink, and after metadata-directory preparation; regression covers successful, missing and symlinked parent paths.

## 2026-11-28 — Make OpenVPN file publication directory-durable

- OpenVPN credential and config publishers now fsync the containing directory after successful atomic rename, using no-follow parent-directory open. Tests cover successful, missing and symlinked parents.

## 2026-11-28 — Repair media-config directory sync CI contract

- Update the MiniDLNA/Firefly source assertion to require `O_DIRECTORY|O_NOFOLLOW`, matching the helper's strengthened no-follow parent-directory open. No production source rollback.

## 2026-11-28 — Make proxy config publications directory-durable

- MiniUPnP and IGMP proxy now fsync the containing directory after successful atomic config rename; shared barrier uses `O_DIRECTORY|O_NOFOLLOW`. Tests cover success, missing parent and symlink parent.

## 2026-11-28 — Make media-server config publication directory-durable

- MiniDLNA and Firefly now fsync the parent directory after successful atomic config rename; propagate directory-sync errors rather than claiming durable publication. Shared helper and C regressions cover successful and missing-parent sync.

## 2026-11-28 — Enable BusyBox ash command builtin for firmware lifecycle scripts

- The shared BusyBox 1.24 board config disabled `CONFIG_ASH_CMDCMD`, but Transmission, Aria2 and the shared process helper rely on `command -v`. Firmware ash reported `command: not found`, forcing fail-closed process checks to UNKNOWN despite the `stat` applet being present. Enabled `CONFIG_ASH_CMDCMD=y`; Storage CI asserts the option is enabled/not disabled and exercises `command -v stat` plus `stat -L -c` through the exact launcher PATH. Exact SHA `25b0f34`: USB storage #46081670821, Process #46081670853 and AI docs #46081670826 PASS; XY-C1 Build/TRX/artifact pending at last poll.

## 2026-11-28 — Block Aria2 storage symlink redirection

- Reject symlinked Aria2 config/download directories and config/session files before privileged file creation, secret migration or recursive permission changes; recheck directories created by the launcher. Host regression is wired into the USB storage workflow.

## 2026-11-28 — Reject symlinked Transmission storage directories

- Reject existing/dangling config, download, incomplete and watch directory symlinks before root writes or recursive permission/ownership changes; recheck created directories. Host regression covers production call sites and target preservation.

## 2026-11-28 — iperf3 fail-closed process discovery

- Replaced the pidof-only status-1/empty-output ABSENT shortcut with the shared complete-procfs tri-state scanner. Added regressions for omitted live daemons, stop postconditions, incomplete inventory refusal, and confirmed absence. Exact reruns pending after correcting the test's shell invocation.

## 2026-11-28 — Bind Shadowsocks watchdog health to executable identity

- Replaced ps/grep counts with per-role executable+argv identity; UNKNOWN fails closed.

## 2026-11-27 — Redsocks identity-bound stop signalling

- Replaced name-wide TERM/KILL with captured PID/start-time and `/proc/PID/exe` checks. Revalidate before each signal; fail closed on PID reuse and foreign same-comm processes.
- Regression covers foreign executables and PID reuse. Linux 4.4 lacks pidfd, so a check-to-signal race remains; router L4 is unverified.

## 2026-11-26 — Verify package-client absence with complete procfs inventory

- Optware teardown gates swapoff and /opt unmount on four full-command-line package-client patterns. The prior pgrep status-1/empty-output branch returned ABSENT without confirming that the procfs scan was complete.
- Shared process lifecycle now cross-checks a complete numeric procfs inventory, validates each live PID's stat and cmdline, matches NUL-separated argv, fails UNKNOWN on incomplete metadata, and re-runs pgrep for late arrivals. Exact shell regression covers false-negative pgrep, late start and incomplete cmdline.
- Exact-head Process lifecycle and XY-C1 Build/TRX/artifact checks remain required; no hardware L4 claim.

## 2026-11-25 — Adbyby memory-helper process inventory

- Process discovery reads command-line arguments before requiring an executable link, so empty/nonmatching proc entries are ABSENT non-candidates rather than UNKNOWN. Matching helper argv still requires a supported shell interpreter and, for relative invocation, verified cwd; unreadable candidate metadata remains fail-closed.
- Added empty-cmdline/no-exe regression coverage and repaired the stop-postcondition fixture boundary. Exact-head Actions and XY-C1 status are recorded in `SESSION_HANDOFF.md`.

## 2026-11-25 — AdGuardHome persistent working directory

- AdGuardHome v0.107.48 documents `-w` as the directory for filter data, query logs and other state. The launcher previously selected volatile `/tmp/AdGuardHome`, then deleted it after every successful stop; the already-created `/etc/storage/AdGuardHome` directory was unused.
- Startup now creates/validates the persistent directory, enforces owner-only mode 0700 before DNS/firewall mutation and binds process identity to the exact persistent `-w` argument. Stop retains all data across ordinary restarts.
- Regression covers mode, symlink/FIFO/type and permission failures, exact argv, and persistent sentinel retention after no-process/graceful/forced stop. Exact-head AdGuardHome/Process/XY-C1 validation pending; hardware L4 NOT VERIFIED.

## 2026-11-25 — VPN DNS replace mode

- Accept documented `vpnc_pdns=2` in PPTP/L2TP and OpenVPN callbacks; keep strict 0/1/2 validation.

---
## 2026-11-25 — Validate static and DHCPv6 WAN DNS server literals

- Static `ip6_dns1..3` slots now accept only individual IPv6 literals (empty optional slots remain valid). DHCPv6 `new_domain_name_servers` is bounded and every whitespace-delimited token is validated as an IPv6 literal; control characters and malformed tokens fail before NVRAM access/publication, preserving the last-known-good value.
- GNU89 ASan/UBSan positive and negative cases cover valid/empty lists, withdrawals, hostname/IPv4/prefix/malformed tokens, CR/LF injection and overlong values. `WAN IPv6 static DNS literal validation` #45710242187 PASS on exact source SHA `c0926c379f6f9774d4992ef550353a98a347a690`.
- Same-SHA WAN route #45710242121, WAN DHCP callback #45710242082, 6rd #45710242043, IPv6 service-type #45710241898, HTTPD #45710242155, Process #45710242116 and NVRAM #45710242112 also PASS. XY-C1 #45710242062 remained IN_PROGRESS at Build XY-C1; TRX/artifact pending.

## 2026-11-25 — VSFTPD HTTP response ordering and WAN 6RD relay-list support

- VSFTPD HTTP GET now sends 200 only after RETR completes ACL validation, descriptor-relative no-follow open, regular-file and anonymous-read checks; pre-transfer failures return HTTP 400/403/404 with an empty body. The exact source-order/error-contract regression passed VSFTPD #45707415023 on `6534ff95`; Process inventory #45707415097 passed. The workflow does not emulate a live HTTP client.
- DHCPv4 OPTION_6RD is now selected by exact option type rather than overlapping route flags, validates the RFC 5969 header and complete relay tuples before formatting, and bounds relay iteration. WAN IPv6 validates all advertised relays and selects the first for the current single-relay route/NVRAM model; GNU89 regression #45706623877 PASS on `360ccb32`.
- CA trust-store installation/startup rejects empty, non-regular and symlinked bundle paths; mocked and real-tar regressions include empty/directory/symlink entries and preserve unrelated optional-service startup. AliDDNS API transport #45705446010 PASS on `22b2a943`.
- STOU candidate lookup is limited to 128 probes and reports EAGAIN when exhausted rather than repeating the bounded scan; VSFTPD workflow #45705011734 PASS on `8522ac96`. Current XY-C1/NVRAM checks for `6534ff95` were still pending at checkpoint; no current-source L3 claim.

## 2026-11-25 — Prevent shell injection in AdGuardHome daemon config argument

- The background launch interpolated `ADG_CONFIG_FILE` into an `eval` string, causing the path to be reparsed as shell syntax. A path containing shell metacharacters could append commands to the root-launched service operation.
- Replaced eval with a direct command invocation and separately quoted config argument. The adversarial regression passes a path containing spaces, semicolon, marker command and comment delimiter; it asserts exact argv preservation and no marker creation.
- Existing AdGuardHome lifecycle/security suite and source checker are extended. Exact-head AdGuardHome/Process/NVRAM/AI/XY-C1 validation pending; MIPS/physical-router L3/L4 NOT VERIFIED.

## 2026-11-25 — Propagate DHCPv6 NoBinding re-establishment failures

- On a NoBinding Status Code during Renew/Rebind, `update_ia()` previously discarded `reestablish_ia()`'s result. That helper removes the current IA timer before preparing the replacement Request and may fail while building IA options or copying authentication data. A dropped error could leave the IA without a timer or queued Request while the client acknowledges the Reply.
- The NoBinding path now captures the status, clears stale errno before the operation, maps errno-less failure to EIO, and returns the first IA error through the existing delayed Reply retry path. Added a GNU89 policy regression and Python source-order contract.
- Local GNU89 ASan/UBSan error-normalization tests PASS; parent exact-head DHCPv6 IA workflow #45700172634 PASS. This commit's exact-head checks remain pending. MIPS/physical-router L3/L4 NOT VERIFIED.

## 2026-11-25 — Avoid 32-bit overflow in DHCPv6 IA default timer ratios

- DHCP lifetimes are unsigned 32-bit values; `0xffffffff` is reserved for infinity, leaving very large finite lifetimes valid. `update_ia()` previously computed default T2 as `duration * 4 / 5` and adjusted T1 as `t2 * 5 / 8`. Multiplication overflowed before division and could schedule premature Renew/Rebind exchanges.
- Added exact quotient/remainder helpers for 4/5 and 5/8, applied to default T2 and both T1 correction sites. No 64-bit division or rounded-up result is introduced.
- GNU89 ASan/UBSan boundary tests cover zero/small inputs, normal values, 2,000,000,000 seconds and maximum finite lifetime; the Python source checker prevents reintroduction of either overflowing expression. Focused local test PASS; exact-head Actions pending. MIPS/physical-router L3/L4 NOT VERIFIED.

## 2026-11-25 — USB modem driver unload postcondition

- Unload verifies module absence; held-reference/UNKNOWN states block driver-family and QMI/cache transitions. Delay occurs only after confirmed removal.
- GNU89 regression covers postcondition/removal accounting; exact USB workflow #45677107277 PASS on `ed0c1d9`. Latest-source L3 still requires Build/TRX/artifact; physical L4 NOT VERIFIED.

## 2026-11-25 — DHCPv6 IA lease expiry before kernel publication

- Fixed a partial-publication timeout gap: update_prefix6() previously updated per-prefix expiry only after every downstream address add succeeded. A later failure could leave earlier installed addresses without their updated expiry timer while Reply retry continued.
- Finite valid-lifetime expiry is now armed/reset before any fallible PD/NA add; infinite lifetime disarms an older finite timer; zero lifetime performs cleanup and returns before additions. GNU89 policy boundary fixture and source-order assertions added. Exact DHCPv6 IA #45647751899 and Process inventory #45647752064 PASS on cb8f014; WAN DHCP callback #45647751951 and USB storage #45647752298 PASS. AI handoff #45647751963 failed only because roadmap exceeded its 131072-byte hard limit; XY-C1 #45647751940 and NVRAM #45647752146 remain in progress.

## 2026-11-25 — WAN / DHCPv6 checkpoint

- WAN gateway parser uses strict `inet_pton(AF_INET)`; GNU89 fixture rejects ambiguous legacy forms. Focused ASan/UBSan harness PASS; exact Actions pending.
- DHCPv6 IA #45639743488 and #45641451632 PASS (`541c65d`/`5de975b`); XY-C1 #45641159900 on `98b5503` still building at last poll (TRX/artifact pending). Callback rollback #45620475975 PASS (`4180e4d`).

## Historical implementation-note retention

Detailed pre-dashboard notes through 2026-11-25 are superseded by the consolidated module/status matrix below. Their source commits and prior roadmap revisions remain in Git history; this live file keeps the current dashboard and active priorities.

---

## Whole-repository module status

- L3 VERIFIED / XY-C1 PASS: BusyBox `start-stop-daemon -x` double-reads `/proc/PID/exe` even for initial nonmatches and fails closed with `EAGAIN` if the image changes; the cmdline fallback accepts only an argv[0] whose real NUL is exactly at the requested executable-path boundary, rejecting longer prefix matches rather than manufacturing a terminator. `--name` likewise takes two `comm` samples. GNU89/`-Werror`/ASan/UBSan policy regression and production source contract PASS on exact SHA `f03e014356fb5c9ac0bce596e6a559defc5ca8ff` (start-stop-daemon #48564103136; companion BusyBox procps #48564103022). XY-C1 #48563971694 PASS for production source SHA `609dace69505c19829329da8b2ed863c31039b5d`, including Build, TRX verification and artifact #16414279354 (12,994,579 bytes, SHA-256 `c31a03c8672e2525f2f4e9601cb2517ddb184d846e6cefc71ce542e38d29e44d`). `killall` snapshots PID/start_time; `halt` pins linuxrc; `bootchartd` revalidates generations. HARDWARE L4 AUDITING REQUIRED; no physical-router test is claimed.

| SkipDBv2 / UDB persistent storage | L2 HOST VERIFIED — STARTUP PID UNIQUENESS + BOUNDED JOURNAL FSYNC | Unique unindexed caller-assigned physical PIDs are preserved; duplicate live unindexed PIDs fail startup; indexed PID lookup stays O(1). JFile hard-sync EINTR retries are bounded at eight, with failed barriers closing the stream and aborting the transaction. | Exact main `6cf878cd9397ff5111d9d52af92868dfa7bce5ea`: SkipDBv2 Regression #46850284803 PASS, CTest 59/59. XY-C1 #46850284864 still building; TRX/artifact pending. Hardware L4 NOT VERIFIED. |
- WAN route startup/teardown status aggregation includes optional post-WAN hooks, DDNS result, VPN-client start enqueue (`816146a`) and VPN-client stop enqueue (`21b5da97`); the exact `21b5da97` WAN route regression `44205041253` PASSes, and XY-C1 build for this new source change is pending.
### P1 process inventory / service lifecycle — Shared tri-state procfs/PID-generation scan now backs both pids_presence and find_pid_by_name; process-name matches are revalidated before PIDs escape.

- Scanner identity-completeness follow-up: empty `/proc/PID/cmdline` or empty argv[0] previously could be promoted to RUNNING solely on a matching short `comm`. These ambiguous records now return UNKNOWN/EPROTO; a nonmatching comm remains ABSENT. On `676158f...`, GNU89/ASan/UBSan compile and injected C regression PASS; Process inventory and AI handoff PASS. The broader Process workflow's Python source checker failed because its function boundary searched for a literal escaped newline; this follow-up repairs that checker and exact-head retesting is pending. No local compile or hardware L4 is claimed.

- LLTD RC lifecycle transaction serialization: commit 373cd143ac63dda17e187abb1d7cbb81b23ca7ea adds a dedicated RC-wide start/stop/restart lock while preserving the separate per-interface PID-publication lock. Exact XY-C1 #47145547085 on this product-source SHA passed Build XY-C1, TRX verification and artifact upload (artifact 15748221674, 12,919,559 bytes); L3 VERIFIED for this source tree. Descendants through 65f645d09e18980469c5010c5980e71e1ecbbf58 changed no firmware product inputs. Physical-router L4 remains NOT VERIFIED.

- `start_xupnpd()` now applies the same checked-copy/strict-parse gate to `xupnpd_enable_x` before interface, LAN identity, procfs or storage work. Missing/empty remains port 0 (disabled); backend/malformed values fail startup, and ports above 65535 are rejected before configuration side effects. Exact Process/XY-C1 validation pending.
- `start_udpxy()` now snapshots `udpxy_enable_x` with the checked NVRAM reader and strict integer parser before the disabled-service gate. A backend error can no longer collapse to port 0 and report an intentional no-op; missing/empty still preserves the legacy disabled default, and enabled ports above 65535 are rejected before process/config changes. The Process lifecycle integration checker pins the read/parse → disabled gate → process inventory order (ba688 baseline; exact-head Process/XY-C1 pending).
- THIS COMMIT fixes two more launcher/daemon mismatches: rstats daemonizes before allocation/PID-file publication; LLTD double-forks and calls setsid before PID publication/event loop. RC now preflights tri-state presence and verifies detached child RUNNING with bounded polls. Exact-head Process and XY-C1 pending.

- Added shared RUNNING / ABSENT / UNKNOWN process snapshots with separately reported count and PID/start_time identity; procfs and memory operations are injectable. Incomplete or failed scans discard partial PID lists and return UNKNOWN. `pids_main()` reports UNKNOWN as an error; legacy `pids()` is intentionally unchanged until all direct callers are migrated.
- Central `kill_services()` now preflights the configured service-name set before TERM, rescans before first signal, validates identities before each signal, and signals captured PIDs rather than executing name-wide `killall`. UNKNOWN/changed/timeout/failure does not report STOPPED.
- Shared process inventory has GNU89 host regressions and an exact Process workflow. MIPS build exposed a staged-header include-path error, corrected to the installed <process_inventory.h>; exact XY-C1 #43600235493 passed Build/TRX/artifact. Later inventory/EINTR work is tracked in the module status row.
- The shared PID/start_time helper covers detect_internet/detect_link/rstats/watchdog/PPPD/udhcpc/INICD/LPD; identity-bound stop gates and WAN/LAN/USB/networkmap/infosvr/Telnetd lifecycle regressions are tracked in dev_log.md.

| Module | Status | Verified bounded work | Open reliability / security work |
| Aria2 process inventory | L1 SOURCE FIXED — PID/STARTTIME/EXE + CONFIG FD7 + DOWNLOAD FD9 IDENTITY | The procfs scan revalidates PID generations, executable inode, config-root fd 7 and the service-selected download-root fd 9 before accepting or signalling a daemon; both descriptor identities are rechecked across the scan. | Added wrong/unreadable/reassigned fd 9 regressions alongside PID-reuse and BusyBox-hexdump coverage. Exact FD 9 process-identity Action pending on THIS COMMIT; target runtime and physical-router L4 NOT VERIFIED. |
| Aria2 package build ordering | L2 HOST REGRESSION PASS — FAIL-CLOSED + RECOVERABLE SOURCE PREPARATION + DESCRIPTOR-RELATIVE PATH CONFINEMENT | The package serializes `download_test → extract_test → config_test → all`; required source patches fail closed and are reapplied/verified on interrupted extraction. PinnedPath uses `openat`/`fstatat`/`renameat`/`unlinkat` relative to inherited root FDs, no-follow directory traversal and regular-file/hard-link checks. | Exact Aria2 Action #52176174030 on SHA `21bc0e6` PASS: parallel-make dependency test, configure/compile, nested output/traversal confinement, shipped MIPS/uClibc helper link-check. The FD9 process-identity fix is implemented on this main source slice; exact process-identity Actions validation is pending. No router runtime/L4. |
| USB modeswitch | L2 HOST/ACTIONS — CONFIG/ID BOUNDS + COMPLETE DESCRIPTOR PREFLIGHT + FAIL-CLOSED SCANS + SIGNAL-SAFE SIGTERM | Bounded config/message parsing and OOM guards; checked 16-bit IDs; MBIM matching requires a complete per-configuration interface inventory; incomplete descriptor scans abort before success or driver detach. SIGTERM now uses only async-signal-safe _exit(128 + signal), allowing kernel usbfs cleanup and returning failure rather than false success. | Exact-head USB GNU89/ASan/UBSan C regression and production syntax passed; the source-check step exposed an over-escaped regex in the new checker, corrected in the follow-up atomic commit. Corrected exact-head Actions rerun pending. L3 requires Build/TRX/artifact PASS on one production SHA. MIPS/router L4 NOT VERIFIED. |
| IPv6 interface and cleanup lifecycle | DISABLED-STATE CLEANUP + SIT ENDPOINT ROUTE RETRY SAFETY (HOST CI PASS; XY-C1 PENDING) | `wan6_up()` delegates disabled mode to `wan6_down()`; checked disabled sentinel is routed through WAN callbacks, static MAN launch and normal WAN startup. SIT endpoint route ownership is retained until old tunnel deletion succeeds; the regression asserts presence probe → old tunnel delete → owned route cleanup → replacement creation. | Disabled cleanup `ecb912f`; callers `a5a7caf`; SIT route preservation `e41bf05`; checker `c38b941`; callback/route check order `304643d`. IPv6 service #51434468721, WAN DHCP #51434702678 and WAN route #51434702708 PASS; native route #51430218955, 6rd #51430218949, static DNS #51430219127, DHCPv6 IA #51430219014 PASS. | XY-C1 #51434224345 on `e41bf05` IN_PROGRESS; hardware L4 NOT VERIFIED. |
|---|---|---|---|
| Dogcom 802.1X client | L2 HOST REGRESSION PASS — CLI PATH + DHCP/PPPoE CONFIG TOKEN GUARDS | CLI config/log paths are initialized and checked through `realpath()`/`strdup()`; DHCP and PPPoE readers skip blank lines and reject key-only entries before dereferencing value tokens. Focused C regression covers both parser modes. | CLI path regression #52171229394 PASS on SHA `457dbc9`. The initial parser patch #52172473604 failed on SHA `64657d7`; minimal parser hunks plus `pipefail` committed in `1bef6e1`, whose exact Dogcom workflow #52172811333 PASS: patch applies, package build/warning gate clean, invalid-path CLI cases and DHCP/PPPoE blank/whitespace/value-less parser harness all pass. Same-source 4d33 XY-C1 #52173463850 and DBDC #52173464020 still pending Build/TRX/artifact. MIPS L3 current tree and router L4 NOT VERIFIED. |
| LAN DHCP | PARTIAL / DHCPv4 MULTI-WAN + DHCPv6 + DUID FAIL-CLOSED + IPV6-ONLY/DUAL-STACK UDP PACKET-INFO + BOUNDED CALLBACK I/O + IA/PREFIX CLEANUP DRAIN + REPLY ERROR AGGREGATION | Regressions cover lease deadlines, option bounds, interface-bound renew/release, ARP-conflict identity, AP/PID ordering, DHCPv6 pktinfo scope and DUID fail-closed. Callback state-file reads/writes have an eight-consecutive-EINTR budget. IA teardown preserves cleanup-pending state, refuses IAID reuse, retries delegated-prefix removal, and now aggregates authentication-update and invalidated-IA cleanup errors so an incomplete local teardown cannot acknowledge a Reply. | DHCPv6 IA #52114707610 PASS on exact source/checker SHA `3207259f3e556cbfd9d6b027d374ebf82943a2da` (GNU89/Werror/ASan/UBSan policy regressions). XY-C1 #52114566284 on production SHA `dddea3da19b1aa046f8ad8e189af01ca8f816b6b` remains IN_PROGRESS at Build; TRX/artifact pending. LAN DNS resolver iteration also normalizes NULL to an empty string before the legacy unparenthesized `foreach` macro; its source-order contract is in `check_lan_dhcp_deconfig.py`. Exact WAN DHCP callback #52173463939 PASS on SHA `4d33c54`, including lease/deconfig/resolver regressions. XY-C1 #52173463850 and DBDC #52173464020 are pending production Build/TRX/artifact on the same SHA. Physical DHCPv6/router L4 NOT VERIFIED. |
| WAN link / gateway monitoring | L3 SOURCE SLICE VERIFIED ON `0c9c048`; CURRENT COMBINED MAIN L3 PENDING | Checked WAN IPv4/AP-client status preserve UNKNOWN/errors; WAN LED retries transient failures. IPoE APCLI wait failure restores physical WAN identity/firewall before aborting, matching PPP. The global `start_wan()` aggregate contract now checks the resulting 57 first-error sites. WAN IPv4 #47596242871, detect-link #47596242915 and AP/router checked-consumer #47596242860 PASS. | XY-C1 #47596242904 Build/TRX/artifact PASS on source `0c9c048...` (artifact `15965281526`). Current main `c688a25...` adds a separate RStats production change; its combined-tree XY-C1 #47597354052 is pending. Physical gateway-loss/router L4 NOT VERIFIED. |
| WAN DHCP / route lifecycle | MAN SNAPSHOT FAIL-CLOSED + IPTV RFC3442 ROLLBACK + SIT ENDPOINT ROUTE RETRY SAFETY (HOST CI PASS) | Failed MAN transaction invalidates gateway/address/netmask/DNS tuple; only separately checked gateway may authorize idempotent default-route cleanup, never host-/32 or DNS deletion from partial state. IPTV alone accepts exact RFC3442 `0.0.0.0` on-link default for BOUND cleanup/deconfig/rollback. SIT endpoint route record survives failed tunnel deletion. | MAN teardown #51427461795, WAN route #51427461718, WAN DHCP #51427461750 and NVRAM #51427461807 PASS on `a8b361a`; disabled IPv6 callback #51430533837 PASS; SIT checker/route #51434702708 and DHCP #51434702678 PASS on `304643d`. | No physical WAN L4/router test; combined XY-C1 #51434224345 pending. |
| WAN interface teardown / authentication | L3 XY-C1 BUILD/TRX/ARTIFACT VERIFIED — WHOLE-WAN AUTH DEFERRED UNTIL CONFIRMED IFDOWN; ROUTER L4 OPEN | `stop_wan_locked()` defers preliminary static/protocol-unknown `wan_down_internal()` Kabinet cleanup; final all-managed-interface ifdown must succeed before EAPOL or Kabinet is stopped. Public `wan_down()` and DHCP callbacks retain immediate route/lease auth cleanup. On ifdown failure both daemons remain available while teardown aborts and resumes detection. | Process lifecycle #52211535715 PASS on `56996e0`; WAN DHCP callback #52211805324 PASS on `6552606`; USB modem identity #52212107545 and DNSMasq #52212107578 PASS on `06bce7d`. Combined firmware production tree XY-C1 #52209380106 PASS on `bfa0ed5` (Build/TRX/artifact; artifact `18016406775`, 13,053,038 bytes). Later descendants changed tests/checkers/workflows/docs only. Physical-router L4 NOT VERIFIED. |
| WAN sysctl / multicast / conntrack | PARTIAL — CHECKED WAN INTERFACE + ATOMIC IGMP/MLD SNAPSHOT + FAIL-CLOSED CONNTRACK | Multicast sysctl setup obtains unit 0 `ifname` through the checked copy API and validates it before building paths. `force_igmp` and conditional `force_mld` are captured under one checked NVRAM transaction; legacy numeric ranges remain stable. Conntrack max uses checked parsing and caps its default to the board's memory-derived ceiling. | WAN route / network sysctl #47437007724 and Process #47437007708 PASS on exact main `3452751e4980df743736c22f5533c09ba04f7352`; NVRAM boundary audit #47436364559 PASS on `fbdb94a`. XY-C1 #47436364582 on `fbdb94a` is at Build #43; TRX/artifact pending. Hardware L4 NOT VERIFIED. |
| PPPoE-MWAN / multi-WAN policy routing | PARTIAL — MULTI-WAN SELECTOR PREFLIGHT + FINAL-SERIALIZED PPP TOKEN GUARD (QUOTE/SEPARATOR REGRESSIONS PASS) | Missing `/sys/class/net/pppN` remains a normal reconvergence event; live-interface ifconfig failures preserve status and peer reconciliation continues. Custom PPP text is serialized first, then scanned with PPPD 2.4.7 token boundaries: quote only at word start, close-quote ends word, and `key=value` remains blocked. | On exact source SHA `6652aac33d0a48981c09771b34a3e8a59de5a7cc`, WAN route #46704265224, VPN #46704265127, HTTPD #46704265119 and Process inventory #46704265091 PASS. Process umbrella #46704265452 and NVRAM #46704265102 in progress; XY-C1 #46704265107 at dependency installation. Require same-source Build/TRX/artifact for L3; hardware L4 open. |
| USB modem metadata node identity | L3 VERIFIED — SHARED NO-FOLLOW READER INTEGRATION | USB WDM/TTY identity discovery uses the bounded descriptor-relative metadata reader rather than duplicate stdio parsing; only ENOENT is skippable, unsafe/malformed metadata is UNKNOWN, and manual selection remains pinned. Host fixture covers unknown keys, symlink/hard-link/FIFO, owner/mode, size and EINTR bounds. | USB #46697595606, WAN #46697595475, Process inventory #46697595159, Process umbrella #46697595296, NVRAM #46697595208, AI #46697595217, repaired HTTPD #46698186224 and XY-C1 #46697595444 Build/TRX/artifact PASS on source \`66acf84a3035812be001469ae00a4689887365f5\`. Physical device L4 not verified. |
| Ralink wireless config / SKU publication | L3 VERIFIED — COUNTRY DEFAULT COMPENSATING ROLLBACK + FACTORY IDENTITY SETTER ERRORS + TXBF ERASED-CALIBRATION GATE | The .dat file and SKU link are published as a paired same-directory transaction; country defaults are applied only for confirmed absent/empty keys and attempted RT/WL SETs are compensated in reverse order on failure. MAC, regulatory, WPS and firmware identity publications propagate setter errors. The 5 GHz TXBF gate now performs one exact 14-byte read at board-specific `OFFSET_TXBF_PARA`; it matches MT76x2's seven phase words, rejects incomplete/erased calibration and propagates checked `wl_txbf_en` publication errors. | EEPROM/MTD #47504373483 PASS on checker SHA `3ef8dbeced6d4a5f69c8974b6b00d2d07bc83d9c`; exact XY-C1 #47503732466 Build/TRX/artifact SUCCESS on production source `485199fa4243d4853876f1862a0c1cc10ac68595`. MIPS firmware/TRX L3 verified for the TXBF production change. Physical RT3352/MT76x2 hardware L4 NOT VERIFIED. |
| DNSMasq DHCP/DNS service | PARTIAL — CHECKED NVRAM + ATOMIC CONFIG/HOST/RESOLVER + FAILED-START ROLLBACK + PRIMARY-ERRNO/LOCK HARDENING | Startup retains host/ARP snapshots until dnsmasq is positively RUNNING. On launch failure, restore only after complete ABSENT inventory; otherwise retain matched files and recovery links. Start/restart rollback failures are now reported separately without replacing the primary operation status; lock-release and rollback logging preserve errno.  Static DHCP host publication verifies each `/etc` parent with `lstat`, owner/mode checks and symlink rejection before staging.| DNSMasq regression #47339711857 PASS on exact source `8269a7b`; XY-C1 #47339711903 Build/TRX/artifact PASS on the same earlier source. Later Ralink source changes at `97da89c` still require exact-head XY-C1 #47341734184 completion. | DHCP hardware L4 unverified. |
| SmartDNS resolver / managed DNSMasq integration | L3 VERIFIED — PROCFS FALSE-NEGATIVE FIX | If pidof returns 1/empty, consult shared procfs tri-state; incomplete/unreadable inventories stay UNKNOWN, while a complete no-match scan is ABSENT. | Process #46509647242 and DNSMasq #46509646986 PASS on checker/docs descendant `cb0fd2f`; XY-C1 #46509315446 Build/TRX/artifact PASS on production helper SHA `aa3b133` (artifact `15421639088`, 12,876,727 bytes). | Target MIPS firmware/TRX L3 verified for `aa3b133`; physical router L4 remains NOT VERIFIED. |
| Shadowsocks lifecycle / proxy firewall cleanup | L2 HOST REGRESSION PASS — TPROXY RULE/ROUTE/IPSET CLEANUP FAIL-CLOSED | TPROXY fwmark rule, local route and ten SS-owned ipset removals are verified against live kernel state; already-absent is idempotent, persistent delete/query errors propagate before empty include publication. | Exact Shadowsocks Action #52176334986 on SHA `cfb474c` PASS: shell syntax, full injected startup cleanup regression, DNSMasq cleanup, bounded process lifecycle, lock serialization, adblock publication and shutdown/ROMFS checks. Router runtime and physical L4 NOT VERIFIED. |
| ZeroTier add-on lifecycle | L2 VERIFIED — PLANET SNAPSHOT DIGEST FENCE | PID/argv identity remains fail-closed; planet import verifies the private stage MD5 against the captured upload before publication and rechecks source identity/content. | Exact-head lifecycle suite + source contracts #48007624639 PASS on `0913efb`; MIPS runtime and router L4 NOT VERIFIED. |
| AdGuardHome add-on / config and lifecycle | L2 SOURCE FIXED — POST-SCAN PID/ARGV REVALIDATION + STOP TRANSACTION ROLLBACK | Full procfs inventories revalidate PID generation, executable, exact NUL-delimited argv and owner UID before publishing RUNNING identities. Stop now checks the redirect selector and tri-state process inventory before touching DNS/firewall state; if TERM/KILL cannot be confirmed, it restores the pinned DNSMasq upstream and firewall policy. | Added UNKNOWN-preflight no-side-effect regressions and restoration assertions for post-TERM UNKNOWN, wait failure and SIGKILL-resistant daemon. Exact-head config-security and process-identity Actions pending; BusyBox target runtime and physical-router L4 NOT VERIFIED. |
| AliyunDrive WebDAV add-on lifecycle | L2 ACTIONS VERIFIED — POST-SCAN PID/UID/EXE + NONZERO STARTTIME GENERATION | Procfs and pidof identities are pinned to nonzero field-22 starttime, UID and executable inode; malformed/zero generations remain UNKNOWN before TERM/KILL. | Exact product SHA `6a6ec051...` AliyunDrive WebDAV workflow #51888829968 PASS. MIPS runtime and physical-router L4 NOT VERIFIED. |
| AliDDNS dynamic DNS / AliDNS API | L2 ACTIONS VERIFIED — PROCFS PID EXTRACTION + GROUP IDENTITY REVALIDATION | Stop snapshots PID/start_time members and revalidates before TERM/KILL; `/stat` is stripped before PID extraction. | Exact product SHA `6a6ec051...` AliDDNS workflow #51888829539 PASS. BusyBox/MIPS runtime and L4 NOT VERIFIED. |
| DNS Forwarder add-on lifecycle | L2 HOST/ACTIONS VERIFIED — RESTART ERROR PROPAGATION | Exact-executable inventory pins PID:start_time tokens across full scans; restart preserves the exact stop status instead of flattening failures. | Corrected fixture; exact #753e650 DNS lifecycle #48255884671 and Process #48255884612 PASS. XY-C1 #48255884790 Build remains pending; BusyBox/MIPS runtime and router L4 NOT VERIFIED. |
| Ralink IAPP daemon | L3 VERIFIED — TCP FD 0 CLEANUP + SIGNAL-SAFE SHUTDOWN + STARTUP MAC-FAILURE DESCRIPTOR CLEANUP | Process stop is bound to executable identity/start time; TCP frames use absolute deadlines and bounded SIGUSR2 pipe records. `select` validates fd bounds, datagrams reject truncation, and event logging uses monotonic time with bounded append/error propagation. Startup releases every acquired socket and raw-driver pipe descriptor if wireless MAC discovery fails. | On product SHA `46500bf82774dc6c9fe1c9bcbe30f3f0727995a0`, signal-safety #47651174833, IAPP lifecycle #47651174791, Process inventory #47651174767, AI #47651174775 and XY-C1 #47651174784 all PASS. XY-C1 Build, TRX verification and artifact upload passed; current main retains identical IAPP source/checker/workflow blobs. Physical roaming L4 NOT VERIFIED. |
| NFS server / export ACL / nfsd lifecycle | L3 VERIFIED — FAIL-CLOSED IPv4/IPv6 CLIENT ACL + ATOMIC EXPORT/START/RELOAD | IPv4 ACL requires a valid unicast address and contiguous mask. IPv6 ACLs accept the configured LAN prefix lengths and reject unspecified, loopback, multicast, IPv4-mapped and deprecated IPv4-compatible `::/96` addresses so embedded IPv4 endpoints cannot be widened into broad IPv6 prefixes. Export generation uses checked LAN/VPN snapshots, mounted-storage inventory and atomic publication; incomplete or unsafe state fails closed. | NFS start/reload #47040152414 PASS on `e485c34248c9b5d35cffe6f45bc4a624164558d0` (GNU89/`-Werror` IPv4/IPv6 policy compile and execution, lifecycle checks and sanitizer-backed wait regression); NFS path contract #47040874238 PASS on `11e9c6c89b8d84aa206e0531e0f46a95b1ef84cd`. XY-C1 #47040727386 on the source-equivalent tree `37845ef252721770416ad72d5d6acd4abd740fd4` passed Build/TRX/artifact (ID `15688249960`, 12,911,174 bytes). Router NFS runtime and physical L4 NOT VERIFIED. |
| USB / storage / hotplug / filesystem | PARTIAL — MTD/JFFS2 BOUNDS; SAFE-EJECT MOUNT/SWAP INVENTORY; SNAPSHOT-AWARE FIRMWARE ROLLBACK | MTD/JFFS2 I/O is bounded and fail-closed; UNKNOWN inventories deny eject. Firmware-abort restore replays only pre-eject active devices through normal mdev ADD handlers; its snapshot is captured under the same operation lock as mdev/eject and transferred only after verified eject. `stop_ftpsamba` remains guarded for `USE_STORAGE`-off builds. | Storage hotplug #52114566410 PASS on production SHA `dddea3da19b1aa046f8ad8e189af01ca8f816b6b`; NVRAM transaction audit #52114566305 and Process inventory #52114566322 also PASS on that SHA. XY-C1 #52114566284 for the same production tree remains at Build; TRX/artifact pending. Router L4 NOT VERIFIED. |
| Firewall / NAT / Netfilter | PARTIAL — CORE SNAPSHOT/ROLLBACK + PRIVATE RULE/HOOK STAGING + BOUNDED HOOK-SOURCE OPEN EINTR (HOST REGRESSIONS PASS; XY-C1 PENDING) | Core restore snapshots changed tables, rolls back in reverse order, retains recovery files on rollback/cleanup failure, and disables forwarding when rollback is incomplete. Private hook staging now uses bounded EINTR retries for source open/read/write; failed staging is removed and fails the enclosing transaction. A review of rule-builder open failures confirmed that the enclosing sticky transaction failure gate prevents a zero builder return from committing an incomplete ruleset. | Firewall Startup #47507096173 PASS on exact SHA `ea290b0f90474cba53c8fb9167feb5c93cf56065`, including core-restore fault injection and the hook-open regression; HTTPD #47507096180 PASS on the same SHA, including add-on hook staging. XY-C1 #47507243051 on `a6baa5813e4d0962b786bdbdd88b1690d4188af8` is still at Build; TRX/artifact pending. Physical L4 NOT VERIFIED. |
| GPIO buttons / front-panel input | L2 BUTTON-DAEMON + TIMING + WAN/USB/CUSTOM-ACTION STATUS PROPAGATION VERIFIED ON `987a8d614a624485b82ff1306faeb8e6811ed273`; CURRENT XY-C1 L3 PENDING | Button daemon survival and 700–799 ms/800 ms timing remain covered. WAN toggle now distinguishes a valid empty optional MAN `ifname` (reconnect) from checked NVRAM backend errors (fail closed); WAN disconnect/reconnect/toggle, shutdown, USB safe removal and custom user-script actions capture and log nonzero results. GPIO exact-head #48734484820 PASS, process inventory #48734484785 PASS, HTTPD #48734484960 PASS, wireless #48734484847 PASS, AP/router #48734484906 PASS, NVRAM audit #48734484796 PASS. XY-C1 #48734484822 is IN_PROGRESS on this exact production SHA: Build pending/in progress; TRX verification and artifact upload pending. | Do not claim current L3 until Build, TRX verification and artifact upload all PASS on this exact source SHA. Physical GPIO/MIPS-uClibc/router L4 remains NOT VERIFIED. |
| Wireless / Wi-Fi drivers | PARTIAL — CHECKED RADIO/MODE/WDS/802.1X/GUEST; ALL-VIF TARGET/DISPLAY | Main/guest/APCLI/WDS0–3 and MLME display use checked state and fail closed. | Latest Wireless #47693984313 + XY-C1 #47693984348 PASS on exact workflow/source 2c33. DBDC mirror follow-up source `9d1ebd691300d2998371d7169b1b6c2e38af3439`: run #51337091842 passed JCG-Q10Pro/MT7915 Build+TRX+artifact (artifact #17665196519, 18,468,714 bytes) and JCG-836PRO/MT7615 Build+TRX+artifact (artifact #17664272648, 21,587,252 bytes); DBDC L3 verified for those two board variants. Hardware L4 open. |
| Wireless 802.1X boot/shutdown and firmware update | SOURCE FIXED — KEEP AUTH UNTIL INTERFACES DOWN | Boot rollback/PID 1 shutdown stop VIFs before per-band 802.1X; firmware prep preserves EAPOL/Kabinet/802.1X because WAN/AP interfaces remain up until `mtd_write -r` reboots. | Boot rollback #52207026123 PASS; firmware auth-preserve source `b5bb50ef`; Process lifecycle checker updated in THIS COMMIT, exact run pending. WAN route-status deferred-auth assertion repaired in `22fbc0fb`; DBDC/XY-C1 pending; L4 unverified. |
| iNIC MII health monitor | L2 SOURCE FIX + EXACT iNIC POLICY PASS; XY-C1 HEADER TRIGGER FIXED | MII recovery checked-reads radio state/mode before force-off; unknown state defers recovery. Guest AP restart checked-reads enable/date/weekdays/weekend/clock. Shared policy validates schedule fields and evaluates overnight carry-over with the previous day's window class, preventing Sunday-daytime→Monday and Friday-daytime→Saturday false positives. GNU89 regressions cover valid Fri→Sat/Sat→Sun/Sun→Mon carry and both rejected false positives. Exact iNIC #46281050502 PASS. XY-C1 path filter now covers `wireless_guest_schedule_policy.h` with a detector test. | Exact-head XY-C1 Build/TRX/artifact pending; RT3352 hardware L4 NOT VERIFIED. |
| ASUS infosvr discovery daemon | P1 — UDP FRAME BOUNDS + READ-ONLY OPCODE DISPATCH + TRANSACTION CORRELATION + BOUNDED LIFECYCLE; RC RESTART STOP-ERRNO ISOLATION FOLLOW-UP (CURRENT L2 PENDING; HISTORICAL L3 ONLY) | `open_socket4()` rejects descriptors outside `[0, FD_SETSIZE)`; receive uses bounded `MSG_TRUNC` datagrams and EINTR retries; sends reject NULL/zero/oversized frames; dispatcher uses aligned local headers, whitelists GETINFO/GETINFO_MANU and echoes the request `Info` transaction id. PID publication/read/EOF retry budgets remain bounded and daemon failure preserves errno. The RC restart path now clears errno before stopping infosvr so a stale config/readiness errno cannot be attributed to the stop result. | Historical production source SHA `90c5159` exact XY-C1 #46477370694 Build/TRX/artifact PASS (artifact `15406412430`, 12,876,018 bytes). Corrected GNU89 packet-policy test and source contract on `0014f12`; exact infosvr workflow #46478006970 PASS. The new RC stop-errno follow-up requires exact-head L2 checks and same-SHA XY-C1 for current L3. MIPS/uClibc runtime, live broadcast discovery and physical L4 remain unverified. |
| Shared service wait policy | PARTIAL / BOUNDED EINTR WAIT + FAIL-CLOSED NANOSLEEP + WAITFOR FD_SETSIZE GUARD (PROCESS/AI PASS; XY-C1 PENDING) | `service_wait_seconds_with()` and `service_wait_timespec_with()` preserve unslept time after EINTR and cap consecutive interruptions at eight. The timespec adapter maps errno-less failures and invalid positive return values to EIO. `waitfor()` rejects descriptors outside `[0, FD_SETSIZE)` before `FD_SET`; GNU89/Werror/ASan/UBSan regressions are wired into Process lifecycle. | Shared waitfor exact-head Process #46566913337 and AI handoff #46566912969 PASS on `1595ec5eca0e2253c52d58e6e766d146c4a865d2`. Descendant XY-C1 #46567476963 on `805c5e7032eb3a4b4351b2700e08d862c62e51b8` was still building; target scheduler/signal timing and physical-router L4 remain unverified. |
| UDPXY stream relay and recorder | L3 VERIFIED — FD 0 PRESENCE + BOUNDED HTTP REQUEST BUFFER TERMINATION | Descriptor 0 is accepted consistently; `read_command()` reserves a terminator byte beyond the 2048-byte payload and explicitly NUL-terminates received data before diagnostics. GNU89/Werror/ASan/UBSan and source contract pass. | UDPXY host/source #46681521777, AI docs #46681522746, and production XY-C1 #46680927680 Build/TRX/artifact PASS on source `cd228372b84c18b3ac50a2e3f5bdff9a67b1f32c`; physical multicast L4 unverified. |
| Shared POSIX file-lock helper | L2 VERIFIED / REENTRY ERRNO CORRECTION IN CURRENT SLICE | A process-local path registry rejects recursive reentry before open; the refusal now sets deterministic `EDEADLK` instead of leaking stale caller errno. `F_SETLKW` remains interprocess authority; forked children reset inherited registry descriptors. | Combined POSIX/SysV GNU89/ASan/UBSan regression #46474889827 PASS on predecessor `ab25db`; 128 stale-errno reentries, fd counts, stale PID and fork exclusion pass. New exact-head rerun pending. |
| Shared process inventory /proc scanner | L2 HOST/ACTIONS VERIFIED / FINAL PID-GENERATION CHECK AFTER FINAL CMDLINE | Scanner re-reads `/proc/PID/stat` after the last cmdline observation and rejects PID reuse even when comm/argv bytes match, returning UNKNOWN/EAGAIN. | Deterministic same-comm/same-argv PID-reuse regression and C compile passed on 4fdd; source-order checker anchor corrected in d7; exact Process regression #47579751126 PASS. Firmware L3 and hardware L4 separate. |
| Networkmap daemon, signal lifecycle, snapshots, UDP peers and PID ownership | L3 VERIFIED — ARP/IBOX/NBNS ALIGNMENT + DNSMASQ LEASE O_NOFOLLOW/NONBLOCK + RFC 3021 /31 PEER SCAN + COMPLETE BOUNDED LEASE-ROW PARSING | Packet buffers remain aligned; dnsmasq lease files are opened without following symlinks and as regular files only. Complete lease rows are read within a fixed buffer; overlong rows are drained/skipped, following-row boundaries are preserved, and scan-width-truncated fields are rejected. The full scan explicitly probes the opposite endpoint on RFC 3021 /31 LANs; ordinary subnet and /32 behavior is unchanged. | Exact Networkmap signal/lifecycle workflow #46690143777 and NVRAM audit #46690143794 PASS on `3039157fa8972b480400eddc46863f357b5f9501`. Exact XY-C1 #46690143852 passed Build, TRX verification and artifact upload; artifact `XY-C1-firmware-3039157fa8972b480400eddc46863f357b5f9501` size 12,890,790 bytes. L3 VERIFIED; router L4 NOT VERIFIED. |
| HTTPD authentication / CGI / WAN status / storage uploads | L2 ACTIONS VERIFIED — HTTPS LISTENER COLLISION FIX + FAILED-START ROLLBACK | RC avoids the bundled daemon's equal-port HTTPS disable: when HTTP=443, collision fallback is 8443. Existing shared-/tmp lease, NAT output, script lifetime and bounded failed-start rollback controls remain. | Product SHA `6a6ec051...`; exact descendant HTTPD lifecycle #51889126297 and HTTPD auth/security #51889126272 PASS. XY-C1 #51888829893 still pending on product SHA; no L3/L4 claim. |
| miniupnpd / UPnP IGD / NAT-PMP | SERIALIZED LIFECYCLE + STRICT PID + ATOMIC PID/CONFIG + FIREWALL COMPENSATION + PCP RESPONSE PORT | Stable lock; no-follow owned PID/config; checked NVRAM; netfilter partial-failure compensation; peer cleanup by source port; redirect metadata after firewall success; strict timeout parse and saturating time_t. PCP MAP NAT response retains selected external port after collision scanning instead of overwriting it with internal port. | PCP port fix `29989b6`; GNU89 ASan/UBSan regression covers collision/no-collision/replacement/PREFER_FAILURE. Exact final-head config #51433529519 and nft callback #51433529620 PASS; HTTPD #51433529616 PASS. | Combined XY-C1 #51434224345 pending; no hardware L4 performed. |
| NVRAM / persistence / startup | PARTIAL / DEVICE PERMISSIONS + SHARED LOCK + KERNEL SNAPSHOT + SECRET ERASURE + MTD ERROR PROPAGATION | PID 1 enforces root-owned 0600 device access; profile restore is serialized. Kernel GET validates and snapshots userspace pointers under bounded revalidation; CLI save/restore/show wipes secret buffers, and `set`/`settmp` share a wiped ABI workspace. MTD save/backup preserve first-error status, including failure to remove a verified plaintext archive. | MTD retry/source checks #46344413835 and backup cleanup regression #46345174714 passed on their recorded SHAs. Exact later USB caller-graph rerun and fresh same-source XY-C1 Build/TRX/artifact remain required; pointer-returning `nvram_get()` lifetime/global atomicity are out of scope. |
| RStats / bandwidth statistics / history | L2 HOST/ACTIONS VERIFIED — CHECKED WISP CLASSIFICATION; CURRENT XY-C1 L3 PENDING | JSON publication remains atomic; checked selectors, transactional `/proc/net/dev` snapshots, bounded speed-ring and ifindex-epoch baselines remain covered. WISP history now uses checked classification; UNKNOWN skips only history mutation while the speed sample advances. Recovery clears the error latch. | Exact RStats #47597354074 PASS on source `c688a25...`, including GNU89/ASan/UBSan policy and lifecycle-lock tests. XY-C1 #47597354052 on the same SHA: detector PASS, Build in progress, TRX/artifact pending. Prior L3 at `1f751222...` does not include this new WISP change. Physical MIPS/uClibc runtime and L4 unverified. |
| PID-1 wireless radio notifications and radio CLI | PARTIAL — WRITE-ERROR READBACK + CHECKED GPIO RADIO STATE | Manual radio/guest reconcile follows checked readback and preserves setter errno; GPIO path fails closed. | Wireless #47693984313 + XY-C1 #47693984348 PASS on 2c33; hardware L4 open. |
| Switch / PHY / MDIO / link state | L3 VERIFIED / FE/GE ANALOG, EPHY, IOCTL + STRICT 0/1 POWER SELECTORS | FE/GE analog and EPHY use checked I/O, bounded waits, fallback and cleanup; MTK PHY power UAPI selectors reject non-boolean aliases before MDIO; MT7628 page CLI input matches register 31's 3-bit field. | Switch CLI/ASan/UBSan #46676526436, AI docs #46676526301 and exact XY-C1 #46676527195 PASS on production SHA `55af6af7805a0876ebb3a19f56cdbcb70d21e9ec`, including Build/TRX/artifact. Hardware L4 unverified. |
| Samba share service / accounts | L2 VERIFIED — DESCRIPTOR-PINNED ACL READ + EXACT PROTOCOL ALLOWLIST + TRANSACTIONAL CONFIG/PASSDB | Checked NVRAM, identity, credentials, selectors and staged smb.conf publication remain fail-closed. `get_permission()` pins the removable-volume directory FD and reads ACL metadata descriptor-relatively with no-follow semantics; missing ACL remains no explicit grant, while other read errors abort publication. Shared `cifs`/`ftp`/`dms` protocol allowlist is validated before volume or ACL lookup. | Exact-head libdisk workflow #47760686229 PASS (GNU89 sanitizer regression, disk I/O reader regression, API/source cleanup contract); AI handoff #47760686218 PASS. Exact XY-C1 #47760686414 on production SHA `cab29d67...` is pending Build/TRX/artifact. SMB/WINS hardware behavior and physical-router L4 remain NOT VERIFIED. |
| VPN server / PPTP / L2TP / OpenVPN | L2 VERIFIED — OPENVPN CSR IDENTITY FENCE + ATOMIC TLS-KEY PUBLISH; PPP WILDCARD AND CCD DEFAULT RESERVED-NAME GUARDS ADDED | CSR signing rechecks caller request identity before publication and unlink. TLS Auth/TLS-Crypt v2 keys publish atomically; PPP rejects the all-peer CHAP wildcard `*`; OpenVPN rejects `DEFAULT`, the reserved client-config-dir fallback filename, before creating per-client CCD entries. | OpenVPN Actions #47943429362 PASS on validation SHA `9514dc8bf8f8811c70db9bbc7794efc5a4cf72ef`; current XY-C1 #47945571375 awaits Build/TRX/artifact on product source `7ee4dfc75a0c9850df8aa5c63393255f16247a70`. | Target BusyBox/ash runtime, MIPS/uClibc runtime and physical-router L4 remain unverified. |
| SoftEtherVPN | FIXED - CONFIG ISOLATION | daemon starts stage only own config; vpncmd stages none. | Exact fake-binary CI pending; L3/L4 unverified. |
| VPN client / PPTP / L2TP / OpenVPN | L3 VERIFIED — CROSS-PROTOCOL OPENVPN OWNER PREFLIGHT | VCL1 route intents remain atomically persisted in private `/tmp/vpnc/route.lease`; authenticated callbacks apply/remove exact routes under the shared lifecycle lock. The start gate checks independent OpenVPN client PID identity regardless of selected PPTP/L2TP/OpenVPN profile before replaying PPP route state. RUNNING is an idempotent no-op, UNKNOWN blocks destructive replay/startup, and only all-ABSENT ownership permits a new client. Regression covers cross-protocol RUNNING/UNKNOWN/ABSENT outcomes. | VPN lifecycle #47501462355 PASS on main ancestor `8ddc4238895de3d2dab94832446c15ec8f1eb84f` (34 steps). Exact product-source XY-C1 #47501281765 PASS on `04d93cbcc2ea12c4560c0f51843da0aee09657ab`: Build, TRX verification and artifact upload PASS (artifact #15924893281, 12,939,294 bytes). The test tree includes this production change. Router runtime/L4 NOT VERIFIED. |
| DDNSTO lifecycle | L3 VERIFIED — POST-PIDOF PID/STARTTIME/UID/EXE + EXEC TRANSITION REVALIDATION | After full pidof enumeration, revalidate PID generation, UID and executable inode; `execve()` transitions during the metadata window fail closed without signalling. Stable-PID/starttime/UID executable-inode replacement is covered by a deterministic regression. | Production source `60d7d13e31eedf2a1fa4c4a308bf2f72b749b340`; exact lifecycle #48260177231 and Process inventory #48260177245 PASS on test descendant `10d3833abde74925734764f267f21cff34cbe71d`. XY-C1 #48259889154 Build/TRX/artifact PASS on exact production SHA; artifact #16263476267 (12,979,123 bytes). BusyBox live runtime and physical-router L4 NOT VERIFIED. |
| xTun tunnel lifecycle | L3 VERIFIED — OPTIONAL DNS ROUTE STARTUP GUARD | An empty optional `DNS` value now skips DNS-specific route discovery/addition while preserving the required tunnel default route, matching teardown semantics and avoiding an invalid empty route destination. | Exact production/test SHA `378994b853edcff3849180670ea6f80ef6eb3d31`; xTun lifecycle #48783642699 and Process inventory #48783642455 PASS; XY-C1 #48783642659 Build/TRX/artifact all SUCCESS. Non-expired artifact #16523736436 (`XY-C1-firmware-378994b853edcff3849180670ea6f80ef6eb3d31`, 13,001,543 bytes). Firmware CI L3 VERIFIED for this exact SHA; physical-router L4 NOT VERIFIED. |
| PID 1 notifications / firmware update | P1 / STATUS PROPAGATION + MINIUPNPD STOP GATE + FIRST-ERROR PRESERVATION | Firmware update checks MiniUPnPd stop before persistence/MTD and preserves the first errno. Abort paths restore watchdog/GPIO/SkipDBv2 and the prior detect_wan gateway monitor through tri-state inventory/readiness. | Source 04b4c0b contains detect_wan restore; XY-C1 #47048323254 completed successfully. Earlier GPIO/SkipDB regressions #47044550919/#47044551419 passed; hardware flash L4 unverified. |
| Legacy RC wrappers (scutclient / mentohust) | L2 VERIFIED — PRIVATE ATOMIC MENTOHUST CONFIG + LF/CR INJECTION REJECTION PASS ON `4f54d9f0b861091c884459bd178ab4b966439719`; XY-C1 L3 PENDING | PID-file wrappers use shared tri-state lifecycle helpers. MentoHUST configuration generation now uses umask 077, fixed literal key/value serialization, mode-0600 same-directory temporary files, atomic rename, current-UID ownership validation and symlink/directory refusal; reused regular configs are restricted before launch. Exact-head legacy wrapper `44415470631`, AI handoff docs `44415470654`, process inventory `44415470822` and process lifecycle fail-closed regression `44415470569` all SUCCESS on production source SHA `4f54d9f`. | XY-C1 run `44415470536` on that exact SHA was still IN_PROGRESS at last poll; no L3 claim until Build, TRX and artifact succeed. BusyBox target runtime and physical-router L4 remain NOT VERIFIED. |
| ttyd web terminal service | L3 VERIFIED — TRI-STATE LIFECYCLE + DETACHED-CHILD START ROLLBACK | Shared helper tri-state RUNNING/ABSENT/UNKNOWN gates duplicate starts and stop/restart. After detached launch, failed readiness triggers `pl_stop_named ttyd 3 2`; UNKNOWN is never signalled, RUNNING is stopped with a fresh ABSENT postcondition, and cleanup status is logged separately while the original readiness error is preserved. | Process lifecycle umbrella #46688427649 PASS on descendant test SHA `d8f9c95e78c9e0ef712fc7489c354864a79423e9`. Production-source XY-C1 #46686358116 PASS on exact source SHA `7638c3e328c91c106e0aeb945b69a3c7f3b36910`, including Build, TRX verification and artifact upload (12,890,676 bytes). L3 VERIFIED; BusyBox/MIPS live terminal behavior and physical L4 unverified. |
| BusyBox archive extraction | L2 — NOFOLLOW FD PINNING | `openat(O_DIRECTORY|O_NOFOLLOW)` pins parents; mutations use FDs. TAR/PAX checks; race tests cover parent swaps. | `d3dc0f3`/`8c2dc32`/`0847e38`; tar #47953250629, MTD #47953667500, HTTPD #47954040301 PASS; no L3/L4. |
| BusyBox telnetd remote terminal | DETACHED-CHILD STARTUP POSTCONDITION HOST/ACTIONS VERIFIED ON `989409e` / `b00ff` | BusyBox `telnetd_main()` daemonizes before bind/listen when not started with `-F`; RC `start_telnetd()` now applies a one-second initial wait and four RUNNING/ABSENT/UNKNOWN process-inventory probes. Only RUNNING succeeds; UNKNOWN fails closed with scan errno; missing child times out; launcher status is preserved. Process integration checker verifies daemonize-before-bind and launch→wait→inventory ordering; exact-head Process run `44165568972` passed after the checker marker repair. | XY-C1 `44164998281` for product-source `989409e` was still IN_PROGRESS; target BusyBox/MIPS behavior and physical L4 remain unverified. |
| Redsocks proxy service | PARTIAL — TRI-STATE STOP/RESTART, DETACHED READINESS, PRIVATE COUNTRY-ZONE STAGING AND ATOMIC IPSET SWAP | `func_iptables()` now stages a private replacement `hash:net` set and imports every row before touching the active set; existing set replacement uses an atomic swap and failed import preserves active redirects. Country-zone download stages are unique/private, reject empty/failed output and publish only by atomic rename. | Exact-head Redsocks lifecycle #47184861717 PASS after fixing the `set -u` ipset test-double argv. BusyBox runtime and router L4 remain unverified. |
| FRP reverse-proxy add-on | HISTORICAL L3 / TARGET-RUNTIME STAGING + PID-GENERATION SNAPSHOT FIX (THIS SLICE) | Checksum-pinned v0.60.0 acquisition, atomic archive extraction, process identity, lifecycle lock, boot, private credentials and rollback remain covered. Disabled target CONFIG_MKTEMP is avoided with bounded exclusive mode-0700 mkdir stages. Executable, argv and EUID reads are now bracketed by matching shared procfs start-time snapshots so PID reuse cannot mix metadata generations. | Earlier FRP #46467615360 and XY-C1 #46466701169 validated only source `efd37cde...`; this PID-generation follow-up requires exact-head FRP regression and same-source XY-C1 Build/TRX/artifact. Target BusyBox/MIPS/uClibc runtime and physical-router L4 remain unverified. |
| Adbyby add-on / dnsmasq hosts policy | PRIOR L3 VERIFIED ON `53b46c9`; CURRENT COMPLETE-PROCFS SOURCE L3 PENDING | Five-input publication remains transactional with private staging and rollback. Process discovery treats pidof as an incomplete hint on both status 0 and 1, takes two complete procfs snapshots, validates executable/start-time identity, and fails closed on incomplete metadata. | XY-C1 `51619818876` passed Build/TRX/artifact on `53b46c9` (artifact `17783360487`, 13,012,488 bytes, digest `a28635357e1111169cefebf9436eb4def54270c411ee2082e4e3d31136a02e47`). Newer source `0483f18` plus THIS COMMIT requires exact-head Adbyby/Process/XY-C1 validation; the Adbyby run `51622291529` failed only at a stale fake-procfs ABSENT fixture, corrected here. BusyBox runtime and physical-router L4 NOT VERIFIED. |
| Shadowsocks proxy / add-on lifecycle | L3 VERIFIED — PRIVATE CONFIG STAGING; CMDLINE-EMPTY UNKNOWN FOLLOW-UP | Existing tri-state process inventory, DNS preflight, RC-locked DNSMasq and private staging remain. Script/role argv preflight now rejects empty cmdline and empty argv[0] as UNKNOWN before NUL-to-LF conversion; embedded LF remains rejected. | Prior MIPS L3 Build/TRX/artifact evidence for d205e1e...; 3c8c67 initial guard's exact-head all-NUL test exposed doubled escape sequences; corrected literal NUL escapes and strict source-checker assertion queued for CI. Hardware L4 NOT VERIFIED. |
| FTP service / vsftpd | L2 VERIFIED — TRI-STATE STOP/FIREWALL GATE + EXACT-HOST REGRESSIONS | Upload checks remain descriptor-relative and inode-revalidated; ptrace cleanup bounds EINTR and reaps children. Startup/stop/restart firewall and UPnP refresh paths require verified process-state transitions. New stop postcondition re-samples process inventory: only confirmed ABSENT permits broad reconciliation; RUNNING returns EBUSY, UNKNOWN preserves scan errno (or EIO), and invalid states fail closed. | Production fix `fe7a6a58`; exact VSFTPD #47517014253 PASS. Checker synchronization `b042ede5` and `21fe6e5d`; exact USB modem #47517125869, Firewall Startup #47517125875, Process lifecycle #47517125874, WAN route #47517125854, WAN DHCP callback #47517125879 and USB storage #47517207769 PASS. Current-main XY-C1 #47517207787 is HOST-ONLY: detector PASS, firmware Build/TRX/artifact SKIPPED; L3 NOT VERIFIED. | Hardware FTP/UPnP L4 unverified. |
| Dropbear SSH daemon / host-key persistence | L2 HOST/ACTIONS VERIFIED — PID GENERATION + REPLACED EXECUTABLE INODE IDENTITY | Host-key rotation/recovery preserves existing keys on failed publication. Process control verifies exact `comm`, executable identity and stable `/proc/PID/stat` start time; during binary replacement it recognizes only the exact configured executable path with procfs ` (deleted)` suffix. | Exact Dropbear #47546430667, Process inventory #47546430677, process fail-closed umbrella #47546430744 and AI #47546430617 PASS on source SHA `2ff3adcca8314a05df01da7fe15b247358c00843`. XY-C1 #47546430710 remained at Build; TRX/artifact pending. Hardware L4 NOT VERIFIED. |
| SSH daemon RC lifecycle serialization | FIXED — NOT VERIFIED / BOUNDED FAILED-START ROLLBACK GRACE ADDED | Public RC start/stop/restart serialize inventory, launch/stop, readiness and firewall reconciliation under `/tmp/.sshd.lifecycle.lock`. A failed detached Dropbear/OpenSSH startup now uses the shared three-interval grace rollback while retaining the lifecycle lock; late RUNNING children are stopped through the existing process-identity path, UNKNOWN never becomes ABSENT, and the primary startup errno is preserved. | `services.c` plus `scripts/check_sshd_start_rollback.py` updated in THIS COMMIT. The Process workflow already compiles the shared detached-daemon rollback regression on `services.c` changes. Exact-main SSHD/Process/HTTPD/GPIO/XY-C1 checks are pending. Historical L3 evidence at `8113d6c9a76251ec22d92d17dc49d2f0fcb64091` applies only to that older source SHA; the new source has not yet been revalidated at L3. Hardware L4 NOT VERIFIED. |
| Cron scheduler / BusyBox crond | PARTIAL — DETACHED READINESS + TRI-STATE DUPLICATE-START PREFLIGHT L1/L2 VERIFIED | Detached-child readiness uses RUNNING/ABSENT/UNKNOWN inventory: only RUNNING satisfies startup, ABSENT gets bounded retries, UNKNOWN aborts. `start_crond()` performs a full process-inventory preflight before `_eval()`: RUNNING is a logged idempotent no-op, UNKNOWN blocks launch, and only ABSENT starts the scheduler. GNU89 policy regression covers ABSENT/RUNNING/UNKNOWN/invalid-state; Process umbrella `44419048581` and AI docs `44419048640` PASS on exact main `b26b59b2`; dedicated crond lifecycle `44417198647` and inventory `44417198657` also passed. | XY run `44418643024` passed host tests but skipped Build/TRX/artifact because its head changed no firmware inputs. A production-source-triggered XY-C1 Build/TRX/artifact is still required for L3; scheduled-job execution and physical L4 remain NOT VERIFIED. |
| Init / PID 1 / service supervision | L3 VERIFIED THROUGH EXACT PRODUCTION SHA 21809c1a0d6c2b72981c3a9200c17fa7bbb76a9b (#52462359324 Build/TRX/artifact PASS); NEW OPTWARE RETRY-ALARM SOURCE CHANGE PENDING SAME-SHA L3 | PID1 keeps asynchronous recovery-console supervision race-free by masking SIGCHLD only when an installed handler can reap before PID publication; no-handler mode registers the child before normal-context global WNOHANG draining, and mask-restore failure keeps the tracked PID under global polling. The normal deferred Optware startup path now rearms its earliest-deadline-preserving five-second result poll on RUNNING/UNKNOWN, exponential backoff, worker-stop failure, protected-listener denial, and every relaunch attempt; worker SIGALRM is only the fast completion hint. | Exact production SHA 21809c1a0d6c2b72981c3a9200c17fa7bbb76a9b: XY-C1 #52462359324 PASS with Build XY-C1, TRX verification and artifact upload; PID1 mdev #52462359431 PASS. PID1 emergency shutdown #52463019059, AI docs #52463019098, HTTPD #52463019085 and 802.1x #52463019071 PASS on b69f8322623c0ecb47d934504c5253205d761abc. New Optware source must pass same-SHA XY-C1 before its L3 is verified. | Physical-router L4 NOT VERIFIED. |
| Watchdog scheduled wireless radio/guest state | L3 VERIFIED — CHECKED RADIO/GUEST READS, TRI-STATE NOTIFICATION CACHE, STRICT RELOAD MARKER | Radio/guest NVRAM and clock errors preserve prior cache state; guest read failures never create ON notifications. Reload marker uses checked integer API and accepts only 0/1 before invalidating cached state. | Exact production SHA ea68cca2d211c0edba5694b0312503c51e1b0f56: watchdog #46770973809, NVRAM #46770973896, Process #46770973909, Process umbrella #46770973901, DNSMasq #46770973752, HTTPD auth #46770973808, AI #46770973827 and XY-C1 #46770973779 all PASS; Build/TRX/upload PASS, artifact #15552522689 (12,894,447 bytes). Physical-router L4 unverified. |
| Watchdog singleton lock / privilege boundary | L2 HOST/ACTIONS VERIFIED — ROOT-OWNED LOCK IN STICKY TMPFS BEFORE COLDPLUG | The lock is created exclusively as mode 0600 in PID 1's sticky mode-1777 /tmp tmpfs before mdev can launch hotplug workers. The daemon retains O_NOFOLLOW, root-owner, regular-file, single-link, restrictive-mode and nonblocking flock checks. Non-sticky /var/run placement (including a child directory) was rejected as replaceable. | Exact production SHA `e7508d81dded9677065e7b2e1b95ca409ce9a7cb`: Watchdog #46998827473, PID 1 mdev #46998827546, Process lifecycle #46998827435, USB storage #46998827549, Process inventory #46998827543, NVRAM #46998827385 all PASS. XY-C1 #46998827581 remains at Build; TRX/artifact pending, so firmware L3 is NOT VERIFIED. Physical-router L4 NOT VERIFIED. |
| CPU watchdog module hot-restart notification | L3 VERIFIED — TRI-STATE SYSFS POSTCONDITION + CHECKED `watchdog_cpu` NVRAM + START/RESTART RESULT PROPAGATION | `RCN_RESTART_WDG` distinguishes module state 1=loaded, 0=absent, negative errno=UNKNOWN; restart and boot startup preserve probe errors. The checked NVRAM selector fails closed before start/stop. `start_services_once()` includes startup status in first-error aggregation and the notification dispatcher merges restart status. | Watchdog signal lifecycle #47041216501 PASS on `0231381ce7c0e4c3869dcac1a5b89df05e4598b5`. XY-C1 #47040727386 passed the RC watchdog module restart postcondition regression, Build, TRX verification and artifact upload on the same production-source tree (artifact `15688249960`, 12,911,174 bytes). Router sysfs/module runtime and physical-router L4 remain NOT VERIFIED. |
| Watchdog startup readiness / wait-error propagation | FIX IMPLEMENTED — EXACT-SHA ACTIONS PENDING | `watchdog_start_probe_wait()` restores the checked `service_wait_seconds()` failure errno after syslog; both initial and retry callers capture the primary cause before rollback or further diagnostics. A dedicated Python source contract verifies both call paths and the post-log restoration. | The fix and checker are included in this main slice; inspect exact-head watchdog, Process inventory/lifecycle, AI handoff and XY-C1 push Actions. L3 requires Build/TRX/artifact PASS on one SHA; physical-router L4 NOT VERIFIED. |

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

1. **P0 — Exact-SHA CI gate.** For every source or validation commit, inspect the workflows attached to that exact `head_sha` and diagnose failures from job logs. A green checker-only descendant does not validate a different production source SHA. Firmware L3 requires Build XY-C1, TRX verification and artifact upload to all complete successfully on one exact production SHA; physical-router L4 is separate.

2. **P1 — Continue RC/PID 1 startup-result propagation.** Trace boot-to-service call paths, status aggregation, optional/fatal prerequisites, checked NVRAM, cleanup and retries; preserve first-error semantics. Treat `setsid()` failure as fatal; tolerate EPERM only when `init_router_session_identity_matches()` confirms PID 1 owns both process group and session. PID-file ENOENT is not proof of absence: `process_pidfile_read_identity()` completes procfs inventory and returns UNKNOWN/EAGAIN if the daemon still matches. PID 1 preserves bounded WNOHANG polling when no console exists, a console child is outstanding, or wait-mask setup failed; when an interactive console is available, the loop must retain the console-shell reap/restart path rather than unconditionally breaking before it. Keep PID 1 signal-mask and child-reap failures fail-closed. detect_link reset/front-LED notifications now share ENOENT-only readiness wait/retry; exact signal workflow #52184556077 PASS on `2c19a48594b174989cf9e5bf02dbf822c28e88ef`, and the process-lifecycle wrapper/source contract passed on current main `d564c6583c5dae338eced795ac5d431aaaa3b58b` (#52184874391). Continue with distinct caller-backed defects.

3. **P1 — Continue service lifecycle and rollback review.** Preserve tri-state discovery, PID/start-time identity checks, serialized start/stop and first errno. Reopen closed slices only with new reproducible evidence.

4. **P1 — Network, wireless and router-state consistency.** Keep checked configuration snapshots through WAN, wireless, firewall and bridge transitions. Read failures must not become disabled/absent/empty state; reject unsafe selectors before side effects and preserve primary errors.

5. **P2 — Privileged storage/configuration.** FRP, paired-config, OpenVPN, ZeroTier, NFS state-table and exports publication now have alias/race guards with host regression coverage. Continue on distinct unsafe-path, partial-write, durability and rollback defects.

6. **Verification discipline.** Keep the whole-repository module matrix above this queue as the status source of truth. Do not carry forward historical run states as current evidence; link claims to the exact SHA and run. L4 remains NOT VERIFIED until an actual router test is recorded.

## Working rules

- Trace complete caller/callee paths, state changes, error returns and cleanup before editing.
- Prefer focused GNU89 host policy tests plus semantic source contracts; avoid brittle symbol-only checks.
- Every path-filtered workflow watches production files, helper, tests and workflow for push and pull_request.
- Actions evidence is valid only for the exact head SHA. Inspect logs for failures.
- Let root dev_log.md accumulate from 20 to 119 newest-first records. When the next entry would make 120, archive the oldest 100 complete records verbatim and retain the newest 20; use 384 KiB as an earlier batch-rotation target and 512 KiB as the hard limit.
- Keep handoff/roadmap live and single-copy; update only for material changes. Preserve legacy archives/indexes and hashes; use Git history, never routine snapshots.
- Run scripts/check_ai_handoff_docs.py when a local checkout is available, then inspect the documentation workflow on the exact pushed SHA. Do not create a follow-up docs-only commit solely to write completed CI results into the files.

- Completed P1 validation integration — IPTV proxy altnet: strict IPv4 octets, CIDR range 0–32, rejection of octal/broadcast aliases, and empty-only legacy 0/0 default are source-checked. Existing NVRAM snapshot and atomic IGMP config regressions plus the source contract now run in `wan-dhcp-callback-stability.yml`; exact-head Actions pending. Hardware L4 NOT VERIFIED.
- Completed P1 — PPP callback generation state: stable fcntl sidecar lock, callback-generation fencing and same-directory staged/fsync/close/rename publication are implemented. Added a GNU89/Werror/ASan/UBSan runtime step for the existing state-file fixture; WAN DHCP callback #45779441563 executed it and printed `PPP callback stable lock and atomic generation-state publication: PASS`, while AI handoff #45779441622 also PASS on exact SHA `7f94feaabb326b9cdc2fa0294d045d6a7de07560`. Production source baseline `a18496e1b8e5ca06a705f7268d19fdab278873dc` has XY-C1 Build/TRX/artifact PASS; physical L4 remains NOT VERIFIED.
## Verification matrix

| p910nd USB print server | L3 VERIFIED / BIDIRECTIONAL SIGPIPE + BOUNDED EINTR + STRICT TIMEOUT + INETD FAILURE STATUS PROPAGATION | Peer disconnect no longer kills `-b`; idle timeout stops new reads but drains accepted printer-bound bytes unless output fails. Stream I/O, select, accept and singleton-lock waits bound consecutive EINTR retries. `-t` requires a complete positive decimal not exceeding INT_MAX. Inetd `one_job()` propagates lock, stream and printer-close errors as nonzero status; real TCP-inetd coverage rejects a planted lock symlink, accepts `/dev/null`, and rejects `/dev/full`. | p910nd #46570059611 and AI #46570059588 PASS on validation head `3eae6290c822413cdd42ef277e134cf160bd63b0`; exact-source XY-C1 #46569724153 PASS including Build, TRX and artifact upload. Physical printer/hotplug L4 unverified. |
| USB printer daemons (u2ec / LPRng lpd) | L3 VERIFIED — GENERATION-AWARE QUEUE OWNER + STRICT LEGACY PID PARSING | U2EC accepts fd 0, uses POSIX discovery callbacks and no-follow spool descriptors. LPRng job and per-destination scheduling, queue restart cleanup, done-job retention and completion reset share fail-closed PID/start_time ownership checks. Bare/malformed generation records and malformed legacy SERVER fields remain UNKNOWN; only ESRCH proves disappearance; legacy SERVER parsing accepts decimal digits only. | Product SHA `20926c9`: LPRng lock/errno #48434791057 PASS; corrected SIGCHLD #48434967629 PASS; process inventory #48434791175 PASS; HTTPD #48434791099 and exact checker follow-up #48434967535 PASS; NVRAM #48434791025 PASS. XY-C1 #48434791046 Build, TRX verification and artifact upload all PASS on the same SHA; artifact #16350215915. L3 VERIFIED. Printer hardware/physical-router L4 NOT VERIFIED. |
| wsdd2 WSD / HTTP request and response reliability | PARTIAL / BOUNDED HTTP, LLMNR, XML AND BOOT-INFO; XML ESCAPING; TCP SEND-ALL; ASYNC-SIGNAL-SAFE HANDLER, HOSTNAME BOUNDARY AND BOUNDED SIGNAL WAKEUP | HTTP framing/body reads are bounded; LLMNR validates bounded questions and length-prefixed unicast TCP; SOAP RelatesTo/metadata are escaped; Action/MessageID use a bounded lexical scanner. Boot-info parsing avoids signed-char ctype UB for UTF-8 bytes and now safely ignores empty lines when its optional continuation pointer is NULL. | WSDD2 host regressions #46434971534, #46435759380 and corrected #46437431373 passed; Process/AI checks passed. Production-source XY-C1 runs #46434971554, #46435759629 and #46436662119 all passed Build, TRX and artifact. Fixture/docs-only #46437431751 skipped target build. MIPS/uClibc runtime and physical L4 remain unverified. |
| Level | Evidence | Limits |
|---|---|---|
| L1 source review | PASS for AliyunDrive lifecycle/argv redaction and QEMU-verified v1.2.1 env interface; upstream source audit identified token-file mode dependence and token-bearing INFO logging. This commit adds private workdir/token modes, owner/symlink/hardlink checks, umask 077 and INFO suppression. | Static review cannot prove target filesystem/procfs behavior or conceal env from privileged root. |
| L2 host / Actions | L2 CLOSED — FRP WATCHDOG, BOOT SELECTION, CRON, DISABLED-BOTH CLEANUP, PRIVATE STAGING, BOUNDED STOP, LAUNCH SERIALIZATION | FRP #43399797821 and AI #43399798215 PASS on 7787210e670b74184d0326f1e8e68efa9063c65c. Docs SHA 252f328f48b8e4ee6bf8b9bfdc18ab8bd574311f: AI #43400944647, AliyunDrive #43400944593, AliDDNS #43400944683, AdGuardHome #43400944684, infosvr #43400945908 PASS. | Broad killall, complete readiness and paired-config rollback remain open; no MIPS/L4 claim. |
| L3 MIPS/uClibc production objects / firmware/TRX | VERIFIED on `760ecfa9d1ff115e62b2df45afb9fda398229ba6`: XY-C1 run [43831778029] passed Build XY-C1, TRX verification and artifact upload. | This proves the early `init_router()` source slice at this SHA; THIS COMMIT changes `services.c` and requires fresh target build. No L4 router behavior is implied. |
| L4 router/physical hardware | NOT VERIFIED. | Requires target-device boot and subsystem-specific runtime checks. |
