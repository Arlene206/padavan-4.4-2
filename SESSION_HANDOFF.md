# SESSION HANDOFF

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; continue on `main` only. Parent before the WAN6 teardown header self-containment fix: `eb77f951724449b2ca1e88964e14b2757061e3ab`.
- Completed storage/startup work: `567a1f84` and `828290d9` factory seeding; `a22c14fc` autostart publication; `24adf614` AP script migration race; `d55777f2` executable migration helper; `5677e04e` AdGuardHome default-config no-replace publication; `5f989580` AdGuardHome DNS resolver leaf-only publication/rollback. Do not repeat those audits.
- Direct production `storage_file` callers are Aria2 and Transmission; their path/durability audits are complete.
- Backup branch `backup/pre-plugin-overhaul-2026-11-14` remains frozen at `72f4f157a084f8184b9597ca5bf334b8080e5807`; never modify it. PR #1 is historical, closed and unmerged.
- Multi-file commits require one complete Git tree and one parented commit, then an expected-SHA update of `main` with `force:false`. Never create partial commits or force-push.
- L3 full MIPS/uClibc firmware/TRX and L4 router/mounted-filesystem validation remain NOT VERIFIED.

## Active task

### Make the WAN6 teardown policy header self-contained

- `wan6_teardown_policy.h` calls `strcmp()` but did not include `<string.h>`; both current users happened to include that header first, masking the dependency and making this policy header non-self-contained.
- Add its direct standard-library dependency and put the policy header before the test's standard-library includes. The existing `.github/workflows/ipv6-service-type-stability.yml` includes this header and test in both push and pull_request path filters and compiles/runs the teardown policy regression under GNU89, `-Werror`, ASan and UBSan.
- This changes no runtime behavior. Exact-head IPv6 service-type regression, source integration checker, AI handoff validation and XY-C1 Build/TRX/artifact checks are required. No local build is claimed.

### ZeroTier procfs inventory completeness fail-open — completed

- `f3c01055` removed the unchecked PID-basename pipeline; `31e59cbd` added the non-init PID observation guard, making an incomplete procfs inventory UNKNOWN rather than ABSENT.
- The successful-stop test double now models the surviving caller shell after TERM/KILL. Follow-up fixes preserve a second unrelated process in later fixtures after test resets; production ZeroTier source was not changed in this fixture series.
- Exact SHA `5dd0cfd92740fbfe0167f4d58bb87e5721ccc3ab`: ZeroTier lifecycle #47909756426 PASS (shell syntax, complete lifecycle regression, RC integration and WAN-up status propagation). Process inventory #47909756586, WAN route #47909756306, AI handoff #47909756234, MiniUPnP select #47909756294, UDP #47909756623, NFQUEUE #47909756218 and 802.1x #47909756290 all PASS.
- XY-C1 #47909756268 completed SUCCESS but Build XY-C1, TRX verification and artifact upload were SKIPPED because this SHA changes tests/docs only; no new L3 firmware evidence. Physical-router L4 remains NOT VERIFIED.

### ZeroTier identity stage cleanup EXIT-status propagation — host CI PASS; firmware pending

- `zerotier_prepare_identity()` previously returned from an EXIT-trap cleanup helper that could set its local status to failure when `rm -rf` of the private staging directory failed. The trap's return value did not replace the function's explicit `exit 0`, so a failed cleanup could be reported as successful publication.
- The EXIT trap now saves the incoming status, disables itself, runs cleanup and explicitly exits with the cleanup helper's result. The helper preserves the original nonzero status and promotes a successful transaction to failure when private-stage cleanup fails.
- Added a fault-injected `rm -rf` failure after a successful key-pair publication; the regression requires nonzero status, confirms the published pair is intact, and confirms the private recovery/staging directory remains available. Production source, regression and source-contract checker are changed together. Exact SHA `eb77f951724449b2ca1e88964e14b2757061e3ab`: ZeroTier lifecycle #47913674285 PASS; Process inventory #47913674197 PASS; WAN route #47913674748 PASS; AI handoff #47913675241 PASS; MiniUPnP UDP/select/NFQUEUE, 802.1x and HTTPD authentication also PASS. XY-C1 #47913674486 was still IN_PROGRESS: host checks and firmware-input detector passed; Build was running, TRX/artifact pending. No L3 claim yet.

### DHCP bound-callback gateway diagnostic snapshot — source fix PASS

