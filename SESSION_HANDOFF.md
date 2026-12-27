# Cross-session execution mandate

Recover once, then execute. Before context exhaustion, finish the current safe slice and update this handoff with the source baseline, exact-SHA test evidence, and the next concrete task. Each logical task uses one atomic main commit: create all changed blobs and one complete Git tree before creating the commit, then advance `main` with a non-forced compare-and-swap using the expected SHA. Do not create development branches or PRs, and never alter the immutable backup.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`.
- Parent main SHA for the current PID 1 source slice: `cba1078178dac38ba3261d00c4e97bd06b52abbb`.
- Production source under review: `trunk/user/rc/src/init.c` (parent blob `427c0f2c4b33ebadac2c9b83afe510e36631eadd`).
- Immutable backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; read-only.
- PR #1 remains closed/unmerged. No complete local checkout is available.

## Active task

Fix PID 1 startup being incorrectly blocked when SIGCHLD handler installation fails, while retaining bounded reaping fallback:

- `init_signals()` installs SIGCHLD separately and reports its status through `sigchld_handler_status`.
- `pid1_signal_reap_polling_required()` explicitly enables permanent bounded main-loop polling when installation fails; `pid1_signal_console_shell_async_allowed()` permits child supervision under that fallback.
- The defect was merging `*sigchld_handler_status` into `first_status`. The caller merges `init_signals()`'s return into `signal_status`, and `signal_status==0` is a required gate before `init_router()`; thus an unavailable SIGCHLD handler disabled router services even though polling fallback was active.
- This slice removes only that reaper-status merge, documents the recoverable fallback, strengthens the PID 1 source checker to prove SIGCHLD failure does not enter the required router-init gate, and extends the policy regression to test fallback-enabled child supervision. Required SIGUSR1/SIGALRM, shutdown/fatal and SIGPIPE setup failures remain required.

## Recent validation / independent main updates

- `5d2db47393516e4a64267ac75c286acdf6963720`: VPN lifecycle #52146218840 PASS and AI handoff docs #52146218825 PASS.
- `24ebf6ef0c0895e92d2165e7cbf729d1bc36556e`: added AP/router-mode fail-closed preflight before MiniUPnP process scan. Firewall Startup #52146435235 PASS; VPN lifecycle #52146435206 PASS; HTTPD #52146435196 PASS; WAN route #52146435198 PASS. MiniUPnP daemon lifecycle #52146435188 failed only its stale checker assertion `int mode_status not in guarded_firewall_restart`; its five earlier policy/runtime steps passed.
- `caf75941edfd36ab6f053942c3d326f967dae5a0`: removed those obsolete checker assertions.
- `cba1078178dac38ba3261d00c4e97bd06b52abbb`: logs unreadable AP/router mode before attempting UPnP containment. Its MiniUPnP daemon lifecycle #52146738699, Process inventory #52146738675 and XY-C1 #52146738723 were queued at last check; other relevant runs were also queued.

## Exact first action for the next GPT

1. Fetch live `main`, then query exact push Actions for the just-created PID 1 commit. Check PID 1 notification queue and HTTPD/security source-check runs first; inspect every failed job log.
2. Reconcile MiniUPnP daemon lifecycle #52146738699, Process inventory #52146738675 and XY-C1 #52146738723 on `cba1078...`; also resolve pending runs from `caf7594...`. Continue other independent work rather than waiting.
3. Continue the roadmap's P1 RC/PID 1 startup-result and service-lifecycle queue with a distinct caller-backed defect; do not reopen resolved firewall/UPnP slices without new evidence.
4. Use source/test → one atomic commit → exact-SHA push Actions. Pending is not PASS; no local checkout/build/test claim.

## Verification boundary

- This slice changes PID 1 production source, its policy regression and the exact-source checker; Actions for the resulting SHA are the validation source.
- No local host test, ASan, MIPS/uClibc build, TRX, firmware L3 or hardware L4 result is claimed.

## Mandatory handoff checkpoint

Every session MUST inspect live repository state before ending and record the active task, source baseline, exact-SHA Actions states and exact first action. A relevant exact-head Action changing from PENDING to PASS/FAIL is checkpoint information. The checkpoint is mandatory; a document edit is conditional. If these facts and the exact first action remain accurate, leave the handoff untouched and do not create a no-op commit.
