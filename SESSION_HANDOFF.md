# Session Handoff

# Cross-session execution mandate

Continue as the same maintainer on live `main`. Recover once, then execute. Use one atomic main commit per logical source/test milestone: create all blobs, one complete Git tree, one commit, then a non-forced compare-and-swap ref update against the exact parent SHA. Work source → regression → commit → exact-SHA Actions. A PENDING run is not a gate on independent work. Do not ask the user what to do next.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; only write branch is `main`.
- Main parent SHA for the USB-printer first-error regression-strengthening slice: `4cb179698eaf450a41a0f103027545e135f3f315`. The source assertion was corrected at the preceding commit, and the exact-head Process run #52714645076 has passed its first 94 steps so far, including the existing RC status aggregation test and later optional-daemon/lifecycle checks; the full 157-step job remains IN_PROGRESS. This slice replaces status-only USB-printer fixtures with direct tests of the production first-status/errno helper and pins those test calls in the workflow. Frozen backup remains read-only.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; verified read-only. Never update it.
- Startup protocol, bootstrap prompt, development protocol and earlier handoff were read during initial recovery. Startup recovery is complete; do not repeat the full audit.
- PR #1 is closed/unmerged, stale/diverged and not a development path. Its HMAC helper, OpenSSL 3 EVP_MAC implementation, ROMFS install, AliDDNS integration and CA trust-store bootstrap logic are present on main. Remote inventory also contains legacy `work/*` refs (Firefly, PPTP and xupnpd tasks); do not use, advance, delete or prune them. `main` is the only write branch; the frozen backup remains read-only.
- Roadmap's `## Whole-repository module status` dashboard remains the canonical module inventory. Keep it unchanged unless there is a material status or implementation change.
- Preserve GNU89, MIPS/uClibc, ABI, board compatibility, startup ordering, protected-listener authorization and fail-closed lifecycle semantics.
- Latest PHY-valid firmware L3 is exact production SHA `ca4475becc9a75be6e72e27806f7c2a02ce2708d`: XY-C1 #52711521771 passed Build, TRX verification and artifact upload. Artifact #18225495500 is 13,071,606 bytes with SHA-256 `4e56f0736e1886cbcc70bbf97a461788a19323d9bc3cd7ff69ab2e0eb65c51ae`. The exact-source Wireless DBDC run #52711521851 remains IN_PROGRESS for both board targets. The later main commits a920/e470/9025 changed only checker/workflow/docs files, not firmware product inputs. Physical-router L4 is NOT VERIFIED.

## Active task

Strengthen the USB-printer status regression to test the production `rc_service_start_record_first_failure()` helper, not merely the older status-only `rc_first_service_start_status()` helper. The just-completed checker repair at `4cb179698eaf450a41a0f103027545e135f3f315` aligns the source contract with the production `exec_printer_daemons()` path. Review found the two pre-existing tests named for USB printer first failure only exercised raw first-status aggregation and never checked the saved errno side channel. The current child commit makes those tests call the real status+errno helper and verifies that positive operation status remains authoritative, the first error is not overwritten by later starts, and an optional shell wait failure is normalized before saving. No production C change.

Production integrations reviewed:
- Optional daemons including ttyd, Shadowsocks, Shadowsocks tunnel, ZeroTier, SmartDNS, AliyunDrive WebDAV and DDNSTO retain checked selectors, disabled no-ops and protected-listener authorization.
- SCUT/MentoHUST scripts retain shell-owned lifecycle locks and identity-bound process checks; RC wrappers return normalized action status.
- Inadyn and Telnetd normalize launcher wait status before failed-start rollback.
- FRP start/restart normalize launch errors. FRP stop callbacks intentionally carry raw operation status and normalized errno separately for aggregate stop reporting; leave that contract unchanged unless a caller-backed defect is demonstrated.

The source-contract corrections do not change production C. On SHA `176a6be501d9efc9b95abc4a12f5bea96cb7b6b2`, Process inventory #52706667942 and USB storage #52706667885 exposed stale SCUT string-compaction and ZeroTier raw-`eval()` assertions; commit `f259cde19f95e696da971404aebe1284c1d18542` corrected those.

