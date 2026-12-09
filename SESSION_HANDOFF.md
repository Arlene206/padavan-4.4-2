# 2026-12-09 — Session handoff: AdGuardHome regression trigger alignment

# Cross-session execution mandate

Recover once, then continue the same authorized engineering task across conversations. Use one atomic main commit per logical slice: create all blobs, one complete tree and one commit, then update main with a non-forced expected-SHA compare-and-swap. Inspect exact-head Actions, continue independent tasks while checks are pending, and finish a safe slice before context exhaustion. Before context exhaustion, leave an accurate first action and verification record. Do not ask the user what to do next.

## Current repository state

- Latest main before this workflow-trigger correction: `9a6144d1bbc363c8213b024e5d0fe3b1f7b7df42`. Product-source baseline parent before the firewall snapshot series: `b9a01db39fe81713a5926542a7c55b3845de61f3`.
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
- Historical BusyBox 64-bit procfs parser and PID generation work remains recorded below; source/test/checker corrections are in main. No L3/L4 claim is transferred to a new combined source tree.
- Local repository checkout and target cross compiler are unavailable in this session; do not claim a local compile or target router result.

## Active task

### Align AdGuardHome config workflow triggers with the identity fixture consumed by its checker

- On source SHA `c78c4805df8b04cafedffd2546e8564868e1a6b1`, AdGuardHome config-security run #48238984700 passed shell syntax and all shell/runtime regressions, then failed only in `scripts/check_adguardhome_config.py`: the checker requires the `AdGuardHome procfs full-scan PID-generation revalidation: PASS` marker from `trunk/user/adguardhome/tests/adguardhome_process_identity.sh`, but that identity test did not yet contain the marker at the run's SHA.
- The marker and its full-scan regression were added later; exact process-identity run #48239082981 and process-inventory run #48239083018 passed on test SHA `475e7aa5cfafea0ee016bcc540361c51c6d5b95e`. The exact XY-C1 run #48239083066 also passed Build XY-C1, TRX verification and artifact upload on that SHA; L3 is verified for the current AdGuardHome source tree. Physical-router L4 remains NOT VERIFIED.
- The config checker reads the identity-test file, but `.github/workflows/adguardhome-config-security.yml` omitted that file from both push and pull-request path filters. Therefore the later fixture correction did not rerun the config workflow. This slice adds the consumed identity-test path to both filters; it changes no production code and retains all existing assertions.
- Check the new exact-head AdGuardHome config-security run after publishing this trigger correction. Do not re-open the completed process-identity/XY checks solely because main advances.

## Verification boundary

- Host tests and source contracts do not prove MIPS/uClibc runtime behavior or actual firewall packet flow.
- For any firmware source slice, require Build XY-C1, TRX verification and artifact upload to PASS on the same exact source SHA before claiming L3. Physical-router L4 remains NOT VERIFIED absent an actual router test.
- Check all push workflows for the exact final main SHA, not only the workflow most obviously related to the touched files.

## Mandatory handoff checkpoint

Every session MUST inspect the live repository state and perform an end-of-session accuracy check before context exhaustion. The checkpoint is mandatory; a document edit is conditional. Reconcile main and the frozen backup, exact-SHA workflow state, completed tests, outstanding failures, verification boundaries and the concrete first task for the next session. Update this file only when those facts or the first action materially change; do not manufacture a documentation-only commit if the checkpoint remains accurate.

## Documentation anti-churn guard

Recovery is read-only by default. Never commit merely because a GPT has taken over. If this handoff remains accurate, leave it untouched. Keep history in Git and existing archive indexes; do not create routine handoff/roadmap snapshots or duplicate records. Preserve the root dev log 20–119 entry window and rotate at 120 records by archiving the oldest 100 complete records, retaining the newest 20. Treat 384 KiB as the earlier rotation target and 512 KiB as the hard limit. Do not change the roadmap merely to restate already completed work.

## Exact first action for the next GPT

1. Refresh live `main` and the frozen backup; confirm this workflow-trigger correction is the main descendant and backup remains `72f4f157a084f8184b9597ca5bf334b8080e5807`.
2. Inspect the exact-head AdGuardHome config-security run triggered by the added `adguardhome_process_identity.sh` path. Confirm the shell/runtime regression and the consumed-source checker both pass.
3. The AdGuardHome current source tree has exact XY-C1 #48239083066 PASS on `475e7aa5cfafea0ee016bcc540361c51c6d5b95e` (Build/TRX/artifact), and process identity/inventory Actions #48239082981/#48239083018 PASS. Do not rerun firmware solely for this checker-only commit; physical L4 stays NOT VERIFIED.
4. Continue with a distinct source-backed P1 networking/WAN or service-lifecycle defect. Do not repeat the completed runsvdir, firewall snapshot, DHCPv6 callback-generation, 6rd/SIT, ZeroTier or AdGuardHome process-identity slices without new evidence.

## Previous BusyBox 64-bit procfs process-generation investigation (historical context)

- Linux 4.4 emits `/proc/PID/stat` field 22 using its unsigned 64-bit decimal formatter. BusyBox used `unsigned long` in the parser and process snapshot APIs. On 32-bit MIPS, valid start times above `ULONG_MAX` are rejected or truncated after roughly 497 days at 100 Hz, breaking generation-aware process matching and `pgrep -o/-n` ordering.
- The source slice widened the parser accumulator/output, `procps_status_t.start_time`, shared public API signatures, procps scan, pgrep selection, process-name and candidate snapshots, start-stop-daemon, kill/bootchartd/halt, timeout NOMMU re-exec, mdev, ifplugd and `ps etime` to `unsigned long long`. FAST_TOP uses the validated 64-bit field and skips it rather than re-parsing into 32-bit `unsigned long`.
- Tests cover exact `4294967297` parsing, ULLONG_MAX overflow rejection, 64-bit oldest/newest comparisons, and timeout parent-generation round-trip/overflow. Static contracts enforce the 64-bit types and API use. Do not treat this historical milestone as target validation for the current main tree.

## Previous verification evidence

- BusyBox procps source/checker corrections recorded on main; earlier handoff documented the first include/checker failures. Verify current exact main run state before making claims.
- wpa_supplicant daemon PID-file write retry #48228184409 PASS; Transmission reload status/argv identity #48225036610 PASS on `17289500e229db60ac534bd20853f8c13382a2e7`.
- Previous full lifecycle inventory #48229193834 corresponds to source base `936bdbc12401f96d15fc4a628cac2a1f07279fa4`; use only as historical context, not current-head verification.