- `udhcpc_bound()` now logs the already validated `gateway_buf` from its committed DHCP lease snapshot and no longer re-reads `wanN_gateway` through `nvram_safe_get()`.
- Exact SHA `3a27250414ea84f6831a030272e36b2dd4857c37`: WAN DHCP callback #47910711697 PASS, including its source contract; WAN IPv4 connectivity #47910711490, WAN gateway ARP #47910711053 and WAN teardown #47910711358 PASS. The follow-up audit found stale consumers of the deleted `wan_gw` statement in shared checker scripts, which are tracked below.

### DHCP bound-callback checker boundary synchronization — verified

- The shared modem-start checker and WAN route inline checker now use the same stable compacted-comment boundary after the validated `gateway_buf` diagnostic; no stale reference to the removed `wan_gw` statement remains.
- Exact SHA `d2203fea0ef5a5fe614e01f3e3d187978de9c02e`: USB modem #47911937871, Firewall Startup #47911938359, Process inventory/fail-closed #47911938278, WAN route #47911938246 and WAN DHCP callback #47911938370 all PASS. MiniUPnP select/UDP/NFQUEUE, 802.1x, HTTPD authentication and AI handoff also PASS.
- XY-C1 #47911938030 subsequently completed SUCCESS: Build XY-C1, TRX verification and artifact upload all PASS on exact SHA `d2203fea0ef5a5fe614e01f3e3d187978de9c02e` (L3 verified for that source tree only).

### AliDDNS startup-cleanup PID-reuse hardening

- Source commit `3881a8f96913ec534a31f53deff667ab6e93b6f1` removes raw numeric-`$!` TERM/KILL fallback, revalidating exact keeper argv/UID/start-time and private SID/PGID before each group signal.
- Test-harness follow-ups `c177cd08` and `199b91c6` restore production functions and `scriptfilepath` after the injected PID-reuse fixture. On `3881a8f`, the original PID-reuse assertions passed but the later cooperative-stop fixture failed because the test changed a shared path global. On `c177cd08`, the second attempt still failed for the same un-restored global; `199b91c6` now restores it.
- Exact SHA `199b91c632e963a36fecd873b7177db7ca3f76fd`: AliDDNS signed API #47906769840, Process lifecycle inventory #47906769986 and Process inventory umbrella #47906769793 all completed SUCCESS.
- Do not repeat the keeper stop/group, exact argv/NUL framing, signed transport, CA trust or HMAC audits unless a new exact-head failure demonstrates a defect.

### ZeroTier destination-leaf publication and rollback (earlier slice)

- `69e6859d` applies BusyBox `mv -fT` to staged-file publishers and `ln -fT` to hard-link rollback restore sites; `823c39a0` adds directory-symlink races for private `identity.secret` publish and rollback.
- `1986b6c7` adds BusyBox `mv.c` to the path-filter and static checker; exact ZeroTier run #47904579495 SUCCESS on that SHA.
- Exact SHA `69e6859d`: ZeroTier #47904059594 SUCCESS. Exact SHA `345c6455`: ZeroTier #47904002847 SUCCESS; its XY-C1 host workflow skipped Build/TRX/artifact, so no L3 claim. Exact SHA `823c39a0` still has no ZeroTier run at last query; secret-leaf races remain NOT CI-VERIFIED.

## Exact verification history

- Exact SHA `eb77f951724449b2ca1e88964e14b2757061e3ab`: ZeroTier lifecycle #47913674285, Process inventory #47913674197, WAN route #47913674748, AI handoff #47913675241, MiniUPnP UDP #47913674214, select #47913674118, NFQUEUE #47913675065, 802.1x #47913674376 and HTTPD authentication #47913675149 completed SUCCESS. XY-C1 #47913674486 was IN_PROGRESS at last inspection: host checks and firmware-input detector passed; Build was running, TRX/artifact pending.
- Exact SHA `d2203fea0ef5a5fe614e01f3e3d187978de9c02e`: XY-C1 #47911938030 completed SUCCESS with Build XY-C1, TRX verification and artifact upload all PASS. This is L3 evidence for the d220 tree only, not the later ZeroTier production change.

