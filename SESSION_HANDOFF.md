# Session Handoff

# Cross-session execution mandate

Continue as the same maintainer on live `main`. Recover once, then execute. Use one atomic main commit per logical source/test milestone: create all blobs, one complete Git tree, one commit, then a non-forced compare-and-swap ref update against the exact parent SHA. Work source → regression → commit → exact-SHA Actions. A PENDING run is not a gate on independent work. Do not ask the user what to do next.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; only write branch is `main`.
- Main parent SHA for the service-wait errno preservation regression: `3962e3947395248acf5c11539dcf81ed5b8f3fe3`. Exact Process lifecycle #52715342109 and all other exact-head push workflows completed **PASS** on 3962, including the GNU89/ASan/UBSan service-wait policy test suite. Source review then found that a successful `sleep()` retry could leave EINTR from the prior partial wait in errno; this slice restores the caller's entry errno after the wait completes and adds a deterministic regression. Frozen backup remains read-only.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; verified read-only. Never update it.
- Startup protocol, bootstrap prompt, development protocol and earlier handoff were read during initial recovery. Startup recovery is complete; do not repeat the full audit.
- PR #1 is closed/unmerged, stale/diverged and not a development path. Its HMAC helper, OpenSSL 3 EVP_MAC implementation, ROMFS install, AliDDNS integration and CA trust-store bootstrap logic are present on main. Remote inventory also contains legacy `work/*` refs (Firefly, PPTP and xupnpd tasks); do not use, advance, delete or prune them. `main` is the only write branch; the frozen backup remains read-only.
- Roadmap's `## Whole-repository module status` dashboard remains the canonical module inventory. Keep it unchanged unless there is a material status or implementation change.
- Preserve GNU89, MIPS/uClibc, ABI, board compatibility, startup ordering, protected-listener authorization and fail-closed lifecycle semantics.
- Latest PHY-valid firmware L3 is exact production SHA `ca4475becc9a75be6e72e27806f7c2a02ce2708d`: XY-C1 #52711521771 passed Build, TRX verification and artifact upload. Artifact #18225495500 is 13,071,606 bytes with SHA-256 `4e56f0736e1886cbcc70bbf97a461788a19323d9bc3cd7ff69ab2e0eb65c51ae`. Wireless DBDC #52711521851 also **PASS** on exact ca447 for both JCG-Q10Pro/MT7915 and JCG-836PRO/MT7615. Later main commits a920/e470/9025/4cb/a130/3962 are checker/workflow/test/docs-only and do not change firmware product inputs. Physical-router L4 is NOT VERIFIED.

## Active task

Fix errno leakage from an interrupted-but-successful `service_wait_seconds_with()`. The helper retries the unslept remainder after `sleep()` returns early, but it did not restore the caller's entry errno after the retry eventually completed. Implementations based on `nanosleep()` may leave `EINTR` in errno after the first partial wait, so subsequent service-start code could observe that stale value even though the wait itself succeeded. Preserve entry errno on successful completion and add a GNU89 regression where the first fixture sleep sets `EINTR`, the second completes without clearing it, and the original `EACCES` is restored. The Process workflow already compiles/runs `service_wait_policy.c` with `-Wall -Wextra -Werror -fsanitize=address,undefined`; this child commit must be verified by its exact-head Actions.
Production integrations reviewed:
- Optional daemons including ttyd, Shadowsocks, Shadowsocks tunnel, ZeroTier, SmartDNS, AliyunDrive WebDAV and DDNSTO retain checked selectors, disabled no-ops and protected-listener authorization.
- SCUT/MentoHUST scripts retain shell-owned lifecycle locks and identity-bound process checks; RC wrappers return normalized action status.
- Inadyn and Telnetd normalize launcher wait status before failed-start rollback.
- FRP start/restart normalize launch errors. FRP stop callbacks intentionally carry raw operation status and normalized errno separately for aggregate stop reporting; leave that contract unchanged unless a caller-backed defect is demonstrated.

The source-contract corrections do not change production C. On SHA `176a6be501d9efc9b95abc4a12f5bea96cb7b6b2`, Process inventory #52706667942 and USB storage #52706667885 exposed stale SCUT string-compaction and ZeroTier raw-`eval()` assertions; commit `f259cde19f95e696da971404aebe1284c1d18542` corrected those.

That commit then exposed TTYD and script-launch errno multiline false positives, addressed by `ffd69f3446f8889470c98f0692d7b4bba725f9e5`. Exact-head testing on ffd exposed two further stale assertions: Process inventory #52708771373 rejected the SS-tunnel `"Shadowsocks tunnel"` literal because its matcher stripped whitespace inside string literals; USB storage #52708771342 still expected raw `eval()` for SCUT restart instead of the normalized helper. The current checker-only slice corrects both while retaining the production status-normalization contract.

The FRP caller trace on main `f259cde19f95e696da971404aebe1284c1d18542` confirms that `stop_frp()` feeds `RECORD_SERVICE_STOP` and `services_stop_frps()` feeds the firewall listener-stop callback. Both preserve raw status while restoring errno independently; the next checker/workflow commit pins this intentional interface rather than changing production behavior.

## Verification boundary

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

1. Resolve the service-wait errno preservation commit SHA from live `main`; inspect its exact-head Process lifecycle `push` run. Confirm the GNU89/ASan/UBSan service-wait regression passes, especially restoration of pre-call errno after a partial sleep followed by success.
2. Parent 3962 Process #52715342109 and all listed exact-head push workflows **PASS**; this establishes the preceding USB-printer matcher/test commit's CI result.
3. Production L3 remains exact source ca447: XY-C1 #52711521771 **PASS**, artifact #18225495500 (13,071,606 bytes, SHA-256 `4e56f0736e1886cbcc70bbf97a461788a19323d9bc3cd7ff69ab2e0eb65c51ae`). Wireless DBDC #52711521851 also **PASS** for both JCG-Q10Pro/MT7915 and JCG-836PRO/MT7615.
4. Continue caller-backed RC/PID 1 and service lifecycle review. Preserve errno across successful interrupted waits; retain bounded EINTR retry behavior and the existing fail-closed daemon startup contracts.
5. Physical-router L4 remains NOT VERIFIED. No MIPS router-hardware test was performed.
## Before context exhaustion

Finish the current safe slice and commit atomically. Record pending exact-SHA run IDs. Continue independent work while Actions are pending. Never claim unobserved tests, builds, firmware artifacts or hardware checks.

## Execution constraints

No feature branches, no PR-based development, no force-push, no partial multi-file commits, no frozen-backup writes. Re-fetch main before every write and reject a stale expected SHA. Preserve architecture, security, ABI, compatibility and required testing.
