## 2026-12-08 — Repair DHCP source-contract failures; resume LAN classless routes

### Live state and engineering baseline
- Main parent for this checkpoint: `03d07c77c6362af55812ef14a7c3c3ae3417252c`. This commit changes checker contracts and the resumable task record; it does not change firmware source.
- Latest production/test baseline under review: `cbb7998b6ed813772e51cc1fc1732225baf9a2af`.
- Frozen archive `backup/pre-plugin-overhaul-2026-11-14` remains at `72f4f157a084f8184b9597ca5bf334b8080e5807`; untouched. Legacy PR #1 remains closed and unmerged.
- No physical-router test was performed. L4 remains NOT VERIFIED.

### Exact-head CI triage on the source baseline
- WAN DHCP callback #47996167243 (head `cbb7998...`) failed only in `scripts/check_wan_dhcp_dltime_publication.py:136`: a raw whitespace-sensitive comparison did not match the multiline `control_dhcp_routes()` condition. The preceding GNU89 ASan/UBSan DHCP lease and LAN callback regressions passed.
- WAN route status #47996167251 (same exact head) failed only in `scripts/check_dhcp_gateway_unicast.py:79`: the checker had already compacted source whitespace but still expected spaces in the assertion token. Preceding DHCP lease and shared route-ownership C regressions passed.
- These are checker-contract mismatches, not evidence of a production C failure. This commit changes both checkers to compare compacted source consistently; no product source changed.
- XY-C1 run #47996167194 on `cbb7998...` completed successfully through host checks, but the firmware-input detector selected the host-only path: Build XY-C1, TRX verification and artifact upload were SKIPPED. Therefore L3 for this production baseline is NOT VERIFIED. Earlier SHA `72d18d6b59b4583ac82a4f7f7bc81269470bc4b1` passed those target-build/artifact gates in run #47987366209; that result does not validate later source changes.
- Exact-head Actions for the checker repair are PENDING at commit creation; validate WAN DHCP and WAN route runs against the resulting main SHA before treating the checker slice as closed.

### LAN non-default classless-route implementation status
- This feature is already implemented on main; do not re-run it as an unfinished task. Core integration landed in `118f8a2e4637beeb75c18e389b26f127c1171a06` and follow-ups include strict RFC3442 on-link route handling (`d7fdd4f`), on-link default handling (`b452f2f`), and option-249 precedence (`c45ab5a`).
- `udhcpc_lan_bound()` validates and atomically stores the effective option-33/121/249 route tuple; it removes the previous `lanv_` ownership inventory on tuple transition, restores it on pre-commit failure, then invokes `add_dhcp_routes_by_prefix("lanv_", ...)` after publication on every BOUND/RENEW so partial route additions can be retried. Deconfig removes the owner inventory before static LAN restoration.
- RFC3442 option 121 takes precedence over option 249, which falls back to legacy option 33 only when both classless options are absent. Unicast /0 is handled by the dedicated LAN gateway transaction; an on-link /0 remains in the owner manifest. The shared ownership layer covers on-link routes, shared kernel routes and failed-delete retry.
- On checker-repair SHA `c325e4c8cbf78784e1bc462b8e5fea3abe8306ea`, WAN route status #47996995686 PASS and the handoff docs workflow #47996995635 PASS. WAN DHCP callback #47996995644 passed the compiled DHCP policy, LAN deconfig and dltime checker steps, then failed only in the inline `Verify WAN callback applies interface before publishing lease state` source contract: lines 327–328 compared a multiline `control_dhcp_routes()` predicate using raw whitespace-sensitive text. This commit normalizes that contract; no production C change is needed for that failure.
- XY-C1 #47996995577 completed host validation, but Build XY-C1, TRX verification and artifact upload were SKIPPED by the firmware-input detector. Therefore L3 for production baseline `cbb7998...` remains NOT VERIFIED. No physical-router test was performed; L4 remains NOT VERIFIED.

### First actions for the next session
1. Check exact-main push Actions for the IPTV route-order checker correction. On `488cde6d46db5e05fd03bd8e4fca93f66e9fe088`, WAN DHCP callback #47997575192 passed prior DHCP/LAN regressions and earlier source checks, then failed at embedded checker line 583 because it expected option-33 `routes` to be read before RFC3442 option 121. Production code intentionally validates option 121 first, then option 249, then reads legacy option 33; the checker has been corrected to assert this actual order.
2. After the corrected WAN DHCP workflow passes on its exact resulting SHA, continue the distinct caller-backed IPv4 validation audit in an unreviewed WAN/LAN input path. Do not repeat completed LAN classless-route functionality or existing DHCP option parser/precedence coverage.
3. For any confirmed gap, trace callers and side effects, add a focused GNU89 regression and semantic source contract, then inspect exact-SHA Actions and firmware L3. MIPS/firmware L3 and physical-router L4 remain NOT VERIFIED for the current production baseline.

## Current repository state
- Main HEAD at this handoff: `cbb7998b6ed813772e51cc1fc1732225baf9a2af`.
- Recent main commits:
- `cbb7998b6ed8` test(dhcp): exercise option 249 route precedence
- `a5a8f501ba0e` test(dhcp): normalize renew source assertion
- `78fa3906eb32` test(dhcp): align route checkers with option 249 precedence
- `c45ab5aa3a57` fix(dhcp): prefer classless option 249 over legacy routes
- `053f05e4bab1` test(lan): align resolver source assertion formatting
- `697ae17bca1c` test(dhcp): expect route add for on-link default replacement
- `f8925c44751c` test(dhcp): expect direct gateway withdrawal before replacement
- `bd76d7a1f108` test(dhcp): align direct-route transition expectations
- CI status for this exact HEAD: AP/router mode checked-consumer regression: completed/success; NVRAM transaction boundary audit: in_progress; XY-C1 Firmware Validation: completed/success; WAN DHCP callback state stability regression: completed/failure; HTTPD Authentication and Security Regression: completed/success; Process lifecycle inventory - cbb7998b6ed813772e51cc1fc1732225baf9a2af: completed/success; WAN route operation status regression: completed/failure
- Protected backup branch was left untouched. Startup recovery was performed once; do not repeat the repository-wide audit.

### Completed implementation in this session
- Corrected DHCP classless-route precedence to option 121 > Microsoft option 249 > legacy option 33 across LAN, WAN and IPTV BOUND callbacks, WAN/IPTV fast-renew comparisons, and shared route reconciliation.
- Option 249 now suppresses legacy option 33, including malformed stale option-33 data; option 121 remains authoritative when both classless options are present.
- Added/strengthened the C policy regression for option 249 and updated LAN/WAN/HTTPD source-contract checkers.
- Aligned the WAN DHCP dltime checker with the new classless-option-first validation order; normalized compacted-source assertions so whitespace removal does not make the test fail.

### CI history and verification boundaries
- On the first implementation SHA `c45ab5aa3a575f3df8236dde9633aade12f9b599`, the C DHCP policy and LAN callback policy unit tests passed before two checker failures were found: a compact-source whitespace assertion in the LAN gateway checker, and a stale option-33-first order assertion in the WAN dltime checker. Follow-up commits corrected those contracts.
- The option-249 unit regression has been strengthened to derive classless presence from `dhcp_lease_effective_ms_route_list(0, ...)`, rather than passing a hard-coded boolean.
- Do not mark CI green unless the exact current HEAD above has successful Actions conclusions. Firmware CI is not physical router testing; hardware validation remains a separate L4 step.

