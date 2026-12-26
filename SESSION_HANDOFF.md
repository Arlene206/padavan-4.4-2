# Session handoff — 2026-12-25

## Cross-session execution mandate

Continue as the same autonomous developer across conversations. Recover live repository state once, read this handoff, then implement the next concrete issue rather than repeating broad audits. For each logical slice: inspect source, callers and tests; fix a confirmed defect; add a focused regression; perform the narrowest useful validation; create all changed blobs and one complete Git tree; create one atomic main commit; and update `main` with `expected_sha` and `force=false`. Pending Actions do not block independent work. Do not force-push, create/use development branches or PRs, create partial multi-file commits, or claim unobserved test results.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`. All development belongs on `main`.
- Product-source commit for the current XUPnPD/UDPXY listener-conflict fix: `8f88084bcece71129047ddd78a4d9437ea569e1d`. It adds server-side duplicate enabled-port rejection in `start_xupnpd_locked()` and GNU89 policy coverage. Checker-only follow-up `82f8df3b825818e19e399805552c369c1a610cef` fixes a double-escaped source-branch delimiter. Earlier baseline `239177c88e1f1b97d0fa791c47a09a8e40ce5284` preserves fork failure as primary over SIGCHLD-mask recovery errors; the detached-worker regression race was fixed in test-only commit `7964d674e5fa0de5c2555e329364a203cc368d84`. Fetch live `main` before every write.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`. Never modify, delete, rename, recreate, push, or develop from it.
- Legacy PR #1 is closed and unmerged. Its CA trust-store bootstrap change is already present on main, with checked CA bundle preparation, regression test `copyscripts_ca_status.sh`, and workflow integration. Do not duplicate-port it.
- No local checkout, local clean-tree state or local build is claimed. This session uses GitHub Git Database objects and non-forced compare-and-swap ref updates.
- Preserve Linux 4.4 / MIPS / uClibc firmware and BusyBox ash compatibility; avoid newer libc and shell assumptions.

## Active task

### Server-side XUPnPD / UDPXY HTTP port-collision rejection

- The IPTV web UI (trunk/user/www/n56u_ribbon_fixed/Advanced_IPTV_Content.asp, validForm()) rejects equal xupnpd_enable_x and udpxy_enable_x values whenever both are enabled. Both values configure HTTP listeners, so this is a real listener-conflict constraint rather than only a presentation rule.
- start_xupnpd_locked() in trunk/user/rc/src/net.c already validates XUPnPD's own xport, but while generating cfg.udpxy_url it only range-checked the UDPXY port. NVRAM changed outside the UI could bypass the UI rule and configure two HTTP listeners on the same port.
- The current source slice adds iptv_proxy_enabled_ports_distinct_status(), accepting equal values only when both are in the historical disabled range (0..1023), rejecting duplicate active ports with EADDRINUSE, and preserving ERANGE for invalid ports. XUPnPD applies the check before writing the staged Lua URL; failure follows existing config-preparation cleanup and prevents daemon launch.
- Added GNU89 policy regressions for duplicate active ports, distinct active ports, disabled/active pairs, legacy disabled values and invalid ranges. scripts/check_xupnpd_startup.py now checks the source guard ordering and required test coverage.
- This source slice is committed atomically with the policy, tests, checker, log and handoff. Fetch exact live main and inspect its process-lifecycle-regression push run; no local compile or router test is claimed.

### Completed detached worker launch and rollback

