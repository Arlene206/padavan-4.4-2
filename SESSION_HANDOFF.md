## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; main before this host-link publication slice is `a8d7e4897b28e2ca24fbe3af8737eea314c84df3`. Continue on `main` only. Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains at `72f4f157a084f8184b9597ca5bf334b8080e5807`; never modify it. Legacy PR #1 is closed and unmerged.
- The 653 production-source SHA passed Storage hotplug #47933380763 and all listed sibling workflows; XY-C1 #47933380884 remains IN_PROGRESS at firmware Build with TRX/artifact pending.
- The Optware checker repairs are now validated by exact Process run `47934086964`: the Optware lifecycle step passed after the stable-comment slice change (the overall broad Process job was still running at handoff preparation). AI handoff #47934086971, HTTPD #47934086852, 802.1x #47934086908, MiniUPnP select/NFQUEUE/UDP #47934086786/#47934086937/#47934086917 passed on `a8d7e4897b28e2ca24fbe3af8737eea314c84df3`.
- Storage hotplug #47934086951 reached the BusyBox 1.24.2 ash build and Optware lifecycle regressions successfully; its MTD/RWFS checks were still running. This new source slice adds a staged host-localtime publisher and a destination-directory race regression; exact-head CI and XY-C1 validation for the changed product source are pending.
- Use one complete Git tree and one parented commit per logical slice, then update `main` with `force:false` and the expected parent SHA. Never create partial commits or force-push.

## Active task

### FRP runtime config publication — source regression and exact host CI PASS; XY-C1 pending

- Replaced plain `mv -f` with BusyBox `mv -fT` for staged publication and both recovery restores. The paired-publish regression injects a destination directory after preflight and verifies first-file rollback plus retention of the only remaining backup.
- Product source/test commit: `d8457e6eee1298a6b1fc78628214395c4cee7c44`. The subsequent checker-only repair is `670b2a9b168c50450b9c482577e0a8ff9b9bce43`. Exact FRP #47931520050 and AI handoff #47931519876 PASS on 670b2a9.
- XY-C1 #47931159829 for product SHA d8457e remains IN_PROGRESS: firmware-input detection and all host regressions passed; Build, TRX verification and artifact upload remain pending. No L3 claim until those three steps pass.


### Optware localtime publication — preserve Entware-managed symlinks

- The first guard in `f33f640` would reject valid Entware layouts: its generic installer creates `/opt/etc/localtime -> /etc/localtime`, while its timezone guide also supports links into `/opt/share/zoneinfo`. The firmware BusyBox config does not include `readlink`, so do not attempt to resolve arbitrary symlinks in shell.
- The follow-up uses a tri-state source helper: regular or legacy-missing leaf = 0 (publish as before); any symlink = 2 (leave host `/etc/localtime` untouched, avoiding both external-path exposure and a host↔Optware symlink loop); invalid non-symlink leaf/parent = 1 (abort setup safely). Optware services can continue using their managed timezone link.
- Startup regression covers the standard `/etc/localtime` back-reference, an external symlink, a directory leaf, regular file and missing-file compatibility. The exact Process run `47934086964` passed the Optware shell/checker step after the stable-slice repair. This slice further replaces direct `ln -sf` with a same-directory temporary symlink and `mv -fT`, preserving an existing timezone file on rename failure and rejecting a destination directory injected between staging and rename.
- The new regression checks the production helper's rename failure and raced-directory paths; exact-head Process, Storage hotplug and XY-C1 workflows for this slice are pending.

### AdGuardHome procfs cmdline identity — exact host and firmware verification complete

- Removed the invalid `[ -s /proc/PID/cmdline ]` gate. Readable procfs cmdline pseudo-files report `st_size=0`; the exact NUL-delimited argv comparison remains authoritative.
- Exact SHA `89e28900e2aa7c0947bd887071c365e0e6be5436`: process-identity #47927690205 PASS and config-security #47927690252 initially failed only at a stale checker output label; checker marker was corrected in `296e8531`. Exact config-security rerun #47928109369 PASS.
- Exact production SHA `e591cf8d627a2d9681ca39ee263371ad81f4ec4d`: XY-C1 #47927196555 completed SUCCESS including Build, TRX verification and artifact upload #16108761373 (12,964,448 bytes). L3 verified for e591.

