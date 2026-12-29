## 2026-12-29 continuation checkpoint — current

## Current repository state

- This source slice is based on `main` parent `e2a34b30fd2f3402317522489a83292f5228bd8e` (`fix(network): restore LAN service gate errno after logs`). That parent restored errno at the three fail-closed `start_lan()` exits: bridge readiness, LAN identity snapshot, and bridge address setup.
- The current slice updates the PID 1 `init_router()` caller in `trunk/user/rc/src/rc.c`: clear/capture errno around `start_lan()`, normalize failures with `rc_service_start_status_with_errno()`, include the normalized cause in the boot diagnostic, restore errno after logging, and use the errno-aware first-error aggregator.
- `scripts/check_bridge_init_waits.py` now checks the PID 1 caller ordering as well as the three `start_lan()` hard gates. `.github/workflows/lan-bridge-init-waits.yml` includes `rc.c` in aligned push/pull_request path filters and executes the checker.
- Frozen archive branch `backup/pre-plugin-overhaul-2026-11-14` remains immutable at `72f4f157a084f8184b9597ca5bf334b8080e5807`; never modify or delete it. Do not develop on auxiliary `work/*` refs.
- At this slice's start, parent `e2a34b30fd2f3402317522489a83292f5228bd8e` exact-head push checks were incomplete: LAN bridge #52472895361 queued; router-runtime NVRAM #52472895261 pending; Process inventory #52472895307 pending and lifecycle inventory #52472895489 queued; watchdog #52472895530, WAN route #52472895509, AP/router mode #52472895370 and XY-C1 #52472895317 queued; NVRAM audit #52472895385 and AI handoff #52472895538 pending. They do not validate this newer caller change.

## Active task

Validate PID 1 `start_lan()` caller errno propagation on the exact live `main` SHA. Confirm the LAN bridge workflow runs the new caller source contract and the GNU89 sanitizer regressions; repair any exact-head failure. Then continue a distinct caller-backed P1 service/network lifecycle defect while independent checks are pending.

- Production: the `start_lan(is_ap_mode, 0)` call in `init_router()` in `trunk/user/rc/src/rc.c`.
- Regression: PID 1 caller-order assertions in `scripts/check_bridge_init_waits.py`; `.github/workflows/lan-bridge-init-waits.yml` now path-filters `rc.c` and runs the checker.

## Verification boundary

- The caller integration, source contract, path filters and handoff have been prepared as one atomic slice. Exact-head Actions for the resulting commit must still be inspected; no host CI PASS is claimed here.
- L3 requires same-SHA XY-C1 Build, TRX verification and artifact upload PASS. Historical L3 for older SHAs does not transfer. Physical-router L4 remains NOT VERIFIED.

## Exact first action for the next GPT

Fetch live `main`, inspect the exact-head LAN bridge and AI handoff runs for this caller change, then poll Process inventory/lifecycle, router-runtime NVRAM, watchdog, WAN route, AP/router mode and XY-C1. Verify the PID 1 caller assertions execute and repair any failure. Continue a separate caller-backed P1 service/network lifecycle slice without waiting for pending CI. Do not repeat startup recovery or touch the frozen backup branch. Do not claim L3/L4 without exact-SHA evidence.

## Mandatory handoff checkpoint

Inspect live repository state before every handoff. Update this file only when the engineering baseline, active task, validation boundary or exact next action materially changes; do not create a follow-up commit merely to synchronize a SHA or record routine CI completion.

# Cross-session execution mandate

Finish each safe slice, commit atomically and inspect exact-SHA Actions. Startup recovery is once only. Use one complete Git tree and one commit per logical task; update `main` non-forced with the expected parent SHA. Never force-push or expose partial multi-file commits. Do not ask the user what to do next.
