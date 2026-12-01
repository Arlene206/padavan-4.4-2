# Current handoff — 2026-11-30

## Current repository state
- Repository: `Arlene206/padavan-4.4-2`.
- Implementation baseline: `e1d82bf5ad4bd1a3251473fd02148fd79ddf3a48` (`fix(rc): gate conntrack flush on successful netfilter refresh`). This checkpoint commit will be a descendant; refresh live main before any write.
- Frozen backup: `backup/pre-plugin-overhaul-2026-11-14` at `72f4f157a084f8184b9597ca5bf334b8080e5807`; do not modify.
- Bootstrap/protocol/handoff recovery was completed once in this continuing project. Do not repeat completed startup audits.

## Active task
- **Preserve conntrack sessions when the netfilter refresh is incomplete.** Commit `e1d82bf5ad4bd1a3251473fd02148fd79ddf3a48` adds `rc_conntrack_flush_should_run()` and makes `RCN_RESTART_NETFILTER` flush only after router-mode refresh, NAT-helper reload and firewall/UPnP refresh all succeed.
- The firewall transaction evidence was checked: a failed core table apply reaches `firewall_restore_transaction_abort()` and attempts reverse-order snapshot restoration; if rollback remains incomplete, forwarding is disabled. `restart_firewall()` returns aggregate core/UPnP status. Skipping conntrack invalidation on any incomplete prerequisite preserves established sessions associated with the retained ruleset.
- GNU89/ASan/UBSan policy compilation and test execution passed on the exact implementation SHA. The workflow's final source-contract step failed because its new test files were added to push paths but omitted from pull-request paths; corrected below.

## Verification boundary
- On `e1d82bf5ad4bd1a3251473fd02148fd79ddf3a48`:
  - PID 1 notification workflow #46552026566: all C test steps, including the new ASan/UBSan conntrack policy test, PASS; final workflow source/path contract FAIL because the new conntrack policy/test files were absent from the pull_request path list.
  - Firewall Startup #46552026709: all compile/runtime steps and UPnP/firewall result regression PASS; final `check_modem_wan_start_status.py` contract FAIL because it required the old direct `restart_firewall()` call instead of accepting the correctly captured status variable.
  - Router-mode update #46552026049: GNU89 policy regression PASS; source contract FAIL because it expected a generic `-1` rather than the implementation's preserved concrete `router_mode_status`.
  - AI handoff #46552026607 FAIL: current active handoff lacked required governance heading/section names and the cross-session execution mandate.
  - XY-C1 #46552026352, NVRAM boundary #46552026272, and multiple unrelated lifecycle jobs were still in progress at the last observation. Do not infer Build/TRX/artifact PASS.
- These follow-up edits update only Python assertions, workflow path registration and handoff/log text; no production source change. Their exact-SHA workflow reruns must be checked after commit.
- No local C compilation, local firmware build or physical-router L4 validation is claimed.

## Exact first action for the next GPT
1. Refresh live main, then inspect exact-SHA Actions for the checker/handoff correction commit. The immediate acceptance set is PID 1 notification # workflow, Firewall Startup, Router-mode update and AI handoff; diagnose any failure from its job log.
2. Check the exact-source XY-C1 run for `e1d82bf5ad4bd1a3251473fd02148fd79ddf3a48`. Require Build, TRX verification and artifact upload all PASS before claiming firmware L3.
3. Once these contracts are green, select the next clearly evidenced userland stability/security issue and continue implementation; pending unrelated Actions do not block independent work.
4. Keep each logical source/test change in one complete Git tree/commit parented to refreshed main and publish using `force:false` with `expected_sha`.

## Constraints
- Keep the backup branch read-only. Never force-push or publish multi-file partial commits.
- Never report a test/build/CI result that was not observed. CANCELLED and PENDING are not PASS.
- Keep implementation and focused regression work ahead of repeated analysis or documentation-only churn.

## Mandatory handoff checkpoint
The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect the live repository state, source/test/build baseline, exact-head Actions, unresolved blockers, validation boundary and exact first action. A relevant exact-head Action changing from PENDING to PASS/FAIL is checkpoint information. If all checkpoint facts and the first action are already accurate, explicitly conclude the check with no file change and no commit.

# Cross-session execution mandate
Continue the same implementation stream across GPT conversations: identify a concrete defect, modify source, add regression coverage, verify the exact SHA and publish one atomic main commit per logical slice. For multi-file work, create all blobs, one complete tree and one commit parented to live main, then update with a non-forced compare-and-swap using `expected_sha`. Before context exhaustion, finish the safe slice and leave the next GPT a precise first action. Do not ask the user what to do next.