- `2a9fe87a440c35ea3ea40af2e26430ea82514292` introduced a separate cleanup-status result for failed rollback of a detached worker; it preserves the original exec/handshake failure and lets the RC caller log incomplete rollback.
- `2216b58bc000c0ca294402bdcfd722564d36857c` and `99bd51b4844c1c55b6eb96f9e5ac3d315a1f1c78` fixed secondary cleanup ordering so the earliest failed stop/mask-recovery action is retained.
- `3443d6b7a4dc687b34ab57a5f9f82e289626b5b3` resolved the pipe/exec handshake result before parent SIGCHLD-mask restoration. This prevents a later mask-restore error from masking an earlier complete child error frame (for example, `execvp()` failure) or malformed frame. Its GNU89 regression covers EOF, child errors, malformed frames, read failures and first-error precedence.
- `239177c88e1f1b97d0fa791c47a09a8e40ce5284` fixed the analogous fork-failure ordering: if `fork()` fails and later SIGCHLD-mask restoration also fails, preserve the saved fork errno as primary; report the first secondary recovery error and still attempt fallback unblock. The regression and process source contract cover primary and secondary ordering.
- Process-lifecycle run `51906734084` on `491cdb53cf5beabe17deae3a47995522d85b8b3` and notification-queue run `51907295689` on `b905a1c...` exposed opposite outcomes in the truncated-frame child wait. The fake reader drains the failed-exec pipe before rollback, so the child can exit 127 or be killed with SIGKILL. Test-only commit `7964d674e5fa0de5c2555e329364a203cc368d84` accepts exactly those two outcomes.

### Checker status

- `0ad1e3d6f00159e1148e312adb378cc5f640c2e3` initially tried to correct compact PID 1 diagnostic searches but introduced underscores into the searched token. Exact mdev `51906433054` and notification queue `51906433197` failed with `ValueError: substring not found`. The token was then corrected in `aad714a3bff7dab45a95c8ab842082216c4409d3` to the true whitespace-free form `optionalstartupscript%scouldnotbelaunched(status=%d)`; exact mdev `51906549125` and notification queue `51906549095` both PASS.
- The stale raw-source assertion in `scripts/check_process_lifecycle_integration.py` was corrected in `491cdb53cf5beabe17deae3a47995522d85b8b3` to match `rc.c::start_detached_script()`'s `rollback cleanup or SIGCHLD recovery incomplete (status=%d)` diagnostic. That exact process-lifecycle run `51906734084` reached the detached-worker test step and failed on the test's incorrect expected child termination status, as recorded above; the source-contract checker was not reached.
- `aad714a` exact results: mdev `51906549125` PASS, notification queue `51906549095` PASS, AI docs `51906549150` PASS, AliyunDrive `51906549093` PASS, and 802.1x `51906549103` PASS. Process-lifecycle `51906549081` was CANCELLED when superseded; do not count it as a pass.
- On exact SHA `7964d674e5fa0de5c2555e329364a203cc368d84`, process inventory/lifecycle run `51907529506` PASS (152 steps), PID1 notification queue run `51907529488` PASS, AI handoff docs run `51907529658` PASS, process inventory run `51907529524` PASS, and NVRAM transaction audit run `51907529535` PASS. The XY-C1 run `51907529526` succeeded but firmware Build/TRX/artifact steps were skipped because this test-only commit did not change firmware production inputs; it is not an L3 firmware result.

## Relevant source history

- `e2fcadca83fddf76cfe4b8e97d488a1d65316815` — compare all captured process identity fields, including `argv2_hash`, during service lifecycle identity checks; add a PID-file generation replacement regression requiring UNKNOWN/EAGAIN and zero signals.
- `c8b277db7ff0e60bca2aaf2f6f957df5e28c3f04` — retain bounded, path-validated firewall staged-hook cleanup failures; fail closed on unresolved cleanup paths before another rebuild.
- `a1fb10f553fdda0969d4595c4b4d97f2ba636fa7` — roll back partial FRP launcher failures.
- `2a9fe87a440c35ea3ea40af2e26430ea82514292`, `2216b58bc000c0ca294402bdcfd722564d36857c`, `99bd51b4844c1c55b6eb96f9e5ac3d315a1f1c78`, `3443d6b7a4dc687b34ab57a5f9f82e289626b5b3` — detached-worker rollback reporting, first-secondary-error retention and child-handshake primary-error precedence.
- `0ad1e3d6f00159e1148e312adb378cc5f640c2e3` / `aad714a3bff7dab45a95c8ab842082216c4409d3` — attempt and correction of compact PID 1 launch-diagnostic source contracts.

