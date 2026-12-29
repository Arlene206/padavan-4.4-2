## 2026-12-29 continuation checkpoint — guest rollback errno

## Current repository state

- Current `main`: `b622ad561b4571841adf2ca0b45ac1e616137044` (`fix(wireless): preserve errno after guest rollback diagnostics`).
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; do not modify.
- Startup recovery and main/backup confirmation were completed earlier in this continuation. Do not repeat the startup audit.

## Completed work

- `a5a1481`: PID 1 LAN startup result/errno propagation.
- `d09260e`: watchdog NTP refresh errno preservation.
- `65364af`: wireless AP preflight errno restoration.
- `2c3ee00`, `f0cf8f0`: MTD Optware stop and worker-start errno handling.
- `764ffa4`: AP-client startup rollback errno preservation.
- `c8a5eed`: WDS startup cleanup errno restoration.
- `215b37b`, `34bf2bd`: 802.1X stop and aggregate-start errno preservation.
- `593a1a1`: wireless interface-down and bridge-detach diagnostics no longer clobber errno.
- `b622ad5`: guest AP fail-closed rollback diagnostics no longer clobber errno.

## Active task

No source edit is currently staged or pending. The exact-head b622 Actions show:
- PASS: Wireless radio state `#52482661649`, Wireless 802.1X boot rollback `#52482661349`, Wireless restart NVRAM marker `#52482661392`, process lifecycle inventory `#52482661802`, MiniUPnP parser/network/SSDP/datagram/descriptor checks, AP/router consumer, USB modem identity, watchdog signal, HTTPD auth/security, and 802.1x event-loop/descriptor/RADIUS.
- FAIL: AI handoff documentation contract `#52482661648`; exact failure was `current handoff does not require an end-of-session accuracy checkpoint`. This document is being corrected in the current commit.
- PENDING at last poll: XY-C1 firmware validation `#52482661398`, Wireless DBDC production cross-build `#52482661460`, NVRAM transaction audit `#52482661383`, and process inventory/fail-closed regression `#52482661803`. The completed process-inventory job above is a different run and does not resolve this pending workflow.

## Verification boundary

- Interface-stop commit `593a1a1`: Wireless radio-state `#52482422611` PASS; restart marker `#52482422644` PASS. The AI docs workflow on that SHA failed for the same missing-checkpoint rule.
- Guest rollback commit `b622ad5`: Wireless radio state and restart marker PASS; process inventory run `#52482661802` PASS. AI docs run failed solely because the previous handoff omitted the mandatory checkpoint declaration. The current commit addresses that checker requirement.
- No local firmware cross-build, TRX artifact, artifact upload, or physical-router test is claimed. Firmware L3 and physical-router L4 remain NOT VERIFIED.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.

Every session MUST inspect the live repository state before ending. Record the current main SHA, relevant exact-head Action state transitions, any active source defect, and the first concrete action for the next GPT. Do not make a no-op commit merely to synchronize a documented SHA; when these facts are already accurate, leave the file untouched and conclude the checkpoint without a commit.

## Exact first action for the next GPT

Fetch live `main` and exact-head Actions for this handoff/checker correction. Verify AI handoff docs PASS; poll the pending b622 XY-C1, Wireless DBDC, NVRAM transaction, and process fail-closed workflows. Inspect any failed job logs. While checks are pending, continue a separately confirmed caller-backed errno defect rather than waiting. Startup recovery is already complete; never touch the frozen backup.

## Cross-session execution mandate

Continue the same repository work across conversations. Use one atomic main commit per logical slice: modify source, add regression coverage, run available tests, create all blobs and one Git tree, create one commit, then update main using a non-forced compare-and-swap with the expected parent SHA. Check Actions against the exact new commit. A PENDING run is not a gate on independent work. Before context exhaustion, checkpoint the exact SHA, tests, CI results, unfinished risks, and first next action. Do not ask the user what to do next.
