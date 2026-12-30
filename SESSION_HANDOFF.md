# Session Handoff

# Cross-session execution mandate

Continue as the same maintainer on live `main`. Recover once, then execute. Use one atomic main commit per logical source/test milestone: create all blobs, one complete Git tree, one commit, then a non-forced compare-and-swap ref update against the exact parent SHA. Work source → regression → commit → exact-SHA Actions. A PENDING run is not a gate on independent work. Do not ask the user what to do next.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; only write branch is `main`.
- Main parent SHA for the loopback route errno correction: `fb89ff56209b354f11835a32ba7ee0de13964f53`. Exact-head Actions on FB89: Network daemon startup wait #52717387921 **PASS**, Process lifecycle #52717387612 **PASS**, Process inventory #52717387632 **PASS**, and AI handoff #52717387642 **PASS**. XY-C1 #52717387718 completed successfully but skipped Build/TRX/artifact because FB89 changed only regression tests/docs; the last verified firmware L3 remains ca447. FB89 also added zero-remainder and zero-duration nanosleep errno regressions. This slice fixes `init_loopback()` losing `route_add()`'s `-1/errno` cause before PID 1 aggregates startup status. Frozen backup remains read-only.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; verified read-only. Never update it.
- Startup protocol, bootstrap prompt, development protocol and earlier handoff were read during initial recovery. Startup recovery is complete; do not repeat the full audit.
- PR #1 is closed/unmerged, stale/diverged and not a development path. Its HMAC helper, OpenSSL 3 EVP_MAC implementation, ROMFS install, AliDDNS integration and CA trust-store bootstrap logic are present on main. Remote inventory also contains legacy `work/*` refs (Firefly, PPTP and xupnpd tasks); do not use, advance, delete or prune them. `main` is the only write branch; the frozen backup remains read-only.
- Roadmap's `## Whole-repository module status` dashboard remains the canonical module inventory. Keep it unchanged unless there is a material status or implementation change.
- Preserve GNU89, MIPS/uClibc, ABI, board compatibility, startup ordering, protected-listener authorization and fail-closed lifecycle semantics.
- Latest PHY-valid firmware L3 is exact production SHA `ca4475becc9a75be6e72e27806f7c2a02ce2708d`: XY-C1 #52711521771 passed Build, TRX verification and artifact upload. Artifact #18225495500 is 13,071,606 bytes with SHA-256 `4e56f0736e1886cbcc70bbf97a461788a19323d9bc3cd7ff69ab2e0eb65c51ae`. Wireless DBDC #52711521851 also **PASS** on exact ca447 for both JCG-Q10Pro/MT7915 and JCG-836PRO/MT7615. Later main commits a920/e470/9025/4cb/a130/3962 are checker/workflow/test/docs-only and do not change firmware product inputs. Physical-router L4 is NOT VERIFIED.

## Active task

Fix `init_loopback()` losing the concrete errno when `route_add("lo", ...)` returns raw `-1`. The function already snapshots errno for the preceding `ifconfig()`, but the route branch overwrites errno with `-1` before logging and returns `-1` to PID 1. Capture the route operation errno immediately, normalize positive status and `-1/errno` through `manual_lan_resolver_route_failure_errno()`, and restore the normalized value around logging. Extend the focused GNU89 regression to cover the loopback route's EHOSTUNREACH case, retain positive-status precedence and EIO fallback, and compile/run it under ASan/UBSan in Process lifecycle Actions. Add a structural CI assertion that `init_loopback()` captures errno between `route_add()` and normalization. Fresh exact-head Network daemon wait is independent; Process lifecycle and XY-C1 must validate this product-source commit.
Production integrations reviewed:
- Optional daemons including ttyd, Shadowsocks, Shadowsocks tunnel, ZeroTier, SmartDNS, AliyunDrive WebDAV and DDNSTO retain checked selectors, disabled no-ops and protected-listener authorization.
- SCUT/MentoHUST scripts retain shell-owned lifecycle locks and identity-bound process checks; RC wrappers return normalized action status.
- Inadyn and Telnetd normalize launcher wait status before failed-start rollback.
- FRP start/restart normalize launch errors. FRP stop callbacks intentionally carry raw operation status and normalized errno separately for aggregate stop reporting; leave that contract unchanged unless a caller-backed defect is demonstrated.

