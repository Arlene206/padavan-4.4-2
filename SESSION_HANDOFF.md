# SESSION HANDOFF — 2026-12-25 (fail-closed VPN policy read recovery)

## Cross-session execution mandate

Continue the same development workstream on `main` only. The startup protocol, branch inventory, and protected-backup check were completed earlier in this conversation; do not repeat them without new drift evidence. For each logical slice, modify source and regression coverage, run available tests, create all changed blobs plus one complete Git tree and one atomic main commit, then advance `main` with `force=false` and `expected_sha`. Never force-push, publish partial commits, use a work branch, or create a PR. Inspect push Actions for the exact resulting SHA. PENDING checks do not block independent work; triage every relevant failure. Keep the log newest-first and update this handoff only when the next action or validation boundary changes.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`.
- Active branch: `main`; source repair base SHA: `151979157cee6b37a55f8abd84dabdaab121cb25`.
- Protected archival branch `backup/pre-plugin-overhaul-2026-11-14` remains at `72f4f157a084f8184b9597ca5bf334b8080e5807`; never modify it.
- Startup recovery, project-document review, branch inventory and backup confirmation were completed once. Do not repeat broad audit without drift evidence.
- Main-only work; complete Git tree, atomic commit, expected-SHA non-force update.

## Active task

- VPN remote-listener containment is the active source task. `start_vpn_server_locked()` and `reapply_vpn_server_locked()` previously returned on checked enable/AP-mode/type read errors without removing a listener that might already be running.
- `restart_vpn_server()` also read AP mode before acquiring its lifecycle lock, leaving stale listener state untouched on read failure and permitting a race with concurrent lifecycle operations.
- This commit adds locked stop/shared-xl2tpd-restore cleanup for those unknown/invalid policy results, preserves the original checked-read errno, and moves restart AP-mode validation inside the lock. The GNU89 policy test plus VPN/Firewall source contracts are updated.
- Process inventory/lifecycle run `51820329234` completed PASS on base `151979157cee6b37a55f8abd84dabdaab121cb25`. Firewall Startup `51820166383`, AI handoff `51820166374` and HTTPD `51820166385` passed on their respective recorded SHAs before this production commit.
- No local checkout/toolchain is available; local C compilation/full test execution was NOT RUN.

## Completed source slice

- `d28183aa3add19ea0370a20f01976090298bfcd7` added strict PPPoE manual-mode policy `rc_wan_nvram_pppoe_manual_mode_status()` and GNU89 regression cases for modes 0/1/2, invalid negative/out-of-range values, read errors, and NULL output.
- `5247f7a9aebcea33734e8e62bb610efc7170ccb9` expanded the WAN DNS source checker so it checks the complete PPPoE read-failure branch instead of a fixed 600-character window. Exact-head WAN route run `51815346088` on `6e802d44dce59ff80b76dce0a6b2d7d3b612aa6b` passed.
- `6e802d44dce59ff80b76dce0a6b2d7d3b612aa6b` moved one validation call into the USB modem RAS branch and removed a duplicate from regular PPP. Both PPPoE paths now validate before AP-client wait/underlay setup; PPTP/L2TP compatibility is retained.
- This handoff's commit fixes only two misspelled references in `scripts/check_modem_wan_start_status.py`: `ppppoe_manual_mode_call` -> `pppoe_manual_mode_call`. The failure was caught by Firewall Startup run `51815346282`, job `160189620716`, step 26. The C UPnP/firewall restart regression and modem policy binary passed before the Python checker raised NameError.

## Verification boundary

- This commit changes VPN production C, policy helper/test, and both source-contract scripts. Source-level ordering/helper predicates passed; exact-head Actions are required for compilation and integrated regression.
- Parent SHA `151979157cee6b37a55f8abd84dabdaab121cb25`: Process inventory/lifecycle `51820329234` PASS. Prior Firewall Startup `51820166383`, AI handoff `51820166374`, and HTTPD `51820166385` PASS; these precede this repair.
- Earlier VPN Server lifecycle run `51819445335` passed on source SHA `5743b564a259640cb1bd8a48b4c8c56647ec8dac`; the newly added unknown-policy branches need a fresh exact-head run.
- Firmware L3 remains NOT VERIFIED until Build, TRX verification and artifact upload pass on one exact production SHA. Physical-router L4 remains NOT VERIFIED.

## Exact first action for the next GPT

1. Inspect exact-head VPN Server lifecycle and Firewall Startup Actions for THIS repair. Verify lock-before-AP-mode-read ordering, all checked-policy failure stop/restore paths, original errno preservation, and GNU89 unit coverage.
2. Diagnose any compile or contract failure from the exact job log; do not weaken source checks. PENDING unrelated jobs do not block other tasks.
3. Once the VPN gate is green, resume a separate highest-priority P1 RC/PID1 startup or wireless rollback defect. Keep L3/L4 evidence-bounded and never touch the protected backup.

## Stop conditions

Before handing off, ensure the live handoff contains exact active SHA, validation result, blockers, and the next concrete code action. Record any code/documentation commit in `dev_log.md`; never add a documentation-only commit solely to record CI completion. Do not claim production build or hardware success beyond exact evidence.


## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect the live repository state and compare it with this handoff before ending or handing off. Verify the meaningful source baseline, active task/progress, relevant exact-head Actions state, validation boundary, unresolved blockers, and exact first action. If any next-session-critical fact is stale or missing, update this handoff in place. If all facts and the first action remain accurate, explicitly conclude the check with no file change and no commit. Before context exhaustion, finish the current safe slice, atomically commit it, inspect exact-SHA Actions, and preserve the next concrete action.
