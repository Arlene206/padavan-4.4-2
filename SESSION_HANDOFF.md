# Cross-session execution mandate

Continue autonomous implementation on `main` only. Startup recovery, branch inventory and protected-backup checks have already been completed. Do not repeat them without drift evidence. Work from the current repository state and implement confirmed defects with regression tests.

For every logical source slice: create all blobs, one complete Git tree and one atomic main commit; update `main` with `force=false` and `expected_sha` equal to the fetched parent. Before context exhaustion, complete the safe slice and preserve an accurate handoff. Never create partial per-file commits, force-push, or modify the protected archival branch. Check GitHub Actions for the exact resulting SHA. PENDING checks do not block independent work. Never claim a compile, firmware build, CI result or hardware validation unless it was observed.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`.
- Main immediately before this handoff checkpoint: `ecfc39944d5eef71e3b88ecfae1dea4c1873d8ee`. The next session must fetch the live main ref before doing anything.
- Protected archival backup: `backup/pre-plugin-overhaul-2026-11-14` at `72f4f157a084f8184b9597ca5bf334b8080e5807`. Do not modify it.
- Keep changes on main, in small logical commits, with expected-SHA non-force ref updates.
- Startup protocol and one-time recovery are complete; do not re-audit completed recovery work.

## Completed implementation in this session

### Main AP bridge-attach rollback

- Source/test/workflow commit: `5dfcaa1adfcc08ddd6aa7a8329dd76a9f491b559` — `fix(wifi): roll back AP when bridge attach fails`.
- Workflow contract correction: `4ca1d84ebe6a596a2d68d7955be37650c65460ea` — `test(wifi): read radio policy in AP rollback contract`.
- Confirmed defect: the 5 GHz and non-MII 2.4 GHz normal AP startup paths could raise the main AP VIF, fail to attach it to `br0`, report startup failure, and leave that VIF administratively up outside the LAN bridge.
- `wireless_bridge_membership_record()` now returns its checked status. Both normal AP startup paths gate subsequent work on the main VIF attach result and immediately compensate on failure.
- The compensation uses `wireless_stop_interface()`: the interface-down request must be confirmed before the bridge detach is attempted. The original bridge-attach error remains the primary result; rollback failure is separately logged.
- RT3352 MII startup already has its own `start_inic_mii()` fail/rollback path and was not changed.
- Added `wireless_radio_bridge_attach_failure_rollback()` policy and `test_main_ap_bridge_attach_failure_rolls_back_interface()` regression coverage for the success no-op, preservation of the attach error, successful compensation, and compensation failure.
- Extended the Wireless radio state workflow source contract to require the ordered 5 GHz and 2.4 GHz rollback paths and the interface-down-before-detach helper.

### Wireless restart stop-failure and startup rollback recovery

- Source slice A: `5df1a9c4cc44d03e336d25c2818a0c32e1ba9e41` — `fix(wifi): shut down partial stop-failure restores`. A failed stop can leave an arbitrary subset of AP/WDS/APCLI interfaces down. The old rollback restored interfaces sequentially but could leave a partially reactivated band running when one restoration failed. The new `wireless_restart_restore_after_stop_failure()` policy compensates by shutting the whole band down again; if that cleanup also fails, it invokes the explicit guest-isolation fail-closed path. All affected 2.4/5 GHz and DBDC peer rollback callers use the wrapper.
- Source slice B: `d51cbd3be73ae413caf1119cd0a44aaaf4b1be1e` — `fix(wifi): retry full shutdown after startup failure`. Startup rollback previously attempted a full-band stop only once after an AP/WDS/APCLI or authenticator startup error. If it failed, a non-guest interface could remain active while the caller only applied guest-specific fail-closed handling. `wireless_restart_stop_band_with_retry()` now retries the full-band stop once and reports success only when the retry confirms shutdown; if both attempts fail, the first failure remains the returned status and the existing fail-closed path remains active.
- Tests: `wireless_restart_policy.h` adds the restore/stop/fail-closed and first-stop/retry status policies; `tests/wireless_restart_policy.c` covers successful restoration, failed restore with confirmed full stop, failed full stop escalation, invalid callback tables, retry success, and retry failure with first-error preservation.
- Workflow follow-ups corrected only stale source-contract expectations after the implementation changed the cleanup call sites: `ad095fd737f8821c33055ca05f0cefde27ae4660`, `b6acc09e861fcf60f229a7f9b7f89eaaff1ee7f3`, `2a523823f7756a89e887279f385b827c94009fa1`, and `6e1fca5dcf606429d4966b2b250ad11e8d27a7b7`. No production source was changed by these contract-only descendants.

## Active task

The active verification boundary is the full-band wireless stop-retry implementation on production source SHA `d51cbd3be73ae413caf1119cd0a44aaaf4b1be1e`:
- Poll the exact-source Wireless DBDC production cross-build run `51846326014` (MT7615 and MT7915) and XY-C1 firmware run `51846326010`. At the last poll both were IN_PROGRESS in their compile/build steps. Inspect final job conclusions and logs; do not treat a host-only workflow-only check as an L3 build.
- The workflow-only descendant `6e1fca5dcf606429d4966b2b250ad11e8d27a7b7` corrected the wireless radio-state startup rollback source matcher. Its exact Wireless radio state regression, HTTPD security, AI handoff documentation, and workflow-size checks PASS; its XY-C1 validation was a host-only run with Build/TRX/artifact steps SKIPPED because the commit only changed a workflow file.
- After resolving the pending firmware checks, continue a distinct caller-backed P1 RC/service lifecycle or network/router-state review. Do not reopen the already completed normal AP bridge-attach, WDS/APCLI, WAN6, or the wireless rollback slices above without new reproducible evidence.
- Keep all implementation on main with complete atomic Git trees and expected-SHA non-force updates. Do not touch the protected backup.

## Exact-SHA verification

### Current wireless rollback source and checker lineage

- `ad095fd737f8821c33055ca05f0cefde27ae4660` is the workflow-contract follow-up for source SHA `5df1a9c4cc44d03e336d25c2818a0c32e1ba9e41`. Exact Wireless restart regression run `51846003038` PASSed, including the C policy regression and the new partial-stop rollback source contract. Workflow-size guard `51846003061`, AI docs `51846003062`, and HTTPD security `51846003100` were checked; the HTTPD result at the checkpoint was still pending and must not be represented as pass here.
- `d51cbd3be73ae413caf1119cd0a44aaaf4b1be1e` contains the startup full-band stop retry source, policy, tests, and workflow assertion. Its first exact Wireless restart run `51846326003` and Wireless radio state run `51846325994` failed in later Python source contracts after the focused C policy regression had passed. The failures were stale checker expectations for the wrapped cleanup operations, not evidence of a C test failure.
- Contract corrections were made in atomic workflow-only descendants. `b6acc09e861fcf60f229a7f9b7f89eaaff1ee7f3` corrected the expected initial+retry call count; `2a523823f7756a89e887279f385b827c94009fa1` updated the remaining restart cleanup expectations. Exact Wireless restart run `51846439399` on `2a523...` PASSed; its AI handoff `51846439377`, workflow-size guard `51846439327`, and HTTPD security `51846439296` also PASSed.
- `6e1fca5dcf606429d4966b2b250ad11e8d27a7b7` corrected the corresponding startup cleanup matcher in `.github/workflows/wireless-radio-state.yml`. Exact Wireless radio state run `51846645857` PASSed, as did HTTPD `51846645774`, AI handoff `51846645813`, and workflow-size guard `51846645894`.
- Exact production-source DBDC run `51846326014` still had MT7615 and MT7915 cross-build jobs IN_PROGRESS at the last poll. Exact production-source XY-C1 run `51846326010` still had Build XY-C1 IN_PROGRESS. No L3 claim is made until Build, TRX verification, and artifact upload all PASS on one exact production source SHA.
- The XY-C1 run `51846645803` on workflow-only SHA `6e1fca5...` completed SUCCESS as host-only validation; Build XY-C1, TRX verification and artifact upload were SKIPPED. It is not a production firmware build.


### Source commit `5dfcaa1adfcc08ddd6aa7a8329dd76a9f491b559`

- The C wireless radio/interface policy regression compiled and ran successfully; it printed `Wireless radio and interface lifecycle policies: PASS`.
- First Wireless radio state workflow run `51839475331` FAILED later in its Python source-contract step because the newly added assertion used `policy` and `test`, which in that block refer to the guest-schedule files rather than the radio policy header/test.
- This was a test-harness variable-scope defect, not a production or C policy-test failure. The source assertion was corrected in the next commit to read dedicated `radio_policy` and `radio_test` files.
- Other observed runs on this SHA passed: Wireless restart marker `51839475316`, AP/router checked-consumer regression `51839475283`, iNIC signal lifecycle `51839475288`, watchdog signal lifecycle `51839475294`, USB modem physical identity `51839475277`, HTTPD security `51839475326`, AI handoff docs `51839475297`, workflow size guard `51839475212`, process lifecycle inventory `51839475305`, process inventory/fail-closed `51839475298`, and NVRAM transaction audit `51839475269`.
- At the last poll, XY-C1 validation `51839475299` and Wireless DBDC production cross-build `51839475309` were still IN_PROGRESS. DBDC contains separate MT7615 and MT7915 board jobs. Poll their final results before treating either target build as verified.

### Workflow correction commit `4ca1d84ebe6a596a2d68d7955be37650c65460ea`

- Wireless radio state regression `51839609978`: PASS, including the new bridge-attach regression and source contract.
- GitHub Actions workflow file size guard `51839610000`: PASS.
- AI handoff documentation contract `51839610005`: PASS.
- HTTPD authentication/security regression `51839609995`: PASS.
- XY-C1 run `51839609997` completed SUCCESS as a host-only validation. The firmware build, TRX verification and artifact upload steps were SKIPPED because this workflow-only follow-up commit contained no production firmware input change; do not count this as an L3 build.

## Verification boundary

- The focused wireless restart C policy regression and the added rollback policies were exercised in the exact Wireless restart workflow lineage; the corrected final source/contract descendant `2a523823f7756a89e887279f385b827c94009fa1` passed run `51846439399`.
- The source changes on `d51cbd3be73ae413caf1119cd0a44aaaf4b1be1e` are also covered by the exact Wireless radio state workflow after its checker correction: run `51846645857` on `6e1fca5dcf606429d4966b2b250ad11e8d27a7b7` passed. This descendant changes the workflow contract only, not the wireless production source.
- HTTPD security, AI handoff documentation, and workflow-size checks PASS on exact SHA `6e1fca5dcf606429d4966b2b250ad11e8d27a7b7` (runs `51846645774`, `51846645813`, and `51846645894`).
- The exact d51 production-source DBDC cross-build (`51846326014`) and XY-C1 build (`51846326010`) were still IN_PROGRESS at the last poll. XY-C1 workflow run `51846645803` on the later workflow-only SHA is host-only and skipped Build/TRX/artifact; it does not replace the pending d51 production-source build.
- No local firmware build is claimed. Physical-router L4 remains NOT VERIFIED.

## Production firmware and hardware evidence

- IPTV bridge-preflight production fix is `d957446ed3c2304c0b473d81758d887ab48386e7`. XY-C1 validation run `51837250359` completed SUCCESS with Build, TRX verification and artifact upload all successful. Artifact `17869146140` is 13,030,210 bytes.
- Previous confirmed L3 baseline on `3b277fbaab8ca63717039dbcacec90a0b6caa1da`: XY-C1 Build/TRX/upload passed in run `51831220389`, artifact `17865658984` (13,030,570 bytes, SHA-256 `64fbdc8931dbd5acad7394d3d2495ba49e0a65ddd5976cb0ad7e6aeda2c316d0`). The same SHA passed IPv6 service-type and GNU89/Werror/ASan/UBSan WAN6 startup-snapshot validation in run `51831220431`.
- Physical-router L4 validation remains NOT VERIFIED. The GitHub Actions policy tests and build jobs are not a substitute for a physical-router test.

## Exact first action for the next GPT

1. Fetch the live main ref and confirm the expected descendant of `6e1fca5dcf606429d4966b2b250ad11e8d27a7b7`; do not repeat startup recovery or backup inspection unless drift evidence appears.
2. Poll exact production-source DBDC run `51846326014` and XY-C1 run `51846326010` for SHA `d51cbd3be73ae413caf1119cd0a44aaaf4b1be1e`. Inspect all final job results and logs. If a build fails, diagnose and repair it in a separate atomic commit. Do not infer L3 from run `51846645803`, which skipped Build/TRX/artifact on workflow-only SHA `6e1fca5...`.
3. Continue the P1 RC/PID 1 service-start and process-lifecycle review with a distinct caller-backed defect; the current priority queue is in `REFACTOR_ROADMAP.md`. Keep source, regression tests and CI contracts aligned and test exact SHAs.
4. Keep L4 marked NOT VERIFIED until an actual physical-router test is performed.

## Mandatory handoff checkpoint

At every future handoff, inspect the live repository state and compare it with this file. The checkpoint is mandatory; a document edit is conditional. If the next action and all checkpoint facts remain accurate, do not create a documentation-only commit.
