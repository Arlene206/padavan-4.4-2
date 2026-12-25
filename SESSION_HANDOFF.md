# SESSION HANDOFF — 2026-12-25 (VPN listener authorization and stale-state cleanup)

## Cross-session execution mandate

Continue the same development workstream on `main` only. The startup protocol, branch inventory, and protected-backup check were completed earlier in this conversation; do not repeat them without new drift evidence. For each logical slice, modify source and regression coverage, run available tests, create all changed blobs plus one complete Git tree and one atomic main commit, then advance `main` with `force=false` and `expected_sha`. Never force-push, publish partial commits, use a work branch, or create a PR. Inspect push Actions for the exact resulting SHA. PENDING checks do not block independent work; triage every relevant failure. Keep the log newest-first and update this handoff only when the next action or validation boundary changes.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`.
- Active branch: `main`; current base SHA for this checker correction: `5743b564a259640cb1bd8a48b4c8c56647ec8dac`.
- Protected archival branch: `backup/pre-plugin-overhaul-2026-11-14` at `72f4f157a084f8184b9597ca5bf334b8080e5807`; never modify or delete it.
- Startup recovery, protocol/handoff/roadmap/log reading, branch inventory, backup confirmation and legacy PR #1 inventory were completed once. Do not repeat broad audits without drift evidence.
- Continue engineering and validation on main only.

## Active task

- Runtime VPN listener containment is the active module. The production fix now stops stale VPN Server listener state when the checked enable flag is false, using the already-held lifecycle lock and shared-xl2tpd restoration path.
- Exact-head VPN server lifecycle run `51819445335` on `5743b564a259640cb1bd8a48b4c8c56647ec8dac`: PASS. Exact-head AI handoff `51819445320`: PASS.
- Exact-head Firewall Startup run `51819445412` failed at the new source checker line 92. Its raw-string assertion assumed the C call and quoted phase text were contiguous; the actual source wraps the phase literal onto the next line. This checker-only correction compares the normalized call in the whitespace-compacted code body. The service-name label remains verified against the raw body to preserve spaces inside C string literals.
- Exact-head Process inventory/lifecycle run `51819445274` and XY-C1 Firmware `51819445282` were IN_PROGRESS at the last poll. Process main-inventory companion `51819445220` was also in progress.
- Next exact-SHA Actions must confirm Firewall Startup and process suites. No local checkout/toolchain is available; do not claim local test execution.

## Completed source slice

- `d28183aa3add19ea0370a20f01976090298bfcd7` added strict PPPoE manual-mode policy `rc_wan_nvram_pppoe_manual_mode_status()` and GNU89 regression cases for modes 0/1/2, invalid negative/out-of-range values, read errors, and NULL output.
- `5247f7a9aebcea33734e8e62bb610efc7170ccb9` expanded the WAN DNS source checker so it checks the complete PPPoE read-failure branch instead of a fixed 600-character window. Exact-head WAN route run `51815346088` on `6e802d44dce59ff80b76dce0a6b2d7d3b612aa6b` passed.
- `6e802d44dce59ff80b76dce0a6b2d7d3b612aa6b` moved one validation call into the USB modem RAS branch and removed a duplicate from regular PPP. Both PPPoE paths now validate before AP-client wait/underlay setup; PPTP/L2TP compatibility is retained.
- This handoff's commit fixes only two misspelled references in `scripts/check_modem_wan_start_status.py`: `ppppoe_manual_mode_call` -> `pppoe_manual_mode_call`. The failure was caught by Firewall Startup run `51815346282`, job `160189620716`, step 26. The C UPnP/firewall restart regression and modem policy binary passed before the Python checker raised NameError.

## Verification boundary

- SHA `5743b564a259640cb1bd8a48b4c8c56647ec8dac`: VPN Server lifecycle `51819445335` PASS; AI handoff `51819445320` PASS; Firewall Startup `51819445412` FAIL only at the new disabled-start checker assertion's line-wrap mismatch. The new checker correction is committed separately for exact-head rerun.
- Process inventory/lifecycle `51819445274`, Process inventory companion `51819445220`, and XY-C1 `51819445282` were IN_PROGRESS at last poll.
- No local checkout/compiler; local tests are NOT RUN. Firmware L3 remains NOT VERIFIED until Build, TRX verification and artifact upload all pass on one exact production-source SHA; physical-router L4 remains NOT VERIFIED.

## Exact first action for the next GPT

1. Fetch live `main` and inspect the exact-head Firewall Startup rerun for THIS checker correction; fix any next real failure without weakening production contracts.
2. Confirm Process inventory/lifecycle `51819445274`, Process inventory companion `51819445220`, and XY-C1 `51819445282` final states on base `5743b564a259640cb1bd8a48b4c8c56647ec8dac`. Check XY Build/TRX/artifact as a same-SHA gate.
3. Once VPN/Firewall gates are green, resume a distinct P1 module from the roadmap. Keep L3/L4 claims bounded to their evidence and never touch the protected backup.

## Stop conditions

Before handing off, ensure the live handoff contains exact active SHA, validation result, blockers, and the next concrete code action. Record any code/documentation commit in `dev_log.md`; never add a documentation-only commit solely to record CI completion. Do not claim production build or hardware success beyond exact evidence.


## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect the live repository state and compare it with this handoff before ending or handing off. Verify the meaningful source baseline, active task/progress, relevant exact-head Actions state, validation boundary, unresolved blockers, and exact first action. If any next-session-critical fact is stale or missing, update this handoff in place. If all facts and the first action remain accurate, explicitly conclude the check with no file change and no commit. Before context exhaustion, finish the current safe slice, atomically commit it, inspect exact-SHA Actions, and preserve the next concrete action.
