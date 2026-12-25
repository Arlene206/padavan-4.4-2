# SESSION HANDOFF — 2026-12-25 (VPN listener authorization and stale-state cleanup)

## Cross-session execution mandate

Continue the same development workstream on `main` only. The startup protocol, branch inventory, and protected-backup check were completed earlier in this conversation; do not repeat them without new drift evidence. For each logical slice, modify source and regression coverage, run available tests, create all changed blobs plus one complete Git tree and one atomic main commit, then advance `main` with `force=false` and `expected_sha`. Never force-push, publish partial commits, use a work branch, or create a PR. Inspect push Actions for the exact resulting SHA. PENDING checks do not block independent work; triage every relevant failure. Keep the log newest-first and update this handoff only when the next action or validation boundary changes.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`.
- Active branch: `main`; base SHA for this repair: `f50e81f23324f77ef2a29b19c4602b6065097c8d`; one complete-tree atomic commit will advance it.
- Protected archival branch: `backup/pre-plugin-overhaul-2026-11-14` at `72f4f157a084f8184b9597ca5bf334b8080e5807`; never modify or delete it.
- Startup recovery, protocol/handoff/roadmap/log reading, branch inventory, backup confirmation and legacy PR #1 inventory were completed once. Do not repeat broad audits without drift evidence.
- Current engineering and validation work remains main-only.

## Active task

- Current task: close runtime VPN listener authorization/revocation and stale-state cleanup. Main SHA `f50e81f23324f77ef2a29b19c4602b6065097c8d` includes the earlier correction moving AP-mode VPN restart teardown under the lifecycle lock.
- Exact-head VPN Server lifecycle run `51819003391` (job `160201299871`) failed at `scripts/check_vpn_server_lifecycle.py:1479`: its ordering expectation still placed the AP-mode branch before lock acquisition. The source correctly reads/validates mode, acquires the lock, performs private locked teardown, then releases the lock. This repair updates the contract to match that safe ordering.
- Exact-head Firewall Startup run `51819003516` (job `160201301108`) failed at `scripts/check_firewall_remote_service_revocation.py:89`: the checker removed whitespace inside string literals before testing the exact `"VPN server"` label. This repair checks that literal on the raw function body.
- Source review found a related behavior defect: `start_vpn_server_locked()` returned success when VPN Server was disabled without ensuring an already-running listener was stopped. It now calls `vpn_server_stop_with_shared_restore_locked("after disabled VPN start")`, preserving shared xl2tpd clients and propagating stop failure under the existing lifecycle lock.
- The checker now requires disabled-start cleanup after the checked enable read and before AP-mode handling, alongside the pre-existing runtime authorization and AP-mode gates.

## Completed source slice

- `d28183aa3add19ea0370a20f01976090298bfcd7` added strict PPPoE manual-mode policy `rc_wan_nvram_pppoe_manual_mode_status()` and GNU89 regression cases for modes 0/1/2, invalid negative/out-of-range values, read errors, and NULL output.
- `5247f7a9aebcea33734e8e62bb610efc7170ccb9` expanded the WAN DNS source checker so it checks the complete PPPoE read-failure branch instead of a fixed 600-character window. Exact-head WAN route run `51815346088` on `6e802d44dce59ff80b76dce0a6b2d7d3b612aa6b` passed.
- `6e802d44dce59ff80b76dce0a6b2d7d3b612aa6b` moved one validation call into the USB modem RAS branch and removed a duplicate from regular PPP. Both PPPoE paths now validate before AP-client wait/underlay setup; PPTP/L2TP compatibility is retained.
- This handoff's commit fixes only two misspelled references in `scripts/check_modem_wan_start_status.py`: `ppppoe_manual_mode_call` -> `pppoe_manual_mode_call`. The failure was caught by Firewall Startup run `51815346282`, job `160189620716`, step 26. The C UPnP/firewall restart regression and modem policy binary passed before the Python checker raised NameError.

## Verification boundary

- Base SHA `f50e81f23324f77ef2a29b19c4602b6065097c8d`: VPN lifecycle run `51819003391` FAIL only at the stale AP-mode lock-order expectation; Firewall Startup run `51819003516` FAIL only at the checker string-literal whitespace mismatch. Earlier steps in both jobs, including GNU89 policy/test binaries, passed.
- This repair adds disabled-listener cleanup and source-contract corrections. No local checkout/compiler is available; local test execution is NOT RUN. Exact-head Actions must validate the updated code and contracts.
- On `f50e81f23324f77ef2a29b19c4602b6065097c8d`, Process inventory/lifecycle run `51819003508` PASS. XY-C1 Firmware run `51819003598` was IN_PROGRESS; NVRAM transaction boundary run `51819003664` was IN_PROGRESS. Those results are specific to `f50e81f23324f77ef2a29b19c4602b6065097c8d`, not this repair.
- Firmware L3 and physical-router L4 remain NOT VERIFIED. L3 requires Build, TRX verification and artifact upload on one exact production SHA; L4 requires an actual device test.

## Exact first action for the next GPT

1. Fetch live `main` and inspect exact-head push Actions for THIS COMMIT. Verify VPN Server lifecycle, Firewall Startup and Process inventory/lifecycle; diagnose the first failed step from its job log rather than weakening the contract.
2. Confirm the disabled-start source contract executes, and the GNU89 policy regression plus remote listener revocation contract pass.
3. Query prior XY-C1 run `51819003598` on `f50e81f23324f77ef2a29b19c4602b6065097c8d` and inspect Build/TRX/artifact. Do not claim L3 unless all three pass on the same production-source SHA.
4. When this VPN gate is green, resume a distinct highest-priority P1 roadmap issue; keep L4 NOT VERIFIED and never touch the protected backup.

## Stop conditions

Before handing off, ensure the live handoff contains exact active SHA, validation result, blockers, and the next concrete code action. Record any code/documentation commit in `dev_log.md`; never add a documentation-only commit solely to record CI completion. Do not claim production build or hardware success beyond exact evidence.


## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect the live repository state and compare it with this handoff before ending or handing off. Verify the meaningful source baseline, active task/progress, relevant exact-head Actions state, validation boundary, unresolved blockers, and exact first action. If any next-session-critical fact is stale or missing, update this handoff in place. If all facts and the first action remain accurate, explicitly conclude the check with no file change and no commit. Before context exhaustion, finish the current safe slice, atomically commit it, inspect exact-SHA Actions, and preserve the next concrete action.
