# Session Handoff

# Cross-session execution mandate

Continue as the same maintainer on live `main`. Startup recovery is complete; do not repeat completed audits. Use one atomic main commit for each logical source/test/workflow milestone, created from a complete Git tree and pushed with a non-forced compare-and-swap against the exact parent SHA. Work source → regression → commit → exact-SHA Actions. Continue independent work while CI is pending. Do not ask the user what to do next.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; authorized development branch: `main`.
- Parent before this handoff correction: `ab55c59f4460f9fb3f5b5bca9e18d160887d2dcd`; read resulting live SHA from `refs/heads/main`.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; read-only forever.
- PR #1 remains closed and unmerged; not a development target.
- Preserve GNU89, uClibc/MIPS, ABI, board compatibility, runtime order and firewall/listener safety invariants.
- Latest product-source fix remains `9fc47d934f27a885da6bad5978d4036225db38a3`; subsequent commits update contracts/docs, not production C.

## Active task

Caller-backed audit of service launcher status propagation. The common helper `rc_service_eval_failure_errno()` in `trunk/user/rc/src/service_start_status.h` converts failed child wait statuses to errno-style service failures (ordinary exits 1, 17, 127, 255 map to EIO). Recent fixes:

- `794fa26afff8af1137a7ac99d9d65b8a47370ebb`: SQM stop/start/restart.
- `c763b770659abec178c8567b10864a3f85ddc09d`: WireGuard stop/start/restart, retaining enable and remote-listener checks.
- `f91c05a3849d6574f8105112c9525836da5a2020`: DNS Forwarder stop/start/restart.
- `9847301c17aa441233439cdaf0c1ff38f5b07148`: fix DNS checker newline-marker escape.
- `9fc47d934f27a885da6bad5978d4036225db38a3`: Adbyby stop/start/restart/update; protected-listener authorization and lifecycle serialization preserved.
- `252186e9e6780a59ea9d37adc3b0018196257c5e`: Firewall Startup and PID1 embedded checker contracts updated for SQM/WireGuard adapters.
- `ab55c59f4460f9fb3f5b5bca9e18d160887d2dcd`: Adbyby restart checker now expects its normalized action adapter.
- This handoff-only repair responds to an actual required AI documentation workflow failure, and changes no product source.

Earlier work remains on main:
- USB/printer and shared helper: `a06872570c2cfb02ebd6fce115df4d96ba0ccebe` through `d0a7fc7d073959a6de600b0f7e63c7c5ecd22063`.
- VPN client: `205d0417b8de4e6e78c23c97494dca89b67aa3bf`, checker follow-ups `c871c629ef09b1490f55c2c898119691881dc6fd` and `50d577e096a6cc39fcbf8ba6bd249635f65a72e6`.
- iNIC: `3351295e1b996eabfc27478383a9c8421afa9564`; LAN-auth: `bd03ef9871e3ac7e988c5860726cf6b5bd16a95d`.

## Verification boundary

- SQM exact SHA `794fa26...`: SQM lifecycle #52679955825 PASS; workflow-size #52679955847 PASS. PID1 #52679956585 failed on stale direct-eval assertions; corrected by #252186e.
- WireGuard exact SHA `c763b77...`: WireGuard #52680098519 PASS, SQM #52680098047 PASS, process inventory #52680098251 PASS, size guard #52680098236 PASS. Firewall #52680098455 failed because checker expected direct WireGuard eval; corrected by #252186e.
- DNS SHA `f91c05a...`: size guard #52680219153 PASS; Adbyby existing regression #52680218440 PASS; WireGuard #52680219131 later PASS; DNS #52680219197 remained in progress at last inspection.
- DNS checker SHA `9847301...`: DNS #52680351412 queued at last inspection.
- Adbyby SHA `9fc47d9...`: #52680557059 failed only at final checker line 835. Shared GNU89 ASan/UBSan regression and extensive shell suites passed; the checker still expected direct eval in restart. Corrected by #ab55c59.
- Contract-repair SHA `252186e...`: PID1 #52681091822 PASS. Firewall #52681091757 was still in progress at prior check. AI handoff #52681091834 FAILED because this handoff lacked required schema headings/checkpoint wording; this commit restores them. Workflow-size #52681091805 was queued.
- Adbyby checker SHA `ab55c59...`: exact-head Adbyby run was not yet visible at last inspection; verify on current tip.
- No local full checkout, full MIPS cross-build, firmware image validation or physical-router L4 is claimed. GNU89 sanitizer and shell PASS results above were observed in GitHub Actions.

## Exact first action for the next GPT

1. Fetch live `main`; inspect exact-head AI handoff, Adbyby, Firewall Startup and workflow-size Actions from the current tip. Confirm handoff schema and Adbyby checker PASS; inspect first failed job step/log for any red result.
2. Recheck Firewall #52681091757 and DNS/SQM/WireGuard runs by exact commit SHA. Do not infer status across SHAs.
3. Continue caller-backed review of direct `eval()` wrappers only where consumers demonstrably expect errno-style service status. Leave command exit-status and fire-and-forget APIs untouched; inspect callers/tests and add a targeted regression before changing a wrapper.

## Mandatory handoff checkpoint

Every session must verify live main, frozen backup, relevant exact-head Actions, validation boundary and the next concrete task before ending. The checkpoint is mandatory; a document edit is conditional. If current facts and the first action remain accurate, make no documentation-only commit.

## Before context exhaustion

Finish the current safe slice, update related regression/workflow integration and commit atomically. If CI remains PENDING, record run ID and exact SHA, continue independent work, and leave one precise next action. Never claim tests, commits, build artifacts, firmware validation or hardware checks that were not actually performed.

## Execution constraints

No feature branches, no PR-based development, no force-push, no partial multi-file commits and no writes to the frozen backup. Re-fetch main before every write and reject stale parents. Preserve existing safety, architecture, compatibility and required tests.
