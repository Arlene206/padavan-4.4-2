# Active session update — bound PPPD PAP passprompt pipe I/O and child waits

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`, development branch `main`.
- Parent SHA for the current passprompt slice: `bdcb90c526bbd287cb79931c3f2380987a13b373`.
- Frozen backup: `backup/pre-plugin-overhaul-2026-11-14` at `72f4f157a084f8184b9597ca5bf334b8080e5807`; do not modify it.
- Startup protocol, root handoff and backup state were recovered once. Do not repeat the startup audit.
- Prior UQMI/libubox waitpid fix is source commit `e83e2155d9a07a090d229b3c2b136ef29da6a525`. Its exact USB modem WDM/NDIS run `46218657303`, Process inventory `46218657159` and NVRAM audit `46218657172` passed. The AI documentation contract failed on that source commit due to a missing literal, then passed on docs-only descendant `bdcb90c526bbd287cb79931c3f2380987a13b373` in run `46218797319`. XY-C1 run `46218657178` was still in progress at the last check (Build XY-C1 active; TRX and artifact pending); do not claim L3.

## Active task

PPPD PAP passprompt child I/O:
- `trunk/user/pppd/ppp-2.4.7/pppd/plugins/passprompt.c` previously retried the parent password-pipe `read()` and blocking `waitpid(kid)` indefinitely on repeated EINTR.
- Bound pipe reads to eight consecutive EINTR retries using a callback-injectable policy; reuse PPPD's existing eight-retry exact-child waitpid policy. Exhaustion and non-EINTR errors fail closed; preserve EOF, partial reads and successful exact-child status checks.
- Added a GNU89/Werror/ASan/UBSan read-policy regression, passprompt source-contract assertions, and Process/XY-C1 workflow trigger coverage.

## Verification boundary

- Local GNU89/`-Wall -Wextra -Werror` and UBSan read-policy regression: PASS. ASan binary compiled, but this container's runtime refused execution because it was not first in the initial library list; exact GitHub Actions ASan validation is pending.
- This slice is committed atomically to `main`; its exact-head Process/XY-C1 Actions must be checked before claiming CI validation.
- The prior UQMI exact-source CI listed above is complete except XY-C1 Build/TRX/artifact run `46218657178`, which remains pending at last observation.
- No local full MIPS/uClibc pppd build and no physical-router L4 verification are claimed.

## Exact first action for the next GPT

1. Check the Process lifecycle and XY-C1 Actions for the exact passprompt commit SHA; repair any causal failure on the next atomic `main` commit.
2. Recheck UQMI XY-C1 run `46218657178` on exact source SHA `e83e2155d9a07a090d229b3c2b136ef29da6a525`; only report L3 if Build, TRX and artifact upload all succeed.
3. Continue the targeted bounded wait/read audit across remaining PPP/network daemons, selecting only new production defects.

## Mandatory handoff checkpoint

Every session must compare this checkpoint against live source SHA, exact-head Actions, verification boundary, blockers and first action. A document edit is conditional; if accurate, do not create a documentation-only commit.

## Cross-session execution mandate

For each logical task, finish the source, regression, workflow and justified documentation changes in one atomic Git tree and commit. Re-fetch live `main` before writing, use one non-forced compare-and-swap ref update with its exact expected parent SHA, and never modify the frozen backup.
