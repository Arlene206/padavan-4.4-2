# Cross-session execution mandate

Continue development on `main`, using one atomic main commit per logical source/test/checker slice. Recover once, then execute. Before context exhaustion, finish the current safe slice and leave an accurate handoff checkpoint. The frozen backup branch is archival and immutable.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`.
- Parent of this checkpoint: `fe50eccfbd578ce81cc625a5f50e1a46731ebc3c` (`fix(wan): expose errno logger to non-GMAC2 IPTV callbacks`). Always fetch live `main`; never assume this parent is still HEAD.
- Main is the only development branch. Build one complete Git tree/commit and advance with `force:false` plus the fetched SHA as `expected_sha`.
- Frozen backup: `backup/pre-plugin-overhaul-2026-11-14` at `72f4f157a084f8184b9597ca5bf334b8080e5807`. Keep it immutable.
- PR #1 is closed; its CA trust-store change is present in main at `74b66ff960457379518d13c723c44a3515e6a228`.

## Active task completed in this checkpoint

- `ipup_vpns_main()` now checks lifecycle lock release results on peer-name validation, malformed lease identity, callback-mode snapshot and lease-lock acquisition failures; it normalizes missing cleanup errno to `EIO`, logs cleanup failures, and preserves the original error.
- Firewall-add and lease-append error cleanup check both lease and lifecycle lock release results with normalized errno and first-error aggregation.
- A follow-up review of `clear_vpns_lease_file()` found that error-path `fclose()`, `close()`, and lease-lock release failures were silently discarded. They are now checked/logged; cleanup-only failure becomes the result, while an earlier lease/peer error remains primary.
- Added regressions for primary callback errno surviving lifecycle release failure and for primary lease parse errno surviving stream/descriptor close and lock-release failures. The VPN source checker enforces every cleanup operation's ordering.

## Verification boundary

- WAN macro fix commit `fe50eccfbd578ce81cc625a5f50e1a46731ebc3c`: moved `RC_WAN_LOGMESSAGE` outside the GMAC2-only conditional to resolve the exact XY-C1 undefined-symbol link failure from SHA `47af770...`. The new commit triggered 38 exact-SHA workflows, all queued at the last poll; no tests or firmware build are claimed yet.
- On exact SHA `c6b0497d7b35d8d91851a4a8d47cdf0b33b1338b`, the VPN server lifecycle workflow #52572337153 passed, including its GNU89 policy regression and Python source contract; Process lifecycle inventory #52572337149 also passed. At the last poll XY-C1 #52572337535 and DBDC #52572337253 were still building, while the independent Process inventory #52572337133 and NVRAM transaction audit #52572337489 were still running.
- The WAN macro commit `fe50eccfbd578ce81cc625a5f50e1a46731ebc3c` had 34 Actions pass, two superseded runs cancelled, and XY-C1 #52571880250 plus DBDC #52571880253 still running. The c6 workflow inherits that macro fix; firmware TRX/artifact results are not yet established.
- The current lease-clear follow-up needs exact-head VPN and host checks. No local checkout or cross-toolchain is available.
- No same-SHA firmware artifact or physical-router L4 result is established. Earlier WDS L3 evidence applies only to `722edf694c34b7af28f232c0923a3ffe37c58e18`.

## Exact first action for the next GPT

1. Poll exact-head Actions for this lease-clear cleanup follow-up; confirm the VPN source contract and GNU89 policy regression pass.
2. Recheck XY-C1 and both DBDC board builds for `c6b0497...` and its descendants; verify TRX/artifact on an identical production-source SHA before claiming firmware validation.
3. Continue caller-backed WAN/network/router-state work, preserving primary errno through rollback, cleanup and PID 1 result publication.
4. Continue other PID 1/service-lifecycle tasks only when a concrete unchecked failure is demonstrated.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. At each session end inspect the live repository state, exact-head Actions, blockers, and first actionable next step. A documentation edit is conditional on a material state change.

## Required execution rules

- Every logical fix is one atomic main commit assembled from a complete Git tree and advanced with a non-forced expected-SHA update.
- Modify source, add a meaningful regression, test, commit atomically, and inspect Actions attached to that exact SHA. PENDING does not block independent work.
- Never force-push, create a development branch/PR, or write the frozen backup branch.
- Do not claim tests, commits, builds, firmware artifacts, or hardware checks that were not actually completed.
