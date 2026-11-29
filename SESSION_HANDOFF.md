# Active session handoff — Padavan userland stability

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; authorized development branch: `main`.
- Source baseline before this atomic task: `0a32f951917af6e1ce07a25667ae972debc22f11`; this commit contains the PID 1 SIGCHLD reaper fix and its regression.
- Frozen archive: `backup/pre-plugin-overhaul-2026-11-14` at `72f4f157a084f8184b9597ca5bf334b8080e5807`; immutable, do not modify.
- Startup protocol, bootstrap, handoff, roadmap, newest development-log records, main ref, backup ref and legacy PR #1 were recovered once in this session. Do not repeat the completed recovery audit.
- No local checkout is available in this execution environment; source edits are made as one Git tree/commit directly on `main`.

## Active engineering task

PID 1 SIGCHLD bounded reaping:

- `trunk/user/rc/src/pid1_signal_policy.h` had an unbounded `waitpid(-1, NULL, WNOHANG)` EINTR loop called by `catch_sig_reap()`. A sustained signal storm could hold PID 1 inside its SIGCHLD handler indefinitely.
- The reaper now permits at most eight consecutive EINTR retries per pass, sets a `volatile sig_atomic_t reap_pending` flag on exhaustion, and preserves the interrupted code's `errno`.
- `init_main_loop()` treats the flag as a wake condition and performs another nonblocking child drain outside signal context. A one-second delay follows a still-interrupted pass to prevent a hot retry loop; the pending flag preserves the only child-exit wakeup until reaping succeeds.
- `trunk/user/rc/src/tests/pid1_signal_policy.c` covers exhaustion after the retry budget, resumption and exact-child bookkeeping, successful reaping after eight interruptions, and errno preservation.
- `scripts/check_dev_init_boot.py` asserts both the bounded signal policy and its main-loop deferred-drain integration. Existing Process workflow path filters already include `init.c`, the policy header/test and this checker on both push and pull_request; no workflow trigger change is needed.

## Verification boundary

- Previous LPRng checker repair is complete: exact main SHA `de775e77814724bc87714ea8b4cae1952405b883`, LPRng push run #46223590828 PASS and AI handoff run #46223590830 PASS.
- On source SHA `1c04f74c90df4bbbefcc7d57c7e733e767acd962`, Process lifecycle #46223436825, Process inventory #46223436787, NVRAM audit #46223436768 and AI docs #46223436918 PASS. XY-C1 #46223436813 was still IN_PROGRESS at last observation; no L3 result is claimed.
- This commit changes PID 1 production source, its policy test and checker. Its own exact-head Process, inventory, NVRAM, AI-doc and XY-C1 Actions must be checked; no parent result substitutes for the new SHA.
- Host GNU89/Werror/ASan/UBSan tests are wired into the Process workflow but have not been run locally in this environment. Hardware L4 remains NOT VERIFIED.

## Exact first action for the next GPT

1. Fetch live `main` and inspect every push Actions run by exact `head_sha` for this commit. Triage any failed Process/source-contract job first; record pending run IDs without waiting idly.
2. Confirm XY-C1 Build, TRX and artifact upload for this production-source SHA before claiming L3. No physical router L4 result is available.
3. Continue the cross-userland bounded-I/O audit from the already identified call sites: `trunk/user/rc/src/rc.c` around its direct `read()`, `trunk/user/shared/src/netutils.c` around its procfs `read()`, and `trunk/user/shared/src/shutils.c` around child wait and stdio helpers. Inspect callers, progress/EOF semantics and errno handling before selecting one independent fix.
4. Keep development on `main`, use one complete Git tree and one atomic commit per logical task, and update this handoff only when the active checkpoint changes.

Before context exhaustion, finish the current safe atomic slice and keep this live handoff exact. Do not create branches or PRs; do not modify the frozen backup.