The source-contract corrections do not change production C. On SHA `176a6be501d9efc9b95abc4a12f5bea96cb7b6b2`, Process inventory #52706667942 and USB storage #52706667885 exposed stale SCUT string-compaction and ZeroTier raw-`eval()` assertions; commit `f259cde19f95e696da971404aebe1284c1d18542` corrected those.

That commit then exposed TTYD and script-launch errno multiline false positives, addressed by `ffd69f3446f8889470c98f0692d7b4bba725f9e5`. Exact-head testing on ffd exposed two further stale assertions: Process inventory #52708771373 rejected the SS-tunnel `"Shadowsocks tunnel"` literal because its matcher stripped whitespace inside string literals; USB storage #52708771342 still expected raw `eval()` for SCUT restart instead of the normalized helper. The current checker-only slice corrects both while retaining the production status-normalization contract.

The FRP caller trace on main `f259cde19f95e696da971404aebe1284c1d18542` confirms that `stop_frp()` feeds `RECORD_SERVICE_STOP` and `services_stop_frps()` feeds the firewall listener-stop callback. Both preserve raw status while restoring errno independently; the next checker/workflow commit pins this intentional interface rather than changing production behavior.

## Verification boundary

### Exact-head Actions — parent `fb89ff56209b354f11835a32ba7ee0de13964f53`

- Network daemon startup wait #52717387921: **PASS**.
- Process lifecycle fail-closed regression #52717387612: **PASS**; 157-step job completed without failures.
- Process lifecycle inventory #52717387632: **PASS**, including artifact upload.
- AI handoff documentation #52717387642: **PASS**.
- XY-C1 firmware validation #52717387718: workflow **SUCCESS**, but product Build/TRX/artifact steps were **SKIPPED** because FB89 was tests/docs-only. Do not upgrade firmware L3 from this run; last verified production L3 remains exact ca447.
- These runs validate FB89 only. The loopback `route_add()` errno fix and its new direct regression/CI step require fresh exact-head Actions.


### Exact-head Actions — parent `8212c9b0e647922e9ec15d6887e230ce8087590e`

- Network daemon startup wait #52716915408: **PASS** on exact 8212; GNU89/Werror/ASan/UBSan compile and interrupted-wait regression passed.
- Process lifecycle #52716915646: **IN_PROGRESS** at last query; Process inventory #52716915550 and AI handoff #52716915503: **PASS**.
- XY-C1 firmware validation #52716915473: **IN_PROGRESS**; no new firmware L3 claim until Build, TRX and artifact upload pass on the same SHA.
- These runs validate the 8212 source/test state only. The zero-remainder and zero-duration assertions in this test-only child need fresh exact-head runs.


### Exact-head Actions — parent `a6219583e546a7c26e21cac12b10c18c3bbb8c1b`

- Network daemon startup wait #52716422117: **PASS**; GNU89/ASan/UBSan compile and run passed, plus detached network/WAN gateway startup consumer checks.
- AI handoff documentation #52716422121 and PID 1 emergency shutdown grace wait #52716422124: **PASS**.
- WAN route status #52716422062, process lifecycle inventory #52716422089, NVRAM transaction audit #52716422186, detect_internet #52716422181, wireless radio #52716422102 and Crond lifecycle #52716422133: **PASS**.
- Process lifecycle #52716422110: **IN_PROGRESS**, job #163151110573, 93/157 steps completed, no failures at last query.
- XY-C1 #52716422126: **IN_PROGRESS**, cross-build job #163151110452, 4/64 steps completed, no failures.
- Wireless DBDC #52716422211: **IN_PROGRESS**, both JCG-836PRO and JCG-Q10Pro board jobs at 8/14 steps, no failures.
- USB storage #52716422294: **IN_PROGRESS**, job #163151110453, 17/68 steps completed, no failures.
- These statuses apply to a621 only; the nanosleep errno follow-up below needs a fresh exact-head Process run.

### Exact-head Actions — parent `3962e3947395248acf5c11539dcf81ed5b8f3fe3`

- Process lifecycle #52715342109: **PASS** on exact 3962.
- AI handoff documentation #52715342286, workflow-size guard #52715342207, HTTPD #52715342152, 802.1x #52715342153, and MiniUPnP options/NFQUEUE/select/UDP/SSDP/network/lease workflows #52715342085, #52715342155, #52715342123, #52715342241, #52715342139, #52715342137: **PASS** on exact 3962.
- This wait-policy change is the first production-header/test change after 3962; it needs a new exact-head Process run.

