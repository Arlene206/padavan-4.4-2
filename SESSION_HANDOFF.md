# Active session handoff — Padavan userland stability

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; branch: `main`.
- Parent source snapshot SHA at this checkpoint: `3c6ee1cfd70a4711fd4145b287179f8aaa62df81` (CI repair commit); this follow-up adds a raw parallel-printer device path correction.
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

Raw-print parallel-device path:
- `check_par_usb_prn()` selects the parallel path when the detected parport status is nonzero.
- The raw-print worker's parallel branch incorrectly opened the relative path `dev/lp0`; it now opens the actual absolute device node `/dev/lp0`.
- The LPRng source-contract checker enforces both `/dev/usb/lp0` and `/dev/lp0` and rejects the relative path.
- Exact-head LPRng policy/source, Process regression/inventory, NVRAM, AI docs and XY-C1 checks are required for this source SHA. Continue the outstanding signal/wait lifecycle task only after validating its source markers against live code; items marked NOT CONFIRMED below are not completed claims.

## Verification boundary

Exact-head Actions attached to the current source snapshot:
- AI handoff documentation contract #46222813265: **completed/success** (`3c6ee1cfd70a`)
- LPRng SIGCHLD reaper regression #46222813280: **completed/success** (`3c6ee1cfd70a`)
- Process inventory and lifecycle fail-closed regression #46222813268: **completed/success** (`3c6ee1cfd70a`)

Prior known verification:
- UQMI/libubox reaper source `e83e2155d9a07a090d229b3c2b136ef29da6a525`: USB WDM/NDIS #46218657303, Process inventory #46218657159, NVRAM #46218657172, XY-C1 #46218657178 Build/TRX/artifact PASS; AI docs #46218797319 PASS.
- PPPD passprompt source `e816f8b7ebf495dcb9e8fd7349d5c9df5c7974c5`: Process #46219613882, inventory #46219613947, NVRAM #46219613901, XY-C1 #46219613874 Build/TRX/artifact PASS.
- PPPD synchronous wait source `02c8215e8c169bb205af29c94bf0af1239ee4937`: XY-C1 #46220138827 PASS; Process regression #46220138816 exposed a checker selector issue corrected in a later commit.
- Ralink 802.1X source `6aacfe983a20d076fa8b8b7bac1efa067d57dd66`: Process #46220546273, inventory #46220546278, NVRAM #46220546272, AI docs #46220546264 PASS.
- XY-C1 Firmware Validation #46221327252: **completed/success** (`a17d8c1abc4d`)
- XY-C1 Firmware Validation #46220546274: **completed/success** (`6aacfe983a20`)
- No physical-router L4 verification is claimed.

## Exact first action for the next GPT

1. Check the current source snapshot's LPRng regression, Process/inventory/NVRAM/docs and XY-C1 runs above; inspect failed job logs and fix the first causal failure atomically.
2. The older XY-C1 results #46221327252 (LPRng SIGCHLD source) and #46220546274 (Ralink 802.1X source) must be checked against their own exact SHAs; do not infer PASS from later descendant Actions.
3. Continue the repository-wide signal-safety and bounded process wait/read audit outside the already-covered LPRng/PPPD/UQMI/802.1X slices.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST perform an end-of-session accuracy checkpoint: inspect live main, exact-SHA Actions, the verification boundary, blockers and the first action for the next GPT. If every checkpoint fact and first action is already accurate, do not rewrite files or create a no-op commit.

# Cross-session execution mandate

Every logical task must land as one atomic main commit after its source and tests are complete. Create all blobs, one complete tree and one commit, then update `main` non-forced with the exact expected parent SHA. Before context exhaustion, finish a safe slice, test it, check exact-SHA Actions and leave an accurate first task. Never modify the frozen backup or ask the user what to do next.
