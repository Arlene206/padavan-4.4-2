# Cross-session execution mandate

## 2027-01-01 Session Handoff

Source checkpoint before this handoff update: `bb485b672e33aa95a5e75c4809f10a9ea0344602`.
Backup branch `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807` (must remain frozen).
Latest source tree contains the IAPP retry-marker implementation: **NO**.

This session continued the DHCPv6 IA_PD publication lifecycle work. The committed fixes include deferred callback latching across failed kernel prefix deletion, promotion only after deletion succeeds, retry-timer duplicate suppression, and cancellation of stale expiry notifications after a renewed lease has been fully reconciled. The known tested source checkpoint `4b79074e1fa90b18f568cf193c4bdb7808c8602f` passed the DHCPv6 IA publication regression workflow (16/16 steps). At `26a609201a11f354bef6295341c0a46e31c3e91a`, DHCPv6 IA publication, HTTPD security, process lifecycle inventory, and WAN DHCP callback workflows passed; XY-C1, NVRAM, and USB workflows were still pending at the last poll.

IAPP follow-up: the identified failure mode is a failed `iappd.sh restart` after DHCPv4 LAN lease commit being logged but not retried on a later unchanged RENEW. The intended fix is a dedicated marker in PID 1's incomplete-action directory, with conservative retry on probe errors and marker clearing only after successful restart. Current source marker check: **not present in main; this is the next implementation task**. Do not claim it is fixed unless the marker, policy tests, source checker, and exact-SHA Actions run are all present and pass.