### Exact-head Actions — current main parent `4cb179698eaf450a41a0f103027545e135f3f315`

- Process lifecycle #52714645076: **PASS** on exact 4cb; job #163145094718 completed successfully. This validates the corrected optional-hook source contract and all 157 steps, including USB-printer child-reap/stop/retry regressions. It does not validate the a130 child test-strengthening commit.
- AI handoff documentation #52714644864, HTTPD #52714644982, MiniUPnP options/NFQUEUE/select/UDP/SSDP/network/lease workflows #52714644833, #52714645029, #52714644858, #52714644936, #52714644905, #52714645039, and 802.1x #52714644869: **PASS** on exact 4cb.
- The direct errno-side-channel test strengthening below is a new child commit and requires its own Process workflow run.

### Exact-head Actions — current main parent `9025c7e93c4eb08cc9b9981fac2761fb27bb3123`

- USB storage hotplug #52713725897: **PASS** on exact 9025.
- AI handoff documentation #52713725823: **PASS** on exact 9025.
- XY-C1 #52713725876: workflow **SUCCESS**, but Build XY-C1, TRX verification and artifact upload were **SKIPPED** (host-only checker/docs validation); this is not new firmware L3 evidence.

### Exact-head Actions — Process parent `a92019005a5900775e0525497ad0a758fbca8ff0`

- Process inventory/lifecycle #52713562338: **FAIL**, job #163141480756, step `Verify USB printer daemons require confirmed post-exec readiness`. The prior Aliddns helper and PPPoE-MWAN compact-token assertions passed; the final optional-hook aggregation assertion expected `rc_first_service_start_status()`, but `exec_printer_daemons()` actually uses `rc_service_start_record_first_failure(&first_status, &first_errno, start_status, errno)`. This is a source-checker mismatch; production and its status regression already use the correct first-status/errno helper.

### Exact-head Actions — parent `e470a33e909cf371313397b5acb8196ff6ee7448`

- USB storage hotplug #52713068403: **FAIL**, job #163139827009, step `Verify checked storage eject and firmware persistence gates` (step 67); the preceding 66 checks passed. The first failing condition was the stale WireGuard direct-`eval()` restart assertion. The production path uses selector validation, remote-listener authorization and `wireguard_run_action("restart")`.
- AI handoff documentation #52713068438: **PASS** on exact e470.
- XY-C1 #52713068340: workflow **SUCCESS**, but Build XY-C1, TRX verification and artifact upload were **SKIPPED** (host-only validation); no firmware L3 evidence is added by e470.

### Exact-head Actions — parent `a5f1490e90436e0907d2e77a843b165ab2526c7b`

- Process inventory/lifecycle #52712821582: **FAIL**, job #163139017660, step `Verify shared-library and RC integration boundaries`. The Aliddns helper formatting assertion passed; the failure moved to a mismatched assertion against the whitespace-compacted PPPoE-MWAN function body. The corrected token was committed at a920; exact-head Process run #52713562338 is now **IN_PROGRESS**.
- AI handoff documentation #52712821494, Service lifecycle ESRCH #52712821493, LLTD lifecycle #52712821513 and HTTPD #52712821469: **PASS** on exact a5.

### Exact-head Actions — parent `a1e8be20d977735945eea6b3dc4b6c4c03bbfe00`

- AI handoff documentation #52712178171: **PASS**.
- USB storage hotplug #52712178119: **FAIL**, exact push head a1e8, job #163137057158, step `Verify checked storage eject and firmware persistence gates` (step 67). The preceding 66 checks passed. The final assertion incorrectly required direct `eval()` in `restart_aldriver()`; production uses the errno-normalizing shared action helper after selector and protected-listener preflight. Parent run #52711935849 on 148a was **CANCELLED** when main advanced.
- XY-C1 #52712178015: workflow **SUCCESS**, but the job was host-only; Build XY-C1, TRX verification and artifact upload were **SKIPPED**. It provides no new L3 evidence.
- MiniUPnP UDP/NFQUEUE/M-SEARCH/select/options/network/lease workflows #52712178258, #52712177979, #52712177949, #52712177981, #52712178256 and #52712178281; HTTPD #52712177982; and 802.1x #52712178178: **PASS** on exact a1e.

