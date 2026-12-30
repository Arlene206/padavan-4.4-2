# Session Handoff

# Cross-session execution mandate

Continue as the same maintainer on live `main`. Startup recovery is complete; do not repeat completed audits. Use one atomic main commit per logical source/test/workflow milestone, with a complete Git tree and non-forced compare-and-swap update against the exact parent SHA. Work source → regression → commit → exact-SHA Actions. Continue independent work while CI is pending. Do not ask the user what to do next.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; authorized branch: `main`.
- Parent before this AdGuardHome checker correction: `9c7e4199fb83081d29d3360da2e70af61bc8d49b`; read resulting main SHA after update.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; never modify.
- PR #1 remains closed/unmerged.
- Preserve GNU89, uClibc/MIPS, ABI, board compatibility and firewall/listener safety. No local full checkout, full firmware build, image or router validation is claimed.

## Active task

Caller-backed audit of errno-style launcher status propagation. `rc_service_eval_failure_errno()` maps child wait failures to errno-style service errors (exit 1, 17, 127 and 255 → EIO when no real operation errno is captured).

Production fixes:
- `794fa26afff8af1137a7ac99d9d65b8a47370ebb`: SQM.
- `c763b770659abec178c8567b10864a3f85ddc09d`: WireGuard, preserving enable/authorization gates.
- `f91c05a3849d6574f8105112c9525836da5a2020`: DNS Forwarder.
- `9fc47d934f27a885da6bad5978d4036225db38a3`: Adbyby.
- `53e16074bcc0b072c0b925ea8403581401d219d6`: AliDDNS.
- `3366a371d801ef10493496244349c5734eeb4443`: AdGuardHome, preserving firewall stop hook, checked enable gate, protected-listener preflight, and atomic launcher restart.
- Checker/documentation commits: `9847301c17aa441233439cdaf0c1ff38f5b07148`, `252186e9e6780a59ea9d37adc3b0018196257c5e`, `ab55c59f4460f9fb3f5b5bca9e18d160887d2dcd`, `6bdf8fe8352d5eae9af5fc7ea7f409f1cda3ae45`, `b6380bfe0ff3d266f3f537beaa73eeb3b975f9a6`.
- Current change only fixes checker definition order after the AdGuardHome workflow reported a NameError.

## Verification boundary

- Earlier exact-SHA PASS: SQM #52679955825; WireGuard #52680098519; SQM on WG SHA #52680098047; process inventory #52680098251; workflow-size #52679955847/#52680098236.
- Checker recoveries confirmed: PID1 #52681091822 PASS; Adbyby #52681203274 PASS; AI handoff #52681354944/#52681444782 PASS; Firewall Startup #52681444822 PASS.
- AliDDNS SHA `53e16074bcc0b072c0b925ea8403581401d219d6`, #52681766313 failed at final source assertion only; all preceding shell/API/CA/HMAC checks and shared GNU89 ASan/UBSan regression passed. Corrected compacted matcher in `9c7e4199fb83081d29d3360da2e70af61bc8d49b`; new run #52682129796 was QUEUED at last query.
- AdGuardHome SHA `3366a371d801ef10493496244349c5734eeb4443`, #52682016206 failed after shared status regression PASSED; cause was checker NameError because wrapper body variables were referenced before declaration. Corrected here; exact-SHA rerun required.
- On SHA `3366a371...`, Firewall #52682016376 queued; SQM #52682016477 in progress; AliDDNS #52682016431 cancelled when superseded; AI handoff #52682016373 cancelled; workflow-size #52682016483 success; WireGuard #52682016447 success.
- No local MIPS full build, firmware image validation or physical-router L3/L4 is claimed. All stated shared sanitizer results are GitHub Actions results.

## Exact first action for the next GPT

1. Fetch live main and inspect exact-SHA AdGuardHome config/security, AliDDNS transport, AI handoff and workflow-size. Read the first failure logs if any.
2. Continue caller-backed direct `eval()` review where consumers expect errno-style results. Next promising candidates: vlmcsd/iperf3 protected-listener starts and SCUT/MentoHUST notification restarts. Preserve process-presence and fail-closed stop/restart semantics; do not change void/fire-and-forget APIs such as `start_ddnsto()`.
3. Keep source → targeted regression → atomic commit → exact-SHA Actions.

## Mandatory handoff checkpoint

Every session must verify live main, frozen backup, relevant exact-head Actions, validation boundary and next task before ending. The checkpoint is mandatory; a document edit is conditional. If current facts and first action remain accurate, make no documentation-only commit.

## Before context exhaustion

Finish current safe slice and commit atomically. Record pending run IDs and exact SHAs, and continue independent work. Never claim unobserved tests, builds, firmware artifacts or hardware validation.

## Execution constraints

No feature branches, no PR-based development, no force-push, no partial multi-file commits and no writes to frozen backup. Re-fetch main before every write and reject stale expected SHA. Preserve all architecture, safety, ABI and compatibility requirements.
