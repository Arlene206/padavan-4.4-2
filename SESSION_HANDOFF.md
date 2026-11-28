# Session Handoff

## 2026-11-28 — Remove predictable SmartDNS route include paths

- Repository: Arlene206/padavan-4.4-2; continue on main only.
- Frozen backup backup/pre-plugin-overhaul-2026-11-14 remains at 72f4f157a084f8184b9597ca5bf334b8080e5807. Do not modify or retarget it.
- QDMA TSO page mapping lifetime fix is on main at 3bd07f61726594745185a412b7a9554548088456. Per-descriptor DMA address/length state is released exactly once on rollback, completion or post-reset teardown.
- Process-pattern caller-PID exclusion was committed at 6479f03; exact Process inventory #46197993339, Process lifecycle #46197993453, DNS Forwarder #46197993282, iperf3 #46197993288 and DDNSTO #46197993290 completed SUCCESS.
- AdGuardHome procfs enumeration and fixture repair are on main through 5c46f3af6d08cb0f044e45a55e658244692543ec. Exact-SHA AdGuard config-security #46198653246, Process inventory #46198653302 and AI handoff #46198653281 all completed SUCCESS. XY-C1 #46198653205 completed host-only validation SUCCESS; production Build XY-C1, Verify TRX and artifact upload were SKIPPED because no firmware production input changed. This is not L3 firmware verification.
- Last fully proven L3 firmware checkpoint remains 9a89a0dd330593e611fe0a6086195bfd04d608bc, including Build, TRX and artifact upload on that exact SHA (artifact 15283731502). Do not transfer that result to newer SHAs.
- No local checkout or local shell execution is available in this API-only session. Physical router behavior is NOT VERIFIED.

## Current repository state

- Current main before this source slice: 5c46f3af6d08cb0f044e45a55e658244692543ec. Re-fetch live main before later writes; use one complete tree/commit and force:false expected-SHA update.
- SmartDNS Get_sdns_conf() used root-writable redirections to fixed /tmp/whitelist.conf and /tmp/blacklist.conf. An unprivileged local actor could pre-create either name as a symlink to a root-writable target; the subsequent : > path would follow and truncate the target.
- This source slice removes both predictable files and appends whitelist-ip/blacklist-ip directives directly to the existing private mktemp SmartDNS staging config. This keeps directive ordering and avoids all filesystem operations on attacker-predictable route include names.
- Added a shell regression that plants symlinks at the former fixed names, invokes the real extracted Get_sdns_conf(), verifies the sentinel targets and symlinks remain intact, and checks that both directive classes are emitted inline. Updated the source-contract checker; the existing dnsmasq-lifecycle workflow already triggers on the SmartDNS source, regression and checker paths.
- The AdGuardHome source and fixture are not reopened by this slice; its exact-SHA config-security, process-inventory and AI tests are green. XY-C1 on 5c46 was host-only and did not build a TRX.

## Active task

- Inspect exact-SHA DNSMasq/SmartDNS lifecycle regression and AI handoff checks for this route-file symlink fix. Diagnose any first failure from its job log and repair it atomically.
- PENDING firmware or independent workflow jobs do not block other safe tasks. Do not claim L3 on the host-only XY-C1 run.
- After the SmartDNS gate passes, continue the stability/security queue in a subsystem not recently audited. Do not repeat USB hotplug, PID1 SIGCHLD, LAN DHCP, caller-PID process matching, AdGuardHome procfs inventory or QDMA idle-wait work without new evidence.

## Verification boundary

- L1: root no longer writes route directives to predictable /tmp/whitelist.conf or /tmp/blacklist.conf; it writes into the private config stage.
- L2: symlink-clobber regression and source checker are added but have not yet run on the new exact SHA. The dnsmasq-lifecycle workflow watches all changed paths.
- L3: only 9a89a0d has full Build XY-C1 + Verify TRX + artifact verification. The 5c46 run was host-only; this SmartDNS slice needs its own same-SHA firmware build only if production input path filters trigger it.
- L4: physical router behavior and DNS resolution under actual concurrent config updates are NOT VERIFIED.

## Exact first action for the next GPT

1. Fetch live main and inspect the exact-SHA DNSMasq lifecycle regression, AI handoff and process inventory statuses for this commit.
2. On a failing SmartDNS shell assertion, inspect the failing test line and job log; repair the test or production source based on the causal error, not by weakening the guard.
3. Once green, select the next concrete unaudited stability/security bug and continue implementation.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect live repository state and compare it with this handoff. Verify source baseline, active task, exact-head Actions, validation boundary, blockers and exact first action. If those facts are already accurate, do not make a documentation-only commit.

## Cross-session execution mandate

The execution rule is one atomic main commit per logical task: create all changed blobs, one complete Git tree and one commit, then update main with force:false and the expected parent SHA. Never publish partial per-file commits. Preserve the frozen backup and executable file modes.

Before context exhaustion, finish a safe bounded source slice, publish its atomic commit, inspect Actions for that exact SHA and leave the next GPT an accurate first action. PASS continues; FAIL requires causal diagnosis and repair; PENDING permits independent work without waiting. Never fabricate tests, commits, Actions results, firmware artifacts, target builds or physical-device checks.
