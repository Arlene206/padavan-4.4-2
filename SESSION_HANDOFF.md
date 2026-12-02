# Current handoff — 2026-12-02

## Current repository state

- Main head at this handoff commit's parent: 5a44929ce4288bc3919e962bc5d68ad7301fd5f4. Always fetch main before creating the next tree; concurrent commits have appeared frequently.
- Frozen backup backup/pre-plugin-overhaul-2026-11-14: 72f4f157a084f8184b9597ca5bf334b8080e5807; read-only, never update or merge.
- MTD writer protections: image-read hard errors fail closed and are not padded/written; absolute partition and relative bad-block seeks are checked; erase failure is propagated; partition rollover tail write and close are checked; exported mtd_write_buffer loops short writes and propagates failures; explicit CMD_UNLOCK propagates MEMUNLOCK and close failures. Automatic unlock before erase/write remains best effort because the actual erase/write operation has separate status checks.
- JFFS2 command dispatch now checks mtd_write_jffs2() return. JFFS2 file append distinguishes clean EOF from hard read error, checks source stat/open/close, propagates add_file() failures from both append/replace callers, checks output MTD close, and checks the append output seek. The remaining JFFS2 pad/erase/write helpers need a separate audit; do not claim all JFFS2 I/O is fixed.
- MTD storage shell guards still include bounded decompression, complete-partition erased-state detection before save-barrier release, private staged extraction, required regular non-symlink start_script.sh, and symlink/non-regular save-lock rejection.
- rc.c::write_storage_to_mtd() gates firmware updates on save result; startup crontab persistence failures aggregate while crond activation continues; shutdown persistence is teardown-gated. Hash checkpoint publication remains after successful mtd_write.
- PR #1 is closed/unmerged; do not port. Its CA trust-store bootstrap and OpenSSL 3 EVP_MAC HMAC changes already exist on main.

## Exact-head Actions at parent 5a44929ce4288bc3919e962bc5d68ad7301fd5f4

XY-C1 Firmware Validation #46805185992: in_progress/pending; NVRAM transaction boundary audit #46805186053: in_progress/pending; Process inventory and lifecycle fail-closed regression #46805186115: in_progress/pending; 802.1x event-loop signal and descriptor safety #46805186157: completed/success; Process lifecycle inventory - 5a44929ce4288bc3919e962bc5d68ad7301fd5f4 #46805186184: completed/success; MTD storage load/save/backup failure and integrity regressions #46805186099: completed/success; MiniUPnP NFQUEUE SSDP packet framing regression #46805186186: completed/success; AI handoff documentation contract #46805186215: completed/success; GitHub Actions Workflow File Size Guard #46805186258: completed/success; MiniUPnP select descriptor bounds regression #46805186145: completed/success; MiniUPnP UDP datagram receive framing regression #46805186237: completed/success

Earlier verified checkpoints: MTD image-read #46801731108 PASS; MTD seek #46802348358 PASS; MTD checker repair #46802902253 PASS; MTD buffer-write #46803243840 PASS. Unlock commit c31fa4501f7602be830160b19cb1150c686c429e had its GNU89 unlock regression step pass but its Python source checker failed on an escaped-newline function selector; main subsequently corrected the selector. No MIPS/uClibc target build, completed XY-C1 Build/TRX/artifact or router L4 validation is claimed unless listed above and actually concluded success.

## Recent main history (at fetch time)

5a44929ce4288bc3919e962bc5d68ad7301fd5f4 Propagate JFFS2 MTD output failures
37ef23d25b0b5fd851b35a017ccb105100574d5a Propagate JFFS2 append failures to CLI
e1ec49fcf7dde6d3ce44a4a8a4e34270ed8e93f5 Fix MTD unlock checker source selector
c31fa4501f7602be830160b19cb1150c686c429e Propagate explicit MTD unlock failures
9393fb0d72d4647ffc5e6d806256b93b3114b07c Propagate MTD buffer write failures
f7855df06f9f0d8d94f0063c8dd47136a63b1ce2 test(mtd): correct erase contract checker and CI path filters
49049fa25ab884e07f5d216a50263abe255e1d0f Fix MTD source checker function boundaries
3717946110f39c3c121dd66abecac34eb401eacd Propagate MTD partition rollover errors

## Next session first task

- Continue JFFS2 internal output-path audit only: check pad/pad_jffs2/prep_eraseblock for mtd_erase_block, write and lseek failures; propagate these through mtd_write_jffs2 without continuing after partial flash output. Add callback-based failure tests. Do not repeat source-read, append-caller or output-seek fixes already completed.
- After JFFS2 output path is sound, inspect remaining target-specific post-write hooks for documented, actionable failure returns.

## Cross-session execution mandate

- One logical issue per complete atomic tree/commit. Update main once with force:false and exact expected SHA; never force push. Always re-fetch main before writes and rebase/reconcile on concurrent updates.
- Continue independent work while Actions are pending; fix failures using exact logs. Record exact SHAs, host tests, Actions conclusions and next task before handing off. Do not ask the user what to do next or repeat completed audits.

## Closed slice — Require full-sync durability for UDB's two-file transaction marker

