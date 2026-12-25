## 2026-12-25 — Compare ASUS DDNS suffix using DNS case rules

- The ASUS managed-suffix check used byte-sensitive `memcmp`, while DNS hostnames are case-insensitive. Valid mixed/uppercase names could be rejected even though the general hostname policy accepts them. Added a bounded ASCII-only case fold for the suffix and regression cases with uppercase/mixed-case names, retaining the exact suffix boundary and existing root-dot handling.

## 2026-12-25 — Correct the 254-octet unrooted DNS fixture

- The exact-head DDNS regression exposed a fixture arithmetic error: the unrooted test omitted the separator between its final two labels, so its generated length was 251 instead of the asserted 254. Added the missing dot; the test now actually exercises the intended over-limit hostname. Production validator unchanged.

## 2026-12-25 — Enforce DNS presentation length with and without the root dot

- Boundary review found the DDNS hostname validator allowed 254 characters even without a terminal root dot. DNS presentation allows at most 253 text characters without the dot, while 254 is valid only when the final character is the root dot.
- Split the length bound by presentation form and added a sanitizer-backed pair of boundary tests: a 254-character rooted name remains valid; an unrooted 254-character name is rejected. The OpenVPN source checker now pins both bounds.

## 2026-12-25 — Fix OpenVPN hostname checker source binding

- Exact SHA `fd57bd9dfb555a63dde7c84d4a5f2f535ec868da` OpenVPN run `51744254404` compiled and passed all seven sanitizer-backed policy tests, including the 254-character root-dot fixture, but its source-contract step raised `NameError`: the new assertion referenced `vpn_openvpn` while the checker already names that file's content `source`.
- Corrected the assertion to inspect the existing `source` binding. No firmware code or test fixture changed in this follow-up. Exact-head Actions will confirm the checker correction.

## 2026-12-25 — Account for earlier output-pointer rejection in MTK port contract

- Tightened the new integration check so `phy_status_port_bytes()` may reject null output pointers before the newly added port guard, while still requiring the unsupported-port rejection to occur before its hardware ioctl. This preserves the implementation's early argument validation rather than weakening it.

## 2026-12-25 — Guard MTK switch status and link-control API port IDs

- A follow-up backend parity audit found that the MTK low-level per-port APIs still forwarded arbitrary port IDs to the switch ioctl, while the RTL8367 equivalents rejected unsupported IDs. The guarded CLI did not cover internal callers of `phy_status_port_link()`, `phy_status_port_speed()`, `phy_set_link_port()`, or `phy_status_port_bytes()`.
- Reused the MTK backend's explicit UAPI-port whitelist in all four public per-port wrappers, returning `-EINVAL` before issuing the ioctl. Negative signed IDs become unsupported when converted to the unsigned lookup key; the existing policy unit test includes the `UINT_MAX` rejection case.
- Added a source-integration regression to the switch workflow to ensure all four wrappers guard before ioctl. The existing ASan/UBSan policy test exercises whitelist membership. Exact-head Actions must confirm the change.

## 2026-12-25 — Accept maximum-length fully-qualified OpenVPN hostnames

- Review of the new final OpenVPN endpoint guard found an edge-case incompatibility in `openvpn_safe_remote_host()`: it rejected any text length above 253 before removing a terminal DNS root dot. A valid 253-character DNS name written with its trailing dot is 254 characters and was therefore rejected even though the DDNS policy accepts it.
- Moved the 253-character bound after root-dot normalization. Added a sanitizer-backed 254-character fully-qualified hostname regression and a source-order assertion so the limit remains applied to the DNS name rather than its presentation dot.
- Exact-head Actions are required to validate this fix; no firmware build or router test is claimed here.

## 2026-12-25 — Align VPN server lifecycle source check with checked WAN endpoint reads

- The exact SHA `0877c661708505e166e07ac74c64e5ba313a4cb2` VPN server lifecycle run `51743835525` passed its sanitizer-backed C regressions but failed the static source checker because it still expected the retired `get_wan_unit_value()` call and direct-pointer validation.
- The current exporter uses `get_wan_unit_value_copy_status()`, validates the copied IPv4 literal, aborts on read errors, and only considers IPv4 after a clean IPv6 miss. Updated the checker to assert this checked-copy sequence and the final `openvpn_safe_remote_host()` guard before emitting the `remote` directive. No production behavior changed.
- The same source-checker failure must be considered resolved only when the workflow passes on this exact follow-up SHA.

## 2026-12-24 — Correct C escape sequences in hostname injection regression

- Reviewed the newly added DDNS hostname injection test source and found its generated C literals had one excess backslash: the supposed newline case tested a literal backslash-plus-`n`, and the empty-result assertion used a multi-character constant instead of `'\\0'`. Corrected the C escape sequences so the test passes an actual newline at runtime and compares the real NUL terminator. Added a comment-marker case as well.
- The hostname validator implementation itself is unchanged. Exact-head Actions will compile this corrected regression under `-Werror`.

## 2026-12-24 — Reject unsafe DDNS names before OpenVPN remote directive export

- Review of the new caller-owned endpoint showed a separate output-validation gap: a DDNS hostname containing a newline or other configuration syntax was copied verbatim into `fprintf(fp, "remote %s %d\\n", ...)`. This could turn NVRAM-controlled text into additional OpenVPN client directives in an exported profile.
- Added a bounded ASCII DNS-name validator (label length, label characters, hyphen placement, at least two labels, optional trailing root dot and total length) and applied it to primary and secondary DDNS host selection. This rejects whitespace/control characters, semicolons, quotes, backslashes, empty labels and overlong labels before the value reaches the OpenVPN config writer.
- Added sanitizer-backed regression cases for newline/directive injection, whitespace, separators and malformed DNS labels; retained valid ASCII/punycode names and fully-qualified trailing-dot names. Exact-head Actions are pending.

## 2026-12-24 — Make DDNS provider resolution order explicit

- Exact SHA `1327dca81f214a405647acc4aeeb3585c69bf4e0` OpenVPN regression run `51742251802` again passed all sanitizer-backed policy tests and the base OpenVPN checker, but the DDNS source contract still encoded the wrong textual order: it expected the `get_inadyn_system()` calls before `ddns_fqdn_select_status()`, although both were arguments inside that call. C does not guarantee argument evaluation order.
- Moved primary/secondary provider alias resolution into explicit local assignments after the NVRAM snapshot and before the pure selector call. Updated the static contract to enforce that sequence rather than relying on argument text order. This also makes the runtime evaluation order clear.

## 2026-12-24 — Correct escaped function-signature delimiter in DDNS checker

- A follow-up review of `50678ece1213d086ffa581b7b097f203ac17c785` found that the checker source encoded the function-signature delimiter as a literal backslash-plus-`n`, not Python's newline escape. Corrected the string literal so it locates the actual two-line C signature. This is a checker-only repair; the source and sanitizer-backed C policy test are unchanged.
- The previous failure remains documented against its exact SHA; exact-head Actions validation is pending.

## 2026-12-24 — Fix DDNS resolver source-check extraction

