# Cross-session execution mandate

This repository is developed continuously across GPT conversations. Recover once, read this handoff and cited records, then execute source-backed work; do not stop at audit. Make small logical changes and atomic commits on main. Before context exhaustion, finish a safe slice, verify the exact SHA and leave the next actionable task. Do not ask the user what to do next.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`.
- Development branch: `main` only.
- Current `main` checkpoint: `63e344767ef62f6615fc1cddf87cdadd0766a1df` (production source and test descendants of `bbbf53080a402b5d3827d8d8cbceef00a6f02b7b`; final source commit adds the missing watchdog policy header include in `net_wifi.c`). Exact Process lifecycle `52043588497` PASS (156/156), Wireless radio state `52043588457` PASS (26/26), watchdog signal lifecycle `52043588534` PASS (17/17), and NVRAM transaction audit `52043588486` PASS (25/25). XY-C1 `52043588469` and both-board DBDC `52043588507` are IN_PROGRESS; no firmware L3 claim for this SHA yet.
- Closed legacy PR #1 audit is complete: its HMAC helper/OpenSSL 3 EVP_MAC path and CA trust-store staging are already present on `main` in more complete, hardened form; do not port the divergent PR branch.
- Temporary-radio shutdown fix `96db3124c412adefc89d8843d52d26c004cd492c` is validated by exact `lan-bridge-init-waits` run `52038890837` on checker follow-up SHA `3896157469e9ac764f6e12cd73c851fd202eed77` (PASS). All three GNU89 ASan/UBSan regression executables and both Python integration/source checks passed. The first bridge run `52038728996` failed only at two stale checker assertions; checker-only correction `3896157` made the exact rerun green.
- Exact Process fail-closed run `52038728807` on production SHA `96db312` passed its first 128 steps and found a stale LAN bridge contract at checker line 2302. Checker-only correction `6b8c90d3ca5fbdbbe3e621fd2ae272b884edb954` now asserts the `bridge_setup_status` + `radio_quiesce_status` merge and both band cleanup calls. Exact Process rerun `52039254036` on `6b8c90d` completed SUCCESS.
- Exact production SHA `96db3124c412adefc89d8843d52d26c004cd492c` has now passed DBDC cross-build run `52038728718` for both JCG-836PRO (`BOARD_MT7615_DBDC`) and JCG-Q10Pro (`BOARD_MT7915_DBDC`), and XY-C1 run `52038728750` including Build XY-C1, TRX output verification and artifact upload. Firmware L3 is verified for `96db312` itself; physical-router L4 remains unverified.
- DHCP renew namespace production fix `ac2c44e915e593ce5a3f81db55ab7bb5a989f91e` is validated by exact WAN DHCP callback run `52040177390` (SUCCESS). Its GNU89 ASan/UBSan NVRAM policy compile/run and `check_lan_dhcp_deconfig.py` identity/error-gate/prefix/snapshot source-order checks passed.
- On exact `ac2c44e`, Process lifecycle `52040177223`, NVRAM transaction audit `52040177051`, WAN DHCP callback `52040177390`, XY-C1 Build/TRX/artifact `52040177088`, and both DBDC board builds `52040177318` all completed SUCCESS. Firmware L3 is verified for `ac2c44e` itself.
- Frozen backup: `backup/pre-plugin-overhaul-2026-11-14` at `72f4f157a084f8184b9597ca5bf334b8080e5807`; it is read-only and must not be changed.
- Do not create feature branches, temporary branches, PRs, or force-pushes.

## Engineering baseline and changes completed in this work series

1. DHCPv6 callback error precedence — commit `70c38bcf85aabf557b98180bb1c21129013b27f3`.
   - Path: `trunk/user/rc/src/net_wan6.c`, function `dhcp6c_main()`.
   - A failed callback-settings snapshot or failed LAN/DNS lease publication could previously be masked by a later session-unlock failure.
   - The code now captures/normalizes the unlock errno separately, logs cleanup failure, and preserves the first snapshot/lease errno via `dhcp6c_callback_primary_errno()`. If callback work succeeded but unlocking fails, that cleanup failure remains fatal.
   - Regression coverage uses the shared primary-errno helper in `trunk/user/rc/src/tests/dhcp6c_callback_generation.c`; the WAN callback source contract is in `scripts/check_dhcp6c_start_presence.py`.

2. DHCPv6 malformed IA lifetime handling — commit `a4452a0cdbfd998f2b6fbe1f23fe91b2bc844724`.
   - Paths: `trunk/user/busybox/busybox-1.24.x/networking/udhcp/dhcp6c_ia.c`, `dhcp6c_ia_policy.h`, `tests/dhcp6c_ia_publication_policy.c`, and `scripts/check_dhcp6c_ia_publication.py`.
   - The shared IA_NA/IA_PD option parser now discards only the malformed IAADDR/IAPREFIX option when preferred lifetime exceeds valid lifetime, rather than reporting a local `EINVAL` and asking the Reply path to retry the entire packet.
   - GNU89 policy regression cases cover finite, equal, zero, infinity and malformed lifetime combinations.

3. Callback early-exit unlock diagnostics — commits `cae05499f0200491ba8aa4fb46f20ce1c1b92257` and `9e76f093030b125c180b49eadfa58ca3d981baff`.
   - The stale-generation and non-DHCPv6 branches in `dhcp6c_main()` now report failed session unlocks and normalize an empty errno to `EIO`.
   - The source checker validates both early-exit ordering and exact diagnostic strings.

4. Stale DHCPv6 DUID cleanup — commit `62ee71a7f106e6f607a13c1dfaf06888589c91e7`.
   - Path: `trunk/user/rc/src/net_wan6.c`, WAN IPv6 start preparation before optional WAN-MAC override.
   - BusyBox `get_duid(DUID_FILE,...)` reuses any existing DUID file before examining the current hardware identity. Removing the previous file only inside a valid-MAC-override branch left a stale identifier reusable after override removal/invalidity.
   - The bounded, symlink-safe staged unlink now happens before the optional override branch; startup aborts on unlink failure. A config-file regression covers removal of a prior identifier and idempotent missing-file cleanup.

5. Detached daemon rollback regression — commit `d693307ba366fbbdf16fe32b8894e46820254f21`.
   - Path: `trunk/user/rc/src/tests/detached_daemon_start_policy.c`, test `test_pptpd_recovery_keeps_primary_errno_when_child_remains()`.
   - The test now declares and asserts the separate stop errno and uses `detached_daemon_start_rollback_with_ops_and_errno()`, preserving the primary startup error while proving the child remains registered/running on stop failure.
   - This corrected a real regression-binary compile failure; subsequent checker fixes aligned the source contract with the errno-aware caller.

6. CI-only source-checker corrections:
   - `02c5fae854c5b74400388cc2e0247979a6d4fa56` and `f56236454583aa20233aca2ae6b5b2dc86002703`: update the LAN IAPP ordering contract and normalize C macro line-splices in the IPv6 checker.
   - `52d9acabeb0b4fe8f0a1f4b636f879113240f0d3`: replace a double-escaped newline boundary in the detached-daemon test checker.
   - `f95cd5ad8423d49ac3295f1fe683ee7221f1940f`: expect the errno-aware grace rollback helper.
   - `599f328cf0b36661c8cd5320f03cf0b563128c50`: align LAN PID stop errno checking with the captured `signal_errno`.
   - `44e6c8f913abacbbcbc9701ad7ea57dc62d0a76d`: align DHCPv6 callback primary-error checking with `dhcp6c_callback_primary_errno()`; align firmware stop errno checking with `rc_service_lifecycle_restore_errno()`.
   - Previous checker-only corrections are recorded in the commit history; current exact-head failures are tracked below.

7. Callback retained-lock audit:
   - Existing fault-injection coverage in `dhcp6c_callback_generation.c` addresses retained descriptor reuse, unowned poison rejection, failed-unlink lock retention, waiter exclusion and successful generation recovery.
   - No further retained-lock defect was established in the prior investigation. Do not repeat it without new source or CI evidence.

## Active task

1. USB printer first-errno production fix: `ff3e2ac758a887b85ccba04e9b61b2af7cb8669a`; per-daemon errno isolation preserves u2ec/lpd/p910nd stop errno independently. Exact XY-C1 run `52033300845` passed firmware build, TRX verification and artifact upload for `ff3e2ac` (L3 verified for that exact source SHA).
2. Storage hotplug checker correction `93f9bdfc118a3540b3ca8bea60db7c8a23a52bd4`; exact run `52034017273` PASS.
3. Process checker corrections `d374870`, `dbc7bdb`, `147e737`, `fc85ba9`, `384e82a`, `44ec588`, and `6b8c90d`. Exact Process fail-closed run `52037981273` on `44ec588` PASS. The initial `52038728807` on production `96db312` exposed a stale bridge-gate matcher at line2302; exact checker follow-up run `52039254036` on `6b8c90d` completed SUCCESS.
4. Guest-radio activation production fix `f7e05732dcc4fba803b5b7f36b0e2d846aa32d37`: both bands route unreadable radio/mode policy to fail-closed guest rollback; radio-OFF/non-AP mode remains a no-op only when guest VIF is confirmed DOWN; UP/UNKNOWN VIFs are cleaned up. The 2.4GHz mode-read error records `mode_status`. Corrected Wireless Radio State run `52036661345` on `1b961be100a4fa6ccf2e9b80d365639d330607c6` PASS; blocked-policy rollback and watchdog negative-errno contracts passed.
5. DBDC workflow `52033300944` retry attempt 2 completed SUCCESS. Development-log rotation `c1e3b36e179f51d98b95a5cde8d30933aecac8f3` archived 101 complete dated records to `docs/dev-log/2026/12/part-086.md`.
6. Legacy closed PR #1 audit: HMAC signing helper uses current OpenSSL 3 EVP_MAC with streaming/zeroization and dedicated regression coverage; CA bootstrap has stronger validation/atomic publication and caller error propagation on main. The old PR branch is superseded; no port needed.
7. Temporary radio-main cleanup is now part of the LAN bridge fail-closed prerequisite for both bands. Regression covers positive status, negative errno, missing errno, first-error precedence and the final bridge-up block. Exact bridge suite `52038890837` on `3896157` PASS; three GNU89 ASan/UBSan binaries plus DHCP-stop and source-order integration checks succeeded. Initial stale checker failure `52038728996` on `96db312` was corrected in `3896157`.
8. Watchdog Wi-Fi notification recovery — production commit `fa4c30e129343c70d11de918972ab9fcfabe54f2`. `notify_watchdog_wifi()` now returns errno-style status, restarts the daemon only through its tri-state/readiness gate when the PID-file identity is absent/stale, and retries the exact band signal against the new PID/start-time identity. Manual radio/guest ON transitions abort before NVRAM/runtime mutation unless notification succeeds. Policy regression and Process source-order checks passed; later watchdog workflow checker fixes are recorded below.
9. Manual radio-toggle readiness gate — production commit `bbbf53080a402b5d3827d8d8cbceef00a6f02b7b`. `manual_toggle_radio_operation()` previously discarded the result of `notify_watchdog_wifi()` and could activate radio while watchdog state notification had failed. It now requires confirmed notification for ON before either radio-control call; OFF remains allowed even when notification fails. Added GNU89/ASan/UBSan coverage for ON/OFF and invalid selectors, plus Process, watchdog and Wireless source-order assertions. The exact `bbbf` XY-C1 `52042795822` and DBDC `52042795765` builds exposed a real compile/link defect: `net_wifi.c` used a `static inline` policy helper without including its header (implicit declaration + undefined reference).
10. Firmware build dependency correction — production commit `63e344767ef62f6615fc1cddf87cdadd0766a1df` adds `#include "watchdog_signal_policy.h"` to `net_wifi.c`, making the helper visible to the translation unit. Exact current-SHA Process `52043588497` PASS (156/156), Wireless radio `52043588457` PASS (26/26), watchdog signal `52043588534` PASS (17/17), and NVRAM audit `52043588486` PASS (25/25). XY-C1 `52043588469` was still at Build XY-C1 (56/63 workflow steps) and DBDC `52043588507` had both board builds at Cross-build firmware (8/14 each) at last poll. Do not claim firmware L3 until XY Build, TRX verification, artifact upload and both DBDC board builds all PASS on this exact SHA.
- Historical firmware L3 is verified for production SHA `96db3124c412adefc89d8843d52d26c004cd492c` by exact XY-C1 Build/TRX/artifact run `52038728750` and DBDC cross-build `52038728718`; this does not establish L3 for later source commits.
10. DHCPv6 IA checker follow-up `fee7d3a9c969128f0c7c51e508b8e69d59f96b23` fixes mixed coordinate spaces when checking source offsets (`ifindex_close` now comes from the same compacted source as the other offsets). Exact run `52024447515` completed SUCCESS; no production source changed in that checker-only commit.
- Physical-router L4 NOT VERIFIED. Complete local C/Python suite NOT RUN; remote Actions are validation evidence.


