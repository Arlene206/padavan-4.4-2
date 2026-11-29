# Current continuation checkpoint — 2026-11-29

This checkpoint supersedes older status statements below where their main SHA, pending CI, or first task differs. Continue directly from the live main head; do not repeat completed startup recovery or re-audit completed modules.

## Live Git state

- Repository: `Arlene206/padavan-4.4-2`; active branch: `main`.
- Current main SHA at this checkpoint: `c450b1ce03a42568af1bd54e84163a2d4148892a`.
- Frozen backup branch `backup/pre-plugin-overhaul-2026-11-14` was previously confirmed at `72f4f157a084f8184b9597ca5bf334b8080e5807`. Preserve it; do not write to it.
- This session used complete Git blobs/tree/commit and non-forced compare-and-swap updates only.

## Latest completed source slice: U2EC scheduler FIFO event writes

- Production change: `b8b4447eae27cc04c82f1cff434b690a7103fb0c`, message `fix(u2ec): validate scheduler FIFO event writes`.
- Files: `trunk/user/u2ec/src/usbsock.c`, `trunk/user/u2ec/src/u2ec_socket_io_policy.h`, `trunk/user/u2ec/src/tests/u2ec_socket_io_policy_test.c`, `scripts/check_u2ec_socket_io.py`.
- Replaced six unchecked one-byte scheduler notifications that opened `U2EC_FIFO`, called `write()` without checking the descriptor/result, then closed it. The shared wrapper now uses `O_WRONLY|O_NONBLOCK|O_NOFOLLOW`, validates the opened descriptor with `fstat()`/`S_ISFIFO`, retries interrupted one-byte writes, and reports failures. The multi-client timeout path keeps its one-second alarm retry when notification delivery fails; the other call sites now emit a diagnostic instead of silently ignoring errors.
- Host regression additions cover successful one-byte event delivery, rejection of regular files without changing their contents, rejection of symlink paths, and invalid arguments.
- The first exact-SHA workflow exposed a source-checker offset assertion that compared the start of the `if` guard with the function-call token. Checker-only correction: `c450b1ce03a42568af1bd54e84163a2d4148892a`, message `test(u2ec): assert timeout failure retry ordering`.
- Do not claim the final U2EC workflow PASS yet: the exact run status for `c450b1ce...` was not confirmed at handoff time. The next GPT must inspect Actions for that exact SHA, including both the GNU89 regression compile/run and production source-contract step. If FAIL, read the failing job log and make the smallest checker/source correction.

## Other recent reliability/security changes retained

- RT3352 iNIC startup radio sequencing: production `27cf3ea6341f0891577da31a3cbaf06b63614fb7`; follow-up contracts culminated in wireless regression #46305591133 PASS and iNIC signal lifecycle #46305591314 PASS on production SHA `4a2eed7e8b4a08ea4b1ce9aa4d60a479a22e1a6c`.
- RC libc timezone cache refresh: production `4a2eed7e8b4a08ea4b1ce9aa4d60a479a22e1a6c`; checker correction `5732cfff04ed2ced63d39e41504111f4ad3d096f`; timezone regression #46305723861 PASS.
- p910nd printer lock-file validation: production `ee06727b050d70b97b792727731ab46fdccd691c`; checker/test followups include `a8d5d52b3ccd88c9161c2ccca0d90f293595ecfb`, `cacf27b169445fc28cd3cca1bc5507e09e03b10d`, and later checker/fixture corrections.
- p910nd PID-file validation-before-truncate: production `74e7658d23c52b8a1b36cfc4e544b1776369a497`; later checker sequencing fix was committed before U2EC PID hardening. Reconfirm exact run on the latest p910nd checker head only if its status is still unclear; do not re-audit the implementation.
- U2EC FIFO path validation: production `6b3509a25d82ea31b1ef31ec5f52052ee90b9943`; checker follow-up `3930e77fe2106b8023e5947b56cfe4245b527ea2`; workflow #46307907678 PASS.
- U2EC PID-file validation-before-publish: production `dd94ca5775088f629f8cb9b71e4b1c2193d15b45`; it replaced unsafe `fopen("/var/run/u2ec.pid", "w")` with an `O_NOFOLLOW` descriptor path that validates file type, owner, link count and permissions before truncation, then writes the complete PID. Tests cover symlink/hardlink/world-writable rejection without truncating their targets and successful publication.

