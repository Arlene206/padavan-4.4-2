# Current handoff — 2026-12-01

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; parent main before the current LAN authentication credential-read slice: `1595ec5eca0e2253c52d58e6e766d146c4a865d2`.
- Frozen backup branch `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; read-only and untouched.
- Startup recovery and handoff contract recovery are complete. Continue on main with atomic commits; no branches, PRs or force pushes.
- Current parent commit bounded shared `waitfor()` descriptors before `FD_SET`; exact-head Process inventory #46566913278 and AI handoff #46566912969 both passed. XY-C1 #46566913067 was still in progress at last poll.

## Active task

- **Bound LAN authentication private-password-file read interruptions:** `lanauth_read_private_password_file()` previously retried `read()` on EINTR without a limit. Continuous signals could cause an indefinite startup spin.
- This slice adds an eight-retry consecutive EINTR limit; a successful read resets the counter. Exhaustion preserves EINTR, follows the existing verified-inode consume path and clears the password buffer.
- Added a read fault-injection seam and two regressions: transient interruption succeeds on the second call; persistent interruption stops after exactly nine calls, returns EINTR, clears all password bytes and consumes the opened one-shot credential file.
- Updated the Process lifecycle workflow contract to require the bounded retry, test seam and both regression cases. Existing workflow test command uses GNU89, Werror, ASan and UBSan; existing push/PR path filters already include `trunk/user/lanauth/src/**`.

## Verification boundary

- No local checkout/build is available in this connector session; no local C run or full firmware build is claimed.
- Parent exact-head Process inventory #46566913278: PASS; AI handoff docs #46566912969: PASS; XY-C1 #46566913067: IN_PROGRESS at the previous poll. The XY build has production changes from the parent `waitfor()` source commit, so require cross-build, Build XY-C1, TRX verification and artifact upload to complete successfully before claiming L3.
- New LAN authentication host regression, source contract, AI handoff and XY-C1 require exact-head results for this source SHA. No physical-router L4 validation is claimed.
- Prior completed work remains closed absent new failing evidence: FRP rollback preflight (#46563667442 PASS); QMI USB credential write/unlink host tests (#46565042381 PASS) and QMI production Build/TRX/artifact on `d3fe7ab511acbb804008e22d7a40f1d52d773211` (artifact #15447673291); NVRAM migration audit #46566913007 PASS; VSFTPD pin-before-open #46566453258 PASS.

## Exact first action for the next GPT

1. Refresh live main and inspect exact-head Process lifecycle regression, AI handoff documentation and XY-C1 Actions for the LAN-auth read retry commit. The Process workflow must compile/run both new injected EINTR cases under GNU89/Werror/ASan/UBSan and pass the embedded source contract.
2. Require XY-C1 Build, TRX verification and artifact upload on the exact production source SHA before recording L3. If parent XY-C1 #46566913067 has finished, record its exact result separately; do not transfer its status to this descendant SHA.
3. If any check fails, inspect that run's exact job log and repair the concrete failure. If pending, continue a separate userland stability/security fix rather than waiting.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect live repository state, source/test/build baseline, exact-head Actions, unresolved blockers, validation boundary and exact first action. Relevant exact-head Actions changing from PENDING to PASS/FAIL are checkpoint information. If all checkpoint facts and the next action are already accurate, explicitly conclude the check with no file change and no commit.

## Operating constraints

- For each logical change: source change, regression, required validation, then one atomic Git tree/commit parented to refreshed main; update with force:false and expected_sha.
- Multi-file changes must share one complete Git tree and commit; never publish per-file intermediate commits.
- Preserve security, architecture, compatibility and required tests. Never infer PASS from PENDING or skipped work.

# Cross-session execution mandate

Continue implementation across GPT conversations. For each logical change, create all blobs, one complete Git tree and one atomic main commit parented to live main; update main with a non-forced compare-and-swap. Before context exhaustion, finish a safe slice, verify exact-SHA Actions and leave the next GPT a precise first action. Do not ask the user what to do next.
