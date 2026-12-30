# Session Handoff

# Cross-session execution mandate

Continue as the same maintainer on live `main`. Recover once, then execute. Use one atomic main commit per logical source/test milestone: create all blobs, one complete Git tree, one commit, then a non-forced compare-and-swap ref update against the exact parent SHA. Work source → regression → commit → exact-SHA Actions. A PENDING run is not a gate on independent work. Do not ask the user what to do next.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; only write branch is `main`.
- Current main SHA: `5bc1fafce25b7718fb4ce16e4dd9c1e97fc5df32`.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; verified read-only. Never update it.
- Startup protocol, bootstrap prompt, development protocol and earlier handoff were read during the initial recovery. Startup recovery is complete; do not repeat the full audit.
- PR #1 is closed/unmerged and stale/diverged. It is not a development path. Its HMAC helper, OpenSSL 3 EVP_MAC implementation, ROMFS install, AliDDNS integration and CA trust-store bootstrap logic are already present on main. No branches or PRs.
- Roadmap's `## Whole-repository module status` dashboard remains the canonical module inventory; it contains current AUDITING items. Keep it unchanged unless a material status/implementation change warrants an update.
- Preserve GNU89, MIPS/uClibc, ABI, board compatibility, startup ordering, protected-listener authorization and fail-closed lifecycle semantics.
- Latest proven firmware L3 Build/TRX/artifact remains production SHA `e3a066352d10f1340e8d24a5ba9fbcc42def6519`, run #52692136022, artifact #18216552289. This does not certify current main. Physical-router L4 is NOT VERIFIED.

## Active task

Continue the caller-backed audit of RC service launcher status normalization and its source-contract regressions. Shell child wait statuses must be converted to errno-style results before RC aggregation, notifications, rollback and lifecycle completion. Shared helper: `services_eval_script_action_status()`.

Production integrations reviewed during this pass:
- Optional daemons including ttyd, Shadowsocks, Shadowsocks tunnel, ZeroTier, SmartDNS, AliyunDrive WebDAV and DDNSTO retain checked selectors, disabled no-ops and protected-listener authorization.
- SCUT/MentoHUST scripts retain shell-owned lifecycle locks and identity-bound process checks; RC wrappers return normalized action status.
- Inadyn and Telnetd normalize launcher wait status before failed-start rollback.
- FRP start/restart normalize launch errors. FRP stop callbacks intentionally carry raw operation status and normalized errno separately for aggregate stop reporting; leave this contract alone unless a caller-backed defect is proved.

The most recent implementation slice was checker-only. No production C defect was established by the red source assertions; do not alter correct lifecycle code just to satisfy stale matchers.

## Verification boundary

### Current exact-head Actions — main SHA `5bc1fafce25b7718fb4ce16e4dd9c1e97fc5df32`

At the last exact-head poll, 14 push workflows were present:
- SUCCESS (11): Service lifecycle ESRCH race #52705728768; MiniUPnP network/lease #52705728698; MiniUPnP UDP framing #52705728694; MiniUPnP options parser #52705728657; 802.1x #52705728636; HTTPD auth #52705728634; MiniUPnP M-SEARCH #52705728627; MiniUPnP NFQUEUE #52705728614; LLTD lifecycle #52705728608; MiniUPnP select bounds #52705728574; XY-C1 host-validation workflow #52705728660.
- FAILED (1): AI handoff docs #52705728688, because `SESSION_HANDOFF.md` was malformed by the previous editing pass and lacked the required `## Verification boundary` heading. This commit reconstructs the active handoff with its required section structure. The red result is real; the new exact-head AI handoff run must prove the repair.
- IN_PROGRESS (2): Process inventory/lifecycle #52705728713 (job #163115579401) and USB storage hotplug #52705728700 (job #163115579226). Their results were still pending at last poll; recheck the exact SHA and inspect logs if either fails.