## Firmware validation boundary

- XY-C1 run #46309001144 was last observed on pre-U2EC-event-source SHA `dd94ca5775088f629f8cb9b71e4b1c2193d15b45`; Build XY-C1 was still in progress and TRX/artifact steps pending at the last reliable poll.
- Since the later U2EC event-write source change `b8b4447...`, that older run is not exact-HEAD firmware evidence. Check the latest XY-C1 run for `c450b1ce...` (or the current live main SHA if it has moved). Do not claim L3 until Build XY-C1, TRX verification and artifact upload all pass for the exact source SHA.
- No physical-router L4 validation is established. Do not equate host regression PASS with firmware build or hardware validation.

## Exact first actions for the next GPT

1. Read live `main` once and verify it is still `c450b1ce03a42568af1bd54e84163a2d4148892a` (or reconcile if it moved).
2. Inspect exact-SHA Actions for U2EC FIFO event-write checker fix `c450b1ce...`; inspect the job steps/log if FAIL. Also check the XY-C1 workflow for that same SHA; do not wait if it is pending.
3. Continue a distinct source-level reliability/security defect outside the already completed iNIC, timezone, p910nd lock/PID, U2EC FIFO-path/PID, and U2EC FIFO-event slices. Add a focused regression and production-source contract.
4. For each task create all blobs, one complete tree and one commit, then update `main` using `force:false` and `expected_sha`. On a rejected lease, inspect the new head before retrying.
5. At the next context boundary, refresh this checkpoint and `dev_log.md` only when facts materially change.

---

# Cross-session execution mandate

Continue the same engineering stream on `main`; resume the active task rather than repeating recovery or completed audits. One logical source/test/workflow slice is one atomic main commit. Before context exhaustion, finish the current safe slice, record exact-SHA test and Actions state, and state one concrete first action.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; default development branch: `main`.
- Current main SHA: `5732cfff04ed2ced63d39e41504111f4ad3d096f`; its parent is source commit `4a2eed7e8b4a08ea4b1ce9aa4d60a479a22e1a6c`.
- Frozen backup branch: `backup/pre-plugin-overhaul-2026-11-14` at `72f4f157a084f8184b9597ca5bf334b8080e5807`; preserve it and do not modify it.
- Bootstrap/protocol recovery and the one-time branch check were completed in this session. Do not repeat them unless a real state conflict appears.
- The earlier BusyBox libbb ancillary-data, networkmap HTTP request formatting, RAETH HW-LRO bounded handshake, LPRng lifecycle/I/O, HTTPD, and other completed slices remain recorded in `dev_log.md` / `REFACTOR_ROADMAP.md`; do not re-audit them as a substitute for new implementation.

## Active task

Two source-level reliability slices have been completed and have host regressions:

1. RT3352 iNIC startup radio-state handling. Source commit: `27cf3ea6341f0891577da31a3cbaf06b63614fb7` (`fix(wireless): apply iNIC radio state during startup`). The enabled startup path now isolates the switch port before RGMII, uses the shared checked radio transition for radio-off before `rai0` comes up, and for radio-on reapplies `RadioOn` plus checked `TxPower` while isolated before unisolation/state publication. The MII path no longer publishes MLME state before successful hardware startup; the intentionally disabled path publishes its logical state only after shutdown succeeds. The existing C policy tests exercise the shared transition; workflow/source-contract checks pin startup ordering.
2. RC timezone cache refresh. Source commit: `4a2eed7e8b4a08ea4b1ce9aa4d60a479a22e1a6c` (`fix(rc): refresh libc timezone after environment updates`). `rc_timezone_env_apply()` now performs checked `setenv("TZ", ...)` followed by `tzset()` before `setkernel_tz()` uses `localtime_r()`. A GNU89 regression switches between POSIX TZ offsets and verifies that `localtime_r()` observes each change. The caller, helper, regression and integrated process checker were updated together.
3. Test-contract follow-ups: `0f6bf4191494180e7d2e74e310e66efe5e06358f` corrected the wireless preprocessor-guard contract; `5732cfff04ed2ced63d39e41504111f4ad3d096f` updated the dedicated timezone checker for the helper-based environment update. The latter is the current main HEAD and changes no production source.

