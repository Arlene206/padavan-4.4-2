# Session Handoff

# Cross-session execution mandate

Continue as the same maintainer on live `main`. Startup recovery is complete; do not repeat completed audits. Use one atomic main commit per logical source/test/workflow milestone, with a complete Git tree and non-forced compare-and-swap against the exact parent SHA. Work source → regression → commit → exact-SHA Actions. Continue independent work while CI is pending. Do not ask the user what to do next.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; authorized branch `main`.
- Source baseline before the current caller-backed adapter slice: `23c6f49564f0e03fa14eebce20c0bc9e2971ce1b`; checker/docs repair parent: `8a5d65bc2af21f1919a6a73b17ea8e94f2fb5a51`.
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
- The DNS Forwarder checker now validates the action adapter instead of requiring direct eval in stop_dnsforwarder(). Exact-head AI handoff run #52683759219 on parent ad9ade9... PASS. Process lifecycle run #52683759148 completed FAIL later in the same shared checker: after the DNS assertion passed, it still expected direct AliDDNS eval although start_aliddns() correctly delegates to aliddns_run_action().
- Checker-only follow-ups: `9847301c17aa441233439cdaf0c1ff38f5b07148`, `252186e9e6780a59ea9d37adc3b0018196257c5e`, `ab55c59f4460f9fb3f5b5bca9e18d160887d2dcd`, `6bdf8fe8352d5eae9af5fc7ea7f409f1cda3ae45`, `b6380bfe0ff3d266f3f537beaa73eeb3b975f9a6`, `9c7e4199fb83081d29d3360da2e70af61bc8d49b`, `ff45dca531944d3e2aebc8562ada0ff6298f2ea4`.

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
- Exact SHA `8a5d65bc2af21f1919a6a73b17ea8e94f2fb5a51`: AI handoff docs run #52682659176 FAIL because the handoff heading omitted the validator-required word “the” (`## Exact first action for the next GPT

1. Inspect the exact-head Process lifecycle, Shadowsocks lifecycle and AI handoff Actions for this checker correction. Read failure logs; the parent-SHA Process lifecycle run #52683759148 failed on the now-corrected stale AliDDNS direct-eval assertion.
2. Confirm SCUT/MentoHUST helper dispatch, AliDDNS adapter contract, and Shadowsocks firmware-restore status adapter pass the existing GNU89/ASAN/UBSAN regression and source checks.
3. Continue the caller-backed audit for raw eval returns that feed errno-style boot or firmware-restore aggregators; preserve stop postconditions, listener authorization and lifecycle lock ownership. Do not change void/fire-and-forget start_ddnsto().

## Mandatory handoff checkpoint

Every session must verify live main, frozen backup, relevant exact-head Actions, validation boundary and next task before ending. The checkpoint is mandatory; a document edit is conditional. If current facts and first action remain accurate, make no documentation-only commit.

## Before context exhaustion

Finish the current safe slice and commit atomically. Record pending run IDs and exact SHAs, continue independent work. Never claim unobserved tests, builds, firmware artifacts or hardware validation.

## Execution constraints

No feature branches, no PR-based development, no force-push, no partial multi-file commits, no frozen-backup writes. Re-fetch main before every write and reject stale expected SHA. Preserve architecture, safety, ABI and compatibility.