### ZeroTier procfs cmdline identity — exact host and firmware validation PASS

- Removed the invalid `[ ! -s "$zt_match_cmdline" ]` precondition while preserving readability/file checks, exact NUL-delimited hexdump matching, empty/all-NUL rejection, executable identity and pre/post start-time revalidation.
- Added a live procfs regression using the test shell PID from `/proc/self/stat`; it asserts that the symlinked `/proc/PID/cmdline` is readable, has zero `st_size`, fails `-s`, and is accepted by the production matcher only when the expected argv bytes match.
- Exact main `1a8ff39cf44e1ebb401252bf2056e2fc2d428e4d`: ZeroTier lifecycle #47928330947 PASS; Process inventory #47928331331 PASS; host sibling checks all PASS. XY-C1 #47928331409 completed SUCCESS: Build, TRX verification and artifact upload all passed. L3 is verified for this production source tree; hardware L4 remains NOT VERIFIED.

### WAN teardown empty management-interface regression — exact L2/L3 PASS

- `wan_teardown_ifdown_interfaces()` now tolerates an absent/empty legacy management name but still requires and attempts canonical `IFNAME_WAN` and optional NDIS teardown; tests cover NULL and empty management names and invalid required arguments.
- Exact SHA `822a448a0ee89b2614fefbae368eb6f7138180e0`: WAN teardown #47686180522 PASS; XY-C1 #47686180396 completed Build, TRX verification and artifact upload successfully. L3 is verified for that source SHA; L4 remains NOT VERIFIED.

### Next independent work

- Current priority queue P1 startup/lifecycle reviews have no confirmed remaining defect in the previously closed call paths. Continue a new caller-backed P2 privileged storage/configuration audit; favor a reproducible race/rollback issue with production-boundary regression, not broad speculative rewrites.
- Keep the backup branch frozen. No physical-router or mounted-filesystem L4 claim.

### Make zerocd SIGTERM handling async-signal-safe — USB host CI PASS; firmware pending

- `catch_sig_zerocd()` ran `exit(0)` from a SIGTERM handler. `exit()` may execute stdio flushing and registered `atexit` handlers, neither of which is safe to call from an asynchronous signal handler; interruption while a libc lock is held can deadlock.
- Replace it with `_exit(0)`, which is async-signal-safe and preserves the handler's intended immediate process termination. `<unistd.h>` is already included by `usb_modem.c`.
- Extend the existing USB modem WAN source-contract checker to require the complete handler body to be exactly the SIGTERM gate plus `_exit(0)`, preventing unsafe calls from being reintroduced. The existing USB modem workflow runs this checker and already path-filters both changed files.
- Exact SHA `238b7a97ce8217950d1828c1243f15e63943c1fc`: USB modem #47919378669 and Firewall Startup #47919378788 completed SUCCESS; the USB workflow's `Verify WAN startup and firewall result propagation` step passed with the new handler assertion. WAN route #47919378716, WAN teardown #47919378712, detect_link #47919378770, Process lifecycle #47919378943, NVRAM #47919378971 and AI handoff #47919378775 also completed SUCCESS. XY-C1 #47919378701 remains IN_PROGRESS at Build XY-C1; TRX/artifact not yet complete. No L3 claim for this SHA yet.

### Service lifecycle public errno contract — exact-head host CI PASS

