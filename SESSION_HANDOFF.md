# Active session handoff — Padavan userland stability

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; branch: `main`.
- Parent source snapshot SHA at this checkpoint: `cdde8f662b1ca702956a13209a2670209a582515` (parallel raw-printer path fix); this follow-up validates untrusted READ command parameters.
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

LPRng ASUS MFP READ command bounds:
- The command header contains `ParaLength`; READ must provide exactly two parameter bytes. The old handler dereferenced `para_buf[1]` and `para_buf[0]` without validating the length, so zero-byte or one-byte requests could crash the worker.
- Linux defines the protocol `BYTE` as signed `char`; the old high-byte shift could misdecode valid lengths when bit 7 was set.
- The new `lpd_decode_read_length()` validates pointers and exact parameter length before reading, decodes little-endian bytes unsigned, and bounds the ioctl result before terminating the response buffer.
- Regression covers NULL, zero/one/three-byte parameter lengths and values 128, 32767, 32768 and 65535. LPRng CI compiles it under GNU89/Werror/ASan/UBSan; the source contract checks guard-before-access.

## Verification boundary

Parent source SHA `cdde8f662b1ca702956a13209a2670209a582515`: LPRng #46223068076 PASS; Process regression #46223068074 PASS; Process inventory #46223068110 PASS; AI docs #46223068119 PASS. NVRAM #46223068025 and XY-C1 #46223068042 were IN_PROGRESS at last observation. The READ-command guard/test are committed on a new source SHA and need fresh exact-head verification.


## Exact first action for the next GPT

1. Check the current source snapshot's LPRng regression, Process/inventory/NVRAM/docs and XY-C1 runs above; inspect failed job logs and fix the first causal failure atomically.
2. The older XY-C1 results #46221327252 (LPRng SIGCHLD source) and #46220546274 (Ralink 802.1X source) must be checked against their own exact SHAs; do not infer PASS from later descendant Actions.
3. Continue the repository-wide signal-safety and bounded process wait/read audit outside the already-covered LPRng/PPPD/UQMI/802.1X slices.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST perform an end-of-session accuracy checkpoint: inspect live main, exact-SHA Actions, the verification boundary, blockers and the first action for the next GPT. If every checkpoint fact and first action is already accurate, do not rewrite files or create a no-op commit.

# Cross-session execution mandate

Every logical task must land as one atomic main commit after its source and tests are complete. Create all blobs, one complete tree and one commit, then update `main` non-forced with the exact expected parent SHA. Before context exhaustion, finish a safe slice, test it, check exact-SHA Actions and leave an accurate first task. Never modify the frozen backup or ask the user what to do next.
