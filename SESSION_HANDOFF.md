# Session handoff — 2026-12-26

## Cross-session execution mandate

Continue as the same autonomous developer across conversations. Recover live repository state once, read this handoff, then implement the next concrete issue rather than repeating broad audits. For each logical slice: inspect source, callers and tests; fix a confirmed defect; add a focused regression; perform the narrowest useful validation; create all changed blobs and one complete Git tree; create one atomic main commit; and update `main` with `expected_sha` and `force=false`. Pending Actions do not block independent work. Do not force-push, create/use development branches or PRs, create partial multi-file commits, or claim unobserved test results.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; authorized development branch: `main`.
- Current main SHA: `5c7df88ed9edf6993fcb71202ef11fa17fbb69e6`. Latest product-source baseline: `c05aa2326aaaba408bf0c5d3dcd43e838874b406`. The commit after that (`5c7df88`) changes only the PID 1 workflow's source-contract assertion to match the new helper.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`. Never modify, delete, rename, recreate, push to, or develop from it.
- Legacy PR #1 is closed and unmerged. Its CA trust-store bootstrap work is already present on main; do not duplicate it.
- No local checkout, local clean-tree state, local compile/build or physical-router test is claimed. This session used GitHub Git Database objects and compare-and-swap updates.
- Preserve Linux 4.4 / MIPS / uClibc and BusyBox ash compatibility. No newer libc or shell assumptions.

## Active task

### Detached update-worker rollback diagnostics — source fix committed

- Confirmed gap: `trunk/user/rc/src/rc.c::start_detached_script()` already called `rc_detached_exec_start_report_cleanup()` and reported the primary launch error separately from incomplete rollback/SIGCHLD recovery. Four Shadowsocks update workers in `trunk/user/rc/src/services.c` instead called the wrapper `rc_detached_exec_start(argv, NULL)`, which discarded the secondary `cleanup_status_out`.
- Product commit `c05aa2326aaaba408bf0c5d3dcd43e838874b406` adds the APP_SHADOWSOCKS-only helper `start_detached_ss_worker()`. It captures both launch and cleanup status, preserves primary-error precedence, logs cleanup/SIGCHLD recovery failure separately, and preserves errno across logging. `update_chnroute()`, `update_gfwlist()`, `update_dlink()` and `reset_dlink()` now use this helper.
- The same commit adds `check_shadowsocks_detached_worker_rollback_diagnostics()` to `scripts/check_optional_app_start_status.py`; the checker validates the cleanup-status call, first-error selection, diagnostics, errno restoration and all four caller routes. The existing process-lifecycle regression runs this checker.
- Production-source scan of all non-test C files under `trunk/user/rc/src` found the detached-exec header/use only in `rc.c` and `services.c`. The RC caller already reported cleanup status; the four Shadowsocks callers have been corrected. Do not repeat that full scan unless a new caller is added.
- The c05 PID 1 notification workflow failed because its inline source contract still required the old direct wrapper call. Workflow-only commit `5c7df88ed9edf6993fcb71202ef11fa17fbb69e6` changes that assertion to require `start_detached_ss_worker(argv[0], argv)`; the exact new PID 1 run passes. This was a stale test contract, not a runtime failure.

### Detached exec rollback race regression — test fix committed

- Test-only commit `988b7afff884cd546e3ad1e3808386645a032ae1` makes failed-launch wait expectations race-safe. When the child has already reported setup/exec failure, rollback may win with SIGKILL or the child may naturally exit 127 first. The helper accepts exactly those two safe outcomes; successful-launch tests remain strict.
- The session-creation failure case additionally verifies the rollback callback targets the exact child with SIGKILL. No production behavior changed in this commit.

### XUPnPD / UDPXY duplicate listener guard — earlier source slice complete

- Product source commit `8f88084bcece71129047ddd78a4d9437ea569e1d` added server-side rejection of equal enabled XUPnPD and UDPXY HTTP ports, returning `EADDRINUSE` before publishing the staged UDPXY URL. Disabled legacy ports remain accepted; invalid ranges retain `ERANGE`.
- Checker fix `82f8df3b825818e19e399805552c369c1a610cef` repaired a stale source-branch delimiter; `a03b6d34a87011e1377cb638fcfde8873645b38b` made the C helper source matcher whitespace-insensitive while retaining guard-before-publication checks. WAN-route regression run `51909457810` passed the new GNU89 port-policy test and XUPnPD source checker. Do not reopen this slice absent new evidence.

## Relevant source history

