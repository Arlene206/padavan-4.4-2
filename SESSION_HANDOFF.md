# Cross-session execution mandate

Continue development on `main`, using one atomic main commit per logical source/test/checker slice. Recover once, then execute. Before context exhaustion, finish the current safe slice and leave an accurate handoff checkpoint. The frozen backup branch is archival and immutable.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`.
- Parent of this checkpoint: `fe50eccfbd578ce81cc625a5f50e1a46731ebc3c` (`fix(wan): expose errno logger to non-GMAC2 IPTV callbacks`). Always fetch live `main`; never assume this parent is still HEAD.
- Main is the only development branch. Build one complete Git tree/commit and advance with `force:false` plus the fetched SHA as `expected_sha`.
- Frozen backup: `backup/pre-plugin-overhaul-2026-11-14` at `72f4f157a084f8184b9597ca5bf334b8080e5807`. Keep it immutable.
- PR #1 is closed; its CA trust-store change is present in main at `74b66ff960457379518d13c723c44a3515e6a228`.

## Active task completed in this checkpoint

- `ipup_vpns_main()` previously discarded lifecycle lock release results on peer-name validation, malformed lease identity, callback-mode snapshot and lease-lock acquisition failures. It now checks each release result, normalizes a missing cleanup errno to `EIO`, logs the cleanup failure, and retains the earlier primary errno.
- Firewall-add and lease-append error cleanup now also check both lease and lifecycle lock release results with normalized errno and first-error aggregation.
- Added `test_primary_callback_errno_survives_lifecycle_release_failure()` and source-order assertions covering every early/error cleanup branch. Workflow path filters already include the touched source, policy test and checker.

## Verification boundary

- WAN macro fix commit `fe50eccfbd578ce81cc625a5f50e1a46731ebc3c`: moved `RC_WAN_LOGMESSAGE` outside the GMAC2-only conditional to resolve the exact XY-C1 undefined-symbol link failure from SHA `47af770...`. The new commit triggered 38 exact-SHA workflows, all queued at the last poll; no tests or firmware build are claimed yet.
- The current VPN change was made against that exact parent while its Actions were queued. This commit's regression/checker and the preceding macro fix require exact-SHA host, VPN, WAN, XY-C1 and DBDC validation. No local checkout or cross-toolchain is available.
- No same-SHA firmware artifact or physical-router L4 result is established. Earlier WDS L3 evidence applies only to `722edf694c34b7af28f232c0923a3ffe37c58e18`.

## Exact first action for the next GPT

1. Poll exact-head Actions for this VPN lock-release commit and the preceding WAN macro fix. Confirm the VPN source checker and GNU89 policy regression pass; confirm XY-C1 links without undefined `RC_WAN_LOGMESSAGE`, then verify TRX/artifacts on the same SHA.
2. If a VPN workflow fails, inspect its exact traceback/log before modifying source; if a firmware linker error remains, inspect the new link output.
3. Continue caller-backed WAN/network/router-state work, retaining original errno through rollback, cleanup and PID 1 result publication.
4. Continue other PID 1/service-lifecycle tasks only when a concrete unchecked failure is demonstrated.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. At each session end inspect the live repository state, exact-head Actions, blockers, and first actionable next step. A documentation edit is conditional on a material state change.

## Required execution rules

- Every logical fix is one atomic main commit assembled from a complete Git tree and advanced with a non-forced expected-SHA update.
- Modify source, add a meaningful regression, test, commit atomically, and inspect Actions attached to that exact SHA. PENDING does not block independent work.
- Never force-push, create a development branch/PR, or write the frozen backup branch.
- Do not claim tests, commits, builds, firmware artifacts, or hardware checks that were not actually completed.
