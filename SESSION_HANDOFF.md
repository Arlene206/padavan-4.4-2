# Session Handoff

# Cross-session execution mandate

Continue as the same maintainer on live `main`. Recover once, then execute. Use one atomic main commit per logical source/test milestone: create all blobs, one complete Git tree, one commit, then a non-forced compare-and-swap ref update against the exact parent SHA. Work source → regression → commit → exact-SHA Actions. A PENDING run is not a gate on independent work. Do not ask the user what to do next.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; only write branch is `main`.
- Main parent SHA for the SQM checker-regex correction: `148a3d4d2319cb297ff73ead8d844e6bed5b4ffc`. The first matcher revision used an incorrectly double-escaped raw regex; this atomic main-only Git Data slice replaces it with whitespace-normalized literal assertions and updates the log/handoff together. Frozen backup remains read-only.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; verified read-only. Never update it.
- Startup protocol, bootstrap prompt, development protocol and earlier handoff were read during initial recovery. Startup recovery is complete; do not repeat the full audit.
- PR #1 is closed/unmerged, stale/diverged and not a development path. Its HMAC helper, OpenSSL 3 EVP_MAC implementation, ROMFS install, AliDDNS integration and CA trust-store bootstrap logic are present on main. Remote inventory also contains legacy `work/*` refs (Firefly, PPTP and xupnpd tasks); do not use, advance, delete or prune them. `main` is the only write branch; the frozen backup remains read-only.
- Roadmap's `## Whole-repository module status` dashboard remains the canonical module inventory. Keep it unchanged unless there is a material status or implementation change.
- Preserve GNU89, MIPS/uClibc, ABI, board compatibility, startup ordering, protected-listener authorization and fail-closed lifecycle semantics.
- Latest proven firmware L3 Build/TRX/artifact remains production SHA `e3a066352d10f1340e8d24a5ba9fbcc42def6519`, run #52692136022, artifact #18216552289. This does not certify current main. Physical-router L4 is NOT VERIFIED.

## Active task

Fix the malformed SQM helper matcher in `scripts/check_storage_safe_remove.py` on main parent `148a3d4d2319cb297ff73ead8d844e6bed5b4ffc`. Its raw regex uses doubled backslashes and therefore matches literal backslashes rather than whitespace. Replace it with whitespace-normalized source matching; assert the complete `sqm_run_action()` errno-normalization order, success path, failure return and stop/start/restart wrapper dispatch. The production SQM helper is already correct.

Production integrations reviewed:
- Optional daemons including ttyd, Shadowsocks, Shadowsocks tunnel, ZeroTier, SmartDNS, AliyunDrive WebDAV and DDNSTO retain checked selectors, disabled no-ops and protected-listener authorization.
- SCUT/MentoHUST scripts retain shell-owned lifecycle locks and identity-bound process checks; RC wrappers return normalized action status.
- Inadyn and Telnetd normalize launcher wait status before failed-start rollback.
- FRP start/restart normalize launch errors. FRP stop callbacks intentionally carry raw operation status and normalized errno separately for aggregate stop reporting; leave that contract unchanged unless a caller-backed defect is demonstrated.

The source-contract corrections do not change production C. On SHA `176a6be501d9efc9b95abc4a12f5bea96cb7b6b2`, Process inventory #52706667942 and USB storage #52706667885 exposed stale SCUT string-compaction and ZeroTier raw-`eval()` assertions; commit `f259cde19f95e696da971404aebe1284c1d18542` corrected those.

That commit then exposed TTYD and script-launch errno multiline false positives, addressed by `ffd69f3446f8889470c98f0692d7b4bba725f9e5`. Exact-head testing on ffd exposed two further stale assertions: Process inventory #52708771373 rejected the SS-tunnel `"Shadowsocks tunnel"` literal because its matcher stripped whitespace inside string literals; USB storage #52708771342 still expected raw `eval()` for SCUT restart instead of the normalized helper. The current checker-only slice corrects both while retaining the production status-normalization contract.

The FRP caller trace on main `f259cde19f95e696da971404aebe1284c1d18542` confirms that `stop_frp()` feeds `RECORD_SERVICE_STOP` and `services_stop_frps()` feeds the firewall listener-stop callback. Both preserve raw status while restoring errno independently; the next checker/workflow commit pins this intentional interface rather than changing production behavior.

## Verification boundary

