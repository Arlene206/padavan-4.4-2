# Current session handoff — 2026-12-10 UTC

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`.
- Live `main`: `3a7a7a44f6b7d01a5d7f32964048f3a3c9142196`.
- Immutable backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; verified unchanged. Do not modify it.
- Production-source change in this session: `2d92f8614d6fd93bd3e6e440f8c693c664eeb2eb`. Descendants `08135e84d64a5d0e71ee48e3c0bfec4b6eeba8c1` and `3a7a7a44f6b7d01a5d7f32964048f3a3c9142196` respectively fix helper-comment ownership and the workflow's header lookup; neither changes production behavior.
- All changes were committed to `main` as complete Git trees using non-force compare-and-swap updates. No force push or development branch was used.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.

Before ending every session, inspect live `main` and the immutable backup reference, compare the production/checker baseline and the active task with the live tree, and verify relevant Actions against their exact `head_sha`. Record completed, failed, cancelled and still-pending checks accurately, along with the validation boundary and the next source-level action. A pending check does not block independent work. When all checkpoint facts and the first action remain accurate, explicitly conclude the checkpoint without a file change or no-op commit.


## Active task

Fix the 802.1X authenticator startup race in `trunk/user/rc/src/net_wifi.c`.

- `find_wlan_if_up()` scans multiple VIFs through a boolean helper that can collapse a failed interface-flags probe into “down”. The authenticator, however, is bound to the exact main AP VIF: `IFNAME_5G_MAIN` for `rt2860apd` and `IFNAME_2G_MAIN` for `rtinicapd`.
- Commit `63fa1ad95404dbc9deb8b5f8d54b856a1c097f10` added checked exact-main-AP probes before generic VIF discovery. Commit `e427166b513c8cf75a06129fa898f79b0479a32b` added a second checked probe after discovery.
- Review found the remaining TOCTOU case: the main AP could be UP at the first probe, go down during VIF scanning, and leave a guest VIF UP. The second probe would then mark the main AP not-ready and silently skip the authenticator. Commit `2d92f8614d6fd93bd3e6e440f8c693c664eeb2eb` snapshots the first result and fails startup with `ENETDOWN` if an initially-ready main AP is no longer ready after the scan. This leaves the existing restart/boot rollback path responsible for cleanup.
- The pure policy `wireless_radio_main_ap_recheck_status()` is covered by `test_wireless_radio_main_ap_recheck_detects_up_to_down_race()`: stable-UP, UP→DOWN, initially-down, and DOWN→UP cases. The focused source contract verifies both bands' probe/snapshot/recheck/daemon ordering.
- `08135e84d64a5d0e71ee48e3c0bfec4b6eeba8c1` fixes the placement of the helper comments. `3a7a7a44f6b7d01a5d7f32964048f3a3c9142196` fixes the workflow to read the helper from `wireless_radio_policy.h`, not the separate authentication-mode policy header.
- Prior WISP work remains complete: configured identity is kept distinct from active APCLI identity (`d1b0fce160e6d1074d13b7ccf5471f9e28143cc0`); checker alignment is `c0e3f5f622dfdd10068755de51f626f5867637b7`. Earlier same-generation MAN/WISP snapshot work is recorded in the historical handoff below.

## Exact validation state

All run IDs below were checked against their exact `head_sha`.

- Latest main SHA `3a7a7a44f6b7d01a5d7f32964048f3a3c9142196`: Wireless radio state regression `#48481367282` PASS (all steps, including compilation/execution of policy regressions and 802.1X source-contract checks); AI handoff documentation contract `#48481367292` PASS; HTTPD Authentication/Security `#48481367300` PASS; workflow file-size guard `#48481367373` PASS.
- The wireless workflow initially failed on prior head `08135e84d64a5d0e71ee48e3c0bfec4b6eeba8c1` (`#48481196667`) because the new helper assertion accidentally referenced the unrelated `wireless_auth_mode_policy.h` content variable. The workflow-only correction in `3a7a7a44f6b7d01a5d7f32964048f3a3c9142196` reads `wireless_radio_policy.h`; the exact-head wireless rerun `#48481367282` passed.
- Exact production-input SHA `2d92f8614d6fd93bd3e6e440f8c693c664eeb2eb`: XY-C1 Firmware Validation `#48481104260` is still `in_progress`. All pre-build steps through “Verify 802.1x session timer callback declaration” passed; “Build XY-C1” has not completed, and TRX verification/artifact upload are not yet complete. Do not claim L3 until Build, TRX verification and artifact upload all pass for this same production SHA.
- XY-C1 run `#48481367286` on later workflow-only SHA `3a7a7a44f6b7d01a5d7f32964048f3a3c9142196` completed successfully, but the build detector correctly skipped Build, TRX verification and artifact upload because that commit changed workflow logic only. It is not a substitute for the product-input build `#48481104260`.
- No physical-router test was performed. L4 is NOT VERIFIED.

