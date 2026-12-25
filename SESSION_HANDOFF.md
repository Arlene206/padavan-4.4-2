# SESSION HANDOFF — 2026-12-25 (wireless startup rollback inter-band gate)

## Cross-session execution mandate

Continue the same development workstream on `main` only. The startup protocol, branch inventory, and protected-backup check were completed earlier in this conversation; do not repeat them without new drift evidence. For each logical slice, modify source and regression coverage, run available tests, create all changed blobs plus one complete Git tree and one atomic main commit, then advance `main` with `force=false` and `expected_sha`. Never force-push, publish partial commits, use a work branch, or create a PR. Inspect push Actions for the exact resulting SHA. PENDING checks do not block independent work; triage every relevant failure. Keep the log newest-first and update this handoff only when the next action or validation boundary changes.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`.
- Active branch: `main`; latest verified source commit: `72e19af2aae8f60caf2daa2f39bb776a31a0e3bb` (`fix(wireless): abort next band after failed rollback`).
- Protected archival backup `backup/pre-plugin-overhaul-2026-11-14` remains at `72f4f157a084f8184b9597ca5bf334b8080e5807`; never modify it.
- Startup recovery and project-document/branch inventory were completed once; do not repeat broad audit without drift evidence.
- Main-only complete-tree atomic commits, expected-SHA non-force updates.

## Active task

- Latest source slice `72e19af2aae8f60caf2daa2f39bb776a31a0e3bb` fixes a P1 wireless boot-order gap: after 5GHz 802.1X start failure, incomplete authenticator/radio rollback previously set PID 1's fatal rollback status but still launched the 2.4GHz authenticator. A new inter-band policy gate aborts before the second band's authenticator and the remaining startup whenever the first band's rollback is unconfirmed; a clean rollback still permits normal 2.4GHz startup.
- The gate has GNU89 regression cases for clean rollback (allow) and incomplete rollback (deny), plus an exact source-contract check requiring the early return before `start_8021x_rt()`.
- A review of AdGuardHome process lifecycle/iptables handling found no additional high-confidence defect, so no speculative source change was made.
- No local checkout/toolchain is available; local compile and test execution were NOT RUN.

## Completed source slice

- `d28183aa3add19ea0370a20f01976090298bfcd7` added strict PPPoE manual-mode policy `rc_wan_nvram_pppoe_manual_mode_status()` and GNU89 regression cases for modes 0/1/2, invalid negative/out-of-range values, read errors, and NULL output.
- `5247f7a9aebcea33734e8e62bb610efc7170ccb9` expanded the WAN DNS source checker so it checks the complete PPPoE read-failure branch instead of a fixed 600-character window. Exact-head WAN route run `51815346088` on `6e802d44dce59ff80b76dce0a6b2d7d3b612aa6b` passed.
- `6e802d44dce59ff80b76dce0a6b2d7d3b612aa6b` moved one validation call into the USB modem RAS branch and removed a duplicate from regular PPP. Both PPPoE paths now validate before AP-client wait/underlay setup; PPTP/L2TP compatibility is retained.
- This handoff's commit fixes only two misspelled references in `scripts/check_modem_wan_start_status.py`: `ppppoe_manual_mode_call` -> `pppoe_manual_mode_call`. The failure was caught by Firewall Startup run `51815346282`, job `160189620716`, step 26. The C UPnP/firewall restart regression and modem policy binary passed before the Python checker raised NameError.

## Verification boundary

- Exact commit SHA `72e19af2aae8f60caf2daa2f39bb776a31a0e3bb`: Process inventory and lifecycle fail-closed regression `51822096822` PASS; Process lifecycle inventory `51822096740` PASS; Firewall Startup `51822096750` PASS; AP/router checked-consumer `51822096805` PASS; AI handoff `51822096817` PASS; SSH detached-daemon startup rollback `51822096838` PASS; 802.1x event-loop/descriptor/RADIUS `51822096841` PASS; HTTPD lifecycle `51822096801` PASS; AdGuardHome config security `51822096824` PASS; DNSMasq lifecycle `51822096848` PASS; NVRAM transaction boundary `51822096763` PASS.
- XY-C1 Firmware Validation `51822096766` is still IN_PROGRESS at `Build XY-C1` on that same source SHA. No completed TRX verification/artifact upload is confirmed yet; L3 remains NOT VERIFIED.
- Physical-router L4 remains NOT VERIFIED. No device test was performed.
- Exact-head source regression CI covers the new wireless inter-band policy and source contract. No local compiler/test run is claimed.

## Exact first action for the next GPT

1. Fetch live `main` and inspect XY-C1 run `51822096766` for exact source SHA `72e19af2aae8f60caf2daa2f39bb776a31a0e3bb`. If Build passes, verify TRX verification and artifact upload on that same run/SHA; if Build fails, read the failing job log and fix the actual build issue.
2. Do not wait on a PENDING firmware job. Continue a distinct P1 item from `REFACTOR_ROADMAP.md`; recent AdGuardHome process/iptables review found no confirmed defect. Avoid repeating the closed VPN/WAN and wireless rollback slices.
3. Keep L3 unverified until Build/TRX/upload all pass on one SHA, keep L4 unverified until a physical router test, and never modify the protected backup.

## Stop conditions

Before handing off, ensure the live handoff contains exact active SHA, validation result, blockers, and the next concrete code action. Record any code/documentation commit in `dev_log.md`; never add a documentation-only commit solely to record CI completion. Do not claim production build or hardware success beyond exact evidence.


## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect the live repository state and compare it with this handoff before ending or handing off. Verify the meaningful source baseline, active task/progress, relevant exact-head Actions state, validation boundary, unresolved blockers, and exact first action. If any next-session-critical fact is stale or missing, update this handoff in place. If all facts and the first action remain accurate, explicitly conclude the check with no file change and no commit. Before context exhaustion, finish the current safe slice, atomically commit it, inspect exact-SHA Actions, and preserve the next concrete action.