The firewall staged-hook cleanup registry is intentionally bounded (eight validated `/home/root/` paths), deduplicates entries, retains failed paths, and marks overflow/invalid tracking as untracked. Firewall rebuild must retry retained paths and fail closed if any path remains or cannot be tracked. Do not downgrade it to a best-effort unlink or clear failed path state.

## Verification boundary

- Earlier exact Actions on `e2fcadca83fddf76cfe4b8e97d488a1d65316815` completed PASS for Service lifecycle ESRCH `51900350391`, Process inventory/lifecycle `51900350297`, inventory job `51900350324`, AP/router mode `51900350360`, HTTPD `51900350307`, Crond `51900350293`, NVRAM transaction audit `51900350280`, Inadyn `51900350273`, and watchdog signal `51900350278`. Those results are exact to that SHA, not proof for later source changes.
- Exact XY-C1 run `51906283525` for product-source SHA `3443d6b7a4dc687b34ab57a5f9f82e289626b5b3` completed Build XY-C1, TRX verification and artifact upload successfully. This confirms L3 only for that exact source SHA; no later firmware build is claimed.
- On `aad714a`, mdev `51906549125` PASS, notification queue `51906549095` PASS, AI handoff docs `51906549150` PASS, AliyunDrive `51906549093` PASS, and 802.1x `51906549103` PASS; Process-lifecycle `51906549081` CANCELLED.
- On `491cdb`, process-lifecycle `51906734084` FAIL at detached worker test after first 125 steps PASS. On `b905a1c`, notification-queue `51907295689` also FAIL at the detached worker test; test-only commit `7964d67` made the assertion race-tolerant. AI handoff docs `51906733955` initially FAIL due to missing mandatory checkpoint wording, corrected on `48a7c4e`; exact docs runs `51906961873`, `51907295661`, and `51907529658` PASS. Service lifecycle ESRCH `51906733967`, LLTD `51906733986`, HTTPD `51906733951`, 802.1x `51906734006`, and completed MiniUPnP runs `51906733920`, `51906733942`, `51906733899`, `51906733977`, `51906733999`, `51906734028` PASS. On `7964d67`, process inventory/lifecycle `51907529506`, notification queue `51907529488`, AI docs `51907529658`, process inventory `51907529524`, and NVRAM audit `51907529535` PASS.
- No local compile/build or physical router test was performed. Host Actions do not establish hardware behavior; no physical-router/L4 validation is claimed.

## Exact first action for the next GPT

1. Fetch the live `main` SHA and inspect the exact `wan-route-status` push run triggered by the workflow/test wiring change. Confirm XUPnPD storage tests, the new GNU89 IPTV-port test, and `check_xupnpd_startup.py` all pass; repair the first causal failure if not. Source fix: `8f88084bcece71129047ddd78a4d9437ea569e1d`; checker fix: `82f8df3b825818e19e399805552c369c1a610cef`. The first WAN run `51908994560` failed at the stale checker delimiter, not the product policy regression.
2. Check the remaining exact-head Actions fanout; treat pending/cancelled runs accurately and do not claim a new L3 firmware result unless Build, TRX verification and artifact upload all pass for the same SHA.
3. Resume the next bounded P1 source task: inspect `trunk/user/rc/src/init_router_result_policy.h`, `trunk/user/rc/src/init.c`, their result aggregation callers and tests. Trace concrete result precedence and rollback behavior; implement only a caller-backed defect with a focused GNU89 regression. Do not repeat completed WDS/APCLI/DBDC lifecycle review or detached-exec fixes.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.

Before context exhaustion, refresh this handoff when source baseline, exact Actions evidence, or the first action changes materially. Before handing off, re-fetch live main and its parent/tree. Record the engineering/source baseline separately from checker-only commits; record exact push statuses and the first concrete next action. If all handoff facts remain accurate, leave this file unchanged and make no no-op commit.
