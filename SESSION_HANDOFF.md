# Session Handoff

## 2026-11-28 — Remove unused compatibility parser after exact-SHA Werror failures

- Repository: `Arlene206/padavan-4.4-2`; continue on `main`, frozen backup remains `72f4f157a084f8184b9597ca5bf334b8080e5807`.
- Parent `e243eb64631a41bc689caf88ed85dd9e3fcec442` introduced `modem_node_file_read_identity()` with the hardened reader and retained the older `modem_node_file_read_devnum()` public wrapper. The GNU89 regression exposed one unnecessary internal `modem_node_file_parse_devnum()` adapter that was no longer called after the reader refactor.
- Exact-SHA USB identity run #46203358202 FAILED at the GNU89 metadata regression with `-Werror=unused-function` for the internal parser adapter. HTTPD security run #46203358165 failed in its cross-tree USB metadata staging compile for the same warning. This is a source warning, not an assertion or runtime regression.
- The follow-up deletes the unused adapter and removes the stale embedded checker assertion. `modem_node_file_parse_identity()` remains the only parser and is called by the hardened identity reader; `modem_node_file_read_devnum()` remains as the supported compatibility API.
- Parent AI handoff run #46203358119 PASS. Parent XY-C1 #46203358214 was still building and Process inventory #46203358186 was in progress at last observation.

## Active task

- Verify exact-SHA USB modem identity and HTTPD security workflows for the warning repair. Both should compile the same metadata header in GNU89 `-Werror`.
- Poll XY-C1 #46203358214 and Process inventory #46203358186 only as evidence for parent `e243eb64631a41bc689caf88ed85dd9e3fcec442`; no result transfers to the follow-up.
- Once the metadata reader passes, proceed to use it to bind global QMI WDS CID/PDH markers to physical portid/devnum. Keep ownerless legacy state fail-closed and never issue a stop using a replacement modem.

## Current implementation

- `modem_node_file_read_identity()` securely returns portid and devnum together using pinned parent dir, O_NOFOLLOW, O_NONBLOCK, regular-file owner/mode/link-count checks and bounded parsing. Failure clears both outputs.
- Legacy callers still use `modem_node_file_read_devnum()`, which delegates to the new complete-identity reader.
- QMI WDM hotplug preserves CID when PDH is present or not safely inspectable; physical ownership of QMI markers is still unimplemented.

## Verification boundary

- `e243eb64631a41bc689caf88ed85dd9e3fcec442`: USB modem identity #46203358202 FAIL from unused static helper warning; HTTPD security #46203358165 FAIL from same warning; AI handoff #46203358119 PASS; XY-C1 #46203358214 still in progress; Process inventory #46203358186 still in progress.
- This warning repair is a separate commit and needs its own exact-SHA runs. No physical modem or multi-modem runtime claim.
- L3 remains confirmed only for `74fa07c1c98a633660a453e15d4a6a51b7f4f001f` via #46201627592.

## Exact first action for the next GPT

1. Fetch live `main` and exact-head USB modem identity / HTTPD security results after the unused-helper removal.
2. Poll XY-C1 #46203358214 and Process inventory #46203358186 for the parent SHA `e243eb64631a41bc689caf88ed85dd9e3fcec442`; do not transfer.
3. Continue QMI physical-owner binding only after metadata helper CI passes; preserve the WDS CID and PDH on all uncertain states.
4. Keep backup frozen and use one complete Git tree / commit / expected-SHA ref update per logical task.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect live repository state and compare it with this handoff. Verify source baseline, active task, exact-head Actions, validation boundary, blockers and exact first action. If those facts are already accurate, do not make a documentation-only commit.

## Cross-session execution mandate

The execution rule is one atomic main commit per logical task: create all changed blobs, one complete Git tree and one commit, then update main with force:false and the expected parent SHA. Never publish partial per-file commits. Preserve the frozen backup and executable file modes.

Before context exhaustion, finish a safe bounded source slice, publish the atomic commit, inspect Actions for that exact SHA and leave the next GPT an accurate first action. PASS continues; FAIL requires causal diagnosis and repair; PENDING permits independent work without waiting. Never fabricate tests, commits, Actions results, firmware artifacts, target builds or physical-device checks.
