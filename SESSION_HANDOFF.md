# SESSION HANDOFF

## Current repository state

- Repository: Arlene206/padavan-4.4-2; active development remains on main.
- Latest reviewed main parent for this workflow-contract repair: 75ddd30563ebb9caa1a3b0620dae02cc2a12bb43. This commit fixes duplicated push/pull-request path filters and records the exact-head CI outcome; no product C source changed.
- Frozen backup backup/pre-plugin-overhaul-2026-11-14 remains at 72f4f157a084f8184b9597ca5bf334b8080e5807, unchanged. PR #1 remains closed; do not use the backup as a development branch.
- The descriptor-relative storage_tree_permissions walker and its storage-gated rc applet are integrated. The applet helper is at file scope before main(); the launchers call it through inherited directory descriptors. Its host regression covers nested permission updates, symlink/hardlink containment, invalid roots and a deterministic directory-to-symlink race.
- This slice corrects stale CI source contracts: Aria's test now locates the descriptor-safe permissions call rather than the removed recursive chmod -R; RC-main checkers now match the complete int\nmain(...) signature so they do not mistake storage_tree_permissions_main(...) for the actual entry point.
- No physical router or local MIPS/uClibc firmware toolchain is available. Do not claim router L4 or a production firmware build without exact evidence.

## Historical completed source slice

### Removable-media target publication and service-root pinning

- The C media-link publisher now opens `/media`, the exact mountpoint and the fixed service-directory leaf using `openat(O_NOFOLLOW)` descriptors; it preserves `force_first_valid`, rejects cross-device targets and verifies that the visible target name still resolves to the pinned inode when publishing the compatibility link.
- Transmission validates only the C-managed `/mnt/transmission -> /media/<single-volume>/transmission` link, rejects arbitrary/symlinked volume parents and pins its resolved target on fd 8 for its daemon lifetime.
- Aria implements the equivalent managed-root check for `/mnt/aria`, pins the resolved root on fd 8, and keeps that descriptor inherited by its daemon. Existing Aria lifecycle and root-symlink regression coverage passed on the b4be storage run before its final checker failure.

## Active task

### Continue Aria no-follow file-leaf hardening

- Aria's managed root is pinned on fd 8; its config directory is pinned on fd 7 and downloads directory on fd 9. The volume root is checked through fd 6. POSIX-shell-compatible descriptor numbers are intentional; fd 10 is reserved by dash/ash script execution.
- The shared recursive permission operation is now /sbin/storage_tree_permissions 9 - 777 for Aria downloads, with equivalent descriptor-relative helper calls integrated for Transmission. Do not reintroduce pathname-recursive chmod -R or chown -R.
- Remaining production issue: Aria file-leaf check-then-use races for aria2.conf, incomplete.lst, aria2.rpc-secret, staging files and log paths. Replace unsafe leaf operations with no-follow, descriptor-relative open/create and atomic publication while preserving existing defaults, RPC authentication behavior and mode-0600 secret handling. Add symlink-replacement and daemon read/write regressions.
- Transmission's remaining file-leaf usage should be audited separately after the Aria slice. Physical-router behavior remains unverified.

## Verification boundary

- Product-source baseline remains `950e1b019d240d55297c12e08a7de456b71148dd`: descriptor-relative storage-tree walker and storage-gated rc applet are present. No product C source changes are part of the current workflow-filter repair.
- Exact source SHA `8a56c3c1a8f4d711ae8efcf99eef58e226e3bb0b`: wireless #47783704407, WAN route #47783704400, HTTPD security #47783704423, Process inventory #47783704231 and Process lifecycle #47783704354 passed. USB #47783704744 exposed a missing POSIX shell line continuation in the Aria guard list; fixed in `27d26c568da8872408b63974242124d1aae332c1`.
- Exact source SHA `27d26c568da8872408b63974242124d1aae332c1`: Aria and Transmission directory/symlink regressions passed; launcher startup test exposed missing test adapter for the new absolute `storage_tree_permissions` applet.
- Exact source SHA `5b8b505bfbef9f291c989fa171ecf21281839ca3`: USB #47784702053 failed because the Aria lifecycle fixture bypassed production pinning without opening fds 7/9. Fixed in `918f900932b1186e39b2815d146f349ddb3db15b`.
- Exact source SHA `918f900932b1186e39b2815d146f349ddb3db15b`: USB #47784826460 passed walker sanitizer, storage/NFS and Aria/Transmission symlink tests, then failed because the existing-config Aria success assertion expected a default-config-only fd9 permission call. The assertion was moved into missing-config tests in `75ddd30563ebb9caa1a3b0620dae02cc2a12bb43`. On 918f, HTTPD #47784826411, process lifecycle #47784826519, host-only XY-C1 #47784826626, AI handoff #47784826495, MiniUPnP UDP #47784826453, select #47784826463, NFQUEUE #47784826467 and 802.1x #47784826359 passed. XY-C1 Build, TRX verification and artifact upload were skipped; not L3.
- Exact source SHA `75ddd30563ebb9caa1a3b0620dae02cc2a12bb43`: USB #47785470290 reached `Verify whole storage caller graph, operation locks and failure propagation` and failed at the workflow's own path-filter uniqueness assertion. The trigger lists include `trunk/user/rc/src/rc.c` twice in both push and pull_request filters (old and newly added entries); this follow-up removes the duplicate while preserving the path once in each filter. Earlier USB steps, including descriptor walker sanitizer, storage/NFS tests, Aria/Transmission symlink tests and startup status tests, completed successfully. HTTPD #47785470300 and Process lifecycle #47785470234 passed. XY-C1 #47785470257 passed host validation; Build/TRX/artifact remained skipped by the input detector.
- No physical router or local MIPS/uClibc firmware toolchain is available. No production firmware L3 or physical-router L4 result is claimed.

# Cross-session execution mandate

Recover once, then execute. Use one atomic main commit per logical multi-file slice: create all blobs, one complete Git tree and one parented commit, then update main with `force:false` and `expected_sha` equal to the fetched parent. Never force-push or modify the frozen backup. On PASS continue; on FAIL inspect the job log and repair; on PENDING continue independent work. Do not ask what to do next.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect live main, frozen backup, relevant exact-head Actions and the active task. Record material changes only; if this handoff remains accurate, do not rewrite it. Before context exhaustion, finish the current safe slice and leave exact source SHA/test/CI status. Never create a docs-only follow-up commit merely to chase completed CI.

## Exact first action for the next GPT

1. Read the live main ref and inspect exact-SHA push Actions for USB storage, wireless radio, WAN route, HTTPD security, process inventory/lifecycle and XY-C1. Confirm all repaired checker steps reach PASS; inspect any new failure logs instead of assuming these fixes are sufficient.
2. Continue Aria file-leaf hardening: inventory every read/create/replace path for aria2.conf, incomplete.lst, aria2.rpc-secret and log files, then implement no-follow descriptor-relative operations and race regressions.
3. Keep the backup branch unchanged. Do not claim L3 until Build, TRX verification and artifact upload all pass on one exact production SHA; physical-router L4 remains unverified.