## Exact first action for the next GPT

1. Poll XY-C1 run `#48481104260` on production-input SHA `2d92f8614d6fd93bd3e6e440f8c693c664eeb2eb`. Inspect its exact job and logs. Confirm Build, TRX verification and artifact upload individually; if any fails, fix the confirmed cause and obtain all three on one production-input SHA.
2. While that run is pending, continue a bounded source review of the remaining `net_wifi.c` restart/reload/rollback paths and their boot callsites. Do not repeat the already-fixed WISP identity/snapshot audit or the 802.1X main-AP VIF race audit without new evidence.
3. For the next concrete defect, make a small source + regression slice, run focused GNU89/compatibility checks, commit one complete tree to `main` with a non-forced expected-SHA update, then inspect Actions for that exact commit. Keep independent tasks moving while CI is pending.

## Verification boundary

- Host policy and source-contract validation for the new main-AP race fix: PASS on latest main `3a7a7a44f6b7d01a5d7f32964048f3a3c9142196` (`#48481367282`).
- Product-source XY-C1 validation is still pending on `2d92f8614d6fd93bd3e6e440f8c693c664eeb2eb` (`#48481104260`). A later workflow-only run skipped the production build.
- No TRX/artifact result is claimed for the latest production-input change; no physical-router L4 validation is claimed.

# Cross-session execution mandate

- Continue the same engineering task across GPT conversations using GitHub as durable project state; recover once, then execute instead of repeating completed audits.
- Keep one logical slice in one atomic main commit: create all blobs, one complete tree and one commit, then update main non-forced with the expected parent SHA.
- Before context exhaustion, finish the safe current slice or leave an exact checkpoint with the next source-level action, main SHA, tests, exact-head Actions and remaining validation boundary.
- Do not ask the user what to do next; continue the current engineering objective and move to the next independent task when a relevant check is pending.

## Working constraints

- Only `main` is authorized for development, commits and Actions validation. No development branches or PR-based validation.
- For a multi-file logical slice, create every blob, one complete tree, one commit and one non-forced main update with `expected_sha` set to the parent. Re-fetch main before each write; if it moved, inspect and rebuild against the new head. Never force-push.
- A relevant failed exact-head push check must be triaged. A pending check does not block independent work; record its exact run/SHA and continue.
- Preserve GNU89/toolchain, ABI, protocol, security and configuration compatibility. Host ASan/UBSan does not establish target or hardware behavior.
- Update `dev_log.md`, `SESSION_HANDOFF.md` and `REFACTOR_ROADMAP.md` only for material facts that belong in each record. Preserve historical archives.

---

## 2026-12-09 autonomous maintenance handoff

