# Cross-session execution mandate

Continue autonomous implementation on `main` only. Startup recovery, branch inventory and protected-backup checks have already been completed. Do not repeat them without drift evidence. Work from the current repository state and implement confirmed defects with regression tests.

For every logical source slice: create all blobs, one complete Git tree and one atomic main commit; update `main` with `force=false` and `expected_sha` equal to the fetched parent. Before context exhaustion, complete the safe slice and preserve an accurate handoff. Never create partial per-file commits, force-push, or modify the protected archival branch. Check GitHub Actions for the exact resulting SHA. PENDING checks do not block independent work. Never claim a compile, firmware build, CI result or hardware validation unless it was observed.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`.
- Main immediately before this handoff checkpoint: `666595b3a1177931fc014b481128d0a6620bbe52`. The next session must fetch the live main ref before doing anything.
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

## Active task

The current source task is board-conditional wireless AP bridge-rollback compilation:
- Commit `c82f5b4081f13bf6fa3b3d1e2f6696fa0a89bdc4` wraps the two static rollback callbacks with `#if BOARD_HAS_5G_RADIO || !defined(USE_RT3352_MII)`.
- These callbacks are only referenced by the 5 GHz normal AP startup or the non-MII 2.4 GHz normal AP startup. On RT3352 MII boards without a 5 GHz radio, neither caller exists; leaving static callbacks unguarded may create unused-static-function warnings. The source contract now verifies that the helpers are guarded.
- Await exact c82 Actions for Wireless radio state, DBDC cross-build (MT7615 and MT7915), XY-C1 firmware validation and process/security checks. Do not infer final status from earlier SHA builds.
- The exact handoff contract is now confirmed: AI handoff documentation run `51840386606` on SHA `666595b3a1177931fc014b481128d0a6620bbe52` passed after restoring all validator-required literal phrases and section headings.

## Exact-SHA verification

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

- Wireless C policy unit test on source SHA `5dfcaa1adfcc08ddd6aa7a8329dd76a9f491b559` compiled and ran successfully under the workflow's GNU89/Werror/ASan/UBSan command; the log printed `Wireless radio and interface lifecycle policies: PASS`. The initial overall Wireless radio workflow then failed only in a later Python source-contract step because it referenced the guest-schedule `policy` and `test` variables instead of radio-specific files.
- The variable-scope contract was corrected in `4ca1d84ebe6a596a2d68d7955be37650c65460ea`; Wireless radio state run `51839609978` passed including the bridge rollback C test and source contract.
- XY-C1 run `51839609997` on workflow-only SHA `4ca1d84...` was a host-only SUCCESS; its firmware build, TRX verify and upload steps were SKIPPED. It is not an L3 firmware build.
- The actual source SHA `5dfcaa1...` XY-C1 run `51839475299` had Build XY-C1 in progress at the latest poll. DBDC run `51839475309` had both MT7615 and MT7915 cross-build steps in progress. Exact c82 runs must be checked separately.
- AI handoff documentation runs `51839986125` (`f4283d20...`), `51840145772` (`5dd74cbd...`) and `51840238617` (`c82f5b40...`) failed on successive stale handoff wording/section requirements. The repaired handoff passed run `51840386606` on exact SHA `666595b3a1177931fc014b481128d0a6620bbe52`.
- On exact c82 SHA, watchdog lifecycle `51840238568`, workflow size guard `51840238608`, iNIC signal lifecycle `51840238601`, process lifecycle inventory `51840238613`, Wireless radio state `51840238615`, HTTPD security `51840238626`, wireless restart marker `51840238628`, USB modem identity `51840238652`, and AP/router checked-consumer `51840238682` passed. XY-C1 `51840238644`, DBDC `51840238698` (MT7615 and MT7915), NVRAM transaction `51840238702`, and process fail-closed `51840238603` remained IN_PROGRESS at last poll.
- Exact-head SHA `666595b3a1177931fc014b481128d0a6620bbe52`: AI handoff documentation `51840386606`, MiniUPnP network/lease safety `51840386601`, 802.1x event-loop/RADIUS `51840386603`, options parser `51840386657`, NFQUEUE SSDP framing `51840386636`, UDP datagram framing `51840386615`, SSDP M-SEARCH bounds `51840386557`, and select descriptor bounds `51840386580` all passed. This SHA changes only handoff/dev-log documentation and must not be counted as a firmware build.
- No local firmware build is claimed. Physical-router L4 remains NOT VERIFIED.

## Production firmware and hardware evidence

- IPTV bridge-preflight production fix is `d957446ed3c2304c0b473d81758d887ab48386e7`. XY-C1 validation run `51837250359` completed SUCCESS with Build, TRX verification and artifact upload all successful. Artifact `17869146140` is 13,030,210 bytes.
- Previous confirmed L3 baseline on `3b277fbaab8ca63717039dbcacec90a0b6caa1da`: XY-C1 Build/TRX/upload passed in run `51831220389`, artifact `17865658984` (13,030,570 bytes, SHA-256 `64fbdc8931dbd5acad7394d3d2495ba49e0a65ddd5976cb0ad7e6aeda2c316d0`). The same SHA passed IPv6 service-type and GNU89/Werror/ASan/UBSan WAN6 startup-snapshot validation in run `51831220431`.
- Physical-router L4 validation remains NOT VERIFIED. The GitHub Actions policy tests and build jobs are not a substitute for a physical-router test.

## Exact first action for the next GPT

1. Fetch live `main` and confirm it equals or descends from `666595b3a1177931fc014b481128d0a6620bbe52`; the exact-head AI documentation contract passed in run `51840386606`.
2. Poll exact c82 Actions (especially Wireless radio state, XY-C1, DBDC MT7615/MT7915, process inventory and HTTPD) and finish the source-SHA 5df XY-C1 run `51839475299` plus DBDC run `51839475309` if still available. Inspect exact logs and fix reproducible failures in separate atomic commits.
3. Recheck the AI handoff documentation and all workflows triggered by the next handoff commit at their exact resulting SHA; do not carry forward statuses from this documentation-only SHA.
4. Continue the remaining P1 network/wireless/router-state review without repeating the completed WDS, APCLI, WAN6, IPTV bridge-preflight, or normal AP bridge-attach rollback work. A useful next review is board-conditional compilation of the new normal-AP rollback helper on non-5GHz RT3352 MII boards, followed by any other uncovered startup/rollback paths.
5. Keep L4 marked NOT VERIFIED until an actual physical-router test is performed.

## Mandatory handoff checkpoint

At every future handoff, inspect the live repository state and compare it with this file. The checkpoint is mandatory; a document edit is conditional. If the next action and all checkpoint facts remain accurate, do not create a documentation-only commit.