- Exact SHA `d2203fea0ef5a5fe614e01f3e3d187978de9c02e`: USB modem #47911937871, Firewall Startup #47911938359, Process inventory/fail-closed #47911938278, WAN route #47911938246, WAN DHCP callback #47911938370, MiniUPnP NFQUEUE/UDP/select #47911938354/#47911937968/#47911938025, 802.1x #47911937941, HTTPD Authentication #47911938253 and AI handoff #47911938066 completed SUCCESS. XY-C1 #47911938030 remained IN_PROGRESS; Build XY-C1 was running, TRX verification and artifact upload pending. No L3 claim.
- Exact SHA `2a10e1b57353d6c6f303b02d32e20f2190f06978`: WAN route #47911551199 PASS and WAN DHCP callback #47911550879 PASS. USB modem #47911550881 and Firewall Startup #47911550929 FAILED in `check_modem_wan_start_status.py` because `compact()` collapses whitespace but the replacement boundary token had all whitespace removed; Process fail-closed #47911551160 reached the same exception. XY-C1 #47911551007 was IN_PROGRESS at latest poll; its prior `3a2725` run stopped before Build/TRX/artifact.
- Exact SHA `3a27250414ea84f6831a030272e36b2dd4857c37`: WAN DHCP callback #47910711697 PASS; WAN IPv4 connectivity #47910711490, gateway ARP #47910711053, WAN teardown #47910711358, ZeroTier #47910711901, Process inventory #47910711301, AI handoff #47910710996, DNSMasq #47910711406, AP/router checked-consumer #47910711945, MiniUPnP select/UDP/NFQUEUE #47910711474/#47910711955/#47910711951, 802.1x #47910711744, Wireless radio #47910711015 and watchdog #47910711823 PASS. USB modem #47910711382, Firewall Startup #47910711470 and Process fail-closed #47910711829 failed on the stale `check_modem_wan_start_status.py` boundary; WAN route #47910712053 failed on the duplicate stale boundary in its inline checker. XY-C1 #47910711722 also stopped at the shared host checker before Build/TRX/artifact. NVRAM transaction audit #47910711740 was still IN_PROGRESS at last poll.
- Exact SHA `5dd0cfd92740fbfe0167f4d58bb87e5721ccc3ab`: ZeroTier #47909756426, Process inventory #47909756586, WAN route #47909756306, AI handoff #47909756234, MiniUPnP select #47909756294, UDP #47909756623, NFQUEUE #47909756218 and 802.1x #47909756290 PASS. XY-C1 #47909756268 workflow SUCCESS with Build/TRX/artifact steps SKIPPED (host-only validation); no L3 claim.
- Exact SHA `248a71a9f467673bd2389f01eb3a31abaa94a722`: ZeroTier lifecycle #47909142851 FAILED at the later graceful-stop success case after shell syntax and early process-identity regressions passed. Process inventory #47909142760, WAN route #47909142772, AI handoff #47909142678, 802.1x #47909142683 and MiniUPnP select #47909142730, UDP #47909142588, NFQUEUE #47909142798 completed SUCCESS. XY-C1 #47909142795 remained IN_PROGRESS at last poll.
- Exact SHA `31ee43696f9d8ffb21650843e2ce2202ce694fe2`: ZeroTier lifecycle #47908799347, Process inventory #47908799209, WAN route #47908799521, AI handoff #47908799397, 802.1x #47908799381, MiniUPnP UDP #47908799598, NFQUEUE #47908799743, select #47908799318 and XY-C1 #47908799415 were IN_PROGRESS at latest poll. No exact-head conclusion yet.
- Exact SHA `e4bcd6451772c8243f953dedec9253ec1a037e20`: ZeroTier lifecycle #47908444731 FAILED at the configured-launcher status assertion after the graceful TERM/SIGKILL cases passed. Root cause is an empty synthetic procfs view after the preceding unavailable-root test reset; this fixture needs an unrelated caller task. Process inventory #47908444713, WAN route #47908444579, AI handoff #47908444959 and MiniUPnP/802.1x siblings passed. XY-C1 #47908444479 was IN_PROGRESS.
- Exact SHA `31e59cbd459c70e1ec1db917bbe0271a9b33d6e0`: ZeroTier lifecycle #47907932328 FAILED at the graceful TERM post-stop inventory; shell syntax and the new PID-1-only cases passed. Process inventory #47907932423, WAN route #47907932314 and AI handoff #47907932432 completed SUCCESS. XY-C1 #47907932528 remained IN_PROGRESS; no L3 claim.
- Exact parent `f3c0105504145f362006f8f92d48e8cbe46c73cc`: ZeroTier #47906976653 and Process inventory #47906976678 both completed SUCCESS. ZeroTier shell syntax, lifecycle regression, source/RC contract and WAN-up status checks all passed. XY-C1 #47906976572 remained IN_PROGRESS at the latest poll; do not claim L3 until Build, TRX verification and artifact upload all pass.
- Exact SHA `199b91c632e963a36fecd873b7177db7ca3f76fd`: AliDDNS signed API #47906769840, Process lifecycle inventory #47906769986 and Process inventory umbrella #47906769793 all completed SUCCESS.
- Exact SHA `c177cd08e28d3677cad81310e1fa13d60a6d05da`: AI handoff, MiniUPnP select/NFQUEUE/UDP, 802.1x, Process lifecycle sibling, HTTPD and Process inventory sibling concluded SUCCESS; AliDDNS #47906153439 FAILED at the later cooperative-stop fixture because `scriptfilepath` remained set to the injected nonmatching target. Process inventory umbrella #47906153453 was still IN_PROGRESS at last poll.
- Exact SHA `3881a8f96913ec534a31f53deff667ab6e93b6f1`: AliDDNS #47905478309 and Process inventory #47905478510 failed at the new fixture teardown; the first PID-reuse assertions passed.
- Exact SHA `1986b6c7b591294a4a4ab4343ee9037b5cef394d`: ZeroTier #47904579495 SUCCESS, validating the BusyBox applet path/filter checker.
- Exact SHA `69e6859d738ceecc81512c8d960c4c773328dbfd`: ZeroTier #47904059594 SUCCESS; XY-C1 #47904059807 last observed IN_PROGRESS.
- Exact SHA `345c645596d317e3a5443c1436b4da2223b5b39e`: ZeroTier #47904002847 SUCCESS; XY-C1 #47904002647 completed workflow SUCCESS but Build/TRX/artifact steps were SKIPPED.
- Exact SHA `823c39a010fc13715f71b335e689604d5ab35f68`: no exact-head ZeroTier run returned; private identity-secret leaf races are NOT CI-VERIFIED.
- Earlier `f8e4b2375d8307baf59710ce03bd7ded2bc457d0`: ZeroTier #47903306579, AI handoff #47903306641 and WAN route #47903306559 SUCCESS; XY-C1 #47903306595 was still IN_PROGRESS at the last poll.
- No local shell regression or firmware/TRX build ran in this connector-only session. L3 MIPS/uClibc firmware/TRX and L4 physical-router/mounted-filesystem remain NOT VERIFIED.

