# Active session checkpoint — 2026-12-02

Main at checkpoint: `b8e1238da1a8ae08480638390858e8b92efe90f1`.
Frozen backup: `backup/pre-plugin-overhaul-2026-11-14` = `72f4f157a084f8184b9597ca5bf334b8080e5807` (do not modify).

## Work completed in this continuation

- WAN firmware-abort recovery now snapshots whether the optional `detect_wan` gateway-ARP monitor was running before `stop_misc()`, and restores it through the existing config-aware / process-postcondition startup path only when it was previously running. This avoids starting it unnecessarily for disabled, modem, PPP, or static WAN configurations.
- WAN startup and firmware-abort restoration share the same checked configuration gate; an unreadable `gw_arp_ping` setting remains an error rather than being interpreted as disabled.
- The WAN source-contract checker was updated after a real range-boundary failure: it now checks the route-status accumulator in the slice beginning at the merge statement. Fix commit: `aa41baa394980a4b2cce5e484575e751df1cda73`.
- PID 1 initialization review has a new source-contract guard against discarding integer return statuses from `init_time`, `init_nodes`, `init_mdev`, and `init_sysctl`. Current source scan found no unhandled bare calls among those integer-returning initializers.
- Python regex escaping in the new guard was normalized in a follow-up checker-only commit. Checker guard present: `needs verification`.

## Exact CI observations

- Current main `b8e1238da1a8ae08480638390858e8b92efe90f1`: #47048344892 Process inventory and lifecycle fail-closed regression=queued.
- WAN checker fix `aa41baa394980a4b2cce5e484575e751df1cda73`: #47047005930 WAN route operation status regression=success.
- XY-C1 source baseline `4cab3a9928e24ca78b25caee2716ba9b13de37e3`: #47044551009 rstats persistence and signal lifecycle stability regression=success; #47044550670 IPv6 service-type checked-read regression=success; #47044550819 watchdog signal lifecycle stability regression=success; #47044550763 infosvr packet and signal lifecycle stability regression=success; #47044550662 RC kernel console loglevel NVRAM failure regression=success; #47044550600 PID 1 notification queue stability regression=success; #47044550936 Router mode NVRAM update failure regression=success; #47044550669 EEPROM MTD exact-read and NAND logical read/write bad-block mapping policy=success; #47044550764 Adbyby download and dnsmasq configuration stability regression=success; #47044550752 AdGuardHome config security regression=success; #47044551005 vsftpd configuration publication stability regression=success; #47044550796 DNS Forwarder launch path stability regression=success; #47044551016 Inadyn fail-closed lifecycle regression=success; #47044550823 DDNSTO lifecycle stability regression=success; #47044550806 Router runtime NVRAM reset failure regression=success; #47044550681 iNIC signal lifecycle stability regression=success; #47044550606 Wireless radio state regression=success; #47044550750 FRP asynchronous startup lifecycle regression=success; #47044550919 GPIO button daemon startup and press timing stability regression=success; #47044551071 detect_internet signal lifecycle stability regression=success; #47044550856 HTTPD daemon lifecycle stability=success; #47044550772 Telnetd lifecycle serialization regression=success; #47044550921 WAN gateway ARP probe socket stability regression=success; #47044551086 detect_link signal lifecycle stability regression=success; #47044551542 OpenVPN client credential staging regression=success; #47044551004 HTTPD Authentication and Security Regression=failure; #47044550959 RC timezone environment NVRAM failure regression=success; #47044551055 AP/router mode checked-consumer regression=success; #47044551006 miniupnpd atomic configuration publication regression=success; #47044550727 Process lifecycle inventory - 4cab3a9928e24ca78b25caee2716ba9b13de37e3=success; #47044550939 Manual DDNS hostname result failure regression=success; #47044551061 ZeroTier lifecycle stability regression=success; #47044551029 USB modem WDM/NDIS physical identity stability=success; #47044551011 DNSMasq lifecycle stability regression=success; #47044550979 NFS daemon start and reload lifecycle regression=success; #47044550923 WAN route operation status regression=success; #47044550840 VPN server lifecycle stability regression=success; #47044550986 Samba share configuration stability regression=success; #47044551019 Crond daemon lifecycle stability regression=success; #47044551158 networkmap signal lifecycle stability regression=success; #47044550956 Firewall Startup Stability Regression=success; #47044550932 AliDDNS signed API transport security regression=success; #47044551246 Process inventory and lifecycle fail-closed regression=failure; #47044551419 SkipDBv2 Regression=success; #47044551089 AliyunDrive WebDAV lifecycle stability regression=success; #47044550947 USB storage hotplug stability regression=failure; #47044550966 NVRAM transaction boundary audit=success; #47044550874 WAN DHCP callback state stability regression=success; #47044550837 XY-C1 Firmware Validation=success. Its earlier exact firmware validation #47044550837 was recorded as Build/TRX/artifact PASS; do not extend L3 to later code without a matching firmware run.

