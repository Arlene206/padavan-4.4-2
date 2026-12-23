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
- Parent main for telnetd errno slice: `e5f1df7d493977a7677651521937d0e88dc82750`; source commit `34bc1be1a8b27970b79cb1cfa972f370cf1f05be`; checker follow-ups: `c7daa60e0138098c2901476d0df8690ea02d63f6`, `f6ea4eb00ac9498c1cadb694cdc3cfefbe050ac6`, and this commit.
- Previous source fix: IPv6 PCP MAP deletion treats backend `-2` (pinhole/firewall rule already absent) as success while retaining real backend failures. Runtime regression: `test_firewall_delete_missing_rule_is_success`.
- Concurrent follow-up `e5f1df7d493977a7677651521937d0e88dc82750` repaired the obsolete PEER delete checker. Exact MiniUPnP config #51421446420, nft callback #51421446396 and AI handoff #51421446432 passed.

## Active task

- `trunk/user/rc/src/services.c`: telnetd detached-start handling now clears errno before `eval()`, captures/normalizes launcher failure before diagnostics, passes the primary error explicitly through failed startup and rollback paths, and restores it after cleanup logging.
- `trunk/user/rc/src/service_start_status.h` adds the errno normalization helper. `trunk/user/rc/src/tests/service_start_status.c` covers primary errno and positive-status/EIO fallback.
- `scripts/check_process_lifecycle_integration.py` enforces capture-before-log and explicit recovery propagation. `.github/workflows/process-lifecycle-regression.yml` already compiles the modified GNU89/Werror/ASan/UBSan test and watches every changed path.
- Wireless WDS/APCLI/DBDC paired-radio rollback review was closed without a new defect. Previous procfs and service-lifecycle policy reviews found no reproducible source defect; do not repeat them absent new evidence.

## Verification boundary

- Parent `e5f1df7d493977a7677651521937d0e88dc82750`: exact MiniUPnP config #51421446420, nft callback #51421446396 and AI handoff #51421446432 PASS. Companion HTTPD auth, UDP framing, network/lease, descriptor-bound, options, NFQUEUE/SSDP and 802.1x checks also passed.
- Parent XY-C1 #51421216082 and NVRAM audit #51421207496 were still IN_PROGRESS on ancestor `bf29e274eb38b41407407700bbf5c0aeedfdcb54`. They do not validate this new `services.c` change.
- Source-parent telnetd run #51423502124 FAILED in `scripts/check_telnetd_lifecycle.py` because it expected the old helper signature and timeout call; its cross-process lock runtime regression PASSED. The process-lifecycle run on c7daa60 #51423698900 FAILED late in `scripts/check_optional_app_start_status.py` for the same stale telnetd signature/call contract; earlier process and daemon readiness regressions in that job passed. The telnetd checker correction and mandatory handoff wording are in f6ea4eb; this commit updates the third affected checker. AI handoff on c7daa60 #51423699337 failed for the missing exact checkpoint phrase; f6ea4eb restores it. Source-parent XY-C1 #51423501226 and NVRAM #51423501432 were still IN_PROGRESS at last poll. Check exact-head CI for f6ea4eb and this commit before claiming PASS.
- No local full firmware build or physical-router test has been performed. No new L3/L4 claim.

## Exact first action for the next GPT

1. Fetch live `main`; poll Actions for f6ea4eb and this checker correction. Verify telnetd lifecycle checker, optional-daemon/process-lifecycle checkers, AI handoff validator and XY-C1 Build/TRX/artifact. Diagnose any failing step from the exact job log.
2. Continue a distinct caller-backed path in the P1 RC/PID 1 startup-result queue. WDS/APCLI/DBDC, procfs inventory and already reviewed service-lifecycle surfaces are closed unless new evidence appears.
3. Keep each source change, regression, checker/workflow integration, dev log and checkpoint in one complete atomic tree/commit.

Before context exhaustion, record the exact live main SHA, terminal or pending Actions evidence, remaining verification boundary and the first concrete task for the next GPT.

