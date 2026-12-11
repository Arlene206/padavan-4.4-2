<!-- SESSION-UPDATE-2026-12-11-R16 -->
# 2026-12-11 Session Handoff (R36; fail closed on IPTV bridge readiness)

# Cross-session execution mandate
- This repository is one continuous development effort across GPT conversations. Recover once, then execute; do not repeat closed audits.
- All engineering changes and commits stay on main. No development branches, pull requests, force-push or changes to the frozen backup.
- Each multi-file logical change uses Git data APIs to create all blobs, one tree, one atomic main commit, followed by a non-forced expected-SHA compare-and-swap of main.
- Before context exhaustion, finish the current safe slice, record exact commit and CI state, and leave the next concrete task. Do not ask the user what to do next.

## Mandatory handoff checkpoint
- Every session must inspect live main, this handoff, the roadmap and relevant exact-head Actions before ending.
- The checkpoint is mandatory; a document edit is conditional.
- If the facts and first action remain accurate, leave the files untouched; do not create no-op commits.

## Current repository state
- Repository: Arlene206/padavan-4.4-2; active development branch: main.
- This checkpoint follows test-only commit `63ad5b9dfc501b883b38a170c865626eefb9540a`; fetch live main to obtain the exact current SHA before continuing.
- Frozen archival branch backup/pre-plugin-overhaul-2026-11-14 remains at 72f4f157a084f8184b9597ca5bf334b8080e5807. Owner-designated read-only: never modify, delete, rename, recreate, rebase, merge or prune it.
- Startup recovery and the main/backup comparison were already completed in the preceding takeover. Do not repeat the broad startup audit; inspect this handoff, live main and relevant exact-SHA Actions.
- Legacy PR #1 is closed and unmerged. Do not resume it or create another PR.
- No local checkout/compiler test was performed in this environment. Do not claim local compilation or runtime validation.

## Active task
Fail-closed startup for bridge-bound IPTV listeners:
- Exact production SHA `6868b29f21de62d01e1023a8009fdbb0555a4686`: LAN bridge/wireless #48774051020 PASS; WAN route status #48774051043 PASS; AI handoff #48774051329 PASS. Process lifecycle #48774051181 exposed an outdated source-contract expectation; test-only main commit `63ad5b9dfc501b883b38a170c865626eefb9540a` corrected it, and exact Process #48775132587, LLTD #48775132544, HTTPD #48775132613 all PASS.
- XY-C1 firmware validation #48774051179 remains IN_PROGRESS at Build XY-C1; TRX verification and artifact upload were not yet reached. No firmware L3 or physical-router L4 claim.
- New caller-backed defect: restart_iptv_locked() recorded config_bridge() failure but still launched igmpproxy/udpxy/xupnpd on br0. AP-mode start_iptv_proxies() and standalone start_igmpproxy() also lacked a live LAN bridge-readiness check.
- This change allows proxy startup only when config_bridge() succeeded and lan_interface_readiness_status() is zero. Standalone AP and WAN-triggered paths check readiness directly. Router restart passes actual config_bridge status into the shared start path; AP restart stops old listeners, then checks before replacements. The inner IGMP restart still stops old proxies before refusing new starts.
- Exact-head IPTV WAN-route status test, Process, AI and XY-C1 validation for the current change is pending. No local compile, firmware build or router test is claimed.

## Verification boundary
- Exact production SHA `6868b29f21de62d01e1023a8009fdbb0555a4686`: LAN/wireless #48774051020 PASS; WAN route status #48774051043 PASS; AI #48774051329 PASS. Process #48774051181 failed at stale integration source assertion; the test-only follow-up `63ad5b9d` aligns it with the centralized bridge helper, and exact Process #48775132587 PASS.
- XY-C1 #48774051179 on SHA 6868 was IN_PROGRESS during Build XY-C1 at last poll; no TRX/artifact success observed.
- This IPTV commit changes net.c and existing policy/test/checker paths covered by the WAN route status workflow's GNU89 + ASan/UBSan test and source checks.
- Current commit requires exact-head WAN route status, Process and AI results; firmware L3 requires Build, TRX verification and artifact upload PASS for exact production SHA. Physical-router L4 NOT VERIFIED.
- No local shell, host compile, cross-compile or hardware test claim.

## Exact first action for the next GPT
1. Inspect exact-head WAN route/status (IPTV C policy test plus source checker), Process and AI checks for the readiness guard; diagnose the first causal failure.
2. Confirm failed config_bridge() and nonzero/unknown LAN readiness cannot reach AP boot, router restart, AP restart or standalone bridge-bound IPTV listener launches.
3. Follow XY-C1 through Build, TRX verification and artifact upload for this exact production SHA; do not equate host-only checks with firmware L3.
4. Continue with a distinct caller-backed LAN/WAN lifecycle defect after validation. Preserve atomic complete-tree commits, expected-SHA non-forced main updates, and the frozen backup.

## Whole-repository status pointer
- REFACTOR_ROADMAP.md remains the module dashboard and priority queue; preserve its complete status matrix and hard size limit.
- dev_log.md is newest-first. Keep the root log below its 120-entry rotation threshold and hard size limit.
