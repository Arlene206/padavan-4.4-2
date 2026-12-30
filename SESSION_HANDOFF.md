# Session Handoff

# Cross-session execution mandate

Continue as the same maintainer on live `main`. Startup recovery is complete; do not repeat completed audits. Use one atomic main commit per logical source/test/workflow milestone, with a complete Git tree and non-forced compare-and-swap against the exact parent SHA. Work source → regression → commit → exact-SHA Actions. Continue independent work while CI is pending. Do not ask the user what to do next.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; authorized branch `main`.
- Main HEAD at this recovery checkpoint: `14e915f29b12fa9af0e5967d82796eec0ebfeef3` (`test(rc): align AdGuardHome restore notification assertion`). The latest production-source commit in the active caller-backed adapter slice is `d0d73a85f09a47eaa83e28945d6496ce44c70a32`; later commits through `14e915f` adjust source contracts, workflows and handoff records without changing production C.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; read-only.
- PR #1 closed/unmerged.
- Preserve GNU89, uClibc/MIPS, ABI, board compatibility, runtime order and firewall/listener security. No full local checkout, MIPS firmware build or hardware validation is claimed.

## Active task

Caller-backed audit of errno-style service launcher returns. `rc_service_eval_failure_errno()` converts child wait failures to errno-style errors (ordinary exits 1/17/127/255 map to EIO unless a real operation errno was captured).

Current exact-head checkpoint:
- Main SHA `14e915f29b12fa9af0e5967d82796eec0ebfeef3`: Process inventory run #52687528865 failed only at step 132 because the shared checker still expected a direct WireGuard stop eval; production correctly routes `stop_wireguard()` through `wireguard_run_action("stop")`. This follow-up is a checker-only correction with expanded ordering and dispatch assertions.
- XY-C1 firmware validation #52687528866 on the same SHA passed firmware notification source check step 27; its XY-C1 build step 58 was still running at last observation, with TRX verification and artifact upload pending. AI handoff contract run #52687528870 passed.
- The immediately preceding AdGuardHome checker fix passed in the same Process run at step 129 and in XY-C1 at step 27. Do not report a final firmware artifact until the build, TRX and upload steps actually complete.

Earlier work:
- USB/printer/shared helper: `a06872570c2cfb02ebd6fce115df4d96ba0ccebe` through `d0a7fc7d073959a6de600b0f7e63c7c5ecd22063`.
- VPN client `205d0417b8de4e6e78c23c97494dca89b67aa3bf`, follow-ups `c871c629ef09b1490f55c2c898119691881dc6fd`, `50d577e096a6cc39fcbf8ba6bd249635f65a72e6`.
- iNIC `3351295e1b996eabfc27478383a9c8421afa9564`; LAN-auth `bd03ef9871e3ac7e988c5860726cf6b5bd16a95d`.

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

## Exact first action for the next GPT

1. Inspect exact-head Process inventory, XY-C1 firmware validation and AI handoff Actions for the WireGuard checker correction committed after parent SHA 14e915f29b12fa9af0e5967d82796eec0ebfeef3. The parent Process run #52687528865 failed only at step 132 on a stale direct-eval assertion; the earlier firmware-notification checker passed.
2. Confirm the revised WireGuard helper ordering and stop/start/restart dispatch checks pass on the new exact SHA. Recheck XY-C1 run #52687528866: firmware notification step 27 passed, but Build XY-C1 step 58, TRX verification and artifact upload were still pending at the last observation. AI handoff #52687528870 passed on parent SHA 14e915f.
3. Continue caller-backed status-domain review only where a caller consumes errno-style results. Preserve FRP role authorization, protected-listener gates, firmware snapshots/postconditions, process tri-state, lifecycle locks and fail-closed teardown. Do not change void/fire-and-forget start_ddnsto().

## Mandatory handoff checkpoint

Every session must verify live main, frozen backup, relevant exact-head Actions, validation boundary and next task before ending. The checkpoint is mandatory; a document edit is conditional. If current facts and first action remain accurate, make no documentation-only commit.

## Before context exhaustion

Finish the current safe slice and commit atomically. Record pending run IDs and exact SHAs, continue independent work. Never claim unobserved tests, builds, firmware artifacts or hardware validation.

## Execution constraints

No feature branches, no PR-based development, no force-push, no partial multi-file commits, no frozen-backup writes. Re-fetch main before every write and reject stale expected SHA. Preserve architecture, safety, ABI and compatibility.