### First task for the next session
1. Check the Actions runs attached to exact HEAD `cbb7998b6ed813772e51cc1fc1732225baf9a2af`; investigate and repair any failing job before starting another task. A pending run is not a reason to wait—continue independent work.
2. Resume the roadmap item for LAN non-default classless-route installation: inspect the `lanv_` route-owner path, verify non-default RFC3442/option-249 routes are installed and removed idempotently across BOUND/renew/deconfig, and add a focused regression test. Do not assume the older handoff description still matches the current source; confirm the implementation first.
3. Once that slice is tested and atomically committed, update this handoff and the dev log with exact SHA and Actions state.

### Known follow-up
- Revisit the route-checker failure modes only if the current SHA Actions shows a new failure; the previous two failures were test-contract ordering/compaction mismatches, not evidence that the firmware compile failed.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`.
- Latest production source: `2fd940ca6dc1cde943bfd34a0f4ee119108bc7e5` reorders BusyBox DHCP PRL to put option 121 before Router option 3 and legacy option 33, with option 249 immediately after 121. Exact WAN route #47988645985 PASS, including gateway-unicast preflight; WAN DHCP #47988645987 PASS; HTTPD #47988646076 PASS; AI handoff #47988646173 PASS. Exact XY-C1 #47988646028 is IN_PROGRESS at Build XY-C1; TRX/artifact pending. Previous production SHA `72d18d6b59b4583ac82a4f7f7bc81269470bc4b1` had Build/TRX/artifact gates completed PASS in #47987366209. Non-default LAN classless-route installation is not yet implemented; physical-router L4 NOT VERIFIED.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`. Do not modify it. Legacy PR #1 remains closed and unmerged.
- Develop on `main` only. Create every blob and one complete Git tree before one commit; update the ref with `force:false` and an exact `expected_sha`. Concurrent sessions may move main, so refresh before every write.
## 2026-12-08 — Order DHCP classless routes before Router in the PRL

- BusyBox `add_client_options()` previously iterated DHCP option numbers in ascending order. After AP-mode LAN began requesting RFC3442 option 121, Router option 3 still appeared first in the Parameter Request List. RFC 3442 requires option 121 before Router (3) and legacy Static Routes (33).
- The request builder now emits requested option 121 first, option 249 compatibility fallback second, and remaining requested codes in their prior numeric order, skipping 121/249 in the generic loop. `scripts/check_dhcp_gateway_unicast.py` now locks this ordering with a source-level regression.
- Production BusyBox source changed. Exact-head WAN route checker PASS and XY-C1 Build, TRX verification and artifact upload are required on the same SHA. Non-default LAN classless-route installation remains unsupported and is the next lifecycle/route-ownership task; physical-router L4 remains NOT VERIFIED.
## 2026-12-08 — Simplify HTTPD LAN DHCP launcher extraction boundary

