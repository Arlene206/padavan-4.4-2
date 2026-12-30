# Session Handoff

# Cross-session execution mandate

This repository is one continuous engineering effort across ChatGPT conversations. Continue from live `main` and the active task below; do not redo the already completed startup recovery. Complete each safe source/test slice, commit it atomically, and inspect Actions for the exact commit SHA. Do not ask the user what to do next.

## Repository state and constraints

- Repository: `Arlene206/padavan-4.4-2`; development target is `main`.
- Parent immediately before the Adbyby wait-status fix: `9847301c17aa441233439cdaf0c1ff38f5b07148`.
- Frozen branch `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`. Never modify, rename, or delete it.
- PR #1 is closed and unmerged; it is not a development target.
- Multi-file work must use one complete Git tree and one atomic commit, then advance main non-forced with `expected_sha`. Never force-push or create partial per-file commits.
- Preserve GNU89, uClibc/MIPS, ABI, board compatibility and runtime ordering.
- No local full checkout, full firmware MIPS cross-build, firmware image validation or physical-router test is available in this session.

## Recent source work

The caller-backed wait-status audit identified and corrected several cases where a positive `eval()` child wait status was returned to errno-style service callers:

- `794fa26afff8af1137a7ac99d9d65b8a47370ebb` — `fix(sqm): normalize lifecycle launcher wait status`. SQM stop/start/restart now pass through a shared action adapter; its workflow compiles/runs shared GNU89 ASan/UBSan status tests.
- `c763b770659abec178c8567b10864a3f85ddc09d` — `fix(wireguard): normalize lifecycle launcher status`. WireGuard stop/start/restart use the same errno-style normalization while preserving authorization gates and script lifecycle locking.
- `f91c05a3849d6574f8105112c9525836da5a2020` — `fix(dns-forwarder): normalize launcher wait status`. DNS Forwarder lifecycle actions use the shared adapter.
- `9847301c17aa441233439cdaf0c1ff38f5b07148` — `test(dns-forwarder): fix source checker newline marker`. Fixed the embedded Python signature marker in the DNS checker so it searches an actual newline rather than a literal backslash+n.
- Earlier audited fixes remain in: printer/shared helper (`a06872570c2cfb02ebd6fce115df4d96ba0ccebe` through `d0a7fc7d073959a6de600b0f7e63c7c5ecd22063`), VPN client (`205d0417b8de4e6e78c23c97494dca89b67aa3bf` plus checker follow-ups), iNIC (`3351295e1b996eabfc27478383a9c8421afa9564`) and LAN-auth (`bd03ef9871e3ac7e988c5860726cf6b5bd16a95d`).

This session's current Adbyby source slice replaces the raw wait-status returns in stop/start/restart/update wrappers with a checked adapter, preserving the existing protected-listener preflight and launcher lock. Its checker and workflow also exercise the shared GNU89 status regression. This handoff is included in the same atomic commit; resolve that commit's exact SHA from live main.

## Actions evidence

Observed exact-head results before this Adbyby commit:

- SQM SHA `794fa26afff8af1137a7ac99d9d65b8a47370ebb`: SQM QoS normal boot/lifecycle #52679955825 PASS; workflow-size guard #52679955847 PASS. Process inventory/fail-closed #52679956661 was in progress; Wireless DBDC #52679956058, XY-C1 #52679956570 and NVRAM audit #52679956622 were queued at the last check.
- WireGuard SHA `c763b770659abec178c8567b10864a3f85ddc09d`: WireGuard lifecycle #52680098519 PASS; SQM lifecycle #52680098047 PASS; workflow-size guard #52680098236 PASS; process inventory #52680098251 PASS. Process inventory/fail-closed #52680097511 and AI handoff #52680098201 were cancelled; XY-C1 #52680098130 was in progress and Wireless DBDC #52680098069 queued at last inspection.
- DNS source SHA `f91c05a3849d6574f8105112c9525836da5a2020`: DNS Forwarder #52680219197, SQM #52680219051, WireGuard #52680219131, process inventory #52680218999 and workflow-size guard #52680219153 were queued at last inspection; process inventory/fail-closed #52680218388 was pending and NVRAM audit #52680218338 was in progress. These older runs do not validate later commits.
- DNS checker correction SHA `9847301c17aa441233439cdaf0c1ff38f5b07148`: DNS Forwarder #52680351412 queued and AI handoff #52680351481 pending at last inspection. Fresh exact-head validation is still required.
- Adbyby source commit created below this checkpoint requires its own push Actions inspection. Never infer validation from earlier SHA runs.

## Exact first action for the next GPT

1. Fetch live `main` and inspect the exact-SHA Adbyby workflow run, especially the new shared errno-regression step and embedded source checker. Also recheck the queued DNS/WireGuard/SQM runs listed above; investigate any exact-head FAIL from its first causal job step/log.
2. Continue the caller-backed audit beyond these fixed paths. Review the remaining direct `eval()` service wrappers only where a caller demonstrably expects errno-style results; leave command-status and fire-and-forget APIs untouched.
3. Keep working source → targeted regression → one atomic main commit → exact-SHA Actions. Keep the development log below its configured rotation threshold and refresh this handoff when the next-session-critical task or CI state changes.

## Mandatory checkpoint

Before ending a session, verify live `main`, the immutable backup ref, and relevant exact-head Actions. Update this handoff only when its task, SHA or validation facts are stale; do not manufacture documentation-only commits.

## Mandatory execution rules

- Startup recovery is complete for this handoff. Do not repeat completed audits.
- One logical task, one complete Git tree and one atomic commit; never force-push, write per-file half-commits, or modify the frozen backup.
- Never claim tests, Actions, firmware artifacts or hardware validation that were not directly observed.
- Leave the next GPT one concrete first action and preserve the exact known CI boundary.
