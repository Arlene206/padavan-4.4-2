# Session Handoff

# Cross-session execution mandate

Continue as the same maintainer on live `main`. Recover once, then execute. Use one atomic main commit per logical source/test milestone: create all blobs, one complete Git tree, one commit, then a non-forced compare-and-swap ref update against the exact parent SHA. Work source → regression → commit → exact-SHA Actions. A PENDING run is not a gate on independent work. Do not ask the user what to do next.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; only write branch is `main`.
- Main parent SHA for the current multiline checker repair: `5ca18aaca9c2439fbd6c41f21661e85e22d04264`. Main-only Git Data commit updates the two stale assertions, newest-first development log and this handoff in one complete tree. Frozen backup remains read-only.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; verified read-only. Never update it.
- Startup protocol, bootstrap prompt, development protocol and earlier handoff were read during initial recovery. Startup recovery is complete; do not repeat the full audit.
- PR #1 is closed/unmerged, stale/diverged and not a development path. Its HMAC helper, OpenSSL 3 EVP_MAC implementation, ROMFS install, AliDDNS integration and CA trust-store bootstrap logic are present on main. Remote inventory also contains legacy `work/*` refs (Firefly, PPTP and xupnpd tasks); do not use, advance, delete or prune them. `main` is the only write branch; the frozen backup remains read-only.
- Roadmap's `## Whole-repository module status` dashboard remains the canonical module inventory. Keep it unchanged unless there is a material status or implementation change.
- Preserve GNU89, MIPS/uClibc, ABI, board compatibility, startup ordering, protected-listener authorization and fail-closed lifecycle semantics.
- Latest proven firmware L3 Build/TRX/artifact remains production SHA `e3a066352d10f1340e8d24a5ba9fbcc42def6519`, run #52692136022, artifact #18216552289. This does not certify current main. Physical-router L4 is NOT VERIFIED.

## Active task

Repair the remaining Process inventory and USB storage checker false positives found on main parent `f259cde19f95e696da971404aebe1284c1d18542`: match TTYD's multiline restart call with the existing safe regex helper and allow whitespace in the script-launch errno helper assertion. FRP raw-status/errno separation is now pinned by a PASSing exact-head workflow. Shell child wait statuses must be converted to errno-style results before RC aggregation, notifications, rollback and lifecycle completion. Shared helper: `services_eval_script_action_status()`.

Production integrations reviewed:
- Optional daemons including ttyd, Shadowsocks, Shadowsocks tunnel, ZeroTier, SmartDNS, AliyunDrive WebDAV and DDNSTO retain checked selectors, disabled no-ops and protected-listener authorization.
- SCUT/MentoHUST scripts retain shell-owned lifecycle locks and identity-bound process checks; RC wrappers return normalized action status.
- Inadyn and Telnetd normalize launcher wait status before failed-start rollback.
- FRP start/restart normalize launch errors. FRP stop callbacks intentionally carry raw operation status and normalized errno separately for aggregate stop reporting; leave that contract unchanged unless a caller-backed defect is demonstrated.

The source-contract corrections do not change production C. On SHA `176a6be501d9efc9b95abc4a12f5bea96cb7b6b2`, Process inventory #52706667942 and USB storage #52706667885 exposed stale SCUT string-compaction and ZeroTier raw-`eval()` assertions; commit `f259cde19f95e696da971404aebe1284c1d18542` corrected those.

That correction commit then exposed two further formatting-only false positives: Process inventory #52707631818, job #163121847955, rejected the multiline TTYD restart call; USB storage #52707631877, job #163121849077, rejected the line break inside `rc_service_eval_failure_errno()`. The current checker-only patch fixes both without changing production C or shell. Commit `5ca18aaca9c2439fbd6c41f21661e85e22d04264` also pinned FRP raw stop status versus normalized errno in the caller aggregate and firewall containment path.

The FRP caller trace on main `f259cde19f95e696da971404aebe1284c1d18542` confirms that `stop_frp()` feeds `RECORD_SERVICE_STOP` and `services_stop_frps()` feeds the firewall listener-stop callback. Both preserve raw status while restoring errno independently; the next checker/workflow commit pins this intentional interface rather than changing production behavior.

## Verification boundary

### Exact-head Actions — parent `f259cde19f95e696da971404aebe1284c1d18542`

- Process inventory and lifecycle #52707631818: **FAIL**, job #163121847955, step `Verify shared-library and RC integration boundaries`; final assertion expected TTYD's restart helper call on one line. Production's multiline call is valid; the current patch uses the existing literal-safe regex matcher.
- USB storage hotplug #52707631877: **FAIL**, job #163121849077, step `Verify checked storage eject and firmware persistence gates`; final assertion expected the errno-conversion call without its source newline. Production's helper is valid; the current patch makes the assertion whitespace-tolerant.
- AI handoff docs #52707631960: **PASS**. Eleven other push workflows on this SHA: **PASS**.
- XY-C1 firmware validation #52707631834: workflow **SUCCESS**, but `Build XY-C1`, `Verify TRX output` and `upload-artifact` were all **SKIPPED**. This is host-only validation, not a firmware build or new L3 evidence.

### Exact-head Actions — commit `5ca18aaca9c2439fbd6c41f21661e85e22d04264`

- FRP asynchronous startup lifecycle #52708391885: **PASS**.
- AI handoff documentation contract #52708391844: **PASS**.
- All 11 push runs returned for this SHA completed **SUCCESS**; no Process inventory or USB storage run was triggered by this FRP-only commit's path filters.

### Newly discovered checker failures — parent SHA `176a6be501d9efc9b95abc4a12f5bea96cb7b6b2`

