# Session Handoff

# Cross-session execution mandate

Continue as the same maintainer on live `main`. Recover once, then execute. Use one atomic main commit per logical source/test milestone: create all blobs, one complete Git tree, one commit, then a non-forced compare-and-swap ref update against the exact parent SHA. Work source → regression → commit → exact-SHA Actions. A PENDING run is not a gate on independent work. Do not ask the user what to do next.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; only write branch is `main`.
- Main parent SHA for LAN DHCP BOUND errno hardening: `fa0969db89c51e64f6d3e92345237a9f32ebb36e`. The source/test change is present, but its exact-head WAN DHCP run #52721920957 **FAIL**ed in the checker because it compacts C source then searched for callback strings that still contained spaces after commas. The C DHCP lease regression, LAN callback regression and NVRAM regression binaries all compiled under GNU89/Werror/ASan/UBSan and ran successfully before the checker failed. Process inventory #52721921101 **PASS**; XY-C1 #52721920981 was **IN_PROGRESS** at last query. This commit fixes the checker string normalization only. Frozen backup remains read-only.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; verified read-only. Never update it.
- Startup protocol, bootstrap prompt, development protocol and earlier handoff were read during initial recovery. Startup recovery is complete; do not repeat the full audit.
- PR #1 is closed/unmerged, stale/diverged and not a development path. Its HMAC helper, OpenSSL 3 EVP_MAC implementation, ROMFS install, AliDDNS integration and CA trust-store bootstrap logic are present on main. Remote inventory also contains legacy `work/*` refs (Firefly, PPTP and xupnpd tasks); do not use, advance, delete or prune them. `main` is the only write branch; the frozen backup remains read-only.
- Roadmap's `## Whole-repository module status` dashboard remains the canonical module inventory. Keep it unchanged unless there is a material status or implementation change.
- Preserve GNU89, MIPS/uClibc, ABI, board compatibility, startup ordering, protected-listener authorization and fail-closed lifecycle semantics.
- Latest PHY-valid firmware L3 is exact production SHA `ca4475becc9a75be6e72e27806f7c2a02ce2708d`: XY-C1 #52711521771 passed Build, TRX verification and artifact upload. Artifact #18225495500 is 13,071,606 bytes with SHA-256 `4e56f0736e1886cbcc70bbf97a461788a19323d9bc3cd7ff69ab2e0eb65c51ae`. Wireless DBDC #52711521851 also **PASS** on exact ca447 for both JCG-Q10Pro/MT7915 and JCG-836PRO/MT7615. Later main commits a920/e470/9025/4cb/a130/3962 are checker/workflow/test/docs-only and do not change firmware product inputs. Physical-router L4 is NOT VERIFIED.

## Active task

Harden `dhcp_lease_bound_apply()` errno semantics. The callback API can return raw `-1` with errno; capture only a fresh callback errno, not stale caller/previous-operation state. Clear errno immediately before each forward operation (old route delete, address clear/set, new route add, resolver publish), keep positive status authoritative and EIO as the fallback for raw negative status without errno, and restore caller entry errno when the overall transaction succeeds. Preserve the first failure through rollback. Tests cover set/clear failures whose successful rollback overwrites errno, missing callback errno with stale entry errno, and successful preservation of entry errno. The existing WAN DHCP callback workflow compiles the GNU89/Werror/ASan/UBSan test and runs the source checker.


Production integrations reviewed:
- Optional daemons including ttyd, Shadowsocks, Shadowsocks tunnel, ZeroTier, SmartDNS, AliyunDrive WebDAV and DDNSTO retain checked selectors, disabled no-ops and protected-listener authorization.
- SCUT/MentoHUST scripts retain shell-owned lifecycle locks and identity-bound process checks; RC wrappers return normalized action status.
- Inadyn and Telnetd normalize launcher wait status before failed-start rollback.
- FRP start/restart normalize launch errors. FRP stop callbacks intentionally carry raw operation status and normalized errno separately for aggregate stop reporting; leave that contract unchanged unless a caller-backed defect is demonstrated.

The source-contract corrections do not change production C. On SHA `176a6be501d9efc9b95abc4a12f5bea96cb7b6b2`, Process inventory #52706667942 and USB storage #52706667885 exposed stale SCUT string-compaction and ZeroTier raw-`eval()` assertions; commit `f259cde19f95e696da971404aebe1284c1d18542` corrected those.

That commit then exposed TTYD and script-launch errno multiline false positives, addressed by `ffd69f3446f8889470c98f0692d7b4bba725f9e5`. Exact-head testing on ffd exposed two further stale assertions: Process inventory #52708771373 rejected the SS-tunnel `"Shadowsocks tunnel"` literal because its matcher stripped whitespace inside string literals; USB storage #52708771342 still expected raw `eval()` for SCUT restart instead of the normalized helper. The current checker-only slice corrects both while retaining the production status-normalization contract.

The FRP caller trace on main `f259cde19f95e696da971404aebe1284c1d18542` confirms that `stop_frp()` feeds `RECORD_SERVICE_STOP` and `services_stop_frps()` feeds the firewall listener-stop callback. Both preserve raw status while restoring errno independently; the next checker/workflow commit pins this intentional interface rather than changing production behavior.

## Verification boundary

### Exact-head Actions — BOUND errno hardening parent `fa0969db89c51e64f6d3e92345237a9f32ebb36e`

- WAN DHCP callback state stability #52721920957: **FAIL** in the checker at the compact-source callback lookup. `bound_apply` was whitespace-compacted, but expected callback names retained spaces after commas. The three regression binaries (DHCP lease policy, LAN DHCP callback policy, WAN NVRAM status policy) had all compiled and run before this source-checker failure.
- Process lifecycle inventory #52721921101: **PASS**.
- XY-C1 #52721920981 and Wireless DBDC #52721920986: still running at last query; no firmware result inferred.
- The next correction changes expected callback names to compact form; it does not alter C code. Re-run WAN DHCP callback on the exact corrective SHA to validate the source checker and the already-passing GNU89/ASan/UBSan test executables.
- Latest previously verified PHY-valid firmware L3 remains exact ca447; physical-router L4 remains NOT VERIFIED.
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

1. Resolve the checker-only correction SHA from live `main`; inspect exact-head WAN DHCP callback state stability. Verify compact callback names are found, all five errno resets are immediately before their callback, and the DHCP lease / LAN callback / NVRAM GNU89 Werror ASan/UBSan tests all pass.
2. Parent fa0969 WAN DHCP #52721920957 failed only at callback string lookup after compaction; its three binaries passed. Process inventory #52721921101 passed. Recheck XY-C1 #52721920981 and Wireless DBDC #52721920986 once complete.
3. Continue remaining LAN DHCP deconfig/PID 1 review only with the real producer API return/errno contract. `route_add()` returns zero or positive errno via `route_manip()`, not raw -1.
4. Latest confirmed firmware L3 remains ca447; physical-router L4 remains NOT VERIFIED.

## Before context exhaustion

Finish the current safe slice and commit atomically. Record pending exact-SHA run IDs. Continue independent work while Actions are pending. Never claim unobserved tests, builds, firmware artifacts or hardware checks.

## Execution constraints

No feature branches, no PR-based development, no force-push, no partial multi-file commits, no frozen-backup writes. Re-fetch main before every write and reject a stale expected SHA. Preserve architecture, security, ABI, compatibility and required testing.
