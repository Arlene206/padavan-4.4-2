# SESSION HANDOFF

## Current repository state

- Repository: Arlene206/padavan-4.4-2; active development remains on main.
- Latest reviewed main parent for this launcher-test assertion correction: 918f900932b1186e39b2815d146f349ddb3db15b. Only the test harness and handoff are changed; production source is unchanged.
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

- Parent source SHA 950e1b019d240d55297c12e08a7de456b71148dd contains the descriptor-walker and file-scope applet. Its immediate source ancestor dbfa106c982fc95786b980d714f7e09950fd27c0 carried documentation-only changes; the exact dbfa push Actions (AI handoff, MiniUPnP UDP/NFQUEUE/select and 802.1x) passed.
- USB storage run #47782456020 on source SHA 735518b2491931a5482be15e2b9a4e5612900fd4 failed at the Aria path test because the checker still searched for the removed chmod -R 777 command. Earlier steps completed; subsequent steps were skipped. This slice updates the locator to the actual /sbin/storage_tree_permissions 9 - 777 invocation.
- Wireless radio run #47782286443 and Process inventory/fail-closed run #47782286444 on source SHA 36b0b19e8c207f83581156ae80a6df93eb2e9d4b failed at the guest-LAN checker: its substring lookup selected storage_tree_permissions_main() instead of main(). WAN route run #47782286550 failed for the same reason in check_wan_detect_wan_status.py. HTTPD security run #47782456123 on 735518b2491931a5482be15e2b9a4e5612900fd4 likewise extracted the helper instead of the actual main(). This slice anchors all three checks to the full C signature; no production logic changes.
- Process lifecycle inventory #47782286893 passed on exact source SHA 36b. USB storage #47782286854 on that SHA was cancelled during checkout before tests ran; it is not a test failure.
- XY-C1 Firmware Validation #47782455976 on exact source SHA 735 completed successfully in host-only mode, but Build XY-C1, TRX verification and artifact upload were skipped because the production-input detector found no firmware changes. This is not L3 verification. No physical-router L4 result exists.
- Exact source SHA 8a56c3c1a8f4d711ae8efcf99eef58e226e3bb0b: USB storage #47783704744 first failed at shell parsing of the Aria expected-guard list; that syntax issue was repaired in commit 27d26c568da8872408b63974242124d1aae332c1. Wireless #47783704407, WAN route #47783704400, HTTPD security #47783704423, Process inventory #47783704231 and Process lifecycle inventory #47783704354 all subsequently passed on exact SHA 8a56.
- Exact source SHA 27d26c568da8872408b63974242124d1aae332c1: Aria and Transmission managed-directory/symlink regressions passed. The following launcher status step failed because storage_app_start_status.sh did not stub the new absolute /sbin/storage_tree_permissions applet. This follow-up adds a test-only adapter that validates inherited directory FDs, supports owner/mode failure injection against the pinned directory, and asserts expected descriptor calls for both launchers. No production code is changed.
- Exact source SHA 5b8b505bfbef9f291c989fa171ecf21281839ca3: USB storage #47784702053 failed in the launcher status test because the Aria lifecycle fixture bypassed production pinning without opening FDs 7/9. The fixture now opens config/download directories on FDs 7/9 and uses matching /proc/self/fd paths.
- Exact source SHA 918f900932b1186e39b2815d146f349ddb3db15b: USB storage #47784826460 passed the permission-walker sanitizer regression, storage/NFS checks and Aria/Transmission symlink tests, then failed because the existing-config Aria success case incorrectly expected the default-config-only downloads mode helper on fd 9. This commit moves the fd 9 assertion into missing-config failure fixtures. On exact SHA 918f, HTTPD #47784826411, process lifecycle #47784826519, XY-C1 host validation #47784826626, AI handoff #47784826495, MiniUPnP UDP #47784826453, select #47784826463, NFQUEUE #47784826467 and 802.1x #47784826359 all passed. XY-C1 Build/TRX/artifact stages were skipped by the input detector; this is host-only validation, not L3.
- Exact-head Actions for this correction remain pending.

# Cross-session execution mandate

Recover once, then execute. Use one atomic main commit per logical multi-file slice: create all blobs, one complete Git tree and one parented commit, then update main with `force:false` and `expected_sha` equal to the fetched parent. Never force-push or modify the frozen backup. On PASS continue; on FAIL inspect the job log and repair; on PENDING continue independent work. Do not ask what to do next.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect live main, frozen backup, relevant exact-head Actions and the active task. Record material changes only; if this handoff remains accurate, do not rewrite it. Before context exhaustion, finish the current safe slice and leave exact source SHA/test/CI status. Never create a docs-only follow-up commit merely to chase completed CI.

## Exact first action for the next GPT

1. Read the live main ref and inspect exact-SHA push Actions for USB storage, wireless radio, WAN route, HTTPD security, process inventory/lifecycle and XY-C1. Confirm all repaired checker steps reach PASS; inspect any new failure logs instead of assuming these fixes are sufficient.
2. Continue Aria file-leaf hardening: inventory every read/create/replace path for aria2.conf, incomplete.lst, aria2.rpc-secret and log files, then implement no-follow descriptor-relative operations and race regressions.
3. Keep the backup branch unchanged. Do not claim L3 until Build, TRX verification and artifact upload all pass on one exact production SHA; physical-router L4 remains unverified.
