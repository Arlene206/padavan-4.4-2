## Current repository state

- Live main parent for this session's WAN recovery slice: `963bc8b69fb5b55a724fcebc129d536968c0a7ee`. Production-source SHA `9e0898800a92bb920ac9ffa326271b0581752456` is now L3 VERIFIED: exact XY-C1 #47636643426 completed Build, TRX verification and artifact upload PASS; artifact #15982138595 is 12,953,514 bytes, SHA-256 `7a738f9d87c47d7575efec177ae59ec9b89e3056e5e27653d2ab39e2987a357f`.
- PPP/L2TP WAN process UNKNOWN and neutral state-10 UI were added in `b912884a8e3af89de40248523147c1b45363f424`, corrected by `f481bb85f7d8193da7429e56e7c50f8c2d0b3cf5`; the PDNSD registered ASP status hook was fixed in `9e0898800a92bb920ac9ffa326271b0581752456`. `web_ex.c` now has no legacy `pids()` call; all process probes use tri-state `pids_presence()`.
- HTTPD #47636643374 PASS on production SHA `9e0898800a92bb920ac9ffa326271b0581752456`, including PPP WAN UNKNOWN and generic service-status integration; workflow-size #47636643365 PASS. The no-legacy-`pids()` whole-file guard is exact-main HTTPD #47636926198 PASS on test commit `963bc8b69fb5b55a724fcebc129d536968c0a7ee`; AI handoff #47636926272 and workflow-size #47636926227 also PASS on that exact main SHA.
- XY-C1 #47636643426 on production SHA `9e0898800a92bb920ac9ffa326271b0581752456` completed Build XY-C1, TRX verification and artifact upload PASS; artifact #15982138595 (12,953,514 bytes, SHA-256 `7a738f9d87c47d7575efec177ae59ec9b89e3056e5e27653d2ab39e2987a357f`). PPP/L2TP and PDNSD status production changes are L3 VERIFIED. The following IPoE APCLI recovery change in this session is new production input and needs its own exact-SHA XY-C1 Build/TRX/artifact validation.
- WDS1–WDS3 selector is L3 VERIFIED on `e1c9598829175dd731116ad6b4f8bf076d00b4fc`, XY-C1 #47632605309 Build/TRX/artifact PASS. MLME display/LED is L3 VERIFIED on `7a56680cef167907a6422c32f5e811c8c7427e41`, XY-C1 #47633450798 Build/TRX/artifact PASS. Seven-VIF aggregate test/check exact-main Wireless #47634299283 PASS.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`, read-only. Main-only, one atomic main commit per logical task, full Git tree and non-forced expected-SHA update; no branches/PRs/force-push.

## Active task

1. `web_ex.c` now uses tri-state process presence for PPP/L2TP and every registered process-status hook, including legacy `pdnsd_status`. The current `Shadowsocks.asp` does not call `pdnsd_status`; the hook is retained for compatibility with older/custom templates.
2. Harden the HTTPD source contract so any future `pids()` Boolean-adapter call anywhere in `web_ex.c` fails the regression. This is test-only; it does not change firmware production inputs.
3. Current source slice fixes IPoE DHCP/static AP-client association failure: after runtime identity publication and possible MiniUPnP interface migration, a wait failure now performs `restore_wan_after_firewall_failure()` before skipping the WAN unit. This restores the physical WAN identity/firewall and forces the interface down if recovery fails. A caller-boundary regression in `check_wan_firewall_status.py` verifies first-error ordering and the recovery call.

## Verification boundary

- PPP WAN UNKNOWN regression: HTTPD #47636385054 PASS on `f481bb85f7d8193da7429e56e7c50f8c2d0b3cf5`.
- PDNSD and all HTTPD process-status contracts: HTTPD #47636643374 PASS on `9e0898800a92bb920ac9ffa326271b0581752456`; whole-file no-legacy-pids guard: HTTPD #47636926198 PASS on `963bc8b69fb5b55a724fcebc129d536968c0a7ee`. AI handoff #47636926272 and workflow-size #47636926227 PASS on exact SHA 963.
- PPP/L2TP and PDNSD production source SHA `9e0898800a92bb920ac9ffa326271b0581752456`: exact XY-C1 #47636643426 Build/TRX/artifact PASS, artifact #15982138595 (12,953,514 bytes; SHA-256 `7a738f9d87c47d7575efec177ae59ec9b89e3056e5e27653d2ab39e2987a357f`) — L3 VERIFIED.
- Current IPoE APCLI recovery change (source SHA: THIS COMMIT) has host/source/AI/workflow-size and XY-C1 validation pending. Hardware/router L4 remains NOT VERIFIED.
- Seven-VIF Wireless #47634299283 PASS; WDS and MLME remain L3 VERIFIED on their exact source SHAs as listed above. Hardware/router L4 NOT VERIFIED.

## Exact first action for the next GPT

Fetch live main and push-triggered Actions for the IPoE APCLI recovery commit. Inspect `check_wan_firewall_status.py` regression, `wan-route-status.yml` path coverage, AI handoff and workflow-size. For the new production SHA, require exact XY-C1 Build, TRX verification and artifact upload to PASS before claiming L3. The preceding PPP/PDNSD source SHA `9e0898800a92bb920ac9ffa326271b0581752456` is already L3 VERIFIED. Then continue a distinct caller-backed WAN/service reliability issue.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect live repository state and exact-head CI. Record PENDING→PASS/FAIL only when it changes the active task or next action. If all facts remain accurate, make no checkpoint commit.

# Cross-session execution mandate

Every logical task must produce one atomic main commit: create one complete Git tree containing all files for that task and create one commit from that tree; update main non-forcibly with the expected previous SHA. Never split one task into per-file commits, never force-push, and never modify the frozen backup.

Before context exhaustion, finish a safe slice, commit it, inspect exact-SHA Actions and leave the next GPT a concrete first action, commit SHA, test result and CI boundary.
