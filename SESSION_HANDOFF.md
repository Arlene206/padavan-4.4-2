# SESSION HANDOFF — 2026-12-25 (PPPoE selector validation and checker repair)

## Cross-session execution mandate

Continue the same development workstream on `main` only. The startup protocol, branch inventory, and protected-backup check were completed earlier in this conversation; do not repeat them without new drift evidence. For each logical slice, modify source and regression coverage, run available tests, create all changed blobs plus one complete Git tree and one atomic main commit, then advance `main` with `force=false` and `expected_sha`. Never force-push, publish partial commits, use a work branch, or create a PR. Inspect push Actions for the exact resulting SHA. PENDING checks do not block independent work; triage every relevant failure. Keep the log newest-first and update this handoff only when the next action or validation boundary changes.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`.
- Active branch: `main`. This handoff is included in the commit immediately following base SHA `6e802d44dce59ff80b76dce0a6b2d7d3b612aa6b`; the resulting commit is THIS COMMIT.
- Protected backup: `backup/pre-plugin-overhaul-2026-11-14` at `72f4f157a084f8184b9597ca5bf334b8080e5807`; never modify, merge from, or delete it.
- Startup recovery and the legacy branch/PR inventory were completed once earlier in this conversation. Do not rerun a broad repository audit merely because a new chat starts.

## Active task

- Main at the start of this repair: `6ef1791f06d205cad2628af2d33ffb20fe8d3ec0`.
- The production PPPoE selector changes are present in both regular PPP and USB RAS startup. This pass fixes a whitespace-normalization bug in the Python source checker: `start_wan()` is first passed through `compact()`, but the expected call string was stripped of spaces while the actual branch retained the single normalized spaces. The comparison therefore failed despite the source call being present.
- Exact-head push run results for `6ef179...`: WAN route status `51815672195` PASS; Firewall Startup `51815672289`, USB modem identity `51815672245`, XY-C1 `51815672284`, and process inventory/lifecycle `51815672263` failed at the same PPPoE checker assertion; AI handoff contract `51815672252` failed because the live handoff lacked its required mandatory checkpoint section.
- No firmware L3 is claimed for the PPPoE source SHA: the XY-C1 workflow stopped at the source checker before Build/TRX/artifact. The earlier L3 pass applies only to `ad98e691414f32d92007b0e7bc2c6fb87741e26f`.
- A separate process-inventory workflow script printed parser assertions in the same combined step, but the final failing traceback in run `51815672263` was the PPPoE source checker assertion. Revisit only if its next exact-SHA run still fails after this correction.
## Completed source slice

- `d28183aa3add19ea0370a20f01976090298bfcd7` added strict PPPoE manual-mode policy `rc_wan_nvram_pppoe_manual_mode_status()` and GNU89 regression cases for modes 0/1/2, invalid negative/out-of-range values, read errors, and NULL output.
- `5247f7a9aebcea33734e8e62bb610efc7170ccb9` expanded the WAN DNS source checker so it checks the complete PPPoE read-failure branch instead of a fixed 600-character window. Exact-head WAN route run `51815346088` on `6e802d44dce59ff80b76dce0a6b2d7d3b612aa6b` passed.
- `6e802d44dce59ff80b76dce0a6b2d7d3b612aa6b` moved one validation call into the USB modem RAS branch and removed a duplicate from regular PPP. Both PPPoE paths now validate before AP-client wait/underlay setup; PPTP/L2TP compatibility is retained.
- This handoff's commit fixes only two misspelled references in `scripts/check_modem_wan_start_status.py`: `ppppoe_manual_mode_call` -> `pppoe_manual_mode_call`. The failure was caught by Firewall Startup run `51815346282`, job `160189620716`, step 26. The C UPnP/firewall restart regression and modem policy binary passed before the Python checker raised NameError.

## Verification boundary

- Base SHA `6e802d44dce59ff80b76dce0a6b2d7d3b612aa6b`: WAN route regression `51815346088` SUCCESS; AI handoff docs `51815346257` SUCCESS; Firewall Startup `51815346282` FAILURE due to the above checker NameError. The correction is in THIS COMMIT.
- XY-C1 firmware run `51815346082` was IN_PROGRESS when last inspected. The previous firmware run `51815051500` on `d28183a...` failed at the same checker typo before Build/TRX, so no L3 is claimed for the new PPPoE source changes.
- Exact-head push Actions for THIS COMMIT must be fetched next. Verify Firewall Startup, USB modem/WAN source-contract workflows, AI docs, and XY-C1. If the corrected checker fails, fetch its job logs and repair the real cause.
- A prior exact firmware L3 pass exists only for production SHA `ad98e691414f32d92007b0e7bc2c6fb87741e26f`, artifact `17858549356`, SHA-256 `17a1d0d45dd429e2cd9926c45acb6c60726df6ad6e167b8da32f75933959a875`. That result does not validate later WAN source changes. Require Build + TRX + artifact success on one exact production SHA before advancing the L3 baseline.
- Physical router validation was not performed. L4 remains NOT VERIFIED.
- Local source checkout/tests were unavailable in this environment; do not report local tests as run.

## Exact first action for the next GPT

1. Fetch live `main`; inspect exact-head push Actions for the new repair SHA. Confirm WAN route, Firewall Startup, USB modem/WAN, process inventory/lifecycle, AI handoff, and XY-C1 results.
2. If the PPPoE source checker now passes, let the XY-C1 workflow finish and check Build, TRX verification and artifact upload on that same SHA before claiming L3.
3. Triage any remaining failing job from its actual last traceback and repair only the demonstrated failure. Continue independent source/test work while unrelated checks are pending.
4. The earlier setsid/EPERM and pidfile ENOENT paths were inspected; no reproducible defect was found. Select the next caller-backed P1 issue from the roadmap only after these exact-SHA blockers are resolved.
5. Keep firmware L4 marked NOT VERIFIED until a physical-router test exists; do not touch the protected backup branch.
## Stop conditions

Before handing off, ensure the live handoff contains exact active SHA, validation result, blockers, and the next concrete code action. Record any code/documentation commit in `dev_log.md`; never add a documentation-only commit solely to record CI completion. Do not claim production build or hardware success beyond exact evidence.


## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect the live repository state and compare it with this handoff before ending or handing off. Verify the meaningful source baseline, active task/progress, relevant exact-head Actions state, validation boundary, unresolved blockers, and exact first action. If any next-session-critical fact is stale or missing, update this handoff in place. If all facts and the first action remain accurate, explicitly conclude the check with no file change and no commit. Before context exhaustion, finish the current safe slice, atomically commit it, inspect exact-SHA Actions, and preserve the next concrete action.
