# Session Handoff

# Cross-session execution mandate

Continue as the same maintainer on live `main`. Startup recovery is complete; do not repeat completed audits. Use one atomic main commit per logical source/test/workflow milestone, with a complete Git tree and non-forced compare-and-swap against the exact parent SHA. Work source → regression → commit → exact-SHA Actions. Continue independent work while CI is pending. Do not ask the user what to do next.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; authorized branch `main`.
- Parent main SHA at this checkpoint: `50bd281bb237aa19f283d70f933b7f45fa87938`. The SmartDNS PID 1 workflow correction is in parent commit `e74f05d4485fc558a58a8efee780c8664ec33438`. A subsequent tree-unchanged commit `50bd281bb237aa19f283d70f933b7f45fa87938` was created by a repeated write call; GitHub compare confirms zero changed files. Do not treat it as a code change. The next logical commit aligns Telnetd and optional-service checker assertions with current errno adapters. Current production includes ZeroTier, SmartDNS, AliyunDrive WebDAV and DDNSTO errno-normalizing launcher adapters, checked selectors, protected-listener authorization and shell-owned lifecycle transactions. Latest proven Build/TRX remains only `e3a066352d10f1340e8d24a5ba9fbcc42def6519`; it does not certify later code. Startup recovery is complete; frozen backup remains read-only.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; read-only.
- PR #1 closed/unmerged.
- Preserve GNU89, uClibc/MIPS, ABI, board compatibility, runtime order and firewall/listener security. No full local checkout, host compile, MIPS firmware build or hardware validation is claimed.

## Active task

Caller-backed audit of errno-style service launcher returns and corresponding source-contract tests. Shell wait statuses must be normalized to errno-style results before RC aggregation, notifications, firmware rollback or lifecycle finish. Shared adapter: `services_eval_script_action_status()`.

The production source already has these integrations:
- Optional daemons including ttyd, Shadowsocks, Shadowsocks tunnel, ZeroTier, SmartDNS, AliyunDrive WebDAV and DDNSTO preserve checked selectors, disabled no-ops and protected-listener authorization.
- SCUT/MentoHUST stop/start/restart stay inside shell lifecycle locks and use the RC status adapter.
- Inadyn and Telnetd convert launcher wait statuses to errno before failed-start rollback.
- FRP start/restart normalize launcher errors. FRP stop callbacks deliberately preserve raw operation status while separately capturing/restoring normalized stop errno; stop aggregation consumes those as separate fields, so this audit did not change that contract.

Recent checker failures are stale assertions only; they are being updated to verify the current adapters and rollback ordering without weakening security or lifecycle invariants. No production C change has yet been indicated by these failures.

Earlier work:
- USB/printer/shared helper: `a06872570c2cfb02ebd6fce115df4d96ba0ccebe` through `d0a7fc7d073959a6de600b0f7e63c7c5ecd22063`.
- VPN client: `205d0417b8de4e6e78c23c97494dca89b67aa3bf` and follow-ups `c871c629ef09b1490f55c2c898119691881dc6fd`, `50d577e096a6cc39fcbf8ba6bd249635f65a72e6`.
- iNIC: `3351295e1b996eabfc27478383a9c8421afa9564`; LAN-auth: `bd03ef9871e3ac7e988c5860726cf6b5bd16a95d`.

## Exact-head parent checkpoint

- Parent main SHA: `50bd281bb237aa19f283d70f933b7f45fa87938`. The preceding SmartDNS contract commit `e74f05d4485fc558a58a8efee780c8664ec33438` triggered 11 push runs: 10 SUCCESS and PID 1 queue #52704478218 FAILED in inline source assertion line 715 because the Shadowsocks start/restart contract still expected raw `eval()` although both wrappers dispatch through the normalized adapter after protected-listener authorization.
- Earlier parent `a3be12d9b9d874a01632ff77bc4f084a19053324` had two additional exact-head checker failures:
  - Process inventory/lifecycle #52704041455, job #163110067625, failed in `check_process_lifecycle_integration.py` because the Telnetd rollback assertion expected raw `start_status` while production deliberately normalizes first and passes `failure_errno` twice.
  - USB storage #52704041367, job #163110066547, failed in `check_storage_safe_remove.py` because optional-stop checks expected raw `eval()` returns for ttyd and other daemons whose wrappers now use normalized shared action/helper APIs.
