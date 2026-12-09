# 2026-12-09 — Session handoff: BusyBox start-stop-daemon partial-stop semantics

# Cross-session execution mandate

Recover once, then continue the same authorized engineering task across conversations. Use one atomic main commit per logical slice: create all blobs, one complete tree and one commit, then update main with a non-forced expected-SHA compare-and-swap. Inspect exact-head Actions, continue independent tasks while checks are pending, and finish a safe slice before context exhaustion. Before context exhaustion, leave an accurate first action and verification record. Do not ask the user what to do next.

## Current repository state

- Active branch: `main`; current reconciled head: `cdafc7dd03a00c6e0804b2a31885e68ab10f0d83`.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; immutable and must never be modified, deleted, renamed, merged or used as a workspace.
- All other historical `work/*` refs and closed PR #1 remain read-only legacy records; development and validation stay on `main` only.
- Startup protocol and this handoff were recovered once in this session. Continue from the current main head; do not repeat completed startup audits or reopen resolved tasks without new evidence.
- AliDDNS process-group member snapshot and `/proc/<pid>/stat` PID extraction are fixed; DDNSTO stop revalidation now rereads executable identity after UID validation. Exact-source CI and XY-C1 evidence are recorded below.
- The current repository-wide roadmap is close to its size ceiling. Update only the specific module row when its status changes; do not expand or rewrite the dashboard unnecessarily.
- No local repository checkout or MIPS cross-toolchain is available in this session.

## Completed engineering and verified results

- Parent main `f01ab876d7ac9ef363e6352f9734f2ac423032e4` includes the VPN server lifecycle `/tmp` trust-boundary fix: production lock acquisition verifies `/tmp` with `lstat` and requires a root-owned sticky directory before opening `/tmp/.vpns.lifecycle.lock`. Policy regression covers accepted trusted metadata and rejects missing sticky bit, wrong owner, wrong type and NULL.
- All 12 GitHub Actions push workflows for that exact SHA completed successfully on branch `main`: NVRAM transaction audit #48251757937; AP/router checked consumers #48251758083; MiniUPnP UDP #48251757960, NFQUEUE #48251758186 and select #48251757979; AI handoff docs #48251758078; VPN lifecycle #48251758347; Process inventory #48251758060; HTTPD security #48251758013; 802.1x event loop #48251758258; DNSMasq lifecycle #48251758212; XY-C1 firmware validation #48251757924.
- XY-C1 run #48251757924 passed detector, host steps, Build XY-C1, TRX verification and artifact upload on the exact parent SHA. This is L3 VERIFIED for that product-source tree. Physical-router L4 remains NOT VERIFIED.
- AliDDNS: `96ff8df` fixes AWK `/proc/<pid>/stat` PID extraction; `e01a046` removes obsolete group-PID state and `8abfdb3` aligns the readiness-marker source contract. AliDDNS API transport run #48259733426 PASS and XY-C1 #48259359818 PASS (Build, TRX, artifact) on the product-source descendant.
- DDNSTO: `60d7d13` adds a final `/proc/PID/exe` inode recheck after UID validation to reject `execve()` identity changes that preserve PID/starttime. Test expectation follow-up `10d3833` passed DDNSTO lifecycle #48260177231 and Process inventory #48260177245; XY-C1 #48259889154 passed Build/TRX/artifact for the production source tree.
- BusyBox start-stop-daemon: `cdafc7d` fixes false success when only part of a matched process set can be signalled. Hard signal/identity failures now remain failures even with `--oknodo`; only a no-match result is suppressed. New GNU89/ASan/UBSan policy regression passed locally and in BusyBox host workflow #48262200930. Process #48262200815, HTTPD #48262200991, USB storage #48262200702, NVRAM #48262200760, AI handoff #48262200794 and workflow-size guard #48262200769 PASS. XY-C1 #48262200657 was still running at checkpoint; Build/TRX/artifact had not yet completed.
- Prior source/validation history is recorded in `dev_log.md` and Git history; do not repeat completed audits just to reproduce summaries.

## Active task

### Reconcile exact-head XY-C1 validation for BusyBox stop-result fix

