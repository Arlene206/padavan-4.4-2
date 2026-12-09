# 2026-12-09 — Session handoff: PoPToP manager failure cleanup

# Cross-session execution mandate

Recover once, then continue the same authorized engineering task across conversations. Use one atomic main commit per logical slice: create all blobs, one complete tree and one commit, then update main with a non-forced expected-SHA compare-and-swap. Inspect exact-head Actions, continue independent tasks while checks are pending, and finish a safe slice before context exhaustion. Before context exhaustion, leave an accurate first action and verification record. Do not ask the user what to do next.

## Current repository state

- Active branch: `main`; parent/source baseline before this slice: `f01ab876d7ac9ef363e6352f9734f2ac423032e4`.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; immutable and must never be modified, deleted, renamed, merged or used as a workspace.
- All other historical `work/*` refs and closed PR #1 remain read-only legacy records; development and validation stay on `main` only.
- Startup protocol was recovered once in this session. The former VPN server lifecycle lock task is complete on the parent SHA; exact-head push checks and XY-C1 L3 all passed as listed below.
- The current repository-wide roadmap is close to its size ceiling. Update only the specific module row when its status changes; do not expand or rewrite the dashboard unnecessarily.
- No local repository checkout or MIPS cross-toolchain is available in this session.

## Completed engineering and verified results

- Parent main `f01ab876d7ac9ef363e6352f9734f2ac423032e4` includes the VPN server lifecycle `/tmp` trust-boundary fix: production lock acquisition verifies `/tmp` with `lstat` and requires a root-owned sticky directory before opening `/tmp/.vpns.lifecycle.lock`. Policy regression covers accepted trusted metadata and rejects missing sticky bit, wrong owner, wrong type and NULL.
- All 12 GitHub Actions push workflows for that exact SHA completed successfully on branch `main`: NVRAM transaction audit #48251757937; AP/router checked consumers #48251758083; MiniUPnP UDP #48251757960, NFQUEUE #48251758186 and select #48251757979; AI handoff docs #48251758078; VPN lifecycle #48251758347; Process inventory #48251758060; HTTPD security #48251758013; 802.1x event loop #48251758258; DNSMasq lifecycle #48251758212; XY-C1 firmware validation #48251757924.
- XY-C1 run #48251757924 passed detector, host steps, Build XY-C1, TRX verification and artifact upload on the exact parent SHA. This is L3 VERIFIED for that product-source tree. Physical-router L4 remains NOT VERIFIED.
- Prior source/validation history is recorded in `dev_log.md` and Git history; do not repeat completed audits just to reproduce summaries.

## Active task

### Enforce USB descriptor-width bounds before product-ID formatting

- The `usb_modeswitch.c` parser accepts CLI/config values through unchecked `strtol` conversions. `DefaultProductList[5]` was populated with `sprintf("%04x", DefaultProduct)`; values above `0xffff` therefore produce more than four hex digits plus NUL and overwrite adjacent global state. Target vendor/product IDs and interface class also lacked descriptor-width validation.
- Commit `3be7568cc45e963d1a7a5448e106392e22f4f252` adds shared validators for 16-bit vendor/product IDs and 8-bit interface class, preserves the `TargetProduct == -1` unset sentinel, checks all descriptor fields immediately after argument/config parsing and uses a capacity-preflighted formatter. Its GNU89 ASan/UBSan parser/ID regression PASSed; exact static source check failed only because it incorrectly expected the default product formatter before libusb initialization.
- Production order is intentional: the range guard and target product formatting precede libusb initialization; default product formatting precedes the default-device lookup. The follow-up checker now encodes these actual ordering contracts. Existing workflow path filters cover all modified code/test/checker paths.
- Base main for the checker follow-up: `3be7568cc45e963d1a7a5448e106392e22f4f252`; resulting commit is THIS COMMIT until reconciled after publication.
- Local tests remain NOT RUN (no local checkout/toolchain). Exact-head follow-up USB modeswitch regression, all follow-up push Actions and XY-C1 Build/TRX/artifact: PENDING. The failed run on the previous SHA is a stale source-check assertion, not a regression binary failure. No L3/L4 claim for the combined new SHA.
- First next action: inspect every push run against the follow-up SHA and diagnose any failure. Continue an independent safe module while exact-head Actions remain pending.