### Exact-head Actions — production source parent `ca4475becc9a75be6e72e27806f7c2a02ce2708d`

- EAPoL configuration/credential workflow #52711521750: **PASS**, GNU89 and ASAN/UBSAN regression plus source contract.
- NVRAM transaction boundary audit #52711521760: **PASS**.
- Process lifecycle #52711521744: **FAIL**, job #163134729317 at the Aliddns multiline helper assertion; this was corrected in a5. The later Process a920 run failed only at the USB-printer optional-hook checker assertion, now being corrected.
- XY-C1 #52711521771: **PASS** on exact ca447, including Build XY-C1, TRX verification and artifact upload. Artifact #18225495500 is 13,071,606 bytes, SHA-256 `4e56f0736e1886cbcc70bbf97a461788a19323d9bc3cd7ff69ab2e0eb65c51ae`.
- Wireless DBDC #52711521851: **PASS** on exact ca447 for both JCG-Q10Pro (BOARD_MT7915_DBDC) and JCG-836PRO (BOARD_MT7615_DBDC) build jobs.

### Confirmed PHY-valid firmware L3

- Exact production SHA `ca4475becc9a75be6e72e27806f7c2a02ce2708d`: XY-C1 #52711521771 **PASS**, including Build XY-C1, TRX verification and artifact upload. Artifact #18225495500 (`XY-C1-firmware-ca4475becc9a75be6e72e27806f7c2a02ce2708d`) is 13,071,606 bytes, SHA-256 `4e56f0736e1886cbcc70bbf97a461788a19323d9bc3cd7ff69ab2e0eb65c51ae`.
- EAPoL config #52711521750 and NVRAM audit #52711521760 also passed on exact ca447. Wireless DBDC #52711521851 **PASS** on this SHA for both board variants.
- Later main commits a920/e470/9025 change no firmware product source; ca447 remains the effective product-source tree for this L3 evidence. Physical-router L4 remains **NOT VERIFIED**.

## Mandatory handoff checkpoint

Every session MUST inspect live `main`, frozen backup ref, exact-head Actions, the verification boundary and the next concrete source/test task before ending. A relevant exact-head Action changing from PENDING to PASS/FAIL is checkpoint information. The checkpoint is mandatory; a document edit is conditional. If all checkpoint facts and the first action are already accurate, end the checkpoint without editing files or creating a commit. Never create a no-op commit.

## Exact first action for the next GPT

1. Resolve this zero-remainder test child SHA from live `main`; inspect exact-head Network daemon startup wait and Process lifecycle `push` runs. Confirm the interrupted callback with zero remainder returns success, restores entry EACCES, and is called exactly once; confirm zero-duration performs no callback and also preserves EACCES.
2. Parent 8212 Network wait #52716915408 and Process inventory #52716915550, AI handoff #52716915503 **PASS**; Process lifecycle #52716915646 and XY-C1 #52716915473 were in progress at last query.
3. Parent a621's Network wait #52716422117, Process lifecycle #52716422110 and Process inventory #52716422089 later completed **PASS**. Other a621 long jobs were superseded/cancelled when main advanced; do not count those as current firmware validation.
4. Last confirmed production firmware L3 remains exact source ca447 XY-C1 #52711521771 and DBDC #52711521851 **PASS** for both boards; artifact #18225495500, SHA-256 `4e56f0736e1886cbcc70bbf97a461788a19323d9bc3cd7ff69ab2e0eb65c51ae`. XY-C1 #52716915473 for 8212 was still in progress; do not claim new L3 until Build, TRX and artifact all pass on the same SHA.
5. Physical-router L4 remains NOT VERIFIED. No MIPS router-hardware test was performed.
## Before context exhaustion

Finish the current safe slice and commit atomically. Record pending exact-SHA run IDs. Continue independent work while Actions are pending. Never claim unobserved tests, builds, firmware artifacts or hardware checks.

## Execution constraints

No feature branches, no PR-based development, no force-push, no partial multi-file commits, no frozen-backup writes. Re-fetch main before every write and reject a stale expected SHA. Preserve architecture, security, ABI, compatibility and required testing.
