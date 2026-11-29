# Active session handoff — Padavan userland stability

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; branch: `main`.
- Latest source commit SHA at this checkpoint: `1c04f74c90df4bbbefcc7d57c7e733e767acd962` (ASUS MFP READ parameter bounds); this follow-up repairs its source-contract checker.
- Frozen backup branch: `backup/pre-plugin-overhaul-2026-11-14` at `72f4f157a084f8184b9597ca5bf334b8080e5807`; do not modify.
- Startup protocol and root recovery were completed earlier in this conversation; do not repeat the audit.
- Exact source markers checked:
- sigchldSignalOnly: present
- sigactionInstall: NOT CONFIRMED
- sigchldSetupOrder: NOT CONFIRMED
- oneSecondWake: present
- nonblockingGrace: NOT CONFIRMED
- releasePidGuard: NOT CONFIRMED
- pgpBoundedWait: NOT CONFIRMED
- policyHasExactWait: NOT CONFIRMED

## Active task

LPRng printer-open failure detection:
- The `NET_CMD_ID_OPEN` worker opens `/dev/usb/lp0` or `/dev/lp0`, but its error branch tested `fdPRN == 0`. POSIX `open()` reports failure with `-1`, so a missing/permission-denied printer device could be treated as successfully opened after `ioctl(-1, ...)` failed and the local status value remained zero.
- Changed the descriptor sentinel to `-1` and the failure check to `fdPRN < 0`. Descriptor 0 remains a valid successful open.
- The source checker extracts the actual `NET_CMD_ID_OPEN` case and requires the negative-descriptor check while rejecting the old zero comparison.
- Parent SHA `de775e77814724bc87714ea8b4cae1952405b883`: LPRng #46223590828 PASS and AI docs #46223590830 PASS. This runtime change needs fresh exact-head LPRng, Process/inventory, NVRAM, AI and XY-C1 validation.

## Verification boundary

- Source SHA `1c04f74c90df4bbbefcc7d57c7e733e767acd962`: child-reaper, PID/raw-stream I/O and READ-length policy executables all passed GNU89/Werror/ASan/UBSan; Python source checker failed only because its READ branch extraction delimiter was double-escaped. AI docs #46223436918, Process inventory #46223436787 and Process regression #46223436825 PASS. NVRAM #46223436768 and XY-C1 #46223436813 were IN_PROGRESS at last observation.
- Checker-only repair SHA `de775e77814724bc87714ea8b4cae1952405b883`: LPRng #46223590828 PASS and AI docs #46223590830 PASS.
- The printer-open descriptor fix is committed on a new runtime SHA; inspect its exact-head LPRng, Process/inventory, NVRAM, AI and XY-C1 checks. No L3 firmware PASS or physical-router L4 result is claimed.

## Exact first action for the next GPT

1. Check the current source snapshot's LPRng regression, Process/inventory/NVRAM/docs and XY-C1 runs above; inspect failed job logs and fix the first causal failure atomically.
2. The older XY-C1 results #46221327252 (LPRng SIGCHLD source) and #46220546274 (Ralink 802.1X source) must be checked against their own exact SHAs; do not infer PASS from later descendant Actions.
3. Continue the repository-wide signal-safety and bounded process wait/read audit outside the already-covered LPRng/PPPD/UQMI/802.1X slices.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST perform an end-of-session accuracy checkpoint: inspect live main, exact-SHA Actions, the verification boundary, blockers and the first action for the next GPT. If every checkpoint fact and first action is already accurate, do not rewrite files or create a no-op commit.

# Cross-session execution mandate

Every logical task must land as one atomic main commit after its source and tests are complete. Create all blobs, one complete tree and one commit, then update `main` non-forced with the exact expected parent SHA. Before context exhaustion, finish a safe slice, test it, check exact-SHA Actions and leave an accurate first task. Never modify the frozen backup or ask the user what to do next.
