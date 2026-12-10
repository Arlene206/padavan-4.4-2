

## 2026-12-10 follow-up — Preserve active WISP semantics separately

A follow-up review caught an API-contract regression in the first radio-independent WISP identity change: `get_apcli_wisp_ifname_status()` is also used by manual reassociation and USB-modem selection, which need an ACTIVE APCLI and must continue to treat `radio_x=0` as inactive. The WAN restart/migration paths instead need CONFIGURED identity even after radio-off. The correction on current main `c0e3f5f622dfdd10068755de51f626f5867637b7` separates these contracts: `wireless_apcli_wisp_band_status()` plus `wireless_apcli_wisp_snapshot_status()` remain radio-independent for WAN teardown; new `wireless_apcli_wisp_active_band_status()` and `wireless_apcli_wisp_active_snapshot_status()` keep the old staged radio gate; public `get_apcli_wisp_ifname_status()` uses the active snapshot; `get_apcli_wan_snapshot_status()` continues to use configured identity. The pure-policy regression `test_apcli_wisp_active_resolve_preserves_radio_gate()` covers radio-off short-circuiting and staged read errors. Source guards were updated in the wireless identity, modem WAN and guest-LAN checkers.

Exact-head Actions for `c0e3f5f622dfdd10068755de51f626f5867637b7`: WAN route operation status regression #48478574224: completed/success; XY-C1 Firmware Validation #48478574146: in_progress; Process inventory and lifecycle fail-closed regression #48478574227: in_progress; HTTPD Authentication and Security Regression #48478574221: completed/success; Firewall Startup Stability Regression #48478574209: completed/success; WAN DHCP callback state stability regression #48478574213: completed/success; USB modem WDM/NDIS physical identity stability #48478574884: completed/success; Wireless radio state regression #48478574165: completed/success.

Updated: 2026-12-10 UTC (2026-12-09 America/New_York)

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`.
- Production/checker baseline: `1fe0c6bba4a1496758ba72e1a138920bb3d1972c`; the latest live `main` before this handoff repair is documentation checkpoint `9082be972fb4985a455d5040db4acdf9210a2bf8`.
- Latest production-source commit in this slice: `61bef523790847574258c69fb8cd3ee4cb58092d`; later commits listed below are source-checker corrections and handoff updates.
- Frozen backup branch `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807` (confirmed unchanged at checkpoint; do not modify).
- Work stayed on `main`, using complete trees, one commit per logical slice and non-force `update_ref(expected_sha=...)`. No force push or development branch was used.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.

Before ending every session, inspect live `main` and the immutable backup reference, compare the production/checker baseline and the active task with the live tree, and verify relevant Actions against their exact `head_sha`. Record completed, failed, cancelled and still-pending checks accurately, along with the validation boundary and the next source-level action. A pending check does not block independent work. When all checkpoint facts and the first action remain accurate, explicitly conclude the checkpoint without a file change or no-op commit.

## Active task

This session fixed a concrete AP-client WISP/WAN restart regression and then made all relevant source checks reflect the shared transactional API.

- **Preserve WISP identity across radio-off targets:** manual radio control persists `wl_radio_x`/`rt_radio_x` before restart reconciliation. The previous WISP detector treated the radio target as part of WISP identity, so a just-disabled WISP radio could be misclassified as “not WISP”; reconciliation could then run `full_restart_wan()` and try to restart WAN through the disabled APCLI. Commit `44828d5a79f485a031d7a253e8a3b4a891e5bd6c` makes identity depend on STA mode, WISP selector and SSID, independent of the radio target. The policy regression covers a selected WISP while the radio target is off.
- **Stop WAN when the selected APCLI is unavailable:** commit `73c0da5ac4580cb67c2d0db2d31ae0aa4a567e27` adds explicit tests for a disabled selected radio, peer-band DBDC restart and startup failure; these conditions must choose the WAN STOP action.
- **Read MAN and WISP as one NVRAM generation:** commit `cd963fa6b981b933524fc37d8915b31fd9b0a4cd` replaced separate reads in `check_apcli_wan_reconcile()` with one checked NVRAM transaction. The previous WAN `wan0_ifname` and configured WISP interface are compared only when taken from the same generation.
- **Reuse the same atomic snapshot during WISP migration:** commit `61bef523790847574258c69fb8cd3ee4cb58092d` promotes the helper to `get_apcli_wan_snapshot_status()`, declares it in `rc.h`, and changes `config_apcli_wisp()` to consume that same API. `include_man_without_wisp=1` makes reconciliation always capture MAN; `0` preserves the migration short-circuit when no WISP is configured. Snapshot read/close failures clear both outputs and fail closed.
- Source-checker corrections: `de553a22b9a3748faf2fc7c418d913b0773b49b1` fixes the dedicated wireless checker signature; `8d6fb009202f717cf817f57c3f89faa2fc0e23d8` and `1fe0c6bba4a1496758ba72e1a138920bb3d1972c` align the WAN DNS source checker with the transactional WISP migration API. `1fe0c6...` is the latest code/checker main SHA before this docs-only checkpoint.

## Exact validation state

- Current exact-head SHA `1fe0c6bba4a1496758ba72e1a138920bb3d1972c`: WAN route operation status `#48477251412` PASS; HTTPD Authentication/Security `#48477251416` PASS. The WAN route job ran the WAN DNS checked-read source checker and completed its remaining policy checks successfully.
- Wireless restart NVRAM marker `#48477035596` PASS on checker-corrected descendant `de553a22b9a3748faf2fc7c418d913b0773b49b1`.
- Wireless radio state `#48476980560`, USB modem identity `#48476980169`, USB storage hotplug `#48476980192`, and process inventory/lifecycle `#48476980498` PASS on source SHA `61bef523790847574258c69fb8cd3ee4cb58092d`.
- Exact source SHA `61bef523790847574258c69fb8cd3ee4cb58092d` XY-C1 Firmware Validation `#48476980228` remains `in_progress` at the Build XY-C1 step as of the latest poll; TRX verification and artifact upload have not started. NVRAM transaction boundary audit `#48476980501` completed `success` (all 23 steps passed).
- Earlier failed runs on `61bef...` were checker-contract failures, not reported production-C compile/test failures: wireless marker `#48476980199` was fixed by `de553...`; WAN route `#48476980355` was fixed by `8d6fb...` plus final string/whitespace correction `1fe0c6...`. Use the later exact-head PASS results above.
- The unrelated XY-C1 run `#48476598002` on earlier source SHA `9c9647...` was also still running at last poll; it does not supersede the later source SHA build.
- No physical-router validation was performed. Host policy/source tests do not prove hardware behavior. No completed XY-C1/TRX/artifact result is claimed yet for source SHA `61bef...`.