- The C policy, GNU89 regression and wrappers use one deterministic errno contract: STOPPED clears errno; syscall errno is preserved; otherwise FAILED maps to EINVAL, UNKNOWN to EIO, CHANGED to EAGAIN and TIMEOUT to ETIMEDOUT. Invalid PID-file paths, overflow and allocation failures are explicit.
- The first exact-head Process run on `4baa4bb` never reached wrapper assertions because the Python checker contained JavaScript-style `const` declarations; commit `1ab45df8` repaired its syntax.
- Exact SHA `1ab45df8ba7b984d37093664ee2a600563ebe056`: MiniUPnP select #47916845109, HTTPD authentication #47916844854, MiniUPnP UDP #47916844851, MiniUPnP NFQUEUE #47916844813, AI handoff #47916844802, 802.1x #47916844739 and LLTD #47916844701 completed SUCCESS. Process inventory/lifecycle #47916844756 FAILED at the final integration checker because it expected obsolete `saved_errno=errno;` instead of the wrapper's deterministic `service_lifecycle_result_errno()` mapping (ValueError at checker line 3811). All preceding Process workflow regression steps passed.
- Commit `5925d164` synchronized the source checker with that contract. Exact main SHA `5925d1647993b2fb354781f0b396e1d5646345fa`: Process inventory/lifecycle #47917569534 completed SUCCESS; all regression steps, including the lifecycle errno contract, passed. No local test was run.

### USB modem NDIS discovery: preserve identity on UNKNOWN — exact-SHA CI PASS

- `get_modem_ndis_ifname()` distinguishes explicit `ENOENT` from metadata/device discovery errors such as `EACCES` and `EIO`, and `stop_wan_usbnet()` correctly returns non-ENOENT discovery errors so teardown can fail closed.
- `launch_wan_usbnet()` previously cleared the published `ifname_t` before checking `node_selection_status`. A transient discovery error could erase the last known interface identity needed by later teardown.
- Commit `360892ad` adds `modem_wan_ndis_node_identity_clear_allowed()`: only explicit `ENOENT` authorizes clearing. UNKNOWN preserves `ifname_t`, marks the WAN unit erroneous and returns the discovery status. It adds EACCES/EIO/EBUSY/ENOENT/success truth-table assertions.
- Exact SHA `360892ad090810bacca953381d7f42f128bcba3a`: USB modem #47915440585 FAILED at the shared `check_modem_module_reload.py` contract because it still expected the pre-fix `modem_wan_start_status(node_selection_status, identity_status)` return. Firewall Startup #47915440604 FAILED in `check_modem_wan_start_status.py` because its `compact()` helper collapses whitespace to one space while the new assertions omitted those spaces. USB unit/regression steps before the static checker completed SUCCESS. XY-C1 #47915440494 stopped at the same stale checker layer before firmware-input detection/build. No L3 claim.
- Commit `3097c6a4` updates both source-contract checkers to assert UNKNOWN preserves identity, marks the WAN unit erroneous and returns the discovery error before any identity clear. Exact SHA `3097c6a4a5bd6bd5fe116bbc18ba59690ce6f6b7`: USB modem #47916071461, Firewall Startup #47916071524, Process lifecycle #47916071425 and XY-C1 #47916071551 all completed SUCCESS. XY-C1 firmware-input detection, Build, TRX verification and artifact upload all passed.

### WAN6 teardown policy header self-containment — PASS

- Added the direct `<string.h>` dependency for `strcmp()` and moved the policy include before other standard headers in the test, so the fixture now checks self-containment.
- Exact SHA `45d8efe0eee0376b18f86a7ba95e2b58756f3ae5`: IPv6 service-type checked-read workflow #47914997490 PASS; Process inventory #47914997696 PASS; WAN route #47914997666 PASS; WAN DHCP callback #47914997615 PASS; AI handoff #47914997652 PASS; AP/router checked-consumer #47914997786, MiniUPnP UDP/NFQUEUE/select #47914997772/#47914997717/#47914997573 and 802.1x #47914997581 PASS. XY-C1 #47914997697 was still IN_PROGRESS at last poll before Build/TRX/artifact. No L3 claim for this SHA.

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