- PID1 #52704041489 and #52704478218 therefore both FAILED on stale assertions; the latter failure's exact line is the Shadowsocks wrapper contract. ZeroTier #52704041391, Inadyn #52704041283, AI docs #52704041272, Workflow File Size Guard #52704041411, XY-C1 Firmware Validation #52704041355 and the other e74 MiniUPnP/802.1x/HTTPD runs all SUCCESS. Process inventory and USB storage failures above are confirmed.
- Tree comparison of `e74f05d4485fc558a58a8efee780c8664ec33438` → `50bd281bb237aa19f283d70f933b7f45fa87938` returned zero changed files; the latter is an accidental empty follow-up commit from a repeated Git write call, not an implementation change.
- The production C adapters were inspected directly; no source defect was identified in these failures. This follow-up is checker-only and preserves selector, no-op, firewall authorization, shell lock, errno normalization and rollback-order expectations.

## Verification boundary

- Prior exact-SHA PASS: SQM #52679955825; WireGuard #52680098519; SQM-on-WG SHA #52680098047; process inventory #52680098251; size checks #52679955847/#52680098236.
- Recovery PASS: PID1 #52681091822; Adbyby #52681203274; AI handoff #52681354944/#52681444782; Firewall Startup #52681444822.
- AliDDNS #52681766313 on `53e1607...` failed the final source checker only after API/shell tests and shared GNU89 ASAN/UBSAN test passed; cause was spaces in a matcher against whitespace-compacted source. Fixed in `9c7e419...`; latest AliDDNS run #52682129796 was queued at last query.
- AdGuardHome #52682016206 on `3366a37...` passed shared status regression, then failed due checker `NameError` (new wrapper vars declared below assertion). Fixed in `ff45dca...`; exact-head rerun required.
- On `3366a37...`: Firewall #52682016376 queued, SQM #52682016477 in progress, WireGuard #52682016447 PASS, workflow-size #52682016483 PASS; AI handoff #52682016373 and AliDDNS #52682016431 cancelled when superseded.
- Exact SHA `8a5d65bc2af21f1919a6a73b17ea8e94f2fb5a51`: Process inventory/lifecycle run #52682659102 FAIL at step 91 because `check_optional_app_start_status.py` still expected direct `eval("/usr/bin/dns-forwarder.sh","stop")`; production `stop_dnsforwarder()` correctly delegates to `dns_forwarder_run_action("stop")`. Earlier steps in that job, including SCUT/MentoHUST checked-NVRAM and credential-file regressions, passed.
- Exact SHA 8a5d65bc2af21f1919a6a73b17ea8e94f2fb5a51: AI handoff docs run #52682659176 failed because the handoff heading omitted the required word “the”; corrected in ad9ade9 and validated by AI handoff run #52683759219 PASS.
- Exact SHA ad9ade9adacc7e3be162bc1bba3979ee41a5ef1d: Process inventory/lifecycle run #52683759148 failed in the final optional-app source checker. DNS Forwarder assertions passed; the next AliDDNS assertion still required direct eval even though start_aliddns() correctly delegates through aliddns_run_action(). Corrected in 2a01f64.
- Exact SHA daf2a2f2ac730c250457795ee63c2a7c15557a87: ZeroTier #52684069007, WireGuard #52684069104, SQM #52684068857, AdGuardHome #52684069633, AliyunDrive #52684069512, process inventory #52684068915 and AI handoff #52684069372 PASS. Shadowsocks #52684069350 failed only at its final Python source checker because the firmware-restore helper call was split over multiple C lines but compared as a contiguous string; preceding shell/process lifecycle regressions passed. This commit makes that matcher whitespace-insensitive. Process aggregate #52684069328 was cancelled when superseded.
- Exact SHA 2a01f64aff444269d80a924b62f223b990b31dc3: AI handoff #52684334186 PASS. Process lifecycle #52684334276 failed in its final optional-app checker after the checked-NVRAM, credential-file, ttyd and preceding status checks passed; the vlmcsd/iperf3 adapter matcher incorrectly retained a space after return while comparing against whitespace-compacted source. This commit corrects the matcher and the Shadowsocks multiline-call matcher.
- Exact SHA 4238421b2adc39b7ba82c88ca60c9ec101824317: AI handoff #52684758600 PASS and Shadowsocks #52684758651 PASS. Process lifecycle #52684758844 failed in `check_services_eval_script_action_status()` because the SCUT/MentoHUST helper matcher compacted a copy of the function but compared against raw body; corrected by 97e9e97 to compare compacted body.
- Exact SHA 97e9e97a8f82a7115a7cb993f8f6f89b4dfbdeee: AI handoff #52685017421 PASS. Process lifecycle #52685017376 completed FAIL in `check_services_eval_script_action_status()`: that checker read `RC_SOURCE` (rc.c) for `start_services_once()`, but the function is in services.c. The current follow-up uses the already loaded services source.
- Exact SHA ce5cf53e7632e4d85e1fdf9a8da301cd4d60f162: Firewall Startup #52685518748 failed only at the inline source checker because it still required direct Shadowsocks firmware-restore eval; prior firewall security/policy and C regression steps passed. Telnetd lifecycle #52685518712 passed its lock regression then failed the same stale source assertion. Both checks now expect the errno-normalizing adapter. Process inventory #52685518722 remained queued and is superseded by this follow-up.


