# Session Handoff

# Cross-session execution mandate

This repository is one continuing development stream across GPT conversations. Resume from live Git history and this checkpoint; do not repeat completed audits or ask the user to choose the next task. Use one atomic main commit per logical source/test slice. For multi-file work, create all blobs, one complete Git tree and one commit, then move main with a non-forced expected-SHA compare-and-swap. Before context exhaustion, finish the current safe slice, validate its exact SHA as far as Actions permit, and leave an accurate handoff.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`.
- Main before this checkpoint: `9ab79439a003f8fe3d413c2a35e6178e401f2e1f`; it is a documentation-only child of source fix `3e6074e83d41649f91c2826cdaa26cf3843b9a2e`.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`. Read-only; never update.
- Startup protocol, relay records and branch recovery were completed once in this development stream. Do not repeat broad startup recovery.
- PR #1 remains closed/unmerged and stale. Do not advance or delete legacy `work/*` refs.
- Preserve GNU89, MIPS/uClibc ABI, board compatibility, startup ordering, fail-closed behavior and rollback semantics.
- Product SHA `3e6074e...` has exact-source GitHub Actions PASS, including XY-C1 Build/TRX/artifact and both Wireless DBDC board builds (L3 verified). No local cross-build was run; physical-router L4 remains NOT VERIFIED.
## Active task

### Dynamic DHCP remote-listener readiness — CLOSED

- Dynamic IPoE starts `udhcpc` in the background before a lease. The startup path previously left `remote_service_status_ready` unset, allowing aggregate best-effort WAN diagnostics (IPTV/NAT/resolver/conntrack/IGMP/monitor) to suppress VPN/UPnP boot authorization despite successful interface/firewall/EAPOL prerequisites and DHCP-client launch.
- Source commit `3e6074e83d41649f91c2826cdaa26cf3843b9a2e` adds `route_status_dynamic_wan_remote_service_status()`, connects it after the DHCP launch, and adds C regression plus the production source-contract assertion. Missing interface, WAN error marker and DHCP launch failure remain fail closed.
- Local GNU89/Werror/ASan/UBSan helper harness PASS. All 29 Actions runs attached to this exact source SHA completed successfully, including WAN DHCP callback, WAN route/sanitizer, firewall, VPN server, USB modem, WAN IPv4, HTTPD, process inventory and network-daemon startup-wait.
- XY-C1 firmware validation #52782236367 passed Build, TRX verification and artifact upload; Wireless DBDC #52782235361 passed both JCG-Q10Pro/MT7915 and JCG-836PRO/MT7615 jobs. Firmware L3 is VERIFIED on this exact source SHA. Physical-router L4 is NOT VERIFIED.

### Current P1 work: service lifecycle / rollback status propagation

- Rechecked PID 1 session/signal/reaper and shared PID-file inventory contracts, plus `rc.c:init_router()`, `services.c:start_services_once()`, shutdown and firmware-update background-service restoration. No additional concrete defect was established; no speculative change was made.
- Began a separate FRP lifecycle trace across `services.c:start_frp()/restart_frp()/stop_frp()`, `frp.sh`, `frp_script.sh`, watchdog/crontab handling and their regression suite. The checked start/stop and authorization paths appeared internally consistent; this pass has not yet completed a full caller-backed FRP review and has not proven a defect.
- Next inspect the FRP lifecycle's remaining caller and state-transition boundaries without re-auditing its already-covered PID identity, stop escalation, stable lock, config pair publication or crontab transaction. If no defect is proven, move to a distinct P1 service lifecycle slice rather than inventing a fix.
## Verification boundary