- Production commit `8500272920b6fed7fc27cd856a2313f22e1123a2` replaces the journaling-only UDB gate with `UDB_transactionPersistenceEnabled_()`, requiring both index and records streams to be openable, journaled and `fullSync`-enabled. The early guard runs before commit-marker or data/log stream opens.
- The lifecycle test covers disabling `fullSync` independently on index and records before open, then independently downgrading either stream mid-transaction. A rejected commit must close cleanly; after restoring the setting and reopening, the pre-existing durable record remains and the uncommitted record is absent.
- The generic checker correction at `48f6a207a641296f9e8084838f36542476262a63` follows the first checker-only failure on `8500272`; exact generic run #46796922844 passed.
- Exact `cf9ab7b` results: Schedule Restore #46797312826 PASS (build + 59/59 CTest), Generic SkipDBv2 #46797312831 PASS, Process inventory #46797312825 PASS, NVRAM boundary #46797312839 PASS. XY-C1 host/integration workflow #46797312872 succeeded; firmware Build/TRX/artifact stages were skipped because no production inputs changed. No new firmware image or hardware L4 claim.
- The follow-up review of `start_lan()` confirmed the AP hostname publication failure is retried by `prepare_dns_dhcpd()` through `update_hosts_ap()`; no duplicate patch was made.

## Closed slice — NFS startup mount revalidation

- Production change `7de46354c1081bbac302b4ab4ee588c23c9bffa5` revalidates reserved nfsd/rpc_pipefs mount tuples before startup state setup and before truncating etab, rmtab and xtab; conflicting or unreadable inventory aborts before the next destructive write.
- The regression injects an unexpected rpc_pipefs mount after initial preflight. Xtrace confirmed the guard detects the conflict and exits before truncation; the newline sentinel fixture and workflow checker binding were corrected.
- Exact NFS lifecycle #46575912680 and AI handoff #46575912726 passed on descendant `71d81d1e703dc97a94eabfa23a9d1658c1d10c6c`. XY-C1 #46574625239 on the NFS production source SHA passed Build, TRX verification and artifact upload. No router hardware L4 claim.

## Closed slice — FRP daemon effective-UID identity

- `trunk/user/frp/frp.sh:frp_process_matches()` now checks the `Uid:` row in `/proc/<pid>/status` after exact executable and NUL-delimited argv validation, validates all four numeric UID fields, and requires effective UID 0. A non-root lookalike is a definite mismatch; missing/unreadable/malformed metadata while the proc directory exists remains UNKNOWN and blocks signals.
- Regression fixtures cover non-root exact-argv impostors, missing status metadata, and no-signal behavior.
- On exact descendant SHA `06f05488fba4c02565909d2532a0be2a55e74d65`: FRP lifecycle #46579807247 PASS, Process inventory #46579807355 PASS, AI handoff #46579807012 PASS, and XY-C1 #46579807194 PASS including Build, TRX and artifact upload. No physical-router L4 claim.

## Closed slice — Make WireGuard resolver teardown match exact DNS tokens

- The AWK filter now initializes per-record `drop=0`, removes a nameserver only when its second field exactly equals one of the configured addresses, and removes configured domains token-by-token from a multi-domain `search` line. Overlapping resolver addresses and unrelated domains remain intact.
- Exact descendant `f1078370f657fa5c662a40fbde413780759677be`: WireGuard host #46591456744 PASS; Process inventory #46591456778, AI handoff #46591456739 and XY-C1 #46591456775 were IN_PROGRESS at last poll. Follow-up exact-head results are required before calling this fully verified.

## Closed slice — Remove WireGuard route data from eval execution

- `ip_ro_add()` now validates `-4`/`-6` and destination, then invokes `ip "$@"` with distinct route destination/gateway/device/metric/table arguments. Its route token cannot be reparsed as shell syntax.
- Exact SHA `6ad762c9304c5f9b94cc1334746617f9fd5152d0`: WireGuard host #46592274846 PASS, Process #46592274819 PASS, AI handoff #46592274760 PASS, MiniUPnP select/NFQUEUE/UDP and 802.1X PASS; XY-C1 #46592274941 remained IN_PROGRESS.

## Closed slice — WireGuard parser and direct-command argument regressions

- The parser fixtures now reset process globals between every independent config, and the direct privileged address/MTU assertions seed their own `INTERFACE=wg0` state.
- Exact SHA `9ef6507b5abe114594e058b62fbd1259197fd510`: WireGuard #46593818937 PASS (all syntax, private-config, resolver and parser/argv regressions); Process inventory #46593819144 PASS; AI handoff #46593818861 PASS; MiniUPnP select/NFQUEUE/UDP #46593819082/#46593818926/#46593818888 PASS; 802.1X #46593818844 PASS.
- These were host checks on a test-only descendant; no new XY-C1 or hardware L4 result is inferred. The inherited firmware run #46592976891 on production-source SHA `7524c4303311a02c139a585859d0f36caec23552` was still IN_PROGRESS at last observation.

## Closed slice — DHCPv6 receive cleanup pointer initialization

- `client6_recv()` now initializes the peer-name cleanup pointer to `NULL` before malformed-option paths can jump to the shared `fail:` cleanup. The follow-up Python checker selects the final of two valid `free(a);` sites using `.rindex()`.
- Exact successor SHA `5330e733ed3c41fd58cd765910c14242368cfdee`: DHCPv6 IA publication/delegated-prefix retry #46594582449 PASS; MiniUPnP select/NFQUEUE/UDP #46594582404/#46594582570/#46594582524 PASS; 802.1x #46594582528 PASS; AI handoff #46594582494 PASS. The earlier #46594307336 on parent `427edd82` was a checker-only FAIL; the corrected run on `5330e733` is green.
- XY-C1 #46594307289 is still IN_PROGRESS on production source SHA `427edd82b54ef04fa091864272539a6b6224e9d9`; all host checks and pre-build validation steps had passed, with Build running and TRX/artifact pending at last observation. Verify its final outcome separately; it is not a build of the checker-only descendant.

