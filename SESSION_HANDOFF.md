# Session handoff — 2026-12-06 UTC

## Current repository state

- Parent `main` for this checkpoint: `fbc48580291b2996312ed47d24def1fb41e93e23`; owner added checked WAN IPv4 connectivity and AP-client association error propagation. This checkpoint aligns the USB modem identity workflow's WAN LED assertions with fail-closed behavior. Fetch live `main` before any subsequent write.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; untouched.
- Development remains main-only. No local checkout or target firmware toolchain was available; build claims below come from exact GitHub Actions logs.

## Active task

USB modem WAN LED fail-closed behavior under unknown modem identity.

- Build output for production SHA `54f4d9bfbb03b482f71bb96356b402d51ba07ace` reported an array-bounds warning in `rtl8367c_setAsicSvlanSP2CConf()`: after writing the final element of its 2-word `smiSvlanSP2C` array, the setter incremented `accessPtr` and dereferenced element 2. The same one-past-end read existed in `rtl8367c_setAsicSvlanMC2SConf()` (5-word array, 5 writes). Both setters now index the arrays inside loops bounded by their `*_LEN` macros and return `RT_ERR_OK` after success. The member-configuration setter is intentionally unchanged: its array has four words, the loop writes three, and the final in-bounds word is written to a separate register.
- A standalone source-contract regression and workflow are added, and XY-C1 path filters now explicitly include the SVLAN driver and its header so production changes receive firmware-build coverage. The first run #47594562325 failed before assertions because the vendor header is not UTF-8; the checker now reads that ASCII-macro header as Latin-1. Exact regression #47594648313 on `04e63f34db2584431379923bda9b8d9890a62d34` passes.

- Owner commit `fbc48580291b2996312ed47d24def1fb41e93e23` adds checked WAN IPv4 connectivity and checked AP-client association state. In `get_wan_wisp_active_status()`, an AP-client ioctl failure is returned instead of being collapsed into disconnected; the checked status propagates errno through the caller.
- It also makes WAN LED updates fail closed when USB modem identity is unknown: `dl_handle_link_wan()` defers instead of guessing non-modem, while `dl_update_leds()` sets `wan_led_known = 0` and suppresses the WAN LED write so the previous state is retained.
- USB modem identity stability #47595246223 on exact `989fad...` failed only because the workflow still required `usb_modem_wan_legacy_boolean()` fallback calls in both LED handlers. Those fallbacks are intentionally absent from production; an identity-read failure must not be treated as proof of non-modem. This checkpoint replaces those obsolete assertions with checks for the known-identity branch and unknown-identity defer/gate ordering. No production source changed in this test-contract repair.
- AP-client association status workflow has been added by owner in commit `fbc48580291b2996312ed47d24def1fb41e93e23`; its exact-head run is part of the queued Actions and must be checked.

- Production commits `78ed13fdb7fdaad35122102f6c20f9556b64d49a`, `946b363a4a35f7e2b951d37f942706eaccac2fc5`, and `1d4dff58b41ecebde6f2b2e97f62b4fd22bc1667` add guest-AP rollback for UNKNOWN link probes, guest-isolation reapply failures, and bridge-startup isolation failure.
- Production commit `54f4d9bfbb03b482f71bb96356b402d51ba07ace` handles one-band wireless restart isolation rebuild failures by rolling back all available guest AP bands. The pure policy `wireless_guest_restart_isolation_rollback_mask()` and its 2.4/5 GHz availability tests cover the rollback mask and successful-isolation non-rollback.
- Checker fixes are in `efe84a0c839f2af5f7bacd22870fe28b284128fc`, `060e62b9f9c7f08f16306cee27b37e2e5cc746d8`, `1a460db2836782cfbf9c689ec2a9c8092f4cf313`, and `8ed2fa4b60570ea0e26a61bc0f15b42992443daa`. The AI handoff heading correction is `3c135c0ec10003e19d259e31512a355710ee405d`.

## Independent compile-warning repair

- Exact XY-C1 run #47592744220 on production SHA `54f4d9bfbb03b482f71bb96356b402d51ba07ace` passed host regressions and firmware-input detection, then reached the MIPS cross-build. Its build log reported `wsdd2.c:572:28: implicit declaration of function 'basename'` and an int-to-pointer initialization warning.
- `trunk/user/wsdd2/src/wsdd2.c` called `basename(*argv)` without including its declaration. This commit adds `<libgen.h>` immediately after `wsdd.h` (which defines `_GNU_SOURCE` before its system headers) and strengthens `scripts/check_wsdd2_fdset.py` to require the declaration before the call.
- The source warning fix is a compile-contract correction, not a runtime behavior change. Exact-head WSDD2 fd-set and XY-C1 Actions must validate this commit.

## Verification boundary

