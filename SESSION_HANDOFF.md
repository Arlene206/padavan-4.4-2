## Current repository state

- Live main parent for this handoff update: `7c991a901b091f7e287e666254e2ee2a9ae6aab1`.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807` (read-only).
- IGMPproxy patch 103 commit `7c991a901b091f7e287e666254e2ee2a9ae6aab1`: run #47661584039 is completed/success (head `7c991a901b091f7e287e666254e2ee2a9ae6aab1`; exact source SHA match=true).
- XY-C1 run #47661584179 is in_progress/pending (head `7c991a901b091f7e287e666254e2ee2a9ae6aab1`; same source SHA as IGMP patch commit=true).
- Current-main Actions: [{"id":47661584179,"name":"XY-C1 Firmware Validation","status":"in_progress","conclusion":null},{"id":47661584186,"name":"MiniUPnP UDP datagram receive framing regression","status":"completed","conclusion":"success"},{"id":47661584182,"name":"AI handoff documentation contract","status":"completed","conclusion":"success"},{"id":47661584192,"name":"MiniUPnP select descriptor bounds regression","status":"completed","conclusion":"success"},{"id":47661584042,"name":"MiniUPnP NFQUEUE SSDP packet framing regression","status":"completed","conclusion":"success"},{"id":47661584156,"name":"802.1x event-loop signal and descriptor safety","status":"completed","conclusion":"success"},{"id":47661584039,"name":"IGMPproxy select descriptor bounds regression","status":"completed","conclusion":"success"},{"id":47661584191,"name":"HTTPD Authentication and Security Regression","status":"completed","conclusion":"success"},{"id":47661584178,"name":"Process lifecycle inventory - 7c991a901b091f7e287e666254e2ee2a9ae6aab1","status":"completed","conclusion":"success"}].
- Firmware L3 is not claimed unless Build, TRX verification, and artifact upload all PASS on the same production source SHA. Physical router / printer / multicast hardware L4 remains NOT VERIFIED.
- The IGMPproxy hunk-count regression was diagnosed from #47661043860 and fixed with patch-hunk counting checks; confirm current exact-head workflow before any further IGMPproxy changes.

## Active task

1. Poll exact current-main workflows and diagnose any failures from their own job logs; never attribute parent-SHA PASS to later source.
2. Recheck XY-C1 #47661584179 and require Build, TRX verification and artifact upload on its actual source SHA before any L3 statement.
3. Continue source-backed reliability repairs while builds are pending; preserve the frozen backup.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.
Every session MUST perform an end-of-session accuracy checkpoint against live main, branches and exact-SHA Actions before ending.
Every session MUST inspect the live repository state and exact-head Actions; record relevant PENDING to PASS/FAIL changes.
If all checkpoint facts and the first action are already accurate, explicitly conclude the check with no file change and no commit.

## Cross-session execution mandate

Each logical task must produce one atomic main commit: create all blobs, one complete Git tree, one commit parented by the immediately observed main SHA, then update main with a non-forced expected-SHA compare-and-swap. Never split one logical change into per-file commits, never force-push and never modify the frozen backup.

Before context exhaustion, finish a safe implementation slice, commit it, inspect exact-SHA tests and Actions, and leave the next GPT an accurate first action, commit SHA, test result and CI boundary. Do not stop at analysis or ask the user to choose the next task.