- Exact SHA 5e19dbf6eace652bdd32da2771e1cddb3421cf40: Process inventory #52685856091 completed FAIL in the firmware-update service snapshot / selective rollback source check after the compiled snapshot policy regression printed PASS. The failing assertion was a stale direct-eval check for AdGuardHome; production `start_adguardhome()` correctly calls `adguardhome_run_action("start")`. Firewall Startup #52685856200, Telnetd lifecycle #52685856166 and AI handoff #52685856141 PASS.
- Exact SHA d0d73a85f09a47eaa83e28945d6496ce44c70a32: FRP lifecycle #52686323213 passed shell syntax, archive download/retry, extraction, async startup, crontab, boot/config, exact process stop, lifecycle lock and persistent storage regressions; final `check_frp_lifecycle.py` failed because its legacy assertion still required `return status;` in `start_frp()` after the new normalized `return failure_errno;` fix. Process inventory #52686323293 was queued at last check.

- Exact SHA `08d7f97731e46c4f7f1be46a066a8b32f30c500a` Actions completed: 13 related workflows passed. Three source-contract checks failed only because they expected obsolete call forms: Process inventory/lifecycle #52691391385 at step 91 expected raw telnetd `start_status`; watchdog #52691391423 at step 16 expected raw `launch_status`; PID1 notification queue #52691391404 at step 10 expected direct SCUT/MentoHUST eval. The current checker follow-up changes these expectations to normalized errno adapters; exact-head reruns are pending.
- A further caller-backed audit found a separate real PPP issue for the next implementation slice: `ppp_wan_multiwan_start_rollback_stop()` returns the positive `eval("/usr/bin/mwan.sh", "--rc-lifecycle-locked", "--cleanup")` child wait status directly to `vpn_client_pppd_start_policy_rollback_after_fence()`, whose callback contract interprets positive results as errno. Normalize it with `rc_service_eval_failure_errno()`, restore errno after diagnostics, and add a source-contract regression plus an explicit status-domain unit case.

