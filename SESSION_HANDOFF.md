## 2026-12-29 continuation checkpoint — current

## Current repository state

- Main parent for this source slice: `5096111874d29ae23125e455494d30cbe7e29875`; the current slice clears stale errno before the ASUS infosvr restart stop operation and strengthens its source/runtime regression coverage.
- Frozen archive branch `backup/pre-plugin-overhaul-2026-11-14` remains immutable at `72f4f157a084f8184b9597ca5bf334b8080e5807`. Startup recovery and backup audit were completed earlier; do not repeat.
- The deferred MTD Optware startup/retry poll fix is committed at `8796efbbf8d3e7dcb45d1eacef8deb39732c645e`. Its exact-main Process inventory/lifecycle umbrella run #52464822282 PASSed on predecessor main SHA `5096111874d29ae23125e455494d30cbe7e29875`; the dedicated process inventory run #52464822297, HTTPD security #52464822520 and SQM lifecycle #52464822220 also PASSed on that SHA.
- XY-C1 run #52464822190 on predecessor SHA `5096111874d29ae23125e455494d30cbe7e29875` had passed its host regressions, including the RWFS/Optware integration, and was still at `Build XY-C1`; TRX verification and artifact upload had not completed at the last observation. This does not validate a later production SHA.
- The frozen backup branch is unchanged. Main-only work uses a complete Git tree and one atomic main commit per logical task, then a non-forced expected-SHA ref update. Never force push or create a work branch/PR.

## Active task

Fix stale errno capture in `restart_infosvr_unlocked()`.

- The function captured `stop_errno = errno` immediately after `stop_infosvr_unlocked()` but did not clear errno first. Successful NVRAM/readiness work can leave an unrelated value; if the stop returns failure without setting errno, that earlier value is incorrectly attributed to the stop.
- Clear errno immediately before the stop operation, preserving the existing full process inventory as the authority for restart safety.
- The source checker now requires reset → stop → errno capture ordering; the GNU89 errno-policy regression models a pre-existing EACCES and confirms the missing operation errno normalizes to EIO.

## Verification boundary

- The predecessor SHA `5096111874d29ae23125e455494d30cbe7e29875` has exact Process inventory/lifecycle PASS (#52464822282), dedicated process inventory PASS (#52464822297), HTTPD security PASS (#52464822520) and SQM lifecycle PASS (#52464822220).
- XY-C1 #52464822190 on that predecessor SHA was in progress at Build XY-C1 after host checks passed. Check its final result, but its result is not evidence for the new source SHA.
- New exact-head Infosvr packet/lifecycle, Process, and XY-C1 Actions must be checked after this atomic commit. L3 requires Build XY-C1, TRX verification and artifact upload all PASS on the same production SHA.
- Physical-router L4 is NOT VERIFIED.

## Exact first action for the next GPT

Inspect every push Action attached to the new main SHA, especially `infosvr packet and signal lifecycle stability`, Process inventory/lifecycle and XY-C1. First poll the predecessor XY-C1 run #52464822190 to record whether its Build/TRX/artifact finished, then diagnose any failure from the new exact-SHA job logs. While firmware build or unrelated Actions remain pending, continue a distinct caller-backed reliability fix. Do not repeat startup recovery or closed backup/storage/wireless/firewall/IPv6/PPP reviews.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect live repository state before ending. If facts or the first action materially changed, update this handoff; otherwise leave it untouched and do not create a no-op commit.

# Cross-session execution mandate

Before context exhaustion, finish the current safe slice, commit it atomically, and inspect the exact-SHA Actions results. Continue across GPT conversations: recover once, then execute without repeating completed audits. Use one atomic main commit for each logical source/test task: create all blobs, one complete tree, and one commit, then update `main` non-forced with `expected_sha`. Never force push or expose partial multi-file commits. Do not ask the user what to do next.
