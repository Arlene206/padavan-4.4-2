# Current handoff — 2026-12-01

## Current repository state

- Current source parent for this slice: `main` at `3ba27ef75c80c45b15f55c079cb025ad7c503089`. The concurrent documentation refresh `3ba27ef75c80c45b15f55c079cb025ad7c503089` is the current parent; preserve its handoff history and cross-session execution marker.
- AP-client reconnect production change `84f450f355b6c03b616cd256ab420d6a18f1f3eb` plus checked `mode_x`/`sta_auto` preflight `e20779113772136a834b0846e0e7818dc0426e15` is host/source verified: exact Wireless #46760919550 PASS, AI handoff #46760919451 PASS, HTTPD #46760919312 PASS, Process inventory/lifecycle #46760919423/#46760919384 PASS, USB modem identity #46760919389 PASS, 802.1x event-loop #46760919419 PASS, MiniUPnP UDP/NFQUEUE/select #46760919333/#46760919367/#46760919571 PASS, iNIC lifecycle #46760919378 PASS, watchdog lifecycle #46760919359 PASS, wireless restart-marker #46760919719 PASS and NVRAM audit #46760919957 PASS. Exact XY-C1 #46760919527 remained IN_PROGRESS at Build at last poll; Build/TRX/artifact must all pass on that exact source SHA before L3.
- The current source slice fixes a separate stateful caller defect: non-IWPRIV `wireless_radio_power_status()` previously called legacy `is_radio_on_wl/rt()` boolean accessors, which treated failed interface ioctls as "down". A control request could therefore issue an unnecessary radio transition using an unknown snapshot. The new checked aggregate returns ON when any VIF is known UP, OFF only when all VIFs are absent/down, and a negative error when no VIF is known UP but at least one probe failed.
- Aggregate regression covers known-UP despite another failed VIF, no-UP with EACCES/EIO preserving the first error, ENODEV-normalized absent/down yielding OFF, empty snapshots and invalid arguments. The Wireless workflow source contract ensures the control path no longer invokes legacy boolean accessors.
- The first exact Wireless run on aggregate source commit `d318bc383f5b91ac59865b235275dfb398a04ca1` (#46761690740) failed in the compiled policy test because the fixture modeled ENODEV/ENXIO as negative statuses instead of the checked helper's successful absent/down snapshot. Test fixture correction `14c77b0ed82d07acbd116cdea1b7f8a7b0fd3c29` changes absence to status 0/down; its exact Wireless #46761980038 and XY-C1 #46761980359 were still IN_PROGRESS at last poll. A further portability check now guards static VIF arrays/helper to boards where the non-IWPRIV aggregation path is actually compiled, avoiding unused-static warnings under -Werror.
- Documentation-only parent refresh `3ba27ef75c80c45b15f55c079cb025ad7c503089` updated the broader priority queue and handoff state. Its exact AI handoff run #46761389984 was still IN_PROGRESS at last poll; the cross-session execution marker is present. No code result is inferred from that documentation refresh.
- IPTV VLAN production SHA `252aa079b12d67bba5f71b4c7fee57bec8b49632` uses checked tri-state VLAN presence before proxy stop/start/restart. Checker correction `781fed5cde5d3f2e485fb61bc74dac44ca164515` made Firewall #46759839901, WAN DHCP #46759840066 and WAN route #46759839875 PASS. Exact XY-C1 #46759704137 remained IN_PROGRESS at the last poll.
- WAN6 SIT/previous-interface probe errors are preserved by production commit `5f68b9ff10a2d61f366ff65ea7d1174215302b42`; exact XY-C1 production-source validation passed Build/TRX/artifact. IPv6 source contract #46757526630, WAN route #46758159360 and WAN DHCP #46759182566 PASS.
- Firewall IPTV TTL interface-state handling is production code in `f46b6f44ec0bcd81c038f7025ede462169fa9923`; exact XY-C1 #46757364062 passed Build/TRX/artifact. Firewall source-contract #46758236846 PASS. FULLCONENAT, HTTPD, Process inventory and NVRAM checks on that production source SHA also passed.
- Bridge errno fix `4d431046727a950827d7262b1d22e5f80fcdf6f6` passed exact XY-C1 #46752589828 including Build/TRX/artifact. Ralink mode-read fix `eafc32f6e1201e0a564bc8014c416625d1aa582b` passed exact XY-C1 #46751846776 including Build/TRX/artifact. Artifacts are #15545397391 (12,892,424 bytes) and #15543527391 (12,892,764 bytes).
- RT3352 MII guest bridge/isolation remains L3 VERIFIED on production SHA `86987f96a114b137817cba773c4bea442ce28970`: XY-C1 #46750485898 passed Build/TRX/artifact; artifact #15544255625, 12,892,654 bytes. Physical-router L4 remains unverified.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`; immutable and read-only. No branches, PRs, force pushes or hardware L4 claims.
- Keep one atomic source slice per commit: create all blobs, one complete tree and one commit; update `main` using `force:false` and the exact expected SHA. Fetch current refs before any subsequent write.
- Next source review: optional RT3352 MII `is_interface_up(IFNAME_INIC_MAIN)` in `net_lan.c` only gates a best-effort de-isolation after successful VLAN setup. Preserve fail-closed isolation on unknown; assess whether diagnostics can be improved without treating optional deferral as a failed WAN topology.


# Cross-session execution mandate

- Keep each source change to one logical slice and one atomic main commit. Build the complete Git tree first, create one commit, then update main once with a non-forced compare-and-swap against the exact expected SHA.
- Before context exhaustion, finish the active safe slice, record its parent commit SHA, tests, exact-SHA Actions state and next first task in this handoff. Do not ask the user what to do next, and do not repeat completed audits.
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

## Active task

### P1 — Preserve AP-client reconnect interface probe errors

- Production commit `84f450f355b6c03b616cd256ab420d6a18f1f3eb` replaces the error-collapsing `is_interface_up()` gate in `reconnect_apcli()` with `get_interface_flags()` plus `wireless_radio_interface_state()`. Only `ENODEV` means the optional AP-client interface is absent; EACCES/EPERM/socket/ioctl failures are returned with errno restored before mode reads or `iwpriv` mutations.
- The exact Wireless #46760219579, Process inventory #46760219152, Process lifecycle #46760219593, NVRAM #46760219607 and HTTPD #46760219309 checks PASS on the production SHA. XY-C1 #46760219051 is still IN_PROGRESS at Build; TRX verification and artifact upload are pending. Keep this slice at host/source verified, not L3, until all three firmware steps pass on the exact production SHA.
- The existing `wireless_radio_interface_state()` C regression covers UP/DOWN, ENODEV, EACCES, EPERM, EIO and missing errno. The workflow also checks that a probe error exits before NVRAM mode reads or `iwpriv` commands.

### Next independent audit

The remaining `is_interface_up(IFNAME_INIC_MAIN)` in `net_lan.c` gates only the optional `phy_isolate_inic(0)` reset after the VLAN topology has already been configured successfully. On an unknown interface result, skipping de-isolation is conservative and avoids changing switch exposure based on an unverified radio state; no source change is justified without a concrete availability defect. Continue with a new stateful caller audit after the exact XY-C1 result. Do not change legacy display-only `is_radio_on_*` accessors without a state-changing caller.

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

- AP-client reconnect probe handling: production SHA `84f450f355b6c03b616cd256ab420d6a18f1f3eb`; Wireless #46760219579, Process inventory #46760219152, Process lifecycle #46760219593, NVRAM #46760219607 and HTTPD #46760219309 PASS. XY-C1 #46760219051 is IN_PROGRESS at Build; TRX/artifact pending, so L3 is pending.
- IPTV VLAN proxy transitions: production SHA `252aa079b12d67bba5f71b4c7fee57bec8b49632`; Firewall #46759839901, WAN DHCP #46759840066 and WAN route #46759839875 PASS on the corrected validation descendant `781fed5cde5d3f2e485fb61bc74dac44ca164515`. Exact production XY-C1 #46759704137 remains IN_PROGRESS at Build; TRX/artifact pending, so L3 is pending.
- WAN6 SIT interface presence: production SHA `5f68b9ff10a2d61f366ff65ea7d1174215302b42`; exact XY-C1 #46756667916 passed Build/TRX/artifact. IPv6 source contract #46757526630, WAN route #46758159360 and WAN DHCP callback #46759182566 also PASS on their exact validation SHAs. L3 VERIFIED; physical-router L4 NOT VERIFIED.
- Wireless radio state probe preservation: production SHA `7387a6676551140383cfe2913eb915f0d69b7852`; exact XY-C1 #46755811690 passed Build/TRX/artifact. The later AP-client call-site follow-up is separately tracked above. Physical-router L4 NOT VERIFIED.
- Firewall IPTV TTL interface-state preflight: production SHA `f46b6f44ec0bcd81c038f7025ede462169fa9923`; exact XY-C1 #46757364062 passed Build/TRX/artifact, and Firewall #46758236846 passed its source/host contract. L3 VERIFIED; physical-router L4 NOT VERIFIED.
- Bridge interface lookup errno correction: production SHA `4d431046727a950827d7262b1d22e5f80fcdf6f6`; Wireless #46752836963 and AI handoff #46752836745 PASS on their exact validation SHA, and production-source XY-C1 #46752589828 passed Build, TRX verification and artifact upload. L3 VERIFIED; physical-router L4 NOT VERIFIED.
- RT3352 MII guest isolation: production SHA `86987f96a114b137817cba773c4bea442ce28970`; XY-C1 #46750485898 passed Build/TRX/artifact, artifact #15544255625 (12,892,654 bytes). Wireless/Process/AI descendant checks passed on `565fb47c0efc93869062610c812599123816386e`. L3 VERIFIED; physical-router L4 NOT VERIFIED.
- Ralink MII config generation mode guard: source `eafc32f6e1201e0a564bc8014c416625d1aa582b`; Ralink durability regression #46751846821 and production-source XY-C1 #46751846776 passed, including Build/TRX/artifact. L3 VERIFIED; physical-router L4 NOT VERIFIED.
- DHCPv6 callback generation-file I/O L3 VERIFIED on product SHA `47ddd727504b8cf1a425ada7e8b9ef01f4131aaa`: DHCPv6 IA #46692706361, Process #46692706100, NVRAM #46692706448 and corrected WAN callback #46694667455 PASS; XY-C1 #46692706261 passed Build/TRX/artifact. Test-only descendant #5c6770b passed IA #46694957059, WAN #46694957020, Process #46694956943, NVRAM #46694956939; its XY #46694956923 Build steps were skipped because no firmware input changed. Router L4 NOT VERIFIED.
- USB modem metadata identity finder L3 VERIFIED on source SHA `66acf84a3035812be001469ae00a4689887365f5`: USB #46697595606, WAN callback #46697595475, Process inventory #46697595159, Process umbrella #46697595296, NVRAM #46697595208, AI #46697595217, repaired HTTPD #46698186224 and XY-C1 #46697595444 Build/TRX/artifact PASS. Physical router L4 NOT VERIFIED.
- Networkmap DHCP lease line-boundary fix L3 VERIFIED on production SHA `3039157fa8972b480400eddc46863f357b5f9501`: host/source #46690143777 and NVRAM #46690143794 PASS; XY-C1 #46690143852 passed Build/TRX/artifact upload, artifact size 12,890,790 bytes. Router L4 NOT VERIFIED.
- ttyd detached-start rollback L3 VERIFIED: Process lifecycle umbrella #46688427649 PASS on descendant test SHA `d8f9c95e78c9e0ef712fc7489c354864a79423e9`; production-source XY-C1 #46686358116 PASS on `7638c3e328c91c106e0aeb945b69a3c7f3b36910`, including Build, TRX verification and firmware artifact upload (12,890,676 bytes). Physical router L4 NOT VERIFIED.
- MTD restore decompression cap L3 VERIFIED on `e91678b7c2a2b768f93dc40b552d8ead21268fd4`: host + firmware BusyBox restore regression, AI, Process and XY-C1 Build/TRX/artifact all passed; exact checker-only rerun #46685028018 and HTTPD bounded-extraction contract #46684572654 also passed. Physical router L4 unverified.
- UDPXY request-buffer termination L3 VERIFIED: exact host/source contract #46681521777 and AI docs #46681522746 PASS; production-source XY-C1 #46680927680 on `cd228372b84c18b3ac50a2e3f5bdff9a67b1f32c` passed Build, TRX verification and artifact upload. Multicast hardware L4 NOT VERIFIED.
- RStats L3 VERIFIED on exact `1f7512222029765fbf8d8453d65c484d38230249`: RStats #46677862628, AI #46677862796, Process #46677863263/#46677863556, and XY-C1 #46677863274 all PASS including Build/TRX/artifact. MIPS/uClibc live runtime and physical L4 unverified.
- MTK ESW selector L3 VERIFIED on exact production `55af6af7805a0876ebb3a19f56cdbcb70d21e9ec`: Switch CLI #46676526436, AI #46676526301 and XY-C1 #46676527195 PASS including Build/TRX/artifact. Hardware L4 unverified.
- OpenVPN signer L3 VERIFIED: OpenVPN workflow #46674904228 and AI docs #46674904873 PASS on `b51a3fab35c599b998186037ac40f245be9622c0`; production-source XY-C1 #46673329297 on `0c2b951b6caeaf9dec7d5a4672ea2584c3a6b2c3` passed Build/TRX/artifact. Hardware L4 NOT VERIFIED.
- VSFTPD final-ABSENT gate L3 verified on `151d05b953e3a12a8906ee1f20412d3654ac4662`: supporting VSFTPD/Firewall/USB modem/WAN route/Process/Storage checks and XY-C1 #46668809228 Build/TRX/artifact PASS. Hardware L4 NOT VERIFIED.
- No local checkout is available; validation is based on exact-SHA GitHub Actions. MIPS/uClibc runtime and physical-router L4 remain NOT VERIFIED unless explicitly stated.

## Exact first action for the next GPT

1. Poll XY-C1 #46760219051 for production SHA `84f450f355b6c03b616cd256ab420d6a18f1f3eb`. Inspect the Build, TRX verification and artifact-upload steps. If all pass, record APCLI L3; if any fail, inspect the failing job log and fix the root cause before claiming success.
2. Poll XY-C1 #46759704137 for IPTV VLAN production SHA `252aa079b12d67bba5f71b4c7fee57bec8b49632`. It was IN_PROGRESS at Build; only Build + TRX + artifact on that exact SHA can establish L3.
3. Then continue the next independent stateful caller audit. The `net_lan.c` iNIC check is an intentional fail-safe skip for an optional switch-isolation reset when interface state is unknown; do not change it absent a concrete defect. Keep frozen backup `72f4f157a084f8184b9597ca5bf334b8080e5807` read-only; no branches, PRs, force pushes or hardware L4 claims.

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
