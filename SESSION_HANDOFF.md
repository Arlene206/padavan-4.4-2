## 2026-11-29 — Rebuild the DHCP self-pipe wait after select interruption

- Parent main SHA: `122f2a053a1013d1ef072e6e04c2e667d76c8f27`. Exact-head DHCP server message-field regression #46260024976 PASS, DHCP lease deadline #46260024973 PASS, DHCP ARP-probe policy #46260025019 PASS, Process inventory #46260024981 PASS, AI handoff #46260025025 PASS, and MiniUPnP descriptor bounds #46260024991 PASS. NVRAM #46260025067 and USB storage #46260025075 were IN_PROGRESS; XY-C1 #46260025031 was IN_PROGRESS on this parent. These states do not transfer to later source SHAs.
- Confirmed signal-delivery defect: when `select()` returned `-1/EINTR`, `dhcpd` fell through to `udhcp_sp_read(&rfds)`. POSIX does not guarantee the contents of `fd_set` after an error, so the daemon could skip a readable self-pipe and proceed to receive a DHCP packet instead of processing SIGTERM/SIGUSR1. It now immediately loops, rebuilding `rfds` through `udhcp_sp_fd_set()` and selecting again; the pending self-pipe byte is then consumed on the ready-descriptor path.
- Added a GNU89 policy regression for EINTR vs other errors/timeout/readiness plus a source-order contract that requires the EINTR continue before self-pipe read. XY-C1 already includes `dhcpd.c` in its build filters.
- No local build/test was performed in this session. Exact-head select-policy and XY-C1 Actions are required; no target or hardware result is claimed.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; active development only on `main`.
- Startup protocol and handoff recovery completed once. Do not repeat completed audits.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains at `72f4f157a084f8184b9597ca5bf334b8080e5807`; never modify it. Legacy PR #1 remains closed/unmerged.
- Recent DHCP slices on earlier SHAs: zero-chaddr/empty-slot identity regression; atomic lease-file EINTR retry bound. Their exact-head test results are recorded in `dev_log.md`; do not claim their L3 build results for this commit.

## Active task

1. Inspect this commit's exact-head `DHCP server select/self-pipe interruption policy` result first. Fix only the first causal failure.
2. Inspect exact same-SHA XY-C1 Build, TRX verification and artifact upload; L3 requires all three to pass on that source SHA.
3. Reconcile parent-SHA NVRAM/USB/XY-C1 runs against their own `head_sha`; do not transfer their results to this commit.
4. Continue another independent P1 userland stability/security defect from the whole-repository ledger; do not repeat completed DHCP identity, lease-clock or lease-file EINTR work.

## Verification boundary

- DHCP server select/self-pipe EINTR fix and GNU89 test: added in this commit; no local execution claimed; exact-head Actions PENDING until observed.
- Parent source SHA `122f2a053a1013d1ef072e6e04c2e667d76c8f27`: DHCP server field, lease deadline, ARP probe, Process, AI handoff and MiniUPnP checks PASS; NVRAM/USB/XY-C1 remained IN_PROGRESS at last observation.
- XY-C1 Build/TRX/artifact for this source SHA: PENDING until all three steps pass on the same SHA.
- L4: NOT VERIFIED; no physical DHCP/router validation is claimed.

## Exact first action for the next GPT

Fetch live `main`, identify the exact push run for `udhcp-server-select-policy.yml`, inspect the GNU89 ASan/UBSan and source-contract steps, then inspect same-SHA XY-C1 Build/TRX/artifact. If either is pending, continue an independent userland task.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect the live repository state and compare the active source SHA, exact-head CI transitions and first independent next action before ending. If all checkpoint facts and the first action are already accurate, explicitly conclude the check with no file change and no commit; do not create a no-op commit.

Compare live main and the product-source SHA before ending. Update this file only when the active task, validation, blocker or first action materially changes. Do not make docs-only commits for routine CI transitions.

# Cross-session execution mandate

Continue the same authorized development work without asking what to do next or requesting repeated authorization. For each logical fix, inspect callers and error paths, add regression tests, run tests and publish one atomic main commit. For multi-file changes, create all blobs, one complete tree based on the fetched main tree, and one commit with the fetched main SHA as its sole parent; update main using non-forced compare-and-swap against that exact parent. Never force-push, create development branches/PRs or modify the frozen backup. Pending Actions do not block independent tasks. Before context exhaustion, finish a safe slice, verify exact-SHA Actions and leave an accurate first next action. Never claim unrun tests, artifacts or hardware validation.
