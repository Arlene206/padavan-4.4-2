## End-of-session accuracy checkpoint (MANDATORY)

Before ending a development session or handing work to the next session, perform this checkpoint against live GitHub state; do not rely on remembered or earlier-session values:

1. Fetch `refs/heads/main` and record its exact commit SHA. Fetch `refs/heads/backup/pre-plugin-overhaul-2026-11-14` and confirm it has not been moved or modified.
2. Confirm the final commit SHA is reachable from the current `main`, and report the exact parent/commit relationship. Never claim a commit or push unless the live ref confirms it.
3. Query GitHub Actions for the exact source commit SHA. Record each relevant workflow as PASS, FAIL, IN_PROGRESS, or NOT RUN; inspect the first failing step and job log for every FAIL. Do not substitute a descendant's result for the source SHA without documenting the ancestry and changed files.
4. Distinguish host checks from firmware L3 evidence: L3 requires the relevant board Build, TRX validation, and artifact upload on a commit containing the production source change. Hardware L4 remains NOT VERIFIED unless actual hardware testing evidence exists.
5. Re-read the current `SESSION_HANDOFF.md`, `dev_log.md`, and roadmap after all edits; ensure the next task, exact commit SHA, test results, pending CI, and unresolved blockers match live state. If `main` advanced during the session, refresh and reconcile before handoff.


# 2027-01-02 — Current handoff checkpoint

## Current repository state

- Parent main SHA for the Samba private-share path-order correction: `7bc3b7fbe0bc1ccde3c7690792389fa2b6dfaddc`; this is the next atomic main-only update. Frozen `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807` and read-only. PR #1 remains closed and unmerged.
- Immutable log archive `docs/dev-log/2027/01/part-103.md` remains 100 oldest records (139390 bytes; blob `c4f3b629180e3fbcf13f7467fb84273630e0fde2`). Root `dev_log.md` had 30 dated records at parent main; this entry adds record 31 and remains below the 384 KiB rotation target.
- NFS source-contract refinement `7bc3b7fbe0bc1ccde3c7690792389fa2b6dfaddc` changed the workflow to use whitespace-compacted function text; its exact-child Actions were pending at last observation. The earlier exact parent `ec4877d1deff13b23ed8971680a269a9f4ee46e4` compiled and executed the NFS policy regression, then failed the raw-line source assertion.
- Current Samba path review found private-share folder enumeration preceded the lexical mount-path safety check; this change moves the existing safety predicate before the directory read, leaving the per-share check in place.
- Parent AI, Process, NVRAM, USB, AP/router and XY-C1 Actions for prior child commits must be reconciled only against their own SHA. Hardware L4 NOT VERIFIED.

## Active task — Samba private-share path validation before use

- The private/authenticated-share branch of `write_smb_conf_unlocked()` enumerated folders under `follow_partition->mount_point` before running `samba_mount_path_is_safe()`. Its later per-share check prevented publication but did not protect the preceding filesystem traversal from a malformed/out-of-scope path supplied by storage metadata.
- The path gate now runs immediately before `get_folder_list_in_mount_path()`; unsafe partitions are skipped without enumerating their directories. The existing per-share guard remains to protect subsequent ACL/config operations.
- The Samba workflow source contract asserts this gate precedes the folder-list call. Existing workflow path filters include the production source and the workflow for push and pull_request; XY-C1 also watches `services_stor.c`.

## Verification boundary

- No local full checkout/compiler execution is available or claimed. Exact-child `Samba share configuration stability regression` must execute the new source-order assertion plus its GNU89 policy tests.
- Exact-child XY-C1 Build, TRX verification and artifact upload are required for L3 because production `services_stor.c` changed. Hardware L4 remains NOT VERIFIED.
- The exact NFS run `#53327073176` on ancestor `ec4877d` failed at source-contract assertion 463 because a call was split across lines; the follow-up `7bc3b7f` made that checker whitespace-tolerant. Check its own runs separately.

## Exact first action for the next GPT

1. Fetch live `main`, backup and exact-child push Actions. Inspect `Samba share configuration stability regression`, `NFS daemon start and reload lifecycle regression`, `XY-C1 Firmware Validation`, AI handoff and Process inventory. Fix any new failure from its first causal log.
2. Ensure the Samba source-order contract passes on this exact child and record XY-C1 Build, TRX and artifact separately; do not carry over prior SHA evidence.
3. Continue distinct P2 storage publication/durability review after this slice. Keep backup frozen; hardware L4 NOT VERIFIED.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Before ending, reconcile the live main SHA, exact-SHA Actions, current root log count, archive inventory/hash/byte size, and the first concrete next task. Preserve accurate state; never invent or overstate tests, commits, builds, artifacts or hardware validation.

# Cross-session execution mandate

Use one atomic main commit per coherent slice. Build all file blobs and one complete Git tree before creating each commit. Update main with non-forced compare-and-swap using the expected current SHA; never create development branches, open PRs or force-push. Keep implementing independent safe tasks while CI is pending. Before context exhaustion, complete and verify the current safe slice and leave its exact first action here.