- `c05aa2326aaaba408bf0c5d3dcd43e838874b406` — report secondary detached-worker cleanup/SIGCHLD recovery failures from the four Shadowsocks update launchers; add source regression.
- `5c7df88ed9edf6993fcb71202ef11fa17fbb69e6` — align the PID 1 workflow source assertion with the detached-worker helper.
- `988b7afff884cd546e3ad1e3808386645a032ae1` — accept only exit 127 or SIGKILL in failed detached-worker rollback tests.
- `a03b6d34a87011e1377cb638fcfde8873645b38b`, `82f8df3b825818e19e399805552c369c1a610cef`, `8f88084bcece71129047ddd78a4d9437ea569e1d` — XUPnPD listener collision implementation and checker corrections.
- Earlier detached-exec fixes `2a9fe87a440c35ea3ea40af2e26430ea82514292`, `2216b58bc000c0ca294402bdcfd722564d36857c`, `99bd51b4844c1c55b6eb96f9e5ac3d315a1f1c78`, `3443d6b7a4dc687b34ab57a5f9f82e289626b5b3` and `239177c88e1f1b97d0fa791c47a09a8e40ce5284` established cleanup-status reporting, first-secondary-error retention and handshake/fork primary-error precedence.
- The earlier `init_router_result_policy.h` / `init.c` / `rc.c` result-precedence review found no new caller-backed defect. Do not repeat it without changed evidence.

## Verification boundary

- On exact SHA `c05aa2326aaaba408bf0c5d3dcd43e838874b406`, 39 of 41 push workflows completed PASS. Key gates passed: process lifecycle `51910314128`, process inventory `51910314056`, NVRAM transaction audit `51910314167`, Shadowsocks lifecycle `51910314080`, USB storage `51910314142`, and the majority of other lifecycle/security workflows.
- The one c05 failure was PID 1 notification queue `51910314077`, failing only its stale source assertion at `update_chnroute` after all preceding C and policy tests passed. The contract was corrected in `5c7df88`; exact child PID 1 run `51910646973` passed.
- On exact SHA `5c7df88ed9edf6993fcb71202ef11fa17fbb69e6`, all four triggered workflows passed: workflow-size guard `51910646937`, AI handoff docs `51910646913`, PID 1 notification queue `51910646973`, and HTTPD authentication/security `51910647013`.
- c05 XY-C1 firmware run `51910314431` is still IN_PROGRESS at the `Build XY-C1` step (step 56 on the cross-build job) at this checkpoint. Do not claim L3 until Build, TRX verification and artifact upload all complete PASS on that same source SHA. If only skipped, that is not L3.
- On test-only SHA `988b7afff884cd546e3ad1e3808386645a032ae1`, process lifecycle `51909929009`, PID 1 queue `51909928979`, AP/router mode `51909928958`, HTTPD `51909929023`, process inventory `51909929054` and NVRAM audit `51909928960` passed. XY-C1 `51909928964` completed successfully with Build, TRX verification and artifact upload SKIPPED; it is not an L3 firmware result.
- Exact actions validate only their associated SHA. Physical-router L4 remains NOT VERIFIED; no router boot, wireless, IPTV or hardware shutdown behavior is claimed.

## Exact first action for the next GPT

1. Fetch live `main` and inspect c05 XY-C1 run `51910314431` (head SHA `c05aa2326aaaba408bf0c5d3dcd43e838874b406`). Verify the individual Build XY-C1, TRX verification and artifact-upload step conclusions. If a real failure occurred, inspect its logs and fix the cause. If still PENDING, continue an independent source task; do not wait idly.
2. Continue the next bounded P1 caller review at `trunk/user/rc/src/services.c::stop_services()` (around line 4959) and `stop_services_lan_wan()`, with callers in `trunk/user/rc/src/rc.c` firmware-update teardown (around line 3401) and power-down (around line 4716). Trace which shutdown groups are intentionally covered by `stop_services(0)` versus `stop_services(use_halt)`, and check whether the aggregate status and first errno remain fail-closed. Implement only a concrete caller-backed defect with a focused GNU89 regression.
3. Keep the frozen backup untouched, work only on main, and use one complete tree/one atomic commit per logical slice.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.

Before context exhaustion, refresh this handoff when source baseline, exact Actions evidence, validation boundary, or the first action changes materially. Before handing off, re-fetch live main and its parent/tree. Record the engineering/source baseline separately from checker-only commits; record exact push statuses and the first concrete next action. If all handoff facts remain accurate, leave this file unchanged and make no no-op commit.
