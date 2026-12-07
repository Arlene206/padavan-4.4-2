# SESSION HANDOFF

## Current repository state

- Repository: Arlene206/padavan-4.4-2; active development remains on main.
- Current main is `2ed7b22e72213ca286b863f292fd1fbb372cdfb3`. Aria lifecycle source-checker fixes are in progress: `b80fd5772efa89a736737e71336fac5832ed48f6` updated the old staging-path assertion; `2ed7b22e72213ca286b863f292fd1fbb372cdfb3` updated the subsequent missing-session-file assertion. Process inventory #47796282484 and HTTPD security #47796282576 were still in progress at the last check. On previous code SHA `437464716d6cac3512d868a44a8495d153c36301`, USB #47795411836, Storage file leaf #47795411907 and Transmission identity #47795411919 passed. Frozen backup remains `72f4f157a084f8184b9597ca5bf334b8080e5807`.
- Frozen backup backup/pre-plugin-overhaul-2026-11-14 remains at 72f4f157a084f8184b9597ca5bf334b8080e5807, unchanged. PR #1 remains closed; do not use the backup as a development branch.
- The descriptor-relative storage_tree_permissions walker and its storage-gated rc applet are integrated. The applet helper is at file scope before main(); the launchers call it through inherited directory descriptors. Its host regression covers nested permission updates, symlink/hardlink containment, invalid roots and a deterministic directory-to-symlink race.
- This slice corrects stale CI source contracts: Aria's test now locates the descriptor-safe permissions call rather than the removed recursive chmod -R; RC-main checkers now match the complete int\nmain(...) signature so they do not mistake storage_tree_permissions_main(...) for the actual entry point.
- Exact source SHA `ed9ca716512539bf722acc63bf7c0f3a63ff0d11`: Storage file leaf no-follow #47789326930 failed compile because the C regression omitted `<sys/wait.h>`; fixed in `b2ef4ae6bb3ff620c0e95eba92c2156859f46302`. USB #47789326908 then exposed a stale Aria shell test invoking deleted `aria_validate_file_path`.
- Exact source SHA `b2ef4ae6bb3ff620c0e95eba92c2156859f46302`: focused file-leaf sanitizer #47789495936, Process inventory #47789495976, HTTPD #47789496016, NVRAM transaction #47789496120 and XY-C1 host validation #47789495977 passed.
- Subsequent USB test-contract failures: #47790160318 selected the post-create config-presence check; #47790501883 asserted textual order between a function body and its later runtime invocation; #47790710446 lacked the `/sbin/storage_file` host applet adapter; #47791438259 then reached the startup integration suite and failed only its concurrent staging observation because the adapter did not implement the shell fixture barrier. The first three were corrected in the `d3f76f...`, `e70d13...` and `e141a341...` follow-ups; the new C test hook is required to establish both staged temp files before either no-replace link is published.
- No physical router or local MIPS/uClibc firmware toolchain is available. Do not claim router L4 or a production firmware build without exact evidence.

## Historical completed source slice

### Removable-media target publication and service-root pinning

- The C media-link publisher now opens `/media`, the exact mountpoint and the fixed service-directory leaf using `openat(O_NOFOLLOW)` descriptors; it preserves `force_first_valid`, rejects cross-device targets and verifies that the visible target name still resolves to the pinned inode when publishing the compatibility link.
- Transmission validates only the C-managed `/mnt/transmission -> /media/<single-volume>/transmission` link, rejects arbitrary/symlinked volume parents and pins its resolved target on fd 8 for its daemon lifetime.
- Aria implements the equivalent managed-root check for `/mnt/aria`, pins the resolved root on fd 8, and keeps that descriptor inherited by its daemon. Existing Aria lifecycle and root-symlink regression coverage passed on the b4be storage run before its final checker failure.

## Active task

### Transmission settings.json containment

- Transmission pins config on fd5 and log on fd3 through the storage file applet. The daemon still reopens `settings.json` by pathname during startup/shutdown and saves it under `DIR_CFG`.
- Lock the pinned config directory to mode 0700 immediately after directory pinning and verify effective mode. Fail closed if the removable filesystem cannot enforce the permission boundary; this protects the settings leaf while Transmission later reopens it.
- Validate `settings.json` through `storage_file exists 5 settings.json`; status 1 means absent, while symlink, hardlink, non-regular or unreadable errors fail closed. Default-config staging and runtime writes remain inside the private directory.
- Transmission's log leaf is already opened without following links and inherited through fd3; the daemon receives `-e /proc/self/fd/3`. Current slice adds positive mode verification, symlink/hardlink rejection and chmod-failure regressions. Resume/session, torrent metadata, blocklist and PID-file leaves remain separate audit items.
- Frozen backup remains unchanged at `72f4f157a084f8184b9597ca5bf334b8080e5807`. No target MIPS/uClibc build or physical-router validation is claimed.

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

1. Inspect exact-SHA USB hotplug, Storage file no-follow and Transmission identity Actions for this commit. Verify config lock and settings symlink/hardlink cases in both POSIX sh and BusyBox ash; inspect any failed job logs.
2. Confirm that supported removable-filesystem mounts enforce directory mode 0700. The new check intentionally fails closed when chmod does not change effective mode; do not silently weaken the settings directory boundary.
3. Continue reviewing Transmission resume/session, torrent metadata, blocklist and PID-file paths. The Aria source checker had two successive stale assumptions (old `CONFIG_TMP` assignment and `touch "$FILE_LIST"`); the latest checker uses `storage_file ensure`/ `exists`, but its current Actions run is still pending. Do not claim L3/L4 without evidence.
