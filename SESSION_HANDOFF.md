# SESSION HANDOFF — 2026-12-25 (DBDC peer authenticator cleanup fail-closed)

## Cross-session execution mandate

Continue the same development workstream on `main` only. The startup protocol, branch inventory, and protected-backup check were completed earlier in this conversation; do not repeat them without new drift evidence. For each logical slice, modify source and regression coverage, run available tests, create all changed blobs plus one complete Git tree and one atomic main commit, then advance `main` with `force=false` and `expected_sha`. Never force-push, publish partial commits, use a work branch, or create a PR. Inspect push Actions for the exact resulting SHA. PENDING checks do not block independent work; triage every relevant failure. Keep the log newest-first and update this handoff only when the next action or validation boundary changes.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`.
- Active branch: `main`; source base before the current atomic DBDC cleanup-policy slice: `a142a155e42ee304db576916bd309ed4044c898f`. This handoff and the source/test change are committed together; inspect live `main` HEAD for the containing commit SHA.
- Protected archival backup `backup/pre-plugin-overhaul-2026-11-14` remains at `72f4f157a084f8184b9597ca5bf334b8080e5807`; never modify it.
- Startup recovery and project-document/branch inventory were completed once; do not repeat broad audit without drift evidence.
- Main-only complete-tree atomic commits, expected-SHA non-force updates.

## Active task

- The previous 5GHz-to-2.4GHz PID 1 inter-band rollback gate is already committed on the parent source line; do not reopen that completed slice.
- Current P1 fix: `wireless_restart_peer_restore_run()` in `wireless_restart_policy.h` previously invoked fail-closed guest-isolation recovery only when peer VIF teardown failed. A failed `stop_authenticator()` could be masked when VIF teardown succeeded. The primary-radio rollback path already fails closed on authenticator shutdown failure, so the peer branch was inconsistent.
- The current slice makes either authenticator-stop failure or VIF-cleanup failure trigger the fail-closed callback once, passing the first cleanup error. Regressions cover each failure independently and both failing together while preserving the original authenticator-start error.
- `wireless-restart-marker.yml` already compiles and runs the changed GNU89 policy regression and includes both changed paths in its push filter. No local compiler/test execution is claimed; inspect exact-head Actions first.

## Completed source slice

- `d28183aa3add19ea0370a20f01976090298bfcd7` added strict PPPoE manual-mode policy `rc_wan_nvram_pppoe_manual_mode_status()` and GNU89 regression cases for modes 0/1/2, invalid negative/out-of-range values, read errors, and NULL output.
- `5247f7a9aebcea33734e8e62bb610efc7170ccb9` expanded the WAN DNS source checker so it checks the complete PPPoE read-failure branch instead of a fixed 600-character window. Exact-head WAN route run `51815346088` on `6e802d44dce59ff80b76dce0a6b2d7d3b612aa6b` passed.
- `6e802d44dce59ff80b76dce0a6b2d7d3b612aa6b` moved one validation call into the USB modem RAS branch and removed a duplicate from regular PPP. Both PPPoE paths now validate before AP-client wait/underlay setup; PPTP/L2TP compatibility is retained.
- This handoff's commit fixes only two misspelled references in `scripts/check_modem_wan_start_status.py`: `ppppoe_manual_mode_call` -> `pppoe_manual_mode_call`. The failure was caught by Firewall Startup run `51815346282`, job `160189620716`, step 26. The C UPnP/firewall restart regression and modem policy binary passed before the Python checker raised NameError.

## Verification boundary

- The parent source SHA `72e19af2aae8f60caf2daa2f39bb776a31a0e3bb` has PASS evidence for Process fail-closed `51822096822`, Process inventory `51822096740`, Firewall Startup `51822096750`, AP/router `51822096805`, AI handoff `51822096817`, SSH rollback `51822096838`, 802.1x event-loop/RADIUS `51822096841`, HTTPD `51822096801`, AdGuardHome config `51822096824`, DNSMasq `51822096848`, and NVRAM boundary `51822096763`.
- The new DBDC peer cleanup policy/test are wired to `wireless-restart-marker.yml`; exact containing-commit Actions are pending at handoff creation. No local compiler/test run is claimed.
- The earlier XY-C1 run `51822096766` was IN_PROGRESS at Build on parent source SHA `72e19af2aae8f60caf2daa2f39bb776a31a0e3bb`; inspect whether it has progressed, but do not wait on it.
- Firmware L3 remains NOT VERIFIED without same-SHA Build/TRX/artifact; physical-router L4 remains NOT VERIFIED.

## Exact first action for the next GPT

1. Read live `main` HEAD, derive the containing commit SHA for this handoff, and inspect its `wireless-restart-marker.yml` Actions run. Confirm the GNU89 peer-restore regression passes; inspect failing job logs and repair any actual failure.
2. Check whether the earlier XY-C1 run `51822096766` on source SHA `72e19af2aae8f60caf2daa2f39bb776a31a0e3bb` has completed. If still pending, continue an independent P1 task instead of waiting. Keep L3 unverified until a single exact production SHA has Build/TRX/artifact PASS.
3. Continue a distinct P1 network/IPv6 or service-lifecycle item from `REFACTOR_ROADMAP.md`; avoid reopening the completed inter-band and primary/peer rollback slices. Physical-router L4 remains NOT VERIFIED; never modify the protected backup.

## Stop conditions

Before handing off, ensure the live handoff contains exact active SHA, validation result, blockers, and the next concrete code action. Record any code/documentation commit in `dev_log.md`; never add a documentation-only commit solely to record CI completion. Do not claim production build or hardware success beyond exact evidence.


## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect the live repository state and compare it with this handoff before ending or handing off. Verify the meaningful source baseline, active task/progress, relevant exact-head Actions state, validation boundary, unresolved blockers, and exact first action. If any next-session-critical fact is stale or missing, update this handoff in place. If all facts and the first action remain accurate, explicitly conclude the check with no file change and no commit. Before context exhaustion, finish the current safe slice, atomically commit it, inspect exact-SHA Actions, and preserve the next concrete action.
