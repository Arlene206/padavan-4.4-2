# Session Handoff

## 2026-11-28 — Reject non-unicast Networkmap router MAC

- Repository: `Arlene206/padavan-4.4-2`; develop on `main` only. Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`.
- Parent SHA: `6ecd48605f0141f9100086b7179136c1eb456c81`. The Networkmap invalid-LAN-init fix `6ecd48605f0141f9100086b7179136c1eb456c81` passed Networkmap signal workflow #46202731092 (all 7 policy/source-contract steps), AI handoff #46202731104 and Process inventory #46202731099.
- Follow-up hardening: a syntactically valid but zero/multicast LAN MAC must not be accepted as the router's own identity for ARP scanning. `nmap_init()` now applies the existing `networkmap_arp_sender_mac_is_valid()` predicate after parsing. Existing GNU89 ARP-policy tests already cover zero, multicast and broadcast MACs; the source contract now requires the guard to be used by initialization.
- NVRAM audit #46202731135 and XY-C1 #46202731080 were still in progress at last poll; XY-C1 #46202474660 also remained in Build on parent `ef1dbda...`. No current-source L3 is claimed.

## Current repository state

- QMI WDM hotplug guard passed exact USB modem workflow #46202474644 on `ef1dbda593f386e386503b751485b52049e689ed`; it preserves the persisted WDS CID whenever the PDH state is present or unreadable.
- Networkmap LAN config fail-closed fix passed exact source workflow #46202731092 on `6ecd48605f0141f9100086b7179136c1eb456c81`; AI docs and Process inventory also passed. New local-MAC hardening is pending exact-SHA Actions.
- XY-C1 build/TRX/artifact pass #46201627592 is confirmed for SHA `74fa07c1c98a633660a453e15d4a6b40ee233606` only (artifact #15285754424, 12,853,892 bytes). Do not transfer L3 to later SHAs.
- QMI global PDH/CID owner identity remains an open follow-up; no physical multi-modem or live QMI session testing is claimed.

## Active task

- Verify the new exact-SHA Networkmap workflow after the local-MAC guard. Repair any failure from the exact job log.
- Poll the in-flight XY-C1 and NVRAM workflows on `6ecd48605f0141f9100086b7179136c1eb456c81`. Record L3 only if Build, TRX and artifact all pass on that SHA; this new source change needs a separate firmware run.
- Next independent source task: bind QMI WDS recovery markers to physical `portid/devnum` so a removed/replaced modem can be reconciled without losing a live session's CID. Design this fail-closed before modifying marker lifecycle.

## Verification boundary

- `6ecd48605f0141f9100086b7179136c1eb456c81`: Networkmap host policy/source contracts PASS; AI handoff PASS; Process inventory PASS. NVRAM and XY-C1 pending at last poll.
- `ef1dbda593f386e386503b751485b52049e689ed`: QMI, Process lifecycle, Process inventory, AI docs, HTTPD and USB storage workflows PASS; XY-C1 still in Build at last poll.
- `74fa07c1c98a633660a453e15d4a6a51b7f4f001f`: same-SHA XY-C1 Build/TRX/artifact PASS; artifact #15285754424.
- No physical L4 claim, no MIPS/uClibc execution or hardware QMI validation.

## Exact first action for the next GPT

1. Fetch live `main` and exact-SHA Networkmap run triggered by the local-MAC check; inspect all steps/logs if not PASS.
2. Recheck XY-C1 #46202731080 and NVRAM #46202731135 on `6ecd48605f0141f9100086b7179136c1eb456c81`; do not transfer those results to the newest commit.
3. After Networkmap passes, continue QMI physical-owner identity binding with atomic owner metadata and regression tests, preserving CID/PDH on all uncertain states.
4. Keep the backup branch unchanged and publish every logical task as one complete tree/commit with expected-SHA non-force main update.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect live repository state and compare it with this handoff. Verify source baseline, active task, exact-head Actions, validation boundary, blockers and exact first action. If those facts are already accurate, do not make a documentation-only commit.

## Cross-session execution mandate

The execution rule is one atomic main commit per logical task: create all changed blobs, one complete Git tree and one commit, then update main with force:false and the expected parent SHA. Never publish partial per-file commits. Preserve the frozen backup and executable file modes.

Before context exhaustion, finish a safe bounded source slice, publish the atomic commit, inspect Actions for that exact SHA and leave the next GPT an accurate first action. PASS continues; FAIL requires causal diagnosis and repair; PENDING permits independent work without waiting. Never fabricate tests, commits, Actions results, firmware artifacts, target builds or physical-device checks.