- Source commit `3e6074e83d41649f91c2826cdaa26cf3843b9a2e` (`fix(wan): preserve dynamic DHCP remote readiness`): local GNU89/`-Wall -Wextra -Werror` ASan/UBSan helper harness PASS. All 29 push workflow runs associated with this exact SHA completed with conclusion `success`; no exact-source workflow remains pending or failed.
- Focused exact-SHA checks: WAN DHCP callback #52782235485 PASS; WAN route status #52782236297 PASS (including sanitized route-policy regression); USB modem identity #52782235334 PASS; firewall startup #52782236314 PASS; VPN server lifecycle #52782235627 PASS; WAN IPv4 #52782235344 PASS; HTTPD #52782235913 PASS; process lifecycle inventory #52782236177 and fail-closed inventory #52782236197 PASS; network daemon startup-wait #52782235493 PASS.
- XY-C1 firmware validation #52782236367 PASS on the same source SHA: Build, TRX verification and artifact upload all succeeded. Artifact #18255161405, `XY-C1-firmware-3e6074e83d41649f91c2826cdaa26cf3843b9a2e`, 13,072,494 bytes, SHA-256 `98b6f8e868178ecb08cf1ba9dc24c69d89bbefb02a31f22e40714f305cb45d17`.
- Wireless DBDC cross-build #52782235361 PASS on that same source SHA: JCG-Q10Pro / `BOARD_MT7915_DBDC` and JCG-836PRO / `BOARD_MT7615_DBDC` both built successfully.
- Documentation checkpoint `9ab79439a003f8fe3d413c2a35e6178e401f2e1f`: AI handoff documentation contract #52783400192 PASS; all eight push workflows associated with that docs SHA completed successfully. This handoff correction is a new checkpoint because the exact-source XY-C1 and DBDC runs completed after the previous checkpoint and the prior status was stale.
- Firmware L3 is VERIFIED for XY-C1 on source SHA `3e6074e...`; Wireless DBDC cross-builds also PASS. No local manual MIPS/uClibc cross-build or target runtime test was performed. Physical-router L4 remains NOT VERIFIED.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains unchanged at `72f4f157a084f8184b9597ca5bf334b8080e5807`.
## Exact first action for the next GPT

1. Read this handoff and fetch live `main`; startup recovery and the frozen-backup check have already been completed. Do not repeat the broad startup audit or update the backup.
2. Dynamic DHCP remote-listener readiness is closed by source commit `3e6074e83d41649f91c2826cdaa26cf3843b9a2e`; all 29 exact-source Actions runs passed.
3. XY-C1 Build/TRX/artifact and both Wireless DBDC board builds passed on that same source SHA. Artifact #18255161405 is recorded above. Firmware L3 is verified; physical-router L4 is not.
4. Continue the unfinished P1 service lifecycle review at the FRP caller/state transitions. Do not repeat its existing PID identity, stop escalation, lock, config publication or crontab transaction coverage. Implement and test only a proven defect.
5. Each source slice: add focused GNU89 regression and relevant source contract, create all blobs and one complete tree/commit, fast-forward `main` with `force:false` and `expected_sha`, then inspect workflows attached to the exact commit SHA. Do not wait idly for pending workflows; work on independent safe slices.
6. Do not repeat completed Networkmap, NFS stop-status, Optware retry-alarm, watchdog startup-wait, SSH lifecycle or DHCP readiness audits without new evidence. Frozen backup remains read-only at `72f4f157a084f8184b9597ca5bf334b8080e5807`.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Before ending a session, inspect the live repository/branch state and poll Actions for the latest relevant source SHA. Reconcile any relevant PENDING-to-PASS/FAIL transition and keep the first action accurate. If all checkpoint facts and the first action are already accurate, explicitly conclude the check with no file change and no no-op commit.

## Execution rules

- One logical source/test task per atomic commit. For multi-file work, create all blobs, one complete tree and one commit, then update main using `force:false` and `expected_sha`.
- Never force-push or alter the frozen backup. Never create multi-file half-commits.
- Never fabricate tests, commits, builds, firmware artifacts or hardware results.
- Continue safe, independent work while CI is PENDING; a pending check is not a stop condition.
- Do not create no-op commits or documentation-only churn when the live state, verification boundary and first next action are already accurate.
