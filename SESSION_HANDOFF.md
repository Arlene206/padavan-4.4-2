# 2026-12-09 — Session handoff: AdGuardHome regression trigger alignment

# Cross-session execution mandate

Recover once, then continue the same authorized engineering task across conversations. Use one atomic main commit per logical slice: create all blobs, one complete tree and one commit, then update main with a non-forced expected-SHA compare-and-swap. Inspect exact-head Actions, continue independent tasks while checks are pending, and finish a safe slice before context exhaustion. Before context exhaustion, leave an accurate first action and verification record. Do not ask the user what to do next.

## Current repository state

- Latest main before this socket-error preservation slice: `e36891f2297dd5a3ef9224fbd1f5868d64a7532b`. Frozen backup remains `72f4f157a084f8184b9597ca5bf334b8080e5807`.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`. It is immutable: never modify, delete, rename, merge, or use as a workspace.
- Main only. Historical `work/*-20261208` refs and closed PR #1 were inspected read-only; their unique code was superseded by later main development.
- Repository startup protocol and active handoff were recovered once this session. The former runsvdir SIGCHLD handoff task is complete and its corrected exact-head host workflow passed (details below).
- Canonical docs: `SESSION_HANDOFF.md`, `REFACTOR_ROADMAP.md`, `dev_log.md`. Preserve their single-copy/live-file rules and history archives; do not churn the near-limit roadmap.

## Completed engineering and verified results

- BusyBox runsvdir SIGCHLD wait recovery: original run #48231974810 failed only because the host-test header include used the wrong relative path. Correction `b45803649d96a6a63c6fee38c5bd6d827600534b` changed the test include/checker; exact push run #48232071769 passed all steps: GNU89/ASan/UBSan compile, ignored-SIGCHLD/wait/error tests, and production integration checker. All five source/test/checker/workflow blobs are unchanged on current main. The failed run was a test include-path error, not a production failure.
- Latest parent main `b9a01db39fe81713a5926542a7c55b3845de61f3`: all seven exact-SHA push workflows were completed successfully, including LPRng SIGCHLD, HTTPD security, MiniUPnP select/UDP/NFQUEUE, 802.1x event-loop safety and AI handoff docs.
- Recent LPRng generation-aware queue-owner checks and AdGuardHome/DNS Forwarder private process-snapshot publication fixes remain on main. Do not repeat those completed slices.
- Firewall boot enable-state snapshot source SHA `7c269174d0c0334f685eea8b6cdf0f72ebd42068` is L3-verified by XY-C1 #48244523991 (Build/TRX/artifact PASS). Checker-only HTTPD fixes `aa887bb696f25d10be60862b09b8b8ac854656f0` and `9a6144d1bbc363c8213b024e5d0fe3b1f7b7df42` culminated in all seven exact-head runs on `9a6144d...` passing, including HTTPD #48247025178, AI handoff #48247025176 and workflow-size guard #48247025244. No production source changed in those checker corrections. Physical-router L4 remains NOT VERIFIED.
- WAN 6rd/SIT source chain has later exact runs on `08f2d49f7b953457385ef7ef835126270e415097`: WAN route #48004769801, 6rd multiple-relay #48004769853 and XY-C1 #48004769967 all PASS. ZeroTier process identity source/test chain likewise passed ZeroTier lifecycle #48212427927, Process inventory #48212427745 and XY-C1 #48212427818 on `971f1bb29299cb84ac5cc177a0846ed5e6a4f3a1`.
- The AdGuardHome config workflow-trigger correction `e36891f2297dd5a3ef9224fbd1f5868d64a7532b` has all eight exact-head push Actions PASS: config security #48247746573, HTTPD #48247746568, 802.1x #48247746619, MiniUPnP NFQUEUE #48247746476, UDP #48247746637, select #48247746627, AI handoff #48247746608 and workflow-size guard #48247746522. No production source changed in that correction.
- Historical BusyBox 64-bit procfs parser and PID generation work remains recorded below; source/test/checker corrections are in main. No L3/L4 claim is transferred to a new combined source tree.
- Local repository checkout and target cross compiler are unavailable in this session; do not claim a local compile or target router result.

## Active task

### Preserve detect_internet probe failures across socket cleanup

- Source review found that `di_connect_to_host()` restores the explicit `FD_SETSIZE` validation error after closing an out-of-range socket, but its common `done_exit` path called `close(fd)` and returned without preserving the primary error from `fcntl`, `connect`, `select` timeout/interruption, or `getsockopt(SO_ERROR)`. A failing `close()` can replace the operation's `errno`, making the function expose the wrong failure reason.
- Add a host-testable error-selection policy and GNU89 regression coverage for preserving `ECONNREFUSED` across a simulated cleanup error, deterministic `EIO` fallback, and a clean success result. Wire the same policy into the production cleanup path and extend the workflow source contract to enforce save → close → restore ordering. Probe success/failure classification is unchanged.
- Check the exact-head detect-internet regression, every other push Action, and XY-C1 Build/TRX/artifact. Do not claim L3 unless all three firmware stages pass on this exact source SHA; physical-router L4 remains NOT VERIFIED.

## Verification boundary

- Host tests and source contracts do not prove MIPS/uClibc runtime behavior or actual firewall packet flow.
- For any firmware source slice, require Build XY-C1, TRX verification and artifact upload to PASS on the same exact source SHA before claiming L3. Physical-router L4 remains NOT VERIFIED absent an actual router test.
- Check all push workflows for the exact final main SHA, not only the workflow most obviously related to the touched files.

## Mandatory handoff checkpoint

Every session MUST inspect the live repository state and perform an end-of-session accuracy check before context exhaustion. The checkpoint is mandatory; a document edit is conditional. Reconcile main and the frozen backup, exact-SHA workflow state, completed tests, outstanding failures, verification boundaries and the concrete first task for the next session. Update this file only when those facts or the first action materially change; do not manufacture a documentation-only commit if the checkpoint remains accurate.

## Documentation anti-churn guard

Recovery is read-only by default. Never commit merely because a GPT has taken over. If this handoff remains accurate, leave it untouched. Keep history in Git and existing archive indexes; do not create routine handoff/roadmap snapshots or duplicate records. Preserve the root dev log 20–119 entry window and rotate at 120 records by archiving the oldest 100 complete records, retaining the newest 20. Treat 384 KiB as the earlier rotation target and 512 KiB as the hard limit. Do not change the roadmap merely to restate already completed work.

## Exact first action for the next GPT

1. Refresh live `main` and the frozen backup; verify the socket-error preservation commit is main's descendant and the backup remains `72f4f157a084f8184b9597ca5bf334b8080e5807`.
2. Inspect the exact-head detect-internet signal/host-policy regression and all other push Actions. The new GNU89 test must pass with AddressSanitizer/UndefinedBehaviorSanitizer, and the source contract must verify save → close → restore ordering.
3. Inspect exact-head XY-C1 Build, TRX verification and artifact upload. L3 belongs only to the same source SHA with all stages passing; physical L4 remains NOT VERIFIED.
4. Continue a distinct source-backed P1/P2 networking or service-lifecycle issue. Do not reopen the completed AdGuardHome trigger, firewall snapshot, DHCPv6 callback generation, 6rd/SIT, ZeroTier, process inventory or procps slices without new evidence.

## Previous BusyBox 64-bit procfs process-generation investigation (historical context)

- Linux 4.4 emits `/proc/PID/stat` field 22 using its unsigned 64-bit decimal formatter. BusyBox used `unsigned long` in the parser and process snapshot APIs. On 32-bit MIPS, valid start times above `ULONG_MAX` are rejected or truncated after roughly 497 days at 100 Hz, breaking generation-aware process matching and `pgrep -o/-n` ordering.
- The source slice widened the parser accumulator/output, `procps_status_t.start_time`, shared public API signatures, procps scan, pgrep selection, process-name and candidate snapshots, start-stop-daemon, kill/bootchartd/halt, timeout NOMMU re-exec, mdev, ifplugd and `ps etime` to `unsigned long long`. FAST_TOP uses the validated 64-bit field and skips it rather than re-parsing into 32-bit `unsigned long`.
- Tests cover exact `4294967297` parsing, ULLONG_MAX overflow rejection, 64-bit oldest/newest comparisons, and timeout parent-generation round-trip/overflow. Static contracts enforce the 64-bit types and API use. Do not treat this historical milestone as target validation for the current main tree.

## Previous verification evidence

- BusyBox procps source/checker corrections recorded on main; earlier handoff documented the first include/checker failures. Verify current exact main run state before making claims.
- wpa_supplicant daemon PID-file write retry #48228184409 PASS; Transmission reload status/argv identity #48225036610 PASS on `17289500e229db60ac534bd20853f8c13382a2e7`.
- Previous full lifecycle inventory #48229193834 corresponds to source base `936bdbc12401f96d15fc4a628cac2a1f07279fa4`; use only as historical context, not current-head verification.