- Process inventory #52706667942, job #163118645470, failed at the SCUT/MentoHUST source assertion. The checker used `"".join(body.split())`, which incorrectly removed whitespace inside C string literals; `"SCUT client"` became `"SCUTclient"`. The production wrapper and shell-owned lock contract are correct. The matcher now uses a whitespace-tolerant regex that preserves literal contents.
- USB storage #52706667885, job #163118645773, failed at the ZeroTier stop matcher. Production `stop_zerotier()` and `restart_zerotier()` correctly use `services_eval_script_action_status()`; the stale checker expected direct raw `eval()`. The updated checker asserts the normalized wrapper and verifies its child wait-status → errno conversion.
- This atomic checker/log/handoff commit contains no production C or shell change. Its exact-head Process inventory, USB storage and AI handoff-doc Actions must be inspected on the resulting live main SHA. No local full test suite, MIPS firmware build or router hardware test was performed.

### Exact-head Actions — parent SHA `f1bc39d97e52c225dde1c58eb6879dc98382fcf5`

All eight runs created by the handoff-only repair commit completed SUCCESS: #52706191787 (MiniUPnP NFQUEUE), #52706191698 (MiniUPnP UDP framing), #52706191655 (M-SEARCH header bounds), #52706191654 (select descriptor bounds), #52706191645 (network/lease input safety), #52706191613 (options parser), #52706191607 (802.1x), and #52706191603 (AI handoff docs). The AI docs run proves the reconstructed handoff section structure, including this required heading.

### Prior exact-head source-contract failures now corrected by this slice

On SHA `5bc1fafce25b7718fb4ce16e4dd9c1e97fc5df32`, 11 workflows were SUCCESS and three failed:
- AI handoff docs #52705728688: required `## Verification boundary` had been displaced by the preceding handoff update; reconstructed in parent SHA above, and AI docs then passed.
- Process inventory/lifecycle #52705728713, job #163115579401: checker searched a half-open source slice ending at the recovery-call offset, thereby excluding the call it was trying to match. Production correctly invokes `telnetd_start_failure_recover(failure_errno, failure_errno, "launcher")` after wait-status errno normalization and diagnostic. The updated assertion checks the call at its exact offset.
- USB storage #52705728700, job #163115579226: checker concatenated the SS-tunnel adapter matcher without accounting for the source newline after `services_eval_script_action_status(`. Production checks helper lookup, preserves lookup errors, inventories legacy `ss-tunnel` processes when helper is absent, fails closed if one remains or inventory is unknown, returns success only for confirmed absence, and normalizes installed-helper stop. The updated assertion normalizes whitespace before matching.
- New exact-head process/storage Actions on this checker-only correction are the verification gate; the parent failures are not declared fixed until the new SHA runs complete.

### Validation boundary

No local clone, full local repository tests, MIPS/uClibc firmware build or physical-router hardware validation was performed in this environment. GitHub Actions are the only test evidence for these commits. XY-C1 host-validation #52705728660 was SUCCESS, but Build, TRX verification and artifact-upload steps were SKIPPED; it is not a firmware build or new L3 evidence. Current-main firmware L3 and physical-router L4 remain NOT VERIFIED.

Historical records:
- SHA `1d2fdd5ccf0a3dcc23d45a353f5d7e5d9fb49fa2`: 14 SUCCESS, 2 FAILED; its Telnetd and SS-tunnel stale checks are addressed here.
- SHA `e74f05d4485fc558a58a8efee780c8664ec33438`: 10 SUCCESS, 1 FAILED (stale PID1 Shadowsocks raw-eval assertion), later corrected.
- Empty commit `50bd281bb237aa19f283d70f933b7f45fa87938` has an identical tree to parent `e74f05d...` (GitHub compare showed zero changed files). It was accidental and must not be represented as an implementation change.

## Mandatory handoff checkpoint

Every session MUST inspect live `main`, frozen backup ref, exact-head Actions, the verification boundary and the next concrete source/test task before ending. A relevant exact-head Action changing from PENDING to PASS/FAIL is checkpoint information. The checkpoint is mandatory; a document edit is conditional. If all checkpoint facts and the first action are already accurate, end the checkpoint without editing files or creating a commit. Never create a no-op commit.

## Exact first action for the next GPT

1. Fetch live `main` to resolve the exact SHA of the TTYD/errno matcher repair, then inspect its exact-head Process inventory and USB storage runs. Both previous failures were isolated to multiline source-text assertions; inspect complete job logs if either remains red.
2. Confirm FRP lifecycle #52708391885 and AI handoff docs #52708391844 remain PASS on parent `5ca18aaca9c2439fbd6c41f21661e85e22d04264`; preserve FRP raw stop status plus errno side channel, SCUT/MentoHUST literal labels and ZeroTier normalized launcher path.
3. Continue the broader caller audit of direct `eval()` start/stop paths and rollback aggregation. Change production only when a concrete caller-contract defect is demonstrated.
4. PR #1 remains closed/unmerged; inspect its remaining diff only for genuinely unported non-documentation changes. Do not reopen it or create branches.
5. L3 firmware evidence still applies only to `e3a066352d10f1340e8d24a5ba9fbcc42def6519` (run #52692136022, artifact #18216552289). The latest XY-C1 run skipped Build, TRX and artifact upload. Physical-router L4 remains NOT VERIFIED.
## Before context exhaustion

Finish the current safe slice and commit atomically. Record pending exact-SHA run IDs. Continue independent work while Actions are pending. Never claim unobserved tests, builds, firmware artifacts or hardware checks.

## Execution constraints

No feature branches, no PR-based development, no force-push, no partial multi-file commits, no frozen-backup writes. Re-fetch main before every write and reject a stale expected SHA. Preserve architecture, security, ABI, compatibility and required testing.