XY-C1 workflow #52705728660 completed SUCCESS, but its Build XY-C1, TRX verification and artifact-upload steps were explicitly SKIPPED by the production-input detector. It is host-only validation, not a new firmware build and not new L3 evidence.

### Previous exact-head source-contract findings

- SHA `1d2fdd5ccf0a3dcc23d45a353f5d7e5d9fb49fa2`: 14 SUCCESS, 2 FAILED. The two stale assertions were Telnetd rollback argument matching (omitted the `"launcher"` phase argument) and SS-tunnel stop's installed/missing helper behavior. The checker corrections are in `5bc1fafce25b7718fb4ce16e4dd9c1e97fc5df32`; exact-head verification is pending above.
- SHA `e74f05d4485fc558a58a8efee780c8664ec33438`: 10 SUCCESS, 1 FAILED; PID1 asserted raw-eval for Shadowsocks even though the production wrapper used the protected-listener gate followed by the shared normalized action adapter. This was corrected in later workflow checks.
- SHA `a3be12d9b9d874a01632ff77bc4f084a19053324`: PID1, Inadyn, ZeroTier, SmartDNS, process inventory, storage and AI-doc checks exposed stale assertions; no product C defect was established by the inspected wrappers. Current exact-head validation takes precedence over these historical failures.
- Empty commit record: `50bd281bb237aa19f283d70f933b7f45fa87938` has an identical tree to its parent `e74f05d4485fc558a58a8efee780c8664ec33438` (GitHub compare: zero changed files). It was an accidental no-op follow-up; do not misrepresent it as an implementation change and do not repeat this write pattern.

### Test/build boundary

No local clone, full local repository tests, MIPS/uClibc firmware build or physical-router hardware validation was performed in this environment. GitHub Actions results above are the only test evidence for these commits. The older L3 artifact remains scoped to its exact production SHA; current-main L3 and physical-router L4 are NOT VERIFIED.

## Mandatory handoff checkpoint

Every session MUST inspect live `main`, the frozen backup ref, exact-head Actions, the verification boundary and the next concrete source/test task before ending. A relevant exact-head Action changing from PENDING to PASS/FAIL is checkpoint information. The checkpoint is mandatory; a document edit is conditional. If all checkpoint facts and the first action are already accurate, explicitly conclude the check with no file change and no commit. Do not create a no-op commit.

## Exact first action for the next GPT

1. Fetch live `main` and inspect exact-head Actions for this handoff repair and the Telnetd/SS-tunnel checker correction. Confirm AI handoff docs; recheck Process inventory #52705728713 and USB storage #52705728700 (both were pending) and inspect any new failure's first failing step/log.
2. Confirm process checker asserts the full Telnetd rollback call including `failure_errno, failure_errno, "launcher"`. Confirm SS tunnel's missing-helper path checks live process inventory and fails closed if the legacy daemon remains; installed-helper stop uses `services_eval_script_action_status()`.
3. Continue independent source-backed service/daemon lifecycle audit while CI is pending. Prefer a real, tested source fix over repeated checker/doc churn. Preserve FRP raw operation status + normalized errno as separate callback values unless proven wrong.
4. If no new regression is present, inspect the remaining PR #1 diff only for unported, non-documentation changes; do not reopen PR #1 or create a branch.
5. A firmware L3 result requires Build, TRX verification and artifact upload on the same production SHA. Historical run #52692136022/artifact #18216552289 does not certify later main. Physical-router L4 remains NOT VERIFIED.

## Before context exhaustion

Finish the current safe slice and commit atomically. Record pending run IDs and exact SHAs. Continue independent work while CI is pending. Never claim unobserved tests, builds, firmware artifacts or hardware checks.

## Execution constraints

No feature branches, no PR-based development, no force-push, no partial multi-file commits, no frozen-backup writes. Re-fetch main before every write and reject a stale expected SHA. Preserve architecture, safety, ABI, compatibility and required tests.