## Verification boundary

- Prior exact PASS: Firewall `52030565631` (`dd3f14a`); PID1 `52031319289` (`b71f056`); SSH `52031583511` (`607bc9c`); networkmap `52031695061` (`1cf014c`); detect_internet `52032122213` (`0c7e043`); LLTD `52032343756` and ESRCH `52032343784` (`82d4b09`).
- Storage hotplug exact `52034017273` on `93f9bdf` PASS.
- USB printer production SHA `ff3e2ac758a887b85ccba04e9b61b2af7cb8669a`: exact XY-C1 `52033300845` passed firmware build, TRX verification and artifact upload.
- DBDC retry attempt 2, run `52033300944`, completed SUCCESS.
- Process inventory `52036192726` on `fc85ba9` PASS. Process fail-closed run `52037981273` on exact `44ec588f76ab13f34a9fbd951bfbfe4881341ef0` completed SUCCESS, validating the ordered VPN launch/errno-capture/diagnostic/aggregate contract.
- Wireless Radio State `52036661345` on exact `1b961be100a4fa6ccf2e9b80d365639d330607c6` PASS. The earlier `52036441468` failure on `c58339f` was superseded by the corrected blocked-policy rollback/state-probe contract.
- Temporary-radio bridge safety production SHA `96db3124c412adefc89d8843d52d26c004cd492c`: initial `lan-bridge-init-waits` run `52038728996` failed at checker line 111 after all three GNU89 ASan/UBSan C executables and the LAN DHCP-stop integration check passed. Two stale `bridge_setup_status` literals were corrected in checker-only commit `3896157469e9ac764f6e12cd73c851fd202eed77`; exact `lan-bridge-init-waits` rerun `52038890837` on that SHA completed SUCCESS, and AI handoff contract `52038890833` also completed SUCCESS.
- Exact Process fail-closed run `52038728807` on production `96db312` completed FAIL at step 129, checker line 2302, after 128 preceding checks passed. This was a stale `bridge_setup_status` expectation. Checker-only commit `6b8c90d3ca5fbdbbe3e621fd2ae272b884edb954` updates the contract to validate the `bridge_required_status` merge; exact Process rerun `52039254036` on that SHA completed SUCCESS.
- DBDC cross-build `52038728718` on exact production SHA `96db3124c412adefc89d8843d52d26c004cd492c`: JCG-836PRO and JCG-Q10Pro jobs completed SUCCESS.
- XY-C1 firmware validation `52038728750` on the same exact SHA `96db3124c412adefc89d8843d52d26c004cd492c`: Build XY-C1, Verify TRX output, and upload-artifact all completed SUCCESS. Firmware L3 verified for this SHA.
- DHCP renewal namespace fix exact WAN callback run `52040177390` on `ac2c44e915e593ce5a3f81db55ab7bb5a989f91e` completed SUCCESS. The GNU89 ASan/UBSan NVRAM policy regression and `check_lan_dhcp_deconfig.py` source-order checker both passed.
- Exact `ac2c44e` Process lifecycle `52040177223`, NVRAM transaction audit `52040177051`, WAN DHCP callback `52040177390`, XY-C1 Build/TRX/artifact `52040177088`, and DBDC both-board builds `52040177318` all completed SUCCESS; L3 is verified for `ac2c44e`.
- DHCPv6 IA publication checker correction `fee7d3a9c969128f0c7c51e508b8e69d59f96b23`: exact run `52024447515` completed SUCCESS. The correction keeps source offsets in one compacted coordinate space; it changed the checker only, not production firmware inputs.
- Physical-router L4 NOT VERIFIED; complete local C/Python suite NOT RUN.


## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.

Before ending a session, inspect the live main ref, relevant exact-head Actions, current handoff, active task and verification boundary. Record any material state change and the first actionable next task. A relevant exact-head Action changing from PENDING to PASS/FAIL is checkpoint information. If all checkpoint facts and the first action are already accurate, explicitly conclude the check with no file change and no commit; do not create a no-op commit. If a handoff edit is needed, update it in the same atomic commit as related work where practicable.

## Exact first action for the next GPT

Poll the exact current production-source SHA `63e344767ef62f6615fc1cddf87cdadd0766a1df`: XY-C1 run `52043588469` and DBDC run `52043588507`. Process `52043588497` PASS (156/156), Wireless radio `52043588457` PASS (26/26), watchdog signal `52043588534` PASS (17/17), and NVRAM audit `52043588486` PASS (25/25). At the last poll XY-C1 was at Build XY-C1 (56/63 steps) and both DBDC board jobs were at Cross-build firmware (8/14 each); their job logs were not downloadable while in progress. The prior `bbbf530` firmware build failure was an undefined reference caused by the missing static-inline header include; source correction is in `63e344`. Do not claim L3 until XY Build/TRX/artifact and both DBDC board builds all PASS on `63e344`. Continue an independent caller-backed P1 task while builds run; don't repeat closed PID 1, stop-services or WDS/APCLI/DBDC audits.
- Firmware L3 has been verified separately for USB printer SHA `ff3e2ac` and temporary-radio bridge SHA `96db312`; this does not transfer to later commits.
- Process bridge gate follow-up `52039254036` on `6b8c90d`, bridge suite `52038890837` and AI handoff `52038890833` on `3896157` all PASS. Legacy PR #1 audit is complete; do not repeat it.
- Physical-router L4 NOT VERIFIED; complete local C/Python suite NOT RUN.


## Standing rules

- Modify source, add or extend the focused regression, commit one logical slice atomically, then inspect Actions for that exact SHA. If PASS, continue. If FAIL, read the job log and correct the cause. If PENDING, continue independent work.
- Every multi-file change must be assembled as a complete Git tree and a single commit; each logical change lands as one atomic main commit, never as file-by-file half-state commits.
- Re-fetch main immediately before every write. Use the expected SHA with non-forced update. On rejection, inspect the live ref and rebuild on the new parent; never force.
- Do not create or use branches/PRs. Never modify the frozen backup.
- Keep `SESSION_HANDOFF.md` as one current checkpoint. The checkpoint is mandatory, but document edits are made only for materially changed next-session facts; no no-op commits.
- Do not log routine recovery or repeated polls. Add a concise newest-first dev-log entry for coherent engineering/checker milestones.
- Do not claim tests, commits, Actions, firmware builds, artifacts or hardware checks unless they actually completed.
- User direction prioritizes implementation over repeated audit, planning and documentation. The next GPT should start with exact-head CI triage above, then move into code promptly.