- Exact owner source SHA `fbc48580291b2996312ed47d24def1fb41e93e23`: USB modem identity run #47595246223 FAILED at the stale legacy WAN-LED fallback source assertion; this checkpoint fixes the test contract. On this parent, 30+ independent Actions were queued and a smaller set running; reconcile each against its exact `head_sha` before marking pass/fail. The AP-client association status workflow added in this commit also needs exact-head validation.
- Exact production/source SHA `ff7962b8994087318a31f10a3705fda789561601`: RTL8367C source regression #47594562325 initially failed before assertions due to non-UTF-8 vendor header; its encoding-only fix on the docs/checker follow-up passed as #47594648313. Process umbrella #47594562352 PASS; NVRAM audit #47594562366 PASS; HTTPD #47594562353 PASS; MiniUPnP select #47594562347 PASS; MiniUPnP UDP #47594562360 PASS; AI docs #47594562343 PASS; workflow-size guard #47594562331 PASS. XY-C1 #47594562318 remains IN_PROGRESS at Build XY-C1 (last run update 2026-12-06T01:43:47Z); TRX verification and artifact upload remain unverified.

- Exact SHA `7ef02a708aa0485d66a4e55754c32c05bd02f123`: WSDD2 fd-set #47593785040 PASS; WSDD2 netlink truncation #47593785118 PASS; WSDD2 async signal #47593785102 PASS; WSDD2 signal wakeup #47593785039 PASS; WSDD2 hostname #47593785051 PASS; Process lifecycle #47593785176 PASS; HTTPD #47593785010 PASS; MiniUPnP NFQUEUE #47593785119 PASS; MiniUPnP UDP #47593785047 PASS; 802.1x #47593785037 PASS; MiniUPnP select #47593785125 PASS; NVRAM audit #47593785117 PASS. XY-C1 #47593785026 was in progress when superseded by later production source changes.

- Exact SHA `1a460db2836782cfbf9c689ec2a9c8092f4cf313`: Wireless #47592484264 PASS; Process umbrella #47592484248 PASS; HTTPD #47592484292 PASS; 802.1x #47592484245 PASS; AI docs #47592484291 PASS; MiniUPnP select #47592484219 PASS; UDP #47592484270 PASS; NFQUEUE #47592484295 PASS.
- Exact SHA `8ed2fa4b60570ea0e26a61bc0f15b42992443daa`: Wireless #47592886474 PASS; HTTPD #47592886435 PASS; 802.1x #47592886613 PASS; MiniUPnP select #47592886448 PASS; UDP #47592886495 PASS; NFQUEUE #47592886418 PASS; Process umbrella #47592886564 PASS.
- Exact SHA `3c135c0ec10003e19d259e31512a355710ee405d`: AI docs #47593006689 PASS; MiniUPnP UDP #47593006679 PASS; MiniUPnP NFQUEUE #47593006628 PASS; 802.1x #47593006600 PASS; MiniUPnP select #47593006745 PASS.
- Exact SHA `46c5e836139cf80f6c03567a273f39501484cbcb`: AI handoff docs #47594015654 PASS; MiniUPnP NFQUEUE #47594015601 PASS; MiniUPnP UDP #47594015648 PASS; MiniUPnP select #47594015721 PASS; 802.1x #47594015622 PASS.
- Production SHA `54f4d9bfbb03b482f71bb96356b402d51ba07ace`: XY-C1 #47592744220 COMPLETE SUCCESS. Job #145902635178 passed production-input detection, Build XY-C1, TRX output verification, and artifact upload. L3 firmware-build evidence applies to this production snapshot.
- Earlier production SHA `946b363a4a35f7e2b951d37f942706eaccac2fc5`: XY-C1 #47591497237 COMPLETE SUCCESS through production-input detection, firmware Build, TRX verification and artifact upload. This L3 evidence applies only to that snapshot.
- No physical router validation was performed. Hardware L4 remains NOT VERIFIED.

## Exact first action for the next GPT

Fetch live `main`, poll XY-C1 #47594562318 on production source SHA `ff7962...` through Build, TRX verification and artifact upload. Confirm the RTL8367C SVLAN file is compiled without `array-bounds` diagnostics and WSDD2 `basename()` has no implicit-declaration warning. The dedicated regression #47594648313 is already PASS. Keep all CI evidence scoped to its exact `head_sha`; do not claim L3 for this production snapshot until its own Build + TRX + artifact succeeds.

# Cross-session execution mandate

Use one complete Git tree and one commit per logical multi-file task, then update `main` with a non-forced compare-and-swap using the exact expected parent SHA. Use small atomic commits; one atomic main commit per multi-file logical slice. Never create half-finished file-by-file commits, force-push, create development branches, or use pull requests. Never touch the frozen backup. Continue source repair, GNU89/sanitizer tests, commit, and exact-SHA Actions validation across conversations. Before context exhaustion, finish the current safe slice and checkpoint the exact next task, commit SHA, tests, and CI state.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect live repository state, active task, relevant exact-head Actions, validation boundary, blockers, and exact first action before ending. If all facts remain accurate, explicitly conclude the checkpoint with no file change and no no-op commit.
