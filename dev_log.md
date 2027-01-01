## 2027-01-01 — Fence same-name process replacement across signal and stop-wait validation

- Base SHA: `27c1208e1a38164961415e0c8a16889acee1c1d9`; resulting commit: THIS COMMIT (service lifecycle policy, GNU89 fake-ops regression, and exact test workflow assertion).
- Found a service-name target TOCTOU in `service_lifecycle_signal_targets()`: the initial and preflight inventory could contain PID A; a later exact-PID validation could report A absent after A exited, while PID B with the same service name appeared after the preflight rescan. The old `PROCESS_PRESENCE_ABSENT` branch silently skipped A and returned `STOPPED`, so reload/notification callers saw success although no signal reached B.
- Added a generation-aware selector rescan before accepting an absent identity and skipping its signal. A new same-name identity outside the captured set returns `SERVICE_LIFECYCLE_CHANGED/EAGAIN`; unreadable/inconsistent state remains fail-closed. Existing behavior for an ordinary exit with no replacement remains STOPPED.
- Added a deterministic injected interleaving: preflight sees A, the second validation drops A and publishes B, and notification must return CHANGED with zero signals. The ESRCH race workflow now requires this test to be registered and runs it under GNU89, ASan and UBSan.
- Immediate diff review found the injection trigger counter was initially declared on the fake context but accessed on a fake service; test-only follow-up `29a5c17` moved it to the owning struct. Exact `29a5c17` Actions passed service ESRCH #53191849244, watchdog #53191849160, process inventory #53191849444, process fail-closed #53191849199, NVRAM audit #53191849596, MiniUPnP #53191849309/#49334/#49289/#49282/#49253/#49177, 802.1x #53191849263, AP/router #53191849295, HTTPD #53191849163 and AI docs #53191849469. XY-C1 validation job #53191849281 passed but uploaded no artifact, so current-source TRX/L3 artifact is unverified.
- Follow-up review found the analogous wait-probe race: the probe could scan ABSENT, validate the original PID absent, and miss a same-name replacement published during validation. THIS COMMIT adds a post-validation tri-state rescan and a fake-process regression. Exact-SHA Actions are pending; local checkout/toolchain and physical router are unavailable.

## 2027-01-01 — Fix embedded WAN DHCP workflow contract for graceful ZeroConf stop

- Base SHA: `23c04bbba41a010ff6fa2554bc1e33be3fa5d612`; resulting commit: THIS COMMIT (one duplicated inline workflow assertion plus handoff/log update; no production C changes).
- The exact `23c04bb` WAN DHCP callback run #53191146860 failed at the workflow's embedded Python source contract (job #164716569399, assertion line 1858). All 36 preceding test/compile/source checks passed, including the ZeroConf shutdown GNU89/ASan/UBSan regression and the WAN retry-intent checker; the embedded workflow block still expected `kill_services(services, 3, 1)` in `wan_viptv_dynamic_stop_callback()`.
- Production `net_wan.c` correctly uses bounded non-forced `kill_services(services, 30, 0)`. Updated the embedded contract to the actual graceful-stop behavior. WAN route run #53191146878 already PASS on `23c04bb`; the other exact runs shown in the same push batch (AI docs, MiniUPnP test families, 802.1X and HTTPD) also PASS.
- No production source behavior is changed. Local checkout/toolchain and physical router remain unavailable; current-source XY-C1 Build/TRX/artifact and router L4 are NOT VERIFIED.

## 2027-01-01 — Align WAN DHCP retry and VLAN source contracts with graceful ZeroConf stop

- Base SHA: `a4a4d257c235bde09f6648b0b5da359ef8bd85bd`; resulting commit: THIS COMMIT (two host source-contract corrections and current handoff checkpoint; no production C changes).
- Exact WAN DHCP callback #53190844236 failed at `check_wan_dhcp_retry_intent.py`: the IPTV dynamic stop callback is now required to drain `zcip-viptv` non-forcibly with `kill_services(services,30,0)`, but the checker still expected the old `(3,1)` force-kill.
- Exact WAN route #53190844240 failed at `check_wan_vlan_setup.py`: it still expected both ZeroConf names in `svcs_wan[]`; current `stop_wan_locked()` intentionally places them in `svcs_zcip[]`, drains them before the IPTV lifecycle lock, and later stops the remaining `svcs_wan[]` inventory. WAN teardown #53190844219 already PASS on the same SHA, and its new source contract validates the new order.
- Updated both checkers to validate bounded non-forced monitor draining, distinct process inventories, and pre-lock drain ordering. All relevant workflow path filters already include both scripts. Exact reruns are pending on THIS COMMIT.
- Reviewed every ZeroConf stop caller; no additional stop caller was found outside the two expected adapters. WAN callback identity-to-lease generation review remains a negative finding because stop/restart drains those callbacks before WAN identity reselection; no unsupported production fix is added.
- No local checkout/toolchain or current-source XY-C1 build is available; physical-router L4 remains NOT VERIFIED.

## 2027-01-02 — Align ZeroConf lifecycle source contracts with graceful pre-lock drain

- Beijing time: 2027-01-02 03:52 (UTC+8).
- Base SHA: `bb03e3faaa57b197a7aaf6850313fa8ffac597df`; resulting commit: THIS COMMIT (two stale checker contracts plus handoff; no further production source changes).
- WAN DHCP callback run #53190462992 on `bb03e3f` compiled and ran the new GNU89/ASan/UBSan ZeroConf shutdown regression successfully, and `scripts/check_wan_zcip_lifecycle.py` passed. It then failed at `scripts/check_iptv_nvram_status.py`, whose old contract required both ZeroConf processes inside `svcs_wan[]` and a force-kill stop. WAN teardown run #53190463172 failed at its embedded equivalent assertion; the preceding DHCP release and LAN IPv6/bridge IPv6 tests passed.
- Updated both contracts to require the two process identities in the separate `svcs_zcip[]` list, a bounded non-forced stop before the IPTV lifecycle lock, exclusion from the later `svcs_wan[]` list, and the dynamic IPTV rollback's non-forced stop. Existing proxy lock/identity stop ordering and remaining WAN daemon stop ordering are preserved.
- Exact-head validation of THIS COMMIT is required for both WAN DHCP callback and WAN teardown workflows. Current production firmware build and physical-router L4 remain unverified; no local checkout build is available.
- Next: check both exact-head Actions, then recheck the pending process-lifecycle, storage-hotplug and DBDC jobs from parent `bb03e3f`; continue a distinct caller-backed lifecycle defect.

## 2027-01-02 — Close manual wireless PID 1 dispatch verification

- Base SHA: `c3e70006baf629a0c7cedc05fd7b74809bea4ce3`; resulting commit: `879d64e403638632c0129e06e14b90741bff732d` (wireless workflow source-contract correction).
- The exact wireless run #53186862458 on `c3e7000` failed only at the old GPIO callback assertion, which still expected direct radio/guest helper calls from six `gpio_btn` callbacks. Updated `.github/workflows/wireless-radio-state.yml` to require each callback to enqueue the correct PID 1 event, prohibit direct state/driver/bridge mutation, and verify the queue helper checks/logs notification failure.
- Static cross-file validation confirmed all six GPIO callbacks map to their header event values and PID 1 dispatch branches; the broader workflow already checks 18 manual event definitions and 14 CLI aliases. Exact `879d64e` Wireless radio state run #53187013703 PASS, including all policy, guest isolation, schedule, GPIO and status propagation steps. Workflow size #53187013705, AI handoff docs #53187013780 and HTTPD #53187013745 also PASS.
- Exact `879d64e` XY-C1 run #53187013720 succeeded as host-only because its diff had no production firmware inputs; Build/TRX/artifact stages were skipped. The unchanged production source tree at `2f1e7eecdf46186d52ec8be9311c4bd42f919b64` passed Build XY-C1, TRX verification and artifact upload in #53185931321; artifact #18419853368 (13,099,245 bytes). Compare `2f1e7`..`879d64e` contains only workflow/checker/docs paths, not production source.
- On parent `c3e7000`, WAN DHCP callback #53186862598 PASS; NVRAM audit #53186862543 PASS; WAN route #53186862139 PASS; DNSMasq #53186862556 PASS; Firewall Startup #53186862617 PASS; Samba share #53186862535 PASS; LAN bridge/wireless wait #53186862483 PASS; manual LAN resolver route #53186862073 PASS; DBDC builds #53186862417 both completed successfully. XY-C1 #53186862541 remained in progress at the last poll.
- The experimental strict AP gateway cleanup from `97b25d3` was reverted in `c3e7000` to preserve deletion of legacy abbreviated IPv4 routes; no such change remains in the production source.
- Local checkout/compilation and physical-router tests were unavailable. L4 remains NOT VERIFIED.
- Next: review callback identity-to-lease snapshot generation consistency in `wan_interface_callback_status()`, `udhcpc_bound()`, `udhcpc_renew()` and `wan_dhcp_renew_state_snapshot()`; implement only after a deterministic regression proves an unsafe interleaving.

## 2027-01-02 — Enforce PID 1 queue semantics in wireless status workflow

- Base SHA: `97b25d347db942944331c956fa3302fd85e244b5`; updates the wireless workflow's inline source contract and handoff/roadmap recovery data.
- Exact wireless run #53186166826 on `4b2df87255413db10faef8c872b34633effef43a` passed the shared alias-dispatch and guest-isolation checkers, then failed in the final inline assertion because it still required `ret = rc_manual_toggle_radio_status(...)` and `rc_manual_change_radio_status(...)` directly inside short-lived applets. Those applets now correctly return `notify_rc_status(RCN_MANUAL_WIFI_...)`.
- The obsolete source gate is replaced with 14 explicit CLI contracts: exact alias→notification mapping, macro definition, PID 1 matching checked operation, merged action status, and no direct radio/guest mutations in `rc_main`.
- Parent `e0db48e` already added `notify_rc.h` to both wireless and MiniDLNA trigger path lists. Parent `97b25d3` added LAN resolver gateway-before-route-teardown validation; its dedicated resolver route #53186563331 and LAN bridge/wireless settle #53186563309 PASS. WAN DHCP callback #53186563545 was FAIL at last poll and is next to triage; other process, HTTPD, NVRAM, DBDC, wireless, networkmap, XY-C1 and WAN-route jobs remained pending.
- Local compilation is unavailable because container DNS cannot resolve github.com. This exact workflow correction is pending CI; no compile, firmware or hardware result is claimed.
- Next: confirm the full wireless workflow passes and diagnose the WAN DHCP callback failure, then continue an independent P1 service-lifecycle/network-state slice.

## 2027-01-02 — Track notification header dependency in MiniDLNA workflow

- Beijing time: 2027-01-02 03:15 (UTC+8).
- Base SHA: `4b2df87255413db10faef8c872b34633effef43a`; resulting commit: THIS COMMIT (workflow and canonical recovery-record update; no production C behavior changed).
- The shared checker scripts/check_rc_service_alias_dispatch.py, invoked by MiniDLNA's first regression step, reads trunk/user/shared/src/notify_rc.h. The workflow already tracked the checker itself but not this header, so a header-only correction could leave the MiniDLNA checker stale and downstream tests unexecuted. Added the header to both push and pull_request path filters; lists remain identical. The workflow file itself is also tracked, so this correction triggers exact-head validation.
- Fresh validation is required: MiniDLNA #53185634711 on older parent e0127f0 failed before its GNU89/ASan/UBSan and transactional config tests due the stale shared checker; wireless #53186166826 was queued on 4b2df872. No local host test or L3/L4 validation is claimed.
- Next: verify exact-head wireless and MiniDLNA Actions, then continue the P1 RC/PID 1 startup-result or service-lifecycle defect.

## 2027-01-02 — Align guest isolation source contract with PID 1 notification dispatch

- Beijing time: 2027-01-02 03:13 (UTC+8).
- Base SHA: `2f1e7eecdf46186d52ec8be9311c4bd42f919b64`; resulting commit: `4b2df87255413db10faef8c872b34633effef43a` (checker-only).
- Wireless radio-state #53185931312 passed the serialized manual Wi-Fi dispatch checker and preceding radio/guest policy regressions, then failed at scripts/check_guest_lan_isolation_status.py:935: four assertions still expected manual_change_guest_rt/wl() directly in RC CLI aliases. Those aliases now queue RCN_MANUAL_WIFI_*_GUEST_* events for PID 1. The checker now requires each exact event enqueue and prohibits direct mutation; the companion dispatch checker still verifies PID 1's operation and status merge.
- No production C source changed. Replacement wireless validation #53186166826 was queued on this commit. No local checkout tests, firmware build or hardware test are claimed.

## 2027-01-02 — Separate manual wireless event macro names from replacement values

- Beijing time: 2027-01-02 03:11 (UTC+8).
- Base SHA: `e0127f01259bc5c34dfaa5562f88363d0fa27eb9`; resulting commit: `2f1e7eecdf46186d52ec8be9311c4bd42f919b64` (four whitespace-only header corrections).
- The shared PID 1 dispatch checker required a literal space after each event macro identifier, while four token-adjacent #define forms in notify_rc.h failed that contract. Added a visible separator to the four event definitions without changing their replacement strings or runtime semantics.
- The wireless workflow on this SHA passed the alias dispatch checker but later exposed the independent stale guest-isolation caller assertion; that was corrected in 4b2df872. Exact firmware and hardware validation are not claimed.

## 2027-01-01 — Serialize manual Wi-Fi and guest transitions through PID 1

- Base SHA: `af76d0242c5a096bca6bb88f74513e59b98d2b1b`; this atomic source commit is the new `main` head.
- Caller review found that CLI aliases for radio power/enable and guest enable, plus all six GPIO button callbacks, called the manual wireless/bridge operations directly from short-lived `rc` and `gpio_btn` processes. At the same time PID 1 handled scheduled controls and whole-band restarts. On boards where radio control delegates to `restart_wifi_rt/wl()`, shared driver teardown/reload could overlap; concurrent guest changes could interleave bridge membership and isolation operations.
- All manual power-toggle/on/off, persisted radio-enable toggle/on/off, and guest-enable toggle/on/off requests now enqueue named notification events. PID 1 performs the existing checked functions and merges their result into the notification's failure marker. CLI and GPIO paths share the same serialized execution path; no per-process direct driver/bridge mutation remains at these entry points.
- Expanded `check_rc_service_alias_dispatch.py` to verify all 18 event definitions/handlers, all public RC aliases, six GPIO callback mappings, no direct operation calls in those entry points, and result merging. Wireless workflow now tracks `notify_rc.h` in both push and PR filters.
- Exact-head wireless-radio-state Actions are pending. Local test execution remains unavailable because this container cannot resolve github.com; no firmware build or hardware validation is claimed.
- Previously validated in this session: networkmap ARP snapshot #53183573661 PASS; storage hotplug #53183842350 PASS; AI docs #53183842368 PASS; process lifecycle #53183573753 PASS; HTTPD #53183842354 PASS; 802.1X #53183842188 PASS; six MiniUPnP checks #53183842261/#53183842306/#53183842259/#53183842314/#53183842348/#53183842256 PASS. XY-C1 #53183842383 passed its job but skipped Build/TRX/artifact stages, so no L3 claim.
- Next: validate the wireless dispatch change on its exact SHA, then continue another caller-backed P1 slice.

## 2027-01-01 — Align storage hotplug WINS source contract and restore handoff checkpoint accuracy

- Base SHA: `b5386798872e624e2ff14ac6a8c625279ccd3068`; resulting commit: THIS COMMIT.
- The networkmap signal/lifecycle workflow #53183573661 PASS, including the GNU89 ARP snapshot regression and source checker; workflow-size #53183573627 PASS. Process lifecycle #53183573753, HTTPD #53183573601, 802.1X #53183573623 and six MiniUPnP checks #53183573619/#53183573626/#53183573653/#53183573655/#53183573658/#53183573687 PASS.
- AI docs #53183573689 failed only because the handoff omitted the exact mandatory-checkpoint sentence; restored the repository-required wording.
- Storage hotplug #53183103293 on product SHA 1752e307 completed FAIL after its test steps passed. Its source checker still expected samba_nmbd_presence_may_have_changed(), while the caller uses samba_nmbd_dhcp_refresh_required(before, after, service_status). Updated the stale contract and added an assertion that the launch status participates in that reconciliation call.
- On exact SHA 06c859, Samba #53183358139 PASS. On the networkmap source SHA, XY-C1 #53183573710 and NVRAM transaction audit #53183573633 were still in progress at last poll.
- A local clone/host-test attempt failed because the container could not resolve github.com; no local compile/test is claimed. The exact networkmap GitHub Actions host regression did pass.
- Next: verify storage-hotplug and AI docs on THIS COMMIT, then close pending XY-C1/NVRAM checks before selecting a distinct caller-backed P1 task.
## 2027-01-01 — Snapshot networkmap ARP inputs in one checked NVRAM transaction