- Follow-up review found the first HTTPD checker correction encoded the newline string as a literal backslash+n, which cannot match the actual next-function newline in the C source. The checker now uses the stable next signature marker stop_udhcpc_lan( without newline escaping.
- Production source remains 72d18d6b59b4583ac82a4f7f7bc81269470bc4b1; WAN DHCP #47987366205 and WAN route #47987366368 PASS. Exact XY-C1 #47987366209 is still building. The corrected HTTPD checker awaits a new exact-head run.
## 2026-12-08 — Fix HTTPD inline checker helper for LAN DHCP option requests

- Exact HTTPD run #47987366425 on production SHA `72d18d6b59b4583ac82a4f7f7bc81269470bc4b1` failed only after the DHCP C policy regression passed; its inline Python step raised `NameError: name 'body' is not defined` while extracting `start_udhcpc_lan()`. That standalone step has no `body()` helper.
- Changed the contract to use bounded source slicing up to `stop_udhcpc_lan()`, preserving both required assertions for `-O121` and `-O249`. Checker/docs-only; production source is unchanged.
- WAN DHCP #47987366205, AI handoff #47987366265 and workflow-size guard #47987366285 PASS. WAN route #47987366368 and XY-C1 #47987366209 are still IN_PROGRESS.

## 2026-12-07 — Request classless routes in the AP-mode LAN DHCP client

- BusyBox `dhcp_optflags[]` has `OPTION_REQ` on Router option 3, but not on option 121 (`0x79`) or option 249 (`0xf9`). AP-mode `start_udhcpc_lan()` previously passed neither `-O121` nor `-O249`, so classless gateway precedence in `udhcpc_lan_bound()` was not guaranteed to see either DHCP option.
- The launcher now explicitly requests both classless options. The LAN DHCP checker, DHCP gateway checker, WAN DHCP inline contract and HTTPD inline contract all assert these flags remain present.
- This is production-source change on top of the last firmware-validated SHA `2bbff092b08f0738770ed8df28efe5a2ce5e986d`; exact-head Build/TRX/artifact and focused DHCP Actions must pass before updating the firmware L3 gate. Non-default LAN static-route installation remains outside this narrow change; physical-router L4 is NOT VERIFIED.

## 2026-12-08 — Update DHCP gateway-unicast checker for LAN classless precedence

- `scripts/check_dhcp_gateway_unicast.py` had the last known stale caller expectation: it required direct `dhcp_lease_router_option_parse()` use in `udhcpc_lan_bound()`. The LAN callback now uses `dhcp_lease_gateway_option_select()`, so the checker now binds the callback to option-121/249 presence precedence and verifies selector execution before network mutation.
- The checker-only update preserves existing source validation for Router, legacy option 33 and classless gateway unicast addresses, the route transaction preflight ordering, and the compiled `dhcp_lease_policy.c` regression.
- Exact-head WAN route status Action is pending. Firmware source remains `2bbff092b08f0738770ed8df28efe5a2ce5e986d`; XY-C1 #47985315574 is still in Build, with TRX/artifact pending.

## 2026-12-08 — Refresh HTTPD workflow's DHCP LAN caller contract

- HTTPD security run #47985694374 on checker commit `ecacb5e99630b23ea7fd77b3f8908ffb603e746e` failed its DHCP static source checker with `ValueError: substring not found`, because it still expected `dhcp_lease_router_option_parse()` inside `udhcpc_lan_bound()`. Its standalone C DHCP lease policy regression passed before that step.
- The HTTPD inline contract is updated to match the new shared selector and option-121/249 presence precedence; legacy Router validation tests and the new shared next-hop policy test remain required.
- WAN DHCP callback #47985694463, workflow file-size guard #47985694489 and AI handoff docs #47985694380 PASS on the preceding checker SHA. Production-source XY-C1 #47985315574 remains IN_PROGRESS at Build; TRX/artifact pending.

## 2026-12-08 — Refresh WAN workflow contract for LAN DHCP gateway selector

- Exact production SHA `2bbff092b08f0738770ed8df28efe5a2ce5e986d` WAN DHCP run #47985315593 failed only in its final inline source-contract step because the workflow still required `dhcp_lease_router_option_parse()` and the old Router-only error log. Before this failure, both compiled DHCP policy regressions and `scripts/check_lan_dhcp_deconfig.py` passed; the new LAN source selector contract therefore executed successfully.
- Updated the workflow assertion to verify shared `dhcp_lease_gateway_option_select()` use, absence of the old parser, reads and presence gates for options 121/249, malformed-input rejection before network/NVRAM mutation, and retained Router/unicast gateway regression coverage. No production code changed in this follow-up.
- Exact Process lifecycle #47985315585 PASS; inventory #47985315647 PASS; handoff #47985315588 PASS; manual LAN resolver #47985315810 PASS. Exact XY-C1 #47985315574 is still at Build XY-C1, with TRX/artifact pending.

## 2026-12-08 — Apply classless-route gateway precedence to AP-mode LAN DHCP

- Caller audit confirmed `udhcpc_lan_bound()` was the only remaining production next-hop path bypassing `dhcp_lease_gateway_option_select()`. It directly parsed Router option 3, ignoring authoritative RFC3442 option 121 and Microsoft option 249. Thus a present classless list without a default route could incorrectly preserve/install the Router default.
- The production caller now uses the shared selector: option 121 first; option 249 only if 121 is absent; Router option 3 only if both are absent. Existing LAN route transaction semantics are unchanged, and the selected empty gateway withdraws the prior default route. Non-default static routes are not newly installed by this slice.
- `scripts/check_lan_dhcp_deconfig.py` now enforces this source wiring; `dhcp_lease_policy.c` already exercises 121-over-Router, present-empty/no-default behavior, 249 fallback, and invalid-list rejection. Exact WAN DHCP and XY-C1 Actions are pending for the new production SHA at commit creation.

## 2026-12-08 — Correct DHCP source-contract backslash escaping

- Parent checker SHA: `044033fa9d92d0061e1a24651d8ac7b29cadac6a`. Exact WAN DHCP callback #47984822432 compiled and passed both policy executables (including the DHCP lease input regression), then the Python source contract failed because its expected C literal `'\0'` was parsed as a NUL byte. The corrected checker expects a literal escaped backslash. Product source remains at `00a837255e151162e1f8947ab33d9ced26212bad`; this is checker-only.
- Exact Process lifecycle #47984822226 is still IN_PROGRESS after the detached-worker exec-handshake step. LLTD lifecycle #47984822194 passed.
- XY-C1 #47984822260 is a checker/documentation-only host-only run; Build/TRX/artifact are correctly SKIPPED. The actual production-source build #47984087229 remains IN_PROGRESS at Build XY-C1; TRX/artifact pending.

## 2026-12-08 — Repair stale DHCP and process lifecycle CI contracts

- Parent production/test SHA: `00a837255e151162e1f8947ab33d9ced26212bad`; checker-only paths: `scripts/check_lan_dhcp_deconfig.py` and `scripts/check_process_lifecycle_integration.py`. No product source changed.
- WAN DHCP callback #47984087258 (exact head `00a837...`) passed the compiled DHCP lease policy regression, then exposed a stale matcher that prohibited the intentional `next_gateway[0] = '\0';` reset on invalid Router input. The updated checker requires the reset before returning failure.
- Process lifecycle inventory #47984087337 (same exact head) passed the preceding inventory/runtime steps, then exposed a duplicated stale LLTD restart matcher. Production `restart_lltd_unlocked()` has already checked `lltd_enable`, so it correctly invokes `start_lltd_enabled_unlocked()` rather than re-reading configuration through `start_lltd_unlocked()`; the checker now asserts that call.
- Parent WAN route #47984087233 PASS; AI handoff #47984087294 PASS; HTTPD #47984087195 PASS. The two failing workflow runs are checker-contract-only at their final relevant assertions. New exact-head reruns are pending.
- Exact XY-C1 #47984087229 remains IN_PROGRESS on production SHA `00a837255e151162e1f8947ab33d9ced26212bad`, at Build XY-C1; TRX/artifact are pending. L3 is not yet verified. Physical-router L4 is NOT VERIFIED.

## 2026-12-07 — Reject non-unicast DHCP Router and classless-route gateways

- Parent main: `6009552d022a10b34ad8a96545e48125f814a73d`. DHCP Router option 3, RFC3442 option 121, Microsoft option 249 and legacy option 33 previously accepted canonical loopback, multicast and class-E addresses as next hops. A dedicated predicate now delegates to the shared usable-unicast endpoint policy; the entire Router list is checked, and next-hop tokens in route options 33/121/249 use the gateway predicate without changing destination-prefix rules.
- `dhcp_lease_bound_apply()` rejects an unsafe configured new gateway before deleting the last-known-good route or changing the address. Old-route cleanup remains on its original canonical/nonzero validation so existing state can still be removed. The regression includes an assertion that invalid-gateway rejection makes no callback/route changes.
- Added `scripts/check_dhcp_gateway_unicast.py` to WAN route Actions and XY-C1 watched inputs. New exact-SHA policy/runtime and integration-checker Actions are pending at commit creation; no local compiler was available.
- Parent exact-SHA checks: WAN route #47983676062 PASS (including static MAN gateway checker); Process inventory #47983675933 PASS; watchdog #47983676125 PASS; HTTPD #47983676297 PASS; infosvr #47983676055 PASS; WAN ARP #47983676063 PASS. XY-C1 #47983675842, Process lifecycle #47983676194, NVRAM transaction audit #47983676377 and USB hotplug #47983676306 were still in progress. L3 remains PENDING until Build, TRX verification and artifact upload pass for one exact production SHA. Backup `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`; physical-router L4 remains NOT VERIFIED.

## 2026-12-07 — Guard static MAN WAN route creation against non-unicast gateways

- Parent main: `9617666a35703db6290c3c34a584d9b41bdf6a1b`. `add_man_gateway_routes()` previously allowed any nonzero `inet_aton()`-accepted `man_gate` to drive the gateway host/default routes and optional DNS routes. It now rejects loopback, multicast, class-E, malformed and shorthand/hex aliases using the shared strict IPv4 unicast helper; validation returns `EINVAL` and records the gateway route failure before the first route mutation. Empty/zero values still mean no configured gateway.
- `scripts/check_wan_manual_gateway.py` checks the production function, status propagation and validation-before-route order; it runs in the WAN route status workflow, which now watches the shared policy and checker.
- Manual LAN source commit `9617666a35703db6290c3c34a584d9b41bdf6a1b`: manual-LAN policy #47982444026, watchdog #47982444152, AI handoff #47982444111, workflow-size #47982444181, IPv6 service-type #47982444071, wireless #47982444004, WAN route #47982444041 and DNSMasq #47982444375 passed; Process inventory #47982444058 passed and umbrella #47982444147 was running. XY-C1 #47982444027 was still running (Build/TRX/artifact pending). Exact Actions for this additional MAN WAN guard are pending. Physical-router L4 remains NOT VERIFIED.

## 2026-12-07 — Guard manual LAN route/resolver publication against non-unicast gateways

- Parent main: `2b7251205a2f92271e4c6638045f285089067442`. In `lan_up_manual()`, static `lan_gateway` previously passed through legacy `is_valid_ipv4()`, which accepts `inet_aton` shorthand and does not classify address scope. Thus loopback/multicast/class-E gateways could be passed to the default-route installer and reused as the resolver fallback. The gateway policy preserves empty and `0.0.0.0` no-gateway semantics, but requires strict dotted-quad unicast for any configured next hop; rejection occurs before resolver lock, route mutation or resolver publication. Both route and fallback use one validated boolean.
- GNU89 tests cover empty/zero, RFC1918/link-local, loopback, shorthand/hex aliases, multicast, class-E, global broadcast, malformed trailing data and null outputs. Integration checks require validation before side effects. Exact manual-LAN, XY-C1 and companion Actions are pending at commit creation; no local compiler was available.
- Prior production SHA `3d5aaa882313b228491c2030249321aa2c9dc3ed` contains the HTTPD probe-command guard. Its checker-only descendant `2b7251205a2f92271e4c6638045f285089067442` passed watchdog #47981752640, HTTPD security #47981752561, Process inventory #47981752637, AI handoff #47981752629, workflow-size #47981752768, MiniUPnP NFQUEUE #47981752598, UDP #47981752603, select #47981752569 and 802.1x #47981752581. XY-C1 #47981752557 remained at Build XY-C1 at last poll; exact L3 was not yet verified. Physical-router L4 remains NOT VERIFIED.

## 2026-12-07 — Correct the watchdog workflow's stale probe-launch matcher

- Parent main: `3d5aaa882313b228491c2030249321aa2c9dc3ed`. Exact watchdog signal run #47981499128 passed all GNU89/ASan/UBSan policy steps, including the new HTTPD probe-command safety regression, and passed `scripts/check_watchdog_ntp_lifecycle.py`. It failed only in the workflow's final inline checker because that contract searched for the former one-line `doSystem("wget ...")`; production now stores the return status before checking it.
- The inline checker now locates the captured command result, requires the command-status policy/test and checks that failure cleanup precedes the no-response/dead-server branch. The XY-C1 workflow now watches the HTTPD probe policy test as well as the production header. Exact watchdog and XY-C1 reruns are pending.
- Parent production SHA `3d5aaa882313b228491c2030249321aa2c9dc3ed` is the first source commit for this HTTPD safety slice. HTTPD daemon lifecycle #47981499028 and AI handoff #47981498943 passed; XY-C1 #47981499031 and Process inventory #47981498996 were IN_PROGRESS at last poll. Physical-router L4 remains NOT VERIFIED.

## 2026-12-07 — Guard HTTPD recovery against probe-command execution failures

- Parent main: `b2e36363593d4709f1ef793c7e55992bb2824f5e`; this main commit contains the production/test/checker slice. Paths: `trunk/user/rc/src/watchdog.c`, `watchdog_httpd_probe_policy.h`, `tests/watchdog_httpd_probe_policy.c`, and `scripts/check_watchdog_ntp_lifecycle.py`.
- `httpd_check_v2()` previously discarded the `doSystem()`/POSIX `system()` result. Shell launch/wait failure (`-1`), or reserved shell exit statuses 126/127 for a missing or unexecutable `wget`, left no output file; repeated ENOENT was then treated as evidence that HTTPD was dead. It now exits through private-probe cleanup and skips the restart decision for those inconclusive command states. A normal wget exit status (such as connection refusal/timeout) remains an observation for the established liveness flow.
- Added GNU89 policy cases for system launch/wait failure with/without errno, shell exit 126/127, abnormal signal termination and normal wget failure. The integration checker requires this status gate before opening the result file/declaring HTTPD dead. Exact Actions are pending at commit creation; no local checkout/compiler was available.
- The prior XY-C1 #47980751267, USB modem #47980751180 and Process inventory #47980751513 on `f59e0b77a293e352eb3f9aff11f6012d34b8373f` failed on the stale two-argument APCLI helper matcher. Parent `b2e36363593d4709f1ef793c7e55992bb2824f5e` updates that matcher. Exact XY-C1 #47981146822 and Process inventory #47981146837 were IN_PROGRESS at this checkpoint; USB modem #47981146832, wireless radio-state #47980970035 and AI handoff #47981146912 PASSED. Firmware L3 remains PENDING until a single exact production tree passes Build, TRX and artifact upload. Physical-router L4 remains NOT VERIFIED.

## 2026-12-07 — Reconcile APCLI WAN after both-band DBDC wireless restart

- Parent main: `cdf6621ac60067e94349af7d603c4fa112798cdc`. Production: `trunk/user/rc/src/net_wifi.c`; policy/test: `wireless_restart_policy.h`, `tests/wireless_restart_policy.c`; exact validation: `.github/workflows/wireless-restart-marker.yml`.
- Caller-backed defect: on DBDC boards, `restart_wifi_wl(..., need_reload_conf=1)` and `restart_wifi_rt(..., need_reload_conf=1)` stop and restart both APCLI interfaces. Their trailing `check_apcli_wan()` previously examined only the band that initiated the notification. If MAN/WISP used the peer band's APCLI, that interface had been restarted but `try_wan_reconnect()` was never invoked, leaving the APCLI WAN link unreconciled.
- The recovery decision now snapshots the peer radio's checked target state already used by the restart path and tests whether the configured WISP APCLI belongs to either restarted band. It performs one configuration-consistent check, so MAN/WISP identity mismatch still causes only one full WAN restart. Band-only restarts continue checking only their own radio; a peer reconnect is enabled only for a DBDC config reload and a peer radio that is on.
- Added GNU89 policy cases for primary/peer band selection, disabled peer, no peer restart, unknown WISP identity and invalid primary band. Extended the exact wireless restart workflow to compile/run the policy and assert both DBDC caller paths use the correct checked peer state while preserving error aggregation. Exact wireless restart marker #47980751203 PASSED on `f59e0b7`; after aligning the guest checker, wireless radio-state #47980970035 PASSED on exact `dd64fa14b792de585e66786e4fabbc628e0fdc24`. XY-C1 #47980751267 on f59 failed only in the downstream `scripts/check_modem_wan_start_status.py` source checker, which still matched the former two-argument `check_apcli_wan()` signature; firmware compilation itself reached the final source-contract step. This follow-up updates that second checker. AI handoff #47980751251 previously failed only because our redundant roadmap note exceeded the 131072-byte guard; the note has been removed and the live roadmap is back below the limit. Exact XY-C1 and documentation reruns remain pending. L3 remains pending; physical-router L4 remains NOT VERIFIED.

## 2026-12-07 — DNSMasq ARP rollback ownership and WAN 6rd checker follow-up

- Parent main `cd684dbd60e5a37b37eb417453cb4c62dddd7916`; production fix commit `740aa54f3a93002bbd7ed207e14544e17fbe4dc1`. In `restart_dhcpd_locked()`, the stop-incomplete path previously passed the newly read `current_ethers` snapshot into rollback before `arpbind_apply_ethers_snapshot()` had run. That could clear a matching kernel ARP entry owned by another subsystem. The rollback now passes `NULL`, restoring previous ownership without clearing entries that this transaction never applied.
- `scripts/check_dnsmasq_start_rollback.py` asserts the stop-failure rollback call uses `NULL` and precedes the current ARP apply. Exact DNSMasq lifecycle #47978244725 on 740aa PASSED all staged-file, NVRAM, restart, failed-start rollback, resolver, reload, static-host and cross-process-lock regressions.
- The SIT IPv4 policy/checker update in ancestor `cd684db` had WAN 6rd #47978133104 pass its GNU89/ASan/UBSan compile/runtime cases and SIT identity integration check, but the final static checker failed because it demanded a standalone quoted broadcast token. The test contains `255.255.255.255` as the second relay after a valid address to prove all relay tokens are validated; only the substring assertion was wrong. Corrected the checker to test the contained literal. Exact rerun is pending.
- XY-C1 #47978244782 completed SUCCESS on exact production SHA `740aa54f3a93002bbd7ed207e14544e17fbe4dc1`, including Build XY-C1, TRX verification and artifact upload; L3 is VERIFIED for that source SHA only. The later DBDC APCLI production change invalidates current L3 until a fresh exact build succeeds. Physical-router L4 remains NOT VERIFIED.

## 2026-12-07 — Validate SIT IPv4 tunnel endpoints and route gateways as unicast

- Parent main SHA: `bf78bebd4bbbd4fb31e5caeb3323bf75229e5d9a`. Caller-backed validation gap: `format_ipv4_literal()`, the 6rd relay callback and persisted SIT route-record parser accepted syntactically valid loopback, multicast, limited-broadcast and reserved class-E IPv4 values. The gateway normalizer accepted those nonzero classes; only `0.0.0.0` is intentionally a direct-route sentinel.
- Added `wan_ipv4_endpoint_policy.h` and reused its predicate in SIT local/remote/relay formatting, nonzero gateway normalization and route-record format/parse. It rejects class-zero, loopback, multicast and reserved class-E space, while preserving RFC1918 and link-local unicast. Directed subnet broadcast is netmask-dependent and intentionally not guessed here.
- Extended identity and 6rd relay regressions, retained the `0.0.0.0` gateway sentinel, and wired both source checkers plus workflow path filters to the shared policy. Exact-head Actions pending.
- Previous firmware source f8 had exact XY-C1 #47975681954 PASS (Build 52/52, TRX, artifact). This slice changes firmware production source; its exact XY-C1 PASS is required to re-establish L3. Physical-router L4 NOT VERIFIED.

## 2026-12-07 — Reject invalid IPv6 address classes in SIT and 6rd startup

- Parent main SHA: `c1667e0c2885eca6d066721ad7f7ec59ae7147c8`. Production path: `trunk/user/rc/src/net_wan6.c`; regression: `tests/wan6_address_policy.c`; integration contract and runner: `scripts/check_wan6_sixrd_relay.py`, `.github/workflows/wan6-sixrd-relay-stability.yml`.
- Caller-backed defect: `wan6_up()` preflight and `start_sit_tunnel()` only required a parseable IPv6 prefix for 6IN4/6RD. Unlike native static addresses and IPv6 next hops, they bypassed the existing `wan6_address_is_usable_unicast()` policy, so unspecified, loopback, multicast and IPv4-compatible/mapped forms could reach SIT startup.
- 6RD explicitly ignores suffix/host bits. Both the preflight copy and direct tunnel path now clear those bits first, then reject a canonical prefix that is not usable unicast. 6IN4 validates its actual tunnel address. `wan6_up()` performs the check before `stop_dhcp6c()` so invalid configuration does not stop the previous client; `start_sit_tunnel()` repeats it for direct callers.
- Extended the GNU89 host regression to cover usable 6RD canonical prefixes, multicast, unspecified `/0`, mapped forms and invalid prefix lengths. Added a sanitizer-backed workflow step and source-order contracts for preflight-before-stop and direct startup validation. Exact-head Actions are pending at commit creation.
- Firmware L3 is NOT VERIFIED until the exact XY-C1 Build, TRX verification and artifact upload all pass. Physical-router L4 remains NOT VERIFIED.

## 2026-12-07 — Standardize WAN teardown function extraction

- Parent main SHA: `058e3abf850f658ed516b970dd8a03d9bf5932e2`; follow-up commit `6247f57b2238b346c078f2a46f7180dc0033228a`. Production source was not changed. Path: `scripts/check_process_lifecycle_integration.py`.
- The original Process inventory/lifecycle failure #47973056063 on `0cb77db` was caused by stale direct-call matchers: the checker expected one-line calls while `stop_wan_locked()` stages results in `operation_status`. The marker correction landed on parent `058e3ab`, and exact push run #47973578229 on that SHA PASSED. This closed the original CI failure.
- The follow-up commit `6247f57` replaces both ad hoc function-body splits with the existing `c_function_body()` parser for consistency and resilience if a forward declaration is added later. The current `net_wan.c` contains one `stop_wan_locked(void)` signature occurrence, so the old split already selected the definition; this refactor is not claimed as the cause or necessary fix for #47973056063.
- Targeted source-contract validation against current `net_wan.c` passes and confirms DHCP release < bounded PID-file stop < unrelated WAN-daemon stop; forbidden direct per-PID DHCP signals remain absent.
- Exact Process #47973962810 and HTTPD #47973962784 on `6247f57` were IN_PROGRESS at last poll; AI handoff #47973962841 PASSED. No production-source changes are included.
- XY-C1 #47972383579 on production SHA `d553dcc72580600bfc0dd235cae154089d47f961` completed Build, TRX verification and artifact upload successfully. L3 VERIFIED; physical-router L4 NOT VERIFIED.

## 2026-12-07 — Match WAN DHCP workflow checks to staged teardown calls

- Base main SHA: `bd6f0f776f92e6462f74c5007702b4de5a71db07`; paths: `.github/workflows/wan-dhcp-callback-stability.yml`, `SESSION_HANDOFF.md`, `dev_log.md`.
- After `bd6f0f7` aligned the standalone deconfig source checker, exact WAN DHCP callback #47970208190 passed the DHCP deconfig C/policy tests and `scripts/check_lan_dhcp_deconfig.py`. It then failed in the later inline workflow check at Python line 923: the checker searched for direct one-line DHCP signal/stop calls, while `stop_wan_locked()` stages the return codes in `operation_status` and formats both calls over multiple lines.
- Updated the inline workflow markers to match the explicit `operation_status = ...` calls. The existing strict source-order assertion remains: IPv6 teardown, DHCP release signal, bounded DHCP stop, then unrelated WAN daemon stop. No production source changed; exact-head Actions after this correction are required before marking the workflow green.
- Switch CLI #47969794248 on `db85278` passed. XY-C1 #47970208227 on `bd6f0f7` was still in progress at this checkpoint; firmware L3 remains unverified and physical-router L4 is NOT VERIFIED.

## 2026-12-07 — Align HTTPD workflow DHCP teardown source markers

- Base main SHA: `edd54dc5289f48780bc937fecf6f9a5f870b235b`; paths: `.github/workflows/httpd-security.yml`, `SESSION_HANDOFF.md`, `dev_log.md`.
- Exact HTTPD security #47970457537 on `edd54dc` failed only in the final source-contract step, inline Python line 70. The check expected direct one-line `signal_services_with_pidfiles(...)`, `kill_services_with_pidfiles(...)`, and `kill_services(svcs_wan,...)` expressions. Current `stop_wan_locked()` stages their return values in `operation_status` and formats each call across multiple lines. Aligned the three markers to the actual staged call expressions without weakening the required order assertion.
- WAN DHCP callback #47970457549 on the same SHA PASSED, including its C policy regressions and inline workflow source contract. The earlier XY-C1 run #47970208227 succeeded overall but skipped Build/TRX/artifact because production firmware input did not change, so firmware L3 is still NOT VERIFIED. Physical-router L4 NOT VERIFIED.

## 2026-12-07 — Close DHCP workflow matcher slice and verify current firmware source

- Base main: `c45569ba5444c114c056f86d86c6fb7fc691b4db`; current main still changes only workflow/checker/handoff/log files after the firmware build SHA below.
- Exact WAN DHCP callback #47970457549 on `edd54dc5289f48780bc937fecf6f9a5f870b235b`: SUCCESS.
- Exact HTTPD Authentication/Security #47970728561 on `c45569ba5444c114c056f86d86c6fb7fc691b4db`: SUCCESS. The previous parent #47970457537 failed only at the final source-order matcher because it expected direct one-line stop calls rather than staged `operation_status` calls; the workflow assertions are now aligned.
- Other exact-main checks on `c45569b`: AI handoff #47970728795, workflow size guard #47970728501, MiniUPnP select #47970728560, MiniUPnP UDP #47970728943, MiniUPnP NFQUEUE #47970728707, and 802.1x #47970728951 all SUCCESS.
- Firmware L3 is VERIFIED for the current production-source tree: exact XY-C1 run #47969723488 on `42587e8f485e5a6c6922fe07d805b19fdc3995b1` completed successfully; Build XY-C1, TRX verification and artifact upload steps 45–47 all SUCCESS. A compare from `42587e8` to `c45569b` shows six commits with changes limited to workflows, validation scripts, SESSION_HANDOFF.md and dev_log.md; no production firmware input changed after the successful build.
- L4 physical-router behavior remains NOT VERIFIED; no physical router was booted or tested in this session.

## 2026-12-07 — Fail closed across guest bands on shared isolation errors

- Base main SHA: `507bfff59aa6313bd13a80377faba6b83986c7c7`. Production source: `trunk/user/rc/src/net_wifi.c`; policy/test: `wireless_guest_isolation_policy.h` and `tests/wireless_guest_isolation_policy.c`; validation: `.github/workflows/wireless-radio-state.yml`.
- Caller-backed defect: both `control_guest_wl()` and `control_guest_rt()` rebuild shared guest LAN isolation after a one-band change, but their previous rollback predicate was gated by `guest_on` and only rolled back the current band. A failed shared `isolate_mode`/ebtables/NVRAM policy update could leave the peer guest AP up without verified isolation; disabling one band could fail without rolling back either peer exposure.
- Changed both control paths to use the existing `wireless_guest_restart_fail_closed()` whenever either shared-policy pass fails. That path takes down all board-available guest APs using the RT3352-specific dual-port cleanup and then attempts isolation reconciliation. Ordinary local enable/start failures retain their narrower current-band rollback.
- Added a pure-policy regression that does not distinguish enable from disable and verifies both-band and single-band board masks. Updated the wireless CI source contract to require global rollback after both the initial and post-local-rollback isolation attempts. Exact-head Actions are pending at this checkpoint.
- Firmware production inputs changed in this commit; do not carry forward prior L3 evidence as proof for this new SHA until its exact XY-C1 build, TRX verification and artifact upload all pass. Physical-router L4 remains NOT VERIFIED.

## 2026-12-07 — Finish guest isolation checker contract cleanup

- Parent main: `386034761cb149e498292f9041395564c42c8dad`; production source SHA: `d553dcc72580600bfc0dd235cae154089d47f961`.
- Exact Wireless run #47972870657 on `3860347` passed all GNU89/Werror/ASan/UBSan policy binaries and both updated source-contract groups, then failed at `scripts/check_guest_lan_isolation_status.py:444`: the test inventory still named the removed `test_guest_activation_isolation_failure_requires_rollback` case. Replaced it with `test_shared_guest_isolation_failure_rolls_back_all_guest_bands`.
- That standalone checker had three stale references total: original loop-level contract (line 197), a second main-interface control contract (line 260), and the unit-test name manifest (line 444). All three are now aligned with the new shared/global rollback policy. The exact Process inventory/lifecycle Action #47972870661 on `3860347` was running when this checkpoint was recorded.
- XY-C1 #47972383579 remains tied to production source `d553dcc`; confirm Build XY-C1, TRX and artifact upload before claiming L3. Physical-router L4 remains NOT VERIFIED.

## 2026-12-07 — Align shared process-lifecycle checker with staged WAN DHCP teardown

- Parent main: `0cb77db43e94e7404905a6f0bafb23458e9570ac`; production WAN teardown implementation predates this slice and is already on main.
- Exact Process inventory/lifecycle run #47973056063 on `0cb77db` passed the guest-isolation standalone checker after all three stale wireless references were corrected. It later failed in `scripts/check_process_lifecycle_integration.py:1489`: this cross-subsystem checker still searched for direct one-line DHCP signal/stop calls in `stop_wan_locked()`, while the existing source stores results in `operation_status` and uses multiline arguments.
- Updated the integration contract to match the staged call sites while preserving identity-bound udhcpc signaling, no per-PID direct signal calls, and DHCP release < bounded PID-file stop < unrelated WAN daemon stop ordering. Exact Process inventory rerun is pending.
- Wireless radio regression #47973055969 on `0cb77db`: PASS. XY-C1 #47972383579 remains in progress on production-source `d553dcc`; L3 cannot be marked until Build XY-C1, TRX verification and artifact upload complete. Physical-router L4 NOT VERIFIED.

## 2026-12-07 — Fail closed on stale guest VIF when main AP is down

- Parent main SHA: `353db603644c3a0506c19318275cba1ba08cc212`; production: `trunk/user/rc/src/net_wifi.c` and `wireless_guest_isolation_policy.h`; regression: `tests/wireless_guest_isolation_policy.c`; checkers: `scripts/check_guest_lan_isolation_status.py` and `.github/workflows/wireless-radio-state.yml`.
- Caller-backed defect: `control_guest_wl()` and `control_guest_rt()` returned success immediately when the main AP link was down, before probing the guest VIF. During partial radio shutdown or driver state divergence, a stale guest VIF could remain up/bridged with no down/detach/verify cleanup.
- Both functions now probe the guest VIF before the main-down no-op. A known-live guest VIF records `-ENETDOWN` and enters the existing current-band rollback; an unknown guest VIF state enters the unknown-state rollback. A confirmed-down guest VIF still preserves the prior no-op when the main AP is down. Shared isolation failures continue to escalate to all-band rollback.
- Added GNU89 policy cases for main-down/guest-down, main-down/guest-up, unknown guest state and main-up. Updated standalone and inline source contracts to enforce probe-before-gate ordering. Exact Wireless/Process and XY-C1 runs are pending; production input changed, so L3 is not yet verified. Physical-router L4 remains NOT VERIFIED.

## Active task

### Completed source slices and their exact validation

1. **PID 1 required boot symlink publication.** `dev_init.sh` now validates absolute target parents component-by-component and rejects symlink/non-directory parents, stages a symlink in a private sibling directory, uses BusyBox `mv -fT` to replace only the destination leaf, and verifies the published inode against the staged symlink. Replaced the nine other raw required `ln -sf` boot aliases with the same checked helper. Caller regression covers hard-link alias preservation, old symlink referent preservation, directory and symlink-parent rejection, injected rename failure, and a directory appearing at the publication boundary.
   - Source implementation: `a24c0a9adcd7e08d4f1a483e0adb80ef8c76f3a8`; the rename fault-injection seam and corrected test/checker are included in descendant `a8bb63330aba4911e602fbf3a183c49e1c6a2665`.
   - Exact PID 1 mdev security regression #47948185116: SUCCESS on `a8bb63330aba4911e602fbf3a183c49e1c6a2665`.
   - HTTPD Authentication/Security #47948185209: SUCCESS on the same SHA.
   - Earlier MDEV test runs exposed a test-only fault-injection issue (PATH lookup did not replace the shell's cached/selected `mv`). The final test injects at `required_symlink_move()`; exact-head MDEV run above passed.

2. **Entware bootstrap temporary-directory uniqueness.** Fixed `optware_bootstrap_create_stage_dir()`: candidate paths used a literal `.$.` component instead of the shell PID, so concurrent callers shared one bounded set of sixteen names. It now uses `${ob_stage_prefix}.stage.$$.<attempt>`; exclusive `mkdir`, mode 0700, bounded attempts and restricted cleanup remain intact.
   - Production fix: `f7144ebc70a45bd3da461494f473b5eddc185d68`.
   - Regression/static-contract PID quoting correction: `b834d9cbab68aed6ffff8766cb305054f4f5afca`.
   - Added firmware BusyBox 1.24.2 ash coverage for both bootstrap helper and full regression, using a host-created private test root because target BusyBox intentionally has no `mktemp`: `8328f8a5c234a4c4da9bea37281ede54ae34821f`.
   - Process inventory/lifecycle regression #47949141859: SUCCESS on `b834d9cbab68aed6ffff8766cb305054f4f5afca`.
   - Process inventory/lifecycle regression #47949898175: SUCCESS on `8328f8a5c234a4c4da9bea37281ede54ae34821f`; its Optware regression/static-check step passed.
   - USB storage hotplug #47949897754: SUCCESS on `8328f8a5c234a4c4da9bea37281ede54ae34821f`; importantly, the step “Build firmware BusyBox 1.24.2 and run Optware lifecycle regressions under ash” passed, including the new Entware bootstrap shell test.
   - XY-C1 firmware #47949023851: SUCCESS on the production-source SHA `f7144ebc70a45bd3da461494f473b5eddc185d68`. The exact run's Build XY-C1, TRX verification and artifact upload all passed. This provides L3 firmware evidence for the Entware production-source fix.
   - XY-C1 #47949898410 on `8328f8a5c234a4c4da9bea37281ede54ae34821f` also completed successfully, but Build/TRX/artifact were correctly skipped because that later commit changed validation/test/workflow files, not production firmware inputs. Do not mistake this host-only run for a second firmware build.

3. **Handoff contract follow-up.** AI handoff documentation workflow #47949897557 failed on `8328f8a5c234a4c4da9bea37281ede54ae34821f` because the live handoff text no longer contained the required `Mandatory handoff checkpoint` heading and exact sentence `The checkpoint is mandatory; a document edit is conditional.`. The failure is documentation-contract-only, not a source/test regression. This update restores the required wording and required section headings. The exact-SHA rerun triggered by this commit is still pending; do not claim it passes until checked.

Other exact-SHA checks on `8328f8a5c234a4c4da9bea37281ede54ae34821f`: workflow file-size guard #47949898434, MiniUPnP NFQUEUE #47949898476, 802.1x #47949898207, MiniUPnP UDP #47949897593, MiniUPnP select #47949897881, HTTPD #47949898312, storage workflow syntax #47949897824, and process inventory #47949898408 all completed SUCCESS.

4. **USB modeswitch command-line message bounds.** The `-M`, `-2` and `-3` options previously used `strncpy(..., LINE_DIM)` into 1024-byte arrays, leaving no terminator when an argument was 1024 bytes or longer. They now share a capacity-aware copy that rejects overflow without modifying the destination; parse failure exits before USB-device operations. The embedded `-f` configuration allocation is also checked for `malloc` failure.
   - Production/source/test/CI slice: `bab63ed4eee5d06f552f7e17f302a6eccd6cee1f`.
   - Standalone GNU89 ASan/UBSan boundary regression passed locally: empty, 1023-byte accepted/NUL-terminated, 1024-byte rejected with unchanged destination/guards, small-buffer limits, and invalid pointers.
   - Exact-head USB modeswitch run #47952057676 FAILED in the workflow compile command because the YAML emitted two trailing backslashes per continuation line; ld reported `cannot find \\`. The regression C step did not execute in Actions, and its static checker was skipped. The checker also had an escaped-newline block parser defect found during review. This correction fixes both harness issues; no product-source regression is indicated by that run.
   - On the same source SHA, AI handoff #47952057729, workflow-size guard #47952057672, HTTPD #47952057717 and Process inventory #47952057866 passed. NVRAM audit #47952057853 was still in progress at the last poll.

#### Concurrent P2 slice — BusyBox tar extraction parent-directory race

- Production fix: `d3dc0f34807b898d3a72f677d1e29731a244aea3` replaced path-check-then-use archive extraction with component-by-component `openat(O_DIRECTORY|O_NOFOLLOW)` and descriptor-relative member creation, unlink, hardlink and metadata operations. Both the member parent and hardlink-source parent are pinned before touching entries.
- Follow-ups: `8c2dc325c56931ded263c2e819eac3db9178c686` aligned the tar source checker; `0847e38a51b15fae4dace6fd01e7148ae04583af` fixed race-test compile warnings. Exact tar regression #47953250629 and AI docs #47953250747 passed on `0847e38`.
- MTD restore guard `527c8da744cd5c40805210bfc5099854606b246b` and HTTPD workflow gate `547278c6f8d3a3a195c461872ba5cf9d941e4475` require the descriptor-pinned API; exact MTD #47953667500 and HTTPD #47954040301 both passed.
- On `0847e38`, USB storage #47953250724 and NVRAM transaction #47953250699 also passed. No MIPS/uClibc firmware build or physical-router L4 validation has been completed for the new tar extraction implementation.
### Previously completed privileged filesystem slices — do not repeat

- OpenVPN CSR identity fencing: `8bc66e5ee55242374ed3ca007f79caf5c7a5c36c`.
- OpenVPN staged TLS Auth/TLS-Crypt v2 key publication: `d93193f9f4d77175233f36ac01748b3b69b1b132`.
- ZeroTier uploaded planet leaf identity fencing: `1eb772b3277e23868708174f9e5816dcc6287833`.
- ZeroTier same-inode upload mutation detection and MD5 checksum contract: `1c6fff91e663dcb29811a0cf1cdc645c8f653194`, followed by checksum-contract scope corrections `e5d761fe26e7fb7c38ebe26749dfd5c579365b90` and `97afba6672a34eab2b20935a1a34c6d8f097cea7`.
- NFS recovery-table alias-safe reset: `7ee4dfc75a0c9850df8aa5c63393255f16247a70`.
- NFS exports override self-reference path-chain guard was completed in concurrent commit `1ab93cfb8079ee5afc17a3160ceb3459d2062853`; do not duplicate it.
- FRP watchdog/crontab target-only publication and hard-link winner rejection: `6a3c45e9ae765d56f1f89821e48b46a001f9b367`.
- Paired-config and Samba/FTP/Firefly/MiniDLNA configuration transaction primitives are already hardened. Revisit only for a distinct reproducible defect.

### Additional completed source slices in this continuation

5. **ZeroTier procfs cmdline semantics.** `1a8ff39cf44e1ebb401252bf2056e2fc2d428e4d` removed the invalid non-empty-file precondition for readable `/proc/PID/cmdline`; exact bytewise argv checks remain, while empty/all-NUL snapshots stay UNKNOWN. Live procfs regression, lifecycle #47928330947 and WAN/Process siblings passed; exact XY-C1 #47928331409 also passed.
6. **AdGuardHome procfs and DNS resolver checks.** The procfs fix accepts readable zero-size cmdline streams and keeps byte-exact NUL-delimited argv identity. Fixture/checker repairs culminated in `296e8531ecc49a7049fbf93e40f5e74c5788d6e6`; process identity #47927690205 and config security #47928109369 passed.
7. **Samba and Optware.** Samba preserves the primary operation errno across lock cleanup; exact Samba #47956731475 passed the GNU89/Werror transaction test and source-order gate. Optware profile and `authorized_keys` defaults use the checked no-overwrite publisher; keys are mode 0600. Process #47956529559 and USB storage #47956780471 passed after stale caller-graph assertions were aligned.
9. **DHCPv6 detached-daemon startup readiness.** Production commit `fed9ca408edae62aa60c668694d2e03575e739a6` verifies a daemonized `dhcp6c` child after launcher success, performs bounded readiness probes, advances callback generation before rollback, and keeps ownership truthfully reported unless absence is confirmed. The dedicated policy has GNU89/ASan/UBSan cases for delayed/absent/unknown child states and rollback. Exact WAN DHCP run #47960026169 on main `5165f36c338f860615403a798153c4aff7906d03` passed all steps, including the corrected nested-readiness source contract. The DHCPv6 production build has separate XY-C1 #47720266545 PASS on `fed9ca4`.

8. **NFS operation errno preservation.** Source commit `954c35bfd51099067c8f4f97dd43e7aa0d3a6e8d` normalizes missing errno to EIO, captures the first failure before diagnostics and restores it after `file_unlock()` in stop/start/reload/restart wrappers. Inner start/reload helpers preserve export-generation and daemon-command errors across logging. Regression assertions are in `storage_nfs_export_policy.c`; exact NFS #47958536799, HTTPD #47958934769 and USB storage #47958934980 passed. Exact XY-C1 #47958256580 passed Build, TRX verification and artifact upload for the same NFS source SHA; L3 is VERIFIED.
10. **AliDDNS keeper malformed-cmdline PID-generation validation.** Production commit `28338e5b2a183472e70513b6809c773ed7d69ad6` revalidates procfs UID and start-time after malformed/empty argv sampling before classifying a keeper as a non-match. Process inventory #47961420627, Process lifecycle #47961420590, HTTPD #47961420567 and exact XY-C1 #47961420683 passed. Branch-semantic checker commit `bf78bebd4bbbd4fb31e5caeb3323bf75229e5d9a` is validated by exact AliDDNS #47976819697 and AI handoff #47976819812 PASS, with HTTPD #47976819960 and MiniUPnP/802.1x regressions also passing.
## Verification boundary

- L1: source review completed for PID 1 symlink publication, Entware staging, USB modeswitch bounds, BusyBox tar descriptor-pinned extraction, ZeroTier procfs identity, AdGuardHome resolver/procfs checks, Samba transaction errno preservation, Optware default-file publication and NFS stop/inventory first-error preservation.
- L2: exact-head Actions passed for PID 1 MDEV (#47948185116), ZeroTier lifecycle (#47928330947), AdGuardHome config security (#47928109369), USB modeswitch arguments (#47952606878), BusyBox tar extraction (#47953250629), MTD storage (#47953667500), HTTPD security (#47958934769), Samba durability (#47956731475), Process lifecycle (#47956529559), USB storage (#47958934980), NFS export startup (#47958536799), AI handoff (#47958934968), storage syntax (#47958935118), file-size guard (#47958934858), MiniUPnP UDP/NFQUEUE/select and 802.1x on exact main `3da4c75`. WAN DHCP callback #47960026169 on `5165f36` passed all tests. AliDDNS source #47961420652 passed runtime/HMAC regressions but failed one obsolete source assertion; Process inventory #47961420627, Process lifecycle #47961420590 and HTTPD #47961420567 passed. Checker correction is committed here; checker rerun #47976444502 passed runtime tests but exposed a wildcard-branch selector error; this commit corrects the selector. AI docs #47976444539 failed only the roadmap byte-size guard; the duplicate top roadmap note is removed here. Exact c45569b main regressions also all PASS: HTTPD #47970728561, AI handoff #47970728795, file-size guard #47970728501, MiniUPnP select #47970728560, UDP #47970728943, NFQUEUE #47970728707, and 802.1x #47970728951. WAN DHCP callback #47970457549 on edd54dc PASS. DNSMasq lifecycle #47978244725 on exact `740aa54f3a93002bbd7ed207e14544e17fbe4dc1` PASSED all steps. Exact WAN6 #47978599217, AI handoff #47978599259, MiniUPnP UDP #47978599212, NFQUEUE #47978599219, HTTPD #47978599227, MiniUPnP select #47978599350 and 802.1x #47978599273 all PASSED on `cdf6621ac60067e94349af7d603c4fa112798cdc`. Wireless restart marker #47980751203 PASSED on exact `f59e0b77a293e352eb3f9aff11f6012d34b8373f`; wireless radio-state #47980970035 PASSED on exact `dd64fa14b792de585e66786e4fabbc628e0fdc24`. The first XY-C1 attempt #47980751267 failed only on the stale second signature matcher in `check_modem_wan_start_status.py`; this commit updates it. The roadmap byte guard is back under its limit after removal of the redundant note.
- L3: VERIFIED for prior production-source SHA `740aa54f3a93002bbd7ed207e14544e17fbe4dc1`: XY-C1 #47978244782 completed Build XY-C1, TRX verification and artifact upload successfully. Current production-source tip `f59e0b77a293e352eb3f9aff11f6012d34b8373f` changes `net_wifi.c`; XY-C1 #47980751267 is running, and L3 is PENDING until its exact-head Build, TRX verification and artifact upload all pass. Physical-router L4 remains NOT VERIFIED.
- L4: physical-router behavior is NOT VERIFIED. No physical device was booted or tested in this continuation.

## Exact first action for the next GPT

1. Inspect XY-C1 run #47988646028 on exact production SHA `2fd940ca6dc1cde943bfd34a0f4ee119108bc7e5`; Build XY-C1, TRX verification and artifact upload must all complete PASS on this same SHA before marking this firmware revision L3-verified. The other exact-head checks already PASS: WAN route #47988645985, WAN DHCP #47988645987, HTTPD #47988646076 and AI handoff #47988646173.
2. Once firmware validation closes, implement full RFC 3442 classless-route support for the AP-mode LAN DHCP client: install non-default routes and reconcile them safely on renew/deconfig using the existing shared route-ownership manifest. Current change only requests options 121/249 and uses their default gateway; do not claim complete RFC 3442 support yet.
3. Preserve route sharing across WAN/IPTV/LAN owners, test failed add/delete and retry behavior, keep the frozen backup untouched, and leave physical-router L4 NOT VERIFIED until actually tested.
# Cross-session execution mandate

This repository is one continuous development effort across ChatGPT conversations. Recover the startup protocol and current main/backup state once per session, read this handoff, then execute rather than repeatedly auditing completed work. Use one atomic main commit per logical source/test slice: create every blob, one complete tree and one commit, then use a non-forced compare-and-swap ref update with the exact expected parent SHA. Never modify the frozen backup or force-push. A PENDING Action is not a stop condition for independent tasks. Before context exhaustion, finish the current safe slice, publish it atomically, and leave an accurate handoff for the next GPT. Do not ask the user what to do next.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.

Every session MUST inspect the live repository state, frozen backup and exact-head Actions before ending. Record a material change when the next task, exact-SHA evidence, validation boundary or CI state changes. If all checkpoint facts and the first action remain accurate, explicitly leave this file untouched and do not create a no-op commit.
