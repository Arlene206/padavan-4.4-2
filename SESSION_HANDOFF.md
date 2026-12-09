# 2026-12-09 — Session handoff: PoPToP manager failure cleanup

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
- Detect-internet source/test commit `d5e6596255ee9444efef9b7dd795e043c51174e6` passed its GNU89/ASan/UBSan policy binaries but initially failed only in its compact-source checker; checker correction `3f0ff206c8d56f00d77e0d2899b152df4b73f327` then passed detect-internet #48249553298, HTTPD #48249553308, 802.1x #48249553263, MiniUPnP UDP #48249553300, NFQUEUE #48249553289, select #48249553313, AI handoff #48249553244 and workflow-size guard #48249553297 (8/8). NVRAM transaction audit #48249364700 passed on d5; XY-C1 #48249364460 remained building at last poll (Build in progress, TRX/artifact pending), so L3 is not verified; hardware L4 remains NOT VERIFIED.
- PoPToP production commit `75986311405e873507cabc3e544e7d0d75868f4e` passed its PID-file/startup regression #48250708032. The control-signal checker follow-up `2cb7a6559f40f17e305e627e307f15e8237da3cd` passed its exact control-signal regression #48251059978 and the other eight push workflows except XY-C1 #48251059990, which was still installing build dependencies at last poll. Firmware L3 is still pending; hardware L4 NOT VERIFIED.
- Historical BusyBox 64-bit procfs parser and PID generation work remains recorded below; source/test/checker corrections are in main. No L3/L4 claim is transferred to a new combined source tree.
- Local repository checkout and target cross compiler are unavailable in this session; do not claim a local compile or target router result.

## Active task

### Enforce trusted /tmp parent for the VPN server lifecycle lock

- The VPN server lifecycle lock uses the stable root-private inode `/tmp/.vpns.lifecycle.lock`, but its production acquire wrapper previously opened it without validating `/tmp` itself. The sibling VPN lease-lock code already rejects a non-directory, non-root-owned or non-sticky `/tmp`; the lifecycle lock was missing the same trust-boundary check.
- Without a root-owned sticky parent, an unprivileged user could potentially unlink/replace the lock pathname between service operations, causing different processes to lock different inodes and bypass serialization. The standard boot layout provisions `/tmp` as 1777; this patch verifies that property with `lstat` before production lock acquisition.
- Add pure policy regression cases for trusted root/sticky directory, missing sticky bit, wrong owner, wrong file type and NULL; extend the existing VPN lifecycle source contract to require the check before the lock open. The test-only arbitrary-path primitive remains available for isolated lock contention tests.
- Exact-head VPN server lifecycle workflow, all affected push Actions and XY-C1 Build/TRX/artifact remain to be checked. No physical-router test is claimed; hardware L4 remains NOT VERIFIED.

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
