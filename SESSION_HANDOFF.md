## Latest checkpoint — 2026-12-30

- Parent main SHA for this documentation-contract repair: `57346166cb38ccb02c11e56346e253e8268b27b9`. Exact push run #52842209809 failed only because the roadmap measured 132,217 bytes against the 131,072-byte hard limit; this commit compacts duplicated closed-history evidence. Corrected-head Actions are pending. Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`, read-only.
- Wireless 802.1X failed-start rollback production chain: `4fcff551104595d6761800b858e8c8f13cf1a4c5` + `02115b8593417f4b33e65717e7db540c8c3408d0`. Exact-source XY-C1 #52839764074 on ccb4 passed Build, TRX and artifact upload (#18278166813, 13,074,088 bytes, SHA-256 `b8b35923f7b4a2e5b810f610b37472d845715d9dea60016a5b2ff2c7804b3f43`); exact-source DBDC #52839764308 passed both MT7915 and MT7615 boards. The four relevant production files are byte-identical between 02115 and the ccb4 build SHA; current main 960097 adds no production C changes. Wireless rollback L3 is VERIFIED; router L4 remains NOT VERIFIED.
- Checker migration exact main `960097a495c706288330f185bc73978c44cb199e`: Process lifecycle #52841313267 PASS (158/158 steps); all 11/11 exact-head push Actions PASS, no failure or pending runs.
- PPPoE-MWAN remains a separate L3-verified source slice on `0c18150731cf2af3e609943fa987d40320aa8be4` (XY-C1 #52825454867, artifact #18271049400); it is not the wireless rollback firmware SHA.
- Next source investigation: the existing P1 handoff note describes a USB-printer deferred-marker/coalesced unplug+replug edge case. Reconcile its exact source commit and CI first, then continue with a reproducible regression-backed fix if still open. No local compiler or physical-router test was run in this pass.

### Next first action

Inspect current main's USB-printer deferred-event implementation and exact workflow results from the pending handoff item. Confirm marker acknowledgement occurs only after the coalesced full replug transaction completes; cover retry/ack-only and partial-failure branches. Continue independent source changes in atomic tested commits; no repeated startup audit.

# Session Handoff

# Cross-session execution mandate

This repository is one continuing development stream across GPT conversations. Resume from live Git history and this checkpoint; do not repeat completed audits or ask the user to choose the next task. Use one atomic main commit per logical source/test slice. For multi-file work, create all blobs, one complete Git tree and one commit, then move main with a non-forced expected-SHA compare-and-swap. Before context exhaustion, finish the current safe slice, validate its exact SHA as far as Actions permit, and leave an accurate handoff.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; parent main `57346166cb38ccb02c11e56346e253e8268b27b9`. This checkpoint updates only roadmap, root dev log and handoff in one atomic Git tree/commit with non-forced expected-SHA CAS.
- Wireless 802.1X rollback production chain `4fcff551104595d6761800b858e8c8f13cf1a4c5` + `02115b8593417f4b33e65717e7db540c8c3408d0` is L3 VERIFIED: exact-source XY-C1 #52839764074 passed Build/TRX/artifact on ccb4 (artifact #18278166813, 13,074,088 bytes, SHA-256 `b8b35923f7b4a2e5b810f610b37472d845715d9dea60016a5b2ff2c7804b3f43`); DBDC #52839764308 passed both MT7915 and MT7615. Relevant production blob SHAs match 02115↔ccb4; current main 960097 is checker/workflow/docs only.
- Main 960097 Process lifecycle #52841313267 PASS (158/158 steps); its 11/11 push Actions passed. On later docs-only main 5734616, exact AI handoff run #52842209809 failed solely on the roadmap byte limit; the other seven listed exact-head push workflows passed. The current repair reduces the roadmap below the hard limit; corrected-head validation is pending.
- PPPoE-MWAN route/rule cleanup remains separately L3 VERIFIED on source `0c18150731cf2af3e609943fa987d40320aa8be4`; do not conflate its artifact with wireless rollback.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`, immutable/read-only. Startup protocol, relay recovery and branch audit were completed once. Do not repeat.
- Preserve GNU89, MIPS/uClibc ABI, board compatibility, startup ordering and fail-closed semantics. Physical-router L4 remains NOT VERIFIED.


## Active task

### Wireless 802.1X failed-start rollback — CLOSED, EXACT-SOURCE L3 VERIFIED

- Production changes `4fcff551104595d6761800b858e8c8f13cf1a4c5` and `02115b8593417f4b33e65717e7db540c8c3408d0` propagate fatal rollback status/errno through PID 1 and preserve the errno paired with the selected radio-stop retry result. The standalone and embedded checkers were updated through `960097a495c706288330f185bc73978c44cb199e`.
- Exact Process lifecycle #52841313267 on main 960097 PASS, 158/158 steps; all 11/11 exact-head push workflows PASS.
- Exact source build #52839764074 on ccb4 PASS: XY-C1 Build/TRX/artifact (#18278166813, 13,074,088 bytes, SHA-256 `b8b35923f7b4a2e5b810f610b37472d845715d9dea60016a5b2ff2c7804b3f43`). DBDC #52839764308 on ccb4 passed both JCG-Q10Pro/MT7915 and JCG-836PRO/MT7615 builds. `services.c`, `rc.c`, `net_wifi.c` and `wireless_auth_start_rollback_policy.h` blob SHAs match between the production implementation SHA 02115 and ccb4; 960097 does not change production C. L3 VERIFIED, L4 NOT VERIFIED.

### Next source investigation — USB printer coalesced deferred markers

- The retained P1 handoff note identifies a possible stale unplug marker after a failed unplug action is coalesced with a replug action that successfully rebuilds the current printer group. Verify the current source, source SHA and CI outcome before deciding whether any implementation remains necessary; do not assume the note is still open.


## Verification boundary

- Wireless rollback source baseline remains unchanged. Main `960097a495c706288330f185bc73978c44cb199e`: Process inventory/lifecycle #52841313267 PASS (158 steps), 11/11 push workflows PASS. Later docs-only main `57346166cb38ccb02c11e56346e253e8268b27b9`: AI handoff docs #52842209809 FAIL solely because roadmap was 132,217 bytes (>131,072); seven other listed exact-head workflows PASS. This checkpoint compacts duplicated roadmap history and awaits exact-head revalidation.
- Wireless exact production source tree at ccb4 `ccb4f56bc53e0ed53c9d9769ccc2f01471a82710`: XY-C1 #52839764074 PASS for Build XY-C1, TRX verification and artifact upload; artifact #18278166813, 13,074,088 bytes, SHA-256 `b8b35923f7b4a2e5b810f610b37472d845715d9dea60016a5b2ff2c7804b3f43`. Wireless DBDC #52839764308 PASS for both JCG-Q10Pro/BOARD_MT7915_DBDC and JCG-836PRO/BOARD_MT7615_DBDC. Exact blob SHA comparison shows services.c, rc.c, net_wifi.c and wireless_auth_start_rollback_policy.h unchanged between 02115 production baseline and ccb4 build SHA; intervening rc.h change is documentation-only. L3 VERIFIED on the wireless rollback production tree.
- PPPoE-MWAN separate source `0c18150731cf2af3e609943fa987d40320aa8be4` XY-C1 #52825454867 PASS (artifact #18271049400); this is a separate L3 validation.
- No local compiler or physical router test was run in this pass. L4 NOT VERIFIED.


### Historical verification records

## Exact first action for the next GPT

1. Inspect current main's USB-printer deferred event implementation, its source commit and matching Actions. The suspected case is failed unplug + coalesced replug where full replug recovery successfully rebuilds the current printer group; verify that only the stale unplug marker is acknowledged after this completed transaction. Test ack-only retry and partial replug failure remain unacknowledged.
2. If implementation is already present, confirm the exact host workflow and source/firmware status, update the handoff and move to the next distinct P1 source defect. If incomplete, add a deterministic GNU89 regression and source contract, fix it and run exact Actions.
3. Wireless 802.1X rollback L3 and exact Process CI are closed; do not rerun those slices absent a new defect. Keep the frozen backup `72f4f157a084f8184b9597ca5bf334b8080e5807` read-only. Physical-router L4 remains NOT VERIFIED.


## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Before ending a session, inspect the live repository/branch state and poll Actions for the latest relevant source SHA. Reconcile any relevant PENDING-to-PASS/FAIL transition and keep the first action accurate. If all checkpoint facts and the first action are already accurate, explicitly conclude the check with no file change and no no-op commit.

## Execution rules

- One logical source/test task per atomic commit. For multi-file work, create all blobs, one complete tree and one commit, then update main using `force:false` and `expected_sha`.
- Never force-push or alter the frozen backup. Never create multi-file half-commits.
- Never fabricate tests, commits, builds, firmware artifacts or hardware results.
- Continue safe, independent work while CI is PENDING; a pending check is not a stop condition.
- Do not create no-op commits or documentation-only churn when the live state, verification boundary and first next action are already accurate.
