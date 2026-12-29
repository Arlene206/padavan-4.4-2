## 2026-12-29 continuation checkpoint — current

## Current repository state

- Current `main` parent for this source slice: `f131520b48de6ad5be5345cbdeeb550f5ad3dca8`.
- Frozen archive branch `backup/pre-plugin-overhaul-2026-11-14` remains immutable at `72f4f157a084f8184b9597ca5bf334b8080e5807`. Startup recovery and backup audit were completed earlier; do not repeat.
- PID 1 recovery-console global child-polling fix: `0cbb62be40bd0002f5a5fc4305ef6b4ed6fe9d57`; exact PID1 mdev run #52462359431 PASS on `21809c1a0d6c2b72981c3a9200c17fa7bbb76a9b`. PID1 emergency shutdown, AI handoff docs, HTTPD security and 802.1x all PASS on exact SHA `b69f8322623c0ecb47d934504c5253205d761abc`.
- Optware deferred retry polling fix: `8796efbbf8d3e7dcb45d1eacef8deb39732c645e`; process inventory/lifecycle #52463853383 PASS, inventory artifact #52463853628 PASS, NVRAM transaction audit #52463853739 PASS.
- SQM active-state marker hardening: `542de590b8e3928dc010e162a2f387f442935622` and `5096111874d29ae23125e455494d30cbe7e29875`; exact SQM regression #52464822220 PASS on `5096111874d29ae23125e455494d30cbe7e29875`.
- Concurrent Infosvr stale-errno cleanup fix is in `f131520b48de6ad5be5345cbdeeb550f5ad3dca8`; its exact-head Actions had not yet been observed at the time of this handoff update.
- On predecessor `5096111874d29ae23125e455494d30cbe7e29875`: Process inventory/lifecycle #52464822282 PASS (156/156 steps); HTTPD #52464822520 PASS; SQM #52464822220 PASS; process inventory artifact #52464822297 PASS. XY-C1 #52464822190 was IN_PROGRESS at last poll; check Build, TRX and upload steps for final result.
- XY-C1 run #52462359324 PASSed host checks, Build XY-C1, TRX verification and artifact upload on exact production SHA `21809c1a0d6c2b72981c3a9200c17fa7bbb76a9b`. This L3 evidence applies only to that old SHA; later production-source changes require a new same-SHA build. Physical-router L4 remains NOT VERIFIED.
- Frozen branch must not be changed. Main-only work uses one complete Git tree and one atomic main commit per logical task, then a non-forced expected-SHA ref update. Never force push or create a work branch/PR.

## Active task

Prevent XUPnPD from signalling unrelated services if session isolation fails.

- `lua_core_mainloop()` ignored the return from `setsid()` but later unconditionally called `kill(0, SIGTERM)`. That signal targets every process in the caller's process group; if `setsid()` fails while the process is a group leader, the group may still include unrelated services.
- The fix gates group shutdown on a positive session ID. Failure logs the error, runs shared Lua `atexit` callbacks plus SSDP/listener/timer cleanup, then returns before creating event-loop pipes or reaching `kill(0,SIGTERM)`. Normal return lets `xupnpd_main.lua` execute PID-file cleanup.
- Added GNU++98 policy regression and source-contract checks for failed/successful session setup, cleanup ordering and the unreachable group-signal path on failure.

## Verification boundary

- Exact-head XUPnPD restart/PID-generation and XY-C1 Actions for the new source SHA must pass before this task is closed. The source change affects firmware; L3 remains PENDING until Build XY-C1, TRX verification and artifact upload all succeed on the same SHA.
- On predecessor `5096111874d29ae23125e455494d30cbe7e29875`, Process inventory/lifecycle #52464822282, HTTPD #52464822520, SQM #52464822220 and inventory artifact #52464822297 PASS. XY-C1 #52464822190 remained in progress at last observation.
- Physical-router L4 is NOT VERIFIED.

## Exact first action for the next GPT

Poll every Action on the new main SHA. Confirm the XUPnPD GNU++98/ASan/UBSan regression and source checker, Process inventory/lifecycle, Infosvr and XY-C1. Explicitly verify Build XY-C1, TRX output and artifact upload on that same SHA. Diagnose failures from logs; when independent jobs are pending, continue another caller-backed reliability fix rather than waiting. Do not repeat startup recovery or completed USB-storage/wireless/firewall/IPv6/PPP/Optware audits.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect live repository state before ending. Update only when facts materially change; otherwise do not create a no-op commit.

# Cross-session execution mandate

Before context exhaustion, finish the current safe slice, commit it atomically, and inspect exact-SHA Actions. Continue across GPT conversations: recover once, then execute without repeating completed audits. Use one atomic main commit per logical source/test task: create all blobs, one complete tree and one commit, then update `main` non-forced with `expected_sha`. Never force push or expose partial multi-file commits. Do not ask the user what to do next.