- Checker follow-up commit `a75ee5fc57914b155e0ca823359171441bfc5542` has exact-head runs: Process lifecycle #52692020493, watchdog #52692020397 and PID1 queue #52692020422 were IN_PROGRESS at the last query; AI handoff #52692020386 and workflow-size #52692020337 were also active. Recheck these exact SHAs; do not treat pending runs as failures.
- PPP source fix commit `e3a066352d10f1340e8d24a5ba9fbcc42def6519` normalizes the `mwan.sh --cleanup` child wait status into errno before returning through the rollback callback, with a focused C case and workflow source assertion. The first generated source-slice boundary matcher in this commit was double-escaped; this test-only follow-up corrects that boundary before the process workflow completes.

- Exact SHA `e3a066352d10f1340e8d24a5ba9fbcc42def6519` triggered the process-lifecycle workflow (#52692136167, still pending at last query) and PPP options workflow (#52692136133, in progress). The inline PPP source assertion in the first cut used a double-escaped newline delimiter; this small checker follow-up replaces it with a direct next-function anchor. Recheck both runs on the current head.

- Exact SHA `a75ee5fc57914b155e0ca823359171441bfc5542`: PID1 notification queue #52692020422 PASS; AI handoff #52692020386 PASS; workflow-size guard #52692020337 PASS; watchdog #52692020397 FAIL only at step 17 because the separate `check_watchdog_start_probe_errno.py` still expected raw `launch_status` after the main workflow matcher had been corrected. This follow-up aligns that second assertion. Process aggregate #52692020493 was cancelled when superseded, so it must be rechecked.
- Exact SHA `e3a066352d10f1340e8d24a5ba9fbcc42def6519`: PPP options file stability #52692136133 PASS; Process aggregate #52692136167 was cancelled when the PPP source-slice matcher correction advanced main; XY-C1 Firmware Validation #52692136022 was still in progress at the last check. Recheck exact-head descendants/current production SHA and inspect the XY-C1 artifact result rather than inferring it.

- Exact SHA `e2352b0226e91c59430df62ee2ba753e43bfa745`: watchdog signal lifecycle #52692311328 PASS; MiniUPnP UDP #52692311358 PASS; M-SEARCH #52692311342 PASS; 802.1x #52692311304 PASS; several MiniUPnP/HTTPD/AI handoff jobs were still active at the last poll. The e3 production SHA WAN-route workflow #52692135997 failed at step 59 because `check_wan_deferred_watchdog_status.py` still expected raw `launch_status` in the rollback call. This checker-only follow-up changes it to normalized `launch_errno`; the workflow already watches the checker in both event filters.
- Process lifecycle run #52692215418 for SHA `3a3108e083df77397d72407af909333c4c221a80` was in progress at the last poll; recheck whether the PPP rollback source-slice and status-domain test passed.

- The process-lifecycle run #52692215418 on `3a3108e083df77397d72407af909333c4c221a80` reached the PPP callback state test and passed its compiled callback-lock/atomic-generation regression plus the PPP rollback callback source slice up to the diagnostic assertion. It failed only because a compacted source matcher expected a space that whitespace-compaction had removed (`Multi-WANcleanup...`); this checker-only correction is included in the current descendant. Recheck the process-lifecycle workflow after this update.
- The current WAN route checker correction is in commit `7c795fa2a7957199fe98f33f610c73b57e4e947d`; its exact-head run was pending at the last check.

- Process lifecycle run #52692609893 on `0a50027fa3eb45f6a5735f11634dcb58d1ff323f` passed the compiled/executed GNU89/Werror/ASan/UBSan service-status regression (step 45), the PPP callback lock/state regression (step 81), and the PPP compact rollback source contract. It failed only at step 132 because the shared integration checker still expected direct SQM eval in `start_sqm()`; production routes all SQM actions through `sqm_run_action()`. The current checker follow-up updates that contract. Fresh exact-head Process lifecycle validation is required.
- WAN route operation status regression #52692470523 on `7c795fa2a7957199fe98f33f610c73b57e4e947d` PASS; this validates the deferred watchdog normalized-errno contract.
- XY-C1 Firmware Validation #52692136022 on production SHA `e3a066352d10f1340e8d24a5ba9fbcc42def6519` PASS, including Build XY-C1, TRX verification and artifact upload. Artifact #18216552289 is `XY-C1-firmware-e3a066352d10f1340e8d24a5ba9fbcc42def6519`, 13,071,802 bytes. L3 is verified for that production SHA; router hardware L4 is NOT VERIFIED.

- Process inventory/lifecycle run #52692215418 on SHA `3a3108e083df77397d72407af909333c4c221a80` failed after its PPP callback lock/state binary regression passed, at the new inline source assertion for the human-readable rollback diagnostic. The checker compacts source by deleting all whitespace; the first matcher retained spaces in the expected phrase. The current commit corrects this compact phrase. Verify the new process-lifecycle exact-head run, including whether the dedicated `service_start_status.c` test was compiled and executed.
- On SHA `7c795fa2a7957199fe98f33f610c73b57e4e947d`, WAN route operation status regression #52692470523 PASS; all ten other listed workflow runs were PASS at last poll. This validates the deferred watchdog checker correction, not firmware build status.

## Mandatory handoff checkpoint

Every session must inspect live `main`, the frozen backup ref, relevant exact-head Actions, the validation boundary and the exact next source/test task before ending. The checkpoint is mandatory; a document edit is conditional. If the recorded facts and first action remain accurate, do not create a no-op commit.

## Mandatory handoff checkpoint

Every session must inspect live `main`, the frozen backup ref, relevant exact-head Actions, the validation boundary and the exact next source/test task before ending. The checkpoint is mandatory; a document edit is conditional. If the recorded facts and first action remain accurate, do not create a no-op commit.

## Mandatory handoff checkpoint

Every session must inspect live `main`, the frozen backup ref, exact-head Actions, validation boundary and first concrete source/test task before ending. The checkpoint is mandatory; a document edit is conditional. If all recorded facts and first action remain accurate, do not create a no-op commit.

## Exact first action for the next GPT

1. Fetch exact-head Actions for the current Telnetd/storage/SmartDNS PID1 checker correction. The parent `e74f05d4485fc558a58a8efee780c8664ec33438` had 10/11 SUCCESS and PID1 #52704478218 FAILED at the Shadowsocks raw-`eval()` assertion. Earlier `a3be12d9b9d874a01632ff77bc4f084a19053324` had process lifecycle #52704041455 and USB storage #52704041367 fail at stale Telnetd rollback and optional service stop assertions. Confirm the new exact-SHA results; do not report parent failures as fixed before new runs prove it.
2. Preserve SmartDNS and Shadowsocks checked enable/status gates, disabled behavior, protected-listener authorization before launch, and one shell-owned restart transaction. For SCUT/MentoHUST keep lifecycle locks and identity-bound process absence checks; for Telnetd keep errno-normalize-before-rollback order.
3. Continue other independent RC integration and source audit. FRP stop callbacks intentionally carry raw operation status plus normalized errno as separate fields; do not change without proving a caller-contract defect.
4. PR #1 remains closed/unmerged; its HMAC helper source, ROMFS install and CA trust-store copy logic are present on current main. Inspect the remaining 13-file diff for real unported deltas. No branches or PRs.
5. Build/TRX L3 evidence still applies only to `e3a066352d10f1340e8d24a5ba9fbcc42def6519` (run #52692136022, artifact #18216552289); it does not certify current main. Physical-router L4 remains NOT VERIFIED.

## Before context exhaustion

Finish the current safe slice and commit atomically. Record pending run IDs and exact SHAs, continue independent work. Never claim unobserved tests, builds, firmware artifacts or hardware validation.

## Execution constraints

No feature branches, no PR-based development, no force-push, no partial multi-file commits, no frozen-backup writes. Re-fetch main before every write and reject stale expected SHA. Preserve architecture, safety, ABI and compatibility.
