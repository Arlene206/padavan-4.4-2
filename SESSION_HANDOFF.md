# Cross-session execution mandate

This repository is maintained continuously across ChatGPT conversations. Treat each session as the next bounded work period of the same developer. Recover once, then prioritize production-source fixes, focused regressions and exact-SHA validation.

- Work on `main` only. One logical task = one complete Git tree and one atomic main commit. Update main with non-forced expected-SHA compare-and-swap.
- Never force-push, publish partial multi-file commits, or create branches/PRs. A PENDING independent workflow does not block other work.
- Do not claim a test, firmware build, artifact or hardware check without exact evidence.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect live `main`. Before context exhaustion, finish a safe implementation slice, record the exact production-source SHA and Actions state, and leave the next concrete task for the next GPT. Record the remaining verification boundary and first concrete action for the next session. If all facts and the first action are already accurate, explicitly conclude the checkpoint with no file change and no commit; do not create a no-op commit.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; active branch: `main`.
- Parent before this checker correction: `32b9e3ec17d9ae14d01ec732180c63c0bbb86ffb`.
- Frozen backup: `backup/pre-plugin-overhaul-2026-11-14` at `72f4f157a084f8184b9597ca5bf334b8080e5807`. Preserve permanently; never use as a workspace.
- Other historical `work/*` refs may exist; execution is main-only.

## Active task

Restore MiniUPnP UPnP permission enforcement while retaining the strict parser, and validate the correction.

- XY-C1 build on parent `77817e3df58703e79ff0f7bc3b692494a175a4b5` exposed undefined references to `check_upnp_rule_against_permissions`. The prior patch had replaced all of `upnppermissions.c` and dropped the matcher, enforcement entry point and optional `write_permlist()`.
- Commit `32b9e3ec17d9ae14d01ec732180c63c0bbb86ffb` restored the complete original translation unit and replaced only `read_permission_line()` with the strict parser wrapper. It also extended the static checker to retain matcher, enforcement and control-writer symbols.
- Exact options workflow #51447770803 on `32b9...`: config line compile/run/source checks and permission parser compile/run all PASS; final source checker failed because the new code used undefined Python helper `require()`. This commit replaces those calls with the checker's actual assertion style. No full exact-head PASS yet.
- PID ctype safety commit `77817e3df58703e79ff0f7bc3b692494a175a4b5` exact shared-procps regression #51447570733 PASS, including GNU89/ASan/UBSan test plus production source checker.

## Completed recent production slices

- MiniUPnP config line reader `661b8930a58af0d74b275ef485b1fb66387f4102` rejects embedded NUL and overlong physical lines; `0b8669d156a309e3fcadbf77a2dae002fbc8b166` corrected the newline-stripped regression expectation.
- MiniUPnP UPnP permission policy uses bounded numeric ports/CIDR, full token validation, numeric/dotted IPv4 syntax and no-partial-publication. Its isolated GNU89 ASan/UBSan runtime passed, but the XY-C1 link caught missing sibling functions now restored.
- MiniUPnP options allocation/read/close failure handling discards partial state. LAN IPv4 parser rejects malformed CIDR/external-address tokens; NAT-PMP avoids success with unset external address.
- PCP MAP response preserves selected external port; absent MAP deletion is idempotent; PEER lifetime-zero cannot delete; unsupported protocol/wildcard requests fail closed; absent IPv6 pinhole cleanup does not mask backend errors.
- WAN/IPv6: MAN teardown clears partial NVRAM snapshots; disabled IPv6 cleanup runs through startup callers; SIT endpoint routes remain until old-tunnel deletion succeeds. PPPoE/MWAN rollback, firmware-update stop errors and service result propagation are hardened.

## Verification boundary

- Exact parent `02fc6ac32ab8d16480b32d38b75c099897d6eb0d`: MiniUPnP options/parser workflow #51446285536 PASS; NVRAM audit #51446285471 PASS; process lifecycle inventory #51446285599 PASS.
- XY-C1 build #51446285430 on `02fc...` FAILED at MiniUPnP link with missing `check_upnp_rule_against_permissions`, fixed in `32b9...`.
- Exact `32b9...` options workflow #51447770803 failed only in the final checker due undefined `require`; all preceding test/compiler steps passed. This checker-only correction is awaiting new exact-head validation.
- XY-C1 firmware #51447771024 on `32b9...` was in dependency/setup phase at last poll. Its result does not transfer to the checker-fix SHA.
- No physical-router test is asserted.

## Exact first action for the next GPT

1. Fetch live `main` and poll its exact-head MiniUPnP options workflow. Confirm the permission checker now passes and verifies the restored link exports.
2. Poll exact-head XY-C1 build and confirm `check_upnp_rule_against_permissions` resolves at the link stage, then confirm Build XY-C1, TRX verification, artifact upload and host-only validation. Inspect failure logs if any step fails.
3. Poll the unrelated regression suite runs on that same SHA; repair any failed regression before treating it as green.
4. Continue with a distinct caller-backed networking/service defect while unrelated Actions are PENDING. Do not repeat MiniUPnP parser, PID ctype, PCP, WAN IPv6, service lifecycle or NVRAM audits without new evidence.
5. Keep each source slice plus regressions/checker/log/handoff in one complete Git tree and one atomic main commit; move main with `force:false` and fetched `expected_sha`. Never force-push. Update this handoff before context exhaustion; no no-op commits.
