# Session handoff — 2026-12-06 UTC

## Current repository state

- Parent `main` for this checkpoint: `3c135c0ec10003e19d259e31512a355710ee405d`; this atomic commit adds the POSIX declaration for WSDD2 basename usage and its regression contract. Fetch live `main` before any subsequent write.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; untouched.
- Development remains main-only. No local checkout or target firmware toolchain was available; build claims below come from exact GitHub Actions logs.

## Active task

Guest AP isolation fail-closed rollback.

- Production commits `78ed13fdb7fdaad35122102f6c20f9556b64d49a`, `946b363a4a35f7e2b951d37f942706eaccac2fc5`, and `1d4dff58b41ecebde6f2b2e97f62b4fd22bc1667` add guest-AP rollback for UNKNOWN link probes, guest-isolation reapply failures, and bridge-startup isolation failure.
- Production commit `54f4d9bfbb03b482f71bb96356b402d51ba07ace` handles one-band wireless restart isolation rebuild failures by rolling back all available guest AP bands. The pure policy `wireless_guest_restart_isolation_rollback_mask()` and its 2.4/5 GHz availability tests cover the rollback mask and successful-isolation non-rollback.
- Checker fixes are in `efe84a0c839f2af5f7bacd22870fe28b284128fc`, `060e62b9f9c7f08f16306cee27b37e2e5cc746d8`, `1a460db2836782cfbf9c689ec2a9c8092f4cf313`, and `8ed2fa4b60570ea0e26a61bc0f15b42992443daa`. The AI handoff heading correction is `3c135c0ec10003e19d259e31512a355710ee405d`.

## Independent compile-warning repair

- Exact XY-C1 run #47592744220 on production SHA `54f4d9bfbb03b482f71bb96356b402d51ba07ace` passed host regressions and firmware-input detection, then reached the MIPS cross-build. Its build log reported `wsdd2.c:572:28: implicit declaration of function 'basename'` and an int-to-pointer initialization warning.
- `trunk/user/wsdd2/src/wsdd2.c` called `basename(*argv)` without including its declaration. This commit adds `<libgen.h>` immediately after `wsdd.h` (which defines `_GNU_SOURCE` before its system headers) and strengthens `scripts/check_wsdd2_fdset.py` to require the declaration before the call.
- The source warning fix is a compile-contract correction, not a runtime behavior change. Exact-head WSDD2 fd-set and XY-C1 Actions must validate this commit.

## Verification boundary

- Exact source SHA `7ef02a708aa0485d66a4e55754c32c05bd02f123`: WSDD2 netlink truncation #47593785118 PASS; WSDD2 async signal #47593785102 PASS; WSDD2 signal wakeup #47593785039 PASS; WSDD2 hostname #47593785051 PASS; Process lifecycle #47593785176 PASS; HTTPD #47593785010 PASS; MiniUPnP NFQUEUE #47593785119 PASS; MiniUPnP UDP #47593785047 PASS; 802.1x #47593785037 PASS; MiniUPnP select #47593785125 PASS. AI docs #47593785036 FAILED because this handoff omitted required phrase `Before context exhaustion`; the phrase and required `## Active task` heading are corrected in this checkpoint. NVRAM audit #47593785117 and XY-C1 #47593785026 remain IN_PROGRESS at last poll. The WSDD2 fd-set regression workflow was not present in the exact-head run list and needs trigger confirmation.

- Exact SHA `1a460db2836782cfbf9c689ec2a9c8092f4cf313`: Wireless #47592484264 PASS; Process umbrella #47592484248 PASS; HTTPD #47592484292 PASS; 802.1x #47592484245 PASS; AI docs #47592484291 PASS; MiniUPnP select #47592484219 PASS; UDP #47592484270 PASS; NFQUEUE #47592484295 PASS.
- Exact SHA `8ed2fa4b60570ea0e26a61bc0f15b42992443daa`: Wireless #47592886474 PASS; HTTPD #47592886435 PASS; 802.1x #47592886613 PASS; MiniUPnP select #47592886448 PASS; UDP #47592886495 PASS; NFQUEUE #47592886418 PASS; Process umbrella #47592886564 PASS.
- Exact SHA `3c135c0ec10003e19d259e31512a355710ee405d`: AI docs #47593006689 PASS; MiniUPnP UDP #47593006679 PASS; MiniUPnP NFQUEUE #47593006628 PASS; 802.1x #47593006600 PASS; MiniUPnP select #47593006745 PASS.
- Production SHA `54f4d9bfbb03b482f71bb96356b402d51ba07ace`: XY-C1 #47592744220 COMPLETE SUCCESS. Job #145902635178 passed production-input detection, Build XY-C1, TRX output verification, and artifact upload. L3 firmware-build evidence applies to this production snapshot.
- Earlier production SHA `946b363a4a35f7e2b951d37f942706eaccac2fc5`: XY-C1 #47591497237 COMPLETE SUCCESS through production-input detection, firmware Build, TRX verification and artifact upload. This L3 evidence applies only to that snapshot.
- No physical router validation was performed. Hardware L4 remains NOT VERIFIED.

## Exact first action for the next GPT

Fetch live `main`, poll XY-C1 #47593785026 on exact source `7ef02a...` for Build/TRX/artifact and NVRAM audit #47593785117. Confirm why the WSDD2 fd-set regression workflow did not appear in the exact-head run list despite the source/checker path change. Inspect AI docs #47593785036 after this heading/phrase repair. Keep all CI evidence scoped to its exact `head_sha`; do not claim L3 for `7ef02a...` until its own Build + TRX + artifact succeeds.

# Cross-session execution mandate

Use one complete Git tree and one commit per logical multi-file task, then update `main` with a non-forced compare-and-swap using the exact expected parent SHA. Use small atomic commits; one atomic main commit per multi-file logical slice. Never create half-finished file-by-file commits, force-push, create development branches, or use pull requests. Never touch the frozen backup. Continue source repair, GNU89/sanitizer tests, commit, and exact-SHA Actions validation across conversations. Before context exhaustion, finish the current safe slice and checkpoint the exact next task, commit SHA, tests, and CI state.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect live repository state, active task, relevant exact-head Actions, validation boundary, blockers, and exact first action before ending. If all facts remain accurate, explicitly conclude the checkpoint with no file change and no no-op commit.