- Current main exact SHA `1a8ff39cf44e1ebb401252bf2056e2fc2d428e4d`: ZeroTier lifecycle #47928330947 and Process lifecycle inventory #47928331331 completed SUCCESS. WAN route #47928330927, AI handoff #47928330931, 802.1x #47928330832, MiniUPnP select #47928331120, UDP #47928331086, NFQUEUE #47928331067, HTTPD #47928331091 and the other host siblings completed SUCCESS. XY-C1 #47928331409 remains IN_PROGRESS at Build XY-C1; TRX verification and artifact upload have not completed. No current-main L3 claim.
- AdGuardHome exact production SHA `e591cf8d627a2d9681ca39ee263371ad81f4ec4d`: process identity #47927690205 PASS; config-security #47928109369 PASS after the checker-label correction. XY-C1 #47927196555 SUCCESS; Build, TRX verification and artifact upload all PASS; artifact #16108761373 (12,964,448 bytes). L3 applies to e591 only.
- WAN teardown source SHA `822a448a0ee89b2614fefbae368eb6f7138180e0`: WAN teardown #47686180522 PASS; XY-C1 #47686180396 SUCCESS with Build, TRX verification and artifact upload PASS. L3 applies to 822a only.
- Frozen backup branch remains `72f4f157a084f8184b9597ca5bf334b8080e5807`.


- Exact SHA `296e8531ecc49a7049fbf93e40f5e74c5788d6e6`: AdGuardHome config-security #47928109369 was IN_PROGRESS at last poll. This is a checker/docs-only follow-up to `89e28900`; on 89, AdGuardHome process identity #47927690205 and the other host siblings passed, while config-security #47927690252 failed at the stale test-output marker.
- Exact SHA `89e28900e2aa7c0947bd887071c365e0e6be5436`: XY-C1 #47927690288 was IN_PROGRESS at last poll and includes the AdGuardHome production source change. The current ZeroTier product-source change requires a fresh exact-SHA XY build, TRX verification and artifact upload before L3 can be claimed.


- Exact SHA `89e28900e2aa7c0947bd887071c365e0e6be5436`: AdGuardHome process identity #47927690205 completed SUCCESS; AdGuardHome config-security #47927690252 failed only at the stale expected output label in the source checker. HTTPD #47927690258, MiniUPnP select #47927690284, NFQUEUE #47927690337, UDP #47927690207, 802.1x #47927690218, AI handoff #47927690255 and Process lifecycle inventory #47927690230 completed SUCCESS. XY-C1 #47927690288 was IN_PROGRESS at last poll.
- Exact SHA `e591cf8d627a2d9681ca39ee263371ad81f4ec4d`: the original AdGuardHome test had the malformed `/proc/$/cmdline` fixture and the config checker had an outdated inline-parser assumption; both were repaired on 89. XY-C1 #47927196555 was still IN_PROGRESS at last poll.
- Exact SHA `c2a6877a55fe03d000aec9a56b1d9ca8fa4df4bc`: XY-C1 #47924704917 completed SUCCESS with Build, TRX verification and artifact #16106174778 (12,964,694 bytes). This does not cover e591's AdGuardHome production change.


- Exact SHA `e591cf8d627a2d9681ca39ee263371ad81f4ec4d`: AdGuardHome process identity #47927196405 FAILED because the test symlink target was malformed as `/proc/$/cmdline`; shell syntax passed. AdGuardHome config security #47927196524 passed its lifecycle subtests, then failed the checker because the checker expected the obsolete inline `start_time = $20` parser instead of validating the current `adg_read_process_snapshot()` delegation. Process lifecycle inventory #47927196828, MiniUPnP UDP #47927196597, AI handoff #47927196549, MiniUPnP NFQUEUE #47927198978, 802.1x #47927196570 and MiniUPnP select #47927196266 passed. XY-C1 #47927196555 was IN_PROGRESS at last poll.
- Prior production SHA `c2a6877a55fe03d000aec9a56b1d9ca8fa4df4bc`: XY-C1 #47924704917 subsequently completed SUCCESS, including Build XY-C1, TRX verification and artifact upload (artifact #16106174778, 12,964,694 bytes). This L3 result is for the exact c2 source tree only; e591 contains the additional AdGuardHome production fix and requires its own build/verification.


