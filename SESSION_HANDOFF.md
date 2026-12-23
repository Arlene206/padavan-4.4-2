# Cross-session execution mandate

This repository is maintained continuously across ChatGPT conversations. Treat each session as the next bounded work period of the same developer. Recover once, then spend effort on production-source fixes, focused regressions and exact-SHA validation.

- Work on `main` only. One logical task = one complete Git tree and one atomic main commit. Update main with non-forced expected-SHA compare-and-swap.
- Never force-push, publish partial multi-file commits, or create branches/PRs. A PENDING independent workflow does not block other work.
- Do not claim a test, firmware build, artifact or hardware check without exact evidence.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect the live repository state and record the exact source SHA, relevant Actions evidence, remaining verification boundary, and the first concrete action for the next session. A relevant exact-head Action changing from PENDING to PASS/FAIL is checkpoint information. If all facts and the first action are already accurate, explicitly conclude the check with no file change and no commit; do not create a no-op commit.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; active branch `main`.
- Frozen backup: `backup/pre-plugin-overhaul-2026-11-14` at `72f4f157a084f8184b9597ca5bf334b8080e5807`. Preserve permanently and never use as a workspace.
- Parent main for the DHCP manifest read-error fix: `924313cd348334503b3b3cf44c2eba4725510718`.
- Prior source fix: telnetd startup now clears and captures launcher errno before diagnostics, then propagates the primary error through rollback. The process-lifecycle regression on `4c6eea6ff47f5b4213532f3be269320af0b02ceb` completed PASS (#51424236470); telnetd-specific regression on `f6ea4eb00ac9498c1cadb694cdc3cfefbe050ac6` passed (#51424048257). AI handoff at parent `924313cd348334503b3b3cf44c2eba4725510718` passed (#51424430393).
- XY-C1 firmware validation #51423501226 and NVRAM audit #51423501432 both completed PASS on source commit `34bc1be1a8b27970b79cb1cfa972f370cf1f05be`. These are not builds of the current DHCP patch.

## Active task

- `trunk/user/rc/src/dhcp_route_ownership.h`: distinguish clean EOF/invalid manifest header from a genuine `fgets()` read error. A real header read error used to be reported as `EINVAL`; preserve the stream errno or use `EIO` if the stream error has no errno. Ensure errno reflects the status returned after parse/close failures.
- `trunk/user/rc/src/tests/dhcp_route_ownership.c`: injectable stdio seam tests first-header read failure, first-record read failure, and clean EOF.
- `scripts/check_dhcp_route_ownership.py`: require the read-error branches and runtime cases. `.github/workflows/wan-route-status.yml` already compiles this test with GNU89, `-Wall -Wextra -Werror`, ASan and UBSan, and path-filters the changed header/test/checker.

## Verification boundary

- Parent `924313cd348334503b3b3cf44c2eba4725510718`: AI handoff #51424430393 PASS. Parent-history firmware checks: XY-C1 #51423501226 PASS and NVRAM audit #51423501432 PASS on commit `34bc1be1a8b27970b79cb1cfa972f370cf1f05be`; process-lifecycle #51424236470 PASS on `4c6eea6ff47f5b4213532f3be269320af0b02ceb`.
- The current DHCP manifest change has not yet been committed or run through Actions. Require the exact-head WAN route ownership regression and checker to pass; inspect the job log on failure.
- No local compilation or router hardware test was performed here. Do not state local tests, a firmware build of the DHCP patch, or a hardware result.

## Exact first action for the next GPT

1. Fetch live `main` and exact-head Actions for the DHCP manifest commit. Verify both injected read-error cases, clean-EOF format classification, the ownership regression and checker. Diagnose from the exact job log if anything fails.
2. Continue a distinct caller-backed P1 route/RC reliability slice; do not reopen the completed telnetd, process-inventory, WDS/APCLI/DBDC or PCP audits absent new evidence.
3. Keep every source change, regression, checker/workflow integration, dev log and checkpoint in one complete atomic main commit.

Before context exhaustion, record the exact live main SHA, relevant Actions status, remaining verification boundary and the first concrete task for the next GPT.