## Closed slice — DHCPv6 receive cleanup pointer initialization

- client6_recv() now initializes the peer-name cleanup pointer to NULL before malformed-option paths can jump to the shared fail: cleanup. The follow-up Python checker selects the final of two valid free(a); sites using .rindex().
- Exact successor SHA 5330e733ed3c41fd58cd765910c14242368cfdee: DHCPv6 IA publication/delegated-prefix retry #46594582449 PASS; MiniUPnP select/NFQUEUE/UDP #46594582404/#46594582570/#46594582524 PASS; 802.1x #46594582528 PASS; AI handoff #46594582494 PASS.
- XY-C1 #46594307289 on production source SHA 427edd82b54ef04fa091864272539a6b6224e9d9 later completed successfully; exact jobs reported Build, TRX verification and artifact upload success. This is the inherited product-source build, not a build of later checker/test-only commits.

## Closed slice — Switch VLAN fail-closed policy implementation and source-checker alignment

- Production `switch_config_vlan()` now uses `rc_bridge_vlan_topology_apply()`: WAN PHY quiesce first, ordered per-rule writes, bridge-mode transition only after every rule succeeds. `init_bridge()` aggregates switch-only VLAN/bridge/base/storm/link failures and leaves WAN quiesced on incomplete setup; runtime VLAN failure retries WAN quiesce and skips PVID-triggered WAN restart.
- Host regression source SHA `edb1adf75ebea71679d18c77e7f24b6aa90df61c`: bridge/VLAN GNU89/Werror/ASan/UBSan test PASS; WAN DHCP callback #46596106985 PASS; Process inventory #46596106956, AI handoff #46596106845, MiniUPnP select/NFQUEUE/UDP #46596106911/#46596106906/#46596106937, 802.1x #46596107013 and NVRAM audit #46596106810 PASS.
- The first WAN source checker on `edb1adf` failed at its obsolete direct `phy_vlan_rule_set()` expectation. Main checker correction `c020161c556c9fb177c3aaa0bf31d0cb55c66c9b` now checks the shared topology transaction and passed exact WAN route #46596464935 plus AI handoff #46596465025. Other exact tests on `c020161` passed: MiniUPnP select #46596464911, NFQUEUE #46596464948, UDP framing #46596465074 and 802.1x #46596464887.
- Process fail-closed umbrella #46596106850 on `edb1adf` passed all C policy binaries, including bridge/VLAN, then failed only at the duplicated inline source contract (stdin line 476), which still expected direct driver calls and a local `vlan_status` accumulator. Production and C regression did not fail. This next slice aligns those assertions with the ops table and transaction policy; exact Process rerun pending.
- XY-C1 #46596106884 completed as a host-only validation; its Build XY-C1/TRX/artifact steps were SKIPPED. The production-source firmware run #46595867949 on `0c3b52b30c7b2a7acf8ba421ab9329ae3c275283` was still IN_PROGRESS at the last check. Do not claim L3 until that run or a later exact production-source run completes Build, TRX verification and artifact upload. Physical switch L4 remains NOT VERIFIED.

## Closed slice — Switch VLAN fail-closed transaction and Process/WAN source contracts