- Base SHA: `06c8590ad710f3303b2e24de352fcf1f17ea73f6`; resulting commit: THIS COMMIT.
- Caller review found `nmap_init()` read `lan_hwaddr`, `lan_ipaddr_t` and `lan_netmask_t` with three independent `nvram_safe_get()` calls. DHCP lease publication updates the LAN address/netmask tuple transactionally, so a scan could mix generations; each safe getter also hid backend/lock failures as empty strings.
- Added one checked begin/get/end snapshot under the shared-userland NVRAM transaction lock. Values are copied before the cache's next read; missing, oversized, read-failed or release-failed snapshots are rejected and cleared. The first read error remains primary over a later release error.
- Added GNU89/ASan/UBSan policy regression coverage for the single ordered transaction and begin/read/missing/oversize/release failure paths. Updated source-contract assertions, both workflow path filters and the Makefile dependency.
- Exact-head networkmap Actions are pending. Local tests NOT RUN (no checkout); no firmware/TRX or L4 hardware validation is claimed.
- Prior 96f8484 SHA had XY-C1 Build, TRX verification and artifact upload PASS (#53181237335; artifact `18419062395`). That result is not evidence for this changed source tree.
- Next: verify networkmap Actions on THIS COMMIT, reconcile parent HTTPD #53183358230 and any pending WINS-hotplug run, then continue a distinct caller-backed P1 service-lifecycle/network-state review.

## 2027-01-01 — Align Samba lifecycle source checker with failed-start WINS reconciliation

- Base SHA: `1752e307a65a8037ed255dc39df4bc23e5d88867`; resulting commit: THIS COMMIT.
- Samba share #53183103275 passed the GNU89 config-publication and detached-daemon rollback tests, then failed at the old inline source assertion in `start_stor_apps()`. It still searched for `samba_nmbd_presence_may_have_changed()`; product code now gates the refresh via `samba_nmbd_dhcp_refresh_required(before, after, service_status)`. Updated the checker to require the new helper call and preserve after-scan -> refresh-policy -> DHCP enqueue order.
- The new policy regression for stable ABSENT -> ABSENT with failed `run_samba()` passed in the same Samba workflow before the later inline checker failed.
- Storage hotplug #53183103293 was running its Transmission/Aria startup status checks at last poll, with no preceding failed step.
- No production C changes in this checker-only commit. Local host tests NOT RUN; target firmware/TRX and L4 router validation NOT VERIFIED.
- Next: verify exact-head Samba and storage-hotplug workflows; then continue a separate P1 source issue.

## 2027-01-01 — Reconcile WINS DHCP publication after stable-absent failed Samba hotplug start

- Base SHA: `5c19725601787ff070402191a5ceb427c65ef7ff`; resulting commit: THIS COMMIT.
- Caller trace found a stale-publication gap in `start_stor_apps()`: it refreshed DNSMasq only when the before/after nmbd inventory differed. If nmbd had already crashed before the pre-scan and the subsequent `run_samba()` retry failed, the inventory remained ABSENT -> ABSENT and no DHCP refresh was queued. DNSMasq's local WINS option is process-gated; `watchdog.c` has no nmbd recovery/refresh monitor, while explicit restart notification paths are separate.
- Added `samba_nmbd_dhcp_refresh_required(before, after, samba_start_status)` to refresh on the usual presence transitions and also on failed Samba startup with nmbd absent at both endpoints. Stable absent/success and stable running/unrelated-failure remain no-refresh. The caller retains the checked WINS selector gate, preserving no-refresh when WINS is disabled and fail-closed refresh when the selector is unreadable.
- Extended GNU89 policy regression and storage-hotplug source contract. Fresh exact-head Samba and storage-hotplug Actions are required; no local checkout/host tests, firmware artifact or L4 device validation.
- Prior WINS selector-generation fix remains PASS on product SHA `96f8484...`: Samba run #53181656332 (22 steps) and workflow-size #53181656429. AI docs #53181884107, MiniUPnP #53181884083 and 802.1X event-loop #53181884110 PASS on its checker-only descendant.
- Next: inspect exact-head Samba/storage/AI/size Actions for THIS COMMIT; then recheck the original XY-C1, storage-hotplug and process-lifecycle runs.

## 2027-01-01 — Restore required handoff section heading

- Base SHA: `f8a9d2fd08ef059bb7e995d97972b421a7c764f8`; resulting commit: THIS COMMIT.
- Samba share configuration stability #53181656332 PASS on `f8a9d2fd08ef059bb7e995d97972b421a7c764f8`; all 22 job steps passed, including config publication/rollback regressions, inline WINS generation-order contract and the new standalone `check_samba_wins_restart_refresh.py`.
- Workflow-size guard #53181656429 PASS on `f8a9d2fd08ef059bb7e995d97972b421a7c764f8`.
- AI handoff docs #53181656375 failed only because the handoff used `## Active source task` instead of the checker's required exact heading `## Active task`. Restored the canonical heading; atomic commit wording and the `Before context exhaustion` rule are already present.
- Other exact-head workflows on `f8a9d2fd08ef059bb7e995d97972b421a7c764f8` were still running at last check; this doc-only commit should re-run handoff validation.
- Next: verify AI docs on the new SHA and reconcile remaining CI tied to the WINS source change. No local tests, target firmware/TRX or L4 hardware checks claimed.

## 2027-01-01 — Fix WINS post-state checker token and handoff checkpoint wording

- Base SHA: `0d3e7012248c809f777e222cb33bd12be80ba43f`; resulting commit: THIS COMMIT.
- Fresh Samba run #53181468004 compiled and ran both C regressions, then stopped in the updated inline source contract. The traceback was at embedded Python line 568: the post-state getter is split over two C source lines, so the exact literal including `&wins_after_enabled` and whitespace did not match. Changed the source check to locate the stable function-call prefix and independently assert the output argument in the relevant span.
- Fresh AI handoff run #53181467824 reached the documentation checker and failed only because the handoff lacked the literal phrase `Before context exhaustion`. Added that phrase and the required action to the mandatory checkpoint rule.
- Workflow-size guard #53181467899 PASS on parent `0d3e7012...`. The Samba standalone WINS helper checker was skipped by the inline source-check failure and needs a fresh run.
- Storage hotplug #53181237289, XY-C1 #53181237335 and process lifecycle #53181237436 on `96f8484...` were still running at last poll; storage daemon start/stop #53181237364 PASS on that parent SHA.
- No local host tests. No target firmware/TRX/artifact PASS or L4 hardware validation claimed.
- Next: verify the new exact-head Samba inline/standalone checks and AI docs; reconcile the older in-progress storage/XY-C1/lifecycle runs.

## 2027-01-01 — Repair Samba WINS and AI handoff checker expectations

- Base SHA: `96f8484a3c6b9e946b1fd769706144b620d25b12`; resulting commit: THIS COMMIT.
- Samba run #53181237326 compiled and ran the GNU89/ASan/UBSan process-policy regression, including the new WINS before/after selector cases, then failed in its inline Python source contract at line 566. The contract still required `samba_wins_dhcp_refresh_required()` in `restart_smbd()`; production now uses the dual-snapshot `samba_wins_dhcp_refresh_required_for_restart()` after a checked post-transition read. Updated the inline assertion to require unlock -> post-state read -> dual-snapshot decision -> DNSMasq refresh and reject the removed helper.
- AI handoff run #53181237226 failed because the handoff rule did not contain the exact literal phrase `one atomic main commit`. Reworded the rule so the checker can validate the same complete-tree, one-commit, expected-SHA non-forced CAS procedure.
- The new standalone WINS checker was skipped by the earlier inline failure; both inline and standalone checks need fresh exact-head validation.
- Storage hotplug #53181237289, workflow-size #53181237367, XY-C1 #53181237335, storage-stop #53181237364 and process lifecycle #53181237436 were pending/in progress at the last poll. No firmware/TRX/artifact PASS is claimed; local tests and L4 hardware NOT RUN.
- Next: verify exact-head Samba, AI docs and size guard, then reconcile outstanding runs before resuming P1 lifecycle work.

## 2027-01-01 — Close the WINS selector-generation race during Samba restart

- Base SHA: `d6033b463d50db2818c6c04e4e0698633cd84ce9`; resulting commit: THIS COMMIT.
- Caller trace found that `restart_smbd()` made its DHCP option-44 refresh decision from the preflight `wins_enable` read, while `run_samba()` / `start_wins()` independently re-read the selector under their own publication locks before rendering/starting nmbd. A concurrent 0 -> 1 change could therefore start WINS but skip the DHCP refresh.
- Added a post-transition checked WINS selector read and a policy that refreshes on either enabled endpoint or either unknown/invalid selector; stable 0 -> 0 still avoids a needless dnsmasq restart. Added GNU89 policy cases for 0 -> 1, 1 -> 0, stable disabled, unknown/invalid reads and no attempted restart. Added exact source-order contract.
- This commit is the implementation and regression; exact-head Samba/storage/XY-C1 Actions must provide verification. No local checkout, target firmware or L4 hardware test is available.
- Next: inspect exact-head Actions for this commit, then continue the next distinct P1 service/network-state defect.

## 2027-01-01 — Align wireless radio errno checker with coherent iNIC selector snapshot

- Base SHA: `e3627d64c492b7cfbe497e2ad2c507dd0c81cc77`; resulting commit: THIS COMMIT.
- Exact Wireless radio run #53179570416 passed source/policy steps 3–25, then failed in step 26, `Verify wireless radio-control errors retain their backend cause`. The complete job log shows `scripts/check_wireless_radio_control_error.py:785` raised `ValueError: substring not found`.
- Root cause: this source contract still expected removed `policy_status / cannot read inic_disable` and `auth_mode_status / cannot read authentication mode` failures directly inside `start_wifi_ap_rt_internal()`. Current implementation uses one checked `wireless_inic_start_config_snapshot_read(&inic_snapshot)` for both selectors and returns through `operation_status` with diagnostic `iNIC startup aborted: cannot read coherent startup configuration`. Updated the checker to validate that single operation-status/errno-restore path, while preserving guest schedule and non-iNIC error checks.
- No production C changed. Snapshot policy GNU89/Werror/ASan/UBSan regression PASS in Wireless 802.1X boot rollback #53178833192 on product SHA `a3a642f...`; USB modem checker #53179398628 PASS on `1d596203...`.
- On `e3627d64c492b7cfbe497e2ad2c507dd0c81cc77`: AI docs #53179570468, workflow size #53179570456, 802.1x event-loop #53179570407, HTTPD #53179570431 and the listed MiniUPnP regression runs PASS. XY-C1 #53179570414 concluded success but Build/TRX/artifact were SKIPPED because this descendant had no additional firmware-input change; no new L3 claim.
- Local host tests NOT RUN (no checkout); L4 hardware NOT VERIFIED.
- Next: verify exact-head Wireless checker and docs/size/source workflows, then resume a distinct P1 service lifecycle/network consistency defect.

## 2027-01-01 — Align iNIC 802.1X auth-mode contract with the shared snapshot

- Base SHA: `1d596203a9e0d5ad883d1f838d66201de9255c3f`; resulting commit: THIS COMMIT.
- After the first checker-repair commit, Wireless radio state #53179398577 passed its updated duplicate iNIC scalar-read contract and earlier guest/auth policy regressions, then failed at workflow step 12 (embedded Python line 72 / workflow line 4025).
- Root cause: a second, independent 802.1X source-contract block still required `wireless_nvram_get_text_status("rt_auth_mode", &auth_mode)` and `wireless_auth_mode_resolve_status()` inside `start_wifi_ap_rt_internal()`. The current implementation intentionally obtains `inic_disable` and `rt_auth_mode` together via `wireless_inic_start_config_snapshot_read(&inic_snapshot)`, then consumes `inic_enabled` and `requires_8021x`. Updated the contract to enforce the new coherent snapshot, field copies and fail-closed return before `start_inic_mii()`, while rejecting the removed independent auth-mode read.
- USB modem workflow #53179398628 was queued/in progress on parent SHA `1d596203...`; AI handoff #53179398578 and workflow-size guard #53179398651 PASS. XY-C1 #53179398648 was still in progress. Process lifecycle #53178833390 PASS on the preceding product SHA; DBDC #53178833264 remained pending/in progress on that original SHA.
- Workflow-only checker correction; no production C changed. Local host tests NOT RUN. Target firmware / L4 hardware NOT VERIFIED.
- Next: verify Wireless through its remaining C and source tests, USB MAN contract, AI/size and XY-C1 on THIS COMMIT; then continue P1 service-lifecycle/network-state review.

## 2027-01-01 — Align wireless iNIC and USB modem MAN source contracts with snapshot code

- Base SHA: `a3a642f2f960251a7534aff3143c3dfe121cd9d7`; resulting commit: THIS COMMIT.
- Wireless radio state #53178833254 failed at embedded Python assertion 1673. The workflow already had a new iNIC snapshot contract earlier in the script, but a duplicated later block still expected `nvram_get_checked("inic_disable")`, `rc_wan_nvram_read_int_status()` and `wireless_inic_start_enabled()` inside `start_wifi_ap_rt_internal()`. Updated it to require `wireless_inic_start_config_snapshot_read(&inic_snapshot)`, both candidate field assignments, error-return ordering before iNIC startup, and absence of the obsolete independent readers.
- USB modem identity #53178833235 passed compiled policy regressions 3–18 and failed at its stale MAN teardown contract (embedded Python line 827), which required a direct `get_usb_modem_wan_status()` read and explicit zero assignment. Current `man_down_internal()` consumes protocol/modem/DNS fields from `wan_man_gateway_route_snapshot_read()` after monitor-pause status accumulation and resolves the coherent tuple with `wan_teardown_man_dns_route_remove_options_resolve()`. Updated the source contract to verify this route-snapshot ordering and selector-field consumption, while rejecting the old independent getter.
- This is a workflow-contract repair; no production C source changed. New exact-head Actions are required to run the iNIC ASan/UBSan snapshot policy test and complete the USB modem checker.
- Local host tests NOT RUN (no checkout). Firmware target build and L4 physical-router validation NOT VERIFIED.
- Next: verify Wireless, USB modem, AI handoff and workflow-size Actions on THIS COMMIT, then recheck process lifecycle/XY-C1/DBDC runs and proceed to the next P1 lifecycle/network-state task.

## 2027-01-01 — Snapshot iNIC enable and 802.1X selectors atomically

- Base SHA: `34478229aa3de49de3256d36a249bb770f5a8364`; resulting commit: THIS COMMIT.
- RT3352 iNIC startup read `inic_disable` and later `rt_auth_mode` outside one NVRAM transaction. A concurrent configuration apply could mix generations for selectors that jointly govern iNIC activation and bridge/802.1X membership.
- Added a two-key checked snapshot via `rc_wan_nvram_copy_snapshot()`, parsing the disable selector and resolving auth mode only after the transaction closes successfully. `start_wifi_ap_rt_internal()` now consumes the tuple before guest schedule, radio or bridge changes.
- Added fake-transaction cases for one begin/end around both keys, read order, legacy missing-key defaults, auth read failure, malformed disable value, begin failure and close failure. Updated the wireless workflow source contract to require the shared snapshot and reject independent old reads.
- Base SHA `34478229aa3de49de3256d36a249bb770f5a8364`: all 11 push Actions PASS (Detect-internet #53178493683 and AI docs #53178493712 included). Local host tests NOT RUN; new exact-head Actions PENDING.
- Firmware target build and L4 physical router validation NOT VERIFIED.
- Next: inspect exact-head Wireless radio state and AI handoff Actions, then continue the next P1 lifecycle/network-state item.

## 2027-01-02 — Repair detect_internet workflow block indentation

- Base SHA: `f784d518dcbd187dcfd39c9a6df396ce5e4dde11`; resulting commit: THIS COMMIT.
- The first stale-helper correction updated the MAN snapshot anchor but left three embedded Python lines with less indentation than the enclosing YAML `run: |` block. Exact-head detect workflow #53178387379 therefore failed before creating a job; the run was named after the workflow file and the jobs endpoint returned an empty list.
- Restored the consistent workflow/Python indentation for the multi-line `man_down.index(...)` contract. It now checks the exact production call `wan_man_gateway_route_snapshot_read(unit, &snapshot)`, retains pause -> status accumulation -> log -> snapshot ordering, and asserts the removed `wan_man_gateway_snapshot()` name is absent.
- Product C is unchanged. Local host tests NOT RUN (no checkout). Fresh exact-head Actions for THIS COMMIT are required. L3 source build on the separate product SHA `40f462963012c5adcab1de60bf2491b1a81b21ff` passed XY-C1 #53176435877; L4 hardware NOT VERIFIED.
- Next: verify detect-internet/docs/size Actions on THIS COMMIT, then continue P1 RC/PID 1 startup-result propagation outside already closed slices.

## 2027-01-02 — Align detect_internet teardown contract with coherent MAN route snapshot

- Base SHA: `11d844e730b30dd87f887dc49cf16ac358e54bbf`; resulting commit: THIS COMMIT.
- Exact detect_internet push run #53176436158 on production SHA `40f462963012c5adcab1de60bf2491b1a81b21ff` passed the GNU89 signal policy, checked endpoint, interrupted-connect, bounded daemon-readiness and NVRAM retry tests, then failed in the final embedded source contract with `ValueError: substring not found`.
- Root cause: the workflow still searched `man_down_internal()` for the removed `wan_man_gateway_snapshot()` call. Current production code uses `wan_man_gateway_route_snapshot_read(unit, &snapshot)` after monitor-pause status accumulation and logging. Updated the workflow contract to that exact call and added an explicit assertion that the obsolete helper is absent; retained the ordering checks. Product C source unchanged.
- Local host tests NOT RUN (no checkout). Exact-head Actions for THIS COMMIT: PENDING until checked. XY-C1 Build/TRX/artifact on the product source SHA above PASS (#53176435877); DBDC #53176435925 was partially PENDING at last observation. L4 hardware NOT VERIFIED.
- Next: verify this commit's detect_internet/docs/size Actions and recheck the outstanding DBDC board; then resume P1 RC/PID 1 startup-result propagation outside already closed slices.

## 2027-01-01 — Align UPnP runtime checker with normalized AP selector

- Base SHA: `200cbca40a6cdd3873680e7e38582601956c05e9`; resulting commit: THIS COMMIT.
- Firewall Startup run #53176813745 failed at its final `scripts/check_upnp_firewall_restart.py` step. All earlier checks passed, including GNU89 firewall startup policy regression and inbound listener containment.
- The checker expected raw `mode_read_status,is_ap_mode` arguments in `miniupnpd_runtime_firewall_authorization_status()`, but the runtime service correctly uses normalized `checked_mode_read_status,checked_is_ap_mode`. Updated the checker to require the checked arguments and the selector normalization call.
- Exact-head AI handoff docs #53176813758 PASS; workflow-size guard #53176813706 PASS. Local tests NOT RUN (no checkout). New exact-head Actions PENDING.
- XY-C1 #53176435877 and Wireless DBDC #53176435925 were pending at last observation on product SHA `40f462963012c5adcab1de60bf2491b1a81b21ff`; recheck.
- L4 physical-router validation NOT VERIFIED. Next: inspect exact-head Firewall Startup/docs, then proceed to P1 lifecycle/network-state work.

## 2027-01-01 — Fix Firewall Startup workflow newline escaping

- Base SHA: `40f462963012c5adcab1de60bf2491b1a81b21ff`; resulting commit: THIS COMMIT.
- Firewall Startup run #53176436044 failed at step 14 with IndexError in the newly added boot-setter source extractor. The embedded Python used a double-escaped newline literal and therefore could not split on the C declaration's actual line break.
- Changed the boot-setter and closing-brace split literals to single Python newline escapes. No production code changed.
- Evidence on base SHA: firewall GNU89 startup policy compile/regression step 9 PASS; AI handoff docs #53176435371 PASS; AP/router checked-consumer #53176435954 PASS; workflow-size guard, HTTPD, 802.1X and WAN route peer runs PASS. XY-C1 #53176435877, Wireless DBDC #53176435925 and process lifecycle #53176435977 were still running at last poll.
- Local host tests NOT RUN (no checkout). New exact-head Actions PENDING; L4 hardware NOT VERIFIED.
- Next: inspect exact-head Firewall Startup, docs, XY-C1, DBDC and process lifecycle.

## 2027-01-01 — Normalize AP selector before service boot and runtime authorization

- Base SHA: `70dd6219eecd473040506b216a005e63a4d73736`; resulting commit: THIS COMMIT.
- Firewall policy helpers reject AP selector values outside 0/1, but the `services.c` boot snapshot and AP-boot tracker still used raw C truthiness. This could leave contradictory AP-looking bookkeeping while the authorization helper denied the malformed value.
- Added a checked selector-status helper and normalized the boot setter plus runtime refresh inputs before protected-listener, VPN and UPnP authorization decisions. Backend read errors remain errors; successful reads with selector 2/-1 become EINVAL. AP runtime-state promotion requires selector exactly 1.
- Added GNU89 regressions for canonical 0/1, invalid 2/-1 and backend error preservation; Firewall Startup workflow now checks both integration boundaries.
- Base SHA `70dd6219eecd473040506b216a005e63a4d73736`: Firewall Startup #53175669782 and AI handoff #53175669783 PASS; process inventory #53175669878, NVRAM audit #53175670042, HTTPD, 802.1X and completed MiniUPnP checks PASS. XY-C1 #53175669867, Wireless DBDC #53175669828 and process inventory/lifecycle #53175669812 were IN_PROGRESS.
- Local host test NOT RUN. Exact-head Actions for THIS COMMIT pending; L4 hardware NOT VERIFIED.
- Next: inspect exact-head Firewall Startup, docs, XY-C1, DBDC and process lifecycle, then continue P1 service-lifecycle/network-state work.

## 2027-01-01 — Normalize AP selector semantics across firewall boot and reconciliation gates

- Base SHA: `983bf081f095af67c493ee7d5feb1c082a0c9b8b`; resulting commit: THIS COMMIT.
- Follow-up review found the same truthy AP selector pattern in boot authorization, generic runtime listener reconciliation and AP-boot exception reconciliation. Unlike the runtime start decision, these helpers could treat any nonzero value as an AP mode: boot might bypass firewall readiness; the pre-dispatch path might skip containment for a malformed value even while the final start gate rejects it.
- Updated all three helpers to recognize AP only for exactly 1 and router only for exactly 0. Invalid current selectors trigger fail-closed containment; an already-revoked AP boot exception does not cause an unnecessary repeat stop.
- Extended GNU89 regression coverage for selector values 2 and -1 in boot, generic runtime refresh and AP-boot exception scheduling.
- Base SHA `983bf081f095af67c493ee7d5feb1c082a0c9b8b`: AI handoff #53175426346, AP/router checked-consumer #53175426362, process inventory #53175426308 and 802.1X #53175426312 had passed at last poll; Firewall Startup #53175426565, XY-C1 #53175426548 and several other checks remained in progress. Local test NOT RUN.
- Next: exact-head Firewall Startup, XY-C1 and AI handoff validation for THIS COMMIT; L4 hardware NOT VERIFIED.

## 2027-01-01 — Reject noncanonical AP selector in protected listener runtime policy

- Base SHA: `bd4697a6caee14ca2a16f044b26f12ad957eae0c`; resulting commit: THIS COMMIT.
- `firewall_startup_policy_protected_listener_runtime_refresh_allowed()` previously treated every nonzero AP selector as verified AP. The adjacent mode-state helper recognizes only 0/1; an invalid value such as 2 could therefore keep the state UNVERIFIED while telling the service refresh to skip protected-listener containment callbacks.
- Changed the exception to require exactly `current_is_ap_mode == 1`; nonzero noncanonical values now fail closed. Extended the GNU89 policy regression with selector values 2 and -1.
- This closes a defensive policy-contract mismatch. The normal AP-mode reader is expected to normalize values to 0/1; no claim is made that persisted NVRAM currently emits these invalid integers.
- Base SHA `bd4697a6caee14ca2a16f044b26f12ad957eae0c`: all 12 exact-head push Actions PASS, including WAN route #53174900283, AI handoff #53174900353 and XY-C1 #53174900296. Local host test NOT RUN. New exact-head Actions PENDING.
- L3 XY-C1 workflow PASS on the base SHA; new SHA requires independent validation. L4 physical router NOT VERIFIED.
- Next: inspect exact-head Firewall Startup, XY-C1 and AI handoff runs; then continue P1 service-lifecycle/network-state work.

## 2027-01-01 — Correct MAN route selector contract and restore end-of-session checkpoint

- Base SHA: 2b789f1918f33f6121e2334ee9995600dec8de50.
- WAN route status run #53174570306 failed in its embedded snapshot transaction contract: it searched for `proto_name,snapshot.proto_text`, but production passes `snapshot->proto_text`; the modem and DNS selector destinations likewise use pointer-member syntax. Corrected all three assertions without changing product C.
- AI handoff documentation run #53174570292 failed because `SESSION_HANDOFF.md` lacked the mandatory end-of-session accuracy checkpoint. Restored the validator-required checkpoint language, PENDING-to-PASS/FAIL recording, conditional no-op gate and continuous-execution rules.
- Exact-head WAN route status, AI handoff docs and remaining triggered Actions must be checked on the resulting commit.

## 2027-01-02 — Align MAN teardown ordering contract with route snapshot

- Beijing time: 2027-01-02 01:42 (UTC+8).
- Base SHA: `d2c5b18d26ba296439a74ffebe3d3a5bb84d920d`; resulting commit: THIS COMMIT.
- Scope: `.github/workflows/wan-route-status.yml`, `SESSION_HANDOFF.md`, and `dev_log.md`. No product source changed.
- Finding: the workflow's MAN teardown ordering assertion still used the removed `wan_man_gateway_snapshot(` call as its first-cleanup marker. The production code now calls `wan_man_gateway_route_snapshot_read(unit, &snapshot)` after monitor-pause status accumulation and before route cleanup. The previously failing exact-head run stopped earlier at a split-line function extractor, so this latent stale assertion was found by comparing the current workflow with the implementation rather than claiming it had already failed at runtime.
- Fix: point the MAN ordering marker at the actual coherent route snapshot call, retaining the pause -> status accumulation -> snapshot -> cleanup ordering check. The companion commit `d2c5b18d26ba296439a74ffebe3d3a5bb84d920d` had already corrected the split-line function extractor.
- Local host tests: NOT RUN (no local repository checkout). Exact-head push Actions for THIS COMMIT: PENDING.
- At preparation, WAN route status run `#53174402905` on `d2c5b18d26ba296439a74ffebe3d3a5bb84d920d` remained IN_PROGRESS; AI handoff docs `#53174402790` passed. Other checks on that SHA included completed passes and pending HTTPD/XY-C1 workflows.
- Validation boundary: L1 source/workflow inspection PASS; L2 exact-head Actions pending; L3 target build and L4 hardware validation NOT VERIFIED.
- Next: inspect the WAN route status and AI handoff push runs for this commit, then continue the next unfinished stability item if the WAN check passes.

## 2027-01-01 — Match split-line MAN route snapshot signature in workflow

- Base SHA: 866014698aa5243d91b61bdf3a8640fe9a3fb2e9.
- WAN route operation status #53173975885 failed in its embedded source contract. The helper extraction passed its MAN teardown pause/log assertions, then called `body()` with the one-line signature `wan_man_gateway_route_snapshot_read(int unit, ...)`; the actual C definition splits immediately after `read(`. Python raised `ValueError: substring not found`.
- Changed the workflow extractor anchor to the unique `wan_man_gateway_route_snapshot_read(` prefix. Retained the checks for snapshot clearing, invalid-unit rejection, seven NVRAM reads, ordered required keys and selectors, transaction close/invalidation and teardown call site.
- New exact-head WAN route status run and all triggered Actions must be verified before proceeding.

## 2027-01-01 — Update WAN route status workflow for coherent MAN teardown

- Base SHA: 861ecf56a06f15ddeb46dd2082aa93e135b70b35.
- WAN route status run #53173248847 on 5168a6dedb345b76df9a664215c360409df78ae8 first failed at `scripts/check_wan_dns_read_status.py:778`; its obsolete standalone-selector assertions were replaced in 861ecf56a06f15ddeb46dd2082aa93e135b70b35.
- The exact-head rerun #53173611051 passed that updated Python checker but failed at the workflow's own later source contract, which still extracted the deleted `wan_man_gateway_snapshot()` helper (Python ValueError from `body()`). Route cleanup policy tests and other earlier checks passed.
- Updated `.github/workflows/wan-route-status.yml` to validate `wan_man_gateway_route_snapshot_read()`: clear-before-unit-validation, one seven-read transaction, ordered required MAN keys and selectors, close/invalidation behavior, and the new call site. The remaining transactional text-copy checks are preserved.
- WAN teardown stability #531736110? previous exact 861 run and AI docs #53173611036 passed; this workflow contract change requires fresh exact-head Actions.

## 2027-01-01 — Align WAN DNS-read checker with coherent MAN teardown

- Base SHA: 5168a6dedb345b76df9a664215c360409df78ae8.
- Exact-head WAN teardown stability #53173248865 and AI handoff docs #53173248835 passed. WAN route operation status #53173248847 failed at `scripts/check_wan_dns_read_status.py:778`: it still required the separate protocol and `dnsenable_x` getters removed from `man_down_internal()`.
- All earlier WAN route regression checks in that job, including PPPoE relay, checked VLAN, DHCP/static route policy and MAN cleanup policy compile/run, passed before the stale source assertion failed.
- Replaced the obsolete checker clause with assertions for the shared route/selector snapshot, teardown-specific selector resolver, checked gateway-only fallback after required tuple failure, propagated selector errors, and absence of independent protocol/modem/DNS getters.
- Exact-head WAN route status Actions for this correction are required.

## 2027-01-01 — Align MAN teardown source checker with unified route snapshot

- WAN teardown run #53172864405 on 4330ed0d907a6adb02db930ffd3e5202622f0d99 failed at `scripts/check_wan_manual_gateway.py:298`: it still required the deleted four-field `wan_man_gateway_snapshot()` helper. Earlier in the same job, route-state, bridge rollback, bridge IPv6 and WAN teardown status checks passed; the stale helper assertion stopped the job before its C compilation step.
- Replaced the obsolete assertion with checks for coherent seven-field transaction ordering, output invalidation, initialize-before-invalid-unit validation, the gateway-only fallback and teardown selector resolution. Added assertions that independent selector getters are absent and that the new cleanup-policy regression is registered.
- Exact-head WAN teardown Actions for this correction are required.

## 2027-01-01 — Clear MAN route snapshot before invalid-unit rejection

- Follow-up to `4330ed0d907a6adb02db930ffd3e5202622f0d99`: the route snapshot helper previously rejected `unit < 0` before clearing its output, while MAN teardown's deliberate gateway-only fallback could then inspect an uninitialized gateway buffer.
- Moved the null-output check ahead of initialization, then zeroed the full snapshot before validating the unit. Added a source-order assertion to WAN teardown Actions.
- WAN interface teardown run #53172864405 for the preceding commit was QUEUED at the last check; this commit requires its own exact-head run.

## 2027-01-01 — Use one NVRAM generation for MAN route teardown

- Base SHA: 613725aa411369ed29ac72efbbab63cb4c2fc4db.
- Found an asymmetric MAN route transition: `add_man_gateway_routes()` already used the seven-value coherent MAN route snapshot, while `man_down_internal()` read gateway/address/netmask/DNS transactionally and then independently sampled WAN protocol, modem ownership and `dnsenable_x`. Route data and cleanup policy could therefore describe different NVRAM generations.
- Refactored teardown to use `wan_man_gateway_route_snapshot_read()`; preserved the separately checked gateway-only fallback after required-tuple failure and kept partial address/netmask/DNS fields invalidated.
- Added teardown-specific selector resolution: unknown protocol is cleared, unknown modem/DNS selectors still permit idempotent stale DNS-route removal, while confirmed modem ownership/manual DNS suppress it. Added policy regressions and a WAN teardown workflow source contract.
- Prior firewall slice 613725aa411369ed29ac72efbbab63cb4c2fc4db: Firewall Startup Stability, HTTPD Security, WAN route, WAN DHCP callback, NVRAM transaction audit, AI handoff docs and workflow-size guard all PASS. XY-C1 and Wireless DBDC were PENDING at last poll.
- Target firmware L3 build and router hardware L4 validation: NOT RUN.

## 2027-01-02 — Include the MAN endpoint in the coherent firewall WAN snapshot

- Base SHA: 7a614ee37b52fc20dad7d73fe4314df2e497eedd.
- Audited `wanx_ipaddr` lifecycle: MAN DHCP lease publication uses the `wanx_` namespace and a transactional lease snapshot; manual endpoint setup publishes the same global endpoint; MAN teardown/reset clears it. Firewall IPv4 MAN/NAT rules consume this address as `man_ip`.
- The standalone read could pair the MAN endpoint from one NVRAM generation with a different WAN protocol/address/interface tuple. Added `wanx_ipaddr` as the sixth checked field, removed the independent getter and copied the value from the same snapshot.
- Extended generation consistency, nonzero unit, missing values, all six read-failure positions, begin/end failures and oversize rejection. Updated the direct checker and Firewall Startup Stability/HTTPD source contracts.
- Corrected HTTPD's function extractor so it anchors after the forward declaration at the actual definition; the previous Python line 1008 failed with `ValueError: substring not found`. AI handoff validation #53171477033 passed after restoring the required verification-boundary section.
- At base SHA 7a614ee37b52fc20dad7d73fe4314df2e497eedd, HTTPD #53171304645 and WAN route #53171304659 passed; WAN DHCP #53171304685 passed; XY-C1 #53171304716 remained in progress. Fresh exact-head Actions are required.
- Local host C test outside Actions: NOT RUN. Target L3 and hardware L4: NOT RUN.

## 2027-01-02 — Restore required verification-boundary handoff section

- Base SHA: 5e79cffc1d6ef13d4311fa678e03e6dd25e2a5e7.
- AI handoff documentation run #53171304617 failed because SESSION_HANDOFF.md omitted the mandatory `## Verification boundary` heading; all other required section checks were not implicated.
- Restored the required heading with exact, SHA-scoped Actions state. This is a documentation-contract correction only; route and XY-C1 workflow runs on the base SHA were still pending.
- Fresh exact-head AI handoff documentation validation is required. No local tests outside Actions; target L3/L4 remain NOT RUN.

## 2027-01-02 — Update WAN/firewall status checker for transactional interface identity

- Base SHA: 45333553e7c11e64b18e9f1b7601c912297f401e.
- WAN route operation status run #53170504854 failed after the route tests passed because `scripts/check_wan_firewall_status.py` still searched for `get_wan_unit_value_copy_status(unit,"ifname",man_if,...)`, removed when interface identities were moved into the checked firewall snapshot.
- XY-C1 run #53170750067 stopped at the same route/firewall source-contract step; the firmware build stage was skipped after that static-contract failure. This is not evidence of a target firmware build failure.
- Updated the checker to require the single `firewall_wan_ipv4_snapshot_read()` transaction, consume both interface fields from it, validate them before the `rp_filter` network-policy mutation, and reject independent `ifname`/`ifname_t` getters and the old unchecked MAN helper.
- At prior exact heads: Firewall Startup Stability #53170750318 PASS on `7e08d510...`; HTTPD #53170924812, handoff #53170928152 and workflow-size guard #53170924976 PASS on `45333553...`; NVRAM audit #53170750181 and workflow-size guard #53170750179 PASS on `7e08d510...`. This checker change awaits fresh Actions.
- No local route checker execution was performed outside Actions. Target firmware L3 build and hardware L4 validation remain NOT RUN.

## 2027-01-02 — Correct HTTPD's WAN tuple source-order assertion

- Base SHA: 7e08d5100de87e411ea20d42cfda27a9c909479b.
- Exact HTTPD Authentication/Security push run #53170505238 on the previous five-field snapshot commit failed in the new static source-order assertion. Both MAN and WAN interface strings are deliberately copied immediately after the transactional tuple read; the source then validates MAN and WAN in sequence before rule generation. The test had incorrectly required WAN copy after MAN validation, which did not match the implementation.
- Corrected the contract to require tuple read -> MAN copy -> WAN copy -> MAN validation -> WAN validation -> raw-rule generation. No production code change is required for this CI failure.
- The regression-count follow-up is commit 7e08d5100de87e411ea20d42cfda27a9c909479b; fresh exact-head Actions are pending on the next commit.
- Next after CI passes: verify `wanx_ipaddr` lifecycle semantics before any additional snapshot expansion. Local test outside Actions: NOT RUN; target L3/L4: NOT RUN.

## 2027-01-02 — Correct five-field WAN snapshot close-failure regression

- Base SHA: f69d5ffac6b36ce2f5e2fefbe12c4ae476bf1f78.
- Exact Firewall Startup Stability push run #53170504802 exposed one stale test assertion: the WAN snapshot now reads five fields, but the end-transaction failure test still expected two successful reads. The correct behavior is five gets followed by one failed transaction close, with every output cleared.
- Updated the close-failure read count and asserted all five buffers are cleared on begin/end failures. Updated the top-level Firewall Startup Stability source contract from the old two-field test name and policy checks to all five fields and the new malformed-selector/oversized-tuple regression cases.
- Production snapshot code compiled in the failed Action before the assertion. No out-of-workflow local test was run. The fix requires fresh exact-head Actions.
- Next after PASS: inspect the semantics and timing of `wanx_ipaddr` before deciding whether to fold MAN address into the same firewall NVRAM snapshot.

## 2027-01-02 — Snapshot firewall WAN/MAN rule selectors in one NVRAM generation

- Base SHA: 8dc43279a88ecfe4a9ccc3a23cea91136dce1e47. The code, regression, CI contracts and handoff changes form one atomic main commit; resolve its exact SHA from the live ref.
- Confirmed that `start_firewall_ex_locked()` mixed independently read `wan0_ifname`, `wan0_ifname_t`, and `wan0_pppoe_man` with the snapshotted WAN protocol/address, allowing firewall mode selection across NVRAM generations.
- Expanded the checked WAN tuple with both interface identities and raw PPPoE-MAN text; parsing remains conditional on the PPPoE manual-interface branch. The caller validates the tuple identities before rule generation and removes the split getters.
- Extended generation-switch regression coverage to five fields, every read failure, missing values, oversized values and malformed selector parsing. Updated Firewall Startup Stability, its direct source checker and HTTPD's integrated contract.
- Local host compile/test: NOT RUN. New exact-head Actions: PENDING until checked. Baseline SHA 8dc43279 had Firewall Startup Stability #53168622578, HTTPD Authentication/Security #53168622566, AI handoff docs #53168622584, NVRAM audit #53168622581 and XY-C1 workflow #53168622588 completed successfully.
- Target firmware L3 build: NOT RUN; hardware L4 validation: NOT RUN.

## 2027-01-01 — Correct WAN IPv4 snapshot oversized-address fixture

- Base SHA: ba9c8bb8c6116efe73844b42a840abd64fb96da3; successor commit SHA: THIS COMMIT.
- Exact Firewall Startup Stability run #53168354110 failed in the new WAN IPv4 snapshot C test. The supposedly oversized fixture `203.0.113.12345` is only 15 bytes and therefore fits a 16-byte buffer with its NUL terminator.
- Corrected the fixture to `203.0.113.123456` (16 bytes), which must return ENAMETOOLONG for the 16-byte destination. Production policy was not changed; prior tests and the new C compilation passed before the bad assertion.
- Exact-head Actions for this correction must verify the full workflow before proceeding to the PPPoE-MAN/interface tuple audit.

## 2027-01-02 00:51 UTC+8 — Snapshot WAN IPv4 address and protocol together

- Base SHA: d1b928d405d46485005aa15acf386e5238136d3e; resulting commit SHA: THIS COMMIT (resolve the live main ref during the next recovery).
- Found a WAN configuration-generation race in start_firewall_ex_locked(): wan0_ipaddr was copied with get_wan_unit_value_copy_status(), while wan0_proto was independently fetched later through get_wan_unit_proto_checked_status(). A concurrent DHCP/static/PPPoE transition could combine the address from one NVRAM generation with the protocol from another when selecting WAN firewall rules.
- Added firewall_wan_ipv4_snapshot_policy.h to format wan%d_ipaddr/wan%d_proto keys and read both through one rc_wan_nvram_copy_snapshot() transaction. Replaced both split production reads; the existing wan_ipv4_startup_protocol_parse() and firewall_nvram_wan_proto_status() continue to validate the copied protocol before MSS/PPP rule selection.
- Added host regression cases for generation consistency, nonzero unit key formatting, missing fields, each read failure, transaction begin/end failures, oversized values and invalid arguments. Added ASan/UBSan workflow coverage and source-contract checks in Firewall Startup Stability, check_firewall_ip_nvram_status.py and HTTPD security.
- Local compilation was not run in this environment; the new workflow test compiles against repository headers using GNU89, -Wall -Wextra -Werror, ASan and UBSan.
- Prior exact-main Firewall Startup Stability run #53167373836 on d1b928d405d46485005aa15acf386e5238136d3e: PASS. Exact-head AI handoff documentation #53167373761 and HTTPD Authentication/Security #53167373786: PASS.
- Current WAN endpoint/protocol change L3 target build: NOT RUN; L4 hardware validation: NOT RUN. Exact-head Actions are pending the successor SHA.

## 2027-01-02 00:46 UTC+8 — Restore YAML indentation in NAT/DMZ firewall source checker

- Base SHA: f5cacbb906a49e6eb5969ff74efbf09aaf64b207; resulting commit SHA: THIS COMMIT.
- Firewall Startup run #53167201415 on exact SHA f5cacbb906a49e6eb5969ff74efbf09aaf64b207 was rejected before creating any job (Actions returned total_count=0). Inspection showed the previous checker-only edit had inserted the Python contract block without the YAML run-block indentation; GitHub therefore could not load the workflow.
- Re-indented the entire embedded Python contract, including its nat_builder continuation line. No production source or test code changed.
- The preceding source SHA 973d64f0a9d7044a39ae84ecf6af84c85bc1a825 passed the NAT/DMZ regression and caller integration steps; the failure there was the obsolete split-read contract. Exact SHA f5cacbb906a49e6eb5969ff74efbf09aaf64b207 had no jobs due malformed YAML, not a code/test failure.
- Actions must validate this corrected workflow on the successor SHA. Target firmware L3 and hardware L4 remain NOT RUN.

## 2027-01-02 00:43 UTC+8 — Align firewall NAT/DMZ source checker with transactional caller

- Base SHA: 973d64f0a9d7044a39ae84ecf6af84c85bc1a825; resulting commit SHA: THIS COMMIT (resolve exact SHA from live main after atomic push).
- Exact Firewall Startup Stability run #53166976912 on 973d64f0a9d7044a39ae84ecf6af84c85bc1a825 passed every step through the new NAT/DMZ C regression (step 12), including the real-header GNU89 -Werror ASan/UBSan execution and the dedicated caller contract. It failed at the final existing preflight check (step 19), which still required the removed separate wan_nat_x and dmz_ip reads.
- Updated only that final checker: it now requires firewall_nat_dmz_snapshot_read() and its status gate before rp_filter/network writes, prohibits the old split reads, and validates the helper's conditional read path, exact match/optional-copy policy calls, and key regression cases. Existing checks on both IPv4 rule builders and shared values remain.
- This is a checker-only correction; production source and the already-PASS NAT/DMZ regression are unchanged. Actions must rerun on the successor SHA.
- The new NAT/DMZ policy C regression and caller integration test were confirmed PASS on exact SHA 973d64f0a9d7044a39ae84ecf6af84c85bc1a825. Firmware L3 build and L4 hardware validation remain NOT RUN.

## 2027-01-01 — Snapshot firewall NAT enable and DMZ target transactionally

- Base SHA: e92308b42507983e1e00344307dd43d9318aa930; successor commit SHA: THIS COMMIT (resolve exact SHA from live main).
- Confirmed a real generation race: wan_nat_x and optional dmz_ip were separate checked reads, but both were consumed together by IPv4 NAT/filter builders.
- Added firewall_nat_dmz_snapshot_policy.h to fetch the selector and conditional DMZ target under one NVRAM transaction. Disabled/missing NAT preserves lazy read behavior; missing/oversized DMZ stays empty; backend/read/close failures discard the whole snapshot.
- Added deterministic same-generation, lazy-read, optional-value, read-error, begin/end-error and invalid-input tests. Wired real-header GNU89/-Werror/ASan/UBSan coverage and production call-site/path checks into Firewall Startup Stability.
- The preceding HTTPD contract repair was on e92308b42507983e1e00344307dd43d9318aa930; HTTPD #53166795705 was pending and AI handoff #53166795768 passed on that exact SHA.
- No target firmware build or hardware validation is claimed. Next: audit WAN/MAN interface and address/protocol tuples for proven generation races.


## 2027-01-02 00:34 UTC+8 — Repair HTTPD LAN snapshot source contract and handoff heading

- Base SHA: cd4dd51fb5ec5e2329b0cff0880fd599a9f5f87f; resulting commit SHA: THIS COMMIT (resolve from live main after atomic push).
- On exact SHA cd4dd51fb5ec5e2329b0cff0880fd599a9f5f87f, Firewall Startup Stability Regression #53166285262 completed PASS, including the LAN IPv4 transactional snapshot regression and checker. HTTPD Authentication and Security Regression #53166285350 failed only in its final embedded Python source contract: it still searched for the removed independent lan_ipaddr and lan_netmask copy calls in start_firewall_ex_locked(); the production caller now reads both through firewall_lan_ipv4_snapshot_read().
- Updated the HTTPD contract to verify the transactional caller, preserved invalid-address fallback, contiguous-netmask validation before ip2class(), policy field ordering and regression case invocations. It continues to check independent MAN/WAN address copies before the first network side effect.
- The exact-head AI handoff documentation contract #53166285256 failed because SESSION_HANDOFF.md used the heading "## Exact first action for next GPT" rather than the required "## Exact first action for the next GPT". Corrected that exact required heading without changing the handoff checkpoint rules.
- No production source change is included in this checker/doc repair. HTTPD and handoff Actions will be retriggered on the new SHA.
- The current exact-head firewall workflow passed; target firmware L3 build remains NOT VERIFIED, and L4 hardware validation was NOT RUN.

## 2027-01-02 00:31 UTC+8 — Update firewall IP snapshot and HTTPD security contracts

- Base SHA: 62a2db97f861f0567bb7b17877b1c2d6f5e2cda0; resulting commit SHA: THIS COMMIT (resolve from live main during next recovery).
- Exact-head Firewall Startup Stability Regression #53165808096 on 62a2db97f861f0567bb7b17877b1c2d6f5e2cda0 failed before the C regressions: scripts/check_firewall_ip_nvram_status.py still required independent lan_ipaddr and lan_netmask string reads in start_firewall_ex_locked(). The caller correctly reads both through firewall_lan_ipv4_snapshot_read(); updated the checker to verify the transactional helper fields, status gate, host regression cases and pre-side-effect ordering.
- The LAN snapshot commit also exposed a stale HTTPD workflow source assertion on exact SHA 31ae1f2c5a943157b1c3a0b2d1f46bb064ecb5a0: line 982 counted nine direct firewall_ipv4_address_is_safe() calls and line 983 required firewall_ipv4_address_is_safe(lan_ip_setting) inside ipt_nat_default_with_snapshot(). The loopback validator now intentionally runs as a callback inside firewall_nat_loopback_snapshot_policy.h. Updated the contract to verify callback wiring and policy invocation instead of the removed inline getter/check; lowered only the direct-call floor by one.
- Exact checker-repair commit 31ae1f2c5a943157b1c3a0b2d1f46bb064ecb5a0 had Firewall Startup Stability Regression #53165632629 PASS, but HTTPD Auth/Security #53165632591 failed at that stale address-call-count assertion. Other observed HTTPD security test steps before the assertion passed.
- Earlier NAT loopback test and callback integration passed on exact SHA 1841415d1e73e031276c742fd4291a57ce21f492. Its workflow was initially blocked only by a separate obsolete static NAT-read assertion; commit 31ae1f2c5a943157b1c3a0b2d1f46bb064ecb5a0 repaired that contract.
- This commit updates checker scripts/workflow only; it does not change production source. Exact-head Actions must verify the source checkers, both C snapshot regressions, ASan/UBSan steps, workflow path contracts, and HTTPD authentication/security check.
- L3 target build for NAT/LAN snapshot changes: NOT VERIFIED. L4 hardware validation: NOT RUN.

## 2027-01-02 00:25 UTC+8 — Keep firewall LAN address and netmask in one NVRAM generation

- Base SHA: 31ae1f2c5a943157b1c3a0b2d1f46bb064ecb5a0; resulting commit SHA: THIS COMMIT (resolve from live main during the next recovery).
- Found the same configuration-generation race in start_firewall_ex_locked(): lan_ipaddr and lan_netmask were checked/copied through separate NVRAM reads, then combined by ip2class() to derive the LAN subnet used by firewall/NAT/filter rules.
- Added firewall_lan_ipv4_snapshot_policy.h on top of the existing bounded transactional tuple reader, reused the NVRAM transaction adapters, and changed the firewall startup caller to validate and derive the subnet only after a complete same-generation pair is copied. Missing LAN address retains the existing 0.0.0.0 fallback; non-contiguous/missing netmask still aborts the rebuild.
- Added generation-flip, missing-value, per-read failure, begin/end failure and truncation regressions. Added the new test to the ASan/UBSan workflow, both push/PR path filters, and the workflow's static source/path contracts.
- Local host validation: GCC -std=gnu89 -Wall -Wextra -Werror compile and execution PASS with a temporary shim for the generic NVRAM snapshot API. Exact-head Actions for this source change are pending inspection after push.
- The preceding firewall regression on 1841415d1e73e031276c742fd4291a57ce21f492 showed the new NAT loopback test and call-site contract PASS, then failed only because an old static check still required the removed split reads. Checker repair is in 31ae1f2c5a943157b1c3a0b2d1f46bb064ecb5a0; inspect its exact-head Actions together with this commit.
- Current LAN/NAT source changes: L3 target build NOT VERIFIED for this commit; L4 hardware validation NOT RUN.
- Next: inspect exact-head firewall Actions; then continue checking the remaining WAN/NAT configuration tuple reads in start_firewall_ex_locked().

## 2027-01-02 00:24 UTC+8 — Align firewall startup source checks with the NAT loopback transaction

- Base SHA: 1841415d1e73e031276c742fd4291a57ce21f492; resulting commit SHA: THIS COMMIT (resolve from live main during next recovery).
- Firewall Startup Stability Regression #53165310320 ran on exact SHA 1841415d1e73e031276c742fd4291a57ce21f492 and failed after the new NAT loopback C regression and source-integration contract had passed. The first failure was an obsolete Python contract that still required the removed independent lan_ipaddr, lan_netmask and nf_nat_loop reads in ipt_nat_default_with_snapshot().
- Replaced those stale ordering assertions with the transactional snapshot contract and added the new snapshot header/test paths to the workflow's own push/PR path-filter inventory. No production source was changed in this checker-only repair.
- Exact-head run #53165310320: new C test/build step PASS; new Python call-site contract PASS; overall workflow FAIL only at the old nat_ip_read substring lookup. Retest is triggered by this commit. XY-C1 run #53165310394 belongs to SHA 1841415d1e73e031276c742fd4291a57ce21f492; its exact run state must be checked separately before claiming L3.
- Next engineering item after the checker is green: capture lan_ipaddr + lan_netmask as one NVRAM transaction inside start_firewall_ex_locked(), which currently performs two independent checked reads before deriving the LAN subnet.

## 2027-01-02 00:20 UTC+8 — Read IPv4 NAT loopback settings from one NVRAM generation

- Base SHA: de7a87615b03ec96ba6837ca969e3666445c72d6; resulting commit SHA: THIS COMMIT (resolve from the live main ref during the next recovery).
- Found a live configuration race in ipt_nat_default_with_snapshot(): lan_ipaddr, lan_netmask and nf_nat_loop were fetched through three independent checked reads, so concurrent NVRAM updates could combine values from different generations and synthesize a hairpin-SNAT subnet that was never configured.
- Added firewall_nat_loopback_snapshot_policy.h to hold one NVRAM transaction across the dependent reads, retain the old lazy-read behavior when NAT is disabled or the LAN address is absent/invalid, and discard partial results on read or close failure. Wired the transaction into firewall_ex.c.
- Added host regression coverage for generation consistency, disabled-NAT fast path, missing/invalid LAN address, each read failure, transaction begin/end failure, and exact loopback selector semantics. Added the test and source-integration contract to firewall-startup-stability.yml.
- Local host validation: GCC -std=gnu89 -Wall -Wextra -Werror compile and execution PASS using a temporary shim for the shared NVRAM helper interface. The ASan binary compiled but this container could not launch it because the ASan runtime was not first in the process library list; the Actions test runs with ASan/UBSan against the repository's actual helper header. Exact-head Actions status: pending inspection after push.
- L3 target build for this new source change: NOT RUN; L4 hardware validation: NOT RUN. The earlier XY-C1 Build/TRX PASS (#53162371426) is on ancestor product SHA 055ff8afb57a15a25eb0ab942605c6ff9ee59d1c and does not include this fix.
- Next: inspect the firewall startup workflow on this commit's exact pushed SHA, then continue the P1 firewall/NAT input-consistency audit beyond the default hairpin rule path.

## 2027-01-01 — Correct process-lifecycle integration checker dispatch for snapshot-aware WAN IP lookup

- Exact Process inventory/lifecycle run #53162371501 on parent `055ff8afb57a15a25eb0ab942605c6ff9ee59d1c` passed every prior integration assertion and failed only when the generic AP-mode return check was also applied to `get_wan_ip4(int only_broadband_wan)`.
- Inspected the production function: it reads route mode and WAN identity in one NVRAM transaction; all checked read/end failures close the transaction, preserve the errno-style status and return `INADDR_ANY`. The function correctly does not use `ap_mode_status` or return that local.
- Fixed the checker dispatch so the legacy generic AP-mode assertions exclude this already-special-cased function. This is a checker-only correction; no production code was changed to satisfy a stale test.
- On exact SHA `4287142a7d4557091ecbd922c6f3753c4abd703e`, WAN route #53162699387, USB modem identity #53162699432, AI handoff #53162699388, workflow-size #53162699303 and the other listed exact-head regressions all PASS. New Process lifecycle run is pending until this commit's exact SHA workflow executes. XY-C1 #53162371426 on ancestor `055ff8a...` remained in progress at last poll; no L3 or hardware result is claimed.
## 2027-01-01 — Remove obsolete split-modem expectations from WAN gates

- Exact SHA `055ff8afb57a15a25eb0ab942605c6ff9ee59d1c` confirmed the production WAN modem snapshot tests and firewall aggregate correction; AI handoff #53162371464 and firewall startup #53162371502 PASS.
- WAN route #53162371538 failed at the initial-MTU contract's fatal-read table because it still expected the removed standalone `cannot read USB modem identity` branch. The identity read now happens in `wan_ipv4_startup_snapshot_read()`; its failure is covered by the existing `cannot read coherent startup configuration` path. Removed only the obsolete duplicate expectation.
- USB modem identity #53162371447 failed at a workflow inline assertion that still searched for `get_usb_modem_wan_status()` inside `start_wan_internal()`. Replaced it with ordered assertions for the initial snapshot, physical IFUP, snapshotted modem-device gate and NDIS-type gate; added direct policy/test coverage assertions.
- Process lifecycle #53162371501 and XY-C1 #53162371426 remained IN_PROGRESS at last poll. No new target-firmware or hardware result is claimed.
## 2027-01-01 — Align WAN and firewall source contracts with transactional modem snapshot

- Exact-head Actions on `5b1237501377bf9303c8ab8d1fe1f8d7ab79ad76` exposed three stale checks after the source refactor: WAN DNS checker still searched for the removed post-setup `modem_type` getter; firewall startup expected 55 aggregation sites although moving modem ownership/type into the startup snapshot removed exactly two and current source has 53; handoff checker required the exact `one atomic main commit` phrase.
- Confirmed aggregate count against both source snapshots: parent pre-change `fc8033a4...` has 55, current `a0c4209...` has 53. Updated the checker comment and count to reflect the two modem error paths folded into the initial snapshot-failure path.
- Replaced the WAN DNS checker's stale split-read assertion with checks that modem device and transport are consumed from `wan_ipv4_startup_snapshot` and that no split modem identity/type reads remain in `start_wan_internal()`.
- The process-lifecycle inventory regression completed PASS on exact current parent `a0c4209dae251e44134cb23bc6c8a6a071991121`; no code change was made to its historical stale assertion. AI handoff run #53162141372 failed on exact parent only because of the missing exact atomic-commit phrase, now corrected in this same validation-contract milestone.
- Current WAN IPv4 firmware validation #53162141345 and wireless DBDC cross-build #53162141300 were still in progress at the last poll; NVRAM transaction boundary audit #53162141392 also remained in progress. No target firmware artifact or hardware result is claimed.
## 2027-01-01 — Snapshot USB modem ownership and transport with WAN startup identity

- Found a WAN startup consistency race: `start_wan_internal()` used protocol/interface/MTU from a coherent snapshot, then fetched `wanN_modem_dev` separately and `modem_type` later after interface side effects. A concurrent modem reassignment could mix WAN generations and select a mismatched RAS/NDIS startup branch.
- This commit captures modem ownership and transport in `wan_ipv4_startup_snapshot` under the same NVRAM transaction and makes `start_wan_internal()` consume only those snapshot fields. Modem identity/type read errors invalidate the whole snapshot before WAN startup side effects.
- Added USB-enabled and non-USB host regression builds covering modem identity capture, wired mode skipping the transport-type read, both backend read failures, and legacy transport-type behavior for numeric-prefix and missing values. Source contract now rejects the old split reads.
- Repaired the mandatory handoff checkpoint language after AI handoff run #53160746908 failed on exact parent `fc8033a4b3a455d5a5abacc1fbb40bd331ee368e`; this continuity correction is included in the same engineering milestone.
- XY-C1 host-validation run #53160465224 completed SUCCESS on ancestor SHA `a78682f...`, but Build/TRX/artifact steps were SKIPPED; no L3 or hardware result is claimed. Process inventory run #53160578251 failed only at a stale `get_wan_ip4()` assertion in its final integration checker; earlier tests passed. The next handoff identifies that checker-only repair as the next independent task.
- Tests and Actions for the new source commit are pending until its exact SHA runs; no local toolchain or physical router result is claimed.
## 2027-01-01 — Reconcile MAN route snapshot checks and repair handoff gate

- Product-source baseline remains `9ff2de1288b121b2bd2ad6636b2932dcaa62a9a7`, which moved MAN gateway/address/netmask/DNS/protocol/modem/DNS-mode selection into one NVRAM transaction. No product-source file changed in this validation/continuity milestone.
- Corrected the WAN MAN snapshot source contracts after the transactional refactor: wrapped C signature handling in `check_wan_manual_gateway.py`, coherent-snapshot assertions in `check_wan_dns_read_status.py`, and the inline route workflow's `wan_man_gateway_route_snapshot_read()` locator. The following concurrent checker-only update also aligned USB modem identity and process lifecycle contracts.
- WAN route regression #53160465176 PASS on exact SHA `a78682f53f60c815d08fdb593267802d4f39b2fb`; workflow-size guard #53160465237 PASS on that SHA. On exact main `8d6ca4d5120e5be09ed819f33537eff5ac745f2b`, USB modem identity #53160578216, service lifecycle ESRCH #53160578211, LLTD lifecycle #53160578259 and workflow-size guard #53160578492 PASS; Process inventory #53160578251 and HTTPD security #53160578363 were IN_PROGRESS at last poll. XY-C1 #53160465224 was still IN_PROGRESS on ancestor `a78682f...`; no L3 or hardware result is claimed.
- AI handoff check #53160578176 failed on exact main `8d6ca4d...` because the handoff lacked its required `Before context exhaustion` marker and contained obsolete continuation instructions. This one consolidated documentation-only checkpoint repairs a real CI/continuity defect and records the milestone; product source did not change. Resulting handoff commit: THIS COMMIT. Do not create a follow-up SHA-only documentation commit.
## 2027-01-01 — Make WAN DNS mode selection transactional

- Confirmed that `get_wan_dns_static_status()` read WAN modem ownership, protocol and DNS selectors in separate operations. A WAN transition could mix the old wired/modem classification with a newer protocol or DNS setting.
- Production commit `539f8b473c79980d35666f814065aa0bc33681e4` adds `wan_dns_static_snapshot_policy.h`, reads the required selector tuple under one NVRAM transaction, and replaces the old split-read caller. USB builds include `wan%d_modem_dev` and `modem_dnsa`; non-USB builds retain the smaller wired tuple.
- Added deterministic host tests for transaction generation changes, wired/static/modem branches, NVRAM begin/read/end errors, unknown protocol, malformed DNS integer and device-number overflow. The dedicated regression #53150781940 passed in both default and `USE_USB_SUPPORT` GNU89 ASan/UBSan builds on checker follow-up SHA `4dd9abf...` (product source is identical to `539f8b4...`).
- Updated stale workflow/source contracts in `4dd9abf...`, `995d497...`, and `b3c3d6d...`; USB modem identity workflow #53150912202 passed after its checker update. WAN route operation status #53151196355 and HTTPD security #53151196301 were IN_PROGRESS on the current relevant SHAs at last poll. XY-C1 #53150575324 remained IN_PROGRESS on exact production-source SHA `539f8b4...`; no L3 or hardware result is claimed.
- Reviewed `get_wan_ifname()` as a candidate next network snapshot issue, but did not alter it without a deterministic proof of wrong-interface behavior. Next step: poll exact-SHA Actions, then reproduce this candidate before any source change.

## 2027-01-01 — Bind firmware-update EAPOL rollback to the modem identity snapshot

- Confirmed a torn-generation race in `start_auth_eapol_if_configured()`: it read `wan0_modem_dev` independently from the later EAPOL route/protocol/interface/auth/credential snapshot. A WAN switch between the reads could classify the old generation as wired, then start EAPOL on the new USB modem interface.
- Commit `96a94d0daaa49b73c9a97dad193703c0ed49fdba` now includes `wan%d_modem_dev` in the same NVRAM transaction as the EAPOL tuple under `USE_USB_SUPPORT`; non-USB builds retain six fields, USB builds take seven. The shared legacy-compatible parser decodes the device number and nonzero modem ownership rejects startup. Removed the preliminary modem read from the rollback callback.
- Added a deterministic interleaving regression plus overflow/fail-closed coverage. Exact EAPOL workflow #53148332075 compiled and ran the host policy test in both default and `-DUSE_USB_SUPPORT` configurations using GNU89, `-Werror`, ASan and UBSan; the coherent-snapshot source contract passed. WAN teardown #53148331896 and Process inventory #53148331999 also passed on that exact production SHA.
- LAN-auth workflow #53148331992 on `96a94d0` failed only because its static checker still required the old hard-coded six-field call. Checker-only repair commit `8f192f7385f20d01d16d50ddddd471fb3cbd91c0` updated it for conditional six/seven fields; replacement LAN-auth run #53148743351 passed. On current HEAD `8f192f7`, AI handoff #53148743472, file-size guard #53148743474 and HTTPD security #53148743500 also passed.
- XY-C1 #53148331993 and Wireless DBDC #53148332083 remain PENDING on exact product-source SHA `96a94d0...` at last poll. No same-SHA Build/TRX/artifact completion or physical-router L4 is claimed. No local cross-toolchain/compiler/router was available.
- Separate Samba selective-stop review confirmed WINS enable is checked before selectively stopping daemons and `nmbd` remains running when WINS is enabled; no additional defect was found in that slice. Next work: poll the two exact-SHA pending checks, then continue a distinct P1 RC/PID1 or network-state caller path.

## 2027-01-01 — Protect WAN/link/Internet monitor singleton lock inodes

- Confirmed that detect_link and detect_internet used lock files under `/var/run`, which PID1 mounts as mode 0777 without the sticky bit; a non-root user could unlink/replace a held lock inode and split the flock namespace. detect_wan already used sticky `/tmp`, but did not reserve the path before the first monitor start, leaving it open to pre-squatting.
- Moved detect_link and detect_internet lock paths to `/tmp`, and made PID1 create all three monitor lock inodes exclusively with umask 077 before the first `mdev -s`. Extended boot shell/static tests and the existing detector workflows to assert path, order, file permissions and source contracts.
- Exact push SHA `74f0c7b785416cc0cb4f43777c423435b895d144`: detect_link #53141591014, detect_internet #53141591039, WAN ARP #53141591047, PID1 mdev security #53141590907, workflow-size guard #53141590891, AI handoff contract #53141590975, WAN IPv4 status #53141590922, AP/router consumers #53141590965, IAPP #53141590913, detect_internet signal #53141590904, FRP #53141590894, USB modem #53141590898, ZeroTier #53141590925 and Process lifecycle inventory #53141590881 all PASS.
- Wireless DBDC #53141590976, AliyunDrive #53141590879 and XY-C1 Firmware Validation #53141591140 remained in progress at handoff. XY-C1 had not yet reached production build/TRX/artifact steps; no L3 claim for this SHA. No L4 or local test is claimed.

## 2027-01-01 — Gate VPN autostart and harden Wi-Fi notification result handling

- VPN boot authorization: when publishing the private runtime marker fails, the local boot allow flag is now cleared before listener preflight and before the custom `autostart.sh` argument is built. This closes the path where a custom hook could receive allow=1 despite a failed authorization publication. Added policy cases for success, deny, positive/negative publication errors and invalid input. The exact follow-up SHA `1e60ba4b` (same source plus corrected whitespace-safe contract) passed Firewall Startup #53134687272.
- Wi-Fi notification: route both 5 GHz and 2.4 GHz restart return values through `rc_notify_merge_action_result()` so any nonzero failure remains a queue failure. Added a positive-status policy case. Exact follow-up SHA `8a84f03f` passed PID 1 notification queue #53135328083.
- Validation guard repairs: storage safe-remove checker now expects the extra WINS refresh first-error merge and compacts multi-line C calls; USB hotplug #53134986137 passed on `9bae1ca3`. Ralink and PID 1 notification source contracts now compare compact branch tokens instead of brittle newline locators.
- Exact current head `8a84f03f`: AI handoff #53135328087, workflow-size guard #53135328296, HTTPD authentication/security #53135328089 and PID 1 notification queue #53135328083 all PASS. On `f5d43515`, NVRAM #53134894660, Process inventory #53134894779, Wireless radio #53134894725, Firewall Startup #53134894827 and both DBDC target builds in #53134894821 PASS. XY-C1 #53134894368 was still building; Build/TRX/artifact must all pass on that exact SHA for L3. The earlier `9bae1ca3` XY-C1 run #53134986146 was host-only with production build/TRX/artifact skipped. No L4 claim.

## 2027-01-01 — Make USB hotplug WINS source contract whitespace-safe

- USB run `53133879944` on `8c1d58a...` passed all compile, GNU89, ASan/UBSan and BusyBox ash steps, then failed only at embedded Python line 890 with `ValueError: substring not found`. The checker searched for single-line `process_inventory_scan("nmbd",...)` tokens, but valid C formatting split the call across lines.
- Verified the production `start_stor_apps()` block contains all ten tokens after whitespace compaction in the expected order and has nine first-error aggregations. Updated the checker to normalize whitespace before each locator; no production source changed. Must confirm exact-SHA USB regression on the new commit.

## 2027-01-01 — Fix stale USB hotplug first-error source contract after Samba WINS refresh

- Exact-source USB hotplug run `53133342677` passed all compilation and executable regressions, then failed only at the source checker assertion that `start_stor_apps()` had eight `rc_first_service_start_status()` calls. The storage-hotplug Samba WINS refresh correctly adds a ninth call to aggregate DHCP-notification failure. Updated the contract to expect nine and verify ordering from nmbd pre/post inventory through wins_enable read, DHCP refresh, first-error aggregation and release of both snapshots.
- The current docs baseline `92753b07...` passed AI handoff contract `53133720073`; root handoff=4,761 bytes and roadmap=128,517 bytes. USB checker fix must be revalidated on its own SHA.

## 2027-01-01 — Satisfy exact AI handoff atomic-commit contract

- The AI handoff workflow on documentation SHA `6476d99a83270401dd4d7c7a40efdaa5bcd23159` passed both byte limits (roadmap 128,517 bytes; handoff 4,374 bytes) but failed the checker because it requires the exact literal `one atomic main commit`, not just equivalent wording. Added the literal rule and refreshed the handoff's PASS/FAIL/PENDING run references for source SHA `ab29e773...`.
- No source code changed; this is a narrowly scoped validator-contract correction. New exact-head AI workflow must confirm the repair.

## 2027-01-01 — Refresh DNSMasq WINS state after storage-hotplug Samba start

- `start_stor_apps()` called `run_samba()` directly during storage start/rollback, outside `restart_smbd()`; an ABSENT-to-RUNNING `nmbd` transition could therefore leave DNSMasq's live-process-gated local WINS DHCP option stale.
- Added complete before/after `nmbd` process inventories. Stable, complete states skip refresh; transitions and UNKNOWN/invalid inventories conservatively re-evaluate. When WINS is enabled or its selector cannot be read, safely enqueue `RCN_RESTART_DHCPD` for PID 1. Queue failures are folded into first-error status, and both snapshots are released.
- Added GNU89 regression coverage for stable/changed/unknown/invalid process states and combined WINS gating; Samba workflow source contract verifies ordering and cleanup. Exact SHA `ab29e773721d024976deb931d6fb294d52d1d422`: Samba share configuration stability #53133342729 PASS, including the host process-policy test; storage-hotplug #53133342677 and firmware checks were pending. No local compiler/router or L3/L4 claim.

## 2027-01-01 — 修复 handoff root 文档超限并恢复单一活跃 checkpoint

- SHA `66b14a7a2e04db4ec0284f015ea0f5323e3a9cfc` 的 AI handoff contract 因 `SESSION_HANDOFF.md` 达 67,518 bytes、超过 65,536-byte hard limit 而失败。根因是 root 中累积多个重复/过期 checkpoint，不是 archive integrity 问题。
- 按协议将 root handoff 收敛为一个当前可恢复 checkpoint，明确源码基线、exact-SHA PASS/FAIL/PENDING、验证边界和下一项任务；旧版本由 Git history 保留，既有 `docs/handoffs` archive/index 未改且未新建 routine snapshot。源码未变；新 exact-head AI workflow 待核验。

## 2027-01-01 — Recover protected AP listeners after an unreadable boot-mode snapshot

- Runtime firewall containment already allowed a currently verified AP to authorize local protected listeners even when boot mode could not be read; however, services_reconcile_protected_listener_boot_mode() returned early on that boot error, and services_refresh_protected_listeners_runtime_policy() refused to promote the runtime mode state unless the boot read had succeeded. The state stayed UNVERIFIED, so protected local management listeners could remain blocked for the whole uptime after NVRAM/mode reads recovered.
- Removed the stale early return and use the AP-specific exception tracker only when the original boot-mode read was valid. Runtime state is now promoted only after all protected, remote and UPnP listener groups are confirmed contained: verified AP -> AP_CONTAINED (even after boot-mode read failure); unknown live mode -> UNKNOWN_CONTAINED; router mode -> AUTHORIZED only when the existing runtime grant allows it, otherwise ROUTER_DENIED. Failed containment and invalid mode remain UNVERIFIED. Remote VPN/UPnP boot authorization remains fail-closed.
- Added GNU89 policy cases for recovery after boot-mode read failure, AP-only recovery, router denial, unknown-mode retry and failed containment; extended the firewall workflow source contract to prevent restoring the early return or the boot-success-only state update. No local checkout/compiler/router is available; exact-SHA Actions are the executable regression gate.

## 2027-01-01 — Refresh WINS DHCP state after Samba restarts

- DNSMasq's local WINS DHCP option is gated on live `nmbd` process inventory. `restart_smbd()` force-stops both `smbd` and `nmbd`, then relaunches `nmbd` through either `run_samba()` or `start_wins()`; the PID1 `RCN_RESTART_SMBD` handler previously refreshed Samba only. If nmbd had crashed, the restart could restore it while dnsmasq kept omitting option 44; a failed relaunch could conversely leave a stale advertisement.
- After a real stop/restart attempt, now call `restart_dhcpd()` after releasing the storage eject lock when WINS is enabled, or when the WINS selector could not be read but Samba restart still proceeded. The DHCP publisher re-evaluates post-restart process presence. Preserve an earlier Samba failure; a refresh failure becomes the returned error only when Samba restart succeeded.
- Added pure policy cases for the refresh gate and extended the Samba workflow source contract to enforce selector-read-before-stop, refresh-after-unlock, and first-error preservation. No local compiler/checkout/router available; exact-SHA Actions remain the execution gate.

## 2027-01-01 — Make legacy wireless schedule reads transactional

- Exported `timecheck_wifi()` read the date, weekday window and weekend window through three independent `nvram_wlan_get()` calls. As the helper is exported in `rc.h`, external callers could observe a mixed NVRAM generation; backend getter failures were also collapsed to empty strings, which the compatibility policy treats as unrestricted.
- Reworked it to build the same `wl_*`/`rt_*` keys, copy all three values under one NVRAM transaction, and inspect read plus transaction-close status. Backend/snapshot errors now return not-allowed. Successfully read absent/malformed values and system-clock failures retain historical permissive behavior.
- Added policy regression cases and a workflow source contract enforcing one transaction, ordered reads, and no legacy getter. No local compiler/checkout is available; exact-SHA Actions remain the executable test gate. No firmware L3 or router L4 claim applies to this change.

## 2027-01-01 — Align WAN teardown protocol contract with the transactional snapshot

- Exact WAN teardown #53129342575 on `dd2f0d07c1b0b6d3f1571d6b0a6979be987303c1` passed both corrected multiline interface-copy checks, then failed at inline checker line 546. It still expected `stop_wan_locked()` to call `get_wan_unit_proto_checked_status()` after deferred-reconnect cancellation.
- Production already reads the protocol from the initial coherent transaction: it parses `teardown_snapshot.proto` before pausing the monitor, then preserves the parse status during conservative teardown. Replaced the stale assertion with ordering checks for snapshot parse → monitor pause → deferred reconnect clear/log → VPN stop, and forbids a second independent proto read. Checker-only; no production C changed.
- On exact SHA `dd2f0d0...`, 10/11 push workflows passed; only WAN teardown failed. Exact replacement-SHA validation is required. XY-C1 #53128619047 and Wireless DBDC #53128619146 on production SHA `949083...` still require final-state verification.

## 2027-01-01 — Normalize multiline interface-copy checks in WAN teardown workflow

- Exact WAN teardown run #53129150488 on `b0b42692850c35ff28bf98766b7fbeb8b5294a3a` failed at inline Python source-contract line 163: production formats `wan_ifname_copy()` with its arguments on the next line, while the replacement checker searched for the joined call. The preceding C policy binaries and other source-contract checks passed.
- Reused the already whitespace-compacted `stop_compact` text for both interface-copy assertions. This is a checker-only correction; no production C changed. Exact-SHA rerun required.
- XY-C1 #53128619047 and Wireless DBDC #53128619146 for production source `949083...` remained in progress at last poll; Process inventory #53128619298 passed.

## 2027-01-01 — Align WAN teardown workflow checker with atomic NVRAM snapshot

- WAN interface teardown #53128619110 on `949083aa53b003f736643635e22fead08aa43722` failed at “Compile and verify WAN interface teardown status propagation” because its inline checker still required removed independent calls `get_usb_modem_wan_status()`, `get_wan_modem_is_ndis_status()` and `get_wan_unit_value_copy_status()`. Production `stop_wan_locked()` now reads modem device/type, management/transport names, IPTV interface and protocol with `rc_wan_nvram_wan_teardown_snapshot_read_with()` in one NVRAM transaction, validates/parses, then pauses the monitor. Three earlier policy tests passed; this was a stale source assertion.
- Updated only the workflow checker to assert the coherent snapshot, all fields, typed parsing, fail-closed error return and interface selection before monitor pause, and to forbid legacy independent getters. No production C changed.
- On SHA `949083...`: WAN DHCP #53128619153 PASS; Process inventory #53128619214 PASS; IPv6 service #53128619273 PASS; WAN route #53128619208 PASS; WAN sysfs #53128619282 PASS. XY-C1 #53128619047 was still in progress at last poll.
## 2027-01-01 — Use one checked WAN protocol sample during DHCP deconfig

- `udhcpc_deconfig()` previously called `is_ifunit_man()` (which reads the checked WAN protocol) and, when classified MAN, read the same protocol again before deciding whether to preserve the PPTP/L2TP physical underlay. A concurrent protocol change between independent NVRAM reads could combine the earlier MAN classification with a later protocol value, producing inconsistent interface-address and MAN teardown behavior.
- Replaced the split classification with one `get_wan_unit_proto_checked_status()` result passed to `rc_wan_nvram_manual_underlay_required()`. The same sampled protocol now determines MAN-vs-WAN, PPTP/L2TP underlay preservation, and conntrack/MAN teardown. A failed read remains fail-closed (treat as MAN and preserve the address), matching the existing `is_ifunit_man()` error behavior.
- Added GNU89 policy cases for PPPoE/PPTP/L2TP, DHCP/static, USB transport, and unreadable protocol (including USB error fail-closed), plus a source-contract assertion that deconfig performs exactly one protocol read and does not call `is_ifunit_man()`.
- No local compiler/toolchain; new WAN DHCP callback exact-SHA Actions are required.

## 2027-01-01 — Synchronize inline WAN DHCP workflow teardown-count assertion

- WAN DHCP callback run #53127446883 on `e744c011e4c92b30f799a30e35e9f64d030ed066` failed only at “Verify WAN callback applies interface before publishing lease state”. Its embedded Python checker in `.github/workflows/wan-dhcp-callback-stability.yml` still asserted 11 compact `route_status_accumulate(status,operation_status)` calls in `wan6_down()`; the native privacy cleanup adds two calls, so 13 is correct. The separate `scripts/check_modem_wan_start_status.py` assertion had already been updated to 13.
- Updated the workflow's duplicated inline assertion to 13. No production source changed. This was a stale source-contract assertion, not a compiler or sanitizer failure; preceding steps in the job passed.
- On `e744...`: WAN route status #53127446907 PASS, USB modem identity #53127446933 PASS, Firewall Startup #53127446940 PASS. Process inventory #53127447030 and XY-C1 #53127446877 were still running at last poll; this new SHA must be checked independently.
## 2027-01-01 — Update process-inventory source guard for WAN IPv6 teardown aggregation

- Process inventory #53127100830 on `50c45159e55ce361f0c0c7e869c4cab8724df886` failed at `scripts/check_modem_wan_start_status.py`: its exact assertion expected 11 `route_status_accumulate(status, operation_status)` calls in `wan6_down()`. The native-WAN privacy reset adds two independent cleanup operations (requested interface and saved previous interface), bringing the correct count to 13. Earlier steps, including relevant RC/IPv6 GNU89 sanitizer tests, passed; this was a stale source-checker assertion.
- Updated the checker inventory from 11 to 13 and clarified why; no production source changed in this follow-up. Await exact-SHA Process retest.
- Same source SHA's IPv6 service-type #53127100916 and WAN6 native route rollback #53127102536, XY-C1 firmware #53127102689 and WAN6 static DNS #53127103853 were still queued at last poll; WAN DBDC #53127100524 in progress. Do not claim PASS until each exact run completes.

## 2027-01-01 — Recover complete Git tree after create_tree base-tree omission

- The first WAN IPv6 privacy teardown commit `ce126768995753ef16e25fb590c288dc83bc0edd` was created using `create_tree(base_tree_sha=...)`; despite the supplied base SHA, the resulting root tree retained only the explicitly listed paths, removing other tracked tree entries in that intermediate commit.
- Immediately repaired main with `50c45159e55ce361f0c0c7e869c4cab8724df886`: rebuilt every affected directory tree bottom-up from the complete original tree entries, applying the six intended blobs, and fast-forwarded with expected SHA. Compared `0dc1fc8c...` to `50c45159...`: exactly six intended modified files, no removals; root directory again has all 15 entries. The frozen backup branch was not touched.
- Future Git tree updates must explicitly provide the complete entry list for each changed directory (including unchanged sibling blobs/subtrees), rebuild bottom-up, and verify the compare file list plus root contents before considering the commit complete. Do not rely on `base_tree_sha` to merge omitted entries in this connector.
- Exact-SHA workflows triggered on `50c45159...`: 254 queued/in-progress runs observed; IPv6 service-type #53127100916 queued, process inventory #53127100830 in progress, WAN6 native rollback #53127102536 queued, XY-C1 #53127102689 queued. No results claimed yet.

## 2027-01-01 — Reset native WAN temporary-address privacy state during IPv6 teardown

- Confirmed the asymmetry in `net_wan6.c`: native static/DHCPv6 startup calls `control_if_ipv6_privacy()`, which writes `net/ipv6/conf/<if>/use_tempaddr`; `wan6_down()` disabled RA/autoconf and removed addresses/routes but never reset this per-interface sysctl. Disabling IPv6 or migrating away from a native WAN could therefore leave the old interface's temporary-address policy configured.
- Reset `use_tempaddr` to zero on the requested native interface and separately on a different saved live native interface. SIT is explicitly excluded. Each operation participates in existing first-error/status aggregation, preserving best-effort teardown and errno behavior.
- Extended `wan6_teardown_policy.c` with native/SIT/empty-name cases and `check_ipv6_service_type_status.py` to require both production cleanup calls, error capture and aggregation. Existing `ipv6-service-type-stability.yml` already builds this test under ASan/UBSan and invokes the source checker; no workflow edits needed.
- Prior exact-head acceptance: process inventory #53125632016 PASS (159 steps, SHA `0dc1fc8c73e5b36f717040e825b906a407e504c3`); PPPD production SHA XY-C1 #53125438214 PASS (SHA `bc9d734d53301cdfea998fa885ca95836a082f83`). New exact-SHA Actions pending.
- No local C compiler or router was available in this session; CI is the executable validation gate.

## 2027-01-01 — Target the PPPD kill adapter definition, not its prototype

- Tightened the checker locator to include the newline between `static int` and `pppd_kill_kernel_call`, so it skips the forward declaration and parses the real function body. The WINBIND check also requires the caller to return `NOT_AUTHENTICATED` after closing its inherited pipe descriptors.
- Runtime C and unit-test behavior is unchanged; exact-head Actions will validate the checker update.

## 2027-01-01 — Tighten PPPD child-registration source checker

- Corrected a source-checker lookup that encoded a literal backslash-n while the production kill adapter signature spans an actual line break. The check now locates the unique adapter by its function signature fragment.
- Strengthened WINBIND's source contract to require both all four pipe ends closed and `NOT_AUTHENTICATED` returned after failed child registration.
- This checker-only follow-up is part of the PPPD OOM task; Actions on the resulting exact SHA are the acceptance gate.

## 2027-01-01 — PPPD child registry OOM no longer strands phantom children

- `record_child()` incremented `n_children` before allocating its linked-list node. If malloc failed, the child was untracked but the count remained elevated; shutdown could wait for a child the reaper could never find.
- Registration now returns status and increments only after successful insertion. On allocation failure, a new policy sends SIGKILL and waits for that exact child with bounded EINTR retries; the allocation errno is restored for logging.
- Updated `device_script` connection accounting, `run_program` failure propagation and WINBIND's four parent pipe descriptors. Added injected kill/wait tests, source-contract checks, workflow filters and sanitizer build.
- No local compiler is available; exact-SHA Actions are required before claiming test PASS.

## 2027-01-01 — Sync shared process-inventory checker with SSH preflight signature

- Process inventory run #53124157830 on `5d4749f786c03686d11d1bd10dc5b4d1ffe49800` passed its process/runtime contracts and failed only in `scripts/check_process_lifecycle_integration.py`, which still requested the old `start_sshd_with_mode(int sshd_mode)` definition twice. Updated both source locators to the actual two-argument signature. This is a checker-only correction; no production code changed.
- The earlier SSH #53123971990 failure likewise reduced to stale restart-call assertions and is corrected in the preceding commit; exact-head follow-ups remain pending.

## 2027-01-01 — Fix remaining SSH restart source-checker calls

- SSH rollback workflow #53123971990 on `33072c0e532d8311df8cf968a875db371364e4f8` passed policy compilation, rollback/lock/PID tests and the OpenSSH missing/non-executable preservation regression, but the source checker failed because two restart assertions still expected the obsolete one-argument `start_sshd_with_mode` invocation. Updated both to the actual preflight-complete call with flag 1; the normal-start assertions remain flag 0.
- Follow-up exact-head SSH and AI documentation Actions pending.

## 2027-01-01 — Correct normal-start and restart flag assertions

- In `63b12b377e8435c2f9e67cfd457626dac34c1fe7`, both remaining assertions had been rewritten to expect the normal-start flag (0). Corrected the explicit restart assertion to require flag (1), and added the same restart-call contract to the PID 1 notification workflow. Production C source is unchanged.
- Exact workflow reruns are pending; the prior SHA's failures were stale contract locators, while its C and host-key tests passed.

## 2027-01-01 — Synchronize SSH helper signature consumers

- Updating `start_sshd_with_mode` to accept the selected-binary-preflight flag caused three independent source-contract consumers to keep using the former one-argument signature: Telnetd protected-listener checker, SSH firewall checker, and the PID 1 notification workflow's embedded Python contract. Their Actions failed at source lookup, not runtime test execution.
- Updated all three function locators and both wrapper call assertions (normal start uses flag 0; explicit restart uses flag 1). The dedicated SSH rollback checker signature was synchronized in the preceding commit.
- Exact follow-up Actions pending; FRP lifecycle and process inventory already PASS on predecessor SHA `49e88d0...`.

## 2027-01-01 — Correct SSH source checker signature and handoff byte cap

- Exact SSH #53123704967 on `49e88d0bee2e432f1035bbce6ed63edb355f82aa` passed C policy compilation, detached rollback, lifecycle lock, PID identity and OpenSSH missing/non-executable shell regression. The final source checker failed because a second helper lookup still searched for the old `start_sshd_with_mode(int sshd_mode)` signature; updated all remaining lookups to include the new preflight flag.
- Exact AI handoff docs #53123704980 found SESSION_HANDOFF at 65,978 UTF-8 bytes, 442 over the 65,536-byte hard limit. Condensed the newest status header while preserving older history and the next-action record. Current handoff UTF-8 bytes: 64841.
- The SSH and AI documentation exact-head Actions must be rechecked on this commit; no firmware L3 / hardware L4 claim.

## 2027-01-01 — Correct FRP cron executable fixture resolver output

- Reviewed the new cron test fixture before its Actions run and caught a test-only escaping error: its resolver's shell `printf` format contained two literal backslashes, which would append the characters `\\n` to the executable path. Corrected both fixture resolvers to emit exactly one newline-delimited path.
- This is a test-fixture correction only; FRP production code is unchanged. Exact Actions on the resulting SHA remain the gate.

## 2027-01-01 — Supply executable fixtures to FRP crontab regression

- Exact FRP run `#53122976516` on `a3bb27f9838e91231cd503fbb89e04ac37386ffc` passed shell syntax, archive/extraction regressions and the asynchronous lifecycle suite (including the new executable-preflight matrix after the earlier NVRAM fixture reset).
- The separate managed-crontab suite failed at its first valid `frp_start`: its NVRAM mock enables FRPC, but it did not supply the newly required role binary fixture. The production check correctly failed closed before prepare; the cron suite lacked the path override that the lifecycle suite already had.
- Added private executable FRPC/FRPS fixtures and a resolver override in `frp_crontab.sh`; the shared checker now asserts those fixtures exist in that independent test harness. No production code changed. Follow-up exact-SHA Actions pending.

## 2027-01-01 — Restore FRP full-role fixture after executable matrix

- Exact FRP lifecycle run `#53122851254` on `31e2e7acb061c67518f6d9921783064f1f7c17b2` reached the new executable-preflight matrix and printed its PASS marker for both roles, both entry points, and disabled-peer handling. The next pre-existing two-role restart then failed because the new disabled-peer loop left the mocked NVRAM selectors in server-only mode.
- Reset both NVRAM and in-memory role switches to enabled before the existing restart regression, and strengthened the Python source checker to require this fixture restoration. The production preflight code is unchanged.
- The follow-up exact-SHA FRP Actions are pending; no complete test-suite PASS is claimed for the prior SHA.

## 2027-01-01 — Dropbear rejects unusable daemon executable before key setup

- `d56dbb3e74a1aa1e8cbfa24e4bc385bca982e7e2` adds an early `-f/-x` gate before storage-directory preparation and host-key generation; a damaged executable returns 127 without mutating persistent keys.
- Exact Dropbear lifecycle workflow `#53122609600` and process inventory `#53122609577` passed on this SHA. Process umbrella `#53122609590` and XY-C1 `#53122609565` were still in progress at the last poll; no firmware L3 or hardware L4 claim.

## 2027-01-01 — FRP start/restart preflights enabled daemon executables

- Found that FRP published replacement config and removed watchdog supervision/stopped healthy FRPC/FRPS processes before discovering that an enabled `/usr/bin/frpc` or `/usr/bin/frps` was missing or non-executable. A running process can remain identifiable by inode after the mode bits are damaged, while its replacement exec fails.
- Added a shared enabled-role executable preflight ahead of config preparation for both start and restart. It rejects symlinks, non-regular files and non-executable binaries with status 127, while allowing the unused peer binary to be omitted from firmware.
- Extended `frp_lifecycle.sh` across both roles and both start/restart entry points: unavailable binaries must preserve both old daemons, avoid prepare/launch and leave watchdog untouched; disabled peers must not block the enabled role. Updated the FRP source checker.
- No local checkout/shell/Python runner is available. Exact-head FRP Actions are the runtime and source-contract gate; firmware build and hardware L4 are not claimed. Result: THIS COMMIT.

## 2027-01-01 — Harden managed-daemon executable preflight and post-launch liveness

- 在多个独立服务中修复“替代 daemon 不可执行时先停旧进程”或“依赖发布期间 daemon 已退出仍报告启动成功”的生命周期缺陷。覆盖 IAPPD、Adbyby、MentoHUST、Redsocks、Aria2、Transmission、AdGuardHome、ZeroTier；另修正 ttyd source checker 对新 restart wrapper 的旧形态假设。
- 每项按完整 Git tree 与单父提交推进；补充缺失/非可执行二进制、active daemon 保留、stop 失败、依赖发布后晚退出、错误码传播等 focused regression。期间发现的 fixture/checker 失败均按实际失败原因在后续 SHA 修正，不把旧 SHA 的失败或 PASS 转移到新 SHA。
- 最终 exact-SHA 验证：IAPPD #53119542597 PASS；Adbyby #53119814969 PASS；MentoHUST #53120177485 / Process inventory #53120177493 PASS；Redsocks #53121013900 PASS；Aria2 #53120782578 / Process inventory #53120782603 PASS；Transmission #53121362726 / Process inventory #53121299625 PASS；AdGuardHome #53121786689 / Process inventory #53121786663 PASS；ttyd checker 所在 storage hotplug #53121699790 PASS；ZeroTier #53122211650 / Process inventory #53122211611 PASS。ZeroTier 同 SHA 的 HTTPD #53122211676、WAN route #53122211655 亦 PASS。
- 当前代码基线：`00557127420b2cff41049c5eed223defe64af9c2`。XY-C1 #53122211635 仍在运行，目标 Build、TRX、artifact steps 尚未完成；先保持 firmware L3 未验证。未执行本地 shell/Python/交叉编译或硬件测试。
- 下轮第一项：轮询 #53122211635；之后继续独立、源码证据充分的启动/生命周期问题。

## 2027-01-01 — Expand Redsocks restart preflight regression matrix

- Extended the Redsocks restart regression to cover out-of-range replacement ports and UNKNOWN daemon inventory in addition to missing config, symlink config, invalid IPv4, and a successful exactly-once restart.
- The added cases assert that invalid arguments and UNKNOWN process state never call stop or launch. This update also triggers the dedicated push/PR workflow now that its workflow file is established on the default branch.
- Runtime result remains pending the exact-head Actions run; no local shell execution is available.

## 2027-01-01 — Refuse Redsocks restart when replacement config is unavailable

- Found that Redsocks `restart` always ran `func_stop && func_start`, while `func_start` deliberately returns success without launching when the config file is missing and no replacement server/port was supplied. The explicit stop therefore turned an unconfigured-start no-op into a false-success outage for an existing daemon.
- Added `func_restart()` to reject the missing-config/no-arguments case before teardown and delegate configured restarts to `func_start()`, which already validates config paths and replacement arguments before its own stop/start transaction.
- Added a dedicated shell regression for missing config, symlink config, invalid replacement IPv4 input, and a valid restart's exactly-once stop/launch behavior. Added a push/PR Actions workflow for shell syntax and focused runtime regression.
- The new shell regression has not been executed locally; the exact-SHA Redsocks workflow is the runtime verification gate.

## 2027-01-01 — Load ttyd restart regression fixture in integration checker

- Exact Process lifecycle run `#53117871051` on `c5618c459e4a7e8f7ddcdeb788b8c2d15ba5d412` completed with 133 passing steps and one source-checker failure. The ttyd shell restart regression (step 90) and shared lifecycle/source status contract (step 91) passed; the failure at step 132 was a Python `NameError`: three newly added assertions referenced `ttyd_lifecycle_test` without loading that fixture.
- Added the missing `Path(.../ttyd_lifecycle.sh).read_text()` binding beside the existing ttyd shell source binding. No production code or regression logic changed.
- The exact-head Process lifecycle workflow must be rerun on this checker-fix SHA. No local Python execution is available in this GitHub-only runtime.

## 2027-01-01 — Preflight ttyd port before restarting the listener

- Found that `trunk/user/ttyd/ttyd.sh` stopped the live listener before reading and validating checked NVRAM `ttyd_port`. A transient read error or invalid replacement port could leave a healthy browser terminal offline.
- Extracted one startup-settings loader and added restart preflight that rejects UNKNOWN process inventory, reads/defaults/validates the port before stop, then passes the exact normalized port to replacement startup without a second NVRAM read. Standalone start retains its existing behavior; stop/start and lifecycle-lock error propagation remain unchanged.
- Extended `ttyd_lifecycle.sh` with live-daemon checked-read failure, UNKNOWN inventory, and post-stop read-failure snapshot-reuse regressions. The existing Process lifecycle workflow already watches both ttyd files and the integration checker; strengthened that checker to enforce preflight-before-stop and snapshot reuse.
- No local shell/Python execution is available. Exact-head Process inventory Actions are the verification gate; firmware and physical-device validation are not claimed.

## 2027-01-01 — Preflight SCUTClient restart config and credentials before logout

- Found a service-availability flaw in `trunk/user/scutclient/scripts/scutclient.sh`: `restart` performed logout/stop before `func_start()` loaded its full checked NVRAM configuration and created the private credentials file. A transient read or credential-staging error after teardown could leave the authentication client offline.
- Added restart-only process-state and complete-config preflight, staged private credentials before stop, and carried the same WAN interface/config/credential snapshot through logout and replacement launch. Start revalidates the private 700/600 credential paths and does not repeat checked NVRAM reads after stop. Normal `start` and standalone `stop` retain their prior paths.
- Added a regression for checked NVRAM failure (no stop/logout/launch), UNKNOWN inventory (no NVRAM or credential writes), and successful restart while post-stop NVRAM reads are forced to fail. Extended both push/PR SCUT workflow filters, syntax/runtime steps and inline source contract.
- No local shell execution is available. Exact-head SCUT Actions are the test gate; firmware build and physical-device validation are not claimed.

## 2027-01-01 — Point Optware restart stub assertion at the controller fixture

- Exact Process-inventory run `#53116047952` on `9daae5a66a09db7ef0eb41aafcc4fedfaf9b8933` passed its preceding process inventory, C/GNU89, ASan/UBSan, scanner and Optware lifecycle regressions, then failed the Python source contract. The new `func_restart()` stub was correctly added to `optware_daemon_controller_lock.sh`, but `check_optware_lifecycle_lock.py` incorrectly searched for it in the separate `optware_lifecycle_lock.sh` fixture.
- Added a dedicated `CONTROLLER_TEST` input and moved only the restart-stub assertion to that file. The existing lock handoff/service assertions remain attached to `LOCK_TEST`. The daemon-controller test path is already watched by both Process workflow events.
- No production code changed. Exact Process-inventory Actions on the corrected source SHA are required; no local checker execution is claimed.

## 2027-01-01 — Fix MentoHUST restart checker newline locators

- The first MentoHUST restart preflight commit `1976df4711f5b52af46216dfd6464f58651b80c0` changed runtime ordering and added a focused regression. Review of the generated Python source contract found that its JS-generated newline locators were double-escaped and would search for literal backslash-n text instead of actual line boundaries.
- Corrected the function-body and final restart-dispatch locators. Exact-head MentoHUST workflow `#53116841893` was still in progress at the time; its result applies only to the earlier SHA and must not be transferred.
- This follow-up changes only the source checker. No local Python execution is available here.

## 2027-01-01 — Preserve MentoHUST during restart preflight failure

- Found a service-availability gap in `trunk/user/mentohust/scripts/mentohust.sh`: `restart` stopped the running client before validating the replacement executable and generating its private config from checked NVRAM. A transient NVRAM/config failure could leave a healthy 802.1X client down.
- Added restart-only preflight that rejects UNKNOWN process inventory, checks the executable, and generates/restricts the replacement config before `func_stop`. The subsequent start revalidates the prepared path but does not repeat checked NVRAM reads after teardown.
- Added focused shell regressions for checked NVRAM failure (no stop/launch), UNKNOWN inventory (no config I/O), missing executable (no teardown), and prepared-config reuse when a read is forced to fail after stop. The MentoHUST workflow now executes this test.
- No local shell/Python execution was available. Exact-head Actions remain the runtime/checker gate; firmware build and physical-device validation are not claimed.

## 2027-01-01 — Model Aria2 restart in the Optware controller fixture

- Parent main: `3cc995f4d46aa6ea214338f77a17cc8a9dafc4e6`. Process-inventory workflow #53115711236 passed its preceding process inventory, C compilation, GNU89, ASan, UBSan, scanner and lifecycle regression steps, then the Optware lifecycle lock test failed with `aria2.runner: 71: func_restart: not found`. The isolated controller fixture stubs start/stop/reload and extracts only the dispatcher. Aria2 now routes restart through standalone `func_restart()`, which was missing from that fixture.
- Added a fixture restart stub implementing `func_stop || return $?` followed by `func_start`, allowing the existing test to verify failed-stop status propagation and that start is not called. Added a checker assertion to require this stub.
- Production Aria2 source is unchanged. Exact process-inventory workflow must be rerun on this SHA. No local shell/Python execution is claimed.
- Result: THIS COMMIT.

---

## 2027-01-01 — Point Aria2 restart contract assertions at their actual fixture

- Parent main: `6eedb1cb794ee8c33a73a4c05840e9284be03c6a`. Exact Aria2 run #53115711238 passed all shell syntax checks and then failed the Python source checker at the assertion for the restart PASS marker. The checker read `aria2_process_identity.sh` into `test`, but the restart preflight regressions and PASS marker are in `aria2_nvram_read_fail_closed.sh`; all runtime steps were skipped.
- Added a dedicated `nvram_test` input in `scripts/check_aria2_process_identity.py` and redirected the five restart fixture assertions to it. The restart function order assertion had already advanced successfully after the prior parser-boundary correction.
- Production source and shell fixtures are unchanged. Exact-head Python checker, Optware lock, checked-NVRAM restart, and process-identity workflow must rerun.
- Result: THIS COMMIT.

---

## 2027-01-01 — Make Aria2 restart checker independent of blank-line formatting

- Parent main: `8b2ba5b7fb467fd659095f1dbe2464d79c22d2f5`. Exact run #53115521755 passed all shell syntax checks, then failed the Python source checker with `ValueError: substring not found` at the expected two-newline delimiter after `func_restart()`. The source has an extra blank line before the top-level case dispatch; production source was not implicated and all runtime regression steps were skipped.
- Relaxed the checker to delimit the function at its unindented closing brace, independent of whitespace before the next top-level construct.
- No Aria2 production/test shell changes in this follow-up. Fresh exact-head Python checker, Optware lock, checked-NVRAM restart and process lifecycle Actions are required.
- Result: THIS COMMIT.

---

## 2027-01-01 — Preserve Aria2 during restart NVRAM preflight failure

- Parent main: `a536cd6de97a681a29e5186ba12e9c45850a07d0`. Aria2 restart called `func_stop()` before `func_start()` read checked NVRAM selectors `aria_pport`, `aria_rport`, and `http_proto`; a transient backend failure could stop a healthy daemon without valid replacement settings.
- Added `aria_prepare_start_settings()` / `aria_clear_start_settings()` and `func_restart()`. Restart reads all selectors before stopping the daemon and reuses the snapshot without a second read. Failed preflight and failed stop clear cached settings.
- Extended `aria2_nvram_read_fail_closed.sh` with active-daemon fault injection for each selector plus a successful one-read snapshot-reuse case. Wired the fixture into `aria2-process-identity.yml` for syntax/runtime execution and strengthened the source checker.
- Static review only; no local checkout or shell/Python runner is available. Exact-head Actions are required. No firmware/TRX or physical-router L4 claim.
- Result: THIS COMMIT.

---

## 2027-01-01 — Align Shadowsocks backup source checker with extracted validation helper

- Parent main: `bb52eb7d1e394ce47698407024641facbe36512d`. Exact Shadowsocks run #53115176300 passed shell syntax, startup status, DNSMasq cleanup, process lifecycle, lifecycle-lock regressions (including all new backup-selector cases), and adblock publication. Its final Python source-contract step failed because one assertion still searched for the “Backup server is not configured” diagnostic in `ressp()`, although validation had been correctly moved into `ss_read_backup_server()`.
- Updated that one stale checker assertion to inspect the new helper. Production source and shell tests are unchanged. AI handoff #53115176356 and process inventory #53115176319 passed on the parent; #53115176314 and XY-C1 #53115176374 were still pending/in progress at the last poll.
- Fresh exact-head Shadowsocks and AI handoff Actions required. No local Python/shell test is claimed.
- Result: THIS COMMIT.

---

## 2027-01-01 — Preserve an active iperf3 server when restart binary preflight fails

- Parent main: `869e4425d50aada9b3fd63d40737f8d10da2adc8`. `func_restart()` previously stopped the current server before `func_start()` discovered that `IPERF3_BIN` was missing or no longer executable. The stop succeeded, then startup returned 127, leaving the service unavailable.
- Added `iperf3_check_start_binary()` as the shared start preflight; both direct start and restart use it. Restart now validates the replacement executable before entering the teardown path, while `func_start()` repeats the check after teardown to reject a binary that disappears later.
- Added a process-lifecycle regression with an active verified server, temporarily removed execute permission from the replacement image, and required status 127 with the original procfs process intact and no signal/launcher event.
- Static patch review only. This environment has no local checkout or shell runner; exact-head `iperf3-process-lifecycle.yml` is the test gate. No firmware/TRX or physical-router L4 claim.
- Result: THIS COMMIT.

---

## 2027-01-01 — Restore the rolling development log after checkpoint regression

- Exact handoff checks #53114445711 on b48de3068b3aaab6878b7ab5ef06668a54159163 and #53114533059 on 6767c9111bb2c8d46fa5509b1f12b8f329ad2bd6 both failed because the root dev_log.md had been replaced by a one-entry/two-entry excerpt, despite the previous full rolling log remaining available at ancestor 9da84ad127119d2732ac0c47fd6f2ae1d9ebe368 (133,835 bytes; 109 dated records).
- Restored the full prior root log verbatim, then prepended the DNS Forwarder preflight entries and this recovery record. The 101 existing archived shards and INDEX.md are left untouched; no historical entry or archive was rewritten.
- Recheck the AI handoff documentation workflow on this exact commit. Result: THIS COMMIT.

---

## 2027-01-01 — Check DNS Forwarder replacement executable before restart teardown

- Parent main: `b48de3068b3aaab6878b7ab5ef06668a54159163`. Review of the NVRAM-snapshot restart transaction found it did not verify `/usr/bin/dns-forwarder` remained executable. A removed or permission-damaged replacement binary would still be discovered only after the old daemon was stopped.
- Added executable preflight inside `dns_forwarder_prepare_start_config()`, before configuration capture and before restart's stop. The lifecycle test removes execute permission while a verified old process is present and asserts status 127, no PID-scoped signal, and no replacement launch.
- Updated the source-contract checker for executable-check ordering and the new regression marker. Exact DNS Forwarder workflow #53114533113 on SHA `6767c9111bb2c8d46fa5509b1f12b8f329ad2bd6` PASSED, including shell syntax, lifecycle fixture, and the checker. No local execution is claimed.
- Result: `6767c9111bb2c8d46fa5509b1f12b8f329ad2bd6`.

---

## 2027-01-01 — Preflight DNS Forwarder restart configuration before stopping the daemon

- Parent main: `9da84ad127119d2732ac0c47fd6f2ae1d9ebe368`. The locked restart path validated only the enable selector before calling `func_stop()`. `func_start()` then read bind address, port and upstream server, so a transient checked-NVRAM failure could leave a working DNS Forwarder daemon stopped without a replacement.
- Split the launch path into `dns_forwarder_prepare_start_config()`, `dns_forwarder_launch_prepared()`, and the `func_start()` wrapper. Enabled restart captures all three settings before teardown; the prepared launch reuses the immutable snapshot, and the wrapper clears cached settings on every launch outcome. If stop fails, restart clears the snapshot and returns the stop status.
- Added active-daemon restart fault injection for enable/bind/port/server NVRAM reads. Each case requires no PID signal and no launch. A successful restart asserts exactly one checked read per selector. Updated `scripts/check_dns_forwarder_launch.py` to enforce source order and rollback wiring.
- Exact DNS Forwarder workflow #53114445598 on SHA `b48de3068b3aaab6878b7ab5ef06668a54159163` PASSED, including the lifecycle fixture and source checker. The AI handoff job failed only because the root log was truncated to one complete entry; this is repaired above.
- Result: `b48de3068b3aaab6878b7ab5ef06668a54159163`.

---

## 2027-01-01 — Fix DDNSTO source-checker guard ordering

- Parent main: bdc0873c6911bc1e6cd3556ce9a8fe491b7f39cc. Exact run #53114149967 passed both shell syntax checks and the entire DDNSTO lifecycle fixture, including the restart preflight cases. The Python checker then failed with NameError because the newly inserted helper-sed guard called require() before that function was declared.
- Replaced that early require() call with a direct assert. The source checker now validates each helper extraction line has exactly one trailing POSIX continuation without relying on later definitions.
- This is a test-checker-only correction; production code and lifecycle shell fixture are unchanged. Fresh exact-head DDNSTO Actions are required.
- Result: THIS COMMIT.

---
## 2027-01-01 — Guard DDNSTO test helper sed continuations

- Parent main: c6c8079bf6e57e19e00bb01ad60a9a0756a54d3c. Exact DDNSTO run #53114044951 on c6 passed both shell syntax checks, the full DDNSTO lifecycle fixture including restart preflight regressions, and scripts/check_ddnsto_lifecycle.py. AI handoff #53114044912 also passed.
- The prior two fixture commits had left a repeat-prone quoting hazard in test setup; the corrected three helper lines now all end with one continuation slash. Added a Python source-contract guard that rejects a missing or doubled trailing slash for any imported helper.
- No production source change. Fresh exact-SHA DDNSTO run is required to validate this checker guard.
- Result: THIS COMMIT.

---
## 2027-01-01 — Correct the remaining DDNSTO helper-extraction continuation

- Parent main: `2e6f09501c8dc32cc6b4535be4be9596541298c4`. The previous sed continuation fix corrected the new prepare and launch helper entries but left the clear-settings helper entry with two trailing backslashes. Sed would still receive a literal backslash argument and fail before exercising lifecycle assertions.
- Corrected the final extraction line so all three newly added helpers use the same single-backslash newline continuation as the existing entries.
- DDNSTO production source is unchanged. The restart preflight code from `be976ce...` remains unverified until the exact-head lifecycle run passes.
- WireGuard lifecycle #53113624556 and AI handoff #53113624506 passed on `2b49aa6...`; XY-C1 #53113624567 was host-only with Build/TRX/artifact skipped. Process lifecycle #53113624731 was still running at last poll.
- No local shell/Python execution is available.
- Result: THIS COMMIT.

---
## 2027-01-01 — Fix DDNSTO lifecycle fixture sed continuation

- Parent main: `be976ce7b83bb29be90ae83e198b6f1ae9ca6498`. Exact DDNSTO lifecycle workflow #53113853565 passed both `sh -n` steps, then failed before executing assertions: `sed: can't read \\\\: No such file or directory`.
- The three newly inserted helper-extraction options had two trailing backslashes before the newline rather than one shell continuation character. Corrected the two added entries to use the same single-backslash continuation as the surrounding `sed -n` arguments.
- No production source change. The DDNSTO restart preflight implementation in `be976ce...` remains unverified until a fresh exact-SHA workflow passes.
- WireGuard lifecycle #53113624556 and AI handoff #53113624506 on parent `2b49aa6...` both PASS. XY-C1 #53113624567 was host-only: firmware Build, TRX verification and artifact upload skipped. Process inventory fail-closed #53113624731 was still in progress at last poll.
- Static correction review only; no local shell/Python runner is available.
- Result: THIS COMMIT.

---

## 2027-01-01 — Preserve a running DDNSTO daemon on restart preflight failure

- Parent main: `2b49aa6df1b1bd9fc0adf72cd7bb2f8475c5b0fa`. The locked `restart` dispatch read `ddnsto_enable`, stopped the daemon, then called `start_zero()`; only after teardown did `start_zero()` check the installed executable and fetch `ddnsto_id`. An unavailable binary, failed checked NVRAM read, or empty replacement identity therefore left a healthy existing daemon stopped.
- Split the start transaction into `ddnsto_prepare_start_config()` and `ddnsto_launch_prepared()`. The preflight validates the executable and captures the checked identity; restart now completes it before `stop_zero()`, reuses the single captured identity after the stop, and clears it if teardown fails. Direct start retains its prerequisite-before-stop ordering; disabled restart remains stop-only.
- Added host-fixture cases for restart with a missing executable and a failing identity read, asserting the old daemon remains running with no signals or launch. Successful restart now asserts one checked identity read. Updated `scripts/check_ddnsto_lifecycle.py` to enforce preflight → stop → prepared launch and test markers.
- No local checkout, shell runner or Python checker was available; exact `ddnsto-lifecycle` Actions are required. No firmware/TRX or hardware L4 claim for this SHA.
- Result: THIS COMMIT.

---

## 2027-01-01 — Correct WireGuard restart failure injection status

- Parent main: `787599137ad6eb71a0a21972486cec217ddf1ce8`; exact WireGuard lifecycle run #53113375320 failed at its shell fixture, after POSIX syntax checks passed.
- The failure was caused by the new test overriding `WG_TEST_NVRAM_FAIL_KEY=wireguard_peerip` while inheriting the fixture's `WG_TEST_NVRAM_FAIL_STATUS=0`. The mock NVRAM command thus returned success with an empty value and the production validator correctly returned status 2; the fixture expected an injected status 1.
- Set the failure status explicitly to 1 for that restart-only fault injection. Strengthened `check_wireguard_boot_start.py` to reject this class of ineffective zero-status failure injection.
- AI handoff #53113375307, WireGuard private configuration staging #53113375005, and process inventory #53113375003 passed on the source SHA; process inventory fail-closed #53113374997 was still running at the previous poll. Fresh exact-head WireGuard and docs Actions are required for this correction commit. No local tests were run.
- Result: THIS COMMIT.

---

## 2027-01-01 — Preserve an active WireGuard tunnel when restart preflight fails

- Parent main: `cb2a7784cedff896b2058d0749088fda25b23eb2`. The locked WireGuard restart path previously ran `stop_wg` before runtime authorization and before reading all required replacement settings. A transient checked-NVRAM/utility failure could remove the working tunnel and then prevent its replacement from starting.
- The shell lifecycle path now checks authorization and all required commands, captures the four required NVRAM settings once under the lifecycle lock, and reuses that snapshot after a successful stop. Start and restart both use the same preflighted configuration; secret-bearing shell variables are cleared after the attempted start or failed teardown.
- Added an end-to-end shell fixture that injects failure at `wireguard_peerip` while the current interface is up, then verifies the interface, firewall, fwmark, route and packet-mark rules remain and that no `ip`, `wg` or `iptables` side effect occurs. Updated the WireGuard boot/lifecycle source checker to enforce the order and snapshot reuse.
- Static source/fixture construction review only; no local checkout, `sh -n`, shell test or Python checker execution is available. Exact-head WireGuard lifecycle and AI handoff Actions are required after commit. No firmware/TRX or physical-router L4 claim for this new SHA.
- Result: THIS COMMIT.

---

## 2027-01-01 — Record BusyBox procps fix and exact-head validation checkpoint

- Product-source SHA: `cd71a7c5106acbd397b2eeac8cd042b703566d8a`; handoff/log update parent: `cd71a7c5106acbd397b2eeac8cd042b703566d8a`. The scanner now copies `procps_stat_comm_bounds()`'s exact first-command-byte pointer; the Python source contract rejects the former `comm1 + 1` off-by-one and the C parser suite now includes a valid empty-comm PID/start-time fixture.
- Exact-head Actions on the product SHA: BusyBox procps stat regression #53110260323 PASS (48/48); process inventory/lifecycle fail-closed #53110260356 PASS (158/158); process lifecycle inventory #53110260282 PASS (5/5); USB storage hotplug #53110260275 PASS (70/70); NVRAM boundary audit #53110260285 PASS (25/25); AI handoff #53110260278, HTTPD #53110260293, 802.1x #53110260373 and all six listed MiniUPnP packet/parser tests PASS.
- XY-C1 Firmware Validation #53110260280 is exact-head and still IN_PROGRESS at 59/66; Build step 60 is running, TRX verification and artifact upload are pending, with no failure observed. No firmware L3 or router hardware L4 claim until the exact-source Build/TRX/upload steps finish.
- Targeted continuation review of the BusyBox process-name callers and PID 1 synchronous recovery-shell/event-loop paths did not find another confirmed defect; no speculative source edit was made. No local checkout or local GNU89/ASan/UBSan/Python/docs-validator execution is available.
- First task next: poll #53110260280 and investigate its first failed step if any; then continue a distinct evidence-backed P1 RC/PID1 result-propagation or service-lifecycle item. Preserve backup `72f4f157a084f8184b9597ca5bf334b8080e5807`.
- Result: THIS HANDOFF CHECKPOINT COMMIT.

---

## 2027-01-01 — Fix BusyBox procps comm first-byte loss

- Parent main: `14c190708661f8911ad0f9908206d871e7f92dc1`. The stat parser returns `comm_start` at the first command byte (`open_paren + 1`), and its regression checks the exact bounds/bytes. Production `procps_scan()` incorrectly passed `comm1 + 1` to `safe_strncpy`, dropping the first character from every scanned process. The source-contract checker had preserved the same wrong offset and masked the integration defect.
- Changed the production copy to use `comm1` unchanged. Updated `scripts/check_busybox_procps_stat.py` to require that exact pointer and reject the old offset. Added an empty-comm stat record test proving PID-bound start_time parsing remains valid for the kernel's empty comm representation.
- Static in-memory preflight PASS. No local checkout, so C/ASan/UBSan and Python checker execution were not run. Fresh exact-head BusyBox procps stat and Process inventory/lifecycle Actions required. No firmware/TRX or hardware L4 claim.
- Parent exact-head Process inventory/lifecycle run #53109655534 passed all 158 steps; that result predates this fix.
- Result: THIS COMMIT.

---

## 2027-01-01 — Repair Process lifecycle workflow YAML and fixture assertions

- Parent main: `59830781201b740fe01a26d102d0c21181df00bf`. The previous workflow-only correction `59830781201b740fe01a26d102d0c21181df00bf` put its added Python assertions at YAML document root. Exact push run #53109541105 failed before job creation (zero jobs; GitHub displayed the workflow file path). The prior run #53109367642 on `b01b89e...` confirmed the fixture-order NameError.
- Removed the invalid root block. Kept the `process_inventory.c` regression fixture immediately after loading production source and added checks inside the intended Python step for dead-state PID reuse, disappearance, recheck failure, and missing PID/comm delimiter. Each named C test must be present and invoked.
- Static preflight PASS for top-level YAML layout, fixture assignment-before-use, and assertion placement. No local checkout/YAML validator/test runner; Python/C tests and docs validator not run locally. Fresh exact-head Actions required.
- No product C/C-test change, firmware/TRX or hardware L4 claim. Result: THIS COMMIT.

---

