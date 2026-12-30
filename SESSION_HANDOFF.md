# Session Handoff

# Cross-session execution mandate

Continue as the same maintainer on live `main`. Startup recovery is complete; do not repeat completed audits. Use one atomic main commit for each logical source/test/workflow milestone, created from a complete Git tree and pushed with a non-forced compare-and-swap against the exact parent SHA. Work source → regression → commit → exact-SHA Actions. Continue independent work while CI is pending. Do not ask the user what to do next.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; authorized development branch: `main`.
- Parent before the AliDDNS lifecycle fix: `b6380bfe0ff3d266f3f537beaa73eeb3b975f9a6`; resolve resulting SHA from live `refs/heads/main`.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; read-only forever.
- PR #1 remains closed and unmerged; not a development target.
- Preserve GNU89, uClibc/MIPS, ABI, board compatibility, runtime order and firewall/listener safety invariants.
- Latest production-source work in this task is the AliDDNS wait-status correction created below this handoff; do not assume build/hardware validation.

## Active task

Caller-backed audit of service launcher status propagation. `rc_service_eval_failure_errno()` in `trunk/user/rc/src/service_start_status.h` converts child wait failures to errno-style service results: ordinary exits 1, 17, 127 and 255 map to EIO.

Recent affected wrappers:
- `794fa26afff8af1137a7ac99d9d65b8a47370ebb`: SQM stop/start/restart.
- `c763b770659abec178c8567b10864a3f85ddc09d`: WireGuard stop/start/restart, retaining checked enable and remote-listener authorization.
- `f91c05a3849d6574f8105112c9525836da5a2020`: DNS Forwarder stop/start/restart.
- `9fc47d934f27a885da6bad5978d4036225db38a3`: Adbyby stop/start/restart/update, retaining protected-listener authorization and script serialization.
- This AliDDNS fix normalizes all stop/start/restart launchers and fixes the earlier partial normalization bug: start had calculated/restored the errno but returned the raw wait status. Checked `aliddns_enable` gating remains intact and restart still delegates one serialized shell transaction.
- `9847301c17aa441233439cdaf0c1ff38f5b07148`: DNS checker's newline-marker escape fix.
- `252186e9e6780a59ea9d37adc3b0018196257c5e`: Firewall revocation and PID1 checker contracts updated for SQM/WireGuard adapters.
- `ab55c59f4460f9fb3f5b5bca9e18d160887d2dcd`: Adbyby restart checker expects normalized action adapter.
- `6bdf8fe8352d5eae9af5fc7ea7f409f1cda3ae45`: repaired handoff schema after AI docs validation.
- `b6380bfe0ff3d266f3f537beaa73eeb3b975f9a6`: Firewall Adbyby listener source contract updated to use the new Adbyby action adapter.

Earlier work remains on main:
- USB/printer and shared helper: `a06872570c2cfb02ebd6fce115df4d96ba0ccebe` through `d0a7fc7d073959a6de600b0f7e63c7c5ecd22063`.
- VPN client: `205d0417b8de4e6e78c23c97494dca89b67aa3bf`, checker follow-ups `c871c629ef09b1490f55c2c898119691881dc6fd` and `50d577e096a6cc39fcbf8ba6bd249635f65a72e6`.
- iNIC: `3351295e1b996eabfc27478383a9c8421afa9564`; LAN-auth: `bd03ef9871e3ac7e988c5860726cf6b5bd16a95d`.

## Verification boundary

- SQM SHA `794fa26...`: SQM lifecycle #52679955825 PASS; workflow-size #52679955847 PASS. PID1 #52679956585 was a stale source-contract failure later corrected in #252186e.
- WireGuard SHA `c763b77...`: WireGuard #52680098519 PASS, SQM #52680098047 PASS, process inventory #52680098251 PASS, size guard #52680098236 PASS. Firewall #52680098455 was a stale direct-eval checker failure; subsequent fix in #252186e was then exposed to a second stale Adbyby assertion on that earlier SHA.
- DNS SHA `f91c05a...`: size guard #52680219153 PASS; Adbyby host/config #52680218440 PASS; WireGuard #52680219131 later PASS; DNS #52680219197 was queued/in progress at last previous inspection.
- DNS checker SHA `9847301...`: DNS #52680351412 queued at last inspection.
- Adbyby SHA `9fc47d9...`: initial #52680557059 failed only at old final checker assertion after shared GNU89 ASan/UBSan and extensive Adbyby shell suites passed. Checker corrected in #ab55.
- `ab55c59...`: Adbyby #52681203274 PASS; its AI handoff run #52681203291 was cancelled/superseded.
- `252186e...`: PID1 queue #52681091822 PASS. Firewall #52681091757 initially failed first due stale Adbyby checker; later fixed in #b638. AI handoff #52681091834 failed due missing handoff schema; fixed in #6bdf.
- `6bdf8fe...`: AI handoff #52681354944 PASS.
- `b6380bf...`: AI handoff #52681444782 PASS; Firewall Startup #52681444822 PASS; several MiniUPnP safety workflows also PASS (IDs #52681444824, #52681444776, #52681444712, #52681444696, #52681444778, #52681444798). Current AliDDNS fix is expected to run its workflow on a fresh SHA.
- No local full checkout, MIPS firmware build, image validation or hardware L3/L4 is claimed. Sanitizer and shell tests referenced above were executed by Actions only.

## Exact first action for the next GPT

1. Fetch live main and inspect the exact-SHA AliDDNS signed API transport workflow, process-lifecycle integration, AI handoff and workflow-size checks for the latest commit. Read the causal first failed step log if any failure appears.
2. Recheck the current tip's Firewall Startup run and exact older DNS/SQM/WireGuard runs without inferring across SHAs.
3. Continue caller-backed review of direct `eval()` service wrappers only where their consumers demonstrably expect errno-style service status. Current promising candidates: Shadowsocks / firmware restore, vlmcsd and iperf3 protected listener starts, and the SCUT/MentoHUST notification paths. Do not change void/fire-and-forget APIs such as `start_ddnsto()`. Inspect each caller before modifying.

## Mandatory handoff checkpoint

Every session must verify live main, frozen backup, relevant exact-head Actions, validation boundary and the next concrete task before ending. The checkpoint is mandatory; a document edit is conditional. If current facts and the first action remain accurate, make no documentation-only commit.

## Before context exhaustion

Finish the current safe slice, update related regression/workflow integration and commit atomically. If CI remains PENDING, record run ID and exact SHA, continue independent work, and leave one precise next action. Never claim tests, commits, build artifacts, firmware validation or hardware checks that were not actually performed.

## Execution constraints

No feature branches, no PR-based development, no force-push, no partial multi-file commits and no writes to the frozen backup. Re-fetch main before every write and reject stale parents. Preserve existing safety, architecture, compatibility and required tests.
