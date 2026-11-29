# Active session update — bound PPPD PAP passprompt pipe I/O and child waits

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; development branch `main`; source commit `e816f8b7ebf495dcb9e8fd7349d5c9df5c7974c5`.
- Frozen backup: `backup/pre-plugin-overhaul-2026-11-14` at `72f4f157a084f8184b9597ca5bf334b8080e5807`; read-only, unchanged.
- Startup protocol and root handoff were recovered once. Do not repeat the startup audit.
- UQMI/libubox reaper source `e83e2155d9a07a090d229b3c2b136ef29da6a525` is L3 VERIFIED: USB WDM/NDIS #46218657303, Process inventory #46218657159, NVRAM #46218657172 and XY-C1 #46218657178 (Build, TRX, artifact) all PASS on exact source SHA; AI docs #46218797319 passed on docs-only descendant `bdcb90c526bbd287cb79931c3f2380987a13b373`.

## Active task

PPPD PAP passprompt child I/O:
- `trunk/user/pppd/ppp-2.4.7/pppd/plugins/passprompt.c` previously retried parent password-pipe `read()` and blocking `waitpid(kid)` indefinitely on repeated EINTR.
- Current commit `e816f8b7ebf495dcb9e8fd7349d5c9df5c7974c5` caps pipe reads at eight consecutive EINTR retries via an injectable policy and reuses PPPD's bounded exact-child wait helper. Exhaustion and other errors fail closed; EOF, partial reads and successful exact-child exit validation are preserved.
- Added GNU89/Werror policy regression, Python source contract, and exact Process/XY-C1 workflow path coverage.

## Verification boundary

- Local read-policy test: GNU89/`-Wall -Wextra -Werror` PASS and UBSan PASS. ASan binary compiled, but this container's runtime refused execution because ASan was not first in the initial library list; GitHub Actions ASan validation remains authoritative.
- Exact e816 push Actions at last check: Process lifecycle inventory #46219613947 PASS; Process lifecycle regression #46219613882 IN_PROGRESS; XY-C1 #46219613874 IN_PROGRESS (Build running; TRX/artifact pending); NVRAM audit #46219613901 IN_PROGRESS. AI docs #46219613964 FAILED only because `REFACTOR_ROADMAP.md` was 131,532 bytes, 460 bytes above its 131,072-byte hard limit; this docs commit trims the dashboard and fixes the validator blocker. Inspect the exact docs-descendant rerun.
- No local full MIPS/uClibc pppd build or physical-router L4 verification is claimed. e816's XY-C1 Build/TRX/artifact result is still required for current-source L3.

## Exact first action for the next GPT

1. Check the AI handoff contract run triggered by this roadmap-size repair; fix any further validator failure without a gratuitous follow-up commit.
2. Poll the exact e816 Process lifecycle #46219613882, XY-C1 #46219613874 and NVRAM #46219613901 runs; inspect first causal failures and repair on main.
3. Continue targeted bounded wait/read auditing in remaining PPP/network daemons, choosing only new production defects.

## Mandatory handoff checkpoint

Every session must compare this checkpoint against live main, exact-head Actions, validation boundary, blockers and first action. Edit only when those facts materially change.

## Cross-session execution mandate

Use main-only atomic source/test/workflow/doc trees with non-forced compare-and-swap against the exact parent SHA. Never modify the frozen backup; never report tests, firmware or hardware checks that did not pass.
