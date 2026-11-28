## 2026-11-28 — Add fail-closed QMI physical-owner policy and global lock primitive

- Main parent: `9033c2119f54912dfe086be1cbb73f7164979fef`. On this exact SHA, USB modem WDM/NDIS #46203570250 PASS and AI handoff #46203570275 PASS. Frozen backup remains `72f4f157a084f8184b9597ca5bf334b8080e5807`.
- Added the policy that will gate all use of global QMI client-ID / packet-data markers: if either marker is present or cannot be read, the persisted QMI owner must exist and match the current physical USB portid + devnum; a missing owner returns EIO and a different owner returns EXDEV. Ownerless legacy state is intentionally not adopted by whichever modem happens to be plugged in.
- Added a root-managed `qmi-owner` metadata reader/writer using the existing strict, atomic USB metadata functions, plus a persistent flock lock primitive. The lock inode is deliberately never unlinked so concurrent hotplug and QMI callers serialize on the same inode.
- GNU89 tests cover absent/present/ambiguous CID/PDH states, missing/unreadable/mismatched owner, full identity persistence and the lock's mutual exclusion. This is a foundation change; no production QMI call path consumes the owner yet. The next source slice must integrate the lock and policy into start, stop, and WDM hotplug, then verify exact SHA.

## Current repository state

- USB node metadata securely exposes portid + devnum through `modem_node_file_read_identity()`; 9033 exact-SHA USB identity #46203570250 and AI handoff #46203570275 passed.
- QMI WDM hotplug still preserves CID when PDH is present/unreadable. The owner policy and file/lock helpers introduced here are not yet wired to production start/stop.
- Networkmap input hardening is already implemented in main; older exact-SHA source checks are documented in the existing log. XY-C1 L3 remains tied only to `74fa07c1c98a633660a453e15d4a6a51b7f4f001f` via #46201627592.
- The in-flight XY-C1 #46203448285 and NVRAM #46203448152 are attached to ancestor `afedb747d747a4af9fbc5a3b8fdf9a2a3a9a6a42` and must not be credited to this child.

## Active task

- First run the new exact-SHA USB modem policy tests and source contract.
- If the helper commit passes, wire its single global lock around `qmi_control_network()` and `mdev_wdm_main()`; use owner preflight before both start and stop, publish owner before QMI allocation, and remove owner only after the persisted CID/PDH state is completely released.
- Keep ownerless legacy state fail-closed. Never infer the modem owner from whichever cdc-wdm node is present after a reconnect.

## Verification boundary

- Parent `9033c2119f54912dfe086be1cbb73f7164979fef`: USB modem identity #46203570250 PASS; AI handoff #46203570275 PASS.
- This helper-only slice includes GNU89 regression/source-contract additions; new exact-SHA results are pending. No claim of physical QMI ownership enforcement until production paths are integrated.
- L3 remains confirmed only on `74fa07c1c98a633660a453e15d4a6a51b7f4f001f`; no descendant inherits it. No physical hardware/L4 testing claimed.

## Exact first action for the next GPT

1. Fetch live `main` and exact-head USB modem run for this QMI owner policy/lock helper.
2. Diagnose any GNU89 `-Werror`, ASan/UBSan or Python checker failure from the exact job log.
3. If PASS, integrate owner file + global lock into QMI start/stop and WDM hotplug in one atomic source slice; test cross-modem rejection and rollback retention.
4. Poll ancestor XY-C1 #46203448285 and NVRAM #46203448152 only as ancestor evidence; current main requires its own firmware validation.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect live repository state and compare it with this handoff. Verify source baseline, active task, exact-head Actions, validation boundary, blockers and exact first action. If those facts are already accurate, do not make a documentation-only commit.

## Cross-session execution mandate

The execution rule is one atomic main commit per logical task: create all changed blobs, one complete Git tree and one commit, then update main with force:false and the expected parent SHA. Never publish partial per-file commits. Preserve the frozen backup and executable file modes.

Before context exhaustion, finish a safe bounded source slice, publish the atomic commit, inspect Actions for that exact SHA and leave the next GPT an accurate first action. PASS continues; FAIL requires causal diagnosis and repair; PENDING permits independent work without waiting. Never fabricate tests, commits, Actions results, firmware artifacts, target builds or physical-device checks.
