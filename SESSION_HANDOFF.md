# SESSION HANDOFF — 2026-12-25 (coherent WDS startup NVRAM snapshot)

## Cross-session execution mandate

Continue the same development workstream on `main` only. The startup protocol, branch inventory, and protected-backup check were completed earlier in this conversation; do not repeat them without new drift evidence. For each logical slice, modify source and regression coverage, run available tests, create all changed blobs plus one complete Git tree and one atomic main commit, then advance `main` with `force=false` and `expected_sha`. Never force-push, publish partial commits, use a work branch, or create a PR. Inspect push Actions for the exact resulting SHA. PENDING checks do not block independent work; triage every relevant failure. Keep the log newest-first and update this handoff only when the next action or validation boundary changes.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`.
- Active branch: `main`; source base before the current atomic WDS snapshot slice: `bea4d6e62c93229c59088164cd32b10273746f02`. The WDS source/test/checker and this handoff are committed together; inspect live `main` HEAD for the containing commit SHA.
- Protected archival backup `backup/pre-plugin-overhaul-2026-11-14` remains at `72f4f157a084f8184b9597ca5bf334b8080e5807`; never modify it.
- Startup recovery and project-document/branch inventory were completed once; do not repeat broad audit without drift evidence.
- Main-only complete-tree atomic commits, expected-SHA non-force updates.

## Active task

- New P1 network/router-state consistency defect: both `start_wifi_wds_rt()` and `start_wifi_wds_wl()` read `mode_x`, `wdsapply_x`, and conditionally `wdsnum_x` using separate checked NVRAM getter calls. These values define one WDS interface-selection decision, so a concurrent WebUI commit could mix different configuration generations. The neighboring AP-client startup path already uses a single `nvram_transaction` for its equivalent mode/SSID/WISP tuple.
- The current slice adds a transaction-scoped shared WDS reader, validates the tuple only after transaction close, makes close failure invalidate success, and routes both bands through that helper before any WDS interface operation.
- GNU89 policy regressions cover mode/apply/count read failures, invalid selector/count values, non-WDS and radio-off gating, default four-VIF behavior, and valid partial counts. The existing `check_wireless_wisp_identity.py` now checks the WDS transaction and both caller-order contracts; the existing wireless workflow watches all modified paths.
- No local checkout/compiler is available; no local compile/test is claimed. Inspect exact-head workflow results after the containing commit is published.


## Completed source slice

- `d28183aa3add19ea0370a20f01976090298bfcd7` added strict PPPoE manual-mode policy `rc_wan_nvram_pppoe_manual_mode_status()` and GNU89 regression cases for modes 0/1/2, invalid negative/out-of-range values, read errors, and NULL output.
- `5247f7a9aebcea33734e8e62bb610efc7170ccb9` expanded the WAN DNS source checker so it checks the complete PPPoE read-failure branch instead of a fixed 600-character window. Exact-head WAN route run `51815346088` on `6e802d44dce59ff80b76dce0a6b2d7d3b612aa6b` passed.
- `6e802d44dce59ff80b76dce0a6b2d7d3b612aa6b` moved one validation call into the USB modem RAS branch and removed a duplicate from regular PPP. Both PPPoE paths now validate before AP-client wait/underlay setup; PPTP/L2TP compatibility is retained.
- This handoff's commit fixes only two misspelled references in `scripts/check_modem_wan_start_status.py`: `ppppoe_manual_mode_call` -> `pppoe_manual_mode_call`. The failure was caught by Firewall Startup run `51815346282`, job `160189620716`, step 26. The C UPnP/firewall restart regression and modem policy binary passed before the Python checker raised NameError.

## Verification boundary

- Parent source SHA `bea4d6e62c93229c59088164cd32b10273746f02`: wireless restart NVRAM marker regression `51823531635` PASS; process lifecycle inventory `51823531572` PASS; 802.1x event-loop/RADIUS `51823531673` PASS; XY-C1 `51823531726` PASS (Build, TRX verification and artifact upload on the same SHA), so firmware L3 is VERIFIED for this SHA only.
- DBDC production cross-build `51823531618`: JCG-Q10Pro / BOARD_MT7915_DBDC Build+artifact PASS; JCG-836PRO / BOARD_MT7615_DBDC remained in progress at the latest poll. Do not claim the entire DBDC matrix passed.
- Protected backup remains `72f4f157a084f8184b9597ca5bf334b8080e5807`; no physical-router test, so L4 remains NOT VERIFIED.

- The DBDC peer authenticator cleanup fix in parent SHA `bea4d6e62c93229c59088164cd32b10273746f02` has exact marker regression PASS `51823531635`; the new WDS snapshot commit still needs its own exact-head marker/workflow run. Do not carry parent L3 forward to the child SHA.
- No physical-router test was performed; L4 remains NOT VERIFIED.


## Exact first action for the next GPT

1. Fetch the containing commit SHA from live `main` and inspect its exact `wireless-restart-marker.yml` run. It must compile/run the GNU89 policy binary, execute the WDS+APCLI source checker, and pass all assertions; inspect failing job logs and fix any real issue.
2. Inspect every Actions run returned for that exact SHA, especially the wireless DBDC production cross-build and XY-C1. Parent `bea4d6e62c93229c59088164cd32b10273746f02` had XY-C1 Build/TRX/artifact PASS, but this child needs its own exact-SHA evidence; do not carry L3 forward.
3. Continue the next distinct P1 in `REFACTOR_ROADMAP.md` while any exact-head jobs remain pending. Avoid reopening the completed DBDC authenticator rollback slice. Physical-router L4 remains NOT VERIFIED; never modify the protected backup.


## Stop conditions

Before handing off, ensure the live handoff contains exact active SHA, validation result, blockers, and the next concrete code action. Record any code/documentation commit in `dev_log.md`; never add a documentation-only commit solely to record CI completion. Do not claim production build or hardware success beyond exact evidence.


## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect the live repository state and compare it with this handoff before ending or handing off. Verify the meaningful source baseline, active task/progress, relevant exact-head Actions state, validation boundary, unresolved blockers, and exact first action. If any next-session-critical fact is stale or missing, update this handoff in place. If all facts and the first action remain accurate, explicitly conclude the check with no file change and no commit. Before context exhaustion, finish the current safe slice, atomically commit it, inspect exact-SHA Actions, and preserve the next concrete action.