- Current production change is `cdafc7dd03a00c6e0804b2a31885e68ab10f0d83`, parent `10d3833abde74925734764f267f21cff34cbe71d`. It adds an explicit no-match outcome and a distinct operational-error outcome; partial signal delivery cannot return success, and `--oknodo` only suppresses no-match.
- Added `start_stop_daemon_stop_policy.h`, deterministic policy tests, source-contract assertions and BusyBox workflow push/PR path coverage. GNU89 `-Wall -Wextra -Werror` plus ASan/UBSan test passed locally; exact-head BusyBox host workflow #48262200930 PASS.
- Exact-head Process inventory #48262200815, HTTPD #48262200991, USB storage #48262200702, NVRAM #48262200760, AI handoff #48262200794 and workflow-size guard #48262200769 all PASS.
- Exact-head XY-C1 #48262200657 was IN_PROGRESS at checkpoint. Require `Build XY-C1`, `Verify TRX output` and artifact upload to all PASS on this exact SHA before marking L3 VERIFIED. If any fails, inspect its job log and repair; do not treat host PASS as MIPS firmware validation.
- AliDDNS and DDNSTO validation are complete as noted above. Keep physical-router L4 NOT VERIFIED absent a real router test.
- No local repository checkout or MIPS cross-toolchain is available in this session.

## Verification boundary

- Host tests and source contracts do not prove MIPS/uClibc runtime behavior or actual firewall packet flow.
- For any firmware source slice, require Build XY-C1, TRX verification and artifact upload to PASS on the same exact source SHA before claiming L3. Physical-router L4 remains NOT VERIFIED absent an actual router test.
- Check all push workflows for the exact final main SHA, not only the workflow most obviously related to the touched files.

## Mandatory handoff checkpoint

Every session MUST inspect the live repository state and perform an end-of-session accuracy check before context exhaustion. The checkpoint is mandatory; a document edit is conditional. Reconcile main and the frozen backup, exact-SHA workflow state, completed tests, outstanding failures, verification boundaries and the concrete first task for the next session. Update this file only when those facts or the first action materially change; do not manufacture a documentation-only commit if the checkpoint remains accurate.

## Documentation anti-churn guard

Recovery is read-only by default. Never commit merely because a GPT has taken over. If this handoff remains accurate, leave it untouched. Keep history in Git and existing archive indexes; do not create routine handoff/roadmap snapshots or duplicate records. Preserve the root dev log 20–119 entry window and rotate at 120 records by archiving the oldest 100 complete records, retaining the newest 20. Treat 384 KiB as the earlier rotation target and 512 KiB as the hard limit. Do not change the roadmap merely to restate already completed work.

## Exact first action for the next GPT

1. Read the live `main` ref and frozen backup ref once; expected baseline is `cdafc7dd03a00c6e0804b2a31885e68ab10f0d83` / `72f4f157a084f8184b9597ca5bf334b8080e5807`.
2. Poll XY-C1 run #48262200657 for that exact `main` SHA. Confirm `Build XY-C1`, TRX verification and artifact upload all PASS; if failed, inspect logs and repair. Exact-head host, Process, HTTPD, USB storage, NVRAM, AI handoff and workflow-size checks already PASS.
3. Once L3 is established, update only the existing BusyBox start-stop-daemon roadmap row and choose the next source-backed P1 task. Do not repeat the completed AliDDNS/DDNSTO audits without new evidence.
4. Continue other independent work while checks are pending; preserve expected-SHA non-forced commits and do not touch the frozen backup.

## Previous BusyBox 64-bit procfs process-generation investigation (historical context)

- Linux 4.4 emits `/proc/PID/stat` field 22 using its unsigned 64-bit decimal formatter. BusyBox used `unsigned long` in the parser and process snapshot APIs. On 32-bit MIPS, valid start times above `ULONG_MAX` are rejected or truncated after roughly 497 days at 100 Hz, breaking generation-aware process matching and `pgrep -o/-n` ordering.
- The source slice widened the parser accumulator/output, `procps_status_t.start_time`, shared public API signatures, procps scan, pgrep selection, process-name and candidate snapshots, start-stop-daemon, kill/bootchartd/halt, timeout NOMMU re-exec, mdev, ifplugd and `ps etime` to `unsigned long long`. FAST_TOP uses the validated 64-bit field and skips it rather than re-parsing into 32-bit `unsigned long`.
- Tests cover exact `4294967297` parsing, ULLONG_MAX overflow rejection, 64-bit oldest/newest comparisons, and timeout parent-generation round-trip/overflow. Static contracts enforce the 64-bit types and API use. Do not treat this historical milestone as target validation for the current main tree.

## Previous verification evidence

- BusyBox procps source/checker corrections recorded on main; earlier handoff documented the first include/checker failures. Verify current exact main run state before making claims.
- wpa_supplicant daemon PID-file write retry #48228184409 PASS; Transmission reload status/argv identity #48225036610 PASS on `17289500e229db60ac534bd20853f8c13382a2e7`.
- Previous full lifecycle inventory #48229193834 corresponds to source base `936bdbc12401f96d15fc4a628cac2a1f07279fa4`; use only as historical context, not current-head verification.
