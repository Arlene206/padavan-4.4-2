## Current slice — Production Samba journal unlink retry

- Source parent: `dc944a92fc2fc529f778b7e20d0e2878cc95b41d`. The latest passdb EINTR work changed only helper routines in `samba_passdb_policy.h`; the real four-file transaction engine still used raw `unlink()` for first-run rollback, journal temporary files, state markers and snapshots.
- This commit routes all 15 deletion calls in `samba_config_transaction.h` through `config_file_unlink_staged()` (eight bounded EINTR retries, ENOENT idempotency, other errno preservation).
- Regression exercises the production `samba_config_transaction_restore_file()` path with transient EINTR, persistent EINTR exhaustion and EACCES; source checker prohibits any raw `unlink()` in the production transaction header and enforces helper use in writer, rollback and cleanup functions.
- Exact-head Samba host and XY-C1 Actions are pending until the new commit is pushed. Require the Samba transaction regression and source contract to PASS; XY-C1 Build, TRX and artifact must all pass on one exact SHA for L3. Physical router L4 remains NOT VERIFIED.

## Current repository state

- Parent for current HTTPD mode-read correction: `c2ae1cad139941406e0c32020bd9047c1fbc5823`. Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`, unchanged/read-only.
- Samba passdb cleanup `b974f63cebc9ee180b589c197e6f6c5b3f19e287`: bounded EINTR unlink retries, ENOENT idempotency and other-error preservation. Exact descendant Samba share-stability #47676668561 PASS.
- Storage home-link protection `cf1ecf10cc25b0cff80f4f6fbfa926744b2af152`: `restore_home_dir()` uses `lstat()` and only replaces a managed symlink or missing path, refusing unrelated files/special nodes. Exact USB storage #47676668648 PASS including sanitizer and source-order regression; storage syntax #47676668628 PASS; Process #47676668787 PASS; NVRAM raw ioctl audit #47676668622 PASS.
- XY-C1 path-filter correction `c2ae1cad139941406e0c32020bd9047c1fbc5823`: the previous narrow Samba passdb path was replaced with `trunk/user/rc/src/**`; its detector still excludes host-only `tests/` paths from firmware builds. Exact 05ca XY #47677017411 had reached Build step 44 at last poll, TRX/artifact pending; c2ae exact XY #47677220601 was queued at ccache start.
- USB NDIS tri-state `b91bf4839a9eb12e3d000739567f4fca98e4a7ba`; only ENODEV means absent.
- MAC converters are fixed end-to-end: `mac_conv()` compact and `mac_conv2()` colon format validate source before formatting. Exact MAC #47675817187 PASS on `1ee420a80e01dfab9fe6e04c12499b25c4fca767`.
- HTTPD `nvram_commit_safe()` checked manual-commit preflight on `1e7ad965e9663b1cbb66fc77a44ecfca897d8dd3`; exact HTTPD security #47676347673 PASS.
- Exact c2ae host checks at last poll: HTTPD security #47677220674 PASS, MiniUPnP select #47677220613 PASS, UDP #47677220615 PASS, 802.1x #47677220627 PASS, NFQUEUE #47677220625 PASS and workflow size guard #47677220619 PASS. Process #47677220649 and AI docs #47677220697 were running; XY #47677220601 was queued before ccache. Do not infer firmware L3 for c2ae.
- Current follow-up closes two more HTTPD checked-read gaps: reboot handling cancels if `nvram_manual` cannot be read; `wan_nat_x` apply reads `sw_mode` before any write and fails closed on error, preserving AP mode. Regression policy tests and source assertions are in this commit; exact-SHA Actions pending.
- Physical router L4 remains NOT VERIFIED.

## Active task

1. Verify the exact-head Samba share-stability sanitizer regression and transaction source checker, especially the first-run rollback `config_file_unlink_staged()` path.
2. Poll the same SHA's XY-C1 Build/TRX/artifact and Process/NVRAM checks. Do not transfer results from parent SHA `dc944a92fc2fc529f778b7e20d0e2878cc95b41d`.
3. Continue another caller-backed reliability defect after this bounded-unlink slice; main-only atomic commits, frozen backup untouched.

## Verification boundary

- Exact `7f689b47e9e8fe8726726706e4e87fe906d781a3`: XY-C1 #47673931116 Build/TRX/artifact PASS; L3 only for this SHA.
- Exact `1e7ad965e9663b1cbb66fc77a44ecfca897d8dd3`: HTTPD #47676347673 PASS; associated XY did not finish Build/TRX/artifact at last poll.
- Exact `b974f63cebc9ee180b589c197e6f6c5b3f19e287`: Samba #47676609759 PASS; b974 NVRAM/HTTPD runs cancelled.
- Exact `cf1ecf10cc25b0cff80f4f6fbfa926744b2af152`: Samba #47676668561, storage #47676668648, storage workflow syntax #47676668628, Process #47676668787, HTTPD #47676668644, AI docs #47676668546 and NVRAM #47676668622 PASS. XY #47676668933 Build in progress at last poll; TRX/artifact pending. No L3.
- Exact `05ca3f7ebc51898794e95ff285e185e5dc50c853`: workflow detector/XY #47677017411 had reached Build step 44, TRX/artifact pending.
- Exact `c2ae1cad139941406e0c32020bd9047c1fbc5823`: HTTPD #47677220674, MiniUPnP select #47677220613, UDP #47677220615, 802.1x #47677220627, NFQUEUE #47677220625 and workflow guard #47677220619 PASS; XY #47677220601 queued; Process #47677220649 and AI docs #47677220697 in progress.
- Current HTTPD reboot/WAN NAT follow-up: exact-head Actions pending. No new L3 claim.
- Physical router L4 NOT VERIFIED.

## Exact first action for the next GPT

Fetch live `main`, then inspect the exact-head Samba share-stability run for this slice. Require the injected production rollback test (transient EINTR, bounded exhaustion, EACCES) and the source checker forbidding raw transaction `unlink()` calls to pass. Poll the same SHA's XY-C1 Build/TRX/artifact and Process/NVRAM runs; claim L3 only when Build, TRX verification and artifact upload all pass on that exact production SHA.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.
Every session MUST perform a handoff checkpoint before ending.
A relevant exact-head Action changing from PENDING to PASS/FAIL is checkpoint information.
If all checkpoint facts and the first action are already accurate, explicitly conclude the check with no file change and no commit.

# Cross-session execution mandate

Each logical task must be one atomic main commit: create all blobs, one complete Git tree, one commit parented by the immediately observed main SHA, then update main non-forcibly with expected-SHA compare-and-swap. Never split a multi-file work into partial commits, force-push, modify the frozen backup, or create a development branch or PR.

Before context exhaustion, finish a safe implementation slice, commit it, inspect exact-SHA tests and Actions, and leave the next GPT an accurate first action, commit SHA, test result and CI status.
