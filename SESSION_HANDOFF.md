# Session Handoff

# Cross-session execution mandate

This repository is one continuing development stream across GPT conversations. Resume from live Git history and this checkpoint; do not repeat completed audits or ask the user to choose the next task. Use one atomic main commit per logical source/test slice. For multi-file work, create all blobs, one complete Git tree and one commit, then move main with a non-forced expected-SHA compare-and-swap. Before context exhaustion, finish the current safe slice, validate its exact SHA as far as Actions permit, and leave an accurate handoff.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`.
- Main before this checkpoint: `9d0a1dfc1fc6cfecb3b956597b8374be01caa042`; this documentation-only commit records exact-SHA AliDDNS results on top of `36fef837...`. All 8 push workflows attached to `9d0a1df...` completed SUCCESS, including AI handoff docs #52791649372. No product source changed.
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
- FRP explicit full stop no longer depends on role-enable selector reads: commit `a167b832...` continues exact-identity daemon cleanup even if selector reads fail; the username read remains a reported watchdog-cleanup failure. Malformed shell assertions were repaired in `312a484...`; `a9a38f9...` fixed the saved-status log variable. Exact FRP #52786383442 and Process lifecycle #52786383446 PASS on `a9a38f9...`.
- Commit `22f9a760...` makes the lifecycle-lock contention backoff fail closed, returning the exact failed sleep status after closing FD 9. Exact FRP #52786896207 and Process lifecycle #52786895904 PASS; XY-C1 #52786896175 was still IN_PROGRESS at the last poll.
- Commit `8626052...` also makes the asynchronous daemon-readiness wait fail closed: a failed backoff status is preserved and partially launched roles are rolled back before watchdog publication. Its FRP shell suite passed, including the injected sleep-failure rollback regression; however FRP #52787754256 failed in the Python checker because it still sliced against the old `if ! frp_wait_started` syntax. The checker boundary is corrected in this checkpoint. Process #52787754328 and HTTPD #52787754310 PASS; XY-C1 #52787754325 was IN_PROGRESS.
- FRP checker correction `1e9dcac...` passed FRP #52788475069; AI handoff #52788475060's roadmap-size issue was repaired by docs commit `1afc174...`, AI docs #52789154818 PASS. On `d3c3f8c...`, AliDDNS #52788986681 PASS, Process #52788986669 PASS, HTTPD #52788986938 PASS; Process fail-closed #52788986620 was CANCELLED and XY-C1 #52788986608 was pending at last poll. `a669e2c...` fixes keeper TERM-grace initialization. Exact source SHA `83f4177...`: all AliDDNS shell/test steps PASS; AliDDNS #52790174918 failed only on a stale unquoted Python checker predicate, corrected in `36fef837...`. Exact `36fef837...`: AliDDNS #52790799572 PASS, AI docs #52790799555 PASS, and all eight other triggered workflows PASS. Process fail-closed #52790174851 on `83f4177...` subsequently PASS; XY-C1 #52790174975 on `83f4177...` remains IN_PROGRESS. No L3 claim until that firmware run/artifact is verified.

- Documentation checkpoint `9d0a1df...` on top of `36fef837...` completed all 8 exact-head push workflows successfully; no product source changed. XY-C1 #52790174975 on earlier AliDDNS source SHA `83f4177...` remains IN_PROGRESS, so do not claim L3 for that slice.
- New caller-backed AdGuardHome defect: `adg_lifecycle_lock_execute()` ignored a failed `sleep 1` while contending for the lifecycle flock, allowing an immediate retry loop and losing the original wait status. This slice adds fail-closed status propagation, closes FD 9 on failure, and injects status 73 under a held lock to prove one wait attempt, no protected action and descriptor closure. Exact config-security/process-identity Actions must validate the change; firmware L3/L4 are not implied.
## Verification boundary

- Source commit `3e6074e83d41649f91c2826cdaa26cf3843b9a2e` (`fix(wan): preserve dynamic DHCP remote readiness`): local GNU89/`-Wall -Wextra -Werror` ASan/UBSan helper harness PASS. All 29 push workflow runs associated with this exact SHA completed with conclusion `success`; no exact-source workflow remains pending or failed.
- Focused exact-SHA checks: WAN DHCP callback #52782235485 PASS; WAN route status #52782236297 PASS (including sanitized route-policy regression); USB modem identity #52782235334 PASS; firewall startup #52782236314 PASS; VPN server lifecycle #52782235627 PASS; WAN IPv4 #52782235344 PASS; HTTPD #52782235913 PASS; process lifecycle inventory #52782236177 and fail-closed inventory #52782236197 PASS; network daemon startup-wait #52782235493 PASS.
- XY-C1 firmware validation #52782236367 PASS on the same source SHA: Build, TRX verification and artifact upload all succeeded. Artifact #18255161405, `XY-C1-firmware-3e6074e83d41649f91c2826cdaa26cf3843b9a2e`, 13,072,494 bytes, SHA-256 `98b6f8e868178ecb08cf1ba9dc24c69d89bbefb02a31f22e40714f305cb45d17`.
- Wireless DBDC cross-build #52782235361 PASS on that same source SHA: JCG-Q10Pro / `BOARD_MT7915_DBDC` and JCG-836PRO / `BOARD_MT7615_DBDC` both built successfully.
- Documentation checkpoint `9ab79439a003f8fe3d413c2a35e6178e401f2e1f`: AI handoff documentation contract #52783400192 PASS; all eight push workflows associated with that docs SHA completed successfully. This handoff correction is a new checkpoint because the exact-source XY-C1 and DBDC runs completed after the previous checkpoint and the prior status was stale.
- Firmware L3 is VERIFIED for XY-C1 on source SHA `3e6074e...`; Wireless DBDC cross-builds also PASS. No local manual MIPS/uClibc cross-build or target runtime test was performed. Physical-router L4 remains NOT VERIFIED.
- FRP and Process lifecycle verification: FRP #52786383442 PASS and Process lifecycle #52786383446 PASS on exact source SHA `a9a38f9b6658ba9f26436b388e5cb4f3927b61b5`. XY-C1 firmware run #52786383460 remained IN_PROGRESS at this checkpoint. The first FRP run #52785900197 on `a167b832...` failed only because of the malformed test syntax, later repaired at `312a484...`; do not count that superseded run as a pass.
- FRP exact-SHA boundary: `22f9a760...` FRP #52786896207 and Process #52786895904 PASS; XY-C1 #52786896175 PASS. On `8626052...`, FRP #52787754256 failed only in the Python source checker (obsolete readiness-branch delimiter); all FRP shell regressions passed. Process #52787754328 and HTTPD #52787754310 PASS; XY-C1 #52787754325 was pending. Checker follow-up `1e9dcac...`: FRP #52788475069 PASS and eight other non-documentation workflows PASS; AI docs #52788475060 failed only on roadmap size, repaired in `1afc174...`; AI docs #52789154818 PASS. AliDDNS `d3c3f8c...` #52788986681, Process #52788986669 and HTTPD #52788986938 PASS; Process fail-closed #52788986620 CANCELLED; XY-C1 #52788986608 was pending. On `83f4177...`, AliDDNS shell/test steps all PASS but workflow #52790174918 failed only on the stale unquoted Python source-check predicate; AI docs #52790174895, HTTPD #52790174785, MiniUPnP safety checks, 802.1x #52790175008 and Process inventory #52790174949 PASS. Process fail-closed #52790174851 and XY-C1 #52790174975 were pending. No firmware L3 claim is made for this FRP/AliDDNS series.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains unchanged at `72f4f157a084f8184b9597ca5bf334b8080e5807`.
## Exact first action for the next GPT

1. Fetch live `main` and compare it with this checkpoint; startup recovery and the frozen-backup check have already been completed. Do not repeat the broad startup audit or update the backup.
2. Continue the active AdGuardHome lifecycle-lock fix on `main`: inspect `adg_lifecycle_lock_execute()` in `trunk/user/adguardhome/adguardhome.sh`, its injected contention fixture in `trunk/user/adguardhome/tests/adguardhome_config_security.sh`, and the paired assertion in `scripts/check_adguardhome_config.py`. Required behavior: stop on failed `sleep 1`, preserve its exact status, and close FD 9 before returning; never retry a failed wait.
3. This slice updates the handoff, AdGuardHome roadmap row and newest-first `dev_log.md` entry in the same atomic commit. Do not create per-file intermediate commits. Main baseline before the slice is `9d0a1dfc1fc6cfecb3b956597b8374be01caa042`; its 8 exact-head push workflows all PASS.
4. After publishing, inspect exact-head push runs for AdGuardHome config security, AdGuardHome process identity and AI handoff docs. Diagnose any failed job from its logs. PENDING runs do not block unrelated independent work.
5. Next distinct P1 task: trace USB printer deferred plug/unplug marker acknowledgement through `RCN_RESTART_SPOOLER` and `usb_printer_spoolers_start_transaction()`; determine whether stop failures can leave a permanently partial daemon group. Do not add rollback blindly because plug/unplug semantics can change the desired printer set.
6. Do not repeat completed Networkmap, NFS stop-status, Optware retry-alarm, watchdog startup-wait, SSH lifecycle, FRP/AliDDNS identity or DHCP readiness audits without new evidence. Frozen backup remains read-only at `72f4f157a084f8184b9597ca5bf334b8080e5807`.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Before ending a session, inspect the live repository/branch state and poll Actions for the latest relevant source SHA. Reconcile any relevant PENDING-to-PASS/FAIL transition and keep the first action accurate. If all checkpoint facts and the first action are already accurate, explicitly conclude the check with no file change and no no-op commit.

## Execution rules

- One logical source/test task per atomic commit. For multi-file work, create all blobs, one complete tree and one commit, then update main using `force:false` and `expected_sha`.
- Never force-push or alter the frozen backup. Never create multi-file half-commits.
- Never fabricate tests, commits, builds, firmware artifacts or hardware results.
- Continue safe, independent work while CI is PENDING; a pending check is not a stop condition.
- Do not create no-op commits or documentation-only churn when the live state, verification boundary and first next action are already accurate.
