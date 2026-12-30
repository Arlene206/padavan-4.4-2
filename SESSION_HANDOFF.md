# Session Handoff

# Cross-session execution mandate

Continue as the same maintainer on live `main`. Startup recovery is complete; do not repeat completed audits. Use one atomic main commit for each logical source/test/workflow milestone, created from a complete Git tree and pushed with a non-forced compare-and-swap against the exact parent SHA. Work source → regression → commit → exact-SHA Actions. Continue independent work while CI is pending. Do not ask the user what to do next.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; authorized development branch: `main`.
- Parent before the AdGuardHome lifecycle fix: `53e16074bcc0b072c0b925ea8403581401d219d6`; resolve the resulting SHA from live `refs/heads/main`.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; read-only forever.
- PR #1 remains closed and unmerged; not a development target.
- Preserve GNU89, uClibc/MIPS, ABI, board compatibility, runtime order and firewall/listener safety invariants.
- No local full checkout, complete MIPS firmware build, image validation or physical-router testing is claimed.

## Active task

Caller-backed audit of service launcher status propagation. `rc_service_eval_failure_errno()` in `trunk/user/rc/src/service_start_status.h` maps normal child exits 1, 17, 127 and 255 to EIO unless a real operation errno was captured.

Recent production fixes:
- `794fa26afff8af1137a7ac99d9d65b8a47370ebb`: SQM stop/start/restart.
- `c763b770659abec178c8567b10864a3f85ddc09d`: WireGuard stop/start/restart, retaining authorization gates.
- `f91c05a3849d6574f8105112c9525836da5a2020`: DNS Forwarder stop/start/restart.
- `9fc47d934f27a885da6bad5978d4036225db38a3`: Adbyby stop/start/restart/update, preserving listener authorization and shell serialization.
- `53e16074bcc0b072c0b925ea8403581401d219d6`: AliDDNS stop/start/restart; fixes start's previous bug where it restored normalized errno but returned raw child status. Checked enable state and one-action restart preserved.
- This AdGuardHome slice normalizes stop/start/restart and preserves its fatal firewall-containment stop hook, checked enable gate, protected-listener preflight and shell lifecycle transaction.

Checker/workflow follow-ups:
- `9847301c17aa441233439cdaf0c1ff38f5b07148`: DNS checker newline-marker fix.
- `252186e9e6780a59ea9d37adc3b0018196257c5e`: Firewall/WireGuard and PID1/SQM/WireGuard checker contracts.
- `ab55c59f4460f9fb3f5b5bca9e18d160887d2dcd`: Adbyby restart checker dispatch.
- `6bdf8fe8352d5eae9af5fc7ea7f409f1cda3ae45`: handoff schema repair.
- `b6380bfe0ff3d266f3f537beaa73eeb3b975f9a6`: Firewall Adbyby protected-listener checker dispatch.

Earlier work:
- USB/printer and shared helper: `a06872570c2cfb02ebd6fce115df4d96ba0ccebe` through `d0a7fc7d073959a6de600b0f7e63c7c5ecd22063`.
- VPN client: `205d0417b8de4e6e78c23c97494dca89b67aa3bf`, checker follow-ups `c871c629ef09b1490f55c2c898119691881dc6fd`, `50d577e096a6cc39fcbf8ba6bd249635f65a72e6`.
- iNIC: `3351295e1b996eabfc27478383a9c8421afa9564`; LAN-auth: `bd03ef9871e3ac7e988c5860726cf6b5bd16a95d`.

## Verification boundary

- Earlier exact-SHA evidence: SQM #52679955825 PASS; WireGuard #52680098519 PASS, SQM #52680098047 PASS, process inventory #52680098251 PASS, size guards #52679955847/#52680098236 PASS.
- Historical failures were dependent source-contract mismatches: PID1 #52679956585, Firewall #52680098455/#52681091757, Adbyby #52680557059, AI docs #52681091834. Later commits corrected these. Confirmed recovery: PID1 #52681091822 PASS; Adbyby #52681203274 PASS; AI handoff #52681354944 and #52681444782 PASS; Firewall Startup #52681444822 PASS; MiniUPnP regressions on `b6380bf...` PASS.
- AliDDNS exact SHA `53e16074bcc0b072c0b925ea8403581401d219d6`: Actions query returned AliDDNS #52681766313 QUEUED, and most related workflow runs were QUEUED; no conclusion inferred. AI handoff #52681766190 and RC module preflight #52681765023 were IN_PROGRESS at the query.
- Current AdGuardHome commit will require its own exact-SHA Actions inspection.
- No local full checkout, MIPS firmware build, image validation or physical-router L3/L4 is claimed. Shared sanitizer/shell runs were only claimed where observed on GitHub Actions.

## Exact first action for the next GPT

1. Fetch live main and inspect exact-SHA AdGuardHome config/security, AliDDNS API transport, AI handoff and workflow-size Actions for the current tip. Open causal logs for any failure.
2. Recheck AliDDNS #52681766313 and other relevant exact-SHA workflows. Do not infer status across commits.
3. Continue caller-backed direct `eval()` review only where service callers demonstrably expect errno-style statuses. Next promising paths: vlmcsd/iperf3 protected-listener starts and SCUT/MentoHUST notification paths. Do not modify void/fire-and-forget APIs such as `start_ddnsto()`.

## Mandatory handoff checkpoint

Every session must verify live main, frozen backup, relevant exact-head Actions, validation boundary and the next concrete task before ending. The checkpoint is mandatory; a document edit is conditional. If current facts and the first action remain accurate, make no documentation-only commit.

## Before context exhaustion

Finish the current safe slice, update related regression/workflow integration and commit atomically. If CI remains PENDING, record run ID and exact SHA, continue independent work, and leave one precise next action. Never claim tests, commits, artifacts, firmware validation or hardware checks that were not actually performed.

## Execution constraints

No feature branches, no PR-based development, no force-push, no partial multi-file commits and no writes to frozen backup. Re-fetch main before every write and reject stale parents. Preserve all architecture, safety, compatibility and required tests.
