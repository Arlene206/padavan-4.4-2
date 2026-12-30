# Session Handoff

# Cross-session execution mandate

Continue as the same maintainer on live `main`. Startup recovery is complete; do not repeat completed audits. Use one atomic main commit for each logical source/test/workflow milestone, created from a complete Git tree and pushed with a non-forced compare-and-swap against the exact parent SHA. Work source → regression → commit → exact-SHA Actions. Continue independent work while CI is pending. Do not ask the user what to do next.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; authorized branch `main`.
- Parent before this AliDDNS checker repair: `3366a371d801ef10493496244349c5734eeb4443`; resolve the commit SHA from live main after update.
- Frozen branch `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; read-only permanently.
- PR #1 remains closed and unmerged.
- Preserve GNU89, uClibc/MIPS, ABI, board compatibility, runtime order and listener/firewall safety.
- No local full checkout, full MIPS build, firmware image or physical-router validation is claimed.

## Active task

Caller-backed review of errno-style service status propagation. The helper `rc_service_eval_failure_errno()` in `trunk/user/rc/src/service_start_status.h` maps nonzero child wait statuses to an errno-style service error (ordinary exits 1, 17, 127 and 255 map to EIO unless a real operation errno was captured).

Recent production commits:
- `794fa26afff8af1137a7ac99d9d65b8a47370ebb`: SQM lifecycle wrapper normalization.
- `c763b770659abec178c8567b10864a3f85ddc09d`: WireGuard lifecycle wrapper normalization with authorization gates.
- `f91c05a3849d6574f8105112c9525836da5a2020`: DNS Forwarder lifecycle normalization.
- `9fc47d934f27a885da6bad5978d4036225db38a3`: Adbyby stop/start/restart/update normalization, preserving authorization and serialized shell actions.
- `53e16074bcc0b072c0b925ea8403581401d219d6`: AliDDNS stop/start/restart normalization; specifically repairs start's prior bug where errno was normalized but raw wait status was returned.
- `3366a371d801ef10493496244349c5734eeb4443`: AdGuardHome stop/start/restart normalization; preserves fatal firewall stop hook, checked NVRAM gate, listener preflight and one-script restart transaction.
- Prior checker/doc commits: `9847301c17aa441233439cdaf0c1ff38f5b07148`, `252186e9e6780a59ea9d37adc3b0018196257c5e`, `ab55c59f4460f9fb3f5b5bca9e18d160887d2dcd`, `6bdf8fe8352d5eae9af5fc7ea7f409f1cda3ae45`, `b6380bfe0ff3d266f3f537beaa73eeb3b975f9a6`.
- This commit fixes a compacted-string test matcher; production C is unchanged.

Earlier work remains on main:
- USB/printer/shared helper commits `a06872570c2cfb02ebd6fce115df4d96ba0ccebe` through `d0a7fc7d073959a6de600b0f7e63c7c5ecd22063`.
- VPN client `205d0417b8de4e6e78c23c97494dca89b67aa3bf`, checker follow-ups `c871c629ef09b1490f55c2c898119691881dc6fd`, `50d577e096a6cc39fcbf8ba6bd249635f65a72e6`.
- iNIC `3351295e1b996eabfc27478383a9c8421afa9564`; LAN-auth `bd03ef9871e3ac7e988c5860726cf6b5bd16a95d`.

## Verification boundary

- Exact prior results: SQM #52679955825 PASS; WireGuard #52680098519 PASS and SQM #52680098047 PASS; process inventory #52680098251 PASS; size guards #52679955847/#52680098236 PASS.
- Confirmed checker recoveries: PID1 #52681091822 PASS; Adbyby #52681203274 PASS; AI handoff #52681354944 PASS and #52681444782 PASS; Firewall Startup #52681444822 PASS.
- AliDDNS SHA `53e16074bcc0b072c0b925ea8403581401d219d6`, workflow #52681766313 FAILED only at final Python source assertion. Steps 3–14 passed, including shared GNU89 ASan/UBSan child-status regression; cause: whitespace-compacted source searched with a non-compacted expected string. Fixed in this checker-only commit; new SHA required.
- AdGuardHome SHA `3366a371d801ef10493496244349c5734eeb4443`: AdGuardHome config security #52682016206 IN_PROGRESS at last poll; AI handoff #52682016373 QUEUED; Firewall #52682016376 and AliDDNS #52682016431 queued; numerous independent repository checks were queued/pending/in progress. No completion may be inferred.
- No local full MIPS build, firmware image validation or physical-router L3/L4 is claimed. Sanitizer/shell PASS observations came from the exact Actions listed above.

## Exact first action for the next GPT

1. Fetch live main and inspect new exact-head AliDDNS transport run, AdGuardHome config/security #52682016206 and AI handoff/workflow-size checks. Read any failed job's first causal log.
2. Continue caller-backed review of direct `eval()` returns where consumers expect errno-style status. Next high-confidence candidates: vlmcsd/iperf3 protected-listener starts and SCUT/MentoHUST notification restarts. Do not change void/fire-and-forget functions such as `start_ddnsto()`.
3. Preserve one atomic tree/commit per logical task and exact-SHA Actions verification.

## Mandatory handoff checkpoint

Every session must verify live main, frozen backup, relevant exact-head Actions, validation boundary and next task before ending. The checkpoint is mandatory; a document edit is conditional. If current facts and first action remain accurate, make no documentation-only commit.

## Before context exhaustion

Finish the current safe slice and commit atomically. While CI is pending, record exact run ID/SHA and continue independent tasks. Never claim unobserved tests, builds, firmware artifacts or hardware validation.

## Execution constraints

No feature branches, no PR-based development, no force-push, no partial multi-file commits and no writes to frozen backup. Re-fetch main before every write; reject stale expected SHA. Preserve architecture, safety, ABI and compatibility.