### Verified repository state at handoff snapshot
- main parent before this handoff-note commit: `ff998b8bbceab7a118d1bc19176b69c919fe542f`
- Latest commit message: `fix(rtl8367c): report LUT enumeration failures`
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14` was not modified during this session. Initial startup restoration checked main and the backup once; no second startup audit was performed.
- All source batches in this session used complete Git trees, one commit per logical task, and non-force `main` updates with `expected_sha`. No force push was used.

### Source fixes completed in this session
- `d4f04719ce73659d1d0bb604cc9b08d6ebfb86cc` — RTL8367C multi-PHY enable rollback: a failed per-PHY MDIO write triggers a whole-switch power-off retry; the original error is preserved and SGMII/RGMII callers now propagate failures.
- `32435b2a938c59f45c57d2e58514a11a098291ff` — switch initialization propagates core init, VLAN and all PVID programming failures; initialization is marked ready only after all hardware setup succeeds.
- `058d6315f5fd1bd02d09d89c16b058c8669ba6b7` — VLAN clear/PVID/member publication status is propagated from hardware callbacks through the switch ioctl.
- `2e0d680e13e9cd48a590027c9a7ef864cf067818` — GNU89 test initializer and source-contract checker fixes for the VLAN and PHY power regressions.
- `18c8e42fd21999ee9ddd4af8e5226fb0437f1887` — VLAN-mode reads/writes, VLAN tag updates and VLAN reset now fail fast and propagate SDK errors.
- `05623f521e1cbdf2d2f6bd74d70ab2601b494a51` — corrected VLAN tag and ioctl source-contract matching.
- `ba9ab9fe1f1352d8c50e8e511994d6cda0e76115` — VLAN dump stops before reading an uninitialized config after a failed hardware read.
- `7ccbb448da47a8c9052bf879f587bce2877af986` — PHY status read errors are returned instead of printing uninitialized link/speed/duplex values.
- `cf049db963b997604e722e07a57c7ffcc0ceb228` — corrected the VLAN/PHY ioctl regex guards in the regression checker.
- `17e713ae2f1b796ae9d843ceb2daac59a46d1192` — L2 table clear/add/delete and port-mirror ioctl operations return their SDK status.
- `d49347e87168a4c204d4032d170afe4956c6a936` — PHY register read/write and PHY test-mode ioctls propagate MDIO/API errors.
- `91f93ce1a598537d2b80b9a65da6b55cb29465c0` — QoS priority-map and queue-weight writes validate queue indexes and stop before using uninitialized getter output.
- `7b372ab2b4f584eff38ccf945eade0b2cb0fc102` — remaining RTL8367C QoS handlers return/check SDK statuses; ioctl dispatch now preserves these errors.
- `4524fbd47efdaee5aae0044406cd1f149ee51988` — IGMP snooping configuration and trunk setup use ordered fail-fast operations; added GNU89 regression tests for step ordering and exact first-error preservation.
- `801884d280fdc5452d79cfb85830b529f77a11ba` — per-port and summary MIB dumps stop on failed reads and do not clear counters after a partial dump.
- `d076ff799b15eed2b50b754c81781e8902f3415e` — corrected MIB C-string escapes and regex guards.
- `ff998b8bbceab7a118d1bc19176b69c919fe542f` — LUT enumeration treats only `RT_ERR_L2_ENTRY_NOTFOUND` as normal end-of-table and reports other read errors.
- A rate-limit/SMI register status-propagation patch was attempted after the LUT fix, but it is not present in the checked parent tree; do not assume it landed. Reassess before retrying.

### CI snapshot (exact commit SHA queries)
- `4524fbd47efdaee5aae0044406cd1f149ee51988`: XY-C1 Firmware Validation: in_progress (#48462122667); RTL8367C VLAN apply status regression: completed/success (#48462122961); RTL8367C PHY power failure recovery: completed/success (#48462122835); GitHub Actions Workflow File Size Guard: completed/success (#48462122960); AI handoff documentation contract: completed/success (#48462122858); RAETH TRGMII calibration timeout regression: completed/success (#48462122856); HTTPD Authentication and Security Regression: completed/success (#48462122983); NVRAM transaction boundary audit: completed/cancelled (#48462122731); Switch CLI ioctl failure-status regression: completed/success (#48462122789)
- `801884d280fdc5452d79cfb85830b529f77a11ba`: HTTPD Authentication and Security Regression: completed/cancelled (#48462292585); Switch CLI ioctl failure-status regression: completed/success (#48462292963); RAETH TRGMII calibration timeout regression: completed/success (#48462292384); NVRAM transaction boundary audit: completed/cancelled (#48462292369); RTL8367C VLAN apply status regression: completed/failure (#48462292301); RTL8367C PHY power failure recovery: completed/success (#48462292310); XY-C1 Firmware Validation: completed/failure (#48462292129)
- `d076ff799b15eed2b50b754c81781e8902f3415e`: HTTPD Authentication and Security Regression: completed/success (#48462382230); RTL8367C VLAN apply status regression: completed/failure (#48462382268); RTL8367C PHY power failure recovery: completed/success (#48462382316); NVRAM transaction boundary audit: completed/cancelled (#48462382186)
- `ff998b8bbceab7a118d1bc19176b69c919fe542f`: RTL8367C VLAN apply status regression: completed/failure (#48462507603); RAETH TRGMII calibration timeout regression: completed/success (#48462507019); XY-C1 Firmware Validation: in_progress (#48462507509); RTL8367C PHY power failure recovery: completed/success (#48462507061); HTTPD Authentication and Security Regression: completed/success (#48462507104); Switch CLI ioctl failure-status regression: completed/success (#48462507163); NVRAM transaction boundary audit: completed/success (#48462507183)
- The regression workflows compile C policy tests as GNU89 with `-Wall -Wextra -Werror` and ASan/UBSan, then run source-contract checks. Do not interpret those as a complete firmware/kernel build.
- During development, some exact-SHA runs failed on test fixture initializers or over-escaped Python regexes. Those checker/fixture defects were subsequently corrected in later commits above; retain the historical failures in mind when reviewing individual run records.
- The earlier experiment `db74a59e2f005973d2c017acf46374157ffa200a` changed monitor-resume behavior contrary to the handoff's fail-closed rule. It was immediately reverted by `8d945c8e792894db6e5926bca3e6cb6052196c69`; no such behavior change remains.

### Exact first task for the next session
1. Fetch current `main` and exact-SHA Actions for the parent commit above and the handoff-note commit immediately after it. Resolve any FAIL before expanding the driver audit; PENDING runs do not block independent review.
2. Continue auditing `rtk_hal.c` and `sw_ioctl()` for SDK calls whose status is ignored or whose output is read before a successful getter. Check the current tree first: another session may have landed the rate/SMI patch or other concurrent work.
3. Keep the frozen backup unchanged. Do not revisit the already completed WAN monitor, DBDC APCLI rollback, PVID-order, or switch-initialization audits unless a new regression demonstrates a defect.

### Validation limits
- No physical-router validation was performed in this session.
- No full target firmware/kernel cross-build was established by these source-regression workflows.
- The userland `/dev/rtl8367` control backend was not conclusively found/mapped during the bounded search; avoid claiming these kernel-side ioctl fixes cover an unverified alternate backend.

### Recent main history snapshot
- ff998b8bbceab7a118d1bc19176b69c919fe542f fix(rtl8367c): report LUT enumeration failures
- d076ff799b15eed2b50b754c81781e8902f3415e test(rtl8367c): correct MIB guard escapes
- 801884d280fdc5452d79cfb85830b529f77a11ba fix(rtl8367c): propagate MIB counter read failures
- 4524fbd47efdaee5aae0044406cd1f149ee51988 fix(rtl8367c): propagate IGMP and trunk failures
- 7b372ab2b4f584eff38ccf945eade0b2cb0fc102 fix(rtl8367c): propagate QoS ioctl failures
- 91f93ce1a598537d2b80b9a65da6b55cb29465c0 fix(rtl8367c): guard QoS queue updates
- d49347e87168a4c204d4032d170afe4956c6a936 fix(rtl8367c): propagate PHY register ioctl failures
- 17e713ae2f1b796ae9d843ceb2daac59a46d1192 fix(rtl8367c): propagate L2 and mirror ioctl failures
- cf049db963b997604e722e07a57c7ffcc0ceb228 test(rtl8367c): correct VLAN ioctl regex guards
- 7ccbb448da47a8c9052bf879f587bce2877af986 fix(rtl8367c): propagate PHY status read failures
- ba9ab9fe1f1352d8c50e8e511994d6cda0e76115 fix(rtl8367c): propagate VLAN dump read failures
- 05623f521e1cbdf2d2f6bd74d70ab2601b494a51 test(rtl8367c): align VLAN tag status contract
- 18c8e42fd21999ee9ddd4af8e5226fb0437f1887 fix(rtl8367c): propagate VLAN control ioctl failures
- 2e0d680e13e9cd48a590027c9a7ef864cf067818 test(rtl8367c): fix regression guards for GNU89
- 058d6315f5fd1bd02d09d89c16b058c8669ba6b7 fix(rtl8367c): propagate VLAN apply failures
