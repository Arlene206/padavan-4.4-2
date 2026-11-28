# Session Handoff

## 2026-11-28 — Require complete procfs inventory for AdGuardHome lifecycle state

- Repository: Arlene206/padavan-4.4-2; continue on main only.
- Frozen backup backup/pre-plugin-overhaul-2026-11-14 remains at 72f4f157a084f8184b9597ca5bf334b8080e5807; do not modify or retarget it.
- QDMA TSO page-mapping lifetime fix is on main at 3bd07f61726594745185a412b7a9554548088456. It stores exact DMA address/length metadata per TX descriptor and releases each successful map once on rollback, completion or post-reset teardown.
- Exact-SHA 3bd07f6 Switch CLI #46197352482, AI handoff #46197352497, Process inventory #46197352487 and NVRAM #46197352485 all passed. XY-C1 #46197352507 was still IN_PROGRESS at Build XY-C1; TRX and artifact upload pending. Last proven L3 checkpoint is 9a89a0dd330593e611fe0a6086195bfd04d608bc only (artifact 15283731502).
- Parent main 6479f037ec126cb7b1c70cc2bdfc25c8352ec4d0 excluded caller PID from shared process-pattern procfs fallback. Its Process inventory #46197993339 and Process lifecycle regression #46197993453 later completed SUCCESS; DNS Forwarder #46197993282, iperf3 #46197993288 and DDNSTO #46197993290 completed SUCCESS. XY-C1 #46197993295 remained IN_PROGRESS at last observation.
- AI handoff #46197993367 on 6479f03 failed because the cross-session section lacked literal "one atomic main commit". That exact invariant was restored in c2358f4; exact-SHA AI handoff #46198089703 on c2358f4 passed.
- No local checkout or local shell execution is available in this API-only session. Physical router behavior is NOT VERIFIED.

## Current repository state

- Base main SHA for this source slice: c2358f4e8a721284fac4f0f9d07fc0070408b0c0. Re-fetch live main before every later write and use force:false expected-SHA update.
- AdGuardHome process discovery currently treats pidof output as exhaustive and a readable /proc/1/stat as proof of ABSENT. A BusyBox pidof omission can permit duplicate startup or resolver/firewall cleanup while the managed daemon remains live.
- This source slice adds complete numeric procfs enumeration, strict PID/stat parsing and exact executable/config/workdir/argv/start_time identity checks. Two clean scans are required before ABSENT is authoritative. The first exact-SHA shell regression exposed a stale fake `/proc` fixture, not a launcher syntax error; this commit makes the stopped fixture accurately remove all fake PID directories.
- Tests cover a live daemon omitted by pidof, an incomplete numeric proc entry and a failed/partial ls listing. Duplicate startup must be refused; stop must signal only the validated procfs PID.
- Exact-SHA Process inventory #46198464369 completed SUCCESS. AI handoff #46198464362 completed SUCCESS. AdGuard config-security #46198464364 FAILED in the shell regression after the earlier config, DNS and lifecycle subtests passed; launcher `sh -n` passed. The failure was the detached-startup aggregate: the old fake pidof fixture modeled `stopped` without removing a procfs PID left by the immediately preceding stuck-daemon case. The new scanner correctly found that stale fake live PID, so the fixture must clean directories whenever state is stopped. XY-C1 #46198464511 remains IN_PROGRESS; Build/TRX/artifact pending.

## Active task

- Validate the AdGuardHome full-procfs process inventory implementation with the exact-SHA config-security workflow, Process inventory workflow and XY-C1 firmware workflow.
- Diagnose the first causal failure if any. PENDING does not block independent implementation.
- After gates pass, continue P1 stability/security work in an unaudited subsystem. Do not repeat USB hotplug, PID1 SIGCHLD, LAN DHCP, iperf3, QDMA idle-wait or PR #1 preservation without new evidence.

## Verification boundary

- L1: complete numeric procfs scan; per-PID stat prefix/state/start_time validation; exact executable, config/workdir argv and start_time identity; two complete scans before ABSENT.
- L2: 10b2 AdGuard config-security #46198464364 failed only at the combined detached-startup postcondition block; individual earlier subtests all passed and shell syntax passed. Process inventory #46198464369 and AI handoff #46198464362 passed. The stopped-fixture correction in this follow-up needs a fresh exact-SHA config-security and process-inventory run.
- L3: parent 3bd07f6 XY-C1 Build/TRX/artifact was still pending at last observation. No firmware validation claim for this commit until Build XY-C1, Verify TRX and artifact upload all PASS on this identical SHA.
- L4: process race behavior, DNS/firewall stop behavior and sustained operation on physical hardware are NOT VERIFIED.

## Exact first action for the next GPT

1. Inspect the exact-SHA AdGuard config-security rerun for the stopped-fixture correction and process inventory Actions; diagnose any remaining failure.
2. Recheck XY-C1 #46198464511 on 10b2 for Build, TRX and artifact. Do not transfer its result to the fixture-only follow-up SHA.
3. Once exact-SHA host gates pass, proceed to another concrete unaudited P1 stability/security item.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect live repository state and compare it with this handoff. Verify source baseline, active task, exact-head Actions, validation boundary, blockers and exact first action. If all facts are already accurate, do not create a no-op commit.

## Cross-session execution mandate

The cross-session rule is one atomic main commit per logical source task: create every changed blob, one complete Git tree and one commit, then update main with force:false and the expected parent SHA. Never publish partial per-file commits. Preserve the frozen backup and executable modes.

Before context exhaustion, finish a bounded safe source slice, publish the atomic commit, inspect Actions for that exact SHA, and leave the next GPT an accurate first action. PASS continues; FAIL requires causal diagnosis and repair; PENDING permits independent work without waiting. Never fabricate tests, commits, Actions, firmware artifacts, target builds or physical-device checks.