- Exact SHA `44d791baf029f32f99c66f45b8c55ff8cf54294c`: HTTPD Authentication #47925214513, MiniUPnP select #47925214456, MiniUPnP UDP #47925214465, MiniUPnP NFQUEUE #47925214475, 802.1x #47925214490, workflow size guard #47925214486 and AI handoff #47925214492 all completed SUCCESS. Exact c2 Process fail-closed #47924704545 subsequently completed SUCCESS. XY-C1 #47924704917 remained IN_PROGRESS at last poll: host checks and firmware-input detection passed, Build XY-C1 was still running; TRX/artifact pending. No L3 claim.
- AdGuardHome procfs cmdline fix is committed on the next main SHA; its exact-head workflow is pending. The regression exercises a live procfs pseudo-file reporting zero size and verifies full argv bytes through the test hexdump adapter.


- Exact SHA c2a6877a55fe03d000aec9a56b1d9ca8fa4df4bc: USB modem #47924704895 and Firewall Startup #47924704766 completed SUCCESS; WAN route #47924704476, WAN DHCP #47924704629, AI handoff #47924704550, 802.1x #47924704482 and MiniUPnP select/NFQUEUE also passed. HTTPD Authentication #47924704649 FAILED at the stale banner source locator in the final source-contract heredoc. Process fail-closed #47924704545 and XY-C1 #47924704917 were IN_PROGRESS at checkpoint; no L3 conclusion is available yet.


- Exact SHA `d181a880e9fa08870435a628e3e4147f3f1d22e2`: USB modem #47924312137, Firewall Startup #47924312278 and Process fail-closed #47924312260 failed at `check_modem_wan_start_status.py:2099` because the checker compared spaced tokens after `tight()` had removed whitespace; the normalized usage-prefix assertion had passed. HTTPD #47924312252 still used the prior workflow version and failed its stale FTP NVRAM-read assertion; workflow correction is in `f57d0a1c`. XY-C1 #47924312316 was IN_PROGRESS at last poll; no L3 evidence yet.


- Exact SHA `b7709a70d1684e765313c5c9fe257dcc2cf07ff8`: USB modem #47921422164, Firewall Startup #47921422065 and Process fail-closed #47921422285 failed at the shared `check_modem_wan_start_status.py:2098` assertion because `tight()` removes whitespace but the expected usage prefix retained spaces. XY-C1 #47921422145 stopped in host validation before firmware-input detection, Build, TRX verification or artifact upload; no L3 evidence. HTTPD Authentication #47921422056 separately failed its Samba source-contract assertion (stdin line 40). WAN route #47921421629, WAN DHCP callback #47921421953 and the NVRAM transaction boundary run #47920786984 on parent `926fb886` completed SUCCESS. No local test/build or L3 result is claimed for `b7709a70`.


- Exact SHA `926fb886dd48ff906e5f0095224fbee729f2dfd9`: USB modem #47920786800, Firewall Startup #47920786684, HTTPD Authentication #47920786585 and Process fail-closed #47920786843 all failed at `scripts/check_modem_wan_start_status.py:2098`, the same over-escaped `printf(...\\n...)` assertion. XY-C1 #47920787364 hit the same assertion in the host stage, before firmware-input detection/Build/TRX/artifact. Logs show no production compilation failure in these jobs. VSFTPD configuration publication #47920786892 and Process inventory #47920786635 passed; USB storage hotplug #47920786571 passed; AI handoff #47920787354 passed. NVRAM transaction boundary #47920786984 was IN_PROGRESS at last poll.
- Exact SHA `827a7be052405f11f0fdb99452e635271510021a`: USB modem #47920426947, Firewall Startup #47920427341 and Process fail-closed #47920427003 failed at the same checker assertion. XY-C1 #47920426913 failed in the host regression stage before firmware-input detection/build. The exact job logs identify one shared Python assertion failure; the source-side invalid-argument behavior is independently source-checked by the revised checker on the next SHA.