- `switch_config_vlan()` uses WAN quiesce → ordered VLAN-rule writes → bridge-mode-last; startup aggregates switch-only failures and only powers all PHYs up after full success. Host C regression passed on exact SHA `edb1adf75ebea71679d18c77e7f24b6aa90df61c`; WAN route checker passed on `c020161c556c9fb177c3aaa0bf31d0cb55c66c9b` (run #46596464935).
- Follow-up checker integration commit `36be4c21d628ab0876d7c9bff07fc0c7b5118af0` aligned the Process lifecycle workflow's duplicate inline source contract; Process umbrella #46597033999 and other same-SHA host Actions were still running at last poll.
- XY-C1 #46595867949 targets production source SHA `0c3b52b30c7b2a7acf8ba421ab9329ae3c275283`; Build was still IN_PROGRESS, TRX verification and artifact upload PENDING. No L3 claim.

## Closed slice — Fail-closed switch VLAN topology and XY-C1 L3 build

- `switch_config_vlan()` now quiesces WAN, applies VLAN rules in order, aborts at first rule failure, and sets bridge mode only after all rules pass. Startup leaves WAN down on incomplete switch configuration and only powers all PHYs up after successful VLAN/bridge/base/storm/link setup.
- Host GNU89/Werror/ASan/UBSan bridge policy regression passed after correcting its mock bookkeeping on exact SHA `edb1adf75ebea71679d18c77e7f24b6aa90df61c`. WAN route source contract passed on `c020161c556c9fb177c3aaa0bf31d0cb55c66c9b` (#46596464935); Process lifecycle and AI checker alignment landed in `36be4c21d628ab0876d7c9bff07fc0c7b5118af0`.
- L3 is confirmed for the production switch fail-closed source SHA `0c3b52b30c7b2a7acf8ba421ab9329ae3c275283`: XY-C1 #46595867949 SUCCESS, including firmware production-input detection, XY-C1 Build, TRX verification and artifact upload. Artifact `XY-C1-firmware-0c3b52b30c7b2a7acf8ba421ab9329ae3c275283` (ID 15462161438, 12,882,352 bytes). This does not include later runtime WAN-restore commit `404445c513eea80256d83690d1868c69add51827`.

## Closed slice — Runtime WAN PHY restoration after successful VLAN reconfiguration

- `restart_switch_config_vlan()` now restores the WAN PHY only after `switch_config_vlan(0)` succeeds. Restore failures are returned as the operation result, trigger a WAN-quiesce retry, and prevent PVID-triggered full WAN restart; startup still powers all ports only after complete switch setup.
- The GNU89/Werror/ASan/UBSan C policy tests cover restore success, failed topology, missing callback and restore ioctl failure. Process inventory/lifecycle #46597531545 on `404445c513eea80256d83690d1868c69add51827` PASS; WAN DHCP callback #46597531687 PASS; AI handoff #46597531351 PASS.
- WAN route #46597531462 then failed at the source checker only. The test fixture name was corrected in `b9f8b22b00392ec1f7fd2ed0459ae0170600b88c`, but the checker also incorrectly read `bridge_config_policy.h` for the new `rc_bridge_vlan_topology_restore_wan()` function; it is defined in `bridge_init_policy.h`. This follow-up corrects the last stale binding. The production source and fault-injection C tests passed.
- XY-C1 #46597531501 and NVRAM audit #46597531574 were still IN_PROGRESS at the last poll on source SHA `404445c513eea80256d83690d1868c69add51827`. The earlier production-source XY-C1 #46595867949 completed Build, TRX verification and artifact upload PASS on SHA `0c3b52b30c7b2a7acf8ba421ab9329ae3c275283`; that predates runtime WAN restore. Physical switch L4 remains NOT VERIFIED.

## Closed slice — Runtime WAN PHY restoration and exact checker repair

- `restart_switch_config_vlan()` restores the WAN PHY only after `switch_config_vlan(0)` succeeds. Restore failures are returned, trigger WAN-quiesce retry and prevent PVID-triggered full WAN restart; the GNU89/Werror/ASan/UBSan tests cover success, topology failure, missing callback and restore ioctl failure.
- On `404445c513eea80256d83690d1868c69add51827`, Process #46597531521 and WAN DHCP callback #46597531687 passed; AI handoff #46597531351 passed. WAN route #46597531462 exposed two stale checker bindings: first the test fixture name, corrected by `b9f8b22b00392ec1f7fd2ed0459ae0170600b88c`; then policy header lookup, corrected by `ce1c638b9b6dd37cb908faebd540e2692f412d9b`. The exact WAN rerun on ce1c was IN_PROGRESS at last poll. Production and host C tests passed before the static checker.
- XY-C1 #46597531501 and NVRAM audit #46597531574 on `404445c`: NVRAM completed PASS; XY-C1 remained IN_PROGRESS when last checked. Earlier production-source XY-C1 #46595867949 passed Build, TRX validation and artifact upload on `0c3b52b`; this does not include runtime WAN restore. Hardware L4 remains NOT VERIFIED.

## Closed slice — Preserve ZeroTier route inventory failures during legacy firewall cleanup

- `zerotier_kernel_route_segment()` now captures `ip route` output/status before AWK parsing, so a failed route dump remains UNKNOWN instead of looking like an empty table. Valid saved firewall checkpoints remain authoritative; legacy no-checkpoint cleanup/stop abort before firewall mutation or daemon signalling. Fault-injected `TEST_ROUTE_DUMP_STATUS=1` regression and source contract passed on exact source SHA `5fa1d48a6cb2bc3a55bada72bfbd28e14f31d464` (ZeroTier #46598413312).
- Same-source WAN route #46598413055, Process inventory #46598413100, 802.1x #46598413026 and MiniUPnP select/NFQUEUE/UDP #46598413238/#46598413132/#46598413042 passed. AI handoff documentation was repaired in `df23b2df05e33f16d4a2d5e131c703a894231a7c`; its exact run #46598641790 passed.

## Closed slice — Bound USB modem metadata writes and retry progress

- `modem_node_file_write()` serves root-run USB WDM/NDIS hotplug identity and QMI owner-file publication. It now caps consecutive `write(2)` EINTR retries at the shared eight-retry limit and resets the budget after positive partial-write progress. GNU89/Werror/ASan/UBSan regressions cover 8×EINTR then success, 9 consecutive EINTR then bounded failure, and 8×EINTR → 1-byte progress → 8×EINTR → successful completion.
- Exact USB workflow #46600501293 and AI handoff #46600501253 PASS on test/source head `4804301a694eab512d073122ad48abf3319433e3`; Process #46600501056, NVRAM audit #46600501121, HTTPD #46600501156, 802.1x #46600501075 and MiniUPnP select/UDP/NFQUEUE #46600501031/#46600501038/#46600501152 also PASS.
- Production-source XY-C1 run #46599713545 on `a3cceba280480766da91167d23575bc275b1bae7` completed successfully: Build XY-C1, TRX verification and artifact upload all PASS; artifact #15463004367 (`XY-C1-firmware-a3cceba280480766da91167d23575bc275b1bae7`, 12,882,630 bytes). The later `4804301` commit adds test-only coverage, so its XY-C1 run #46600501107 correctly skipped Build/TRX/artifact. This confirms L3 for production modem writer source through `a3cceba`; hardware L4 remains unverified.

## Closed slice — Dropbear host-key ownership before mutation

- Production SHA 7d12019225f8176de0c6d430b7cd2a14aaa82a2b adds func_key_owner_check() using stat owner/link metadata against id -u, called before host-key parsing in func_validate_key() and before chmod in func_ensure_key().
- Exact Process umbrella #46644851879, Process inventory #46644851986 and AI handoff #46644851882 PASS; MiniUPnP NFQUEUE/UDP/select and 802.1x checks PASS. XY-C1 #46644851905 on source SHA 7d12019225f8176de0c6d430b7cd2a14aaa82a2b is currently completed/success.
- Test-only follow-up 8101decd80c836987012a7bbeeff0f6467224593 adds parser-attempt logging and invokes both callers under current/foreign ownership. Process umbrella #46645519259, Process inventory #46645519564 and AI handoff #46645519293 PASS; MiniUPnP and 802.1x checks PASS.

## Closed slice — NTP fallback after failed one-shot synchronization

- refresh_ntp() rotates the two-server selector after every completed one-shot ntpd attempt, including failure. NVRAM transaction boundary audit #46643785322 PASS on SHA d440ce1c36b28d011721dd2d247068a8052f6027.

## Closed slice — OpenSSH host-key/config trust metadata

- Process umbrella #46643374120, Process inventory #46643373572 and AI handoff #46643373426 PASS. XY-C1 #46642802502 completed SUCCESS on production-input SHA 205f40dfa9b4de94acf80e303addc7c0936cafc9, including Build, TRX verification and artifact upload. Hardware L4 NOT VERIFIED.

## Closed slice — AP relay atomic refresh (L3 VERIFIED)

- Both AP relay publishers stage mode-0600 data privately and atomically replace an existing regular non-symlink target; symlinks, directories and special files remain rejected, and a failed move preserves the last-good profile.
- Production SHA `a04f747aa7e3fa5e0afc26a5eb4f78631e0a1af2`: AP shell regression and Process inventory #46711848854 PASS; XY-C1 #46711849261 completed Build XY-C1, TRX verification and artifact upload. Hardware L4 remains unverified.
- Checker-only successor `81d2a71822f38ea1d0539ad72460258e78576c10` passed Process/lifecycle #46712787705 and companion MiniUPnP/802.1x checks. The missing handoff-checkpoint validator requirement was restored in docs-only successor; AI handoff #46714160055 PASS on that exact main SHA.

## Closed slice — PID 1 mdev startup result propagation (L3 host/firmware CI PASS)

- Initial `init_mdev()` status is merged into `router_init_status` before `router_ready`. READY degrades for a nonzero component result; FATAL and unknown states are preserved; deferred retry/event-loop behavior remains active.
- Exact source SHA `b51fedea960d839c8e1dc107ab5ac21b47fce568`: PID 1 mdev #46716276595, Process inventory #46716276600, Process lifecycle #46716276440, AI handoff #46716276488 and XY-C1 #46716276635 all PASS. XY-C1 includes Build, TRX verification and artifact #15525232049 (12,890,976 bytes). Hardware L4 is not established.

## Closed slice — SkipDBv2 dirty-queue OOM propagation and binary prefix boundaries

- Binary prefix query APIs now distinguish length-delimited bytes from legacy CString prefixes. A prefix ending in NUL matches only the exact binary key family; cursor and callback regressions cover adjacent nonmatching keys (`fa5aed26`).
- Dirty-queue allocation failure now remains fail-closed through insert, update and replace APIs; the regression injects `io_freerealloc` failure and confirms failed writes do not persist after reopen (`2285629`).
- A follow-up found the same false-success path during initial root creation. `SkipDB_open()` now checks UDB state immediately after root loading; the same allocator fault is injected into an empty database and requires open to return 0 (`ebe1144`).
- Exact `ebe114472c5d41e67cd1cffeb68bd9f4e2e7b700` schedule-restore workflow #46794627919 built all regression targets and passed **59/59 CTest cases**. Inventory, NVRAM audit and handoff contract passed. XY-C1 build is still pending, so no L3 claim.

## Active task

### P1 — Close exact XY-C1 validation for the current SkipDBv2 source head

- Poll XY-C1 #46794627827 on exact SHA `ebe114472c5d41e67cd1cffeb68bd9f4e2e7b700` (job #143165539558). At the last poll, production-input detection passed and Build XY-C1 was IN_PROGRESS; TRX verification and artifact upload were PENDING.
- Require Build, TRX verification and artifact upload all SUCCESS on that same SHA before claiming L3. If a step fails, inspect its exact job log and repair the cause in a new atomic commit.
- Same-SHA host checks already PASS: schedule/CTest #46794627919 (59/59), Process inventory #46794627981, NVRAM audit #46794627791 and AI handoff #46794627816.
- The generic `skipdbv2-regression.yml` run #46794624826 has zero jobs and a FAILURE conclusion; it did not execute the test suite. Keep it separate from the passing dedicated schedule/CTest job.
- Once the firmware run is closed, continue the independent storage audit at `udb/UDBRecordWrite.c`, `UDBRecordsStorage.c` and `UDBRecovery.c`: trace short-write/flush/metadata-allocation failures through transaction commit and recovery, adding fault injection only for a confirmed propagation gap.
- The frozen backup remains read-only. No hardware L4 claim.

### Recently closed — Firefly credential parser and firmware delivery

- Production commit `be0c593e3db48c9a587e5e13c8f28482bd2b8e0f` adds reversible credential-only escaping for literal `#` and backslashes in mt-daapd `runas`/`admin_pw`; the parser keeps legacy comment behavior for other keys. Fixture correction `94e72b1b38468d6d7796dffd01222d4dfd44a156` keeps `media#user` stable across fsync retries.
- Firefly host #46738111860, AI handoff #46738111875, Process lifecycle #46738111921 and Process inventory #46738112225 PASS. Production XY-C1 #46737868879 on `be0c593e3db48c9a587e5e13c8f28482bd2b8e0f` completed Build, TRX verification and artifact upload; artifact #15538086319 (12,892,185 bytes). This Firefly change is L3 verified; physical router L4 remains unverified.

### Recently closed — PID 1 mdev parent-dirfd configuration publication

- Commit 1cd3c230cca7dcdf20806812d0f557143f828f5b moved PID 1 mdev config staging/publication to a verified parent directory fd with openat/renameat and same-fd directory fsync. Its parent-path-swap race regression and refreshed source contract passed on 3ab4709fcc1baf46e3900ca07d6cb92c336ac404 in mdev-security run #46735051774 (all 11 steps).
- Process inventory on 1cd3c230cca7dcdf20806812d0f557143f828f5b passed #46734467434. AI handoff #46735051817 failed only because REFACTOR_ROADMAP.md was 131544 bytes (472 bytes over its 131072-byte limit); this commit compacts duplicate historical notes.
- Production XY-C1 #46734467082 for SHA `1cd3c230cca7dcdf20806812d0f557143f828f5b` completed SUCCESS, including Build, TRX verification and artifact upload; artifact #15536376872 (12,892,581 bytes). Run #46735051845 on checker/docs-only SHA 3ab4709fcc1baf46e3900ca07d6cb92c336ac404 was host-only with Build/TRX/artifact skipped. Frozen backup remains 72f4f157a084f8184b9597ca5bf334b8080e5807; physical L4 unverified.
### Recently closed — PPP custom-option tokenization (L3 VERIFIED)

- `ppp_options_write_text()` serializes first and then applies the PPPD 2.4.7 `getword()`-compatible reserved-`ipparam` guard. The scanner handles quote-only-at-token-start, closing-quote word termination, adjacent suffix parsing and legacy `key=value` delimiters without misclassifying serializer-escaped backslash data.
- Exact source SHA `6652aac33d0a48981c09771b34a3e8a59de5a7cc`: WAN route #46704265224, VPN server #46704265127, HTTPD #46704265119, Process inventory #46704265091, Process umbrella #46704265452 and NVRAM #46704265102 PASS; XY-C1 #46704265107 passed Build, TRX verification and artifact upload. This establishes L3 for that PPP production SHA only; physical-router L4 is unverified.

### Recently closed — USB modem physical-identity metadata reader (L3 VERIFIED)

- The metadata reader treats missing candidate files (`ENOENT`) as the only skippable result. Malformed, unsafe, oversized or unreadable metadata returns UNKNOWN (`-2`) and cannot trigger preferred-to-fallback selection. Manual index remains an exact pin; Huawei NCM fails closed on unknown WDM identity.
- Unknown metadata keys are covered by regression; GNU89/ASan/UBSan tests cover symlink, hard-link, FIFO, ownership/mode, parent-directory, truncation and EINTR boundaries. USB #46697595606, WAN callback #46697595475, Process inventory #46697595159, Process umbrella #46697595296, NVRAM #46697595208 and AI #46697595217 PASS. The stale HTTPD stdio assertion #46697595183 was repaired; exact-head HTTPD #46698186224 PASS. Product XY-C1 #46697595444 passed Build (43), TRX verification (44) and artifact upload (45). USB modem slice L3 VERIFIED on `66acf84a3035812be001469ae00a4689887365f5`; physical router L4 NOT VERIFIED.
- Unknown metadata keys are covered by regression; existing GNU89/ASan/UBSan tests cover symlink, hard-link, FIFO, ownership/mode, parent-directory, truncation and EINTR boundaries. USB #46697595606, WAN callback #46697595475, Process inventory #46697595159, Process umbrella #46697595296, NVRAM #46697595208 and AI #46697595217 PASS. The stale HTTPD stdio assertion #46697595183 was repaired; exact-head HTTPD #46698186224 PASS. Product XY-C1 #46697595444 passed Build (43), TRX verification (44) and artifact upload (45). USB modem slice L3 VERIFIED on \`66acf84a3035812be001469ae00a4689887365f5\`; physical router L4 NOT VERIFIED.

### Recently closed — DHCPv6 callback generation-file EINTR handling (L3 VERIFIED)

- Commits `d17f699bb181febcd3f0642915e1a7e5eadcebdd` and `47ddd727504b8cf1a425ada7e8b9ef01f4131aaa` added injectable bounded read/write operations with an eight-consecutive-EINTR budget, reset only after positive progress, and removed outer retries that could defeat the budget.
- Exact DHCPv6 IA #46692706361, Process #46692706100, NVRAM #46692706448 and corrected WAN callback #46694667455 all PASS. Exact product-source XY-C1 #46692706261 passed Build XY-C1, TRX verification and artifact upload. The initial stale wrapper-body checker failure #46692706090 was corrected in commit `58356c64fde452c6a5010825681cc666b0370001`; the exact corrected WAN run passed.
- Follow-up test-only SHA `5c6770b615ede5d129a5264fc5d4a7c163c5b56b` passed DHCPv6 IA #46694957059, WAN #46694957020, Process #46694956943 and NVRAM #46694956939. Its XY-C1 #46694956923 workflow passed but skipped Build/TRX/artifact because the commit changed tests only. L3 is based on the earlier production SHA `47ddd727504b8cf1a425ada7e8b9ef01f4131aaa`; physical router L4 NOT VERIFIED.

### Recently closed — Networkmap DHCP lease record boundaries (L3 VERIFIED)

- `lookup_dhcp_list()` previously used `fgets(buff, 256, fp)` and parsed each returned fragment as a full dnsmasq lease row; overlong physical rows and fixed-width `sscanf` tokens could therefore be accepted as truncated records.
- Commit `3039157fa8972b480400eddc46863f357b5f9501` adds bounded complete-line reading, drains and skips oversized rows, preserves the next row boundary, accepts a final unterminated row only when it fits, and rejects scan-width-truncated fields.
- Exact Networkmap host/source #46690143777 and NVRAM #46690143794 PASS; XY-C1 #46690143852 passed Build XY-C1, TRX verification and artifact upload on the same production SHA. Artifact `XY-C1-firmware-3039157fa8972b480400eddc46863f357b5f9501` size 12,890,790 bytes. Networkmap L3 VERIFIED; router L4 not verified.

### Recently closed — ttyd detached-start rollback (L3 VERIFIED)

- `ttyd.sh` now invokes tri-state `pl_stop_named ttyd 3 2` when detached-start readiness fails. It refuses to signal UNKNOWN, requires a fresh ABSENT postcondition, logs incomplete cleanup separately and preserves the primary readiness error.
- The regression covers interrupted readiness with a live child (TERM and confirmed cleanup) and a stubborn child (TERM/KILL attempts, incomplete rollback log, original readiness status preserved). Exact Process lifecycle umbrella #46688427649 passed on descendant fixture SHA `d8f9c95e78c9e0ef712fc7489c354864a79423e9`. Production-source XY-C1 #46686358116 passed on exact source SHA `7638c3e328c91c106e0aeb945b69a3c7f3b36910`: Build XY-C1, TRX verification and artifact upload all SUCCESS; artifact size 12,890,676 bytes. L3 verified; physical router L4 not verified.

### Recently closed — MTD restore decompression resource bound (L3 VERIFIED)

- MTD production SHA `e91678b7c2a2b768f93dc40b552d8ead21268fd4` passed the host and firmware BusyBox restore transaction tests, including a compressed <64 KiB archive expanding to 9 MiB and injected `bzcat` failure (storage #46682276258 step 23). AI #46682276139 and Process #46682276143 passed, and XY-C1 #46682276231 completed Build/TRX/artifact successfully.
- The follow-up storage checker correction initially failed on malformed Python quoting at #46683242822; the literal was fixed in `061e65e3895e3510c0832a4858b928bbec00f262`. Exact storage checker rerun #46685028018 and AI #46685028159 PASS. HTTPD bounded-extraction contract #46684572654 also PASS on `c8fa4f14a09e0cc39d773b715df6cb519a9c41b3`. MTD L3 verified; physical hotplug L4 unverified.

### Recently closed — UDPXY received HTTP request buffer termination (L3 VERIFIED)

- UDPXY `read_command()` now reserves a byte beyond the 2048-byte payload and explicitly NUL-terminates received data before `%s` diagnostics; the checked helper rejects invalid lengths.
- UDPXY host/source contract #46681521777 and AI docs #46681522746 PASS on checker/docs SHA `d5e68248fe86a10ed192be307fad3e54bf80b004`. Production-source XY-C1 #46680927680 on `cd228372b84c18b3ac50a2e3f5bdff9a67b1f32c` passed Build/TRX/artifact. UDPXY L3 verified; multicast hardware L4 unverified.

### Recently closed — RStats interface-counter epoch and rollover (L3 VERIFIED)

- Interface recreation establishes a new byte-counter baseline, adds no traffic/history for that transition interval, and resumes deltas on the next sample. 32-bit rollover includes the rollover byte.
- RStats #46677862628, AI docs #46677862796, Process #46677863263/#46677863556 and exact XY-C1 #46677863274 PASS on production SHA `1f7512222029765fbf8d8453d65c484d38230249`, including Build/TRX/artifact.

### Recently closed — MTK ESW PHY power ioctl boolean selectors (L3 VERIFIED)

- Strict 0/1 validation rejects invalid UAPI `power_on`/`is_wan` aliases before PHY MDIO/port selection. Switch CLI #46676526436, AI docs #46676526301 and exact XY-C1 #46676527195 PASS on `55af6af7805a0876ebb3a19f56cdbcb70d21e9ec`, including Build/TRX/artifact.

### Recently closed — OpenVPN signed certificate atomic publication (L3 VERIFIED)

- OpenVPN certificate regression #46674904228 and AI docs #46674904873 PASS on `b51a3fab35c599b998186037ac40f245be9622c0`; production-source XY-C1 #46673329297 on `0c2b951b6caeaf9dec7d5a4672ea2584c3a6b2c3` passed Build/TRX/artifact.

## Verification boundary

- WAN GPIO button production SHA 80877f2e07f699e9ebfd52d95ebf81832bce968c: GPIO #46766447922, NVRAM #46766447952 and Process inventory #46766448254 PASS; exact XY-C1 #46766447773 passed Build, TRX verification and artifact upload. L3 VERIFIED; physical-router L4 NOT VERIFIED.
- Wireless manual guest checker repair: exact Wireless #46770483141 PASS. XY-C1 #46770483090 on checker-only SHA c6462784d97b83108711ac677eaf667f7fd253b7 was host-only and skipped Build/TRX/artifact as expected.
- Watchdog checked wireless scheduler: source SHA e6bb9353c9321c896ce2f9a98ce7dd4ced8ec723; exact checker follow-up d4f945496828e6b4c4bd1879b4a7c0de1cec1c88 watchdog run #46770713831 PASS. Latest production SHA ea68cca2d211c0edba5694b0312503c51e1b0f56: watchdog #46770973809, NVRAM #46770973896, Process inventory #46770973909, Process umbrella #46770973901, DNSMasq #46770973752, HTTPD auth #46770973808 and AI docs #46770973827 PASS. Exact XY-C1 #46770973779 is IN_PROGRESS at Build; TRX/artifact PENDING. L2 host/Actions verified; L3 pending.
- AP-client reconnect probe preservation: production SHA 84f450f355b6c03b616cd256ab420d6a18f1f3eb; Wireless #46760219579, Process inventory #46760219152, Process lifecycle #46760219593, NVRAM #46760219607 and HTTPD #46760219309 PASS; exact XY-C1 #46760219051 passed Build/TRX/artifact. L3 VERIFIED; physical-router L4 NOT VERIFIED.
- IPTV VLAN proxy transitions: production SHA 252aa079b12d67bba5f71b4c7fee57bec8b49632; Firewall #46759839901, WAN DHCP #46759840066 and WAN route #46759839875 PASS; exact XY-C1 #46759704137 passed Build/TRX/artifact. L3 VERIFIED; physical-router L4 NOT VERIFIED.
- VgaClamp checked NVRAM/driver-result handling: production SHA 5c553b15f9a1bb4275df221db645335055af0c7a; exact XY-C1 #46764164552 passed Build/TRX/artifact. L3 VERIFIED; physical-router L4 NOT VERIFIED.
- Current exact head `ebe114472c5d41e67cd1cffeb68bd9f4e2e7b700`: CTest 59/59, schedule restore, Process inventory, NVRAM audit and handoff validation PASS; XY-C1 #46794627827 still at Build, TRX/artifact pending. The generic zero-job workflow #46794624826 failed without executing a job.
- No local build or hardware L4 claim is made.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.

Before ending this session or handing work to another GPT:
1. Re-read the live `main` ref and the frozen backup ref. Record exact SHAs; never assume a branch update succeeded.
2. Inspect Actions attached to the exact source/test commit. Record PASS, FAIL or PENDING separately; PENDING is not PASS, and a host-only run is not a firmware build.
3. Finish the current safe slice with source, regression coverage and any needed checker changes. If a run fails, inspect the failing job/log and correct the root cause before claiming completion.
4. Keep this handoff's active task, first action, CI evidence and verification boundary accurate. Update `dev_log.md` and `REFACTOR_ROADMAP.md` when a meaningful source/test slice changes project state.
5. Do not create an edit-only commit merely to touch documents when all checkpoint facts are already accurate. A documentation correction required by an actual validator failure or stale factual state is a substantive fix.
6. Never claim physical-router L4, target Build/TRX/artifact success, or test success without exact evidence.
7. Use one atomic main commit per logical slice: stage all blobs in one complete Git tree, create the commit with the observed parent, then compare-and-swap `main` with the exact expected SHA and `force:false`.

# Cross-session execution mandate

Before context exhaustion, finish the safe slice, update exact-SHA verification state, and leave the next GPT a precise first action. Continue the same implementation stream across GPT conversations. Do not ask the user what to do next.
## Exact first action for the next GPT

1. Poll exact XY-C1 #46794627827 for SHA `ebe114472c5d41e67cd1cffeb68bd9f4e2e7b700`, job #143165539558. Require Build XY-C1, TRX verification and artifact upload to succeed on the same SHA; capture artifact ID/size.
2. If the build is still pending, do not wait idle: continue the independent UDB persistence audit in `UDBRecordWrite.c`, `UDBRecordsStorage.c` and `UDBRecovery.c`; identify one concrete short-write/flush/allocation propagation defect, add a targeted regression, then atomic-commit it.
3. If XY-C1 fails, inspect the exact failing step log before changing code. Do not infer firmware success from host CTest 59/59.
4. Exact host evidence already PASS: schedule/CTest #46794627919, Process inventory #46794627981, NVRAM audit #46794627791, AI handoff #46794627816. Generic workflow #46794624826 failed with zero jobs; it did not run a test.
5. Re-read branch refs before any write. Main at checkpoint: `ebe114472c5d41e67cd1cffeb68bd9f4e2e7b700`; frozen backup: `72f4f157a084f8184b9597ca5bf334b8080e5807`. Use complete Git tree + one commit + expected-SHA non-forced CAS; never modify backup. Physical-router L4 remains NOT VERIFIED.

