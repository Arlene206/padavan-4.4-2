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

LPRng READ-command source-checker repair:
- The new READ command policy test itself compiled and passed under GNU89/Werror/ASan/UBSan, and the child reaper and PID/raw-stream policy tests also passed on source SHA `1c04f74c90df4bbbefcc7d57c7e733e767acd962`.
- The LPRng workflow then failed only in `scripts/check_lprng_sigchld.py`: its newly added READ branch slice searched for a double-escaped newline marker that is not present in the source. Replace that brittle marker with the actual branch `break;` and the subsequent outer `free(para_buf);` boundary.
- Exact-head LPRng run #46223436834 failed at this checker assertion; AI docs #46223436918 passed; Process inventory #46223436787 passed; Process lifecycle regression #46223436825, NVRAM #46223436768 and XY-C1 #46223436813 were still in progress at last observation.
- After checker repair, inspect Actions for the repair commit's exact SHA. Do not reuse a parent result.

## Verification boundary

Exact-head Actions for source SHA `1c04f74c90df4bbbefcc7d57c7e733e767acd962`:
- LPRng SIGCHLD/reliability regression #46223436834: **FAIL** in the Python source checker after all three GNU89/Werror/ASan/UBSan policy executables passed; failure was the incorrectly escaped READ branch extraction delimiter.
- AI handoff documentation #46223436918: **PASS**.
- Process lifecycle inventory #46223436787: **PASS**.
- Process regression #46223436825, NVRAM transaction audit #46223436768, and XY-C1 firmware Build/TRX/artifact #46223436813: **IN_PROGRESS** at the last observation.
- Checker repair is committed on a new SHA and needs fresh exact-head LPRng, Process/inventory, NVRAM, AI-doc and XY-C1 results. No L3 firmware PASS or physical-router L4 result is claimed.

## Exact first action for the next GPT

1. Check the current source snapshot's LPRng regression, Process/inventory/NVRAM/docs and XY-C1 runs above; inspect failed job logs and fix the first causal failure atomically.
2. The older XY-C1 results #46221327252 (LPRng SIGCHLD source) and #46220546274 (Ralink 802.1X source) must be checked against their own exact SHAs; do not infer PASS from later descendant Actions.
3. Continue the repository-wide signal-safety and bounded process wait/read audit outside the already-covered LPRng/PPPD/UQMI/802.1X slices.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST perform an end-of-session accuracy checkpoint: inspect live main, exact-SHA Actions, the verification boundary, blockers and the first action for the next GPT. If every checkpoint fact and first action is already accurate, do not rewrite files or create a no-op commit.

# Cross-session execution mandate

Every logical task must land as one atomic main commit after its source and tests are complete. Create all blobs, one complete tree and one commit, then update `main` non-forced with the exact expected parent SHA. Before context exhaustion, finish a safe slice, test it, check exact-SHA Actions and leave an accurate first task. Never modify the frozen backup or ask the user what to do next.