Continue with the next independent stability/security defect outside these completed slices. Pending CI is not a reason to idle; do not restart completed audits or ask the user to choose the next item.

## Verification boundary

- Current main HEAD: `5732cfff04ed2ced63d39e41504111f4ad3d096f`.
- Source/product SHA requiring firmware-level verification: `4a2eed7e8b4a08ea4b1ce9aa4d60a479a22e1a6c`.
- Wireless radio state regression #46305591133 on source SHA `4a2eed7e`: PASS.
- iNIC signal lifecycle regression #46305591314 on source SHA `4a2eed7e`: PASS.
- Process lifecycle regression #46305591451 on source SHA `4a2eed7e`: PASS, including the checked timezone policy regression.
- NVRAM transaction-boundary audit #46305591389 on source SHA `4a2eed7e`: PASS.
- RC timezone environment regression #46305723861 on current checker-fix SHA `5732cfff`: PASS. The initial run #46305591421 on `4a2eed7e` compiled and ran the GNU89/ASan/UBSan binary successfully, then failed only because `scripts/check_timezone_env.py` still expected the old direct `setenv()` call; the checker was corrected in `5732cfff`.
- XY-C1 Firmware Validation #46305591291 for source SHA `4a2eed7e`: Build XY-C1 was still `in_progress` at last inspection; TRX verification and artifact upload were pending. Do not claim L3 until Build, TRX verification and artifact upload all pass on this exact source SHA. The earlier XY-C1 PASS on `0f6bf419` predates the later timezone production-source change and is not L3 evidence for `4a2eed7e`.
- The wireless contract had earlier failures on intermediate checker SHAs; final exact-head wireless run #46305463216 on `0f6bf419` passed, and the later source SHA `4a2eed7e` also passed #46305591133. Do not reopen this unless newer evidence fails.
- No physical-router L4 validation is established.

## Exact first action for the next GPT

1. Inspect the latest jobs/steps for XY-C1 run #46305591291, which is tied to source SHA `4a2eed7e8b4a08ea4b1ce9aa4d60a479a22e1a6c`. If it has completed, confirm Build XY-C1, TRX validation and artifact upload individually. If it remains pending, continue an independent code fix instead of waiting.
2. Select the next open userland/kernel stability or security defect from the current roadmap, excluding the already completed iNIC startup, timezone refresh, RAETH HW-LRO, networkmap HTTP formatting and LPRng slices. Implement source plus a focused regression and source contract; do not stop at a plan.
3. For every write, fetch live `main` and its tree, create every changed blob, one complete Git tree and one commit, then update `main` with `force:false` and `expected_sha`. On a rejected lease, re-read the new head before retrying.
4. Check Actions against each exact source SHA. PASS continues; FAIL is diagnosed from the failing job log; PENDING permits other independent work.
5. Before context exhaustion, update this handoff and `dev_log.md` only with materially changed facts, exact SHA/run IDs, validation boundaries and one concrete next action.

## Mandatory handoff checkpoint

Every session must inspect live main, the active task, exact-head Actions, validation boundaries and this exact first action before ending. The checkpoint is mandatory; a document edit is conditional.

## Operating constraints

- Follow `AI_BOOTSTRAP_PROMPT.md` and `AI_DEVELOPMENT_PROTOCOL.md`.
- Only write to `main`; no feature branches, checkpoint branches, PRs, force push, reset/rebase/amend or partial multi-file commits.
- Use Git data APIs to create all blobs, one tree and one commit; use non-forforced compare-and-swap via `expected_sha`.
- Preserve the frozen backup branch and GPT Session Rotator.
- Separate host L1/L2, firmware L3 and physical hardware L4 evidence. Never infer one level from another.
- Recovery is read-only by default; never create a no-op documentation commit merely because a new GPT took over.
- Do not ask the user what to do next or request repeated authorization.
