# Cross-session execution mandate

This repository is maintained continuously across ChatGPT conversations. Treat each session as the next bounded work period of the same developer. Recover once, then prioritize production-source fixes, focused regressions and exact-SHA validation.

- Work on `main` only. One logical task = one complete Git tree and one atomic main commit. Update main with non-forced expected-SHA compare-and-swap.
- Never force-push, publish partial multi-file commits, or create branches/PRs. A PENDING independent workflow does not block other work.
- Do not claim a test, firmware build, artifact or hardware check without exact evidence.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect live `main`. Before context exhaustion, finish a safe implementation slice, record the exact production-source SHA and Actions state, and leave the next concrete task for the next GPT. Record the remaining verification boundary and first concrete action for the next session. If all facts and the first action are already accurate, explicitly conclude the checkpoint with no file change and no commit; do not create a no-op commit.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; active branch: `main`.
- Parent before this MiniUPnP link fix: `77817e3df58703e79ff0f7bc3b692494a175a4b5`.
- Frozen backup: `backup/pre-plugin-overhaul-2026-11-14` at `72f4f157a084f8184b9597ca5bf334b8080e5807`. Preserve permanently; never use as a workspace.
- Other historical `work/*` refs may exist; active execution is main-only.

## Active task

Restore MiniUPnP UPnP permission enforcement while retaining the strict parser.

- The exact XY-C1 build on `77817e3df58703e79ff0f7bc3b692494a175a4b5` failed at the MiniUPnP link step. Linker diagnostics showed undefined `check_upnp_rule_against_permissions` references from both `upnpredirect.o` and `natpmp.o`.
- Root cause: a previous scripted source replacement replaced all of `upnppermissions.c`, rather than only `read_permission_line()`. It inadvertently deleted `match_permission()`, `check_upnp_rule_against_permissions()`, and optional `write_permlist()`.
- This correction restores the full translation unit from pre-parser source `408cab16ec74894f956ce952adda6aa7908ce0bc`, adds the strict parser policy header include, and swaps only the `read_permission_line()` implementation. The source checker now verifies matcher behavior, exported permission enforcement/default-accept function and optional control-writer presence.
- Current production source correction is being committed as a direct child of `77817e3df58703e79ff0f7bc3b692494a175a4b5`; exact Actions are pending after the atomic write.

## Recent production slices

- Shared PID numeric parsing commit `77817e3df58703e79ff0f7bc3b692494a175a4b5`: makes the initial and trailing `isalnum()` checks ctype-safe through unsigned-char conversion, rejects NULL numeric arguments, and adds a high-bit byte regression with static callsite checks. Its exact Actions are queued/in progress.
- MiniUPnP configuration stream commit `661b8930a58af0d74b275ef485b1fb66387f4102` rejects embedded NUL and overlong physical lines; `0b8669d156a309e3fcadbf77a2dae002fbc8b166` corrected the newline-stripped reader test expectation.
- MiniUPnP UPnP permission parser policy validates bounded ports/CIDR prefix, full tokens, numeric/dotted IPv4 fields and no-partial-publication. The parser harness/workflow on ancestor `02fc6ac32ab8d16480b32d38b75c099897d6eb0d` passed all tests and source checks in #51446285536, but the full firmware build then caught this missing-export regression.
- MiniUPnP option allocation/read/close failures discard partial options, permission rules and DSCP state. LAN IPv4 parser rejects malformed CIDR/external address tokens; NAT-PMP avoids success with an unset external address.
- PCP MAP response retains the selected external port; absent MAP deletion is idempotent; PEER lifetime-zero cannot delete; unsupported protocol/wildcard requests fail closed; already-absent IPv6 pinhole cleanup does not mask backend errors.
- WAN/IPv6: MAN teardown clears partial NVRAM snapshots; disabled IPv6 cleanup runs through startup callers; SIT endpoint routes remain until old-tunnel deletion succeeds. PPPoE/MWAN rollback, firmware-update stop errors and service restart result propagation are hardened.

## Verification boundary

- Parent `77817e3df58703e79ff0f7bc3b692494a175a4b5`: MiniUPnP config/permission focused workflow #51446285536 PASS; NVRAM transaction #51446285471 PASS; process lifecycle inventory #51446285599 PASS.
- XY-C1 build #51446285430 on the same parent FAILED at miniupnpd link due the missing `check_upnp_rule_against_permissions` export. Inspecting its log identified the exact symbol and the source replacement root cause; this commit restores all lost translation-unit functions.
- Shared PID regression workflow #51447570733, firmware validation #51447570506 and other workflows for `77817e3df58703e79ff0f7bc3b692494a175a4b5` were queued/in progress at last poll. Poll their exact SHA after this fix; older CI outcomes do not validate the new tree.
- No physical-router test is asserted.

## Exact first action for the next GPT

1. Fetch live `main`; inspect the exact-head MiniUPnP config/permission workflow and shared PID scanner regression. Verify both test harnesses and both source checkers individually; inspect logs and repair any failure.
2. Poll the exact-head XY-C1 firmware build; confirm the MiniUPnP link succeeds, then Build XY-C1, TRX verification, artifact upload and host-only validation all succeed before claiming firmware output.
3. Continue with a distinct caller-backed networking/service defect while unrelated Actions are PENDING. Do not re-audit MiniUPnP parser, PID scanner, PCP, WAN IPv6, service lifecycle or NVRAM transactions without new evidence.
4. Keep each logical source slice and its regression/checker/log/handoff in one complete Git tree and one atomic main commit. Update main with `force:false` and `expected_sha` equal to the fetched parent. Never force-push.
5. Before context exhaustion, finish a safe implementation slice, record exact source SHA and Actions state, and update `SESSION_HANDOFF.md` and `dev_log.md` only when the checkpoint materially changes. No no-op document commit.
