# Session Handoff

## 2026-11-28 — Expose validated USB port identity from modem metadata

- Repository: `Arlene206/padavan-4.4-2`; develop on `main`; frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`.
- Parent: `ba019d481b1a65e25c8fc27cf8b624d4af462cd6`. Its exact-SHA Networkmap signal #46203154505, AI handoff #46203154548 and Process inventory #46203154515 passed. NVRAM #46203154507 and XY-C1 #46203154551 remained in progress at the last poll.
- Implemented a reusable `modem_node_file_read_identity()` accessor that returns both USB `portid` and `devnum` from the existing root-owned metadata record. It preserves the pinned-parent/O_NOFOLLOW/O_NONBLOCK/regular-file/owner/mode/link-count checks, parses into local state, and only publishes outputs after the entire identity validates. The legacy `read_devnum()` API delegates to it.
- GNU89 regression additions verify exact port ID + devnum, too-small output buffers return ENAMETOOLONG with cleared outputs, and malformed duplicate metadata returns EINVAL with no partial identity. The existing USB modem workflow contract was updated to audit the new reader.
- This is groundwork only: QMI CID/PDH markers are still not bound to a persisted physical modem identity. Do not claim the multi-modem ownership issue fixed yet.

## Current repository state

- Networkmap rejects malformed LAN configuration, zero/multicast/broadcast local MACs, and non-contiguous netmasks. The parent `ba019d481b1a65e25c8fc27cf8b624d4af462cd6` had Networkmap, AI handoff and Process inventory PASS; this new USB metadata reader does not touch Networkmap sources.
- QMI WDM hotplug preserves the persisted WDS CID whenever PDH state is present or unreadable. Physical QMI owner metadata is still outstanding.
- XY-C1 Build/TRX/artifact PASS remains confirmed only for SHA `74fa07c1c98a633660a453e15d4a6a51b7f4f001f`, artifact #15285754424; it cannot verify descendants.

## Active task

- First verify the exact-SHA USB modem identity workflow for this metadata reader; inspect failing job logs if any.
- If the helper passes, use it to bind the global QMI WDS CID + PDH recovery markers to a single physical `portid/devnum`. Refuse cross-modem reuse/stop, preserve active/ambiguous markers, and handle legacy ownerless state fail-closed with explicit logging.
- Poll parent XY-C1 #46203154551 and NVRAM #46203154507; current source changes need their own exact-SHA validation.

## Verification boundary

- Parent `ba019d481b1a65e25c8fc27cf8b624d4af462cd6`: Networkmap #46203154505 PASS, AI handoff #46203154548 PASS, Process inventory #46203154515 PASS; NVRAM #46203154507 and XY-C1 #46203154551 in progress at last observation.
- The new USB metadata reader has GNU89 regression/source-contract changes committed in this slice; exact-SHA Actions pending.
- No physical modem, multi-modem hub or live QMI-session test is claimed. L3 remains the older confirmed `74fa07c...` SHA only.

## Exact first action for the next GPT

1. Fetch live `main` and exact-SHA USB modem identity workflow for this reader change; examine all jobs and logs if not PASS.
2. Recheck NVRAM and XY-C1 parent runs #46203154507 / #46203154551 on `ba019d481b1a65e25c8fc27cf8b624d4af462cd6`; do not transfer their results to a descendant SHA.
3. Continue physical QMI owner binding with the new identity reader. Never use a CID against a different or unidentified modem.
4. Preserve the frozen backup branch and keep each logical task to one full tree/commit expected-SHA update.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect live repository state and compare it with this handoff. Verify source baseline, active task, exact-head Actions, validation boundary, blockers and exact first action. If those facts are already accurate, do not make a documentation-only commit.

## Cross-session execution mandate

The execution rule is one atomic main commit per logical task: create all changed blobs, one complete Git tree and one commit, then update main with force:false and the expected parent SHA. Never publish partial per-file commits. Preserve the frozen backup and executable file modes.

Before context exhaustion, finish a safe bounded source slice, publish the atomic commit, inspect Actions for that exact SHA and leave the next GPT an accurate first action. PASS continues; FAIL requires causal diagnosis and repair; PENDING permits independent work without waiting. Never fabricate tests, commits, Actions results, firmware artifacts, target builds or physical-device checks.
