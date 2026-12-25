# SESSION HANDOFF — 2026-12-25 (wireless startup rollback inter-band gate)

## Cross-session execution mandate

Continue the same development workstream on `main` only. The startup protocol, branch inventory, and protected-backup check were completed earlier in this conversation; do not repeat them without new drift evidence. For each logical slice, modify source and regression coverage, run available tests, create all changed blobs plus one complete Git tree and one atomic main commit, then advance `main` with `force=false` and `expected_sha`. Never force-push, publish partial commits, use a work branch, or create a PR. Inspect push Actions for the exact resulting SHA. PENDING checks do not block independent work; triage every relevant failure. Keep the log newest-first and update this handoff only when the next action or validation boundary changes.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`.
- Active branch: `main`; current source repair base SHA: `7a409e990399caf25a5e4f88f5780b6c6951293d`.
- Protected archival backup `backup/pre-plugin-overhaul-2026-11-14` remains at `72f4f157a084f8184b9597ca5bf334b8080e5807`; do not modify it.
- Startup recovery and project-document/branch inventory were completed once; do not repeat broad audit without drift.
- Main-only complete-tree atomic commits, expected-SHA non-force updates.

## Active task

- The prior PID 1 notification retry alarm-fallback fix is already present; this pass found no new safe auto-retry defect in the existing event action completion logic, so no automatic non-idempotent action retry was introduced.
- New P1 source finding in `start_services_once()`: if 5GHz 802.1X start fails and its authenticator/radio rollback is unconfirmed, the function sets `fatal_rollback_status` but still starts the 2.4GHz authenticator before reaching the fatal gate after both bands.
- This commit adds a tested inter-band gate. A fully verified 5GHz rollback still allows normal 2.4GHz startup; any nonzero cleanup status aborts before 2.4GHz and remaining boot services, preserving the first service failure and PID 1's fatal rollback status.

## Completed source slice

- `d28183aa3add19ea0370a20f01976090298bfcd7` added strict PPPoE manual-mode policy `rc_wan_nvram_pppoe_manual_mode_status()` and GNU89 regression cases for modes 0/1/2, invalid negative/out-of-range values, read errors, and NULL output.
- `5247f7a9aebcea33734e8e62bb610efc7170ccb9` expanded the WAN DNS source checker so it checks the complete PPPoE read-failure branch instead of a fixed 600-character window. Exact-head WAN route run `51815346088` on `6e802d44dce59ff80b76dce0a6b2d7d3b612aa6b` passed.
- `6e802d44dce59ff80b76dce0a6b2d7d3b612aa6b` moved one validation call into the USB modem RAS branch and removed a duplicate from regular PPP. Both PPPoE paths now validate before AP-client wait/underlay setup; PPTP/L2TP compatibility is retained.
- This handoff's commit fixes only two misspelled references in `scripts/check_modem_wan_start_status.py`: `ppppoe_manual_mode_call` -> `pppoe_manual_mode_call`. The failure was caught by Firewall Startup run `51815346282`, job `160189620716`, step 26. The C UPnP/firewall restart regression and modem policy binary passed before the Python checker raised NameError.

## Verification boundary

- Baseline SHA `7a409e990399caf25a5e4f88f5780b6c6951293d`: Firewall Startup `51821389195` PASS; AI handoff `51821389181` PASS. MiniUPnP UDP `51821389185` remained IN_PROGRESS at last poll.
- This commit changes `services.c`, the 802.1X boot rollback policy and its GNU89 test, and the Process source checker. The Process workflow compiles the test and runs the checker; exact-head results for this commit are pending.
- No local checkout/compiler is available, so the host binary and Python checker were NOT RUN locally.
- Firmware L3 remains NOT VERIFIED without same-SHA Build/TRX/artifact; physical-router L4 remains NOT VERIFIED.

## Exact first action for the next GPT

1. Inspect exact-head Process inventory/lifecycle Actions for THIS inter-band rollback gate. Verify the GNU89 policy regression and that the source contract proves 2.4GHz startup is unreachable after incomplete 5GHz cleanup.
2. Diagnose any actual compile/contract failure from its job log; PENDING unrelated workflows do not block independent work.
3. Once the process gate is green, take a distinct P1 network/IPv6 or service-lifecycle defect from the roadmap. Keep L3/L4 claims evidence-bounded and never touch the protected backup.

## Stop conditions

Before handing off, ensure the live handoff contains exact active SHA, validation result, blockers, and the next concrete code action. Record any code/documentation commit in `dev_log.md`; never add a documentation-only commit solely to record CI completion. Do not claim production build or hardware success beyond exact evidence.


## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect the live repository state and compare it with this handoff before ending or handing off. Verify the meaningful source baseline, active task/progress, relevant exact-head Actions state, validation boundary, unresolved blockers, and exact first action. If any next-session-critical fact is stale or missing, update this handoff in place. If all facts and the first action remain accurate, explicitly conclude the check with no file change and no commit. Before context exhaustion, finish the current safe slice, atomically commit it, inspect exact-SHA Actions, and preserve the next concrete action.
