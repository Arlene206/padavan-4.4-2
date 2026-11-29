## 2026-11-29 — Preserve overflowed self-pipe signals without unsafe logging

- Parent main SHA: `98a6e270db554b6506fb37610d83fd814a6f8c69`. This parent contains the concurrent WSDD2 netlink parser bounds slice; netlink regression #46260777076, WSDD2 select descriptor regression #46260776973, Process inventory #46260776971, MiniUPnP descriptor bounds #46260776970 and AI docs #46260776968 all PASS. NVRAM #46260776998 and XY-C1 #46260776966 were IN_PROGRESS at last observation.
- Exact-head DHCPv6 wait-timestamp checker #46260606435 PASS on ancestor SHA `500378742b4c0cbb2bb28878e7150124d037cd6d`; XY-C1 for the DHCPv6 production source `6a94be0e5958bca7417877ed62b5b4c448b2fc64` remained IN_PROGRESS at last observation.
- Confirmed signal-path reliability issue in shared `signalpipe.c`: signal handlers write to a nonblocking self-pipe. When it is full, `write()` fails and the handler called `bb_perror_msg()`, a non-async-signal-safe logger that can reenter stdio/syslog state. The failed signal was also silently lost (e.g. SIGTERM arriving during a queued SIGUSR1 storm).
- Replaced signal-context logging with per-signal `volatile sig_atomic_t` overflow flags. The normal-context reader blocks SIGTERM/SIGUSR1/SIGUSR2 while taking and clearing flags, prioritizes SIGTERM, and still drains queued pipe bytes one at a time. Thus signals dropped by EAGAIN or handler interruption remain observable without unsafe logging; repeated same-type signals coalesce.
- Added GNU89/Werror ASan/UBSan tests for preservation/priority/coalescing and source-contract assertions that prohibit logging in the handler and require block/take/restore ordering. Added the shared source to XY-C1 trigger filters.
- No local test or firmware build was run. Exact-head signalpipe and XY-C1 Build/TRX/artifact validation required; no hardware result claimed.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; development only on `main`.
- Startup recovery completed once. Do not repeat bootstrap, completed audits or backup review.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`; never modify.
- Recent DHCP slices: bounded lease-file EINTR retry; reject zero client chaddr/empty slots; rebuild server select after EINTR; deterministic DHCPv6 wait timestamp. Exact SHA and CI records remain in `dev_log.md`.

## Active task

1. Inspect this commit's exact-head `DHCP self-pipe signal overflow safety` run first; fix only the first causal failure.
2. Inspect same-SHA XY-C1 Build, TRX verification and artifact upload after the signalpipe source trigger. L3 requires all three to pass on one SHA.
3. Reconcile the parent-SHA NVRAM/XY-C1 states using their own `head_sha`; do not transfer their results.
4. Continue another independent P1 userland reliability/security item while builds remain pending.

## Verification boundary

- DHCPv6 timestamp source contract: PASS on SHA `500378742b4c0cbb2bb28878e7150124d037cd6d` (run #46260606435).
- WSDD2 netlink parser exact regression: PASS on parent SHA `98a6e270db554b6506fb37610d83fd814a6f8c69` (run #46260777076); no transfer to this commit.
- Signal overflow handling and source contract: added in this commit; no local execution claimed; exact-head Actions PENDING.
- XY-C1 for signalpipe product source: PENDING until Build/TRX/artifact all pass on the same SHA.
- L4: NOT VERIFIED.

## Exact first action for the next GPT

Fetch live `main`, inspect the exact push run for `udhcp-signalpipe-pending.yml`, then inspect same-SHA XY-C1 Build/TRX/artifact. If either is pending, continue independent work.

## Mandatory handoff checkpoint

The checkpoint is mandatory; document edits are conditional. Every session MUST inspect live repository state, active source SHA, exact-head CI transitions and first independent next action before ending. If all checkpoint facts and the first action remain accurate, no commit is needed.

# Cross-session execution mandate

Continue authorized development without asking what to do next. For each logical fix, inspect callers/error paths, add regression tests, run tests and publish one atomic main commit. For multi-file changes, create all blobs, one complete tree based on fetched main tree, one commit with fetched main SHA as sole parent, and update main using non-forced compare-and-swap. Never force-push, create development branches/PRs or modify the frozen backup. Pending Actions do not block independent tasks. Never claim unrun tests, artifacts or hardware validation.
