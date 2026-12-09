# 2026-12-08 — Session handoff: firewall boot snapshot consistency

# Cross-session execution mandate

Recover once, then continue the same authorized engineering task across conversations. Use one atomic main commit per logical slice: create all blobs, one complete tree and one commit, then update main with a non-forced expected-SHA compare-and-swap. Inspect exact-head Actions, continue independent tasks while checks are pending, and finish a safe slice before context exhaustion. Before context exhaustion, leave an accurate first action and verification record. Do not ask the user what to do next.

## Current repository state

- Product-source baseline parent before the firewall snapshot series: `b9a01db39fe81713a5926542a7c55b3845de61f3`. Latest main before this checker-only correction: `a760179beef7126d7c96739fae1513592d965a0e`.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`. It is immutable: never modify, delete, rename, merge, or use as a workspace.
- Main only. Historical `work/*-20261208` refs and closed PR #1 were inspected read-only; their unique code was superseded by later main development.
- Repository startup protocol and active handoff were recovered once this session. The former runsvdir SIGCHLD handoff task is complete and its corrected exact-head host workflow passed (details below).
- Canonical docs: `SESSION_HANDOFF.md`, `REFACTOR_ROADMAP.md`, `dev_log.md`. Preserve their single-copy/live-file rules and history archives; do not churn the near-limit roadmap.

## Completed engineering and verified results

- BusyBox runsvdir SIGCHLD wait recovery: original run #48231974810 failed only because the host-test header include used the wrong relative path. Correction `b45803649d96a6a63c6fee38c5bd6d827600534b` changed the test include/checker; exact push run #48232071769 passed all steps: GNU89/ASan/UBSan compile, ignored-SIGCHLD/wait/error tests, and production integration checker. All five source/test/checker/workflow blobs are unchanged on current main. The failed run was a test include-path error, not a production failure.
- Latest parent main `b9a01db39fe81713a5926542a7c55b3845de61f3`: all seven exact-SHA push workflows were completed successfully, including LPRng SIGCHLD, HTTPD security, MiniUPnP select/UDP/NFQUEUE, 802.1x event-loop safety and AI handoff docs.
- Recent LPRng generation-aware queue-owner checks and AdGuardHome/DNS Forwarder private process-snapshot publication fixes remain on main. Do not repeat those completed slices.
- Historical BusyBox 64-bit procfs parser and PID generation work remains recorded below; source/test/checker corrections are in main. No L3/L4 claim is transferred to a new combined source tree.
- Local repository checkout and target cross compiler are unavailable in this session; do not claim a local compile or target router result.

## Active task

### Make firewall boot prerequisites a single atomic NVRAM snapshot

- Main before this source slice: `23b13d95e15dee15b0776eb71004143ff854460d`. Original source fix: `48918d18d17832ab817d83cd00b2ca5e7a8b9480` (`fix(firewall): reuse checked boot enable snapshots`); workflow contract correction: `23b13d95e15dee15b0776eb71004143ff854460d` (`test(firewall): align boot guards with snapshot APIs`).
- The source fix added `ipt_filter_default_with_snapshot()` and `ipt_nat_default_with_snapshot()`, passing checked boot values to each table builder while preserving legacy zero-argument wrappers.
- This follow-up removes the remaining mixed-generation window: `fw_enable_x` and `wan_nat_x` now come from one `rc_wan_nvram_copy_snapshot()` transaction. Both values are copied under the same shared NVRAM lock; read/close errors invalidate the full pair and fail both startup prerequisites closed. Policy regressions cover exact legacy matching, absent/malformed strings, invalid outputs and read/transaction errors.
- Files: `trunk/user/rc/src/rc.c`, `trunk/user/rc/src/firewall_nvram_match_policy.h`, `trunk/user/rc/src/tests/firewall_nvram_match_policy.c`, `scripts/check_firewall_ip_nvram_status.py`, `.github/workflows/firewall-startup-stability.yml`, `dev_log.md`, and this handoff.
- Corrected Firewall Startup Stability Regression #48243614987 passed 27/27 steps on exact workflow SHA `23b13d95e15dee15b0776eb71004143ff854460d`; AI handoff documentation contract #48243614785 and workflow file-size guard #48243614815 also passed on that SHA.
- XY-C1 Firmware Validation #48243269768 on source SHA `48918d18d17832ab817d83cd00b2ca5e7a8b9480` passed Build XY-C1, TRX verification and artifact upload on that same SHA. The follow-up atomic-pair production source SHA `7c269174d0c0334f685eea8b6cdf0f72ebd42068` also passed its exact-source XY-C1 run #48244523991: Build XY-C1, TRX verification and artifact upload all completed successfully on that SHA. L3 is VERIFIED for the atomic-pair firewall boot snapshot source tree. Physical router L4 remains NOT VERIFIED.
- Exact-head Detect-internet #48244523959 initially failed on a stale direct stop-status assertion; its macro-aware checker passed on #48245229565. HTTPD then exposed successive stale source-contract expectations; the latest exact-head HTTPD run #48245557366 on main `a760179beef7126d7c96739fae1513592d965a0e` passed its compile/runtime policy tests and earlier source assertions, then failed at one contradictory assertion that both forbade `ipt_filter_default()` in the boot path and later required it. The current boot path correctly calls `ipt_filter_default_with_snapshot(firewall_enabled)`; this follow-up changes the stale assertion into an ordering check that the snapshot-taking call precedes firewall startup status evaluation. No production source changed. New exact-head HTTPD and AI handoff Actions must be checked after publication.

## Verification boundary

- Host tests and source contracts do not prove MIPS/uClibc runtime behavior or actual firewall packet flow.
- For any firmware source slice, require Build XY-C1, TRX verification and artifact upload to PASS on the same exact source SHA before claiming L3. Physical-router L4 remains NOT VERIFIED absent an actual router test.
- Check all push workflows for the exact final main SHA, not only the workflow most obviously related to the touched files.

## Mandatory handoff checkpoint

Every session MUST inspect the live repository state and perform an end-of-session accuracy check before context exhaustion. The checkpoint is mandatory; a document edit is conditional. Reconcile main and the frozen backup, exact-SHA workflow state, completed tests, outstanding failures, verification boundaries and the concrete first task for the next session. Update this file only when those facts or the first action materially change; do not manufacture a documentation-only commit if the checkpoint remains accurate.

## Documentation anti-churn guard

Recovery is read-only by default. Never commit merely because a GPT has taken over. If this handoff remains accurate, leave it untouched. Keep history in Git and existing archive indexes; do not create routine handoff/roadmap snapshots or duplicate records. Preserve the root dev log 20–119 entry window and rotate at 120 records by archiving the oldest 100 complete records, retaining the newest 20. Treat 384 KiB as the earlier rotation target and 512 KiB as the hard limit. Do not change the roadmap merely to restate already completed work.

## Exact first action for the next GPT

1. Refresh live `main` and the frozen backup; confirm the new main descends from this firewall boot-snapshot commit and backup remains `72f4f157a084f8184b9597ca5bf334b8080e5807`.
2. Inspect the new exact-head HTTPD Authentication/Security run and AI handoff documentation contract after the current checker-only correction. On `a760179...`, HTTPD #48245557366 failed only because one stale assertion contradicted the snapshot-aware boot call; all earlier host policy binaries and other HTTPD checks passed. Confirm the new source-contract run passes.
3. XY-C1 #48244523991 has now passed Build, TRX verification and artifact upload on exact product-source SHA `7c269174d0c0334f685eea8b6cdf0f72ebd42068`; L3 is verified for this firewall snapshot source tree. Do not rerun it merely because later checker/docs-only commits advance main.
4. Continue with a distinct source-backed P1 networking/WAN or service-lifecycle defect from the roadmap. Do not reopen the completed runsvdir SIGCHLD, LPRng queue-generation, AdGuardHome or DNS Forwarder slices. Keep physical-router L4 NOT VERIFIED.

## Previous BusyBox 64-bit procfs process-generation investigation (historical context)

- Linux 4.4 emits `/proc/PID/stat` field 22 using its unsigned 64-bit decimal formatter. BusyBox used `unsigned long` in the parser and process snapshot APIs. On 32-bit MIPS, valid start times above `ULONG_MAX` are rejected or truncated after roughly 497 days at 100 Hz, breaking generation-aware process matching and `pgrep -o/-n` ordering.
- The source slice widened the parser accumulator/output, `procps_status_t.start_time`, shared public API signatures, procps scan, pgrep selection, process-name and candidate snapshots, start-stop-daemon, kill/bootchartd/halt, timeout NOMMU re-exec, mdev, ifplugd and `ps etime` to `unsigned long long`. FAST_TOP uses the validated 64-bit field and skips it rather than re-parsing into 32-bit `unsigned long`.
- Tests cover exact `4294967297` parsing, ULLONG_MAX overflow rejection, 64-bit oldest/newest comparisons, and timeout parent-generation round-trip/overflow. Static contracts enforce the 64-bit types and API use. Do not treat this historical milestone as target validation for the current main tree.

## Previous verification evidence

- BusyBox procps source/checker corrections recorded on main; earlier handoff documented the first include/checker failures. Verify current exact main run state before making claims.
- wpa_supplicant daemon PID-file write retry #48228184409 PASS; Transmission reload status/argv identity #48225036610 PASS on `17289500e229db60ac534bd20853f8c13382a2e7`.
- Previous full lifecycle inventory #48229193834 corresponds to source base `936bdbc12401f96d15fc4a628cac2a1f07279fa4`; use only as historical context, not current-head verification.
