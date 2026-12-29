# Cross-session execution mandate

Continue autonomous development on `main`. Use one atomic main commit per logical source/test/checker slice. Recover the repository once per handoff, then execute. Before context exhaustion, finish the current safe slice and leave an accurate checkpoint. The frozen backup branch is immutable.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`.
- Live `main` at this checkpoint: `6eb4d41db5bb73dc63ad29b37880c28b3a01089e`.
- Latest production C/source commit: `5332908561765145c21e16b046a56da310aad905` (`fix(rc): guard module probe errno overflow`). All commits after this production-source change through the current main are workflow/checker/development-log/handoff-only; the compare from `5332908` to `6eb4d41` contains no firmware C or header modifications.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`. Do not move or otherwise modify it.
- Do not force-push, create a development branch/PR, or overwrite concurrent changes. Create all changed blobs and one complete Git tree before each commit, then update `main` with `force=false` and `expected_sha` equal to the immediately re-read parent.
- The earlier detect-link stale-sample repair remains in the product history. Do not reopen that closed slice without new evidence.

## Active task

- Continue the P1 RC/PID 1 startup-result propagation and service lifecycle/rollback review with distinct caller-backed findings. The current focused review of `trunk/user/rc/src/rc.c::init_router()`, the boot status aggregate, and the adjacent startup helpers did not establish a new firmware C defect. The audited path preserves first-error status through the checked NVRAM/mode gates, bridge/LAN/WAN setup, service startup, LED notification, Optware, crontab, CA preparation, and detached startup scripts. Do not repeat that same review as an endpoint.
- The prior P1 roadmap includes service lifecycle/rollback, network/wireless/router-state consistency, and privileged storage/configuration. Choose one unclosed call path at a time, inspect its real callers, and only change source when the failure is reproducible from code and can be covered by a focused regression.
- This session repaired two false-negative/obsolete checks in the Process lifecycle regression. The first normalized the TPROXY compact-prefix offset consistently; the second aligned the embedded test with the current verified `xt_TPROXY` module loader rather than the retired shell `modprobe` marker. Both changes were checker-only; no production C behavior was changed.

## Verification boundary

- Exact current-main SHA `6eb4d41db5bb73dc63ad29b37880c28b3a01089e`: all 11 push-triggered Actions completed successfully. Important results: Process inventory/lifecycle regression #52637477854 PASS; HTTPD #52637477688 PASS; 802.1x #52637477924 PASS; AI handoff docs #52637477872 PASS; workflow size guard #52637477714 PASS; all MiniUPnP checks #52637477707, #52637477745, #52637477809, #52637477815, #52637477831 and #52637477849 PASS.
- Exact validation descendant `b95424f33f8087b76a009bcb0eea1b14ebd6bf16` has the same production C/header tree as `5332908` (later changes are workflow/checker/log only). On that exact SHA:
  - RC hardware module-load preflight #52635633039 PASS.
  - XY-C1 cross-build #52635633261 PASS, including Build XY-C1, TRX verification, and artifact upload.
  - Wireless DBDC cross-build #52635633041 PASS for JCG-Q10Pro / `BOARD_MT7915_DBDC` and JCG-836PRO / `BOARD_MT7615_DBDC`, including RC/TRX verification and artifact upload for both.
- Production fix `5332908` guards `INT_MIN` before negating the module-probe status and includes load/unload regressions. Its later exact-source descendant passed the module preflight and the firmware-build matrix above.
- The source tree was not locally checked out in this session; do not claim local compilation or device testing. Physical-router L4 remains NOT VERIFIED. The GitHub Actions evidence above is the available host/cross-build validation.
- Recent workflow-only checker commits:
  - `b95424f33f8087b76a009bcb0eea1b14ebd6bf16` — added the RC module-load checker to both event path filters and rotated the root development log losslessly into `docs/dev-log/2026/12/part-094.md`.
  - `a077b8ad77e25c1d400b69e934ae400259cdc71f` — corrected the mismatched whitespace normalization in the TPROXY order assertion.
  - `6eb4d41db5bb73dc63ad29b37880c28b3a01089e` — updated the Process workflow's embedded TPROXY assertion to require `module_smart_load_verified()`, its errno capture and aggregation; exact-main Process regression is now PASS.

## Exact first action for the next GPT

1. Fetch live `main` and inspect the Actions attached to its exact head SHA. If this handoff-only commit has triggered the AI handoff documentation contract or workflow-size guard, confirm those exact-SHA results before trusting the updated record.
2. Continue a fresh P1 shutdown/lifecycle slice: inspect `trunk/user/rc/src/rc.c::shutdown_router()`, `storage_persistence_shutdown_services_verified()`, and their owning policy/tests. Trace reboot, halt, and power-off branches; verify that every required stop, LAN/WAN teardown, RWFS unmount, and safe-eject status gates MTD persistence. Add a targeted regression and make a source/test atomic commit only if a real missed failure gate is found. Do not re-audit the already-checked `init_router()` startup block.
3. For every logical change: modify source/test → run the relevant test → create one complete tree/commit → expected-SHA non-forced update → inspect Actions for that exact SHA. Pending workflows do not block independent work.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect the live repository state, exact-head Actions, validation boundaries, blockers, and the first concrete next task before ending. If all checkpoint facts and the first action are already accurate, leave the files untouched and do not create a no-op commit.

## Required execution rules

- Recover once, then execute. An audit is a means, not the default endpoint.
- One logical slice, one atomic commit. Create all blobs and one complete Git tree before the commit.
- Use non-forced expected-SHA compare-and-swap to update `main`; never create partial per-file commits, force-push, or modify the immutable backup.
- Never claim tests, Actions, firmware artifacts, or hardware validation that were not directly observed.
- Do not ask the user what to do next. Keep `SESSION_HANDOFF.md` complete and `dev_log.md` within repository guard limits.
