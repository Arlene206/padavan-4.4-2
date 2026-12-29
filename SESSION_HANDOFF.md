# Cross-session execution mandate

Continue development on `main`, using one atomic main commit per logical source/test/checker slice. Recover once, then execute. Before context exhaustion, finish the current safe slice and leave an accurate handoff checkpoint. The frozen backup branch is archival and immutable.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`.
- Code baseline at this checkpoint: `0d8e06fb8dfb9e3af9821c72340cedeefdde6d96` (`fix(wifi): preserve first WDS startup failure`).
- Main must be fetched before every subsequent write; assemble all changed files into one Git tree and commit, then advance with `force:false` and the fetched SHA as `expected_sha`.
- Frozen backup: `backup/pre-plugin-overhaul-2026-11-14` at `72f4f157a084f8184b9597ca5bf334b8080e5807`. It was not modified and must remain untouched.
- PR #1 is closed; its valid CA trust-store change is present on main at `74b66ff960457379518d13c723c44a3515e6a228`.

## Active task

- WDS startup captures raw interface-UP status/errno for all selected VIFs on both bands, normalizes each result, preserves the first interface or bridge-attach failure, and attempts the remaining configured interfaces before fail-closed rollback.
- The shared startup-disable callback retains its first precise DOWN/detach error independently from the primary start error. Bridge-managed cleanup uses the status-returning stop helper; non-bridge-managed cleanup captures errno and treats an absent optional VIF as already down.
- Regression added: `test_wds_startup_preserves_first_interface_and_bridge_error`.
- Source, test, and workflow changes are in `0d8e06fb8dfb9e3af9821c72340cedeefdde6d96`. The compiled wireless radio/interface lifecycle policy executable passed in that SHA's Wireless run, but two downstream source assertions were stale; those are corrected in the current handoff commit.
- APCLI, primary AP, iNIC and guest AP startup errno preservation is already in main history; do not replay it.

## Verification boundary

- Exact-SHA evidence for `0d8e06fb8dfb9e3af9821c72340cedeefdde6d96`:
  - Wireless radio state run `52559340266`: FAIL at `scripts/check_guest_lan_isolation_status.py:998`, which expected the old generic cleanup result instead of the new precise cleanup status.
  - Wireless restart NVRAM marker run `52559340081`: FAIL at `scripts/check_wireless_wisp_identity.py:230`, which expected the removed WDS generic startup-result merge and Boolean interface control.
  - AI handoff docs run `52559339738`: FAIL because the previous handoff omitted `## Verification boundary`; that file was also over the 64 KiB hard limit. This replacement is bounded and restores the required heading.
  - Wireless 802.1X boot rollback run `52559339813`: PASS.
  - 802.1x event-loop / descriptor / RADIUS run `52559339865`: PASS.
  - iNIC signal lifecycle run `52559339834`: PASS.
  - AP/router mode checked-consumer run `52559339797`: PASS.
  - USB modem WDM/NDIS identity run `52559339990`: PASS.
  - MiniUPnP regression runs completed successfully on this SHA.
  - XY-C1 firmware validation `52559339703`, DBDC production cross-build `52559340116`, workflow-size guard `52559339927`, and several unrelated lifecycle checks were still running when this record was prepared.
- The WDS policy executable completed with `Wireless radio and interface lifecycle policies: PASS` in Wireless run `52559340266`; that job then failed in the stale guest checker, not in the compiled policy executable.
- No local repository checkout or firmware target build was performed in this session. No physical-router L4 validation or firmware artifact is claimed.

## Exact first action for the next GPT

1. Fetch live `main` and poll Actions for the exact current HEAD. The guest cleanup and WDS identity checker fixes are in the current checkpoint commit; inspect their exact-SHA reruns and the WDS production cross-builds.
2. If Wireless or DBDC fails, inspect the failed job log first. Separate real compile/runtime-policy defects from stale checker assertions.
3. Review WDS RT3352 MII compile coverage. Ensure bridge-only locals are conditionally declared to avoid `-Wunused-variable` under `-Werror`.
4. Once WDS checks pass, move to the next concrete lifecycle defect in the roadmap rather than repeating completed startup recovery.

## Mandatory handoff checkpoint

At each session end inspect the live repository state, exact-head Actions, blockers, and first actionable next step. The checkpoint is mandatory; a document edit is conditional.

## Required execution rules

- Every logical fix is one atomic main commit assembled from a complete Git tree and advanced with a non-forced expected-SHA update.
- Before context exhaustion, finish the current safe slice and leave the precise next action here.
- Modify source, add a meaningful regression, test, commit atomically, and inspect Actions attached to that exact SHA. PENDING does not block independent work.
- Never force-push or write the frozen backup branch. Fetch live main immediately before every write and use that SHA as `expected_sha`.
- Do not claim tests, commits, builds, firmware artifacts, or hardware checks that were not actually completed.
