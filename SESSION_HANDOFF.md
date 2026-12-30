# Session Handoff

## Cross-session mandate
Continue the same engineering effort on live `main`. Startup recovery is complete; do not repeat completed audits. Work source → regression → one atomic commit → exact-SHA Actions. Do not ask the user what to do next.

## Repository state and rules
- Repository: `Arlene206/padavan-4.4-2`; target `main`.
- Parent before latest checker repair: `252186e9e6780a59ea9d37adc3b0018196257c5e`; resolve resulting SHA from live `refs/heads/main`.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; never modify.
- PR #1 is closed and unmerged.
- Multi-file work: one complete Git tree, one atomic commit, non-forced main update with `expected_sha`. No force-push or partial writes.
- Preserve GNU89, uClibc/MIPS, ABI, board compatibility and runtime ordering. No local full checkout, full MIPS firmware build or physical-router validation is claimed.

## Recent production fixes
- `794fa26afff8af1137a7ac99d9d65b8a47370ebb`: SQM stop/start/restart normalize child wait statuses through `rc_service_eval_failure_errno()`; shared GNU89 ASan/UBSan regression added to workflow.
- `c763b770659abec178c8567b10864a3f85ddc09d`: WireGuard stop/start/restart normalize child wait statuses while preserving enable/remote authorization gates and launcher lock.
- `f91c05a3849d6574f8105112c9525836da5a2020`: DNS Forwarder stop/start/restart use the same normalization adapter.
- `9847301c17aa441233439cdaf0c1ff38f5b07148`: DNS checker newline-marker escape corrected.
- `9fc47d934f27a885da6bad5978d4036225db38a3`: Adbyby stop/start/restart/update use the adapter; protected-listener authorization and serialized script actions preserved; shared regression and workflow wiring added.
- `252186e9e6780a59ea9d37adc3b0018196257c5e`: Firewall revocation checker and PID1 workflow contracts updated for SQM/WireGuard adapters. No production C source changed.
- Latest checker-only Adbyby repair updates the restart expectation to `adbyby_run_action("restart")`; resolve SHA from live main.

Earlier work retained:
- USB/printer helper and shared status work: `a06872570c2cfb02ebd6fce115df4d96ba0ccebe` through `d0a7fc7d073959a6de600b0f7e63c7c5ecd22063`.
- VPN client: `205d0417b8de4e6e78c23c97494dca89b67aa3bf`, checker follow-ups `c871c629ef09b1490f55c2c898119691881dc6fd`, `50d577e096a6cc39fcbf8ba6bd249635f65a72e6`.
- iNIC: `3351295e1b996eabfc27478383a9c8421afa9564`; LAN-auth: `bd03ef9871e3ac7e988c5860726cf6b5bd16a95d`.

## CI observations and causes
- `794fa26...`: SQM #52679955825 PASS; size guard #52679955847 PASS. PID1 #52679956585 FAILED because it expected direct SQM/WireGuard eval dispatch; updated in commit `252186e...`.
- `c763b77...`: WireGuard #52680098519 PASS, SQM #52680098047 PASS, process inventory #52680098251 PASS, size guard #52680098236 PASS. Firewall #52680098455 FAILED because checker expected direct WireGuard eval; updated in `252186e...`.
- `f91c05a...`: size guard #52680219153 PASS; Adbyby existing regression #52680218440 PASS; WireGuard #52680219131 later PASS; DNS #52680219197 had been in progress at last query; other broad workflows varied pending/cancelled.
- `9847301...`: DNS Forwarder #52680351412 queued at last inspection.
- `9fc47d9...`: Adbyby #52680557059 FAILED only at its final Python source-contract step: common GNU89 ASan/UBSan test PASS and extensive shell suites PASS, but checker still expected direct eval in restart. The direct cause is fixed in the latest checker-only commit; re-run required. Firewall #52680557751 / PID1 #52680556974 / DNS #52680556930 / SQM #52680557944 / WireGuard #52680557917 / size #52680557759 were queued at prior inspection; process inventory #52680557572 and fail-closed #52680557768 pending.
- `252186e...`: at last inspection PID1 #52681091822 and two unrelated MiniUPnP checks in progress; Firewall #52681091757, workflow size #52681091805, AI handoff #52681091834 and several unrelated tests queued. The initial REST query returned those latest runs; check updated statuses. Its PID1 and firewall contract corrections require fresh PASS.
- Historical red runs must not be rewritten as PASS. The known failures so far are source contract mismatches before runtime test stages, not failures in the child-wait-status C regression.

## Exact first action for next GPT
1. Fetch live main and inspect fresh Adbyby run triggered by the latest checker repair; inspect Firewall #52681091757 and PID1 #52681091822 for commit `252186e...`. Read causal logs on any FAIL.
2. Recheck DNS/SQM/WireGuard runs by their exact prior SHAs and distinguish PASS from unfinished/cancelled.
3. Continue caller-backed direct `eval()` audit only where caller semantics prove errno-style status is expected. Leave CLI command-result and fire-and-forget APIs untouched. Add focused tests and atomic commits.

## Checkpoint rules
Before ending, verify live main, immutable backup and exact-SHA Actions. Keep this file accurate and root `dev_log.md` below rotation threshold. Startup recovery is complete; do not redo it. No force-push, partial file commits or backup mutation. Never claim unobserved local tests, CI, firmware or hardware results.
