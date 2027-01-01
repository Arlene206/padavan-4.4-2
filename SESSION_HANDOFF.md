# Cross-session execution mandate

## Current repository state

- Live `main` before this inline-workflow correction: `23c04bbba41a010ff6fa2554bc1e33be3fa5d612`; this contract-only correction is committed as THIS COMMIT. Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; read-only.
- Production `net_wan.c` drains the IPTV dynamic `zcip-viptv` callback monitor non-forcibly via `kill_services(services,30,0)`. Full WAN teardown drains both `zcip-viptv` and `zcip` through `svcs_zcip[]` before the IPTV lifecycle lock; later `svcs_wan[]` excludes them.
- Exact `23c04bb` WAN DHCP callback #53191146860 failed only at the duplicated embedded workflow assertion expecting the obsolete forced-stop arguments. Its preceding 36 regression/source checks passed, including the ZCIP host test and the separate retry-intent checker. This workflow assertion is corrected in THIS COMMIT.
- Exact `23c04bb` WAN route #53191146878 PASS; AI handoff docs #53191146908 PASS; MiniUPnP input safety #53191146800, UDP framing #53191146821, select FD bounds #53191146836, parser whitespace/pointer #53191146895, SSDP M-SEARCH bounds #53191146944, NFQUEUE SSDP framing #53191146953 PASS; 802.1x event-loop #53191146849 PASS; HTTPD Authentication #53191146885 PASS.
- The earlier parent `a4a4d25` Process lifecycle inventory #53190844186 still needs a final exact-head status check; it is not triggered by the checker/docs-only commits in this slice. No local checkout/toolchain is available.
- The most recent full XY-C1 Build/TRX/artifact evidence remains tied to production source SHA `2f1e7eecdf46186d52ec8be9311c4bd42f919b64`, artifact #18419853368. It does not validate later ZCIP production source. No new firmware artifact or physical-router L4 result is claimed.

## Active task

### Align the duplicated WAN DHCP workflow source contract

- Exact `23c04bb` callback job #164716569399 reached and passed 36 preceding regression/source checks, then failed at embedded Python assertion line 1858: the workflow's inline `wan_viptv_dynamic_stop_callback()` contract still required `kill_services(services, 3, 1)`.
- The source and standalone retry-intent checker correctly require bounded, non-forced `kill_services(services, 30, 0)`. The workflow had a second, duplicated assertion not covered by the standalone checker. THIS COMMIT updates that inline assertion; production source is unchanged.
- WAN route #53191146878 passed with the prior checkers. The exact remaining callback workflow should now be green unless a later independent failure emerges.
- Continue into a caller-backed service lifecycle or network-state defect outside the completed ZeroConf stop path; inspect the `service-lifecycle-esrch-race` implementation/tests for a deterministic, actionable gap before changing C.

## Verification boundary

- Exact SHA `23c04bbba41a010ff6fa2554bc1e33be3fa5d612`: WAN DHCP callback #53191146860 FAILED at the stale embedded workflow assertion only. Job #164716569399 had 36 successful preceding checks; the failing embedded assertion is now corrected in THIS COMMIT.
- On the same SHA, WAN route #53191146878, AI handoff docs #53191146908, all six listed MiniUPnP suites (#53191146800, #46821, #46836, #46895, #46944, #46953), 802.1x #53191146849, and HTTPD #53191146885 PASS.
- The older `a4a4d25` Process lifecycle inventory #53190844186 should be checked only against its own `head_sha`; it is not evidence for `23c04bb` or THIS COMMIT.
- No local compilation or test execution; no new XY-C1 build/TRX/artifact; router L4 remains NOT VERIFIED. Do not promote the older `2f1e7e` artifact to current-source evidence.

## Exact first action for the next GPT

1. Fetch push Actions for THIS COMMIT and confirm the WAN DHCP callback workflow passes the corrected embedded source contract; inspect any new failed job rather than assuming the previous assertion was the only possible issue.
2. If time permits, record final status of Process lifecycle #53190844186 only after confirming its `head_sha` is the original `a4a4d25`.
3. Inspect the service lifecycle ESRCH implementation and its production callbacks for one deterministic remaining stop/notification gap. Add a focused GNU89/ASan/UBSan regression before any production change.
4. Keep the firmware evidence boundary: no current-source XY-C1 artifact or physical-router L4 result exists for later ZCIP changes.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Before context exhaustion, finish the active safe slice, verify its exact commit SHA and relevant Actions, inspect live `main` and the frozen backup ref, and leave the next task explicit. If no material fact changes, do not create a no-op documentation commit.

## Continuous execution rules

- One logical slice, one atomic main commit: create every changed blob, one complete Git tree, and one commit using the current main parent; then update `main` with the expected SHA and a non-forced compare-and-swap. Never publish per-file partial commits or force-push.
- A PENDING Action never blocks independent work. Diagnose FAIL from its job logs; use exact-head PASS only for the SHA that actually ran.
- Preserve the frozen backup and historical handoff archives byte-for-byte. Do not claim tests, commits, firmware artifacts or hardware checks that were not actually performed.
- Before context exhaustion, finish the current safe slice and leave the next GPT the exact first task, commit SHA, tests and CI state.
