# Cross-session execution mandate

Continue development on `main`, using one atomic main commit per logical source/test/checker slice. Recover once, then execute. Before context exhaustion, finish the current safe slice and leave an accurate handoff checkpoint. The frozen backup branch is archival and immutable.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`.
- Parent of this checkpoint: `035a64291377dd7db19af981971991903ea2ac55` (`fix(vpn): report lease prune cleanup failures`). Always fetch live `main`; never assume this parent is still HEAD.
- Main is the only development branch. Build one complete Git tree/commit and advance with `force:false` plus the fetched SHA as `expected_sha`.
- Frozen backup: `backup/pre-plugin-overhaul-2026-11-14` at `72f4f157a084f8184b9597ca5bf334b8080e5807`. Keep it immutable.
- PR #1 is closed; its CA trust-store change is present in main at `74b66ff960457379518d13c723c44a3515e6a228`.

## Active task

- VPN server callback error paths have been hardened: `ipup_vpns_main()` checks lifecycle-lock release after peer validation, malformed lease identity, callback-mode snapshot and lease-lock acquisition errors; release errors are normalized/logged while preserving the primary errno. Firewall-add and lease-append cleanup also check lease/lifecycle lock releases.
- VPN lease inventory cleanup now checks close/unlock failures in `clear_vpns_lease_file()` and append/rollback cleanup in `append_vpns_lease_record()`/`rollback_vpns_lease_append()`. The current commit extends the same rule to `vpns_prune_lease_file()`, including source/output stream closes, source/temp descriptor closes and staged temporary-file unlink. Cleanup-only failure is returned; a prior parse/I/O failure remains authoritative.
- Added regressions for first-error precedence through callback lock release, lease clear, append/rollback and prune cleanup. `scripts/check_vpn_server_lifecycle.py` enforces cleanup status, diagnostic and restore ordering.
- AP bridge startup was also fixed on SHA `0b40663a79dc7a9135ffa850110e8ef97a653436`: five 5GHz/2.4GHz main/guest/iNIC guest-VLAN paths now preserve concrete bridge-membership negative status through startup rollback rather than returning aggregate `-EIO` or discarding the result.
- WAN macro link fix on SHA `fe50eccfbd578ce81cc625a5f50e1a46731ebc3c`: moved `RC_WAN_LOGMESSAGE` to unconditional file scope before the GMAC2-only guard, addressing XY-C1's earlier undefined-symbol failure.

## Verification boundary

- Prune commit `035a64291377dd7db19af981971991903ea2ac55` initially had 19 exact-head Actions queued/pending. Before the VPN job started, the newly added checker was corrected in this follow-up: its source slicer had over-escaped the newline before the C `failed:` label. The production-source prune cleanup remains unchanged; this checker-only follow-up has a fresh exact-head Actions run pending.
- Parent `b10b58f32f761c044009cbd23b8b2a7bfdebf009`: 15 Actions passed; XY-C1 #52573066202 and DBDC #52573066117 were still building; NVRAM #52573066156 and Process fail-closed #52573066165 were cancelled after child commits superseded the run. This firmware result predates AP bridge and later VPN source updates, so it is not a current same-SHA firmware PASS.
- On `c6b0497d7b35d8d91851a4a8d47cdf0b33b1338b`, VPN lifecycle #52572337153 and Process inventory #52572337149 passed. The AP bridge follow-up exact run #52573386311 was still running at last poll; subsequent child commits queued fresh workflows.
- No local checkout or cross-toolchain is available. Do not claim local GNU89/ASAN, firmware Build/TRX/artifact, physical-router L3 or hardware L4 results until exact-SHA jobs/artifacts prove them. Earlier WDS L3 evidence applies only to `722edf694c34b7af28f232c0923a3ffe37c58e18`.

## Exact first action for the next GPT

1. Poll the exact-head VPN server lifecycle workflow for this checker correction; verify it locates the C failure label and passes the new prune-cleanup source contract and GNU89 policy regression.
2. Poll XY-C1 and both DBDC board builds on the newest production-source SHA; verify Build, TRX validation and artifact upload all reference identical source content.
3. Reconcile pending HTTPD, NVRAM, Process, AP/router, Firewall and WAN Actions without waiting before starting independent tasks.
4. Continue caller-backed network/WAN/router-state work, preserving first failure status/errno through rollback, descriptor cleanup, diagnostics and PID 1 result publication.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. At each session end inspect the live repository state, exact-head Actions, blockers, and first actionable next step. A documentation edit is conditional on a material state change.

## Required execution rules

- Every logical fix is one atomic main commit assembled from a complete Git tree and advanced with a non-forced expected-SHA update.
- Modify source, add a meaningful regression, test, commit atomically, and inspect Actions attached to that exact SHA. PENDING does not block independent work.
- Never force-push, create a development branch/PR, or write the frozen backup branch.
- Do not claim tests, commits, builds, firmware artifacts, or hardware checks that were not actually completed.
