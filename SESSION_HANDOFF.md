## 2026-12-29 continuation checkpoint — watchdog NTP errno propagation

## Current repository state

- Production baseline `a5a1481b923a222265fd33bd75d41432bfb7491e` fixed PID 1 `init_router()` errno capture/normalization/restoration around `start_lan()`; `8272ca206995dc591e3319eb2b550a023accbb43` repaired the LAN bridge checker to use its native `assert` convention; `e7faa7ff5c30d560a4215e27bf3577a1690a14b1` consolidated overlapping roadmap rules under the unchanged 128 KiB limit; `f3907fe806ced60a2698852c76495f4d95e685b9` restored the mandatory handoff checkpoint contract.
- Exact-head Actions for F390 all completed PASS: AI handoff docs #52476196317, MiniUPnP options parser #52476196407, select bounds #52476196413, SSDP M-SEARCH header bounds #52476196388, NFQUEUE SSDP framing #52476196352, 802.1x event loop #52476196320, UDP framing #52476196312, and network/lease input safety #52476196387.
- Newly confirmed defect: `refresh_ntp()` in `trunk/user/rc/src/watchdog.c` logs and returns transaction-begin, server-snapshot, server-configuration and failed-stop errors without restoring the operation errno. It is also the direct `ntpc_syncnow_main()` implementation. The active commit restores the exact status after diagnostics, normalizes stop failure errno from the lifecycle helper, and protects the final `eval()` errno from its log call.
- `scripts/check_watchdog_ntp_lifecycle.py` now asserts the source-order contract for all error paths. The existing `.github/workflows/watchdog-signal-stability.yml` already path-filters both files and runs this checker plus GNU89 ASan/UBSan watchdog/NTP/service lifecycle tests.
- Frozen archive branch `backup/pre-plugin-overhaul-2026-11-14` remains immutable at `72f4f157a084f8184b9597ca5bf334b8080e5807`; never modify or delete it. Do not develop on auxiliary `work/*` refs.

## Active task

Validate watchdog NTP errno propagation on its exact commit SHA. Inspect the watchdog signal/lifecycle workflow and checker, repair any failures, and verify the runtime NTP/service lifecycle sanitizer regressions. Continue another separately confirmed P1 source slice while unrelated Actions are pending.

## Verification boundary

- F390 exact-head Actions all PASS as listed above. The NTP refresh fix is a new source/test change; its exact-head workflow result is not transferable from F390.
- The earlier LAN bridge caller fix has its dedicated checker corrected on `8272ca2`; do not infer unrelated CI status from that SHA. The firmware L3 threshold still requires same-SHA Build, TRX verification and artifact upload PASS. Physical-router L4 remains NOT VERIFIED.

## Exact first action for the next GPT

Fetch live `main`, inspect the exact-SHA watchdog signal/lifecycle run for the NTP refresh change, and repair any failing source-contract or sanitizer test. Poll other outstanding workflows without waiting; continue a distinct caller-backed P1 defect once this slice is clean. Startup recovery has already been completed once; do not repeat it or touch the frozen backup branch.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect the live repository state and exact-head Actions before ending. Record material changes to CI conclusions, the engineering baseline, active task, validation boundary and exact first action. If all checkpoint facts and the first action are already accurate, explicitly conclude the check with no file change and no commit.

# Cross-session execution mandate

One logical task, one atomic main commit: use Git data APIs to create all blobs, one tree and one commit, then update `main` with non-forced compare-and-swap against the expected parent SHA. Before context exhaustion, finish the safe source/test slice, inspect its exact-SHA Actions, and update this handoff when material facts change. Never force-push or expose partial multi-file commits. Do not ask the user what to do next.