### Exact-head Actions — parent `148a3d4d2319cb297ff73ead8d844e6bed5b4ffc`

- USB storage hotplug #52711935849: **IN_PROGRESS** at last query; event `push`, exact `head_sha` is this parent. It was exercising the new SQM helper assertions when review found the matcher regex was double-escaped.
- AI handoff documentation #52711935771: **PASS** on this parent.
- The corrected matcher commit must trigger a fresh USB storage `push` run; do not count #52711935849 as a pass even if its outcome changes.

### Exact-head Actions — parent `ca4475becc9a75be6e72e27806f7c2a02ce2708d`

- EAPoL configuration confidentiality and credential escaping #52711521750: **PASS**. Job #163134676717 passed `Compile and run GNU89 credential quoting regression` (including ASAN/UBSAN test invocation) and `Verify private atomic config and launcher result propagation`; the new errno-less wait-status regression and source-contract assertions passed.
- Process inventory/lifecycle #52711521744: **IN_PROGRESS** at last poll. Process lifecycle inventory subworkflow #52711521846: **PASS**.
- XY-C1 #52711521771 was **IN_PROGRESS** at last poll; do not infer firmware build, TRX or artifact evidence until its job steps finish.
- The current storage checker correction was prompted by prior parent `d549cb...` USB storage #52711209655: **FAIL** at the stale SQM raw-eval assertion; the other SQM launcher and storage lock/eject assertions passed. Current correction changes this assertion to the actual helper-owned normalized path.

### Exact-head Actions — parent `d549cb02278c94bef35337addf720ff6706c30f4`

- Process inventory #52711209582: **CANCELLED** after the next main commit superseded it.
- USB storage #52711209655: **FAIL**, job #163133621120, at `scripts/check_storage_safe_remove.py` SQM restart matcher. The failure was a stale expectation, not a production SQM defect.
- The checker commit fixed Aliddns helper dispatch and Shadowsocks action checks; its storage run then exposed the separate SQM false positive.


### Exact-head Actions — checker commit `d549cb02278c94bef35337addf720ff6706c30f4`

- Process inventory/lifecycle #52711209582: **IN_PROGRESS** at last check.
- USB storage hotplug #52711209655: **IN_PROGRESS** at last check.
- Service lifecycle ESRCH #52711209681, XY-C1 host validation #52711209593 and several MiniUPnP/HTTPD/802.1x runs were still queued/in progress at last check; no result inferred.
- This commit is the source-contract repair for the Aliddns helper-owned launcher and normalized Shadowsocks stop/start/restart calls. Exact-SHA Process and Storage results must be checked before calling the checker slice closed.

### Exact-head Actions — parent `f252b2d414f7139b76b96bb2fbf0a1c0226676af`

- Process inventory/lifecycle #52710335203: **FAIL**, job #163130721466; stale Aliddns raw-`eval()` assertion in `start_aliddns(void)`.
- USB storage hotplug #52710337095: **FAIL**, job #163130727535; stale Shadowsocks raw-`eval()` assertion for `stop_ss()`.
- XY-C1 #52710335271: host checks **SUCCESS**; `Build XY-C1`, TRX verification and artifact upload **SKIPPED**. No new L3 evidence.
- The other 11 returned push workflows **SUCCESS**.


### Exact-head Actions — parent `f252b2d414f7139b76b96bb2fbf0a1c0226676af`

- Process inventory/lifecycle #52710335203: **FAIL**, job #163130721466, step `Verify shared-library and RC integration boundaries`, final assertion was the stale `start_aliddns(void)` raw-`eval()` table entry. All preceding process inventory, identity, WAN/VPN teardown, optional daemon and detached-exec checks passed. Production delegates to `aliddns_run_action()`, which already normalizes wait status.
- USB storage hotplug #52710337095: **FAIL**, job #163130727535, step `Verify checked storage eject and firmware persistence gates`, final assertion expected raw `eval()` for Shadowsocks stop. Production `stop_ss/start_ss/restart_ss` use `services_eval_script_action_status()`; all preceding storage graph, lock and eject checks passed.
- XY-C1 firmware workflow #52710335271: host-check job **SUCCESS**. `Build XY-C1`, `Verify TRX output` and artifact upload were **SKIPPED**; no new L3 evidence.
- The other 11 returned exact-SHA push runs completed **SUCCESS** (12/14 total including XY-C1).
- New checker commit should trigger the Process and USB storage Actions through their existing path filters; inspect complete logs if either remains red.


