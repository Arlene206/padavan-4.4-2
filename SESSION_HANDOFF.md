## Current slice — Retry NFS exports staging cleanup interruptions

- Source parent: `2d18855146fca807551208f8a36207bf24702c4e`. `write_nfsd_exports()` had ten direct `unlink(staged_path)` attempts across custom-export symlink staging, generated exports staging, read/write/close failures and failed publication. One of the ten was an immediate second one-shot retry after the first unlink failed.
- Routed all nine distinct staged-file cleanup sites through `config_file_unlink_staged()`: ENOENT is idempotent success, EINTR is retried within the shared eight-interruption budget, and other errno values are preserved. Removed the redundant second one-shot call because the helper already performs bounded retries.
- Extended the NFS workflow source contract to require `config_file_sync.h`, require helper-based staged cleanup, and prohibit raw `unlink(staged_path)` in `write_nfsd_exports()`.
- Exact-head NFS and XY-C1 Actions are pending. The shared helper's existing fault-injection C regression (transient EINTR, bounded exhaustion/path preservation, EACCES) passed under exact Samba #47677725454 on the parent. Physical router L4 remains NOT VERIFIED.

## Current repository state

- Main parent for this slice: `2d18855146fca807551208f8a36207bf24702c4e`. Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`, unchanged/read-only.
- Production Samba transaction journal unlink fix on `2d18855146fca807551208f8a36207bf24702c4e`: exact Samba #47677725454 PASS, including C regression and transaction source contract.
- Exact 2d1885 host checks PASS: AP/router #47677725419, MiniUPnP select #47677725469, UDP #47677725458, NFQUEUE #47677725444, AI docs #47677725410, 802.1x #47677725459, Process inventory #47677725457 and HTTPD security #47677725479.
- Exact 2d1885 NVRAM audit #47677725559 remains in raw userland ioctl/kernel caller audit. XY-C1 #47677725507 remains in setup/ccache before target build, TRX and artifact. No L3 claim for 2d.
- Established work remains: USB NDIS tri-state `b91bf4839a9eb12e3d000739567f4fca98e4a7ba`; MAC validation on `1ee420a80e01dfab9fe6e04c12499b25c4fca767` with MAC #47675817187 PASS; HTTPD checked manual-commit handling on `1e7ad965e9663b1cbb66fc77a44ecfca897d8dd3` with HTTPD #47676347673 PASS; storage home-link protection `cf1ecf10cc25b0cff80f4f6fbfa926744b2af152` with storage #47676668648 PASS; RC-source XY trigger widening `c2ae1cad139941406e0c32020bd9047c1fbc5823`.
- This slice changes the production NFS exports staging cleanup path and its workflow contract. Exact-head NFS and XY-C1 validation are pending; physical router L4 is NOT VERIFIED.

## Active task

1. Verify exact-head NFS workflow source contract and all existing policy tests; require no raw `unlink(staged_path)` in the production writer.
2. Poll exact 2d XY-C1 #47677725507 and NVRAM #47677725559 separately; then inspect this slice's exact XY-C1 Build/TRX/artifact.
3. Continue another caller-backed reliability defect only after confirming main remains on this slice; keep the backup immutable and commits atomic.

## Verification boundary

- Exact `7f689b47e9e8fe8726726706e4e87fe906d781a3`: XY-C1 #47673931116 Build/TRX/artifact PASS; L3 only for that SHA.
- Exact `1ee420a80e01dfab9fe6e04c12499b25c4fca767`: MAC #47675817187 PASS.
- Exact `1e7ad965e9663b1cbb66fc77a44ecfca897d8dd3`: HTTPD security #47676347673 PASS.
- Exact `cf1ecf10cc25b0cff80f4f6fbfa926744b2af152`: Samba #47676668561, storage #47676668648, storage workflow syntax #47676668628, Process #47676668787, HTTPD #47676668644, AI docs #47676668546 and NVRAM #47676668622 PASS; XY #47676668933 had not completed TRX/artifact at last poll.
- Exact `2d18855146fca807551208f8a36207bf24702c4e`: Samba #47677725454, AP/router #47677725419, MiniUPnP select #47677725469, UDP #47677725458, NFQUEUE #47677725444, AI docs #47677725410, 802.1x #47677725459, Process #47677725457 and HTTPD #47677725479 PASS. NVRAM #47677725559 was still auditing; XY #47677725507 was still before target build.
- Current NFS staged-unlink retry fix: exact-host and XY Actions pending. Physical router L4 NOT VERIFIED.

## Exact first action for the next GPT

Fetch live main and exact-head NFS/XY runs. Require the NFS workflow's source contract to show no raw `unlink(staged_path)` remains and verify all NFS host tests. Poll 2d XY-C1/NVRAM attempts separately. Claim L3 only when one exact SHA has Build, TRX verification and artifact upload all PASS; physical L4 remains NOT VERIFIED.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.
Every session MUST perform a handoff checkpoint before ending.
A relevant exact-head Action changing from PENDING to PASS/FAIL is checkpoint information.
If all checkpoint facts and the first action are already accurate, explicitly conclude the check with no file change and no commit.

# Cross-session execution mandate

Each logical task must be one atomic main commit: create all blobs, one complete Git tree, one commit parented by the immediately observed main SHA, then update main non-forcibly with expected-SHA compare-and-swap. Never split a multi-file work into partial commits, force-push, modify the frozen backup, or create a development branch or PR.

Before context exhaustion, finish a safe implementation slice, commit it, inspect exact-SHA tests and Actions, and leave the next GPT an accurate first action, commit SHA, test result and CI status.