The XY-C1 PASS observation applies only to its exact tested SHA, not to subsequent source changes. No physical-router validation has been performed; hardware L4 remains NOT VERIFIED.

## Next concrete task

Continue PID 1 startup result propagation at `trunk/user/rc/src/init.c`. Inspect each integer-returning init helper and its caller, especially `init_nodes`, optional-node status recording, `init_mdev`, and early sysctl aggregation. If any integer return is intentionally optional, document and assert that policy; if any required status is discarded or masked, fix it with a focused regression. Run the exact `init-mdev-security` / boot-source contract workflow on the new SHA before taking the next source slice.

## Exact first actions for the next GPT

1. Fetch live `main` and poll the exact run attached to the current SHA above.
2. Re-read only the relevant helper/caller ranges in `init.c` and the existing `init_router_result_policy.h` regression; do not restart the broader repository audit.
3. Preserve one-tree/one-commit atomic writes and update `main` only with `force:false` and the observed `expected_sha`. Never move the frozen backup.


---

# Current session handoff — 2026-12-03

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`.
- Latest production-source baseline: `4cab3a9928e24ca78b25caee2716ba9b13de37e3`; latest main before this workflow/docs commit: `0231906ea829275b773c34cbb77e184ead9bc2b2`.
- Immutable backup `backup/pre-plugin-overhaul-2026-11-14` remains at `72f4f157a084f8184b9597ca5bf334b8080e5807`; never modify, move, or delete it.
- Recent production fixes cover checked LAN DHCP gateway selection, unknown AP DHCP guest isolation, and firmware-abort restoration of watchdog, GPIO button and optional SkipDBv2.
- Main commit `0231906` updated three stale validator contracts to the shared recovery helper. This checkpoint restores the Wireless workflow's explicit dependency-contract tuple for the guest policy header and test; the actual push and pull-request filters already contained both paths.
- Changes use GitHub data APIs. No local checkout, target build environment or physical router is available; no local tests were run in this session.

## Active task

Continue P1 service lifecycle and shutdown-result propagation. The CPU-watchdog caller/configuration review is closed; do not repeat it without new failing evidence.

The active product slice is the firmware-update abort recovery introduced on main:
- `rc.c:firmware_update_restore_misc_services()` restores the watchdog and GPIO-button daemon after any abort after `stop_misc()` is attempted. With `APP_SKIPDBV2`, it also restores SkipDBv2 by the checked `start_skipdbv2()` path. Recovery errors are logged independently and the initiating errno is preserved.
- `flash_firmware()` calls this helper on all four post-`stop_misc()` abort paths.
- Exact source SHA: `4cab3a9928e24ca78b25caee2716ba9b13de37e3`.

## Recent source and validation milestones

- `8752bf59ed8bedcf1fbc2827981c1d3eaeabb53e`: LAN runtime gateway publication now fails closed when the checked DHCP-enable selector is UNKNOWN, preserving the previous DHCP gateway. WAN DHCP callback #47042483208, Process #47042483318, AP/router mode #47042483205, and XY-C1 #47042483340 passed on that source SHA.
- `efea440aa270502285e323dc9721d74ce8537991`: AP guest-isolation DHCP read errors are recorded; fail-closed drop-all INPUT behavior is retained. Added `test_unknown_ap_dhcp_state_is_reported_and_dropped`. Process #47043008090 passed. The Wireless run #47043004682 was an empty failed run with no jobs. Descendant Wireless #47044550606 passed.
- `6b307b41aba193c2b3cafc077fb0c4958afbe6d5`: a shared helper restores watchdog and GPIO button on all four firmware-abort paths. GPIO #47043608926 passed; the XY-C1, USB storage and HTTPD failures exposed stale consumers still checking the old inline implementation.
- `4cab3a9928e24ca78b25caee2716ba9b13de37e3`: the same helper now also restores optional SkipDBv2; `start_skipdbv2()` is exported only under `APP_SKIPDBV2`. SkipDBv2 #47044551419 and GPIO #47044550919 passed.
- `0231906ea829275b773c34cbb77e184ead9bc2b2`: process-lifecycle, storage and HTTPD contracts were moved to the shared helper. AI handoff documentation #47045377563 and workflow-size guard #47045377476 passed. Process lifecycle #47045377616, HTTPD #47045377637, USB storage #47045377510 and XY-C1 #47045377552 were IN_PROGRESS at the last check.

## Verification boundary

- XY-C1 #47045377552 is tied to the latest production source SHA `4cab3a9928e24ca78b25caee2716ba9b13de37e3`; it was IN_PROGRESS at the last poll. Do not claim firmware L3 until Build, TRX verification and artifact upload all pass for this production tree.
- The older XY-C1 success #47040727386 on `37845ef252721770416ad72d5d6acd4abd740fd4` predates the latest LAN, wireless and firmware-abort source changes and does not verify them.
- The current work is host/source-contract validation. Physical-router hardware L4 remains NOT VERIFIED.

## Exact first action for the next GPT

1. Fetch live `main` and its exact-head push Actions. Check the terminal outcomes for Process #47045377616, HTTPD #47045377637, USB storage #47045377510 and XY-C1 #47045377552; this commit's Wireless and AI documentation runs will have their own exact SHA.
2. Fix the first causal failure from any red run; do not weaken meaningful coverage. Confirm Build, TRX and artifact for production source `4cab3a9` before making an L3 claim.
3. After this lifecycle slice is green, continue the P1 queue with a distinct caller-backed stop/rollback defect. Do not repeat the completed CPU-watchdog, PID 1 console, RC queue or NFS ACL slices.
4. Continue main-only atomic commits with complete Git trees and non-forced expected-SHA ref updates. Keep the frozen backup untouched; do not create PRs or work branches.

## Mandatory handoff checkpoint

Before ending, reconcile this checkpoint with live main and exact-head Actions. Update this file only when the active task, validation boundary or first next action materially changes.

## Cross-session execution mandate

Recover once, then execute. An audit is a means, not the endpoint. One coherent atomic commit per logical task; validate the landed SHA, and leave the next GPT one concrete first action.

# Previous engineering checkpoints and closed-slice history (historical; superseded by the active checkpoint above)




## 2026-12-02 — Protect parent disks from nested mounted and swap partitions

- Production source commit: `634e00c7607df36779fa475c7ba30dd695622364`. The spindown matcher previously accepted only a single decimal partition suffix, so a mounted or active-swap nested node such as `/dev/sda1p2` was not considered a child of disk `sda`. This could let spindown treat a disk with a live descendant partition as idle.
- The source now validates hierarchical suffixes (`1`, `1p2`, `1p2p3`) with every component positive decimal and no leading zeros. The same identity-aware matcher is used for direct mount sources, /dev/disk symlink aliases and /proc/swaps, preserving safe parent-disk and immediate-parent matching.
- Regression coverage includes direct `/dev/sda1p2`, a by-UUID symlink to that nested partition, parent disk / immediate parent / unrelated disk outcomes, nested active-swap aliases and invalid suffixes. A fixture newline was corrected in `96e9f589b3d3b863b2580ca2bd2eb7ee1fc64362`; nested swap coverage is in `1d924867f8bdbf9e4774edb8499706300fd8c88b`.
- A focused local POSIX-shell test of the production matcher behavior passed. Exact-main USB storage workflow #46880115317 and Process inventory #46880115221 both completed SUCCESS on `1d924867f8bdbf9e4774edb8499706300fd8c88b`. The full storage run includes the spindown regression and BusyBox ash lifecycle coverage.
- The earlier exact-source storage run #46879635858 on `634e00c7607df36779fa475c7ba30dd695622364` failed only because the new test fixture wrote a literal `\\n`, creating an intentionally incomplete mount snapshot; the production fail-closed check correctly returned UNKNOWN. The corrected descendant's exact-main storage run is SUCCESS.
- XY-C1 workflow #46879635744 is for the exact production source commit `634e00c7607df36779fa475c7ba30dd695622364`; at this checkpoint Build XY-C1 is IN_PROGRESS and TRX/artifact steps are pending. Do not claim L3 until Build, TRX verification and artifact upload all succeed on that exact source SHA. Physical-router L4 remains NOT VERIFIED.
- Main at this handoff: `1d924867f8bdbf9e4774edb8499706300fd8c88b`. Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; never modify it. Main-only development, no work branch or PR.

## Current repository state

- Live main is the SHA above. The spindown nested-partition source/test slice is L2 host/Actions verified; the corresponding XY-C1 firmware validation remains pending at Build.
- The first storage run failure was a test-fixture escaping error, not a source regression. The corrected exact-head Storage run is green; do not reopen this already-passing regression unless a new failing case appears.
- Keep the main-only workflow: prepare complete blobs, create one tree and one commit per logical multi-file task, then update main with `force:false` and the observed expected SHA. Never force-push or mutate the frozen backup.

## Superseded storage follow-up (historical; do not resume unless new evidence appears)

- Check the terminal result and logs for XY-C1 #46879635744 on source SHA `634e00c7607df36779fa475c7ba30dd695622364`. The build is independent of the two later test-only commits; source blobs are unchanged on current main.
- If XY-C1 fails, inspect the exact failing step/log and fix only a demonstrated source or build defect. If it passes, record Build/TRX/artifact evidence and close L3 for this production SHA; still do not claim physical-router L4.
- After that, continue the current roadmap queue with a concrete, reproducible storage/MTD/JFFS2 issue. Do not re-audit the closed duplicate checker-key, already-fixed mount snapshot newline, or nested mount/swap alias work.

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

## Firmware validation gate

- Current exact production source: `e54e512d5c7deb9f2cf713af18b7534f85cd9402`; XY-C1 run #46848756486 is still in Build XY-C1. TRX verification and artifact upload remain pending.
- Host verification on the same SHA: SkipDBv2 #46848756692 (Configure/build + CTest 59/59), Schedule Restore #46848756502, Process inventory #46848756678, NVRAM #46848756606, AI handoff #46848756569, MiniUPnP #46848756508/#46848756506/#46848756838 and 802.1x #46848756511 are all PASS.
- The MTD host workflow #46847980097 on ancestor `cffbf9ff` passed, including the strict numeric parser regression. The current XY-C1 build on `e54e512d5c7deb9f2cf713af18b7534f85cd9402` includes those unchanged MTD production files. Hardware L4 remains NOT VERIFIED.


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

- Production source `6cf878cd9397ff5111d9d52af92868dfa7bce5ea`: SkipDBv2 build + CTest 59/59, Scheduler Restore, Process inventory, MiniUPnP UDP/NFQUEUE/select and 802.1x PASS.
- NVRAM audit #46850284636 remains IN_PROGRESS; XY-C1 #46850284864 remains IN_PROGRESS at Build with TRX/artifact pending. No L3 claim; physical L4 NOT VERIFIED.
- AI handoff #46850285046 failed its 128 KiB roadmap byte limit; docs-only SHA `f0a1f13bdaee9819e5a88121030e91f0708eb37f` then passed #46851220961 with the roadmap at 126,667 bytes.
- MTD host workflow #46847980097 PASS, including strict numeric parser; current XY-C1 is the outstanding same-source firmware gate.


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

Before context exhaustion, finish each safe slice in one atomic main commit per logical task, inspect exact-SHA Actions, and perform the mandatory end-of-session accuracy checkpoint. Keep the frozen backup untouched; preserve O(1) PID-index lookup behavior; never claim tests or firmware validation without exact evidence.
## Exact first action for the next GPT

1. Fetch live `main` and inspect exact-head `init-mdev-security`, Process lifecycle, handoff validation and any still-pending AliyunDrive run. Do not reuse ancestor results.
2. If CI is green, continue a concrete uncovered SkipDBv2/JFile persistence defect; preserve existing transaction, direct-reopen, parent-stream and PID-index contracts.
3. Continue main-only atomic commits with expected-SHA non-force updates; check exact production-source Build/TRX/artifact before any L3 claim. Keep the backup untouched and physical L4 unverified.