## Exact first action for the next GPT

1. Poll XY-C1 Firmware Validation `#48476980228` and NVRAM transaction boundary audit `#48476980501`, both attached to source SHA `61bef523790847574258c69fb8cd3ee4cb58092d`. Inspect individual job steps/logs; for XY-C1 distinguish build, TRX verification and artifact upload.
2. If either fails, inspect the exact failing step before changing source; distinguish a source defect from workflow/source-checker drift. Do not repeat the already-fixed WISP identity or MAN/WISP snapshot work.
3. Continue with a bounded callsite review for any remaining code that compares configured APCLI/WISP identity with `wan0_ifname` using independent reads. Do not merge unrelated values into a shared snapshot unless the code actually makes one cross-key decision.

## Verification boundary

- Current production/checker baseline before this docs checkpoint: `1fe0c6bba4a1496758ba72e1a138920bb3d1972c`.
- Radio-off WISP identity source fix: `44828d5a79f485a031d7a253e8a3b4a891e5bd6c`; STOP-action regression commit: `73c0da5ac4580cb67c2d0db2d31ae0aa4a567e27`.
- MAN/WISP same-generation snapshot in reconcile: `cd963fa6b981b933524fc37d8915b31fd9b0a4cd`; public shared API + WISP migration integration: `61bef523790847574258c69fb8cd3ee4cb58092d`.
- Latest WAN source-checker descendant `1fe0c6bba4a1496758ba72e1a138920bb3d1972c`: WAN route #48477251412 PASS; HTTPD #48477251416 PASS.
- Wireless marker #48477035596 PASS on `de553a22b9a3748faf2fc7c418d913b0773b49b1`; Wireless radio #48476980560, USB modem #48476980169, USB storage #48476980192 and process inventory #48476980498 PASS on `61bef...`.
- Exact source SHA `61bef...` XY-C1 #48476980228 and NVRAM transaction audit #48476980501 were pending at checkpoint. No target image/TRX/artifact or physical-router validation is claimed.
- The WAN route and wireless marker failures on the first `61bef...` attempt were stale checker contracts and were repaired; their later exact descendant checks passed. See the current-session section above for run IDs and corrections.
- Keep the distinction between host policy/source validation, target firmware build, TRX/artifact validation and physical-router validation. No L4 claim.

## Exact first action for the next GPT

1. Poll #48476980228 (XY-C1 Firmware Validation) and #48476980501 (NVRAM transaction boundary audit), both on source SHA `61bef523790847574258c69fb8cd3ee4cb58092d`.
2. Inspect any failed step/log, fix only confirmed defects and rerun exact-head checks. If still pending, continue an independent bounded callsite review of cross-key MAN/WISP reads.
3. Do not repeat completed RTL8367C readback, WISP identity or same-generation snapshot audits unless new evidence identifies a regression.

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