- Exact SHA `238b7a97ce8217950d1828c1243f15e63943c1fc`: USB modem #47919378669, Firewall Startup #47919378788, WAN route #47919378716, WAN teardown #47919378712, detect_link #47919378770, Process lifecycle #47919378943, NVRAM #47919378971, AI handoff #47919378775, HTTPD #47919378914, PPP options #47919378771, 802.1x #47919378897, AP/router #47919378743 and MiniUPnP select/UDP/NFQUEUE #47919378779/#47919378674/#47919378677 completed SUCCESS. XY-C1 #47919378701 remained at Build at last poll; TRX verification and artifact upload were pending.
- Exact SHA `5925d1647993b2fb354781f0b396e1d5646345fa`: Process inventory/lifecycle #47917569534, 802.1x #47917569294, MiniUPnP UDP #47917569236, AI handoff #47917569342, LLTD #47917569489, MiniUPnP select #47917569333, HTTPD Authentication #47917569219 and MiniUPnP NFQUEUE #47917569351 completed SUCCESS.
- Exact SHA `4baa4bb4874d200d5d3d0e51cc6756fb577f2840`: XY-C1 #47916581247 completed SUCCESS; firmware-input detection, Build XY-C1, TRX verification and artifact upload all PASS. This is L3 evidence for the parent production-source tree; the zerocd C change in the current slice requires new exact-SHA evidence.
- Exact SHA `3097c6a4a5bd6bd5fe116bbc18ba59690ce6f6b7`: USB modem #47916071461, Firewall Startup #47916071524, Process lifecycle #47916071425 and XY-C1 #47916071551 completed SUCCESS. The XY-C1 firmware detector, Build, TRX and artifact upload all PASS.

- Exact SHA `3097c6a4a5bd6bd5fe116bbc18ba59690ce6f6b7`: USB modem #47916071461, Firewall Startup #47916071524, Process lifecycle #47916071425, WAN DHCP callback #47916071470, WAN route #47916071435, AI handoff #47916071465 and XY-C1 #47916071551 were IN_PROGRESS at last poll; 802.1x #47916071358, MiniUPnP select #47916071412, UDP #47916071494 completed SUCCESS. No L3 claim.
- Exact SHA `360892ad090810bacca953381d7f42f128bcba3a`: USB modem #47915440585, Process lifecycle #47915440508 and Firewall Startup #47915440604 FAILED at stale checker assertions, while the related unit tests and firmware inputs preceding those assertions passed. XY-C1 #47915440494 stopped before firmware-input detection/build. Checker synchronization is in `3097c6a4`; rerun state is listed above.