- Exact SHA `3d11923190e726364f9c4dfd9a2576a893a13cda` OpenVPN regression run `51741952437` / job `159954679106` passed all six sanitizer-backed C policy tests, including the new DDNS FQDN test, and passed the existing OpenVPN source contract. The added DDNS source checker then failed because its generic `body()` helper mistakes the `fields[] = {` array initializer (declared before the function's first statement) for the function's opening brace, so it never examined the actual resolver calls.
- Changed the checker to slice the resolver from its signature to the following compatibility-wrapper comment. This preserves ordering checks over the complete function, including its array declaration and snapshot/selection calls. No firmware source changed in this follow-up.

## 2026-12-24 — Tighten DDNS resolver invalid-input tests and workflow filters

- Reviewed the first OpenVPN endpoint patch before treating it as validated. The new host policy now clears a valid destination before rejecting a malformed input tuple; its regression explicitly verifies the distinction between a writable buffer with invalid inputs and a zero-length output.
- Corrected two static-checker expressions to compare the whitespace-compacted C call sites exactly. Also normalized the OpenVPN workflow push and pull-request path filters so each new DDNS source/test path appears exactly once in each block; the initial insertion had duplicated push entries and missed the pull-request block.
- No firmware behavior changed in this follow-up. Exact-head validation is pending.

## 2026-12-24 — Snapshot and own the OpenVPN exported DDNS endpoint

- `get_ddns_fqdn()` returned a pointer into the shared NVRAM cache. The OpenVPN client-profile exporter kept that pointer while opening/writing the staged configuration and running helpers that may read other NVRAM values; the hostname could therefore be overwritten before the `remote` directive was emitted. The same export path also used the unchecked `get_wan_unit_value()` cache pointer for its IPv4 fallback.
- Added a checked DDNS endpoint API that copies enable/provider/hostname fields under one NVRAM transaction, resolves the legacy provider precedence in a bounded pure policy helper, and returns a caller-owned string. The compatibility API now uses stable static storage. OpenVPN export aborts on DDNS or WAN address read failures and uses checked copied WAN IPv4 values.
- Added unit coverage for provider precedence, ASUS suffix rules, IPv6-tunnel exclusions, disabled/missing settings, ownership after source mutation, invalid inputs and overflow. The OpenVPN workflow now compiles the policy test with ASan/UBSan and verifies the snapshot/copy call path. Target firmware build remains separate from host policy validation.

## 2026-12-24 — Align firewall builder contract with IPv6 snapshot helper

- Exact SHA `b9817a9e9702e9bdf824c269b314fb5c14cea93f` Firewall Startup Stability run `51740092197` / job `159948737602` passed its earlier compiled policy and NVRAM tests, then the later generic source check raised `ValueError: substring not found`. The checker still treated `ip6t_filter_default(void)` as a rule-file builder, but it is now the compatibility wrapper that checked-reads NVRAM and delegates; the actual writer is `ip6t_filter_default_with_snapshot(int)`.
- Updated the generic check to validate both IPv4/IPv6 snapshot-taking writers for boolean validation before file creation, leaving normal checked-read requirements on the other builders. This changes only the test contract.

## 2026-12-24 — Keep HTTPD security workflow inside file-size budget

- Exact SHA `22e9ef9b3ce364cea867b588802d8aa89c97662f` workflow-size run `51739997082` / job `159948438969` detected `.github/workflows/httpd-security.yml` at 486,456 bytes, 56 bytes above its 486,400-byte budget. Compressed the newly-added IPv6 snapshot/wrapper source check without changing its assertions, leaving room below the enforced limit.
- This was a workflow-size guard failure, not a firmware or test failure. The compacted workflow will be rechecked on its new SHA.

## 2026-12-24 — Normalize whitespace in firewall default-policy source check

- Exact SHA `2c7e4509d4bfa7e238fcd96c264ba313b9de30ba` Firewall Startup Stability run `51739765592` / job `159947720940` passed all compiled firewall regressions through the checked NVRAM test (step 9), then failed the source check at Python line 241. IPv6 intentionally retains a legacy extra space before `"ACCEPT"` in the FORWARD default-policy `fprintf`; the new exact-string assertion rejected equivalent C output.
- Normalize whitespace in each extracted IPv4/IPv6 filter body before checking INPUT/FORWARD DROP-vs-ACCEPT expressions. Production behavior is unchanged; rerun is pending.

## 2026-12-24 — Preserve YAML/Python indentation in HTTPD workflow contract

- Reviewed the `46f4c59e09f9223f2c12b8ba7f4f96837f7236bb` diff immediately after creating the HTTPD firewall-source-check update and caught that the inserted multiline Python block was under-indented in the YAML `run: |` section. Corrected every inserted line to the block's established ten/fourteen-space indentation before treating that workflow revision as validated.
- No production files changed. The corrected workflow is committed separately so its exact SHA can be checked by Actions.

## 2026-12-24 — Update HTTPD security workflow for shared IPv6 boot snapshot

- Exact SHA `40b8c9b704a314702712394b8a94c9b05d7f7006` HTTPD Authentication/Security run `51739598035` / job `159947172371` failed only in its firewall source-contract assertions. It still required `init_router()` to call the old NVRAM-reading `ip6t_filter_default()`, and searched that wrapper for the implementation's `return result;`; the implementation now correctly lives in `ip6t_filter_default_with_snapshot()` while the public wrapper retains the checked NVRAM read.
- Updated the workflow to verify the snapshot helper body, public wrapper delegation, and the boot call using the shared checked snapshot. No production C source changed in this follow-up; exact-head validation is pending.

## 2026-12-24 — Correct IPv4/IPv6 filter source assertion syntax

- Exact SHA `40b8c9b704a314702712394b8a94c9b05d7f7006` firewall run `51739598060` / job `159947171987` passed the compiled firewall-NVRAM regression (step 9) and preceding policy tests, then failed the new source check at Python line 240. The production `fprintf` uses `, "INPUT",` / `, "FORWARD",` arguments; the checker incorrectly expected an opening parenthesis immediately before the string literal.
- Corrected only the static assertion spelling. No firmware C source changed in this follow-up. Revalidation is pending.

## 2026-12-24 — Keep boot firewall defaults restrictive when NVRAM is unreadable

- Traced the paired `fw_enable_x` / `wan_nat_x` boot snapshot through PID 1 and both address-family default-filter builders. On a checked NVRAM/backend failure, the resolver returned an error but set `firewall_enabled=0`; IPv4 consequently installed ACCEPT default policies, while IPv6 independently re-read the failed selector and skipped its default-filter restore. WAN startup was blocked, but the local INPUT policy could still be permissive.
- Changed failed/malformed snapshot defaults to `firewall_enabled=1`, `nat_required=0`: both IPv4 and IPv6 now consume the same paired snapshot and generate DROP INPUT/FORWARD defaults; the error still propagates and blocks WAN start. Explicit valid missing/disabled legacy values remain unchanged.
- Added regression assertions for error outputs and invalid output pointers, introduced the IPv6 snapshot-taking counterpart while preserving the existing checked public wrapper, and extended the firewall-startup source contract. Exact-head Actions are pending; no local target build is claimed.

## 2026-12-25 — Fix LAN bridge readiness source-check ordering

- Exact SHA `a9dfddd1614a70ae2ff2fd20256970735f3e1364` Process inventory/lifecycle run `51738004921` / job `159942082546` passed the Telnetd and earlier lifecycle checks, then failed in `scripts/check_process_lifecycle_integration.py:1916`. The assertion compared the WAN-quiesce merge against the *first* `lan_bridge_start_block_status=` occurrence, which is the safe initial `EIO` sentinel at the start of `init_bridge()`; the computed gate is assigned later, after the quiesce merge.
- Updated the checker to locate the gate assignment only after the merge and verify the actual `rc_bridge_init_bridge_up_block_status()` calculation precedes the bridge-up decision. The production bridge ordering is unchanged; no C source was changed.
- Main was a documentation-only descendant `6d70aeec0ff83944d448da5dbb0e56215257de4e` when this follow-up was prepared. Validation on the new checker SHA is pending.

## 2026-12-25 — Record exact-head continuation point after optional-daemon checker update

- Handoff parent main SHA: `a9dfddd1614a70ae2ff2fd20256970735f3e1364`. The prior atomic checker update is `c16a2c26d7d55efe535492536968b0a3cc75fcda`; main subsequently advanced. This checkpoint records the exact next verification sequence without assuming the intervening commit or c16 CI is green.
- Next session must query the actual push runs attached to live main, inspect Process inventory/lifecycle first, and diagnose any source-contract failure from its first causal job log. Do not use guessed run ids or ancestor Actions as current-head PASS evidence.
- No source/test implementation change or CI PASS claim is made by this handoff-only checkpoint.

## 2026-12-25 — Align Telnetd rollback checker with bounded grace recovery

- Exact main SHA `c16a2c26d7d55efe535492536968b0a3cc75fcda` Process lifecycle run `51737650297` / job `159940942913` passed the shared policy, optional-daemon and Telnetd shell regressions, then failed in `scripts/check_optional_app_start_status.py:681`. The static contract still expected an inline `stop_telnetd_unlocked()` + process rescan, but production has moved that work into `detached_daemon_start_rollback_with_grace_ops()` with dedicated stop/scan/wait adapters and three bounded retry intervals.
- Updated the checker to inspect each callback body and the helper's retry count, UNKNOWN state, saved-errno restoration and return order. No production C code or behavior changed.
- Validation on this follow-up SHA is pending; no local full-repository execution or XY-C1 firmware build is claimed.

## 2026-12-25 — Update optional-daemon rollback source contract

- Exact SHA `f06401ca657d79f3324c4a002b0671129c73ade9` Process inventory run `51737230429` failed after all preceding policy binaries passed, including the shared detached-daemon grace regression and the optional-daemon policy test. The final static source checker still required `detached_daemon_start_rollback_with_ops()`, but the production helper has already migrated to `detached_daemon_start_rollback_with_grace_ops()`.
- Updated `scripts/check_optional_app_start_status.py` to assert the three grace intervals, the stop/scan/wait adapters, tri-state initialization, and saved-errno restoration. The checker now matches the actual late-child cleanup contract rather than the superseded one-shot helper.
- All other exact-head runs attached to `f06401c...` completed SUCCESS; XY-C1 `51736890921` was last observed in progress and must be checked again. This checker repair has not yet been validated at its own SHA.

## 2026-12-24 — Correct SSHD firewall/restart source-order contract

- Exact commit `69da9e4ff6cc71981c888c8f1450dc4f82341f50` Process lifecycle run `51736890906` failed only in `scripts/check_sshd_firewall_status.py:84`; the shared detached-daemon C regression, 802.1X startup handshake binary and other preceding policy checks passed. The new order assertion incorrectly expected firewall errno restoration before the final startup-status return, while production intentionally preserves a startup failure first, then handles UNKNOWN, and only then restores the firewall error for its own return path.
- Corrected the checker to assert the actual public return order: bounded final-postcondition recovery → forced firewall reconciliation → firewall failure recovery → primary startup status return → UNKNOWN-state return → firewall errno restore → firewall status return. No product source changed.
- Exact main `9f432d2de53e955248754d5ae407ad8bc5d9226a` remains a documentation-only descendant of `69da9e4...`. XY-C1 run `51736890921` was still in progress at last poll. Current exact-head checker-fix Actions are pending; no L3 inference is made.

## 2026-12-24 — Extend bounded failed-start rollback across detached daemons

- Added the shared grace-window rollback to IPTV/XUPnPD/UDPXY/IGMPproxy, PPPoE relay, optional daemons, USB printer, watchdog, GPIO button, SSHD, detect_link, detect_internet, DHCPv6 and PPTP server. A late detached child is re-discovered and stopped; UNKNOWN and wait errors remain fail-closed; the primary launch errno remains authoritative.
- Added/updated regression and source-contract checks alongside each caller. The shared policy's four core late-child/stable-absence/resistant-child/UNKNOWN-wait tests passed in the exact GNU89/Werror/ASan/UBSan feature run. detect_link and detect_internet exact-SHA Actions passed.
- Corrected follow-up checker/workflow failures: VPN service-wait path filter duplication (`43e68be2...`) and obsolete PPTP duplicate callback-order assertion (`b98b0a0a...`). Reduced the roadmap queue size under the handoff validator's 131072-byte guard (`24e983...`).
- Current live main is `69da9e4ff6cc71981c888c8f1450dc4f82341f50`; frozen backup remains `72f4f157a084f8184b9597ca5bf334b8080e5807`. Exact-head Actions are listed in `SESSION_HANDOFF.md`; pending/failing jobs must be polled and diagnosed before claiming a complete CI pass. No latest-SHA firmware L3 or physical-router L4 is claimed.

## 2026-12-25 — Align SSHD and HTTPD firewall rollback contracts

- On ancestor `f16159dad2f4c65bdb4da3dd326ae930843175e2`, USB modem WDM/NDIS `51736282470` (job `159936569888`) and Firewall Startup Stability `51736282422` (job `159936569396`) both passed their C policy tests then failed at `scripts/check_modem_wan_start_status.py:1604`: the order assertion selected the first `errno = firewall_errno;` (primary-error capture before rollback) instead of the later restore after `httpd_start_failure_recover()`. The check now anchors the restore search after recovery.
- The same ancestor Process lifecycle run `51736282481` (job `159936570141`) passed the generic detached-daemon C rollback regression and failed only at `scripts/check_sshd_firewall_status.py:47` because it still required the old one-shot final stop/scan. SSHD restart now shares the three-interval helper for final-postcondition and firewall failures; its checker validates both helper call sites, state/error out-parameters and stop/scan/wait adapters, and checks ordinary start-failure callers use the new four-argument signature.
- The current-main VPN checker correction was independently committed by the rotator as `b98b0a0a335747232b1395c7f57c4a2b31cc757d`; exact run `51736717656` completed SUCCESS. It removed the duplicate PPTP adapter expectations after the grace-count argument; no competing VPN checker write is included here.
- These are test-contract corrections; no production C source changed. Exact-head Actions for this commit remain the validation gate. XY-C1's prior run `51736282403` is superseded by exact-head fan-out; no target result is assumed.

## 2026-12-25 — Finish HTTPD firewall checker and handoff contract repair

- Exact run fan-out for SHA `88b9e91abb762f0ff4550d4dfeabb499a5f96706`: PID 1 notification queue `51735941803` and HTTPD daemon lifecycle `51735941847` completed SUCCESS. Firewall Startup Stability `51735941696` and USB modem WDM/NDIS identity `51735941719` both reached the same `check_modem_wan_start_status.py` assertion at line 1581; it incorrectly prohibited `httpd_started_state_publish_status(1)` anywhere in `start_httpd_locked()`, although the function legitimately publishes the running state on its normal start path. The checker now verifies the positive start-path use, while separately asserting that the firewall-failure slice delegates cleanup to the bounded recovery helper rather than inline one-shot stop/state publication.
- The exact-head AI handoff run `51735941769` failed because the handoff I wrote omitted required cross-session mandate headings and the exact mandatory checkpoint sentence. Rotator commit `24e983be2247904d3c71cde519c429f345f88353` independently reduced `REFACTOR_ROADMAP.md` below the 128 KiB limit (blob size 128430 bytes); the current follow-up restores the required handoff sections and records the current checkpoint. No claim is made that the earlier AI failure was caused only by roadmap size.
- Process lifecycle `51735941759` and XY-C1 `51735941861` were still running at last poll; no result is inferred. Exact-head validation for this repair is pending.

## 2026-12-25 — Synchronize daemon rollback source contracts

- Inspected exact push Actions for `67ba6b8cce78ed0637f2398c056720ff6132d335`. Three source-contract jobs failed after their C policy regressions had passed: HTTPD daemon lifecycle run `51735328669` (job `159933534853`) raised `ValueError: substring not found` because its checker expected a one-line HTTPD rollback call although production formatting split the call across lines; Firewall Startup Stability run `51735328262` (job `159933532746`) expected the removed one-shot HTTPD stop/scan path in `check_modem_wan_start_status.py`; PID 1 notification queue run `51735328325` (job `159933532930`) expected the old two-argument SSHD recovery call after the helper gained final-state output parameters.
- Updated the three checks to validate the current bounded rollback helper and normalized multi-line call, rather than obsolete one-shot cleanup implementation details. The production service code is unchanged in this contract-only follow-up.
- On the same ancestor SHA, LAN bridge/wireless settle wait run `51735328487` completed SUCCESS. Many fan-out runs were queued, in progress or cancelled at the last observation; no PASS is inferred from those states. The current main parent `bd9f36a2105be0409c6ed9989fcff34d61c823e9` also contains a separate rotator change to DHCPv6 IA publication and VPN server lifecycle; its Actions have not yet been checked at the next exact SHA.
- Exact-head Actions for this checker synchronization commit are pending. No local compile was run in this environment. Target MIPS build/TRX/artifact and physical-router L4 remain unverified.

## 2026-12-25 — Bound SSH restart final-postcondition cleanup

- A second one-shot stop remained in `restart_sshd_unlocked()`: after the post-start backend snapshot showed the wrong backend, a missing listener, or UNKNOWN, restart stopped once and rescanned once. A backend child appearing after that scan could survive despite a failed restart postcondition.
- Replaced that final-postcondition stop/scan with `sshd_start_failure_recover()`, reusing the identity-aware three-interval grace already used for launcher/readiness and firewall failures. The recovery helper returns the final merged presence and scan error so restart retains its existing ABSENT/RUNNING/UNKNOWN result semantics and still forces firewall reconciliation.
- Extended the SSHD checker to require both bounded final-postcondition and firewall recovery paths and reject direct final/firewall stops. The shared C rollback tests continue to cover late child, stable absence, stubborn child, UNKNOWN and interrupted waits; exact-head Actions remain the validation gate.

## 2026-12-25 — Bound SSH listener cleanup after firewall refresh failure

- Review of `restart_sshd_unlocked()` found that a failed public-access firewall refresh still stopped Dropbear/OpenSSH once and immediately scanned process state. A detached backend appearing after that snapshot could remain exposed under an unverified firewall ruleset.
- Reused the existing identity-aware three-interval rollback helper for this firewall failure path. `sshd_start_failure_recover()` now optionally returns its final merged presence and scan error to its caller; firewall failure therefore preserves the primary firewall status/errno while the restart result also reflects final ABSENT/RUNNING/UNKNOWN state. The existing selected-backend postcondition and public lifecycle lock are unchanged.
- Removed the one-shot firewall stop/scan locals and extended the SSHD source contract to require the new output state and bounded rollback call. The earlier declaration-scope correction is verified as source text in the SSHD/HTTPD checkers; exact-head Actions remain pending.

## 2026-12-25 — Keep SSHD and HTTPD firewall locals function-scoped

- Review of the firewall-grace follow-up diff caught a source-edit scope mistake before accepting its CI result: a textual declaration removal matched the first identical local-variable group in `restart_sshd_unlocked()` instead of the intended `start_httpd_locked()`. That temporarily removed three SSHD locals still used by its firewall-failure branch and left now-unused HTTPD locals behind. No PASS is claimed for parent SHA `80bd3c27906a4707ba9850bf8b929af6dc87efe7`.
- Restored the three declarations in the SSHD restart function and removed them only from the HTTPD start function. Extended the SSHD source checker to assert the SSHD declaration/use contract and the HTTPD checker to reject SSHD-only locals in its own function body.
- This is a bounded test/source-scope correction; the HTTPD firewall failure grace implementation itself is unchanged. Exact-head SSHD, HTTPD, Process, XY-C1 and AI checks are required before L2/L3 claims.

## 2026-12-25 — Use bounded rollback after HTTPD firewall refresh failure

- A final caller-path review found that `start_httpd_locked()` still used a one-shot stop plus one immediate inventory scan when firewall refresh failed after an HTTPD listener had been confirmed RUNNING. A detached/reappearing listener could be missed after that scan, unlike the newly hardened launcher/readiness/state-publication failures.
- Generalized `httpd_start_failure_recover()` to preserve a generic primary failure status/errno and reused it for firewall refresh failure. The existing firewall failure gate still controls whether listener shutdown is required; when required, the shared three-interval stop/scan grace remains under the HTTPD lifecycle lock. A final RUNNING/UNKNOWN state republishes `httpd_started=1`; the firewall error and errno remain the public result.
- Removed the duplicate one-shot stop/scan/state-publication path and updated the HTTPD workflow contract to require generic failure preservation and bounded firewall rollback. Exact-head HTTPD and Process runs after publication must pass before L2 can be claimed.
- Exact parent SHA `742269e575dd11fc5a3d04b85bf1b20b986444e3` had HTTPD `51734719653`, SSHD `51734719641`, Process `51734719480`, GPIO `51734719616`, AI handoff `51734719452`, and XY-C1 `51734719646` queued; NVRAM `51734719457` was pending. No result from that parent is inferred for this follow-up.
- No local compile or firmware build was performed. Exact-head host checks, then same-SHA MIPS/TRX/artifact, are needed; physical-router L4 remains unverified.

## 2026-12-25 — Route all HTTPD post-launch failures through bounded rollback

- Follow-up review of `start_httpd_locked()` found two post-launch failure exits that still bypassed the newly added grace recovery: exhausting all readiness probes with ABSENT, and failure to publish `httpd_started=1` after a child had been observed RUNNING. The first could leave a late listener after the final scan; the second used a one-shot stop.
- Both paths now capture the primary status in `errno` and call `httpd_start_failure_recover()` with explicit phase names. That preserves the HTTPD lifecycle lock, reuses the shared three-interval late-child stop/scan grace, republishes possibly-running state on final RUNNING/UNKNOWN, and returns the original status/errno.
- Updated the HTTPD workflow's source contract to require both paths to enter recovery and to reject the previous immediate-return/one-shot-stop implementations. Shared generic rollback behavioral cases remain compiled in Process lifecycle (GNU89/Werror/ASan/UBSan); exact-main Actions for this follow-up are pending after publication.
- Exact SHA `8a2d8f4cdd7fe74ade10912a451459bab99368ff` SSHD run `51734449809` and HTTPD daemon lifecycle run `51734449746` completed SUCCESS. GPIO run `51734449532` completed SUCCESS. Process lifecycle run `51734449752` and AI handoff run `51734449479` were CANCELLED after a newer push; they are not PASS evidence. XY-C1 run `51734449530` was IN_PROGRESS at last poll; no L3 inference.
- No local compile or firmware build was performed here. Exact current SHA Actions are required for L2; MIPS build/TRX/artifact are required for L3; physical-router L4 remains unverified.

## 2026-12-25 — Bound late HTTPD listener cleanup after failed-start rollback

- HTTPD recovery previously called `stop_httpd_locked()` once and immediately scanned `httpd`. A detached listener appearing after that snapshot could survive a failed launcher/readiness path. The caller already holds the HTTPD lifecycle lock; its NVRAM state must continue to say possibly-running whenever final process presence is RUNNING or UNKNOWN.
- Added dedicated stop/scan/wait adapters and switched `httpd_start_failure_recover()` to the shared three-interval `detached_daemon_start_rollback_with_grace_ops()`. Every stop keeps the existing process-stop and `httpd_started` publication behavior; final RUNNING/UNKNOWN republishes state 1, while the original startup status/errno remains authoritative.
- Updated the HTTPD workflow's inline source contract to require the new adapters and grace helper while retaining the existing push/PR path sets. Its policy regression remains enabled; the Process workflow also compiles the shared GNU89/Werror/ASan/UBSan detached-daemon behavioral regression on `services.c` changes.
- Exact-main Actions for THIS COMMIT: pending after publication. No local host run was available. L1 review completed; L2/L3/L4 remain unverified until exact push and target gates report results.

## 2026-12-25 — Bound late-child cleanup after failed SSH startup

- SSHD startup recovery previously called `stop_sshd_unlocked()` once and immediately took one merged Dropbear/OpenSSH process snapshot. A detached child appearing after that ABSENT snapshot could survive launcher, readiness-wait, inventory, or timeout failure.
- Added SSH-specific stop/scan/wait adapters and switched `sshd_start_failure_recover()` to `detached_daemon_start_rollback_with_grace_ops()`: three bounded one-second scans remain inside the existing SSH lifecycle lock; each newly observed RUNNING backend is stopped again; UNKNOWN/wait errors never confirm absence; the primary startup status and errno are preserved.
- Extended `scripts/check_sshd_start_rollback.py` to require the bounded helper, all three adapters, their exact operations, and the grace count. The existing Process workflow's GNU89/Werror/ASan/UBSan detached-daemon regression already covers late appearance, stable absence, stubborn children, UNKNOWN scans and interrupted waits; the dedicated SSHD workflow runs its policy/lock regressions and this source contract.
- Exact main SHA `a8238d6fd54ad1e7c51771a86f741ec7cff81b2f`: SSHD run `51734238105`, Process lifecycle `51734237692`, HTTPD `51734238179`, GPIO `51734237937`, and XY-C1 `51734238115` were all QUEUED at last poll. They are now ancestor-SHA evidence, not exact results for this later HTTPD commit. No L2/L3/L4 result is claimed.

## 2026-12-25 — Correct GPIO button rollback checker definition lookup

- Product source commit `9892c801ca18f3f2d3a0dc6554cf879c3eef65b9` added bounded late-child cleanup to the GPIO button daemon. Exact-head run `51733733479` passed all four GNU89/ASan/UBSan policy binaries but failed its Python source contract because the checker matched a forward declaration of `gpio_btn_service_wait()` and parsed the next callback body.
- Follow-up `85b7e47f117f47784fee525a8505eb052667792d` fixed the locator to start at the actual function definition. Its exact-head GPIO run `51734038748` subsequently completed SUCCESS, validating the checker correction on `85b7e47...`; the current services.c commit retriggers the workflow at its own SHA.
- The checker fix is test-only; the GPIO product source is unchanged in this commit. No GPIO target L3 or physical-router L4 is claimed.

## 2026-12-25 — Bound late Telnetd child cleanup after failed startup

- BusyBox `telnetd` daemonizes before binding/listening. Its failure recovery used one `stop_telnetd_unlocked()` followed by one process scan. If the launcher returned or a readiness probe timed out before the detached listener became visible, that first stop found no process and the immediate scan could report ABSENT; a child becoming visible a moment later could survive the failed start.
- Switched the custom Telnetd recovery path to `detached_daemon_start_rollback_with_grace_ops()`. Dedicated stop/scan callbacks remain inside the caller's Telnetd lifecycle lock and reuse the existing stop path; the wait callback uses EINTR-safe `service_wait_seconds()`. Three bounded one-second rescans stop a late RUNNING listener, while UNKNOWN or wait errors remain incomplete and the primary startup status/errno is preserved.
- Extended the Process lifecycle source contract to assert the new scan/stop/wait adapters and grace policy. Shared GNU89/Werror/ASan/UBSan detached-daemon regression covers late appearance, repeated ABSENT, stubborn processes, UNKNOWN state and interrupted waits; exact-SHA Actions pending.

## 2026-12-24 — Keep the LAN bridge down when WAN PHY quiesce fails

- `init_bridge()` already retried/checked WAN PHY shutdown after failed switch-topology setup or a partial all-PHY restore, but only recorded a failed shutdown in diagnostics. If the remaining LAN setup steps succeeded, it could still bring up `br0`; the firewall intentionally trusts traffic arriving through that bridge, so an external port whose isolation could not be confirmed must not be allowed to join that trusted segment.
- The new status merge feeds only the WAN-quiesce failure into the existing bridge-up gate. A switch/VLAN failure whose WAN PHY power-off succeeded remains WAN-degraded but keeps LAN connectivity available. Added GNU89/ASan/UBSan bridge-policy cases for success, quiesce failure, negative status normalization and first-error preservation, plus an integration assertion proving the gate precedes bridge bring-up. Exact-SHA Actions pending.

## 2026-12-25 — Remove the duplicated XUPnPD startup/stop integration step

- The Process lifecycle workflow contained the exact same `Verify XUPnPD process-first startup and identity-checked stop` step twice consecutively. The exact-head process run `51731080030` still passed all 152 steps, but the duplicate caused the same source checker to execute twice without adding coverage.
- Removed the redundant invocation and added a source-contract assertion requiring exactly one invocation. The workflow's push/PR filters already include both the workflow and its integration checker. This is CI-only; no production firmware behavior changed. Exact-SHA validation pending.

## 2026-12-25 — Bound the failed-start rollback window for late IPTV daemons

- Source commit `28c2ccbcff695d5b4022d714c815ae7444bd5034` adds a bounded grace loop to detached-daemon startup rollback and uses it for XUPnPD, UDPXY and IGMPproxy. A late process that appears after the first ABSENT scan is stopped through the existing process-identity lifecycle path; repeated UNKNOWN scans and wait errors remain fail-closed, and the original startup errno is preserved.
- Added four deterministic GNU89 regression cases for a late child, stable absence, a child that resists cleanup, and UNKNOWN/interrupted waits. Exact branch SHA `49e5a8354841c75c226c9d525c17df1dfc7e77e9` compiled and ran the detached-daemon regression successfully under Werror/ASan/UBSan.
- Exact branch SHA `2b691ba471eb4dfa45fad0340e0232416cabaec9` WAN route workflow `51730611084` PASS; process workflow `51730611100` exposed a stale source-check assertion still expecting the old helper. Follow-up `7a2f1476c5f1f7a297ee27db51ab1a0f132d43e8` updates that assertion; its exact Process/HTTPD/service-ESRCH runs were pending at this log checkpoint, while LLTD run `51731080049` PASS.
- Exact source SHA `28c2ccbcff695d5b4022d714c815ae7444bd5034` passed WAN route, VPN, daemon-wait EINTR, watchdog, XUPnPD trusted storage, inventory, HTTPD, firewall, AP/router, DNSMasq, WAN DHCP and MiniUPnP publication checks. Its comprehensive Process run was cancelled by the checker-only follow-up push; its NVRAM and XY-C1 runs were pending. No firmware L3 or physical-router L4 is claimed.

## 2026-12-25 — Align XUPnPD HTTP-worker regression assertion with its fixture comment

- Exact SHA `2b55e9ed80afd03c8e2d2b80ab0b06679332b046` XUPnPD run `51730205242`: C++ policy regression PASS; source checker next failed only because its test-comment marker did not match the regression's wording (`direct child forked by process_http()`). Adjusted the literal assertion to the exact fixture text; no production logic or test coverage changed. Exact-SHA rerun pending.


## 2026-12-25 — Correct XUPnPD HTTP-worker restart checker operand order

- Exact SHA `77ada6bcc4b3756a6a5fecd9b944dd5ae895056b` XUPnPD restart regression run `51730086883`: GNU++98/ASan/UBSan policy executable PASS; source checker failed only because its new parent-PID assertion reversed the expression's operand order. Production helper correctly checks `pidfile_pid == parent_pid`; corrected the checker to match the implementation without weakening the caller boundary. Exact-SHA rerun pending.

## 2026-12-25 — Make the XUPnPD UI restart resolve its forked HTTP worker to the daemon

- `process_http()` dispatches HTTP handlers in a forked child, but `core.restart()` previously used `getpid()` as the daemon identity and therefore rejected the UI's `core.restart(cfg.pid_file, ...)` call. Resolve the target only when the pidfile PID is the caller or its immediate parent, then verify the exact `/proc/<pid>/stat` start-time generation before signaling; unrelated callers and reused PIDs remain fail-closed.
- Added GNU++98/ASan/UBSan policy cases for direct-daemon, direct-HTTP-child, unrelated-caller and invalid-PID cases, plus source-contract assertions. Exact-SHA Actions are pending.

## 2026-12-25 — Repair Aria2/Transmission fixture boundaries and verify exact-main Process suite

- Fixed the Optware daemon-controller lock regression harness path rewrite in `1892e67556fb914026e7fbe376b4f4034ab8bbb5`; fixed duplicate Process workflow path filters in `bc96627ce1ea3018eb73c9e11f9fcdb302c007f7`.
- Updated Aria2's NVRAM test fixture boundary and guard in `db6fbb7b7dac516d354ad685b8e141ea6b976252` and `768ede58c2b9f666a39ee517ea65024be0e1209a`. Updated Transmission's matching boundary and leak guard in `345c8bfbc149b7b03bd90b4117f3b07192faffeb`. These are test/workflow corrections; these commits did not alter the daemon production source.
- Root cause: both test fixtures still cut source at the pre-validation `case "$1" in` line after the launchers changed to the null-safe `case "${1:-}" in` form. Sourcing the remaining dispatcher executed CLI usage handling instead of exposing only the functions under test.
- Exact current-main Process workflow `51727128120` on `768ede58c2b9f666a39ee517ea65024be0e1209a` PASS, 152/152 steps. Specifically, Optware lifecycle/controller lock step 52, optional-daemon status step 87, Transmission NVRAM fail-closed step 115, and XUPnPD PID-generation step 150 passed. Exact-main process inventory run `51727127936` PASS.
- Exact-main XY-C1 run `51727127995` completed as host-only: Build XY-C1, TRX verification and artifact upload were SKIPPED, so no firmware L3 is claimed. Exact-main Aria2 path confinement run `51727128039` was IN_PROGRESS at compile step 7 on the last poll; steps 1–6 passed. Its ancestor run `51726623242` on `db6fbb7...` completed SUCCESS, but exact-head bookkeeping remains pending.
- The `db6f...` Process run `51726623156` failed only on the stale Transmission fixture at step 115. The `345c...` run `51727010606` was cancelled by the next push before its regression matrix completed; it is not PASS evidence. The later exact-main `768ede...` Process run passed the corrected Transmission step and all 152 steps.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remained at `72f4f157a084f8184b9597ca5bf334b8080e5807`. No physical-router or hardware L4 validation was performed.
- Next bounded task: poll exact-main Aria2 path-confinement run `51727128039`, then inspect a distinct XUPnPD start/stop/restart caller path without reopening the already-passed PID-generation gate or completed Optware/Aria2/Transmission fixture work.

---

## 2026-12-25 — Correct GPIO signal regression path filters and avoid duplicate compile

- Follow-up review of the GPIO signal commit found the regression had been added to the existing `gpio_btn_daemon_policy.c` binary, but the first workflow/checker edit also listed a nonexistent separate `gpio_btn_signal_policy.c` test path and compiled the same binary twice.
- Removed the nonexistent test path from the lifecycle checker's watched-file contract and workflow push/PR filters. The existing daemon-policy compile step now explicitly covers both daemon and signal setup policy tests; the redundant second compilation was removed. The new `gpio_btn_signal_policy.h` remains watched in both event filters.
- Source commit `c9a0022a8e2a520d911d1cf0b2ae558c4d3f574c` exact GPIO run `51714187784`, AI handoff run `51714187814`, XY-C1 firmware run `51714187761`, and Process inventory run `51714187742` were IN_PROGRESS at last poll. This workflow correction commit requires fresh exact-SHA validation.

---
## 2026-12-25 — Fail closed when GPIO button shutdown signal setup fails

- Confirmed unchecked startup calls in `gpio_btn.c::btn_main()`: `sigemptyset()` and both `sigaction(SIGTERM/SIGINT)` results were ignored before `daemon(0, 0)`. A setup failure could therefore launch a detached button process without a working termination handler, while `start_gpio_btn()` only observes the launcher and process presence.
- Added `gpio_btn_signal_policy.h` to execute mask initialization and both handler installations in order, preserve the failing errno (falling back to EIO if a failed operation supplies none), and stop immediately on the first error. `btn_main()` logs the failure and returns before daemonization; no detached child is launched.
- Added injected GNU89 regression cases for all-success, each individual failure position, no-errno fallback and null operation. The GPIO workflow compiles/runs the regression under ASan/UBSan, and its source checker proves the failure gate precedes `daemon()`.
- Parent main `baa3be14991280c60cfd920e94ce668b3f0f37ca` exact Actions: Process lifecycle `51713247085` PASS, VPN lifecycle `51713247124` PASS, AI handoff `51713247245` PASS. PID inventory production SHA `4e7d03a21853f6e89ea2bd8856ec332e56fe558d` XY-C1 run `51712656122` completed SUCCESS: Build, TRX verification and artifact upload all passed (host firmware L3 gate only; physical-router L4 remains unverified).
- Exact Actions for this GPIO signal fix are pending publication. No local compiler, router hardware, or physical L4 test is claimed.

---
## 2026-12-25 — Update PID inventory checker contracts for the conditional shared refresh

- Parent source SHA: `4e7d03a21853f6e89ea2bd8856ec332e56fe558d`. The production change intentionally has an initial shared procfs scan plus one optional shared refresh when the first inventory is ABSENT and at least one captured PID-file read returned ENOENT. The refresh occurs once for the complete batch before per-path identity checks; injected scan operations are used for both passes.
- Exact source-SHA process inventory/lifecycle run `51712656038` failed at `scripts/check_process_lifecycle_integration.py:1115` because its old contract required exactly one direct procfs scan. The PID-file C regression binary and the dedicated `process-lifecycle-regression.yml` static check passed, including the daemon-visible-before-PID-publication case; the later broad integration source checker was the failing step.
- Exact source-SHA VPN lifecycle run `51712656007` failed at `scripts/check_vpn_server_lifecycle.py:3013` on the same obsolete one-scan assertion. All preceding VPN C regressions and lifecycle checks passed. Both checkers are updated here to require exactly two possible scan call sites, one initial scan, and one refresh gated by initial ABSENT plus a valid missing PID-file authority (ENOENT); they also verify the refresh ordering and preserve shared injectable validation.
- Exact XY-C1 firmware run `51712656122` is still in progress for production source SHA `4e7d03a...`; Build was in progress and TRX verification/artifact upload pending at last poll. It is not L3 until all three gates succeed on the same SHA.
- No local firmware build, physical-router L4 test, or L3 result for this checker-only commit is claimed. Exact-head Actions must be checked after publication.

---
## 2026-12-25 — Refresh absent PID inventories before treating a missing PID file as stopped

- Parent main: `162d0ebe21ace291572ea51479509b64dcdc912e`. Added a second shared procfs inventory only when the first inventory is ABSENT and at least one PID-file authority is ENOENT. The single-reader path refreshes once in the same condition; the batch reader performs one shared refresh for all paths, not one scan per daemon.
- Reproduced race: the daemon can become visible in procfs after the first complete no-match snapshot but before publishing its PID file. The old code re-read the path, saw ENOENT, and returned ABSENT using the stale first snapshot. The new deterministic fake-proc regression flips the daemon visible after the first scan while leaving the PID file absent; the refreshed snapshot must return UNKNOWN/EAGAIN rather than authorize a duplicate start.
- Existing publication-after-snapshot regression remains in place. Static workflow contract now asserts single-reader retry ordering, exactly one optional shared batch refresh, and registration of both startup-race cases.
- Exact `162d0ebe...` WAN DHCP callback run `51711917882` PASS and AI handoff contract run `51711917838` PASS. XY-C1 run `51711628050` still targets production source `3a9b067...`; Build is IN_PROGRESS, TRX and artifact upload PENDING on last poll. It is not L3 yet.
- New process-lifecycle regression Actions for this commit are pending at publication. No local compiler, firmware L3 on this SHA, or physical-router L4 result is claimed.

---
## 2026-12-25 — Correct compact-source assertion in DHCP lease-duration checker

- Exact source SHA `3a9b067943cfad7616dcc9e6613302b723dd6fb6` correctly compiled and passed the DHCP lease policy C tests. WAN DHCP callback run `51711627853` failed only at `scripts/check_wan_dhcp_lease_duration.py:64`: its source was whitespace-compacted, but the new return-token assertion still searched for `return nvram_status;` with spaces. The real `udhcpc_renew()` code has the expected error return; this was a checker false negative, not a C behavior failure.
- Corrected the checker to search for the compacted token `returnnvram_status;`. All surrounding source-order and fail-closed assertions remain intact. The exact-SHA AI handoff validation run `51711627938` passed. XY-C1 run `51711628050` on source SHA `3a9b067...` remained in progress at last poll; Build/TRX/artifact must all succeed before L3.
- This commit is a validation-contract repair only; the DHCP production source change remains in `3a9b067...`. Exact Actions for this checker correction are pending publication.

---
## 2026-12-25 — Align DHCP fast-renew lease duration with BusyBox default

- Source parent: `8fc3e0ec53e487c732c62001799effd58bb8019a`; this fix is one atomic child commit, with its full SHA recorded in the next handoff.
- Confirmed mismatch in `udhcpc_renew()`: when DHCP option 51 was absent, BusyBox applied its one-hour default, but RC initialized `lease_text` from `previous_state.lease` and preserved that stale duration. `udhcpc_bound()` already used `dhcp_lease_effective_duration_seconds(NULL, ...)`, and the helper contract explicitly requires callbacks to apply the same effective value.
- Fast renewal now uses `dhcp_lease_effective_duration_seconds()` for both present and omitted option 51, writes the effective value into the grouped NVRAM lease update, and rejects malformed present values consistently with initial bound processing.
- `scripts/check_wan_dhcp_lease_duration.py` now verifies both bound and fast-renew call paths/order and ensures renewal no longer copies the prior lease duration. Existing GNU89 policy regression covers the absent-option 3600-second default and invalid values; the WAN DHCP callback workflow compiles/runs that regression and invokes the checker.
- Before this commit, the related XY-C1 run `51710420697` was still building exact source SHA `1c109457ee20c0348849998d82e3e110679104bc`; its Build/TRX/artifact gate is separate from this descendant fix. Exact Actions for this new commit are pending at publication.
- No local compiler invocation, firmware L3, or physical-router L4 result is claimed.

---
## 2026-12-25 — Restore mandatory handoff checkpoint contract after exact-SHA CI failure

- Exact source SHA `1c109457ee20c0348849998d82e3e110679104bc`: VPN server lifecycle run `51710420680` completed/success, including the new semicolon rejection regression and corrected owner-only `0600` mode assertion. Process lifecycle inventory run `51710420720` also completed/success.
- AI handoff documentation run `51710420874` failed in `scripts/check_ai_handoff_docs.py` because the condensed `SESSION_HANDOFF.md` omitted the required `Mandatory handoff checkpoint` section and the sentence `The checkpoint is mandatory; a document edit is conditional.` This commit restores the required section, the cross-session execution contract, and the missing verification boundary instead of weakening the validator.
- On `1c109457...`, process inventory/fail-closed run `51710420695`, NVRAM boundary run `51710420775`, and XY-C1 firmware run `51710420697` were still in progress at the last poll. Reconcile their exact run states before making broader validation claims.
- This is a documentation-contract repair for a reproduced CI failure; no source/build/firmware/hardware result beyond the cited exact runs is claimed.

---
## 2026-12-25 — Reject xl2tpd comment truncation; repair L2TP mode checker

- Atomic base before this update: 54148f2f25fd133454480d46569267c499e97471; resulting commit: THIS COMMIT (resolve on the next recovery).
- xl2tpd/src/file.c::parse_config() strips each line at the first semicolon. The shared L2TP scalar validator previously rejected control bytes but allowed semicolons, so a configured peer/account value could be silently truncated. ppp_config_line_value_copy() now rejects the parser delimiter; the PPP value regression asserts EINVAL and an empty output for that input.
- Repaired scripts/check_vpn_server_lifecycle.py to assert the intended owner-only 0600 L2TP config mode. On parent source SHA dbd490b25c35adb324ab45173d3436e339b4b923, L2TP config durability run 51707672341 completed/success. VPN lifecycle run 51707672198 completed/failure only at the stale static expectation 0644; all preceding runtime checks, including the L2TP publication and PPP value-policy binaries, passed. This commit's exact-head Actions must be fetched before claiming PASS.
- PPP credentials are written to root-owned /tmp/ppp/options.wanN (directory mode 0700, regular single-link file mode 0600, opened with O_NOFOLLOW|O_NONBLOCK). RC launches xl2tpd as root; xl2tpd forks/execs pppd, and pppd requires effective UID 0. The restricted options-file permissions match the consumer context; no permission relaxation is warranted.
- No local build, firmware L3, or physical-router L4 test is claimed in this connector-only session. Reconcile exact Actions on the resulting SHA before treating the new regression/checker as PASS.

---
## 2026-12-24 — Close storage lock audit; harden remote lanauth redirects

- Code parent before this checkpoint: `ae948bbe195d7500c88e0c344332d9197bd8eb07`; frozen backup remained `72f4f157a084f8184b9597ca5bf334b8080e5807`.
- Completed the full `start_stor_apps()` caller graph in `services_stor.c`: physical eject, targeted safe remove, eject-all, hotplug startup, and rollback are all executed under the shared storage-operation lock. Checked every return/unlock path and internal daemon-start helper; no omission or recursive lock was found, so no speculative source commit was made.
- Confirmed `lanauth` is an outbound WAN client and does not bind to `br0` by default: `nobind=1`, RC passes no `-b`. Do not add an unneeded bridge-readiness gate.
- Found that a malformed server-supplied redirect in `lanauth.c` could overwrite `gateip`, then cause `opensock()` to `fatal()` and terminate the daemon. Commit `ae948bbe195d7500c88e0c344332d9197bd8eb07` added atomic validation, rejected embedded NUL/invalid/oversized addresses, preserved the existing gateway on rejection, and reconnects rather than exits. Added a GNU89 ASan/UBSan regression and source-order workflow. Local host regression passed.
- Exact-head Actions on `ae948bbe195d7500c88e0c344332d9197bd8eb07`: LAN redirect regression `51699623330`, Process fail-closed `51699623346`, XY-C1 `51699623319`, NVRAM transaction `51699623460`, and HTTPD auth `51699623310` were in_progress; Process lifecycle inventory `51699623361`, workflow file-size guard `51699623365`, and AI handoff contract `51699623474` completed SUCCESS. Reconcile exact results next; do not infer PASS from in_progress.
- Next independent investigation: determine whether the two separate checked NVRAM reads of `wan_auth_host` and `wan_auth_pass` in `auth_kabinet_read_value()` can observe different generations during a concurrent multi-key update. Inspect transaction semantics and the writer before modifying production code.

## 2026-12-24 — Reconcile live rotator head and exact-SHA Actions

- The rotator advanced `main` from the previous handoff SHA `e69eb356701f168a542cf3122049c1744919f316` to `dd19167a7e799b87ca02fce5a1e5f892f9575612`; the frozen backup remained `72f4f157a084f8184b9597ca5bf334b8080e5807`. The aggregate compare was inspected and no concurrent work was overwritten.
- Exact-head Actions returned at this checkpoint:
- MiniUPnP SSDP M-SEARCH header bounds regression: run `51696331025` — completed/success (exact head `dd19167a7e799b87ca02fce5a1e5f892f9575612`).
- MiniUPnP NFQUEUE SSDP packet framing regression: run `51696331120` — completed/success (exact head `dd19167a7e799b87ca02fce5a1e5f892f9575612`).
- MiniUPnP network and lease text input safety: run `51696331210` — completed/success (exact head `dd19167a7e799b87ca02fce5a1e5f892f9575612`).
- AI handoff documentation contract: run `51696331074` — completed/success (exact head `dd19167a7e799b87ca02fce5a1e5f892f9575612`).
- MiniUPnP options parser whitespace and pointer safety: run `51696331152` — completed/success (exact head `dd19167a7e799b87ca02fce5a1e5f892f9575612`).
- MiniUPnP UDP datagram receive framing regression: run `51696331188` — completed/success (exact head `dd19167a7e799b87ca02fce5a1e5f892f9575612`).
- MiniUPnP select descriptor bounds regression: run `51696331132` — completed/success (exact head `dd19167a7e799b87ca02fce5a1e5f892f9575612`).
- 802.1x event-loop, descriptor and RADIUS safety: run `51696331050` — completed/success (exact head `dd19167a7e799b87ca02fce5a1e5f892f9575612`).
- The next bounded implementation task remains tracing every `start_stor_apps()` caller to prove shared storage-operation-lock ownership and early-return release semantics. Partial inspection did not yet establish a defect.

## 2026-12-24 — Prevent duplicate Shadowsocks startup; repair AdGuard owner-race regression

- `63cd78513cf3d15aa0013050ec3eb33762c01366` added a status-aware guard to the network-ready autostart path. RC already starts Shadowsocks during router boot; delayed autostart now skips status 0/RUNNING, starts only status 3/confirmed ABSENT, and fails closed on status 4/UNKNOWN or probe errors. Initial Process CI exposed a static-checker boundary bug; `f2101ba8d8921be33ae905178e77dd1a5fcb1d96` corrected the checker and exact Process lifecycle run `51695070785` completed SUCCESS.
- AdGuardHome pre-signal owner-race tests initially failed because the shell incremented counters inside `$(stat ...)` command substitutions, losing variable state in subshells. `3560c790ee423789ca029817cfd86c09918c8a82` moved the UID read count and owner-change marker to files. `e69eb356701f168a542cf3122049c1744919f316` preserved the legacy checker diagnostic marker.
- Exact-head `e69eb356701f168a542cf3122049c1744919f316` Actions: AdGuardHome config security `51695958037` SUCCESS; Process lifecycle inventory `51695958043` SUCCESS; XY-C1 Firmware Validation `51695958003` SUCCESS. Earlier failed attempts remain failures and are not counted as PASS.
- The current next independent task is to prove shared storage-operation-lock ownership for every `start_stor_apps()` caller in `services_stor.c`; partial inspection found no confirmed race yet.
- No physical-router L4 test is claimed.

## 2026-12-24 — Trace SSH WAN firewall update event path

- Followed the Basic Firewall page fields `sshd_wopen` and `sshd_wport` into the HTTPD variable/event map. Both independently schedule `EVM_RESTART_FIREWALL`; enabling/disabling sshd follows the SSH restart event and its firewall follow-up.
- The WAN access/port setting changes therefore do not rely on the start/stop state comparison inside `restart_sshd_unlocked()`. No production defect or source change was justified in this investigation.
- The d281878 PID-file fake-proc fixture correction still needs exact-SHA Actions verification; no green result is claimed here.

## 2026-12-24 — Close SSH firewall apply-path review; advance service lifecycle audit

- Traced `Advanced_BasicFirewall_Content.asp` through generic `/start_apply.htm`, `update_variables()`, and `ej_notify_services()`. The SSH firewall selectors `sshd_wopen`, `sshd_wbfp`, and `sshd_wport` each carry `EVM_RESTART_FIREWALL`; the event table maps it to `RCN_RESTART_FIREWALL`. A normal Apply therefore refreshes the firewall even if the SSH daemon restarter's process-state predicate does not request a daemon restart. No source defect or new regression was justified.
- Updated the handoff headings to the exact AI validator contract and recorded the current AliyunDrive WebDAV process inventory/signal-authority review as the next bounded engineering task. This documentation correction is required because the exact-head AI handoff workflow failed on the missing `## Current repository state` section. No product source changed.

## 2026-12-24 — Restore mandatory end-of-session accuracy wording in live handoff

- The exact-head AI handoff documentation contract run `51691776749` on `60f25fd0a7d2d373ad6115bbb61751ca577a4f91` failed only because `SESSION_HANDOFF.md` omitted the required sentence `The checkpoint is mandatory; a document edit is conditional.`
- Restored the validator's exact wording and made the operational rule explicit: inspect live repository and relevant exact-head Actions before ending; if all checkpoint facts are accurate, explicitly conclude without a file change or no-op commit.
- This is a standalone documentation correction because the missing mandatory contract blocks the required AI handoff Actions; no product source changed.

## 2026-12-24 — Close PID-file batch publication race regression with complete fake procfs

- Test-only follow-up commit: `d28187851c0ca7450047209b4a0fd201c9f548a0`, parent `285ca765e3ff45d0cee98a6b77832ffeccb8ab26`. The production ordering fix remains `43da8d7e8726442a46dfa78f0bc71180347a07c5`.
- Exact Process run `51690212199` originally failed because the fake procfs exposed zero numeric task entries while hiding the target. The inventory correctly rejects an empty enumeration as EIO; the expected EAGAIN race branch could not be reached.
- Updated the fake directory reader to expose an unrelated numeric PID in the hidden-target case; its stat read returns ENOENT, so the snapshot is a complete no-match. The close callback still publishes the target PID file after authority capture and before snapshot finalization. No production behavior changed.
- On exact SHA `d28187851c0ca7450047209b4a0fd201c9f548a0`, Process regression `51690693768`, Process inventory `51690693723`, HTTPD auth `51690693724`, NVRAM transaction `51690693772`, and AP/router mode `51690694009` all COMPLETED SUCCESS.
- No local compiler, MIPS firmware build, TRX artifact, or physical-router test is claimed for this test-only follow-up. The earlier DBDC/XY-C1 L3 evidence remains scoped to production SHA `1ca5eb2`.

## 2026-12-24 — Make PID batch allocation source contract independent of formatting

- The initial PID-file batch race commit expressed the entry-array allocation as a casted, wrapped calloc call. The workflow source contract accidentally required the literal one-line substring `calloc(path_count, sizeof(*entries))`.
- Relaxed only that formatting check to require both `calloc(` and `sizeof(*entries)`, while preserving the stronger ordering contract that PID-file reads precede the single shared inventory scan and identity evaluation follows it.
- No production behavior changed in this follow-up. Exact-SHA Process regression will validate the actual C compilation and race test.

## 2026-12-24 — Fix batch PID-file publication versus procfs snapshot race

- The batch PID identity reader took its one shared procfs snapshot before reading its PID-file paths. A daemon starting in that gap could publish a valid PID file after the ABSENT snapshot but before the path read; the new PID generation was then classified against an older empty process set, allowing a false ABSENT result.
- Changed the ordering to read and retain every valid PID-file authority first, then perform exactly one shared process inventory scan. Existing path rechecks still reject replacement/missing authority transitions.
- Added a deterministic fake-proc regression that publishes a PID file in the directory-close callback after the absent snapshot; the batch result must be retryable UNKNOWN/EAGAIN. Tightened the workflow source contract for this ordering.
- Exact-SHA Process and USB storage Actions pending; no local compile or router test is claimed.

## 2026-12-24 — Correct inherited-lock source checker function name

- Process run 51688521807 on 99f627e passed the K95 dispatcher shell tests, then failed in the Python checker at inherited function extraction.
- The checker expected _optware_lifecycle_lock_acquire(), but production exports optware_lifecycle_lock_acquire() without the leading underscore. Corrected that exact boundary; no shell source or test behavior changed.
- Exact-head Process Actions must confirm the checker proceeds into the remaining Optware regression assertions.

## 2026-12-24 — Fix Optware checker opener boundary after service-hook comment

- Exact Process run 51688201813 on 4c34e67 passed the K95 entrypoint dispatch and reload delivery regressions, then failed with ValueError while extracting _optware_lifecycle_lock_open().
- Production helper has an explanatory "# Managed Optware service hooks..." comment between the opener and optware_lifecycle_lock_is_inherited(). The checker incorrectly required the next line after the opener's closing brace to be the inherited function name.
- Updated the extraction boundary to the actual service-hook comment anchor. This is a source-checker correction only; no production shell changed.
- Exact-head Process run must verify the adjusted checker and subsequent startup/teardown tests.

## 2026-12-24 — Scope Optware lock mutation source contract to lock helpers

- Exact Process run 51687772421 on 101ff5f passed the K95 start/stop/reload/restart shell regression and inherited-hook fd identity tests, then failed the static checker with "Optware caller must not create or chmod the shared lock".
- The previous checker widened the check to the full lifecycle helper, which legitimately uses umask 077 in unrelated atomic hook-file and localtime staging routines. That was not evidence of shared lock mutation.
- Scoped the prohibition to the concatenated lock validation/open functions and explicitly disallowed create/truncate/chmod/chown operations targeting $optware_lock_file. Unrelated secure staging umasks remain allowed.
- No production shell code changed; exact-head Process run must verify the next assertion.

## 2026-12-24 — Align Optware source checker with split validation/open helper

- Process run 51687481023 on 65bb966 progressed through shell regressions, including the K95 entrypoint dispatch check, then failed with the static-check message “Optware default lock must live in sticky /tmp”.
- The production helper intentionally moved default-path, ownership, mode, link-count and sticky-directory validation into _optware_lifecycle_lock_validate(); _optware_lifecycle_lock_open() now only validates, opens fd 9 and confirms its inode. The old checker still searched for those validation properties inside the opener.
- Moved the default-path and path/object safety assertions to validation_policy and retained the fd-open assertion in open_policy. No production shell behavior changed. The new exact-head Process run is required to prove the corrected contract.

## 2026-12-24 — Complete the compact handoff's execution-contract wording

- Exact docs run 51687481079 on 65bb966 failed at the handoff contract after the size and mandatory heading checks passed: the compacted handoff omitted the exact phrases "one atomic main commit" and "Before context exhaustion".
- Added both required contract phrases to the existing commit-discipline section without expanding historical content.

## 2026-12-24 — Restore exact mandatory handoff headings required by CI

- The compact handoff reduced SESSION_HANDOFF.md below the 64 KiB size cap, but the first exact-head docs run (51687248289 on 90522d1) then failed because its shortened next-task heading did not match the validator's required "## Exact first action for the next GPT".
- Restored that exact heading and the validator's mandatory-checkpoint sentence without reintroducing duplicated historical text.

## 2026-12-24 — Repair Optware lifecycle static checker syntax and source boundaries

- Exact process run 51687036990 on 8e6835b confirms the K95 entrypoint dispatch regression passed, along with the Optware lock and startup/teardown shell tests. The step then failed when Python parsed scripts/check_optware_lifecycle_lock.py: a malformed quoted token at line 425 caused SyntaxError.
- The checker also encoded literal backslash-n sequences while finding shell function boundaries, and looked for /proc/$/fd/9 instead of the real /proc/$$/fd/9. Corrected the three function-boundary delimiters, lock path token quoting, and both fd-identity assertions.
- The next exact-head Process Actions run must validate this checker fix. No production shell behavior changed.

## 2026-12-24 — Compact live handoff and preserve current CI state

- The previous live handoff exceeded its 64 KiB hard limit (68,544 bytes), causing the exact-head AI handoff contract workflow to fail. Replaced duplicated historical checkpoint text with a concise current-state record; detailed historical entries remain in the existing log/archive and Git history.
- Current handoff preserves main/backup SHAs, source fixes, exact Actions pass/fail/pending evidence, and the first concrete next task. No prior work or branch was rewritten.

## 2026-12-24 — Correct event logging and contention expectations in K95 test harness

- Corrected the generated global lock stub to write real newline-delimited events rather than a literal escaped `\n`.
- Corrected the daemon-lock contention expectation: direct K95 invocation first acquires global lock, attempts per-daemon lock, then releases global lock when daemon-lock acquisition fails.
- Added a case that preserves and reports global-lock release failure after a successful daemon action.
- This is a test-only follow-up to `dec630`; no production shell code changed.

## 2026-12-24 — Update stale Optware service-hook assertions in storage workflow

- Isolated c75 storage hotplug failure at heredoc line 1136: the checker expected the pre-integration direct call `"$_optware_service" start 9>&-`, while production now routes start/rollback/stop through `optware_lifecycle_run_service` to preserve the global lock only for explicitly opted-in K95 hooks.
- Updated the three affected source-contract assertions (start, rollback stop and teardown stop) to require the shared fd-aware service adapter. No storage production code or test behavior changed.
- The c75 storage workflow's C/shell regressions had passed before this stale source assertion; this commit needs a fresh exact-SHA run to close the gate.

## 2026-12-24 — Repair the K95 dispatch test harness after global-lock integration

- Exact c75dadab process regression showed the production dispatcher was being executed in a test sandbox without its absolute `/sbin/optware_lifecycle_lock.sh` helper. This was a test fixture defect: the lock helper and hook fd handoff regression had already passed, but the extracted K95 dispatcher was not mapped to a test helper.
- Updated `daemon_stop_status.sh` to source a temp global-lock stub, stub `mountpoint -q /opt`, and assert the direct invocation order is global lock → per-daemon lock → action → per-daemon release → global release. Also cover inherited-lock reuse, busy global lock, detached /opt, operation failure, and lock-release failure.
- No production K95 behavior changed in this commit. Exact Actions on the new SHA must verify ash/POSIX shell behavior.
- Separate c75dadab USB hotplug run `51686221895` failed at a Python heredoc assertion; `services_stor.c` review shows the expected partition snapshot precedes the relevant empty-eject gate, so the precise failing assertion remains unisolated. Preserve the failure and inspect the log before editing that code.

## 2026-12-24 — Fix MiniUPnP LAN readiness policy include scope for non-Samba boards

- Historical DBDC exact push run `51681335547` on `a668d9e4e6462fb3522d76f75ef47e0a397eeeb1` passed JCG-836PRO but failed JCG-Q10Pro during RC compilation. The causal errors were undefined `miniupnpd_lan_interface_status` and readiness constants in `services_ex.c`.
- The MiniUPnP readiness helpers are used by unconditional RC code, but their header was inside the Samba-only `APP_SMBD || APP_NMBD` include guard. Moved it into the unconditional include list; Samba-specific includes remain conditional.
- Added a workflow source-contract check requiring exactly one policy include before the Samba guard. Expanded Wireless DBDC push/PR path filters to include both `services_ex.c` and `miniupnpd_lan_interface_policy.h`, so shared RC compile changes get production matrix coverage.
- Root cause and path symmetry checked against live source. No local host compile, MIPS build, TRX inspection, or hardware test was performed; validate only from exact-head Actions after publishing.

## 2026-12-24 — Close the direct K95 versus Optware unmount race

- The call graph proved the previously open hypothesis: global teardown held fd 9, but the shared service dispatcher always closed it before executing hooks; the K95 Aria2/Transmission wrappers serialized only on per-daemon fd 8. A manual K95 start could enter after the teardown stop pass and race the later swapoff/unmount.
- Added checked inherited-fd identity detection and explicit opt-in service-hook fd handoff. Direct K95 actions use a nonblocking global-lock acquire; orchestrated K95 actions reuse the validated inherited lock, then acquire the per-daemon lock in consistent global-before-daemon order. A missing /opt mount rejects delayed direct actions.
- Marked only the two managed K95 hooks for fd 9 inheritance; ordinary custom hooks still run with fd 9 closed. Daemon launch closes both fd 8 and fd 9 to prevent the long-lived process from retaining either lock.
- Added shell regressions for unrelated fd rejection, inherited inode acceptance, and marked/unmarked start/stop service fd behavior; expanded source-contract checks. Exact-SHA Process Actions pending after atomic commit; no local firmware build or physical router test claimed.

## 2026-12-24 — Audit Optware per-daemon lifecycle serialization

- Verified `K95aria2` and `K95transmission` use `pl_lifecycle_lock_acquire "optware-$SVC_PROCESS"` and release the matching lock after service operations. fd 8 is closed on the daemon launch path, preventing a live daemon from pinning the operation lock. The shared process lifecycle regression covers cross-process lock behavior; global Optware mount orchestration uses a distinct fd 9 lock with separate tests.
- No wrapper edit was justified: no concrete defect was demonstrated. Avoid blindly nesting the global fd 9 lock inside service hooks because the orchestration path may already own it. First prove any direct-call versus mount/unmount race and add a regression.
- Re-poll XY-C1 run `51682207812` and DBDC production cross-build `51681335547`; historical DBDC job state was mixed (one failed, one still running at last inspection). Do not report a firmware artifact or hardware validation without exact evidence.

## 2026-12-24 — Anchor infosvr launch-failure contract after LAN readiness

- Exact infosvr lifecycle run `51681336027` on `a668d9e4e6462fb3522d76f75ef47e0a397eeeb1` compiled and passed all GNU89/Werror/ASan/UBSan C regressions, then failed at `scripts/check_infosvr_lifecycle.py:116`. The checker extracted the first `if (start_status != 0)` in `start_infosvr_enabled_unlocked()`, which is now the intentional pre-launch LAN bridge readiness guard returning `start_status`; the assertion was intended to inspect the later `eval("/usr/sbin/infosvr", ...)` launch-failure rollback block.
- Anchored extraction to the launch statement before locating its failure branch. This preserves the assertion that launcher failure rolls back and does not leak the raw launcher status; production source and behavior are unchanged.
- Exact current-head infosvr Actions rerun is pending. The prior run's policy binaries passed; only this source-contract extraction failed. No local checkout was available for a separate run.
- Next: inspect exact-head infosvr and storage hotplug reruns, then poll the outstanding DBDC/XY-C1 builds.

## 2026-12-24 — Align storage restart contract with pre-stop MiniDLNA bridge gate

- Exact USB storage hotplug runs `51680854593` on `db281c723ec6203c49f1a3521b27a5fd29f9607b` and `51681335561` on `a668d9e4e6462fb3522d76f75ef47e0a397eeeb1` reached the final whole-caller-graph checker after their storage regressions had passed, then failed at its restart-order assertion. In `restart_dms()`, the new br0 readiness gate intentionally runs before `stop_dms_locked()` so an unready bridge cannot destroy a working MiniDLNA instance.
- The checker selected the first `mount_status > 0` occurrence as the post-stop launch gate. It now independently verifies the MiniDLNA pre-stop bridge readiness/abort guard and locates the actual post-stop launch gate after the stop-failure branch in both duplicated source-contract blocks. Production code is unchanged.
- No local firmware checkout or shell test was available here. Exact-SHA storage hotplug rerun is required; prior C and shell steps reached by those runs passed, but the source-contract step did not.
- Next: verify the exact-head storage workflow, then repair the independent infosvr lifecycle checker failure without changing production behavior.

## 2026-12-24 — Gate Ralink 802.1X authenticator startup on confirmed LAN readiness

- `ralink.c` writes `EAPifname=br0` and `PreAuthifname=br0`; both radio-band authenticator entrypoints could launch `rt2860apd`/`rtinicapd` before the boot-time bridge-bound service preflight. Added a fail-closed readiness check in the `requires_8021x` branch immediately before each launch. Non-enterprise modes are unchanged; a blocked launch preserves the actual positive readiness error or returns `EIO` for invalid/negative status.
- Added the shared bridge service errno helper and GNU89 regression cases for success, positive errors, and invalid/negative errors. Reused the helper in `services.c`; added the 802.1X source-order contract to `wireless-radio-state.yml` and ensured the workflow watches the shared policy header.
- Wireless-radio-state exact run `51681335783` passed all tests including the new source contract. LAN bridge run `51681335923` initially failed only on a stale source assertion; C policy and service-wait tests had passed. Updated `check_bridge_init_waits.py` in `064b80b`; exact rerun `51681577000` passed.
- Other `a668d9e` exact-SHA gates passed: process inventory, VPN, MiniDLNA, WAN route, handoff contract, workflow-size; descendant HTTPD run `51681577030` passed. DBDC production cross-build `51681335547` and XY-C1 `51681336028` remained in progress at the last poll; no firmware artifact/build PASS or physical hardware validation is claimed.

## 2026-12-24 — Align detect_link lifecycle contract with checked LED retry guards

- Parent/main SHA: `f51ec4b4a8af546900ee7d759697822569e19013`.
- Exact-SHA detect_link run `51680222717` on `dfc80efcfe6d1336992af1dca1e9f1936807646a` passed every C regression but failed its final source contract because it still required the old WAN-only link-change condition. Checked NVRAM selector failures intentionally retry for WAN and LAN, so the guard includes `dl_led_nvram_wan_error` and `dl_led_nvram_lan_error`.
- Updated the workflow assertion to validate the new fail-closed retry guard and publication-before-handler ordering. No production source changed.
- Exact-SHA RC LED run `51680222727` completed SUCCESS. XY-C1 `51680222722` was still IN_PROGRESS at the last poll during an IAPP firewall lifecycle check; recheck after push.

## 2026-12-24 — Retry failed detect_link LAN LED selector reads

- Parent SHA: `511c16fb1001dbb10533ca590c62ed5ac4cd3aef`.
- Review found the LAN callback cached the old link state before reading the checked LED selector. If NVRAM failed at that point, no retry happened until the next physical link transition.
- Added `dl_led_nvram_lan_error != 0` to the callback's update condition, matching the WAN/WISP retry behavior. The per-selector error is now retried each poll until it recovers, without forcing LED output while unknown.
- Parent RC LED run `51680126697` and detect_link run `51680125958` were queued/in progress at last poll; descendant Actions pending.
## 2026-12-24 — Preserve detect_link LEDs when NVRAM selectors are unreadable

- Parent SHA: `d6ebc9b047fca49058fbceefb5fb516bcb0fcac2`.
- `detect_link.c` used unchecked `nvram_get_int()` for WAN/LAN/USB LED selectors in link-change callbacks, WISP recovery, USB mode selection and full LED refresh. Backend errors collapsed to the disabled selector and could change physical LED/USB trigger state.
- Added `rc_led_nvram_read_int_status()` preserving missing-key zero and atoi-prefix compatibility while returning backend/parse errors with unchanged output. Detect_link now uses `nvram_get_checked()`, retains affected state on failures, rate-limits error/recovery logging and retries failed selector reads.
- Added GNU89/Werror/ASan/UBSan policy regressions and extended RC LED workflow triggers/source-contract coverage to detect_link.c.
- Exact-SHA RC LED/detect_link/XY-C1 Actions pending at commit creation; no router hardware test claimed.
## 2026-12-24 — Gate LAN-bound launchers and PPPoE relay on confirmed bridge readiness

- Boot-time `infosvr`, LLTD and `networkmap` were gated at `start_services_once()` (`33549c2`), then the same prerequisite was placed in the public launchers (`36faf21`) so firmware-update restoration and recovery callers cannot bypass it. The LAN readiness regression completed SUCCESS on `36faf21` (`51678942565`).
- The networkmap checker was adjusted after its old source assertion rejected the new guarded assignment; exact rerun `51679037060` on `ac0fc83` passed all tests and source checks.
- `set_passthrough_pppoe(1)` now refuses to start an absent PPPoE relay until `lan_interface_readiness_status()` confirms the `br0` bridge. The gate executes before WAN-interface snapshot and launch, and keeps running/stopping semantics unchanged. Its checked-interface regression and source contract passed in exact-SHA WAN route run `51679244433` on `ae1d7b3`; the full workflow completed SUCCESS.
- XY-C1 build `51679244456` and process inventory/lifecycle run `51679244549` were still IN_PROGRESS at the last poll. No TRX/artifact or full process-workflow result is claimed. No local target build or physical router test was performed.
- Next: poll those two Actions runs, then establish whether `lanauth` binds to `br0` before considering a further gate. Continue from current main; frozen backup remains read-only.

## 2026-12-24 — Preserve WAN LED state on NVRAM backend errors

- Parent SHA: `ac0fc831f3270c6f2510b8712f1ef0cf1ae27e2e`.
- `control_wan_led_isp_state()` used unchecked `nvram_get_int("front_led_wan")`; a backend error collapsed to the same zero value as a missing/disabled selector and silently skipped updates.
- Switched to existing `get_nvram_int_checked_status()`. Missing keys preserve legacy zero default; backend or parse errors are logged and return before any LED change.
- Extended RC LED workflow triggers/source contract for the WAN LED consumer. The existing WAN route regression already compiles the checked NVRAM integer policy tests.
- Exact parent Networkmap `51679037060` and HTTPD auth `51679037073` were queued when prepared; this commit's exact-SHA Actions pending.
## 2026-12-24 — Correct VPN source-check path assertion

- Parent SHA: 17e62929e20ab2909dc4df9c92c76a1468410056.
- Exact-head VPN run 51678136406 passed the new xl2tpd control FIFO policy C regression (GNU89/Werror/ASan/UBSan), existing client FIFO regression, xl2tpd LAC control policy and detached pppd tests, then failed at the Python source contract because its literal used hyphens instead of underscores in the actual test source filename.
- Corrected the source contract to assert the exact test path and the hyphenated /tmp executable separately. This is checker-only; no production code changed.
- Parent process umbrella, xl2tpd PID-file, MiniUPnP, 802.1x and AI docs checks passed. Parent XY-C1 and the exact-head Process/NVRAM/HTTPD jobs were still running; no firmware L3 claim.
- Next: inspect corrected exact-head Actions and continue a separate source-backed repair slice.
## 2026-12-24 — Extract and directly test xl2tpd control FIFO trust policy

- Parent/source SHA: `4dec1e94082c8828638415a39bbb6c80a376d3ce`; exact-head parent VPN/process/NVRAM/HTTPD/AP, xl2tpd PID, MiniUPnP, 802.1x, workflow-size and AI documentation checks all passed. Parent XY-C1 run `51677290555` was still at Build XY-C1 at this checkpoint.
- Factored the daemon's opened-FIFO metadata rule into `xl2tpd_control_fifo_policy.h` and switched production `open_controlfd()` to use the same helper. This preserves fail-closed behavior while making its checks directly unit-testable.
- Added GNU89/Werror/ASan/UBSan cases for valid single-link FIFO, NULL and non-FIFO, owner mismatch, permissive/setuid mode bits, and zero/multiple links. Added Makefile header dependency and VPN push/pull filters plus the executable test step.
- Exact follow-up SHA Actions were pending at commit creation; no local cross-build or physical-router test claimed.
- Next: inspect exact-head VPN and XY-C1 runs, fix observed failures, then resume a distinct RC/service or network-state defect.

## 2026-12-24 — Harden the privileged xl2tpd control FIFO trust boundary

- Base SHA: `9304f271e2d298b84a597a702723260e7126a8a6`; atomic production, regression, checker, workflow-filter and handoff update.
- The root xl2tpd startup ignored FIFO creation failures and opened its control endpoint under world-writable, non-sticky `/var/run` without rejecting symlinks or validating inode ownership/mode. A path race could substitute attacker-controlled input for root control commands.
- xl2tpd now fails closed on stale-path unlink or FIFO creation errors, opens with `O_NOFOLLOW`, and validates the opened descriptor as a single-link FIFO owned by its effective UID with exact mode 0600. The rc writer applies the same metadata policy after `fstat()`.
- Added regression cases for wrong owner, permissive mode, extra link, non-FIFO type, NULL metadata, and a real writer-open rejection after changing FIFO permissions. The source checker now verifies the privileged daemon checks and the workflow watches the daemon source.
- Validation at commit creation: not run locally; exact-SHA VPN sanitizer/checker and XY-C1 build/TRX Actions pending. No router hardware test claimed.
- Next: inspect exact-SHA VPN/XY-C1 Actions, fix any concrete failure, then continue an independent source-backed audit outside the FIFO slice.

## 2026-12-25 05:48 CST (UTC+8) — Reset Optware config directory before mkdir failure injection

- Base SHA: `f9bf8b13f3cd1a28963e33fdffd19b16f2c7bad9`; test-only fix for the exact-head process regression failure on `523a89b`.
- Actions passed shell syntax and all earlier process checks but the Optware daemon suite reported `transmission-daemon accepted a failed required-directory creation`. The preceding new removable-media symlink cases invoke the extracted startup function and may create the config directory before the later injected mkdir error is configured, so the test never reached its failing `mkdir -p` branch.
- Remove the temporary config directory immediately before setting `PL_FAIL_MKDIR_PATH=$DIR_CONF`; the first required-directory iteration must then execute the injected failure. The production hook is unchanged.
- Validation: the same exact-head 523a process job failed only at this pre-existing required-directory injection check; this fix must rerun the full process-lifecycle suite. Current newer SHA Actions were queued at the last poll.
- Next: inspect the exact-head process and XY-C1 runs, especially the Optware daemon start regression.

## 2026-12-25 05:44 CST (UTC+8) — Use real newlines in Aria2 stale-stage fixtures

- Base SHA: `6e0e3d56bbb6aedfa7ad50ba2fea5a89e995b028`; test-only correction.
- Static read-back caught both newly added stale-stage marker fixtures with a doubled backslash in the single-quoted `printf` format. Replaced each with a single `\\n` escape so the test compares marker contents rather than literal backslash-n text.
- Source cleanup behavior is unchanged. The exact-head Actions queued for `6e0e3d5` may run against the earlier fixture version; this corrected SHA must be validated independently.
- Next: inspect the exact-head Process lifecycle and XY-C1 jobs after publication, including whether any superseded run was cancelled.

## 2026-12-25 05:42 CST (UTC+8) — Recover stale Aria2 RPC staging files after interruption

- Base SHA: `523a89b5d4d0f9d930ffffed29456b1ecdf972a3`; atomic source + regression update.
- The token and migrated config are staged in same-directory files using noclobber and then linked/renamed. A power loss after token publication but before temporary unlink could leave the token stage file. On the next boot, the durable token is reused, so the same deterministic stage name would collide with `set -C`; a stale config stage could similarly prevent authentication migration forever.
- The RPC helper now removes those two private stage names after validating the durable token and before re-staging. The config directory is already checked as a real directory and restricted to mode 0700; cleanup unlinks a stale symlink itself rather than following its target.
- Added regression setup with a stale regular secret stage and a stale config-stage symlink to an outside marker. Legacy credential migration must recover, remove both stage entries, preserve the marker target and reuse the original token.
- Validation: the previous `523a89b` exact-head process lifecycle and XY-C1 jobs were still pending at the last poll; this follow-up needs a new exact-SHA run. No local shell execution or target-device test is claimed.
- Next: inspect exact-head process lifecycle/XY-C1 runs; on a passing head continue the P1 configuration and daemon lifecycle audit.

## 2026-12-25 05:39 CST (UTC+8) — Complete Aria2 RPC migration regression and stabilize Optware fixtures

- Base SHA: `0d1f29a44cef37b9220fb001b4ceb0aeec4077ac`; rebuild the shared test file from its clean pre-RPC-test version to discard the incomplete duplicate tail from the previous generated edit.
- Fixed the missing `PL_FAIL_MKDIR_PATH` default that caused Transmission storage-symlink checks to abort under `set -u` before reaching the production guard.
- Added the Aria2 RPC helper to the test extractor, then regressions for the fresh random 128-bit token, mode 0600, stock admin/admin migration with stable token reuse, preservation of custom basic credentials, and a symlinked token path that must not modify its external target or launch the daemon.
- Replaced both staging suffixes with the generated random token, avoiding the truncated PID suffix found in the previous source edit. The token and config temp files remain in the private mode-0700 config directory and use no-overwrite/atomic publication.
- Exact-head process and XY-C1 runs for `0d1f29a` are still active; the earlier `8c7911e` process run failed in the Transmission fixture due to the missing failure-path initialization. This commit is the next required validation point.
- Next: inspect the new SHA's shell syntax and Optware test step; correct any real failure before resuming the P1 audit.

## 2026-12-25 05:30 CST (UTC+8) — Remove the legacy Aria2 admin/admin RPC default

- The Optware Aria2 boot hook still generated `rpc-user=admin` / `rpc-passwd=admin` while binding RPC to all interfaces. The modern `trunk/user/aria2/aria.sh` path already uses a private random `rpc-secret`, but the separate legacy Optware hook bypassed that protection; the recently added config mode 0600 only protected the credential file from local filesystem readers, not from LAN RPC clients.
- The Optware hook now generates a 128-bit lowercase-hex token from `/dev/urandom`, publishes it without overwriting an existing secret leaf, stores it as `aria2.rpc-secret` with mode 0600 under the mode-0700 config directory, and atomically replaces the legacy credentials with `rpc-secret=` before launch. Existing custom username/password or secret settings are preserved; the stock `admin/admin` default is migrated on next start. The secret is never written to logs; the log points to the file path for AriaNg setup.
- Expanded the shared Optware host regression to verify secret entropy/format, file permissions, fresh-config defaults, migration/reuse of an existing token, preservation of custom basic auth, and rejection of a symlinked secret file without touching its target.
- Validation: not run locally in this connector-only session. Exact-head Process lifecycle Actions on the previous commit `8c7911e` are queued/running; this commit must receive a new exact-head lifecycle and XY-C1 build.
- Next: inspect exact-head Aria2/Transmission Optware regression logs; correct any test-fixture or POSIX-shell issue before calling the legacy RPC path verified.

## 2026-12-25 05:23 CST (UTC+8) — Correct Aria2 outside-marker fixture newline

- Base SHA: `20ffa2433ed61401fdd6a74d2a0b906b844cbdf0`; test-only follow-up to the Optware Aria2 storage symlink cases.
- Static inspection found the marker fixture used a doubled backslash in a single-quoted `printf` format, which writes literal backslash-n bytes instead of a line ending. Replaced it with the unambiguous `printf '%s\\n' 'do-not-modify'` form so command-substitution comparisons test marker contents rather than escape spelling.
- Production checks are unchanged. The 20ffa exact-head Process lifecycle, inventory and XY-C1 jobs are still running; this fix must be exercised by the next exact-SHA process job.
- Next: inspect this commit's Actions and confirm the shared Optware daemon test executes all three Aria2 symlink cases and the Transmission path cases.

## 2026-12-25 05:19 CST (UTC+8) — Reject symlinked Optware Aria2 download paths

- The peer Optware Aria2 hook selected `/media/AiDisk_*/share/Download/Complete` using only `-d` and mountpoint text. It followed symlinked `share`, `Download` or `Complete` components, then ran recursive permission changes and launched the daemon against that path. This is the same removable-media trust boundary as the Transmission Optware hook.
- Added an absolute-path component check to the Aria2 hook. It skips a mounted candidate with a symlink anywhere in the download path, validates config/download directory components before creation and rechecks them after creation before chmod/chown/launch.
- Extended the shared Optware regression with symlink cases for `share`, `Download` and `Complete`; each must fail before launch and leave an outside marker and directory mode unchanged. The test extractor now sources both service-specific path helpers.
- Validation: no local shell/firmware checkout in this connector-only session. Exact-head Process inventory/lifecycle and XY-C1 Actions will verify the combined Aria2 and Transmission path guards.
- Next: inspect the exact-head Optware regression and firmware build; do not treat the legacy path checks as race-free descriptor pinning.

## 2026-12-25 05:14 CST (UTC+8) — Keep Transmission symlink fixture cleanup leaf-safe

- Base SHA: `dfe129d8f591993f1a232193efccc2c585bd9b08`; test-only correction to the new Optware Transmission storage symlink cases.
- Split cleanup by attack shape: remove only the symlinked `share/Download` leaf for the root case, or only the symlinked `share` parent for the parent case. Do not pass the non-empty real `share` directory to `rm -f` after the root-leaf test.
- Production path checks are unchanged. The exact-head process-lifecycle Actions will validate the helper extraction, NUL-free shell fixture setup, all symlink cases and the complete existing lifecycle suite.

## 2026-12-25 05:12 CST (UTC+8) — Reject symlinked Optware Transmission storage roots

- The newer `trunk/user/transmission/transmission.sh` path already pins removable-media roots and writable child directories by descriptor, but the Optware boot hook `trunk/user/optware/K95transmission` independently launches the daemon directly as root and previously followed symlinks in `/media/AiDisk_*/share/Download/{Complete,Incomplete,Watch}`.
- Added a fail-closed path-component check to the Optware hook. A mounted drive whose managed `share/Download` path or any parent is a symlink is skipped; before directory creation and any later chmod/chown/launch, the config, download, incomplete, watch and log paths are checked for symlinks, then rechecked after creation.
- Extended the Optware start regression with symlinked `share/Download`, its `share` parent and each writable child. Each attack must report failure without launching the daemon or modifying the outside target.
- Validation: no local firmware checkout in this connector-only session. Exact-head Process inventory/lifecycle and XY-C1 Actions are required. At this checkpoint the be4cc614 Adbyby fixture repair had passed the AI-doc and lifecycle-inventory checks; the 151-step fail-closed suite was still running.
- Next: inspect the exact-head Optware regression and firmware build; if green, review the remaining legacy Optware service boundaries rather than duplicate the already-pinned modern Transmission wrapper.

## 2026-12-25 05:03 CST (UTC+8) — Reset Adbyby procfs between publication-failure cases

- Exact-head Process inventory/lifecycle run `51669261853` on `7c8e172` passed the other preceding lifecycle checks but failed `Validate Adbyby detached startup readiness and restart status`: the `adbyby_restart_dhcpd` failure case returned the earlier readiness error instead of the injected status 34.
- The test's five-stage failure loop reset event/state files but left the synthetic `/proc/123` executable/stat identity from the previous detached child. Those iterations are independent launch scenarios; stale proc metadata made the next readiness probe non-deterministic. Call the already-defined `reset_daemon_fixture()` before each launch, as the other independent test cases already do.
- Test-only repair; no Adbyby production code changed. Re-run the exact-head process lifecycle workflow on this new SHA and inspect the next causal failure if any.
- The required dev-log rolling-window archive was committed separately at `b69c6da`; root now retains 21 dated records.

## 2026-12-25 04:57 CST (UTC+8) — Batch-archive the oldest root development-log records

- At base main `7c8e17205845af07e11791e5171a6287c25d0200`, the newest-first root log contained 122 complete dated records, exceeding the protocol's 119-record pre-commit ceiling. Archived the oldest 102 entries, oldest first and without rewriting their entry contents, as `docs/dev-log/2026/12/part-080.md`; the 20 newest prior records remain in `dev_log.md`.
- Updated `docs/dev-log/INDEX.md` with the archive's exact 112442-byte size, Git blob SHA, date range, record count and pre-rotation source blob SHA. Root log now has 21 records after this rotation entry.
- This housekeeping is required by the exact-head AI handoff check, which failed at 7c8e172 with the 122-record root window. The Aria2/Transmission private config work remains on main; latest process-lifecycle and XY-C1 Actions were still running at the time of this checkpoint.
- No production source changed in this archive-only commit. Next: poll exact-head process-lifecycle and XY-C1 validation, then inspect the Aria2/Transmission privacy regressions on the latest commit.



---

## 2026-12-25 05:54 CST (UTC+8) — Enforce a private Aria2 config directory

- Base SHA: `e3f740beac0e11889f13ff9277fe525aa143b6b8`; one atomic source/test/log change.
- The file-level 0600 checks protect current Aria2 config and session files, but a pre-existing permissive config directory could still let its owner replace them. The launcher now enforces mode 0700 on the real config directory before touching either file, and still rejects symlinked directories.
- Extended the Optware lifecycle regression to harden an existing 0755 directory and refuse a directory symlink without changing its real target or launching the daemon.
- Validation: exact-head process lifecycle test at `0e366a3` reached the new file/symlink checks but failed only because the test had not restored its readiness-call log after the extra successful security start. That fixture was corrected in `e3f740b`; this directory hardening is a further follow-up and requires a fresh exact-head run.
- Next: inspect exact-head process lifecycle and XY-C1 Actions for this change; fix only causal failures.

## 2026-12-25 05:52 CST (UTC+8) — Preserve Optware readiness-call fixture counts

- Base SHA: `3dbfd86eacf13aebfdae91e9d6db676da7192ae8`; test-only correction for the Aria2 and Transmission config privacy regressions.
- Exact-head process lifecycle run `51668755967` reached the end of the Aria2 permission/symlink cases, then failed an existing assertion that counts readiness-helper calls. The new hardening test correctly invokes one extra successful start; the fixture preserved the launch-call log but initially forgot the matching readiness-call log. It now snapshots and restores both records for both daemon tests, keeping the original "three readiness checks" assertion independent of the added security exercise.
- No production code changed. The next exact-head process lifecycle run must validate both private-file and private-directory changes together.
- Next: inspect process lifecycle and XY-C1 Actions for this repair SHA; triage any remaining test failure before continuing the service audit.

## 2026-12-25 05:49 CST (UTC+8) — Restrict Transmission config metadata

- Base SHA: `0e366a363b85d442f35ea4824b22c648b083aff2`; one atomic change updates the Transmission Optware launcher, combined Optware start regression and this log.
- The bundled Transmission 3.00 source sets the daemon umask from its config and defaults it to 022. Its config directory stores `settings.json` (including RPC auth settings), resume metadata and other state. A default 0755 directory makes mode-0644 files readable to every local account even when the daemon itself uses the configured umask.
- The launcher now rejects a symlink/non-directory config path and enforces mode 0700 before launching. This also hardens pre-existing installations without changing Transmission's own file-creation umask or storage directory permissions.
- Added regressions for fresh and pre-existing directory permissions and a symlinked config directory; the daemon must not launch or modify the real target through the symlink.
- Validation: exact-head Actions for the preceding Aria2 privacy commit `0e366a3` are still running; this combined Transmission/Aria2 head will receive a fresh process-lifecycle and XY-C1 run.
- Next: inspect exact-head combined Optware lifecycle and firmware Actions; if they pass, audit the next service configuration boundary.

## 2026-12-25 05:45 CST (UTC+8) — Isolate Aria2 permission regression fixtures

- Base SHA: `4ce80ad66b9211d6e1888c7ff51e80b9ca045488`; test-only fixture repair for the previous Aria2 privacy change.
- The new symlink tests now restore a regular 0600 session file before the existing launch-status assertion and restore the original launcher-call log after their isolated extra start. This keeps permission tests independent and preserves the pre-existing assertion that exactly three successful readiness launches plus one failed launch are counted.
- Production code is unchanged. Exact-head Process inventory/lifecycle and XY-C1 runs will validate the combined source and fixture changes.
- Next: inspect the exact-head Actions results; follow up if the optware wrapper tests or firmware build identify a regression.

## 2026-12-25 05:43 CST (UTC+8) — Protect Aria2 credentials and session state

- Base SHA: `a5e78de676538e9fa694f9f066a846ab31c64627`; one atomic change updates the Optware launcher, startup regression and this log.
- The Aria2 config contains RPC credentials, while the incomplete session list can contain credential-bearing URLs. Both were previously created/touched under the caller's default umask and could be world-readable. The launcher now rejects symlink/non-regular config and session paths, creates new files with umask 077, and forces existing and new files to mode 0600 before daemon launch.
- Added host regression coverage for private modes on fresh and pre-existing files, plus symlinked config/session targets; targets must remain untouched and the daemon must not launch.
- Validation: not run locally in this connector-only session. Exact-head Process inventory/lifecycle and XY-C1 firmware Actions are required after publication; the a5 process umbrella passed and its XY-C1 build was still in progress when this change was prepared.
- Next: inspect exact-head process lifecycle and XY-C1 results, then audit peer Optware daemon config/session files for the same permission boundary.

## 2026-12-25 05:34 CST (UTC+8) — Include Aria2 and Transmission in XY-C1 build triggers

- Base SHA: `a2e29e699b2bbb7b3e5c7748f835eed86b08f9e8`; CI path-filter correction plus this evidence log.
- The process-identity work changed firmware-packaged service launchers, but the XY-C1 firmware workflow's push path filter did not include either package directory. As a result, the Transmission host Actions passed on this SHA, but no XY-C1 build was scheduled for the Transmission change; the previous Aria2 firmware build belonged to an ancestor SHA.
- Added `trunk/user/aria2/**` and `trunk/user/transmission/**` to the XY-C1 firmware-validation path filter so future source, package and regression changes in these directories run the actual firmware build.
- Verified evidence as of this edit: Aria2 identity workflow on `57ef479` PASS; Aria2 path-confinement firmware/package test on `c7cc3fb` PASS; Transmission identity + reload workflow on `a2e29e6` PASS; previous XY-C1 source build on `a7a4483` PASS. The a2 process-lifecycle umbrella/inventory workflows are still running and must be polled to completion.
- Next: verify the XY-C1 firmware job and the process-lifecycle workflows on this exact path-filter commit; do not infer a target build from the ancestor Aria2 run.

## 2026-12-25 05:29 CST (UTC+8) — Correct Transmission override fixture byte quoting

- Base SHA: `4df7ec4049b26c6dd02bef09a0963e9f682408d5`; test-fixture-only follow-up.
- Corrected the newly added argv-injection loop to emit actual NUL separators with shell `printf '%s\\000'`. The earlier generated fixture contained doubled backslashes, which would have written literal text instead of NUL bytes; the current fixture has no fragile shell line continuations.
- The source validator and runtime behavior are unchanged. Exact-head Transmission Actions will verify shell syntax, static contract and lifecycle cases.
- Next: inspect the exact-head Transmission Actions, then resolve remaining pending Aria2 build and XY-C1 runs.

## 2026-12-25 05:26 CST (UTC+8) — Reject Transmission argv path escapes

- Base SHA: `57ef4791aa6da1500d209f3dc012a812e9855d18`; one atomic main commit covers the controller, lifecycle regression, source checker and this log.
- Source review of the repository's bundled Transmission 3.00 confirms `getConfigDir()` stops at the first `-g/--config-dir`, while `parse_args()` applies `-w/--download-dir`, `--incomplete-dir`, `-c/--watch-dir`, `-e/--logfile` and `-x/--pid-file` values to the running daemon. The process identity gate previously accepted any argv containing the expected pinned `-g`, logfile and pidfile fragments, and did not reject download/incomplete/watch path overrides. A same-binary process could therefore carry fd 5 but select an earlier external config directory or redirect storage via `-w`.
- The identity gate now counts NUL-bounded option prefixes, requires exactly one config-dir/logfile/pid-file option across short and long aliases, and rejects command-line download-dir, watch-dir and incomplete-dir overrides. Existing exact expected argument/value tokens remain mandatory.
- Added injected cases for earlier/duplicate/long-form config-dir, log/pid options and download/watch/incomplete directory escapes; every case must be ABSENT and must never be signalled.
- Validation: no local firmware checkout in this connector-only session; exact-head Transmission Actions are the required check after publication.
- Next: inspect the exact-head Transmission lifecycle run and finish the Aria2 path-confinement + firmware Actions that were already queued.

## 2026-12-25 05:16 CST (UTC+8) — Repair Aria2 source-contract wording

- Base SHA: `c7cc3fbd4399950ee4a69bc0fec8c92bb3c5d7f5`; this is a checker-only repair following the exact-head Aria2 identity workflow failure.
- The shell syntax step passed. The source-contract step failed before executing the lifecycle regression because it asserted an older explanatory comment about `hexdump`/ `od`, while the production validator's current comment documents the NUL-delimited argv contract. Updated the assertion to bind to that current, relevant contract instead of stale prose.
- The Aria2 lifecycle test was skipped by Actions after the source-contract failure; it must be exercised on this repair SHA before declaring the Aria2 change verified.
- No local checkout was available in this connector-only session. Exact-head Actions are the validation source.
- Next: inspect this commit's Aria2 identity job first; then finish exact-head path-confinement, process-lifecycle, USB-storage and XY-C1 runs.

## 2026-12-25 05:10 CST (UTC+8) — Reject duplicate Aria2 confinement overrides

- Base SHA: `1a72c106880ef5d364580fe06ff93c92a217e891`; one atomic change across the launcher, process-identity regression, source checker and this log.
- The Aria2 identity probe previously accepted a cmdline merely containing the pinned `--dir=/proc/self/fd/9/.` and config tokens. aria2 applies the last repeated command-line value, so an instance with an appended `--dir=/tmp/...` (or short `-d`) could still be mistaken for the storage-confined daemon. The validator now counts NUL-bounded option-name tokens, requires a single directory and input-file option across long/short aliases, rejects duplicate config/session/RPC/daemon options and `--no-conf`, and checks exact NUL-bounded required tokens.
- Added injected regressions for duplicate long `--dir`, short `-d`, and `--conf-path`; these processes must be classified as definite non-matches and never signalled.
- Validation: no local firmware checkout in this connector session. Exact-head Aria2 Actions will run after publication; no result is claimed yet.
- Next: inspect exact-head Aria2 identity and path-confinement Actions; if PASS, continue the P1 service lifecycle audit with concrete source-backed findings.

## 2026-12-25 04:58 CST (UTC+8) — Align PID identity errno checker with shared snapshot helper

- Base SHA: `a7a44833450350298cf7e9ae3e25eddc843498b2`; checker-only correction in `scripts/check_process_lifecycle_integration.py`.
- The process inventory/lifecycle umbrella failed at its static checker after the PID identity failure branch was factored into `process_pidfile_read_identity_from_snapshot()`. The checker still required the local errno capture in the public wrapper. It now verifies the helper's saved-errno normalization and separately asserts that the public wrapper preserves errno across `process_snapshot_release()`; no runtime checks were weakened.
- Focused checker execution is delegated to the exact-head Process inventory/lifecycle Actions run. No local checkout or tests are claimed.
- Next: inspect exact-head MiniUPnP daemon/configuration and XY-C1 Actions; triage any first causal failure.

## 2026-12-25 04:57 CST (UTC+8) — Gate MiniUPnP startup on live LAN identity

- Base SHA: `15aa0dbf5f2f339f43f68294c99491009340d715`; this commit contains the complete source/test/workflow slice.
- Corrected the LAN readiness probe placement: snapshot `lan_ifname` together with the LAN IPv4 identity, verify the live interface is present, administratively UP, and owns the configured IPv4 address, then gate MiniUPnP config publication/startup. A failed probe now returns a fail-closed errno; failed config-stage cleanup is restored to its original cleanup-only behavior.
- Repaired the strict GNU89 regression test declaration and the workflow path-filter list for the new policy header. Added a source contract requiring live interface and address checks to precede configuration publication.
- Validation: not run locally in this connector-only session. Exact-head Actions on THIS COMMIT are the required validation; target firmware and hardware results are not assumed.
- Next: inspect exact-head MiniUPnP, process-lifecycle, and XY-C1 Actions; triage the independent process-lifecycle checker mismatch.

## 2026-12-24 — Handoff contract literal and checkpoint-head correction

- The AI handoff documentation contract run 51654931859 on f63fe284 failed on one literal requirement: the handoff must include the phrase `one atomic main commit`. The cross-session mandate expressed the rule but omitted the exact required wording.
- Corrected the handoff with the required literal phrase and synchronized the checkpoint pointer: f63fe284 is the docs checkpoint commit; 64d4be5 is its production/source-test/checker parent. The frozen backup remains 72f4f157.
- The corrected handoff must be revalidated on the new exact SHA. Do not mark run 51654931859 PASS; it remains a historical FAIL for this missing phrase.
- Current production CI facts remain: VPN lifecycle 51654504174 and HTTPD security 51654504277 PASS on 64d4be5; the XY-C1 build run 51654275174 on ccb0c47 is still the pending L3 gate at the last poll.

---

## 2026-12-24 — Fence WAN PPP callbacks before readiness rollback

- Review of the direct single-WAN detached-pppd readiness path found that rollback attempted to advance the shared PPP callback generation, logged an error if that fence failed, but still killed pppd. ip-up/ip-down callbacks hold the generation-state lock while applying interface and route state; if the fence times out or the state file cannot be updated, killing the child anyway permits an in-flight callback to finish after startup has been classified as failed.
- Refactored rollback into a fence stage and a scoped link-PID stop stage. The stop stage is invoked only after the callback-generation fence succeeds. On fence failure, pppd stop is skipped, the cleanup error is retained, and the original readiness error remains the primary startup failure. This avoids terminating a child while callback state is still mutable.
- Added policy-level regression coverage for negative errno and positive errno fence failures (stop callback not invoked), successful fence-before-stop ordering, stop failure and errno preservation. The exact VPN lifecycle run 51654504174 on current main 64d4be5 passed; its log includes “VPN client detached pppd identity/readiness rollback regression: PASS” and “direct WAN PPP detached-child readiness and scoped rollback contract: PASS”.
- Two intervening failures were source-checker mismatches and were repaired in atomic checker-only commits: function-signature newline escaping, then the stale stop-call assertion moving to the extracted stop callback. Current exact-main VPN lifecycle and HTTPD security runs 51654504174 and 51654504277 both PASS.
- On production parent  ccb0c47: process lifecycle umbrella 51654275126, process inventory 51654275139, AP/router mode 51654275136, WAN DHCP 51654275145, WAN route status 51654275162, NVRAM boundary audit 51654275118, IPv6 service-type 51654275083 and PPP options stability 51654275241 PASS.
- XY-C1 firmware run 51654275174 on ccb0c47 remained IN_PROGRESS (Build active; TRX/artifact pending); do not claim L3 until it finishes with a verified artifact. No local full build or router/L4 test.
- Commits: source/test fix ccb0c47f209b3b7e5ebfc3e69d6f2fa841f45ca4; checker signature fix 77130b9cb3ce6147e10dd4e2f772b161eb8e2d0c; checker target fix 64d4be5eef687cffe324196a49d85ae0ce2abcc3.
- Next: poll XY-C1 51654275174, then inspect remaining multi-WAN/L2TP PPP runtime startup integration. Main at checkpoint: 64d4be5eef687cffe324196a49d85ae0ce2abcc3; backup remains frozen at 72f4f157a084f8184b9597ca5bf334b8080e5807.

---

## 2026-12-24 — Empty argv0 fixture correction and firmware CI closure

- Corrected the shared process lifecycle regression fixture to write two actual NUL bytes, so it exercises empty argv0 rather than a missing terminator. Commit: 3bef1772b5df6b1b3ec23c73c8681a5d66427b8f.
- Exact-head process inventory/lifecycle umbrella 51649234488 passed all 152 steps on 3bef177; log explicitly reports “all-NUL argv0 remains UNKNOWN and cannot be signalled: PASS”. Process lifecycle inventory 51649234547 also passed; artifact 17793369822.
- AI handoff contract and workflow-size guard passed on 1cb96bd (runs 51648832662 and 51648832558).
- XY-C1 run 51647740632 passed Build, TRX verification and artifact upload on production SHA 324b65f. Artifact 17794226370, 13,013,968 bytes. Descendants to 3bef177 changed only workflow/docs/test files; production inputs are identical. L3 host validation is satisfied; no physical-router test or L4 claim.
- Inventory covered 10,853 tracked blobs and 7,585 scanned text files, zero missing candidates and zero read errors.
- PopTop and xl2tpd Debian init files are packaging-only; Padavan ROMFS targets install daemon binaries but do not ship those init scripts. No code change was made.
- Next: review active PPP/daemon runtime wrappers and fix only a concrete source-backed defect.

---
## 2026-12-24 — Exact argv0 identity and CI contract repair

- Shared process identity now rejects an empty first NUL-delimited argv[0] as UNKNOWN. The regression confirms direct process identity, aggregate process state and stop all fail closed, with no signal sent. Commit: `324b65ff2b871b955d9085f72a9ff3e496ebf78a`.
- Updated stale source contracts for the hexdump argv[0] parser and the K95 exact `/proc/mounts` field check; those production paths already had the intended behavior. Commits: `7dff919773a920f4be01d314f14f47fcf96cc01f`, `6104a5abd73c9a413b9b72ec7103d105af8c0b16`.
- Exact SHA `324b65f`: Process lifecycle inventory, DDNSTO, FRP, DNS Forwarder and iperf3 workflows PASS. The process umbrella's shared shell lifecycle regression, Optware lifecycle lock/startup/teardown and Adbyby stop/start postcondition steps PASS. It then failed only because the firmware-update printer snapshot Python checker double-escaped newline delimiters and raised IndexError after the C regression passed.
- Workflow-only correction `9ddaf2bfdb7e130b8182181e9057ba2eb1eb8e57` fixes that delimiter. Exact-SHA HTTPD security and workflow-size guard PASS; process umbrella `51648346831` was IN_PROGRESS at the last poll. AI handoff contract `51648346758` exposed the missing literal rule “one atomic main commit”; the live handoff has now been updated with the full cross-session mandate.
- XY-C1 run `51647740632` remained IN_PROGRESS on `324b65f`, Build active and TRX/artifact steps pending at the last check. No L3 or L4 claim. No local full firmware build or physical-router test was performed.
- Follow-up: validate the handoff documentation commit with AI handoff/workflow-size Actions, poll the `9ddaf2b` process umbrella, and inspect the final XY-C1 Build/TRX/artifact result separately.

---

## 2026-12-24 — USB printer lifecycle transaction and firmware snapshot lock

- Added a stable USB printer lifecycle lock and held it across the complete public stop/start/restart/hotplug transaction. This addresses the check-then-start race and prevents a late stop from terminating a daemon started by another concurrent caller.
- Lock safety checks include no-follow open, regular-file/owner/link-count/permission validation, bounded contention wait and bounded EINTR retry. The lock inode is deliberately not unlinked.
- Added a fork-based host regression for lock contention, release/reacquire, invalid paths/descriptors, symlink/hardlink rejection, unsafe permissions and interrupted lock retries; USB workflow compiles it with warnings-as-errors and ASan/UBSan.
- Added p910nd executable-bound process preflight with bounded retry for transient UNKNOWN/EAGAIN; existing process suppresses duplicate launch, confirmed ABSENT permits launch, permanent errors fail closed.
- Firmware-update printer snapshot/restore now uses one exported group-presence helper holding the same lifecycle lock over the full group scan, preventing a mixed snapshot during concurrent hotplug.
- Updated USB, process-lifecycle, storage-hotplug and firmware-update source checkers/workflows as caller structure changed. Historical checker failures were fixed in follow-up atomic commits; never treat old-SHA PASS as current-SHA PASS.
- Main implementation commits include `50e913e8110ba307c96381ae575f8c92df0e7821`, `2da42709dc85c287de7262df099d528442c43e5d`, `f4d9ffa69956e6bb8ea914dd40427f99458fee97`, `58f2e635fca11114380c0b914dbae426cc2cebad`, `9d667ca67ca8c92c23c697b6415206773cbbf84d`, `fcaf7108f4cda05078294f5f69f1948337e270c6`, `3cabc1d79c2983ac9f8cc0c919aebcbcfed42694`.
- Next source slice: audit `K95aria2` and `K95transmission` for a single service lock that spans process checks and start/stop operations, using the actual shared helper contract.

## 2026-12-24 — Additional process-inventory readiness and storage daemon startup confirmation

- Extended the EAGAIN-only, bounded post-launch identity retry behavior to PPTP, PPPD, xl2tpd and udhcpc. Added caller-level source assertions and deterministic EAGAIN-to-RUNNING / bounded-exhaustion regressions where the component policy exposes a fake callback seam.
- Samba's shared stable-presence wait was adjusted to retry only UNKNOWN/EAGAIN during either initial or stability samples. The repeated-EAGAIN test verifies timeout remains bounded and accounts for the sleep interval performed by the loop.
- Fixed two workflow/source integration regressions found from Actions: restored Crond's `status` local required by timezone preflight; aligned the process lifecycle workflow's push and pull-request filters for `udhcpc_start_readiness.h`.
- Added stable bounded startup confirmation to Transmission and Aria2 wrappers after successful launch, reusing the shared storage daemon wait policy rather than accepting a single immediate identity sample. Non-timeout inventory errors remain UNKNOWN; exhausted wait remains ABSENT/timeout.
- Exact tested SHAs and current run states are recorded in `SESSION_HANDOFF.md`. Some earlier workflow failures were from intermediate commits and must not be represented as current PASS without polling their corrected SHAs.
- No local firmware build, hardware/router validation, or L4 test was performed.

---

## 2026-12-24 — Route USB printer startup actions through shared status policy

- The storage-hotplug source contract requires `start_usb_printer_daemon()` to use both shared helpers: `process_presence_start_action_for_state()` and `process_presence_start_status_for_action()`. The function selected NEW/NOTIFY/ABORT correctly but mapped ABORT to a hard-coded EIO and returned literal zero for NOTIFY, leaving the shared status policy unused.
- Now derive `start_status` through the shared helper using the action, inventory errno, and pre-launch status 0. Nonzero ABORT/invalid-action results retain the helper's inventory errno (or EIO fallback) in both `errno` and the returned status; NOTIFY returns the helper's zero status and still skips duplicate launch. NEW proceeds with the existing stale-PID cleanup and exec handshake.
- The helper's GNU89 regression already covers NEW launch-status passthrough, NOTIFY success even with an unrelated inventory error, ABORT errno preservation, zero/negative errno EIO fallback, and invalid action. The storage-hotplug static regression checks the helper is integrated in the actual daemon function. Exact-head Actions must be checked on this commit.
- This does not change the bounded EAGAIN preflight or the later fork/exec/postcondition rollback paths.

---

## 2026-12-24 — Revalidate process generation after PID-file I/O before signaling

- Review of `process_pidfile_signal_identity_target()` found a PID-reuse TOCTOU window: it validated PID/starttime, then reopened and reread the PID-file authority path, then immediately signalled the numeric PID. The file read is additional I/O during which the original process can exit and its PID can be reused; a still-old PID-file record alone does not prove that the new process has the original starttime.
- Kept the initial process identity validation and PID-file generation re-read, then added a second `process_identity_validate()` after the PID-file read/match and immediately before signal dispatch. UNKNOWN still fails closed with the procfs errno or EIO; ABSENT/stale generation returns ESRCH. The non-PID-file identity API keeps its single final validation.
- Strengthened `check_process_lifecycle_integration.py` to require the exact ordering: first identity check → PID-file read → authority match → second identity check → signal dispatch. Existing C regressions continue to cover PID reuse, file replacement and read errors; the shared lifecycle workflow compiles the changed source with those tests.
- Exact-head Process lifecycle regression and inventory audit must be inspected on the resulting SHA. No firmware build/L3 or router/hardware L4 claim.
