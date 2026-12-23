# Cross-session execution mandate

This repository is maintained continuously across ChatGPT conversations. Treat each session as the next bounded work period of the same developer. Recover once, then prioritize production-source fixes, focused regressions and exact-SHA validation.

- Work on `main` only. One logical task = one complete Git tree and one atomic main commit. Update main with non-forced expected-SHA compare-and-swap.
- Never force-push, publish partial multi-file commits, or create branches/PRs. A PENDING independent workflow does not block other work.
- Do not claim a test, firmware build, artifact or hardware check without exact evidence.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect live `main`. Before context exhaustion, finish a safe implementation slice, record the exact production-source SHA and Actions state, and leave the next concrete task for the next GPT. Record the remaining verification boundary and first concrete action for the next session. If all facts and the first action are already accurate, explicitly conclude the checkpoint with no file change and no commit; do not create a no-op commit.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; active branch: `main`.
- Parent immediately before the current shared PID parser slice: `02fc6ac32ab8d16480b32d38b75c099897d6eb0d`.
- Frozen backup: `backup/pre-plugin-overhaul-2026-11-14` at `72f4f157a084f8184b9597ca5bf334b8080e5807`. Preserve permanently; never use as a workspace.
- Other historical `work/*` refs may exist; active execution is main-only.

## Active task

Harden legacy PID numeric conversion in `trunk/user/shared/src/pids.c`.

- `bb_strtou()` and `bb_strtoull()` passed potentially negative signed-char values directly to `isalnum()` when checking the initial argument byte. `handle_errors()` did the same with the trailing byte returned by `strtoul()` / `strtoull()`. This is undefined behavior for high-bit bytes.
- The wrappers dereferenced `arg[0]` without checking a NULL pointer. The correction uses a shared `pids_scan_numeric_char_is_alnum()` policy helper that casts to unsigned char and rejects a NULL argument via the pre-existing `ERANGE` error path.
- The existing `tests/pids_scan_policy.c` adds high-bit, ASCII, punctuation and NUL coverage. `scripts/check_shared_pids_procps_scan.py` asserts all three production callsites use the helper and no raw ctype call remains.
- Existing `shared-pids-procps-scan.yml` already includes these source/test/checker paths in both push and pull_request filters. Exact-head validation is pending for this slice.

## Recently completed production slices

- MiniUPnP configuration stream: `661b8930a58af0d74b275ef485b1fb66387f4102` rejects embedded NUL and overlong physical lines; `0b8669d156a309e3fcadbf77a2dae002fbc8b166` corrected the newline-stripped reader test expectation.
- MiniUPnP UPnP permission parser: `78d13d6839db899b266f13f329337db40eb45cf7` plus follow-up CI/test fixes through current parent `02fc6ac32ab8d16480b32d38b75c099897d6eb0d`. Config parser, permission parser GNU89 ASan/UBSan tests and source/caller check all passed on exact parent in workflow #51446285536.
- MiniUPnP allocation/read/close failures discard partial options, permission rules and DSCP state. LAN IPv4 parser rejects invalid CIDR and malformed external address tokens; NAT-PMP avoids success with an unset external address.
- PCP MAP response retains the selected external port; absent MAP deletion is idempotent; PEER lifetime-zero cannot delete; unsupported protocol/wildcard requests fail closed; absent IPv6 pinhole cleanup does not mask backend errors.
- WAN/IPv6: MAN teardown clears partial NVRAM snapshots; disabled IPv6 cleanup runs through startup callers; SIT endpoint routes are preserved until old tunnel deletion succeeds. PPPoE/MWAN cleanup and launch rollback fail closed; firmware-update stop failures and multiple service restart status paths propagate.

## Verification boundary at handoff

- Exact parent `02fc6ac32ab8d16480b32d38b75c099897d6eb0d`: MiniUPnP config/permission workflow #51446285536 PASS (all eight compile/run/source-check steps); NVRAM transaction #51446285471 PASS; process lifecycle inventory #51446285599 PASS.
- XY-C1 firmware workflow #51446285430 is on exact parent `02fc6ac32ab8d16480b32d38b75c099897d6eb0d`. At last poll the Cross-build XY-C1 job was still executing `Build XY-C1`; all earlier compile/regression/source prechecks had passed. TRX output verification, artifact upload and host-only report were pending. Re-fetch job state before reporting or attributing a build result.
- The current shared PID numeric-parser patch is not committed yet in this checkpoint text; after commit, run #51446285430 status remains an ancestor result and does not validate the new source SHA.
- No physical-router test is asserted.

## Exact first action for the next GPT

1. Fetch live `main` and inspect the exact-head `shared-pids-procps-scan.yml` run. Confirm GNU89/ASan/UBSan runtime, the added high-bit test and production source checker; repair any failure with its job log.
2. Poll XY-C1 firmware #51446285430 to completion. Only claim firmware success after Build XY-C1, TRX verification, artifact upload and host-only validation all succeed on its exact parent SHA.
3. Continue with a distinct caller-backed network/service defect while unrelated Actions are PENDING. Do not repeat the completed MiniUPnP parser, PCP, WAN IPv6, service lifecycle, NVRAM transaction, or process inventory audits without new evidence.
4. Keep each logical source slice and its regression/checker/log/handoff integration in one complete Git tree and one atomic main commit. Update main with `force:false` and `expected_sha` equal to the fetched parent. Never force-push.
5. Before context exhaustion, complete a safe implementation slice, record exact source SHA and Actions state, and update this handoff plus `dev_log.md` only when the checkpoint materially changes. No no-op document commit.