- Exact SHA `360892ad090810bacca953381d7f42f128bcba3a`: USB modem identity run #47915440585 FAILED in `check_modem_module_reload.py` because one old assertion expected the pre-fix NDIS return expression; Firewall Startup #47915440604 FAILED in `check_modem_wan_start_status.py` because its compacted-source token expectations contained no normalized spaces. XY-C1 #47915440494 stopped at an upstream host checker before firmware-input detection/build. The USB workflow's preceding GNU89 modem and checked device-node regression steps passed. Exact-head checker repair required; no L3 claim.
- Exact SHA `45d8efe0eee0376b18f86a7ba95e2b58756f3ae5`: IPv6 service-type #47914997490, Process inventory #47914997696, WAN route #47914997666, WAN DHCP callback #47914997615, AI handoff #47914997652, AP/router checked-consumer #47914997786, MiniUPnP UDP/NFQUEUE/select #47914997772/#47914997717/#47914997573 and 802.1x #47914997581 PASS. HTTPD Authentication #47914997519 and NVRAM transaction audit #47914997959 were IN_PROGRESS; XY-C1 #47914997697 was still in cache setup. No L3 claim.
- Exact SHA `45d8efe0eee0376b18f86a7ba95e2b58756f3ae5`: IPv6 service-type #47914997490, Process inventory #47914997696, WAN route #47914997666, WAN DHCP callback #47914997615, AI handoff #47914997652, AP/router checked-consumer #47914997786, MiniUPnP UDP/NFQUEUE/select #47914997772/#47914997717/#47914997573 and 802.1x #47914997581 PASS. HTTPD Authentication #47914997519 and NVRAM transaction audit #47914997959 were IN_PROGRESS; XY-C1 #47914997697 was still in cache setup with Build/TRX/artifact pending. No L3 claim.
- Exact SHA `eb77f951724449b2ca1e88964e14b2757061e3ab`: ZeroTier lifecycle #47913674285, Process inventory #47913674197, WAN route #47913674748, AI handoff #47913675241, MiniUPnP UDP #47913674214, select #47913674118, NFQUEUE #47913675065, 802.1x #47913674376 and HTTPD authentication #47913675149 completed SUCCESS. XY-C1 #47913674486 was IN_PROGRESS at last inspection; host checks and firmware-input detector passed, Build was running and TRX/artifact were pending.
- Exact SHA `d2203fea0ef5a5fe614e01f3e3d187978de9c02e`: XY-C1 #47911938030 completed SUCCESS with Build, TRX verification and artifact upload all PASS. This is L3 evidence for the d220 tree only, before the later ZeroTier production change.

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
- FRP product-source SHA `d8457e6eee1298a6b1fc78628214395c4cee7c44` has host validation PASS; XY-C1 #47931159829 remained IN_PROGRESS. The current Optware product-source SHA `f33f6407d12add582dee5b6038b0aa1cfce6e658` has XY-C1 #47932680304 IN_PROGRESS; this compatibility follow-up changes the same product source and therefore requires new exact-head firmware verification. L4 physical-router and mounted-filesystem behavior remains NOT VERIFIED.
- This implementation is a path-confinement layer, not a complete filesystem sandbox. Pre-existing multiply-linked regular-file leaves are rejected by managed fd7/fd9 read/write opens, metadata queries, and timestamp opens. Timestamp mutation is applied to the validated open inode, not a re-resolved pathname. Concurrent hardlink creation after descriptor validation, privileged mount changes and privileged filesystem replacement races remain outside this slice.

## Exact first action for the next GPT

1. Inspect exact-head Process lifecycle and Storage hotplug for the staged Optware host-localtime publisher. Require both the rename-failure preservation and injected destination-directory race regressions, plus the source checker, to pass.
2. Inspect the exact-head AI handoff and sibling workflows; the previous `a8d7e48` Process Optware step and AI/HTTPD/802.1x/MiniUPnP sibling checks passed.
3. Require XY-C1 firmware-input detection, Build, TRX verification and artifact upload to pass on the exact production-source SHA containing this host-link change before claiming L3. Continue distinct caller-backed P2 storage/configuration work; hardware L4 remains NOT VERIFIED.

# Cross-session execution mandate

Recover once, then execute. Do not repeat completed audits, do not ask what to do next, and do not stop at planning. On PASS continue; on FAIL investigate and repair; on PENDING continue independent work. Never claim local MIPS/uClibc or physical-router validation without corresponding evidence.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Before context exhaustion, inspect live main and the exact-head Actions for the latest commit, then verify that this handoff still names the correct first action and CI state. If those facts remain accurate, make no documentation edit and no no-op commit; otherwise update the checkpoint in the same atomic commit as useful work where possible. Complete this check before context exhaustion.

This work uses one atomic main commit per logical source/test slice. Before context exhaustion, the next GPT must check the new exact-SHA CI and continue independent fixes while unrelated checks are pending.
