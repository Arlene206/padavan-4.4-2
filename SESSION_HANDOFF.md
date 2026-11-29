## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; development branch `main`.
- Frozen backup: `backup/pre-plugin-overhaul-2026-11-14` at `72f4f157a084f8184b9597ca5bf334b8080e5807`; untouched.
- Startup recovery and branch inventory were completed once. Do not repeat completed audits.
- QMI bounded status-file I/O, MTD private-lock ownership, automount/spindown owner+hardlink checks have regression coverage. Storage hotplug, AI docs and Process checks passed on `b87958d757427812800dd161a3092db3f61efaff`; XY-C1 builds #46234532228 (`1e935140`) and #46234068594 (`5d915648`) completed PASS for those exact older product-source revisions.
- LPRng MD5 file-read fix is in `b2c39ce930524e74c2bcf0a587e64488a36c8b98`; key-buffer safety in `02e0adbe487e55947c522147a4edda0409340805`; raw shared-key debug removal in `8bf442276442d8fe7eeeb0f49bd6e447d0f14329`; source-contract anchor correction in `f7f7acc6d4179875e94a77b4be03a43bc73f5a1f`.
- On `8bf442276`, LPRng auth run #46235407525 compiled and passed the GNU89 ASan/UBSan runtime regression but failed the source-contract step because of the escaped-newline search. The rindex-based fix is on `f7f7acc`; it still needs exact-head CI validation.
- Latest active LPRng production change: abort MD5 receive immediately if opening its incoming spool tempfile fails. It prevents an empty transfer from falling through and digesting stale tempfile contents.

## Active task

- MD5 file digests must reach real EOF; read errors and exhausted EINTR fail closed, and both auth callers abort rather than using partial content.
- MD5 key parsing reserves its NUL terminator, rejects oversized values, and uses `sizeof(keybuffer)` in the receive path. The raw shared key debug print is removed.
- `md5_receive()` now exits immediately on failed `Checkwrite()` before it reads the socket; its LPRng workflow source contract pins this fail-closed branch.

## Verification boundary

- The standalone LPRng GNU89 ASan/UBSan read-policy regression passed on `8bf4422`; its Python source contract failed on the anchor. The correction on `f7f7acc` plus key parsing and secret-log checks have not yet passed on one exact-head auth run.
- This new failed-open fix and its contract are not yet verified by exact-head Actions.
- XY-C1 #46235407510 was running for product-source SHA `8bf442276442d8fe7eeeb0f49bd6e447d0f14329` at last inspection; it does not include the subsequent checker or staging-open fix. No L3/L4 claim for current LPRng source.
- No local clone/build or physical printer/router test is claimed.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.

Before context exhaustion, inspect exact-head LPRng auth, XY-C1, AI docs and Process workflows. Record material PASS/FAIL/PENDING changes. If the first action remains correct, do not create a no-op handoff commit.

# Cross-session execution mandate

Continue security/stability work across userland and kernel code. Prefer concrete production fixes with regression coverage. Each logical task is one atomic main commit: create all blobs, one complete Git tree, one commit, then a non-forced expected-SHA update. Do not create branches/PRs or touch the frozen backup. Pending CI does not block independent work.

## Exact first action for the next GPT

1. Inspect exact-head LPRng auth/runtime/source-contract, XY-C1, AI docs and Process workflows after this spool-open fail-fast commit. Diagnose actual failures from their first causal logs.
2. Confirm the checker finds the MDFile definition, validates key termination/no-secret logging, and pins the failed Checkwrite branch before socket reads.
3. If host checks pass, continue to another independent stability/security defect without waiting on target firmware. Keep target evidence tied to the exact product SHA.

Do not fabricate commits, tests, firmware artifacts or hardware checks.