## Verification boundary

- L1/L2 CI validates upstream Linux Aria2 1.37.0 patch application, compilation and the listed host regressions; the cross-link smoke checks that the published MIPS/uClibc toolchain can compile and link the pinned helper API.
- L3 full MIPS/uClibc firmware/TRX: NOT VERIFIED for the current `eb77f951` source tree; latest completed L3 evidence is exact SHA `d2203fea` / XY-C1 #47911938030 (Build, TRX and artifact all PASS), before the later ZeroTier source change. L4 physical router and mounted-filesystem behavior: NOT VERIFIED.
- This implementation is a path-confinement layer, not a complete filesystem sandbox. Pre-existing multiply-linked regular-file leaves are rejected by managed fd7/fd9 read/write opens, metadata queries, and timestamp opens. Timestamp mutation is applied to the validated open inode, not a re-resolved pathname. Concurrent hardlink creation after descriptor validation, privileged mount changes and privileged filesystem replacement races remain outside this slice.

## Exact first action for the next GPT

1. Inspect exact-head Actions for this WAN6 teardown header fix: require ipv6-service-type-stability.yml to compile/run the teardown policy fixture and source contract on the new main SHA. Check AI handoff and same-SHA XY-C1 Build, TRX verification and artifact upload; do not claim L3 until all three firmware steps pass.
2. Resolve XY-C1 #47913674486 for exact parent eb77f951724449b2ca1e88964e14b2757061e3ab if it is still pending; the ZeroTier lifecycle and listed host sibling checks already passed.
3. The corrected WAN6 SIT checker on 9dc01a1492840da9d458a20029585d7d39e1ad4b still had no exact-head WAN6 sixrd/SIT workflow run in the connector query although the workflow is active and its path filter contains the checker. Inspect why no run was produced; absence is NOT RUN, not PASS. Do not repeat completed ZeroTier, AliDDNS keeper or storage publication audits.
4. L3 for the new main source SHA and L4 physical-router/mounted-filesystem remain NOT VERIFIED.

# Cross-session execution mandate

Recover once, then execute. Do not repeat completed audits, do not ask what to do next, and do not stop at planning. On PASS continue; on FAIL investigate and repair; on PENDING continue independent work. Never claim local MIPS/uClibc or physical-router validation without corresponding evidence.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Before context exhaustion, inspect live main and the exact-head Actions for the latest commit, then verify that this handoff still names the correct first action and CI state. If those facts remain accurate, make no documentation edit and no no-op commit; otherwise update the checkpoint in the same atomic commit as useful work where possible. Complete this check before context exhaustion.

This work uses one atomic main commit per logical source/test slice. Before context exhaustion, the next GPT must check the new exact-SHA CI and continue independent fixes while unrelated checks are pending.
