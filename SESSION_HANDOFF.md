# Current handoff — 2026-12-01

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; main before this VSFTPD checker repair was `c0fbaee6e00ae6717c7bedd5c926035feee8f21a`.
- Frozen backup branch `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; read-only.
- Startup recovery and handoff contract recovery are complete. Main-only atomic commits; no branches, PRs or force pushes.
- QMI credentials write/unlink hardening passed USB run #46565042381 and AI handoff run #46565042397 on `1081a2a6e7149a32d348844b72842f43d93fa42d`; QMI production Build/TRX/artifact passed on exact production SHA `d3fe7ab511acbb804008e22d7a40f1d52d773211`, artifact #15447673291 (12,880,094 bytes).

## Active task

- **VSFTPD device-node open race:** prior ACL metadata and existing STOR openers statted a pathname and only afterward performed a data-access `openat()`. A concurrent leaf replacement could make the FTP worker invoke a device driver's open callback before rejecting the node with `fstat()`.
- `c0fbaee6e00ae6717c7bedd5c926035feee8f21a` adds `ftp_acl_path_open_pinned_regular_file_at()`: pin with `O_PATH | O_NOFOLLOW`, require a single-link regular inode, reopen the pinned inode via `/proc/self/fd/N`, and revalidate the published leaf. Existing ACL reads, bounded ACL metadata reads and existing STOR targets use the helper; new uploads remain atomic `O_CREAT | O_EXCL`.
- Added `/dev/null` no-data-open regression with test seams and counters. The exact-head VSFTPD compile/run step passed; the inline source contract failed solely on a formatting-sensitive assertion that expected a wrapped macro call on one line. This commit normalizes whitespace before that contract assertion.

## Verification boundary

- VSFTPD run #46566227003 on `c0fbaee6e00ae6717c7bedd5c926035feee8f21a`: C ACL-path regression **PASS**; inline source contract **FAIL** at line 461 because the checker compared a multi-line production macro call to a single-line literal. Repair is workflow-only; require a new exact-head rerun.
- NVRAM run #46566227029 on the same SHA had passed the legacy migration preflight regression and all other NVRAM compile/run policy tests; the wider raw userland ioctl/kernel NVRAM audit was still in progress at last poll.
- AI handoff docs run #46566227035 and XY-C1 firmware run #46566226998 on the same SHA were still in progress at last poll. Require AI PASS. XY-C1 must finish the production-input detector and then Build, TRX verification and artifact upload because this commit includes production source changes (NVRAM policy and VSFTPD header).
- The NVRAM migration-plan regression first introduced in `78e2516a9e63ec173bf3a843d87fb04c9f6768ca` has its dedicated exact-head NVRAM audit #46565627001 completed success.
- No local full firmware build or physical-router L4 validation is claimed.

## Exact first action for the next GPT

1. Refresh main and inspect the new exact-head VSFTPD, NVRAM, AI handoff and XY-C1 runs for the source-contract whitespace repair SHA. Fix any concrete remaining failure using its job log.
2. Confirm the new ACL device-node regression passes and the normalized source contract verifies pinned O_PATH→proc-fd reopening plus post-open pathname identity.
3. Require NVRAM broad audit completion, AI handoff PASS and XY-C1 Build/TRX/artifact PASS before claiming L3. If jobs are pending, continue an independent source-level stability/security task instead of waiting.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect live repository state, source/test/build baseline, exact-head Actions, unresolved blockers, validation boundary and exact first action. Relevant exact-head Actions changing from PENDING to PASS/FAIL are checkpoint information. If all checkpoint facts and the first action are already accurate, explicitly conclude the check with no file change and no commit.

## Operating constraints

- For each logical task: source change, regression, validation, then one atomic Git tree/commit parented to refreshed `main`; update with `force:false` and `expected_sha`.
- Multi-file changes must share one complete tree and commit; never publish per-file intermediate commits.
- Preserve security, architecture, compatibility and required tests. Never infer PASS from PENDING or skipped work.

# Cross-session execution mandate

Continue implementation across GPT conversations. For each logical change, create all blobs, one complete Git tree and one atomic main commit parented to live main; update main with a non-forced compare-and-swap. Before context exhaustion, finish a safe slice, verify exact-SHA Actions and leave the next GPT a precise first action. Do not ask the user what to do next.
