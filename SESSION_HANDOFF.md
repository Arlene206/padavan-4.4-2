# Session Handoff

# Cross-session execution mandate

Continue as the same maintainer on live `main`. Startup recovery is complete; do not repeat completed audits. Use one atomic main commit per logical source/test/workflow milestone, with a complete Git tree and non-forced compare-and-swap against the exact parent SHA. Work source → regression → commit → exact-SHA Actions. Continue independent work while CI is pending. Do not ask the user what to do next.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; authorized branch `main`.
- Main HEAD before this follow-up: `606aba9c9d4ce1c24e446747b3bcda5f6b83a939` (`fix(rc): normalize launcher wait statuses before rollback`). This checker-only follow-up removes an overbroad whole-function negative assertion that rejected valid errno-style probe statuses after the launcher path had already been checked.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; read-only.
- PR #1 closed/unmerged.
- Preserve GNU89, uClibc/MIPS, ABI, board compatibility, runtime order and firewall/listener security. No full local checkout, MIPS firmware build or hardware validation is claimed.

## Active task

Caller-backed audit of errno-style service launcher returns. `rc_service_eval_failure_errno()` converts child wait failures to errno-style errors (ordinary exits 1/17/127/255 map to EIO unless a real operation errno was captured).

Production fixes completed:
- `794fa26afff8af1137a7ac99d9d65b8a47370ebb`: SQM lifecycle.
- `c763b770659abec178c8567b10864a3f85ddc09d`: WireGuard lifecycle with authorization gates.
- `f91c05a3849d6574f8105112c9525836da5a2020`: DNS Forwarder lifecycle.
- `9fc47d934f27a885da6bad5978d4036225db38a3`: Adbyby lifecycle.
- `53e16074bcc0b072c0b925ea8403581401d219d6`: AliDDNS lifecycle; corrected a path that restored errno but returned raw start status.
- `3366a371d801ef10493496244349c5734eeb4443`: AdGuardHome stop/start/restart preserving firewall containment, config gate, protected listener authorization and atomic script restart.
- Current optional-daemon fix normalizes vlmcsd/iperf3 start action statuses while preserving process-presence and stop/restart fail-closed policies.
- Current source slice normalizes SCUT and MentoHUST start/restart shell wait statuses through `services_eval_script_action_status()` before boot aggregation or notification handling. It also normalizes the Shadowsocks firmware-restore launcher result while preserving the local-only shell success mapping and the subsequent process-presence postcondition check.
- Caller-backed review found `start_ttyd_with_mode()` normalized `errno` after a failed `eval()` but returned the raw positive shell exit status. Since `start_services_once()` passes positive statuses through `rc_service_start_status_with_errno()` before consulting the captured errno, a shell exit such as 37 was misreported instead of EIO. The current slice returns the normalized errno-style status.
- FRP audit found `start_frp()` and `restart_frp()` mapped and restored `failure_errno` after a launch/authorization failure, but still returned raw `status`. `firmware_update_start_frp()` feeds the start result into `firmware_update_service_restore_group_postcondition_status()`, so shell exit codes could leak into the FRP rollback status. Both functions now return normalized errno-style failures and zero on success.
- The DNS Forwarder checker now validates the action adapter instead of requiring direct eval in stop_dnsforwarder(). Exact-head AI handoff run #52683759219 on parent ad9ade9... PASS. Process lifecycle run #52683759148 completed FAIL later in the same shared checker: after the DNS assertion passed, it still expected direct AliDDNS eval although start_aliddns() correctly delegates to aliddns_run_action().
- Checker-only follow-ups: `9847301c17aa441233439cdaf0c1ff38f5b07148`, `252186e9e6780a59ea9d37adc3b0018196257c5e`, `ab55c59f4460f9fb3f5b5bca9e18d160887d2dcd`, `6bdf8fe8352d5eae9af5fc7ea7f409f1cda3ae45`, `b6380bfe0ff3d266f3f537beaa73eeb3b975f9a6`, `9c7e4199fb83081d29d3360da2e70af61bc8d49b`, `ff45dca531944d3e2aebc8562ada0ff6298f2ea4`.

Current exact-head checkpoint:
- Process lifecycle regression run #52690273071 on SHA `670d6505f677a927de272003ce5a0ae453ce90e5` failed only at step 91 in `check_optional_app_start_status.py`: the checker verified a normalized launcher rollback call and then used an overbroad whole-function negative search that also rejected later, valid errno-style probe statuses. This commit narrows the check to the launcher-failure call and removes similarly overbroad negatives in the new source integration block; no production C changes.
- Main source commit `606aba9c9d4ce1c24e446747b3bcda5f6b83a939` normalized child wait-status leaks in watchdog, GPIO, networkmap, telnetd, sshd, HTTPD, DNSMasq start/restart, MiniUPnP, Inadyn, OpenVPN server/client and multi-WAN PPPoE cleanup. It added source-contract assertions in `check_process_lifecycle_integration.py`; exact-SHA Actions were not visible at first query.
- XY-C1 firmware validation on prior SHA `1e99c0274eae382192d449edd755e99f2fcebb42` subsequently completed successfully (the earlier status had shown step 58 still running). Its build/TRX workflow passed. On `1e99c`, Process inventory and AI handoff passed; Process aggregate was cancelled before starting. PID1 notification queue and USB storage hotplug had reported independent failures and still need their logs examined before any claim they are code regressions.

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

1. Inspect exact-SHA Process lifecycle, Process inventory, AI handoff and XY-C1 Actions for the latest commit. Confirm the normalized rollback source assertions execute after the optional-daemon check and distinguish launcher wait status from valid positive probe errno.
2. If the Process checker completes, review the XY-C1 MIPS link, image build, TRX validation and artifact upload as separate gates. Do not infer an image artifact from a successful source checker or RC link.
3. Continue the raw `eval()` wait-status caller audit and inspect the PID1 notification queue and USB hotplug failure logs from the previous SHA before attributing them to a source change.

## Mandatory handoff checkpoint

Every session must verify live main, frozen backup, relevant exact-head Actions, validation boundary and next task before ending. The checkpoint is mandatory; a document edit is conditional. If current facts and first action remain accurate, make no documentation-only commit.

## Before context exhaustion

Finish the current safe slice and commit atomically. Record pending run IDs and exact SHAs, continue independent work. Never claim unobserved tests, builds, firmware artifacts or hardware validation.

## Execution constraints

No feature branches, no PR-based development, no force-push, no partial multi-file commits, no frozen-backup writes. Re-fetch main before every write and reject stale expected SHA. Preserve architecture, safety, ABI and compatibility.
