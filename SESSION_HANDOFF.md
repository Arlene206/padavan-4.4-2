# Cross-session execution mandate

Continue autonomous development on `main`, using one atomic main commit per logical source/test/checker slice. Recover once, then execute. Before context exhaustion, finish the current safe slice and leave an accurate handoff checkpoint. The frozen backup branch is archival and immutable.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`.
- Parent SHA for this checkpoint: `f136062044c0036fb9c47c73511f474293c11923`. Fetch live `main` before every write and use non-forced expected-SHA compare-and-swap.
- Main is the only development branch. Never force-push, create a development branch/PR, or modify the frozen backup.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`.
- PR #1 remains closed and unmerged; its CA trust-store correction is on main at `74b66ff960457379518d13c723c44a3515e6a228`.

## Active task

- Exact Wireless run #52621209990 on SHA `1efab18b1a7653d3b5c9deb150de0db216fe81f3` passed the inline guest/M2U checker, AP/802.1X readiness checker and guest-isolation invocation check, then failed at `scripts/check_wireless_radio_control_error.py` line 369. The checker demanded one compact direct MLME failure statement across both radio bands. The 5-GHz production function uses a braced gate and returns `wireless_radio_startup_result_with_status(all_started, cleanup_status)`; the 2.4-GHz function uses the simple direct return. The updated checker verifies common semantics instead: MLME status is published to the sticky aggregate, a failure gate follows, an early startup-result return exists, and all of this precedes main-AP bring-up. No production C or test behavior changes.
- The guest-isolation/M2U source assertion fixes and valid handoff verification-boundary section are already on main at `1efab18b1a7653d3b5c9deb150de0db216fe81f3`; AI handoff #52621209574 PASS, Wireless #52621209990 FAIL only at the MLME statement-shape assertion.
- Concurrent checker-only fixes at `f136062044c0036fb9c47c73511f474293c11923` update XY-C1 and WAN-route inline assertions for the new IPv6 snapshot-before-flush helper. They check that snapshot callback arguments are present, snapshot failure is gated, and LAN reload remains after snapshot even when global flush status is nonzero. Exact f136 Actions were queued/in progress at last poll; do not infer a pass yet.
- IPv6 product fix is in `427451dd978f811feeb4530c4e04b98cf59d290a`: `full_restart_ipv6()` snapshots/publishes LAN IPv6 state before global address flush. Snapshot failure preserves live addresses; successful snapshot still attempts LAN reload after partial flush failure. GNU89/Werror/ASan/UBSan regression and the separate IPv6 service-type checker passed on exact descendant `debc7b940bda81ab3761264a52476971739e4d48` (#52620670124).
- The f136 XY-C1 follow-up must validate the updated downstream checker and proceed through build/TRX/artifact only if its source contract passes. Do not weaken the checked propagation/order guarantees.

## Verification boundary

- Exact SHA `1efab18b1a7653d3b5c9deb150de0db216fe81f3`: PASS — AI handoff #52621209574, 802.1x #52621209589, HTTPD #52621209786, MiniUPnP network/lease #52621209710, options #52621209603, UDP #52621209698, NFQUEUE #52621209688, select #52621209841 and SSDP #52621209553. FAIL — Wireless #52621209990 at MLME failure return source contract, line 369.
- Exact SHA `f136062044c0036fb9c47c73511f474293c11923`: Actions IN_PROGRESS/QUEUED at last poll — XY-C1 #52621553025, WAN route #52621553175, AI handoff #52621553037, workflow-size guard #52621553235, process inventory #52621553220, plus MiniUPnP and 802.1x checks. Inspect each exact run to terminal status.
- Exact SHA `debc7b940bda81ab3761264a52476971739e4d48`: IPv6 service-type #52620670124 PASS; XY-C1 #52620670132 failed at its now-updated downstream checker assertion (line 141). The f136 workflow patch fixes that source expectation but is not validated yet.
- Firmware L3 remains verified only on earlier product-source SHA `c86ccbbe267760d2a9b9b84407f810a07dcacc8c`. The IPv6 product fix requires same-source XY-C1 Build/TRX/artifact PASS. Physical-router L4 is NOT VERIFIED.
- Frozen backup remains `72f4f157a084f8184b9597ca5bf334b8080e5807`; preserve it unchanged. PR #1 remains closed/unmerged.

## Exact first action for the next GPT

1. Inspect all push Actions for this MLME checker follow-up's exact main SHA; require Wireless radio state and AI handoff to PASS, and diagnose any first failing step from its log.
2. Finish all exact f136 runs, especially XY-C1 #52621553025 and WAN route #52621553175. Confirm helper ordering assertions before treating any firmware result as meaningful.
3. Continue bounded source fixes; do not claim L3 without exact-source Build/TRX/artifact PASS, and do not claim physical-router L4.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect the live repository state, relevant exact-head Actions, validation boundary, blockers, and exact first action before ending.

## Required execution rules

- One logical source/test/checker slice, one complete Git tree, one atomic main commit.
- Modify source, add meaningful regression coverage, test, commit with non-forced expected-SHA update, then inspect Actions for that exact SHA.
- PENDING does not block independent work. Never fabricate tests, commits, builds, firmware artifacts, or hardware validation.