That commit then exposed TTYD and script-launch errno multiline false positives, addressed by `ffd69f3446f8889470c98f0692d7b4bba725f9e5`. Exact-head testing on ffd exposed two further stale assertions: Process inventory #52708771373 rejected the SS-tunnel `"Shadowsocks tunnel"` literal because its matcher stripped whitespace inside string literals; USB storage #52708771342 still expected raw `eval()` for SCUT restart instead of the normalized helper. The current checker-only slice corrects both while retaining the production status-normalization contract.

The FRP caller trace on main `f259cde19f95e696da971404aebe1284c1d18542` confirms that `stop_frp()` feeds `RECORD_SERVICE_STOP` and `services_stop_frps()` feeds the firewall listener-stop callback. Both preserve raw status while restoring errno independently; the next checker/workflow commit pins this intentional interface rather than changing production behavior.

## Verification boundary

### Exact-head Actions — current main parent `4cb179698eaf450a41a0f103027545e135f3f315`

- Process lifecycle #52714645076: **IN_PROGRESS** at last query, job #163145094718, 94/157 steps completed with no failed steps. The earlier p910nd checker assertion was passed; USB printer-specific source assertion and child-reap/stop/retry regressions were still pending.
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
- Wireless DBDC #52711521851: **IN_PROGRESS** at last query on the same exact production SHA; both JCG-Q10Pro/MT7915 and JCG-836PRO/MT7615 board jobs were still building.

### Confirmed PHY-valid firmware L3

- Exact production SHA `ca4475becc9a75be6e72e27806f7c2a02ce2708d`: XY-C1 #52711521771 **PASS**, including Build XY-C1, TRX verification and artifact upload. Artifact #18225495500 (`XY-C1-firmware-ca4475becc9a75be6e72e27806f7c2a02ce2708d`) is 13,071,606 bytes, SHA-256 `4e56f0736e1886cbcc70bbf97a461788a19323d9bc3cd7ff69ab2e0eb65c51ae`.
- EAPoL config #52711521750 and NVRAM audit #52711521760 also passed on exact ca447. Wireless DBDC #52711521851 on the same exact SHA was still **IN_PROGRESS** for both board variants at last query.
- Later main commits a920/e470/9025 change no firmware product source; ca447 remains the effective product-source tree for this L3 evidence. Physical-router L4 remains **NOT VERIFIED**.

## Mandatory handoff checkpoint

Every session MUST inspect live `main`, frozen backup ref, exact-head Actions, the verification boundary and the next concrete source/test task before ending. A relevant exact-head Action changing from PENDING to PASS/FAIL is checkpoint information. The checkpoint is mandatory; a document edit is conditional. If all checkpoint facts and the first action are already accurate, end the checkpoint without editing files or creating a commit. Never create a no-op commit.

## Exact first action for the next GPT

1. Resolve the direct USB-printer errno-side-channel test commit SHA from live `main`; inspect its exact-head Process lifecycle `push` run. Confirm RC boot service-status GNU89/ASan/UBSan regression and the USB printer source contract both pass.
2. Continue checking Process #52714645076 on parent 4cb: it was IN_PROGRESS at 94/157 steps with no failures, and the USB-printer source assertion had already passed. Its result does not certify the new child test commit.
3. Recheck Wireless DBDC #52711521851 on exact production SHA ca447; Q10Pro board build passed, 836PRO build was still in progress. ca447 XY-C1 #52711521771 remains PASS with artifact #18225495500 and digest `4e56f0736e1886cbcc70bbf97a461788a19323d9bc3cd7ff69ab2e0eb65c51ae`.
4. Continue caller-backed RC/PID 1 and service lifecycle work while Actions are pending. Preserve no-console bounded reaping, interactive-console shell recovery, first-error errno and fail-closed listener authorization. No production C change is justified by the current USB printer finding.
5. Latest production-source L3 remains ca447 (#52711521771, artifact #18225495500). Physical-router L4 remains NOT VERIFIED.
## Before context exhaustion

Finish the current safe slice and commit atomically. Record pending exact-SHA run IDs. Continue independent work while Actions are pending. Never claim unobserved tests, builds, firmware artifacts or hardware checks.

## Execution constraints

No feature branches, no PR-based development, no force-push, no partial multi-file commits, no frozen-backup writes. Re-fetch main before every write and reject a stale expected SHA. Preserve architecture, security, ABI, compatibility and required testing.