Actions for source checkpoint `bb485b672e33aa95a5e75c4809f10a9ea0344602`: XY-C1 Firmware Validation: in_progress/pending (#53229938523); Wireless DBDC production cross-build: in_progress/pending (#53229938738); Process inventory and lifecycle fail-closed regression: in_progress/pending (#53229938783); IPv6 service-type checked-read regression: completed/success (#53229938558); Manual LAN resolver route-failure regression: completed/success (#53229938568); NVRAM transaction boundary audit: in_progress/pending (#53229938547); Switch CLI ioctl failure-status regression: in_progress/pending (#53229938616); LAN bridge and wireless settle wait regression: completed/success (#53229938643); WAN route operation status regression: completed/success (#53229938578); AP/router mode checked-consumer regression: completed/success (#53229938506); watchdog signal lifecycle stability regression: completed/success (#53229938593); Samba share configuration stability regression: completed/success (#53229938483); networkmap signal lifecycle stability regression: completed/success (#53229938497); WAN DHCP callback state stability regression: completed/failure (#53229938505); detect_link signal lifecycle stability regression: completed/success (#53229938522); Process lifecycle inventory - bb485b672e33aa95a5e75c4809f10a9ea0344602: in_progress/pending (#53229938480); detect_internet signal lifecycle stability regression: completed/success (#53229938782); DNSMasq lifecycle stability regression: completed/success (#53229938542); HTTPD Authentication and Security Regression: completed/success (#53229938604); RTL8367C VLAN apply status regression: completed/success (#53229938521); Firewall Startup Stability Regression: completed/success (#53229938545); Router runtime NVRAM reset failure regression: completed/success (#53229938585); Wireless radio state regression: completed/success (#53229938729)

Next task: implement the IAPP durable retry marker in net_lan.c, lan_dhcp_callback_policy.h, lan_dhcp_callback_policy.c tests, and check_lan_dhcp_deconfig.py; commit one complete tree and verify its exact-SHA Actions.
No full firmware image build was performed in this session; validation claims are limited to the listed GitHub Actions results. Continue with small atomic commits and expected-SHA non-force updates only.


## Current repository state

- Current live `main` before this handoff update: `b9340dee0ced861653c7456e5c8a528171ef425d`. This update is a new atomic child; retrieve the live ref for its resulting SHA. `REFACTOR_ROADMAP.md` is 129,288 UTF-8 bytes, below the 131,072-byte cap.
- Latest production-source commits: `b621cb7` adds boot-time VLMCSD recovery; `b0f3681` closes the storage-hotplug WINS selector race; `b9340de` clears stale LAN IPv6 state after an accepted DHCPv6 IA-PD withdrawal. Commits `618970e`, `fa68ca3`, `b95c714`, `9162373`, and `097e109` are workflow/checker/docs corrections.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`; do not modify it. Historical `work/*` refs remain untouched. Historical PR #1 remains closed/unmerged.
- No local full firmware checkout/toolchain or physical router is available. Remote Actions can establish host/build L3 only; physical-router L4 remains unverified.

## Completed source slice

### GPIO button daemon startup ownership and readiness

- Detached startup uses a private singleton lock, treats procfs inventory as a snapshot, fails closed on invalid inventory and retries only UNKNOWN/EAGAIN identity races within the four-attempt bound.
- Readiness is published only after successful netlink subscriber setup and `btn_ev` initialization.
- GPIO startup/timing regression `#53214616744` PASS on production SHA `80a5a07`; the duplicated umbrella assertion was corrected in `3186a4c` to check the actual policy helpers in `gpio_btn_daemon_policy.h`.

### WINS/NMBD DHCP option 44 lifecycle

- Audited `start_wins()`, `stop_nmbd()`, `restart_nmbd()`, `restart_smbd()`, `run_samba()`, `start_stor_apps()`, `stop_samba()`, `stop_ftpsamba()`, `stop_stor_apps()`, and PID 1 `RCN_RESTART_NMBD`/`RCN_RESTART_WINS`.
- Selective `stop_samba_locked(0)` preserves nmbd when WINS is enabled and refuses a stop when the selector is unreadable. DNSMasq only publishes local DHCP option 44 when WINS is enabled and live nmbd inventory is confirmed RUNNING; UNKNOWN fails closed. External `dhcp_wins_x` is independent.
- `restart_smbd()` covers stable WINS-enabled restarts; policy tests include enabled→enabled, enabled→disabled, disabled→enabled, disabled→disabled and unknown endpoints.
- Found a storage-hotplug gap: `start_stor_apps()` gated DHCP reconciliation on only the post-`run_samba()` WINS selector. A 1→0 transition could retain stale option 44. Commit `b0f3681` snapshots checked WINS selector state before and after `run_samba()`, then uses `samba_wins_dhcp_refresh_required_for_restart()` to conservatively queue DNSMasq refresh when either endpoint is enabled or unknown.
- Checker follow-ups `618970e`, `fa68ca3`, `b95c714`, and `9162373` fixed workflow/source-checker assumptions around wrapped C calls, the new selector snapshots, and the split-line `start_stor_apps()` definition. Exact Samba workflow now passes on `9162373`.

### VLMCSD runtime and boot-time firewall recovery

- Runtime firewall/mode revocation stopped VLMCSD, but a later verified grant restored VPN listeners only, leaving configured KMS stopped and `_VLMCS._tcp` absent. Commit `027a9bb` added a pending latch and restores VLMCSD only after mode promotion and full listener-group containment; it then rebuilds DNSMasq, retaining the latch until both actions succeed.
- Follow-up audit found boot preflight could stop VLMCSD before `start_services_once()` without setting that latch. Commit `b621cb7` applies the same pending-latch policy before both boot and runtime containment; it preserves recovery across unverified boot mode and later canonical grants.
- Unit tests cover denial, containment, canonical grant and retry-latch semantics. Firewall and DNSMasq workflow runs on the boot recovery series passed.

### DHCPv6 IA-PD withdrawal and LAN address publication

- An accepted DHCPv6 Reply applies IA changes before running the RC callback. When a withdrawn IA-PD left no global address on `br0`, the clean-miss policy previously treated it as a no-op, preserving stale `lan_addr6` that a later LAN restart could re-add. `b9340de` now publishes an explicit empty sentinel; the production NVRAM publisher accepts it only inside its checked native-DHCPv6 + `ip6_lan_auto=1` transaction. The identity regression covers clean-miss clear and clear-error propagation.
- Exact `WAN IPv6 native route rollback` #53224019266, DHCPv6 IA #53224019255 and IPv6 service-type #53224019349 PASS on `b9340de`. Natural valid-lifetime expiry without a subsequent server Reply remains a distinct follow-up: arrange a retryable LAN-state callback from the IA prefix timer without clearing unrelated DHCPv6 DNS state.

### Stop-group and firmware-update restoration

- `stop_misc()`, `RECORD_SERVICE_STOP`, `kill_services()` and `firmware_update_restore_misc_services()` were traced; independent stop attempts preserve first error and restore starts remain identity-checked/idempotent.
- Commit `46475b8` briefly added an unnecessary firmware-preparation WINS refresh based on the incorrect assumption that `stop_services_without_usb_printer(0)` stops nmbd. Inspection proved it does not; `stop_services_lan_wan()` stops nmbd. Commit `1ff028d` reverted the false positive. Do not reintroduce it.

## Verification boundary

### Exact-head Actions

- Boot-time VLMCSD source commit `b621cb7`: Firewall Startup Stability `#53221130827` PASS (38 steps); DNSMasq lifecycle `#53221130862` PASS (26); Process lifecycle `#53221131277` PASS; AI handoff `#53221130858` PASS. XY-C1 build `#53221131473` PASS (66 steps, including TRX verification/artifact stage).
- Storage-hotplug WINS source commit `b0f3681`: Process lifecycle `#53221904953`, DBDC `#53221904931` (both JCG-836PRO/JCG-Q10Pro), XY-C1 `#53221904849` and USB hotplug `#53222458221` PASS. Samba `#53222522651` and AI handoff `#53223088314` also PASS.
- USB storage hotplug run `#53221904894` failed in its inline caller-graph checker because it expected the removed post-state-only WINS selector call. Workflow assertion was updated in `b95c714`; exact rerun `#53222458221` PASS (70 steps).
- Samba source-checker sequence: run `#53221904887` failed on a stale old helper assertion; `#53222349106` then exposed a wrapped-argument substring assumption. Workflow assertions corrected in `618970e` and `fa68ca3`; standalone checker split-line function marker fixed in `9162373`. Final Samba run `#53222522651` PASS (22 steps).
- Current source checkpoint `b9340de`: WAN IPv6 native rollback `#53224019266`, DHCPv6 IA `#53224019255`, IPv6 service-type `#53224019349`, WAN DHCP callback `#53224019334`, 6rd `#53224019221`, AP/router mode `#53224019236`, WAN IPv6 DNS `#53224019371`, DHCPv6 config durability `#53224019433`, Process lifecycle `#53224019331`, WAN route `#53224019263`, and HTTPD `#53224019187` PASS. NVRAM audit `#53224019249`, XY-C1 `#53224019217`, and both-board DBDC `#53224019293` were still IN_PROGRESS at last poll.
- Workflow syntax validation for the storage-hotplug workflow on `b95c714`, run `#53222458101`, PASS (5 steps).
- Physical-router L4 remains NOT VERIFIED.

## Active task

### Reconcile DHCPv6 IA-PD natural prefix expiry

- The `b9340de` Reply-path withdrawal fix is complete and its focused WAN IPv6 identity regression passes. The remaining edge is `iapref_timo()` removing an IA-PD kernel prefix without directly reconciling `lan_addr6`; a later Reply may eventually repair it, but an offline/quiet server can leave stale NVRAM. Design a retryable callback that updates only automatic LAN-prefix state and does not clear unrelated DHCPv6 DNS.
- Poll exact `b9340de` NVRAM `#53224019249`, XY-C1 `#53224019217` and DBDC `#53224019293`; PENDING does not block the independent timer-callback work.
- Avoid repeating completed GPIO, WAN DHCP-overlap, PID identity, `stop_misc()`, Samba selective-stop, WINS and Reply-path DHCPv6 withdrawal work.

## Exact first action for the next GPT

1. Read live `main` and confirm the frozen backup still equals `72f4f157a084f8184b9597ca5bf334b8080e5807`.
2. Poll `b9340de` exact-head NVRAM, XY-C1 and DBDC runs; do not mistake their PENDING state for a failure.
3. Continue the distinct `iapref_timo()` IA-PD expiry → automatic LAN-address reconciliation path. Keep DHCPv6 DNS untouched, fence the callback by the existing generation/interface contract, and retry callback failures without losing the IA or its cleanup state.
4. Do not redo the accepted-Reply withdrawal fix in `b9340de`; its exact focused Actions are PASS.
5. Use one complete tree/commit per logical slice and a non-forced expected-SHA update to `main`.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect live repository state and relevant exact-head Actions before ending. Record material transitions such as a relevant exact-head Action moving from PENDING to PASS or FAIL. If all checkpoint facts and the first action remain accurate, explicitly conclude the check with no file change and no commit. Do not create a no-op commit merely to synchronize this document with main.

## Continuous execution rules

- Develop on `main` only. One logical slice, one atomic main commit: create one complete Git tree and commit, then apply one expected-SHA non-forced ref update.
- PENDING does not block independent work. Diagnose FAIL from the first causal step and continue independent work.
- Preserve the frozen backup and historical archives byte-for-byte.
- Before context exhaustion, inspect current exact-head Actions and record material PASS/FAIL/PENDING transitions in this handoff; do not leave a stale first action or verification status.
- Never claim local tests, commits, builds, firmware artifacts or hardware results unless actually performed.