### Exact-head Actions — parent `9007b7be1c70d2c7bbacbae5dc281ac2ff4c8918`

- Process inventory/lifecycle #52709587740: **FAIL**, job #163128245492, step `python3 scripts/check_process_lifecycle_integration.py`; preceding process inventory, PID identity, WAN/VPN teardown and optional-daemon checks passed. The final raw-launcher table incorrectly treated TTYD's normalized shell-action wrapper as a direct `eval()` caller. The checker now relies on its dedicated TTYD contract.
- USB storage hotplug #52709588062: **FAIL**, job #163128246278, step `python3 scripts/check_storage_safe_remove.py`; checker expected a raw TTYD `eval()` restart call. Production correctly normalizes this through `services_eval_script_action_status()`; disabled mode stops TTYD directly.
- XY-C1 #52709587739: **SUCCESS** for its host validation job; no firmware build/TRX/artifact publication occurred, so this is not new L3 proof.
- Service lifecycle ESRCH, HTTPD authentication/security, 802.1x, MiniUPnP parser/network/lease/select/NFQUEUE/SSDP/UDP, LLTD and AI handoff documentation workflows on this SHA completed **SUCCESS**.
- The current checker repair will trigger the two previously failing exact-head workflows. Inspect their logs if either remains red.


### Exact-head Actions — parent `ffd69f3446f8889470c98f0692d7b4bba725f9e5`

- Process inventory and lifecycle #52708771373: **FAIL**, job #163125558317, final assertion in `Verify shared-library and RC integration boundaries`; the SS-tunnel stop matcher removed spaces inside the C string literal `"Shadowsocks tunnel"`. The production wrapper is valid; this checker slice uses the literal-safe matcher for stop and start.
- USB storage hotplug #52708771342: **FAIL**, job #163125556908, assertion in `Verify checked storage eject and firmware persistence gates`; checker expected direct `eval()` for SCUT restart, but production uses the shared status-normalizing script-action helper. The checker now pins that current dispatch.
- XY-C1 firmware validation #52708771388: **SUCCESS** for host checks; `Build XY-C1`, `Verify TRX output` and artifact upload were **SKIPPED**. This is not a firmware build or new L3 proof.
- Service lifecycle ESRCH #52708771306 and AI handoff documentation #52708771426: **PASS**. The other nine returned exact-head push workflows also completed **SUCCESS**.
- The new Process inventory and USB storage exact-head Actions will be triggered by the current checker commit; inspect their first failing step/log if either remains red.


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

1. Resolve the corrected SQM matcher commit SHA from live `main`; inspect the USB storage hotplug `push` workflow and AI handoff-docs workflow on that exact SHA. The previous run #52711935849 belongs to parent `148a3d4d2319cb297ff73ead8d844e6bed5b4ffc` and was pending when its double-escaped regex defect was found.
2. Check whether #52711935849 completed; if it failed at the malformed regex, treat that as superseded by the corrected commit. Do not rerun old workflow runs to substitute for exact-head validation.
3. EAPoL configuration workflow #52711521750 passed on `ca4475becc9a75be6e72e27806f7c2a02ce2708d`; keep the raw launch status and normalized errno channels separate in `eapol_eval_argv()`.
4. Revisit Process lifecycle #52711521744, Wireless DBDC #52711521851, XY-C1 #52711521771 and NVRAM transaction audit #52711521760 by exact `head_sha`; continue other independent engineering while any remain pending.
5. Preserve SQM's `sqm_run_action()` normalizer and the established FRP/Aliddns/Shadowsocks/SCUT/MentoHUST/ZeroTier/TTYD caller contracts. L3 remains limited to `e3a066352d10f1340e8d24a5ba9fbcc42def6519` (run #52692136022, artifact #18216552289); physical-router L4 NOT VERIFIED.
## Before context exhaustion

Finish the current safe slice and commit atomically. Record pending exact-SHA run IDs. Continue independent work while Actions are pending. Never claim unobserved tests, builds, firmware artifacts or hardware checks.

## Execution constraints

No feature branches, no PR-based development, no force-push, no partial multi-file commits, no frozen-backup writes. Re-fetch main before every write and reject a stale expected SHA. Preserve architecture, security, ABI, compatibility and required testing.
