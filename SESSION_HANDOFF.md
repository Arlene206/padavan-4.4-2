# Current session handoff — 2026-12-03

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; default branch `main`.
- Current source commit: `27b6610efddb914bae5bcd4eb0deb765bf8d333e` (SQM start failure propagation and partial-setup cleanup).
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; read-only and untouched.
- Main-only Git Data API writes are required: create every blob, one complete tree and one commit with the observed parent, then update `main` using `force:false` and exact `expected_sha`. No branches, PRs or force-pushes.

## Active task

Close the SQM startup status gap and complete exact-source firmware verification.

The SQM firmware rollback slice already provides read-only state inventory (RUNNING/ABSENT/UNKNOWN), idempotent inactive stop, first-error-preserving stop-all and selective rollback through the normal `start_sqm()` NVRAM gate. A source audit found that `start-sqm` previously chained `sqm_start && write_state_file ...` but unconditionally exited 0. Commit `27b6610efddb914bae5bcd4eb0deb765bf8d333e` now preserves the primary failure status, calls the shaper cleanup hook after failed start/state publication, removes partial state files, and returns success only after both stages succeed. Its new shell regression covers shaper failure, failed partial state write, cleanup-error status preservation and success.

Exact push Actions for `27b6610efddb914bae5bcd4eb0deb765bf8d333e`:
- Process inventory and lifecycle fail-closed regression #47079256194: PASS. This includes both SQM state/stop and new SQM start rollback shell regressions, the C snapshot/rollback policy regression and firmware notification source checks.
- Process lifecycle inventory #47079256359: PASS.
- GitHub Actions Workflow File Size Guard #47079256286: PASS.
- MiniUPnP UDP receive #47079256290, descriptor bounds #47079256294, NFQUEUE framing #47079256306, and 802.1x event-loop signal/descriptor #47079256390: PASS.
- AI handoff documentation contract #47079256334: FAIL because this checkpoint rewrite omitted the validator-required exact sentence `The checkpoint is mandatory; a document edit is conditional.` and standard section headings. This document correction restores the contract; its new exact-SHA run must be checked.
- XY-C1 Firmware Validation #47079256254: PENDING at last inspection; host checks had passed and target Build `XY-C1` was still running. TRX verification and artifact upload were pending. No L3 claim yet.

## Verification boundary

- L1: source and test logic reviewed; prototype shell regression executed with mocked SQM helpers in the session container.
- L2: exact-head Process lifecycle and other listed host Actions are PASS for `27b6610efddb914bae5bcd4eb0deb765bf8d333e`; AI handoff validator requires the document repair above.
- L3: only PASS after target Build, TRX verification and artifact upload all succeed on one exact production-source SHA. Pending is not PASS.
- L4: physical router flash/boot and hardware validation are NOT VERIFIED.

## Exact first action for the next GPT

1. Fetch live `main` and frozen backup refs. Inspect Actions for the document-repair commit and confirm the AI handoff contract passes.
2. Re-check XY-C1 run #47079256254 and its job logs. Confirm Build, TRX verification and artifact upload on the exact `27b6610efddb914bae5bcd4eb0deb765bf8d333e` production source; otherwise diagnose and fix its actual failure.
3. If XY-C1 passes, resume the unresolved Shadowsocks tunnel audit. Current UI `trunk/user/www/n56u_ribbon_fixed/Shadowsocks.asp` contains no `ss-tunnel_enable`, `ss-tunnel_remote`, `ss-tunnel_local_port` or tunnel UI, while `services.c` still calls `/usr/bin/ss-tunnel.sh` and the current package's scripts directory lacks that file. A historical script existed in `cc82d0ae9c0353e551e1e71623a977652b25d59a` but used legacy binaries/NVRAM; do not restore it blindly. Check old UI history, current startup callers, binary compatibility and exact process ownership before changing code.
4. Continue with small atomic main commits, add regression tests and inspect exact SHA Actions. Keep the backup untouched.

# Cross-session execution mandate

Before context exhaustion, finish each safe source/test slice in one atomic main commit per logical task, inspect exact-SHA Actions, and perform the mandatory end-of-session accuracy checkpoint. Do not ask the user what to do next or claim tests, firmware verification or hardware validation without evidence.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.

Before handing work to another GPT:
1. Re-read live `main` and frozen backup refs and record the exact SHAs.
2. Inspect Actions for the exact current commit. Mark PASS, FAIL and PENDING separately; a host-only run is not a firmware build.
3. Finish a safe source/test slice; inspect failing logs and fix root causes before claiming completion.
4. Keep the active task, first action, CI evidence and verification boundary accurate. Update `dev_log.md` for meaningful source/test work.
5. Do not make no-op documentation commits when checkpoint facts and first action are already accurate.
6. Never claim L3 or physical-router L4 without exact evidence.
7. Use one atomic Git tree and commit per logical slice, followed by a non-forced compare-and-swap update of `main`.
