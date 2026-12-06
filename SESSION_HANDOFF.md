## Current repository state

- Current main parent for this legacy-status follow-up: `f481bb85f7d8193da7429e56e7c50f8c2d0b3cf5`. The PPP/L2TP WAN status tri-state fix and neutral Unknown rendering are in `b912884a8e3af89de40248523147c1b45363f424`; its corrected exact-main HTTPD suite and PPP-specific GNU89/source/UI/path regression PASS in HTTPD #47636385054 on descendant `f481bb85f7d8193da7429e56e7c50f8c2d0b3cf5`.
- AI handoff #47636385037 and workflow-size #47636385064 PASS on `f481bb85f7d8193da7429e56e7c50f8c2d0b3cf5`. Exact XY-C1 #47636385017 for the PPP source was still in progress at last inspection; Build/TRX/artifact results must be checked separately.
- This source follow-up changes the only remaining legacy `pids()` call in `web_ex.c`: the registered `pdnsd_status` ASP hook now preserves UNKNOWN via `httpd_process_status_code(pids_presence("pdnsd"))`. The current `Shadowsocks.asp` page does not invoke `pdnsd_status`; this preserves the registered hook for older/custom templates without claiming a current page/UI change. Main commit: THIS COMMIT.
- The seven-VIF aggregate correction is PASS in exact-main Wireless #47634299283. MLME display/LED is L3 VERIFIED on `7a56680cef167907a6422c32f5e811c8c7427e41` (XY-C1 #47633450798 Build/TRX/artifact PASS); WDS1–WDS3 selector is L3 VERIFIED on `e1c9598829175dd731116ad6b4f8bf076d00b4fc` (XY-C1 #47632605309 Build/TRX/artifact PASS).
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`, read-only. Main-only, atomic Git trees/commits, expected-SHA updates, no branches/PRs/force-push.

## Active task

1. Ensure every registered HTTPD service-status hook uses tri-state process inventory rather than the fail-closed duplicate-launch adapter. The PPP/L2TP `wanlink_hook()` conversion is already covered and exact HTTPD regression PASS; this commit converts the final `pids()` call in `web_ex.c`, the legacy `pdnsd_status` hook.
2. The default Shadowsocks page uses dns2tcp/dnsproxy status and does not invoke `pdnsd_status`; preserve the registered ASP hook for older/custom templates while correcting its return contract. Extend the existing source checker to forbid reintroducing `pids()` here.
3. Validate THIS COMMIT through exact-head HTTPD/AI/workflow-size and XY-C1 runs. Do not claim L3 without Build XY-C1, TRX verification and artifact upload all passing for this source SHA.

## Verification boundary

- PPP WAN tri-state policy C regression and source/UI/path contract: PASS in HTTPD #47636385054 on exact source SHA `f481bb85f7d8193da7429e56e7c50f8c2d0b3cf5`; the entire HTTPD Authentication/Security workflow also completed PASS.
- AI handoff #47636385037 and workflow-size guard #47636385064 PASS on `f481bb85f7d8193da7429e56e7c50f8c2d0b3cf5`.
- XY-C1 #47636385017 is the same-source firmware validation for the PPP code; its current/terminal Build, TRX and artifact statuses still need inspection. This PDNSD follow-up has its own exact-head validation pending.
- Seven-VIF Wireless #47634299283 PASS; MLME and WDS production source L3 proofs remain as above. Hardware/router L4 NOT VERIFIED.

## Exact first action for the next GPT

Fetch live main and exact-head push Actions for THIS COMMIT. Inspect the PDNSD hook contract and full HTTPD job, then verify the XY-C1 run for THIS COMMIT reaches Build XY-C1, TRX verification and artifact upload PASS. Also close the outstanding PPP source L3 check from #47636385017; do not treat HTTPD host validation as firmware evidence. Continue with a distinct caller-backed issue.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect live repository state and exact-head CI. Record PENDING→PASS/FAIL only when it changes the active task or next action. If all facts remain accurate, make no checkpoint commit.

# Cross-session execution mandate

One continuous engineering effort across conversations. Recover once, then implement. Use complete Git tree/commit per task, non-forced expected-SHA update, no branch/PR/rewrites/force-push. Do not alter backup or ask what to do next.

Before context exhaustion, finish a safe slice, commit it, inspect exact-SHA Actions and leave the next GPT a concrete first action, commit SHA, test result and CI boundary.
