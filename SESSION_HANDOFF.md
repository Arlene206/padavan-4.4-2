# Current continuation checkpoint — 2026-11-29

This checkpoint supersedes older active-task and validation statements below. Continue directly from live `main`; startup recovery has already been completed in the preceding session and must not be repeated.

## Live Git state

- Repository: `Arlene206/padavan-4.4-2`; active branch: `main`.
- Parent main SHA for the current engineering slice: `b751693e5a8d0c968907dfa9198211637af13d86`. The resulting source commit is THIS COMMIT; fetch live `main` for its final SHA.
- Frozen backup branch `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`. Preserve it and never write to it.
- All task files below were prepared as one complete Git tree/commit; main is updated with `force:false` and `expected_sha`.

## Current engineering slice: bound MTK TRGMII training

- Source: `trunk/linux-4.4.x/drivers/net/ethernet/raeth/ra_switch.c`.
- Both `trgmii_calibration_7623()` and `trgmii_calibration_7530()` had outer RX-clock training loops whose only completion condition was training flags or the magic readback value `0x68`. Neither loop had an explicit attempt limit, so a non-converging PHY/switch state could stall Ethernet initialization indefinitely.
- This commit introduces a shared 32-iteration budget, fails the corresponding initialization path with `-ETIMEDOUT` on exhaustion, and logs a distinct calibration-timeout diagnostic. Normal convergence and the existing MDIO error paths remain unchanged.
- Regression coverage: `trunk/linux-4.4.x/drivers/net/ethernet/raeth/tests/raeth_trgmii_calibration_policy.c`; source-contract checker: `scripts/check_raeth_trgmii_calibration.py`; dedicated GNU89/Werror ASan/UBSan Actions workflow: `.github/workflows/raeth-trgmii-calibration.yml`.
- Exact-head TRGMII regression and XY-C1 firmware validation must be checked after this commit lands. Do not claim PASS until the corresponding exact `head_sha` run completes. The XY-C1 workflow already watches `ra_switch.c`; Build, TRX verification and artifact upload all need PASS on one exact source SHA before L3 can be claimed.
- No physical-router L4 validation is established.

## Recently completed source slices — preserve, do not re-audit

- U2EC scheduler FIFO notifications: production `b8b4447eae27cc04c82f1cff434b690a7103fb0c`; checker fix `c450b1ce03a42568af1bd54e84163a2d4148892a`; exact U2EC run #46309875512 PASS on `c450b1ce`.
- RT3352 iNIC startup radio sequencing: production `27cf3ea6341f0891577da31a3cbaf06b63614fb7`; wireless regression #46305591133 and iNIC signal lifecycle #46305591314 PASS on `4a2eed7e8b4a08ea4b1ce9aa4d60a479a22e1a6c`.
- RC libc timezone cache refresh: production `4a2eed7e8b4a08ea4b1ce9aa4d60a479a22e1a6c`; timezone regression #46305723861 PASS.
- U2EC FIFO path validation: #46307907678 PASS. U2EC PID-file validation-before-publish and p910nd lock/PID validation are complete prior slices; do not repeat their implementation reviews without new failure evidence.

## Exact first action for the next session

1. Fetch live `main`, then inspect the RAETH TRGMII workflow and XY-C1 firmware run filtered by that exact `head_sha`.
2. If TRGMII fails, inspect the failing job log and make the smallest safe correction in one atomic commit. If pending, continue another independent source-level reliability/security fix rather than waiting.
3. For XY-C1, inspect Build, TRX and artifact steps; do not claim L3 unless all pass for the same source SHA.
4. Continue with a distinct kernel/userland reliability defect, not the finished iNIC, timezone, p910nd lock/PID, or U2EC FIFO slices.

---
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