## Verification boundary

- Host tests and source contracts do not prove MIPS/uClibc runtime behavior or actual firewall packet flow.
- For any firmware source slice, require Build XY-C1, TRX verification and artifact upload to PASS on the same exact source SHA before claiming L3. Physical-router L4 remains NOT VERIFIED absent an actual router test.
- Check all push workflows for the exact final main SHA, not only the workflow most obviously related to the touched files.

## Mandatory handoff checkpoint

Every session MUST inspect the live repository state and perform an end-of-session accuracy check before context exhaustion. The checkpoint is mandatory; a document edit is conditional. Reconcile main and the frozen backup, exact-SHA workflow state, completed tests, outstanding failures, verification boundaries and the concrete first task for the next session. Update this file only when those facts or the first action materially change; do not manufacture a documentation-only commit if the checkpoint remains accurate.

## Documentation anti-churn guard

Recovery is read-only by default. Never commit merely because a GPT has taken over. If this handoff remains accurate, leave it untouched. Keep history in Git and existing archive indexes; do not create routine handoff/roadmap snapshots or duplicate records. Preserve the root dev log 20–119 entry window and rotate at 120 records by archiving the oldest 100 complete records, retaining the newest 20. Treat 384 KiB as the earlier rotation target and 512 KiB as the hard limit. Do not change the roadmap merely to restate already completed work.

## Exact first action for the next GPT

1. Refresh live `main` and frozen backup; verify the VPN lifecycle lock parent-directory hardening commit and confirm backup remains `72f4f157a084f8184b9597ca5bf334b8080e5807`.
2. Inspect exact-head VPN server stability regression: GNU89 policy binary plus static source contract must prove production uses `lstat("/tmp")` and rejects non-root/non-sticky/non-directory parents before opening `/tmp/.vpns.lifecycle.lock`.
3. Reconcile the latest XY-C1 firmware run #48251059990 on current tree `2cb7a6559f40f17e305e627e307f15e8237da3cd`. At last poll dependency installation was still running; L3 requires Build, TRX verification and artifact upload all PASS on the same exact SHA. Physical L4 remains NOT VERIFIED.
4. Continue a distinct source-backed task while CI runs; don't reopen completed firewall snapshot, DHCPv6 callback, 6rd/SIT, ZeroTier, AdGuardHome, process inventory/procps, detect-internet or PoPToP slices without new evidence.

## Previous BusyBox 64-bit procfs process-generation investigation (historical context)

- Linux 4.4 emits `/proc/PID/stat` field 22 using its unsigned 64-bit decimal formatter. BusyBox used `unsigned long` in the parser and process snapshot APIs. On 32-bit MIPS, valid start times above `ULONG_MAX` are rejected or truncated after roughly 497 days at 100 Hz, breaking generation-aware process matching and `pgrep -o/-n` ordering.
- The source slice widened the parser accumulator/output, `procps_status_t.start_time`, shared public API signatures, procps scan, pgrep selection, process-name and candidate snapshots, start-stop-daemon, kill/bootchartd/halt, timeout NOMMU re-exec, mdev, ifplugd and `ps etime` to `unsigned long long`. FAST_TOP uses the validated 64-bit field and skips it rather than re-parsing into 32-bit `unsigned long`.
- Tests cover exact `4294967297` parsing, ULLONG_MAX overflow rejection, 64-bit oldest/newest comparisons, and timeout parent-generation round-trip/overflow. Static contracts enforce the 64-bit types and API use. Do not treat this historical milestone as target validation for the current main tree.

## Previous verification evidence

- BusyBox procps source/checker corrections recorded on main; earlier handoff documented the first include/checker failures. Verify current exact main run state before making claims.
- wpa_supplicant daemon PID-file write retry #48228184409 PASS; Transmission reload status/argv identity #48225036610 PASS on `17289500e229db60ac534bd20853f8c13382a2e7`.
- Previous full lifecycle inventory #48229193834 corresponds to source base `936bdbc12401f96d15fc4a628cac2a1f07279fa4`; use only as historical context, not current-head verification.
