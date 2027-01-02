# Cross-session execution mandate

## Repository checkpoint

- This handoff is based on live `main` checkpoint `f921b1bc5a324f7dc0295f27d22e7c8ef2432143`. This update is one atomic child containing a checker correction and synchronized relay/roadmap/log; read the live ref before the next change.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`. Never modify it. Historical refs and PR #1 remain untouched.
- Work on `main` only. Create complete blobs/tree/commit, then non-force update with `expected_sha`. Never force-push or create partial per-file commits.
- No local full firmware checkout/toolchain or physical router is available. Do not claim local full builds or hardware L4.

## Completed source slices

### DHCPv6 IA-PD expiry and withdrawal

- `b9340de` fixed accepted-Reply withdrawal: a confirmed clean address miss publishes the empty `lan_addr6` sentinel only within checked native-DHCPv6 + automatic-LAN mode.
- `26a609201a11f354bef6295341c0a46e31c3e91a` completed natural valid-lifetime expiry reconciliation: the IA-PD timer queues a retryable LAN-only callback; it preserves DHCPv6 DNS state, is fenced by the existing interface/generation contract, retries prefix deletion/callback delivery, and cancels stale expiry work after successful lease refresh.
- Exact DHCPv6 IA publication / delegated-prefix retry #53228074854 PASS and XY-C1 #53228074826 SUCCESS on `26a6092`.

### WAN SYN-cookie startup policy

- `3dfee9166c8de6ce8f7318456feb3f47f6e6f3bf` corrected `start_wan_internal()`: it now uses `nvram_get_checked()` plus `rc_network_sysctl_parse_syncookies_status()`, rejecting malformed, signed, whitespace-prefixed, out-of-domain, overflow and backend-error values before WAN side effects. The old truthiness coercion was removed. Existing GNU89 regression covers the strict 0/1 domain and read failures.
- Follow-up checker/workflow fixes are in `e09cfd`, `03d36d6`, `43a31a9`, `5c707a1`, and `b526cd2`; these corrected stale assertions, not firmware behavior.
- WAN DHCP callback #53229811709 and WAN route #53229811703 PASS on checker/workflow descendant `b526cd2`. Direct XY-C1 on `3dfee` stopped at a stale source-checker marker before Build; source was not yet L3-verified then. Current XY-C1 #53229938523 is building the descendant production tree and is the relevant Build/TRX/artifact gate.

### LAN DHCP post-commit IAPP restart retry

- Production commit `bb485b672e33aa95a5e75c4809f10a9ea0344602` adds a dedicated marker in PID 1's incomplete-action directory when `iappd.sh restart` fails after a LAN DHCP lease commit. A later unchanged RENEW retries the restart; unreadable marker state conservatively requests retry; marker update/cleanup uses the existing locked marker operations. Policy regression covers unchanged renew, lease/route changes, BOUND events and failed marker probes.
- Source and GNU89/ASan/UBSan policy compile/run steps passed in WAN DHCP callback run #53229938505, but the job FAILED at `scripts/check_lan_dhcp_deconfig.py:979`: it expected a same-line assignment while C deliberately wraps the call. This is a checker-only false failure, not an observed runtime/unit-test failure.
- This commit compares whitespace-compacted source. Exact-head WAN DHCP Actions after this checker correction are the immediate validation item.

## Exact-SHA evidence and pending gates

- On `b526cd2`: WAN DHCP callback #53229811709 PASS; WAN route #53229811703 PASS; HTTPD #53229811850 PASS; workflow-size #53229811756 PASS. The XY-C1 check on this checker-only descendant skipped the target build, so it is not L3 evidence.
- On IAPP production checkpoint `bb485b6`: WAN route #53229938578 PASS; HTTPD #53229938604 PASS; Firewall Startup #53229938545 PASS; WAN DHCP callback #53229938505 FAILED only at the formatting-sensitive assertion above.
- Pending on the same production checkpoint at last poll: XY-C1 #53229938523; both-board Wireless DBDC #53229938738; Process lifecycle #53229938783; NVRAM transaction audit #53229938547. Treat as PENDING until polled again; this docs/checker descendant does not change their production inputs.
- AI handoff documentation check #53230088710 PASS on preceding handoff revision `f921b1b`. This atomic documentation/checker update triggers a fresh documentation check.
- Physical-router L4 remains NOT VERIFIED.

## First actions for the next session

1. Read live `main` and verify the frozen backup still equals `72f4f157a084f8184b9597ca5bf334b8080e5807`.
2. Poll exact-head WAN DHCP callback and AI handoff checks for this checker/docs commit. Confirm the whitespace correction removes the false failure; inspect logs if not.
3. Poll XY-C1 #53229938523 and DBDC #53229938738 on production checkpoint `bb485b6` through final Build, TRX and artifact results. Poll Process #53229938783 and NVRAM #53229938547 too.
4. Do not redo DHCPv6 IA-PD expiry/withdrawal or strict SYN-cookie fixes. Once IAPP validation is clean, continue a distinct P1 network/wireless/router-state consistency or RC/PID 1 service-lifecycle defect.
5. Keep each logical task atomic and use expected-SHA, non-forced updates. Update this handoff before context exhaustion with exact SHA and CI state.

## Continuous execution rules

- PENDING never blocks independent work; diagnose FAIL from the first causal step.
- Keep first-error semantics, compatibility and GNU89 constraints. Add focused regression coverage for confirmed source defects.
- Exact-SHA Actions are the evidence gate. L3 requires Build + TRX + artifact on one exact production SHA; L4 requires actual router testing.
- Preserve archival files and the frozen backup. Never invent test, commit, build, artifact or hardware results.
