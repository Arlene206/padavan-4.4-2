# Cross-session execution mandate

## Current repository state

- Current `main` is `eec865fed1092bc94c05a6c681e0cd008809b7e3`. It is a workflow-filter-only child of production source commit `87a9c635b55405492d6da270ea9ea84e262ee325`; no firmware source changed between those SHAs. The next write must re-read `main`.
- Frozen `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`. Never modify it. Historical refs and PR #1 remain untouched.
- Main-only development. Build complete blobs and one tree/commit per logical slice, then non-force update with `expected_sha`. No force-push or partial per-file commits.
- No local full firmware checkout/toolchain or physical router is available. Exact Actions establish L3; physical hardware L4 is NOT VERIFIED.

## Active task checkpoint

### LAN DHCP IAPP restart retry

- Production commit `bb485b672e33aa95a5e75c4809f10a9ea0344602` adds a PID 1 incomplete-action marker after `iappd.sh restart` fails after a LAN DHCP lease commit. Unchanged RENEW retries; marker probe errors conservatively request retry; marker create/clear uses existing locked marker operations.
- GNU89 + ASan/UBSan policy compile and test passed. The first WAN DHCP callback attempt failed only due a same-line source-checker assumption; `9e7b5038e1fb7968edfa6ee0762734603de69f68` normalizes whitespace. Exact callback #53230337758 PASS; the later exact production-tree callback #53230949179 also PASS.

### DHCPv6 IA-PD withdrawal and expiry

- `b9340de` fixed accepted-Reply withdrawal: a confirmed clean address miss publishes the empty `lan_addr6` sentinel only inside checked native-DHCPv6 + automatic-LAN mode.
- `26a609201a11f354bef6295341c0a46e31c3e91a` completes natural valid-lifetime expiry reconciliation: the timer queues a retryable LAN-only callback, preserves DHCPv6 DNS state, fences by interface/generation, retries prefix deletion/callback delivery, and cancels stale work after lease refresh.
- DHCPv6 IA retry #53228074854 PASS and XY-C1 #53228074826 SUCCESS on `26a6092`.

### WAN SYN-cookie and early TCP sysctl error handling

- `3dfee9166c8de6ce8f7318456feb3f47f6e6f3bf` changed WAN startup to use `nvram_get_checked()` + `rc_network_sysctl_parse_syncookies_status()`; malformed, signed, whitespace, out-of-domain, overflow and backend-error values now fail closed before WAN side effects. Checker-only descendants: `e09cfd`, `03d36d6`, `43a31a9`, `5c707a1`, `b526cd2`.
- Production commit `87a9c635b55405492d6da270ea9ea84e262ee325` fixed early boot TCP tweak error handling. `write_tcp_tweak()` now captures the raw write errno before diagnostics and restores it after logging. `rc_tcp_tweaks_apply()` captures each operation's errno and restores the first raw `-1` cause after attempting later independent writes. New GNU89 regression cases verify first-ENOSPC preservation across a later EIO and EIO fallback when errno is missing.
- The WAN-route workflow path filters were corrected in `eec865fed1092bc94c05a6c681e0cd008809b7e3`; it adds the new init/TCP policy/test inputs to both push and pull_request filters. This workflow-only commit is the current main head.

## Exact-SHA verification boundary

- Production source SHA `87a9c635b55405492d6da270ea9ea84e262ee325`:
  - XY-C1 #53230949191 completed SUCCESS: Build XY-C1, TRX verification and artifact upload all PASS. Artifact #18438179967, `XY-C1-firmware-87a9c635b55405492d6da270ea9ea84e262ee325`, 13,101,467 bytes.
  - Wireless DBDC #53230949258 completed SUCCESS on both boards. JCG-Q10Pro/MT7915 artifact #18438915643 (18,557,294 bytes); JCG-836PRO/MT7615 artifact #18438855749 (21,690,532 bytes). Both Build, binary/TRX verification and artifact upload passed.
  - WAN DHCP callback #53230949179 PASS. AP/router consumer #53230949494, daemon-readiness #53230949150, WAN teardown #53230949176, miniupnpd #53230949343, USB identity #53230949341, HTTPD #53230949197, DNSMasq #53230949174, firewall startup #53230949122, process inventory #53230949404, XUPnPD #53230949183, storage hotplug #53230949410, process lifecycle #53230949098 and NVRAM transaction audit #53230949127 all PASS.
  - WAN route #53230949322 initially FAILED at the path-filter contract because the new source/test paths were present only in push filters. This was corrected without changing firmware source in `eec865f`.
- Workflow-only descendant `eec865fed1092bc94c05a6c681e0cd008809b7e3`:
  - WAN route #53231096220 PASS, including network sysctl regression, early TCP tweaks regression, WAN VLAN contract and static source checker.
  - AI handoff documentation #53231096225 PASS; workflow size guard #53231096215 PASS; HTTPD security #53231096218 PASS.
- Current firmware source tree is L3 VERIFIED on `87a9c63`: XY-C1 Build + TRX + artifact and both DBDC board Build + TRX + artifacts succeeded. `eec865f` changes workflow filters only. Physical router L4 is NOT VERIFIED.

## Exact first action for the next GPT

1. Read live `main` and verify the frozen backup is still `72f4f157a084f8184b9597ca5bf334b8080e5807`.
2. Do not repeat the DHCPv6 expiry/withdrawal, IAPP retry, strict SYN-cookie parser or early TCP errno fixes; the production source tree has exact-SHA L3 and host/Actions validation.
3. Continue a distinct P1 network/wireless/router-state or RC/PID 1 lifecycle defect only when a complete caller/state/error path demonstrates it. Trace the transition and cleanup, then add a focused GNU89 regression and source contract.
4. Keep any new source change atomic, update `main` with expected-SHA and force=false, then inspect exact-head Actions. PENDING never blocks independent work.
5. L4 remains a physical-router task; never claim it without device evidence.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.

Every session MUST inspect the live repository state and relevant exact-head Actions before ending. A relevant exact-head Action changing from PENDING to PASS/FAIL is checkpoint information. If all checkpoint facts and the first action are already accurate, explicitly conclude the check with no file change and no commit. In particular, do not create a no-op commit.

## Continuous execution mandate

- Follow one atomic main commit per logical source slice, with tests and exact-head Actions.
- PENDING never blocks independent work; diagnose FAIL from the first causal step.
- Before context exhaustion, complete the safe current slice and record the exact main SHA, relevant tests, CI state and next first action.
- Keep compatibility, architecture, first-error semantics and GNU89 constraints.
- Never invent tests, commits, builds, firmware artifacts or hardware results; preserve the frozen backup and historical archives.
