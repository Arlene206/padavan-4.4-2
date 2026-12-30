# Session Handoff

## Cross-session mandate
Continue the same engineering effort on live `main`. Startup recovery is complete; do not repeat completed audits. Work source → regression → one atomic commit → exact-SHA Actions. Do not ask the user what to do next.

## Repository state and rules
- Repository: `Arlene206/padavan-4.4-2`; target `main`.
- Parent before the current checker-repair commit: `9fc47d934f27a885da6bad5978d4036225db38a3`; resolve the commit SHA from live `refs/heads/main`.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; never modify.
- PR #1 is closed and unmerged, not a development target.
- Multi-file work uses one complete Git tree, one atomic commit and non-forced `expected_sha` ref update. No force-push or partial writes.
- Preserve GNU89, uClibc/MIPS, ABI, board compatibility and runtime ordering. No local full checkout, full MIPS build or physical-router test is claimed.

## Source changes completed in this segment
- `794fa26afff8af1137a7ac99d9d65b8a47370ebb`: SQM stop/start/restart normalize child wait status through `rc_service_eval_failure_errno()`; its workflow runs shared GNU89 ASan/UBSan regression.
- `c763b770659abec178c8567b10864a3f85ddc09d`: WireGuard stop/start/restart use the same normalization while preserving enable/remote authorization gates and launcher locking.
- `f91c05a3849d6574f8105112c9525836da5a2020`: DNS Forwarder stop/start/restart use the shared adapter.
- `9847301c17aa441233439cdaf0c1ff38f5b07148`: repaired the DNS checker's doubled backslash in a Python newline marker.
- `9fc47d934f27a885da6bad5978d4036225db38a3`: Adbyby stop/start/restart/update use a normalized action adapter; protected-listener authorization and serialized script actions remain intact. Its checker/workflow include shared errno regression.
- Current checker-repair commit updates Firewall Startup and PID1 queue contracts for SQM/WireGuard wrappers; no production C source changes here.

Earlier completed work:
- USB/printer + shared helper: `a06872570c2cfb02ebd6fce115df4d96ba0ccebe` through `d0a7fc7d073959a6de600b0f7e63c7c5ecd22063`.
- VPN client: `205d0417b8de4e6e78c23c97494dca89b67aa3bf` and checker follow-ups `c871c629ef09b1490f55c2c898119691881dc6fd`, `50d577e096a6cc39fcbf8ba6bd249635f65a72e6`.
- iNIC: `3351295e1b996eabfc27478383a9c8421afa9564`; LAN-auth: `bd03ef9871e3ac7e988c5860726cf6b5bd16a95d`.

## Exact-SHA Actions evidence / known failures
- SHA `794fa26afff8af1137a7ac99d9d65b8a47370ebb`: SQM #52679955825 PASS and workflow-size #52679955847 PASS. PID1 queue #52679956585 FAILED because embedded contract expected raw SQM/WireGuard `eval()`; corrected in this checker repair. Process fail-closed #52679956661 and XY-C1 #52679956570 were in progress; DBDC #52679956058 and LAN bridge wait #52679956662 queued at last check.
- SHA `c763b770659abec178c8567b10864a3f85ddc09d`: WireGuard #52680098519 PASS; SQM #52680098047 PASS; process inventory #52680098251 PASS; workflow-size #52680098236 PASS. Firewall Startup #52680098455 FAILED because its checker expected direct WireGuard `eval()`; corrected here. XY-C1 #52680098130 was in progress; DBDC #52680098069 queued at last inspection.
- SHA `f91c05a3849d6574f8105112c9525836da5a2020`: size guard #52680219153 PASS; Adbyby existing regression #52680218440 PASS; WireGuard #52680219131 in progress; DNS Forwarder #52680219197 queued at last check; process inventory #52680218999 in progress; many independent jobs pending/queued/cancelled.
- SHA `9847301c17aa441233439cdaf0c1ff38f5b07148`: DNS Forwarder #52680351412 queued; AI handoff #52680351481 cancelled at last check.
- SHA `9fc47d934f27a885da6bad5978d4036225db38a3`: Adbyby #52680557059 in progress; Firewall #52680557751, PID1 #52680556974, DNS #52680556930, SQM #52680557944, WireGuard #52680557917 and size guard #52680557759 queued; process inventory #52680557572 and fail-closed #52680557768 pending.
- The two FAILs above are historical checker-contract mismatches before runtime regression steps. Their fixes must be validated on a newer exact SHA; do not treat the old failures as PASS.

## Exact first action for next GPT
1. Fetch live main and inspect exact-SHA Adbyby, Firewall Startup and PID1 queue runs for this checker-repair commit. Read first failed step logs and fix actual causes.
2. Recheck DNS, SQM and WireGuard runs on exact SHAs; do not wait on unrelated PENDING jobs.
3. Continue caller-backed direct `eval()` review only where callers expect errno-style status. Leave command-status/fire-and-forget APIs unchanged; add targeted regression and atomic commit.

## Mandatory checkpoint
Before ending, verify live main, frozen backup and relevant exact-head Actions. Refresh this handoff when task, SHA or CI facts change; keep `dev_log.md` under its rotation threshold.

## Execution rules
Startup recovery is complete. No force-push, partial file commits or backup mutation. Never claim unobserved tests, Actions, firmware artifacts or hardware results. Leave the next GPT one concrete first action.
