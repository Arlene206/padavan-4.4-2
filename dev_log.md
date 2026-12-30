## 2026-12-30 — Align guest-isolation checker with errno normalization

- Exact-head LAN bridge and wireless settle workflow #52722419788 on `c5abc18b3cd73fb931ff46f34a74f36403be4c93`: **PASS**, including GNU89/Werror/ASan/UBSan bridge-init policy regression and its source checker.
- Exact-head Wireless radio state run #52722419770 on c5 **FAIL**ed only in `check_guest_lan_isolation_status.py`: the C guest-isolation policy regression passed, but the checker still asserted that `init_bridge()` recorded raw `guest_isolation_status`. Updated it to require the shared normalizer, positive errno recording and helper regression instead.
- Exact-head WAN DHCP run #52722419772 on c5 separately failed in the whitespace-formatted compact-source checker; commit 828 corrects those expectations. The new exact-head WAN DHCP run for 828 is #52722570251 (queued at last inspection). No C source changes in this checker-only correction.

## 2026-12-30 — Fix whitespace expectations in LAN DHCP BOUND errno checker

- Exact-head WAN DHCP run #52722257217 on parent 0e105 `0e105bcb2af124e00592f4aaa69135dbb555a48e` compiled and ran the three DHCP/NVRAM GNU89 regression binaries successfully, then failed at the callback-reset source assertion.
- Root cause: `compact()` collapses whitespace to a single space, but the checker still expected `status=`, `errno=0;`, and compressed return/assert expressions without spaces. Updated all expectations to the function's actual compact representation and made the immediate errno-reset contract explicit as `errno = 0; status = <callback>`.
- This is checker-only; no C source or test behavior changed. The c5 parent bridge errno change has exact-head LAN bridge run #52722419788 queued and WAN DHCP run #52722419772 queued at last query.

## 2026-12-30 — Preserve guest isolation errno in bridge startup aggregation

- `restart_guest_lan_isolation()` returns aggregate sentinel `-EIO` on failure while preserving the original first errno (for example EACCES or ENODEV) in `errno`. `init_bridge()` previously recorded that raw sentinel directly, so bridge startup exposed generic EIO rather than the actual guest-isolation failure.
- Normalize the aggregate immediately after return, use its errno side channel for `-EIO`, keep positive status authoritative, and record the positive result. Preserve the original nonzero callback result for the existing fail-closed guest AP rollback decision.
- Added GNU89 regression cases for `-EIO/EACCES`, missing-errno fallback, positive status precedence and negative errno status. Extended `check_bridge_init_waits.py` to require normalization before bridge-status recording and rollback.
- Exact-head WAN DHCP callback #52721579827 on a458 `a4581bc037bf5c96293bfa2ca89cd9c28cdd7116`: **PASS**. The fa096 BOUND hardening commit's exact-head WAN DHCP run #52721920957 **FAIL**ed only at a whitespace-compacted checker lookup; its three C regression binaries passed. Checker-only correction 0e105 `0e105bcb2af124e00592f4aaa69135dbb555a48e` has new exact-head WAN DHCP #52722257217 and XY-C1 #52722257194 **IN_PROGRESS** at review. No local compiler/firmware build or physical-router L4 test was performed here.

## 2026-12-30 — Fix compact-source callback names in LAN DHCP checker

- Exact-head WAN DHCP callback #52721920957 on `fa0969db89c51e64f6d3e92345237a9f32ebb36e` compiled and ran the DHCP lease policy, LAN DHCP callback policy and WAN NVRAM status policy binaries successfully under GNU89/Werror/ASan/UBSan.
- The final source checker failed at `bound_apply.index("status=" + callback)` because `bound_apply` is whitespace-compacted while expected callback names still contained spaces after commas. Changed those expected names to the compact form. No C source/test behavior changed in this correction.
- Process inventory #52721921101 completed **PASS**. XY-C1 #52721920981 and Wireless DBDC #52721920986 were still in progress at last check.
- The corrected checker and all regressions must be re-run on this child SHA. No local compile, firmware build or physical-router test was performed.
## 2026-12-30 — Isolate errno for every LAN DHCP BOUND callback

- The first-failure errno handling also needs to distinguish callback errno from stale ambient errno. A raw `-1` callback that leaves errno untouched must fall back to EIO, not inherit the caller's previous errno or a preceding successful callback's side effect.
- Clear errno immediately before each forward callback (old route deletion, address clear/set, new route addition and resolver publication). Preserve the first failure across compensating rollback. Restore the caller's entry errno on overall success so the internal resets do not leak out as a success-side errno mutation.
- Added regressions for clear-address `-1/EHOSTUNREACH` followed by rollback that leaves `EBUSY`, raw set-address `-1` with stale caller `EACCES` but no fresh errno (expect EIO), and a successful transaction that preserves caller `EACCES`. Existing positive `ENOSPC` precedence and original set-address rollback coverage remain.
- Extended `check_lan_dhcp_deconfig.py` to require an immediate errno reset before all five forward callbacks and to pin both failure fallback and success restoration. The existing WAN DHCP callback workflow watches all changed paths and runs GNU89/Werror/ASan/UBSan.
- Parent a458 WAN DHCP callback run #52721579827 was IN_PROGRESS at last query. Parent 69bf #52721312747 failed in its source checker at a stale BOUND caller assertion; a458 corrected it. No local compile, firmware build or physical-router test was performed.
## 2026-12-30 — Align BOUND checker with shared errno normalizer

- Exact-head WAN DHCP workflow #52721312747 on `69bf6ddc43c0d6212fb3d278506c9da6490f92f2` successfully compiled and ran the DHCP lease policy test, LAN callback policy test and NVRAM policy test. The source checker progressed past the earlier comment/function lookup false positive, then failed because its BOUND caller-order assertion still expected the old inline ternary after commit `3c255b37a5c1499842ca78abc3850c18baaa59e3` replaced it with `dhcp_lease_status_errno(status, errno)`.
- Updated the checker to assert the actual shared normalizer call. This is a second checker-only correction; the production regression binaries passed on the preceding Actions runs.
- Next exact-head WAN DHCP run must validate this change together with the deconfig errno assertions.

## 2026-12-30 — Fix the LAN DHCP errno checker function lookup

- Exact-head WAN DHCP callback run #52720857033 on `b13765b3b10f8afd51ec35477771525fe80e64dd` compiled and ran both C regression binaries successfully, then failed in `scripts/check_lan_dhcp_deconfig.py` at the new BOUND policy assertion. The checker helper matched an earlier comment mentioning `dhcp_lease_bound_apply()` and extracted the next unrelated function body.
- Changed that lookup to anchor on the full `static inline int` function signature, so the helper skips the comment and extracts the actual transaction implementation. This is a checker-only correction; no production code change is involved.
- The deconfig/errno source and test slice `3c255b37a5c1499842ca78abc3850c18baaa59e3` still needs exact-head WAN DHCP Actions; its run #52721167234 was queued at last query.

## 2026-12-30 — Preserve LAN DHCP deconfig errno through diagnostics

- Continued the same API-backed review into `lan_down_auto()`. Its static-address restore can fail through `ifconfig()` with raw `-1` plus errno, then log and return that negative status; `udhcpc_lan_deconfig()` adds a second diagnostic before returning. Without snapshots/restores, both layers can discard the original cause.
- Added `dhcp_lease_status_errno()`: positive status codes outrank stale errno, raw negative failures use the captured errno, and missing errno falls back to EIO. Applied it to the BOUND callback return boundary as well, so early positive validation results cannot inherit unrelated errno.
- Captured/restored the ifconfig failure errno in `lan_down_auto()` and preserved the resulting side channel across the outer deconfig log. Added direct precedence/fallback regression cases and extended the existing LAN deconfig source-contract checker. The WAN DHCP workflow already compiles the policy test and runs that checker.
- Parent commit `b13765b3b10f8afd51ec35477771525fe80e64dd`: WAN DHCP callback workflow #52720857033 was queued at last inspection; exact-head Process inventory #52720856906 was in progress; XY-C1 #52720856953 was in progress. No results for this child SHA exist yet. No local compile/firmware build or physical-router test was performed.

## 2026-12-30 — Preserve the primary LAN DHCP BOUND failure errno

- Traced the LAN callback path through the actual APIs. `ifconfig()` can return raw `-1` with errno when socket creation or interface-name copying fails, while ioctl failures are normalized to positive errno; route helpers also return positive errno values. `dhcp_lease_bound_apply()` returned its first failure status but then ran compensating callbacks without preserving that first errno, and `udhcpc_lan_bound()` logged before returning without restoring it.
- Capture the first failed operation's errno before rollback, treat a positive status as the authoritative errno, restore the first cause after all compensating actions, and preserve it again across callback diagnostics.
- Added GNU89 regression cases for raw `-1/EHOSTUNREACH` and a conflicting positive `ENOSPC`/errno pair, both followed by successful rollback that changes errno. Extended the LAN DHCP source-contract checker to pin the policy and caller ordering. The existing WAN DHCP workflow already compiles/runs this test with GNU89, `-Werror`, ASan/UBSan and executes the deconfig checker; no workflow trigger expansion was needed.
- No local compiler or firmware build was available in this environment. Exact-head Actions on the source/test SHA are the required automated gate; no physical-router L4 test was performed.

## 2026-12-30 — Correct the loopback route errno review; revert unsupported change

- Rechecked the actual route API implementation after the previous commit. `route_add()` delegates to `route_manip()`, which returns `errno` directly when socket creation fails, returns a saved positive errno for validation/ioctl failures, and returns zero on success. It does not return raw `-1` on those paths.
- Therefore the original `init_loopback()` handling (`errno = status` after a nonzero route status) was already correct. The immediately preceding commit's extra normalizer call, duplicate helper regression, and second CI compile/structural step were unsupported and are removed. No production bug fix is claimed for that hypothesis.
- The existing Manual LAN resolver route policy test/workflow remains unchanged; it covers a more general helper contract but does not establish that `route_add()` itself returns `-1`.
- Next review continues caller-backed through LAN DHCP bound/deconfig status and errno aggregation. Do not normalize a status until the exact producing API's return convention is established.
- No local compile, firmware build or physical-router test was performed for the reverted speculative slice.

## 2026-12-30 — Preserve loopback route errno through PID 1 startup status

- Review found that `init_loopback()` captured and normalized errno from `ifconfig()`, but its subsequent `route_add("lo", ...)` branch assigned raw `status` to errno. For route APIs returning `-1` with `errno=EHOSTUNREACH`, this replaced the real cause with invalid errno `-1` before PID 1's boot-status aggregation.
- Capture errno immediately after `route_add()`, normalize the operation result with the existing `manual_lan_resolver_route_failure_errno()` helper, and restore the normalized errno across logging. Positive route status remains authoritative; a missing errno on a negative result fails closed as EIO.
- Added a named regression for the loopback route's `-1/EHOSTUNREACH` call pattern and retained positive-status and missing-errno assertions. Added a GNU89/Werror/ASan/UBSan workflow step plus a structural assertion that the production callsite captures errno before normalization.
- Parent FB89 exact-head Actions all completed: Network daemon wait #52717387921, Process lifecycle #52717387612 (157-step job), Process inventory #52717387632 and AI handoff #52717387642 **PASS**. XY-C1 #52717387718 was workflow-success but skipped product Build/TRX/artifact because FB89 was tests/docs only. This source change requires new exact-head Process and XY-C1 validation.
- No local compilation, firmware build or physical-router test was performed.

## 2026-12-30 — Cover zero-remainder and zero-duration nanosleep success paths

- The nanosleep errno preservation fix is on parent 8212; source inspection confirms its common success tail restores the saved errno when an EINTR callback reports no remaining time, and also for a zero-duration request.
- Added deterministic GNU89 regressions for both distinct paths. The interrupted callback returns -1/EINTR with a zero remainder, which must complete the requested wait and restore entry EACCES; the zero-duration call must preserve EACCES without invoking the callback.
- Parent 8212 Network daemon startup wait #52716915408 **PASS** under GNU89/Werror/ASan/UBSan. Process lifecycle #52716915646 was in progress, Process inventory #52716915550 and AI handoff #52716915503 **PASS**, and XY-C1 #52716915473 remained in progress. The new test-only child requires fresh exact-head Actions.
- No local compile, firmware build or physical-router validation was performed.

## 2026-12-30 — Preserve errno across successful nanosleep retries

- Follow-up review found the same errno preservation contract was incomplete in `service_wait_timespec_with()`. It intentionally sets errno to zero before each nanosleep callback so a callback that fails without setting errno maps to EIO, but it returned success without restoring the caller's pre-wait errno. Consequently successful timespec waits, including the `service_wait_microseconds_with()` wrapper, overwrote the caller's errno with zero.
- Added an entry-errno snapshot after input validation and restore it on successful callback completion and on the zero-duration success path. Error paths retain their existing EINVAL/EIO/EINTR errno behavior.
- Added direct GNU89 regression coverage for an EINTR partial timespec wait followed by successful completion, including the delegated microseconds API. Both paths must preserve a preexisting EACCES.
- Exact a621 Actions at the last query: Network wait #52716422117, AI handoff #52716422121, PID1 grace wait #52716422124, WAN route #52716422062, process inventory #52716422089, NVRAM audit #52716422186, detect_internet #52716422181, wireless radio #52716422102 and Crond #52716422133 **PASS**. Process #52716422110, XY-C1 #52716422126, Wireless DBDC #52716422211 and USB storage #52716422294 remained in progress without failures.
- No local compiler or physical-router test was run. The existing exact-head Actions are required for this child commit.

## 2026-12-30 — Preserve errno across successful interrupted service waits

- Audited `service_wait_seconds_with()`: when `sleep()` returns a nonzero unslept remainder, the helper retries correctly, but a sleep implementation built on `nanosleep()` may leave `errno=EINTR` set. If a later retry completes, the helper returned success while leaking that internal interruption into the caller's errno side channel.
- Changed successful completion to restore the errno value present on entry. Failure behavior is unchanged: invalid callbacks return EINVAL, impossible remainders return EIO, and repeated interruptions remain bounded and return EINTR.
- Added a deterministic fixture regression: the first partial sleep sets EINTR, the next completes without clearing it, and successful completion must restore the caller's original EACCES. The existing Process workflow compiles/runs this test under GNU89, -Wall/-Wextra/-Werror and ASan/UBSan.
- Parent 3962 exact-head Process #52715342109, AI docs #52715342286, workflow-size guard #52715342207, HTTPD #52715342152, 802.1x #52715342153 and all listed MiniUPnP jobs completed **PASS**.
- Firmware verification also closed on source SHA ca447: XY-C1 #52711521771 **PASS** with artifact #18225495500 (13,071,606 bytes, SHA-256 `4e56f0736e1886cbcc70bbf97a461788a19323d9bc3cd7ff69ab2e0eb65c51ae`); Wireless DBDC #52711521851 **PASS** for both Q10Pro/MT7915 and 836PRO/MT7615.
- No local compiler/test or physical-router validation was performed; the exact-head Process workflow is the required regression gate for this change.

## 2026-12-30 — Bound USB printer source assertions to actual test functions

- Exact Process lifecycle run #52714645076 on parent `4cb179698eaf450a41a0f103027545e135f3f315` completed **PASS** across all 157 steps, validating the p910nd optional-hook source contract and existing USB printer lifecycle regressions.
- While reviewing the child test-strengthening commit `a130f0b36517540c263a637c2c6b7c92c697407c`, found its Python test-body matcher used `split("\\n}", 1)`, which searches for a literal backslash followed by n rather than the function's newline/closing brace. It therefore failed to constrain the helper-call assertions to the named test bodies.
- Corrected both delimiters to Python's newline string `"\n}"`. This is a checker-only correction; the direct first-status/errno C tests remain unchanged.
- All exact-head a130 Actions had been queued at the time of this review; the new commit requires its own Process run. ca447 XY-C1 L3 remains PASS; Wireless DBDC's 836PRO board build was pending.
- No product C changed; no physical-router validation.

## 2026-12-30 — Exercise USB printer first-status and errno aggregation

- Review of the USB printer status tests found a coverage gap: the two tests named for printer first-failure/optional-hook behavior only called `rc_first_service_start_status()`; they did not exercise the production `rc_service_start_record_first_failure()` helper or verify the saved errno side channel.
- Reworked both tests to call the actual helper. Coverage now proves first positive per-device status wins over later errors, positive status remains authoritative over a stale errno, a shared-spooler-only error is returned with its errno, and a failing `system()` child wait status is normalized to EIO before later core daemon starts are allowed to continue.
- Strengthened the USB printer source-contract step to inspect these test bodies and require real helper calls plus shell-status normalization. The existing workflow compiles/runs `service_start_status.c` under the configured GNU89/ASan/UBSan gate.
- Parent 4cb Process run #52714645076 had completed 94/157 steps with no failures at the last query; its p910nd source-contract failure was resolved. This new test commit requires a fresh exact-head run.
- Exact 4cb AI handoff, HTTPD, MiniUPnP and 802.1x workflows had passed. ca447 exact XY-C1 firmware L3 remains PASS; DBDC's 836PRO board build remained in progress.
- No product C changed. No local MIPS build or physical-router validation was performed.

## 2026-12-30 — Align USB printer optional-hook first-error checker

- Process lifecycle #52713562338 on exact parent `a92019005a5900775e0525497ad0a758fbca8ff0` failed at `Verify USB printer daemons require confirmed post-exec readiness`, after the Aliddns and PPPoE-MWAN source assertions passed.
- The workflow compacted `exec_printer_daemons()` but expected `rc_first_service_start_status()`. The actual implementation uses `rc_service_start_record_first_failure(&first_status, &first_errno, start_status, errno)`, preserving both the first nonzero result and its errno across subsequent daemon launches.
- Updated the source contract to match the production helper and explicitly pin the existing service-status regressions for per-device failure continuation and optional-hook error propagation. The same helper definition and test markers were verified against the fetched parent tree before commit. Production C is unchanged.
- Exact current parent 9025 USB storage #52713725897 and AI handoff #52713725823 **PASS**. XY-C1 #52713725876 completed host-only with Build/TRX/artifact steps skipped.
- Production-source L3 advanced: ca447 XY-C1 #52711521771 **PASS** through Build/TRX/artifact upload; artifact #18225495500 is 13,071,606 bytes, SHA-256 `4e56f0736e1886cbcc70bbf97a461788a19323d9bc3cd7ff69ab2e0eb65c51ae`. Wireless DBDC #52711521851 on the same exact SHA remained in progress for both board targets.
- No local full test suite, standalone MIPS/uClibc build or physical-router L4 validation was performed.

## 2026-12-30 — Correct WireGuard and SmartDNS storage-checker restart contracts

- USB storage hotplug #52713068403 on exact SHA `e470a33e909cf371313397b5acb8196ff6ee7448` failed at step 67 after 66 earlier checks passed. The first failure expected `restart_wireguard()` to call `eval("/usr/bin/wireguard.sh", "restart")` directly.
- Production validates the WireGuard enable selector, performs remote-listener authorization/rollback, and delegates to `wireguard_run_action("restart")`. That helper clears/captures errno, normalizes child wait status via `rc_service_eval_failure_errno()`, restores errno and returns the normalized error. The WireGuard checker now asserts this path and helper order.
- The final SmartDNS checker also expected direct `eval()`; production checks the `sdns_enable` selector and protected-listener permission, then calls `services_eval_script_action_status()`. Updated it to assert this actual helper-owned transaction.
- Both are checker-only changes. Pre-write compact-source assertions against live `services.c` verified selector, listener and normalized dispatch paths. No production C change was necessary.
- On parent a920, exact Process run #52713562338 was in progress; the next commit will trigger an exact-head USB storage run. On parent e470, AI docs #52713068438 passed; XY-C1 #52713068340 was host-only with Build/TRX/artifact skipped.
- No local full tests, MIPS/uClibc firmware build or router hardware test were performed.

## 2026-12-30 — Fix compact-source assertion for PPPoE-MWAN errno propagation

- Process lifecycle #52712821582 on exact SHA `a5f1490e90436e0907d2e77a843b165ab2526c7b` now passes the previously failing Aliddns multiline helper assertion, then fails at the PPPoE-MWAN checker assertion.
- `mwan_cleanup_compact` is produced by removing all whitespace, but the next assertion still searched for the spaced token `return saved_errno;`. The production `stop_pppoe_mwan_interfaces()` body correctly does `saved_errno = rc_service_eval_failure_errno(cleanup_status, errno)`, restores `errno = saved_errno`, and returns `saved_errno`.
- Changed only the checker token to its compact form `returnsaved_errno;`. A fetched-source pre-write regression confirmed the normalized wait-status/error path and absence of the obsolete raw-status return. No product C changed.
- On parent e470, USB storage #52713068403 was in progress and AI handoff #52713068438 passed; XY-C1 #52713068340 completed successfully. Exact e470 firmware relevance is not inferred from the workflow's overall conclusion.
- No local full test suite, MIPS/uClibc firmware build or router hardware test was performed.

## 2026-12-30 — Correct AliyunDrive storage checker dispatch assertion

- USB storage hotplug #52712178119 on exact parent `a1e8be20d977735945eea6b3dc4b6c4c03bbfe00` failed at step 67, `Verify checked storage eject and firmware persistence gates`, after the first 66 steps passed.
- The final assertion expected `restart_aldriver()` to call `eval("/usr/bin/aliyundrive-webdav.sh", "restart")` directly. Production first checks the NVRAM enable selector, authorizes the protected listener when enabled, then delegates through `services_eval_script_action_status()`, which clears/captures errno and maps child wait status via `rc_service_eval_failure_errno()`.
- Updated the storage checker to pin the actual whitespace-normalized selector, protected-listener and shared-normalizer helper path, rather than the obsolete direct-`eval()` implementation. Production C remains unchanged.
- Process checker correction #a5f1490 exact Process run #52712821582 was still in progress; the storage assertion correction is committed separately and will be checked on its own exact SHA.
- No local full test suite, MIPS/uClibc firmware build or router hardware test was performed.

## 2026-12-30 — Make Aliddns launcher checker whitespace tolerant

- Process lifecycle run #52711521744 on exact production/checker SHA `ca4475becc9a75be6e72e27806f7c2a02ce2708d` failed in `Verify shared-library and RC integration boundaries` at the Aliddns helper assertion. All preceding process inventory, identity, lifecycle and source checks passed.
- The checker required `rc_service_eval_failure_errno(launch_status, launch_errno)` on one line. Production `aliddns_run_action()` correctly wraps the call across lines after capturing the launch errno; no product C defect was demonstrated.
- Replaced line-sensitive matching with whitespace-normalized, ordered assertions for errno clearing, launcher invocation, immediate errno capture, success branch, failure normalization, errno restoration and return. Existing start/stop/restart wrapper checks remain.
- Exact a1e Actions: AI handoff #52712178171 PASS; USB storage #52712178119 still in progress; XY-C1 #52712178015 completed host-only with Build/TRX/artifact skipped. The exact-source ca447 XY-C1 #52711521771 and Wireless DBDC #52711521851 were in progress; NVRAM audit #52711521760 PASS.
- Firmware evidence advanced: the PHY/SIGHUP source tree `fb7e875bb4496f1ce25a3c05655c0d304ba4784b` now has exact XY-C1 Build/TRX/artifact PASS #52628349185 and DBDC two-board PASS #52628349283. Artifact #18189144707 is 13,070,338 bytes, SHA-256 `6fca7fd0ce766acbe634af67a4a8df38bc29d006a3ddf6b5449872ae7b92924d`. The subsequent EAPoL production change at ca447 still needs its own exact-source firmware proof.
- No local clone/full test suite, target firmware build or physical-router test was executed here; CI evidence is recorded by exact SHA/run only.

## 2026-12-30 — Correct SQM checker regex escaping

- Review of the SQM matcher added on `148a3d4d2319cb297ff73ead8d844e6bed5b4ffc` found its raw regex had doubled backslashes (`\\s`, `\\(`), so it matched literal backslash sequences rather than whitespace and could not recognize the production helper call.
- Replaced that regex with whitespace-normalized literal matching and ordered assertions for errno clearing, raw `eval()`, immediate errno capture, success handling, `rc_service_eval_failure_errno()`, errno restoration and normalized failure return. The stop/start/restart wrappers remain required to share the helper.
- Storage hotplug #52711935849 on parent `148a3d4d2319cb297ff73ead8d844e6bed5b4ffc` was still **IN_PROGRESS** at review time; the corrected commit must be checked through its own exact-head `push` run.
- No product-source changes were needed. No local full test suite, MIPS/uClibc build or router hardware test was performed.

## 2026-12-29 — Update SQM launcher source-contract regression

- USB storage hotplug run #52711209655 on parent `d549cb02278c94bef35337addf720ff6706c30f4` failed at the later SQM restart source-contract assertion, after Shadowsocks and the preceding storage lock/eject checks had passed. The checker expected raw `eval("/usr/lib/sqm/run.sh","restart")` in `restart_sqm()`; production correctly routes stop/start/restart through `sqm_run_action()`, which captures child errno and maps raw wait failure with `rc_service_eval_failure_errno()`.
- Replaced the stale direct-eval expectation with assertions for the shared SQM action helper, its wait-status-to-errno conversion, all three wrapper actions, and the existing enable-selector / disabled-stop behavior. No production C or shell change.
- EAPoL production fix `ca4475becc9a75be6e72e27806f7c2a02ce2708d` passed workflow #52711521750, including GNU89 credential quoting regression and private atomic-config/launcher-result source checks.
- Process inventory on `ca4475be...` remained in progress at last poll; its inventory subworkflow #52711521846 passed. This SQM-only checker commit is intended to retrigger the USB storage workflow; exact-SHA result pending.
- No local full suite, MIPS/uClibc build or router hardware test was performed.

## 2026-12-29 — Normalize EAPoL _eval() failure errno

- Caller trace found a production defect in `eapol_eval_argv()`: it returned the raw positive child wait status from `_eval()` without normalizing errno. When the child exited nonzero but no syscall errno was captured, `wpa_eapol_start_with_rollback()` treated that positive exit code as errno (for example, exit status 1 became `EPERM`) instead of deterministic `EIO`.
- The adapter now clears errno before launch, captures it immediately after `_eval()`, maps failure through the existing `rc_service_eval_failure_errno()`, stores that errno side channel, and still returns the raw operation status for rollback policy compatibility.
- Added GNU89 unit coverage for success, several errno-less positive/negative wait statuses mapping to `EIO`, and preservation of captured `ENOENT/ECHILD`. Updated `eapol-auth-config-stability.yml` to pin adapter ordering and require the new test.
- This is a production `auth.c` fix plus regression test/workflow, not a source-text-only correction. Exact-head Actions pending after commit; no local full test or MIPS/uClibc build was performed.
- Independent Aliddns/Shadowsocks checker repair parent `f252b2d...` has Process inventory #52711209582 and USB storage #52711209655 in progress at last check; inspect their final results too.

## 2026-12-29 — Align Aliddns and Shadowsocks source-contract checks

- Exact-head Process inventory/lifecycle #52710335203 on parent `f252b2d414f7139b76b96bb2fbf0a1c0226676af` failed at `start_aliddns(void)`: the generic direct `eval/_eval` table expected Aliddns's raw launcher and errno conversion inside the public start wrapper. Production correctly delegates all three actions to `aliddns_run_action()`, which captures child errno and applies `rc_service_eval_failure_errno()`. Removed the stale table entry and added dedicated assertions for the shared action helper plus start/stop/restart wrappers.
- Exact-head USB storage #52710337095 failed at the Shadowsocks stop assertion: production `stop_ss()`, `start_ss()` and `restart_ss()` use `services_eval_script_action_status()`, while the checker still required raw `eval()`. Replaced the stale checks with the existing literal-safe helper matcher for stop/start/restart and retained the one-transaction restart requirement.
- These are checker-contract false positives; no production C or shell defect was demonstrated. This atomic slice changes the two checker scripts, development log and handoff only.
- On parent `f252b2d414f7139b76b96bb2fbf0a1c0226676af`, 12 of 14 push workflows completed SUCCESS; Process inventory #52710335203 and USB storage #52710337095 failed only at the stale assertions above. XY-C1 #52710335271 completed host checks, but Build XY-C1, TRX verification and artifact upload were skipped; it is not L3 firmware evidence.
- No local full suite, MIPS/uClibc firmware build or router hardware validation was run in this pass. Next: verify exact-head Process inventory and USB storage runs for this correction, then fix the independently confirmed EAPoL raw wait-status/errno conversion defect.
 
## 2026-12-29 — Align TTYD source contracts with the shared launcher

- Exact-head Process inventory #52709587740 on parent `9007b7be1c70d2c7bbacbae5dc281ac2ff4c8918` FAILED at `start_ttyd_with_mode(int ttyd_mode)`: the generic wait-status table still expected raw `eval("/usr/bin/ttyd.sh", "start")` and direct errno conversion. Production delegates through `services_eval_script_action_status()`; the same checker already has a dedicated TTYD shell/readiness/normalization block earlier. Removed the stale duplicate generic entry and clarified the table scope.
- Exact-head USB storage #52709588062 FAILED at the TTYD restart assertion: it expected raw `eval()`, while `restart_ttyd()` correctly uses the shared normalized action helper for enabled restart and `stop_ttyd()` when disabled. Updated the test to assert the safe helper call and disabled-mode stop ordering.
- Both are stale source-contract assertions, not production failures. This slice changes only the two regression checker scripts, this log and the handoff.
- Other workflows on `9007b7b` completed SUCCESS, including XY-C1 host validation. That workflow did not produce a new firmware build/TRX/artifact; no local full suite, MIPS firmware build or router hardware test was performed.
- Next: inspect exact-head Process inventory and USB storage workflows for this repair SHA; continue independent caller-backed lifecycle review while Actions run.

## 2026-12-29 — Repair Shadowsocks-tunnel and SCUT restart checker contracts

- Exact-head Process inventory/lifecycle #52708771373 FAILED in job #163125558317 at `Verify shared-library and RC integration boundaries`: its final SS-tunnel action matcher stripped all whitespace from C source, turning the valid literal `"Shadowsocks tunnel"` into `"ShadowsSockstunnel"`/a whitespace-corrupted token and rejecting the existing `services_eval_script_action_status()` calls. The checker now uses the established literal-safe regex helper for both stop and start.
- Exact-head USB storage hotplug #52708771342 FAILED in job #163125556908 at `Verify checked storage eject and firmware persistence gates`: the SCUT/MentoHUST restart contract still expected raw `eval()`, but production deliberately dispatches through `services_eval_script_action_status()` to normalize the child wait status. The checker now matches the helper call and preserves the ternary restart/stop action.
- These were stale source-contract assertions; no production C or shell defect was demonstrated. Updated only the two checker scripts, this log and the handoff. The previous ffd69f commit already fixed TTYD and the errno-helper multiline matcher, but these additional adjacent stale checks remained.
- On parent `ffd69f3446f8889470c98f0692d7b4bba725f9e5`, XY-C1 validation #52708771388 completed SUCCESS with host checks green; firmware build, TRX verification and artifact upload were skipped, so this is not new L3 evidence. Service lifecycle ESRCH #52708771306 and AI handoff docs #52708771426 passed, as did the other 9 returned push workflows.
- Exact-head Process inventory and USB storage Actions for the new checker commit are pending. No local full test suite, MIPS firmware build or router hardware test was performed.
- Next: verify the two corrected workflows, then continue independent caller-backed lifecycle auditing while any long Actions remain pending.

## 2026-12-29 — Fix remaining multiline source-contract false positives

- Exact-head Actions for parent `f259cde19f95e696da971404aebe1284c1d18542` completed: Process inventory #52707631818 FAILED (job #163121847955) only at the TTYD restart source matcher, which required a single-line `services_eval_script_action_status()` call although production formats the arguments across lines. Reused the whitespace-tolerant, string-literal-safe matcher.
- USB storage #52707631877 FAILED (job #163121849077) at the shared script-action wrapper assertion: production deliberately splits `rc_service_eval_failure_errno(launch_status, launch_errno)` across lines, while the checker required contiguous text. Replaced that fragment check with a whitespace-aware regex.
- Both failures are test-contract false positives; their earlier checks passed and no production C/shell defect was demonstrated. This commit updates only the two Python checkers plus this log and handoff.
- On `5ca18aaca9c2439fbd6c41f21661e85e22d04264`, FRP asynchronous startup lifecycle #52708391885 and AI handoff docs #52708391844 PASSED; all 11 push runs returned by the exact-SHA query were SUCCESS. XY-C1 host validation on parent `f259cde...` passed its host checks, but `Build XY-C1`, `Verify TRX output` and artifact upload were SKIPPED, so no new L3 firmware evidence was produced.
- No local full test suite, MIPS firmware build or physical-router test was performed. Next: verify Process inventory, USB storage and FRP workflows on the new repair SHA.

## 2026-12-29 — Pin FRP stop callback status and errno separation

- Caller review confirmed two distinct FRP stop paths: `stop_frp()` participates in `stop_services_internal()` through `RECORD_SERVICE_STOP`; `services_stop_frps()` is the firewall-revocation callback for FRPS containment. Both intentionally preserve raw launcher status and separately normalize/restore errno.
- `record_service_stop_status()` captures operation errno before logging, retains the first status+errno pair, and the shared invocation macro clears stale errno before each callback. This is a valid callback contract, not a production defect; changing FRP stop to return normalized errno would conflate the two channels.
- Strengthened `scripts/check_frp_lifecycle.py` to pin both callback orderings, first-failure aggregation, zeroed errno invocation and EIO fallback. Added the referenced policy header to symmetric FRP workflow path filters.
- Parent main SHA: `f259cde19f95e696da971404aebe1284c1d18542`. No production C/shell changes; no local Python/firmware build or physical-router test was performed. Exact-head Actions pending for the resulting checker/workflow commit.
- Next: verify FRP lifecycle checker Actions, then resume the broader caller audit of direct `eval()` start/stop paths and service rollback aggregation.
## 2026-12-29 — Repair process-lifecycle and ZeroTier checker contracts

- Exact push runs on main SHA `176a6be501d9efc9b95abc4a12f5bea96cb7b6b2`: Process inventory #52706667942 failed at the SCUT/MentoHUST stop-action assertion because the test removed all whitespace, including the meaningful space inside the C string literal `"SCUT client"`. The production wrapper correctly calls `services_eval_script_action_status()`.
- USB storage #52706667885 failed because its ZeroTier checks still expected direct `eval()`, while production has already migrated stop/restart through the shared wait-status-to-errno wrapper. The checker now verifies the normalized wrapper and pins that helper's errno conversion.
- Updated only the two stale Python source-contract checks. No production C or shell code changed. New exact-head Actions are pending; no local repository checkout/tests, MIPS/uClibc firmware build or router hardware validation was performed. L3 remains limited to the separately recorded historical firmware SHA; L4 NOT VERIFIED.
- Next: verify the exact-SHA Process inventory and USB storage Actions, then resume the caller-backed service lifecycle/stop aggregation review.

## 2026-12-29 — Correct Telnetd recovery-boundary and SS-tunnel whitespace matchers

- Parent main SHA: `f1bc39d97e52c225dde1c58eb6879dc98382fcf5`. Process-inventory run #52705728713 failed at `check_process_lifecycle_integration.py:5281`: the test searched a half-open source slice ending at the recovery-call offset, so it excluded the call arguments it attempted to find. Production invokes `telnetd_start_failure_recover(failure_errno, failure_errno, "launcher")` after wait-status errno normalization and diagnostic logging; the assertion now checks the call at its exact offset.
- USB storage run #52705728700 failed at the SS-tunnel installed-helper assertion. Production has a line break after `services_eval_script_action_status(`; adjacent expected strings did not account for source whitespace. The checker now normalizes the function body before matching while retaining helper lookup, legacy-process inventory, fail-closed missing-helper behavior and no raw eval.
- AI handoff docs #52706191603 and the other seven exact-parent workflows passed after reconstructing the required handoff sections. This correction is checker/documentation-only; no production C changed.
- No local tests, full MIPS/uClibc build or router hardware validation were run. The new exact-head process/storage Actions are the verification gate. L3 remains limited to historical SHA `e3a066352d10f1340e8d24a5ba9fbcc42def6519`; L4 NOT VERIFIED.
- Next: inspect exact-SHA process/storage outcomes, then continue independent source-backed lifecycle review.

## 2026-12-29 — Restore required handoff verification boundary and remove duplicated checkpoints

- Parent main SHA: `5bc1fafce25b7718fb4ce16e4dd9c1e97fc5df32`. AI handoff documentation Action #52705728688 failed because the prior handoff editing pass accidentally duplicated checkpoint headings and displaced the required `## Verification boundary` section. Rebuilt `SESSION_HANDOFF.md` with the validator's complete required section structure, one mandatory checkpoint and an accurate current exact-SHA status table.
- The same parent SHA had 11/14 workflows SUCCESS, AI handoff docs FAILED, and Process inventory #52705728713 plus USB storage #52705728700 still IN_PROGRESS at the last poll. XY-C1 host-validation #52705728660 passed its host checks, but Build XY-C1, TRX verification and artifact upload were SKIPPED; no new firmware L3 claim.
- This is a documentation-contract correction only; no production source was changed. The new AI handoff exact-head Action is the repair gate. Existing handoff archive/index remains untouched; roadmap module dashboard remains the canonical module inventory.
- No local full-repository test, MIPS/uClibc build or hardware validation was run. Historical firmware L3 evidence remains restricted to `e3a066352d10f1340e8d24a5ba9fbcc42def6519`; L4 NOT VERIFIED.
- Next: verify exact-head AI handoff, Process inventory and USB storage Actions, then continue independent source-backed lifecycle work.

## 2026-12-30 15:55 CST — Align Telnetd and legacy SS-tunnel stop contracts

- Parent main SHA `1d2fdd5ccf0a3dcc23d45a353f5d7e5d9fb49fa2` exact push Actions: 14 SUCCESS, 2 FAILED. Process inventory #52705129920 failed at a checker substring that omitted Telnetd rollback's explicit `"launcher"` phase argument; production normalizes the wait status to errno before logging and rollback. USB storage #52705129833 failed at a stale raw-eval check for SS tunnel stop; production intentionally probes helper availability, checks legacy daemon presence when the helper is absent, and uses the normalized action adapter when installed.
- Updated `check_process_lifecycle_integration.py` to assert the actual normalized rollback call including its phase. Updated `check_storage_safe_remove.py` to retain helper-lookup, live-process fail-closed and missing-helper no-op checks while expecting the installed-helper normalized stop adapter. No production C changed.
- The other 14 workflows on `1d2f...` passed, including PID1, AI handoff and XY-C1 host validation. XY-C1's Build/TRX steps were skipped; this is not a fresh firmware build.
- New exact-head Actions are the verification gate. No local checkout/tests, firmware build or hardware checks were run. L3 evidence is still only for `e3a066352d10f1340e8d24a5ba9fbcc42def6519`; L4 is NOT VERIFIED.
- Next: verify the new exact SHA, then continue independent source-backed lifecycle audit and only fix real defects.

## 2026-12-30 15:49 CST — Align Telnetd, optional-stop and PID 1 adapter contracts

- Parent SHA `50bd281bb237aa19f283d70f933b7f45fa87938`. SmartDNS checker commit `e74f05d4485fc558a58a8efee780c8664ec33438` produced 10/11 SUCCESS; PID 1 #52704478218 still failed because Shadowsocks start/restart had been converted to `services_eval_script_action_status()` but the inline assertion expected raw `eval()`.
- Also closed two confirmed exact-head failures from `a3be12d9b9d874a01632ff77bc4f084a19053324`: Process lifecycle #52704041455 expected Telnetd to pass raw child wait status to rollback instead of normalized errno; storage #52704041367 expected raw stop evals for ttyd and helper-backed optional services.
- Updated PID 1 checks for Shadowsocks listener-gate → single normalized start/restart action and SCUT/MentoHUST normalized stop adapters. Updated Telnetd rollback assertions to require errno normalization before passing normalized status/errno. Updated storage optional-stop checks for shared script-action wrappers and per-daemon lifecycle helpers. No production C files were changed.
- GitHub compare confirms `50bd281bb237aa19f283d70f933b7f45fa87938` is an accidental empty follow-up commit after `e74f05d4485fc558a58a8efee780c8664ec33438` (zero changed files); recorded here so history is not misrepresented. Avoid duplicate writes/no-op commits going forward.
- No local tests, full firmware build or hardware validation performed. New exact-head push Actions are the verification gate; L3 Build/TRX evidence remains scoped to older production SHA `e3a066352d10f1340e8d24a5ba9fbcc42def6519`; L4 NOT VERIFIED.
- Next: verify exact-SHA PID1/process/storage Actions, then continue source-backed review of unrelated daemon and firewall lifecycle callers.

## 2026-12-30 15:36 CST — Fix PID 1 SmartDNS launcher contract

- Exact parent SHA `a3be12d9b9d874a01632ff77bc4f084a19053324`: PID 1 notification queue #52704041489 failed at the optional-app assertion that still expected SmartDNS's raw `eval()` start return. The production wrapper already uses checked `sdns_enable`, a disabled no-op, protected-listener authorization, and `services_eval_script_action_status()`; restart similarly uses the shared adapter under one shell lifecycle lock.
- Updated the inline PID 1 workflow contract to verify SmartDNS selector/error/disabled/listener/action ordering for start and the equivalent selector/listener/action order for restart. No production source changed.
- On the same exact SHA, ZeroTier #52704041391, Inadyn #52704041283, AI handoff docs #52704041272, Workflow File Size Guard #52704041411 and XY-C1 Firmware Validation #52704041355 were SUCCESS. Process inventory #52704041455 and USB storage #52704041367 were still running at last poll; their status is not assumed.
- The new PID 1 exact-head run is the verification gate. No local full-repo tests, firmware build or hardware validation were performed. L3 evidence remains limited to the older production SHA `e3a066352d10f1340e8d24a5ba9fbcc42def6519`; L4 is NOT VERIFIED.
- Next: recheck pending exact-SHA runs, then continue the caller-backed FRP stop-status/callback audit and residual PR #1 diff comparison. Root dev-log remains below rotation thresholds.

## 2026-12-30 15:28 CST — Align app lifecycle checker contracts with normalized launcher adapters

- Parent main SHA: `c648ae434b5170a1609e89d9797a87c1b9e94fcb`. Seven exact-head push workflows failed at stale source-contract/documentation assertions: PID 1 #52700177291 (SS-tunnel adapter), Inadyn #52700177691 (normalized rollback status), ZeroTier #52700177437 (whitespace-compacted matcher), SmartDNS/DNSMasq #52700177553 (shared restart adapter), Process inventory #52700177004 (AliyunDrive adapter), storage hotplug #52700177595 (SCUT/MentoHUST adapters), and AI docs #52700178845 (mandatory handoff checkpoint).
- Reviewed the corresponding production wrappers in `services.c` / `services_ex.c`: checked selectors, disabled no-ops, protected-listener gates, one-invocation shell restart paths and shell-owned stop locks remain intact. Inadyn intentionally converts the child wait status to errno before it enters rollback. No product C change was needed for these failures.
- Updated six checker/workflow contracts to match the normalized adapters without removing the existing lifecycle, authorization, rollback or ordering assertions. Updated `SESSION_HANDOFF.md` with the current exact-head failure set, first actions and mandatory checkpoint. `REFACTOR_ROADMAP.md` is unchanged.
- This entry raises the root log from 87 to 88 dated records; it remains below the 120-record rotation threshold. The history archive index is unchanged.
- Resulting main commit: THIS COMMIT. The new exact-head Actions are the verification gate; local full checkout/tests, MIPS/uClibc build and router hardware checks were not performed. L3 Build/TRX evidence remains limited to the older production SHA `e3a066352d10f1340e8d24a5ba9fbcc42def6519`; L4 is NOT VERIFIED.
- Next: inspect all exact-head push results, repair any real first failure, then continue independent caller-backed launcher-status auditing. PR #1 remains closed/unmerged; audit its remaining diff only for changes not already present on main.

## 2026-12-30 — Normalize DDNSTO RC launcher wait statuses

- Caller audit across the RC C sources confirmed `stop_ddnsto()` feeds shutdown aggregation and `restart_ddnsto()` feeds RC notification results; both returned raw child wait statuses. The public `start_ddnsto()` wrapper also discarded checked-selector failures and only logged the raw launch status.
- Added `APP_DDNSTO` to the shared errno-normalizing script-action adapter. Routed stop/start/restart through it; changed the unused in-tree start API from `void` to `int` so callers can receive checked `ddnsto_enable` read failures, an explicit disabled no-op, and normalized launcher status. No in-tree C caller depended on the old void signature. Restart remains a single shell invocation under the DDNSTO lifecycle lock.
- Extended the dedicated DDNSTO source contract and generic optional-app status checker. The existing service-status C regression covers child exit 37 mapping to EIO; exact-head DDNSTO and Process lifecycle Actions validate the new wrappers and APP feature guard.

## 2026-12-30 — Normalize SmartDNS RC launcher wait statuses

- Caller tracing confirmed SmartDNS stop results feed the protected-listener boot-containment and service-stop aggregate, while start/restart feed boot-start and RC notification status paths. All three wrappers returned raw positive `eval()` child wait statuses, which are not errno-style service results.
- Added `APP_SMARTDNS` to the shared shell-action adapter compile guard and routed SmartDNS stop/start/restart through `services_eval_script_action_status()`. Kept the checked `sdns_enable` selector, disabled-start no-op, protected-listener authorization ordering and one-invocation shell restart transaction unchanged.
- Updated the focused SmartDNS lifecycle checker and generic optional-app checker to enforce all three normalized action dispatches and the helper's wait-status-to-errno contract. Existing `service_start_status.c` covers child exit 37 mapping to EIO; the Process lifecycle regression workflow runs that C test and both updated source contracts on this commit.

## 2026-12-30 — Align lifecycle checkers with normalized launcher adapters

- Exact-head push checks on `ed2700add5c675bc7f9846fa88e8d9e037e42bf8` exposed stale source expectations, not production regressions: ZeroTier's focused checker still expected the old helper feature guard / single-line call; AliyunDrive's focused checker compared multiline adapter calls without whitespace normalization; the PID 1 workflow still required raw ttyd, ZeroTier and AliyunDrive `eval()` returns after those callers had migrated to the shared errno adapter.
- Updated the focused checkers and PID 1 workflow contracts to require the exact normalized adapter calls while retaining the checked enable selector, protected-listener authorization and ordering assertions. Checker/workflow only; production C and shell behavior are unchanged.
- Re-run the exact-head ZeroTier (#52698676851), AliyunDrive WebDAV (#52698677167), PID 1 queue (#52698676848), and Process inventory (#52698677152) checks on the resulting main SHA. The first three failures were confirmed at their final source-contract assertions; Process inventory was still in progress at the last query.

## 2026-12-30 — Normalize AliyunDrive WebDAV RC lifecycle wait statuses

- Caller and launcher review confirmed AliyunDrive WebDAV stop/start/restart are surfaced through service-stop aggregation, fatal protected-listener boot containment and RC notification dispatch. The shell launcher serializes each public operation under its own lifecycle lock and rechecks enable/config state inside restart.
- Stop and restart previously returned raw child wait statuses; start already normalized via a one-off `errno=0` / `rc_service_eval_failure_errno()` sequence. Routed all three actions through `services_eval_script_action_status()` to make the status domain consistent. Preserved the checked `aliyundrive_enable` gate, protected-listener authorization before enabled start/restart, and restart's selector-error-before-stop behavior.
- Extended the helper compile guard to `APP_ALDRIVER`; updated the focused WebDAV checker, generic optional-app adapter regression, and shared process-lifecycle feature-guard contract. Shell lifecycle implementation and firewall containment order are unchanged. Exact-head Actions must validate this conversion.

---

## 2026-12-30 — Align optional-app ZeroTier wrapper matcher

- The first Process lifecycle run after ZeroTier's shared-action conversion still contained an explicit `returneval("/usr/bin/zerotier.sh","start")` assertion in `check_optional_app_start_status.py`, even though the focused ZeroTier and WAN checkers had been updated. Corrected this remaining compacted-source matcher to require the shared errno-normalizing action adapter. Checker-only; production code unchanged.
- Exact-head run IDs observed on `24398f2ca4fafb712fa56b7358fed123537ef892`: Process inventory/fail-closed #52698444075 and ZeroTier lifecycle #not yet listed; they were `pending` / `not listed` at this update. New exact-head runs must establish the result after the matcher fix.

---

## 2026-12-30 — Fix compacted USB RAS normalized-return matcher

- Exact Process inventory/lifecycle run #52697880070 on `67c05f8195ccecb0a436c02921ca3fac13d8e6a1` passed preceding checks and failed only at step 132 because the checker removes all whitespace from the C function body but its expected token still included the space in `return saved_errno`. Production correctly restores `errno = saved_errno` and returns `saved_errno`.
- Corrected the source matcher to compare the compact token `errno=saved_errno;returnsaved_errno;`. This is checker-only; no production C changed. The ZeroTier adapter slice was committed as `879b75118d132b26ce7c2b25cd5e975941087a89`; exact-head Actions for that commit were queued at the latest poll, and this follow-up should cause a fresh validation set.

---

## 2026-12-30 — Normalize ZeroTier RC launcher wait statuses

- Caller-backed review found `stop_zerotier()`, `start_zerotier()` and `restart_zerotier()` returned raw positive `eval("/usr/bin/zerotier.sh", action)` child wait statuses. Those values flow into service-stop aggregation, WAN startup status and firmware notification/restart results, where positive statuses are errno-style failures.
- Routed all three actions through `services_eval_script_action_status()`, which captures launcher errno and maps nonzero child wait statuses through `rc_service_eval_failure_errno()`. Preserved the checked `zerotier_enable` read and disabled-start no-op. The shell launcher retains its operation-wide flock, restart preflight-before-stop ordering, and single locked start/stop/restart transaction.
- Extended the helper's feature guard for `APP_ZEROTIER`; updated the focused ZeroTier, WAN ZeroTier and shared process-lifecycle source contracts. Production shell logic and ZeroTier identity/firewall/route state handling are unchanged. Exact-head Actions must validate the service wrapper and compile matrix.

---

## 2026-12-30 — Keep TTYD protected-listener status in adapter regression

- Final pre-run review found the migrated TTYD contract still rejected every `return start_status;`, but `start_ttyd_with_mode()` legitimately returns the result of `services_protected_listener_start_status("ttyd")` before calling the script-action adapter. That status is already errno-style authorization state, not a child wait status.
- Tightened the checker to assert the protected-listener return occurs between the authorization probe and the normalized shell-action dispatch. This distinguishes the safe early return from any raw `eval()` result; production source is unchanged.

---

## 2026-12-30 — Correct compacted SCUT stop label in adapter test

- While reviewing the updated optional-app checker before its next run, found one expectation still compared the un-compacted label `"SCUT client"` against `compact_body`, which removes whitespace from the entire C body including string literals. The expected compact source token must therefore be `"SCUTclient"`. This affects only the checker; production label remains `"SCUT client"`.
- Exact-head CI for `426dc3e11e008cb1edc4f45bd69c88c143808ff8` had not appeared in the Actions listing at this poll. The following commit needs fresh Process inventory/fail-closed and Shadowsocks exact-head verification.

---

## 2026-12-30 — Align optional-app and Shadowsocks launch contracts with shared adapter

- Process inventory fail-closed run #52697149764 on checker SHA `34250e1c696c772af089bbbe5456876aa748dec1` passed the earlier status/rollback checks but failed in `check_optional_app_start_status.py` at step 91 because the TTYD matcher still demanded direct `eval()` and local `start_status` errno handling. TTYD start/stop/restart now dispatch through `services_eval_script_action_status()`, which owns wait-status normalization; the per-service checker has been updated to validate that adapter and its protected-listener gate.
- Shadowsocks focused run #52697389197 on `6e6e94da497e30b09c7e34730f9bae480080e5ab` passed earlier tunnel-path checks but failed on the main Shadowsocks start/restart matcher, which still expected direct eval despite the shared adapter conversion. Updated that focused matcher, plus the optional-app checker assertions for TTYD, SCUT/MentoHUST stop and Shadowsocks start/stop/restart. Protected-listener checks remain explicit.
- USB modem WDM/NDIS regression #52697149783 on `34250e1c696c772af089bbbe5456876aa748dec1` passed after the RAS nested matcher correction. XY-C1 Firmware Validation #52697149817 was still in progress at last poll; inspect its final outcome separately. No production C changed in this checker-only commit.

---

## 2026-12-30 — Fix literal path matching in Shadowsocks tunnel checker

- Review of the new raw-source regex found the Python raw pattern had an over-escaped dot, so it did not match the literal dot in `ss-tunnel.sh`. Replaced it with the regex character class `[.]` for both start and stop script paths. This is test-only; production source is unchanged.
- The previous exact-head CI set on `34250e1c696c772af089bbbe5456876aa748dec1` was pending/starting at last query; recheck it on the new head.

---

## 2026-12-30 — Correct focused USB RAS and Shadowsocks checker drift

- Exact Process inventory/lifecycle run #52696759542 on production commit `a87199c4d6c986074580df547d005232c5628134` completed PASS, including the new shared source contract for USB RAS launcher normalization. The dedicated USB modem WDM/NDIS workflow #52696759388 and Process inventory fail-closed workflow #52696759268 on the same SHA failed at their shared nested `check_modem_wan_start_status.py` because it still required `saved_errno = errno` and a raw `return launch_status`; both expectations are obsolete after the RAS status-domain fix.
- Shadowsocks lifecycle run #52696890860 on `48ed0cf9c859b5fe2a7eb3505a8345349ed037cf` failed because the first matcher correction compacted all whitespace, including the meaningful space in the C string label `"Shadowsocks tunnel"`. Replaced that brittle comparison with whitespace-tolerant regexes over raw source, preserving the label and verifying the exact start/stop adapter calls.
- Checker-only corrections; production C is unchanged in this commit. Exact-head USB modem WDM/NDIS, Process fail-closed and Shadowsocks Actions must be rerun to confirm the nested matchers.

---

## 2026-12-30 — Align Shadowsocks tunnel source matcher with shared action adapter

- Process inventory/lifecycle run #52696238251 on `c0dd1f8b1bc3b0892563d860f4c5784ad94ee6e7` completed PASS, validating the shared integration checker after the optional shell-action changes. The dedicated Shadowsocks lifecycle run #52696238153 on that same SHA failed only at its final shutdown/ROMFS source assertion: it still required raw `eval("/usr/bin/ss-tunnel.sh", "stop")`, while production now calls `services_eval_script_action_status()` after the existing helper availability and legacy-process safety checks.
- Updated the focused checker for normalized ss-tunnel stop/start dispatch while retaining its missing-helper, process-presence, errno-restoration and stop-before-start assertions. This is checker-only; no production code changed.
- Telnetd run #52696477705 and SSH rollback run #52696477618 on `c895ab0d91e94549bca1a08f5cd28de7dbb5f4f1` both passed after their errno-normalized matcher corrections; AI handoff contract #52696477652 also passed. No exact-head Actions runs were visible yet for USB RAS source commit `a87199c4d6c986074580df547d005232c5628134` at its first poll; recheck.

---

## 2026-12-30 — Normalize USB modem RAS pppd launcher wait status

- Caller tracing confirmed `launch_wan_modem_ras()` is invoked by `start_wan_internal()` in `net_wan.c`; its result enters first-service status aggregation, where positive values represent errno-style failures. The function previously returned raw positive `eval("/usr/sbin/pppd", "call", call_file)` child exit statuses after failed launch, conflating wait status with errno (for example, shell exit 37 instead of EIO).
- On the failed-launch path, capture `rc_service_eval_failure_errno(launch_status, errno)` before credential-bearing peer-file cleanup, preserve that cause across cleanup diagnostics, and return the normalized error. Successful launch and fail-closed peer-path/directory checks remain unchanged.
- Added source-order regression assertions to `check_process_lifecycle_integration.py`. The shared service-status C regression already exercises the underlying wait-status-to-EIO mapping; exact-head Actions must compile/execute that test and run the new call-site checker.

---

## 2026-12-30 — Align telnetd and SSH launcher rollback matchers

- On exact SHA `c0dd1f8b1bc3b0892563d860f4c5784ad94ee6e7`, Telnetd lifecycle run #52696238011 failed step 4 because its checker expected `telnetd_start_failure_recover(start_status, failure_errno, "launcher")`; production already normalizes the launcher wait status and passes `failure_errno` in both status/errno slots. SSH detached-start rollback run #52696237861 failed step 8 because its checker expected raw `start_status`; production correctly passes normalized `start_errno` to `sshd_start_failure_recover()`.
- Updated only the two stale source assertions. The failures were checker drift, not production behavior. Process inventory/lifecycle run #52696238251 and the focused Shadowsocks action run #52696238153 were queued when checked; recheck them on the exact current head after this matcher correction.

---

## 2026-12-30 — Normalize optional app shell lifecycle action status domains

- Caller-backed review found remaining RC wrappers returning raw `eval()` wait statuses: SCUT/MentoHUST stop, TTYD stop/restart (start already normalized separately), Shadowsocks start/stop/restart, and Shadowsocks tunnel start/stop. A positive shell exit code can escape as a service status instead of an errno-style failure.
- Routed these lifecycle actions through the shared `services_eval_script_action_status()` adapter. Preserved protected-listener authorization for TTYD/Shadowsocks starts and restarts, NVRAM enable-mode gates, the missing ss-tunnel helper/legacy-process policy, restart post-stop absence checks, and the scripts' own lifecycle locks. Extended the helper compile guard to `APP_TTYD`.
- Updated the process-lifecycle source regression to enforce errno clear → eval → errno capture → wait-status normalization → errno restoration, and to verify each action dispatch. The existing GNU89 service-status test covers child wait status 37 → EIO; exact-head Process Actions are required to validate the new call-site contracts.

---

## 2026-12-30 — Align watchdog rollback matcher with normalized errno status

- Exact Process inventory/lifecycle run #52695216496 on SHA `1d40ee8fcabfb44e63aa1f7dacc14f06088b022f` passed the preceding service-status, PPP rollback, SQM adapter, and broad RC integration checks, then failed only at the watchdog start rollback marker. The checker expected raw `launch_status` plus `launch_errno`, while `start_watchdog()` correctly normalizes the wait status with `rc_service_eval_failure_errno()` and passes `launch_errno` as both rollback status and errno.
- Updated the stale source matcher to require the normalized errno-style callback arguments. No production C changed. Exact-head Process lifecycle Actions must rerun this checker.

---

## 2026-12-30 — Align SQM lifecycle source contract with errno-normalizing adapter

- Exact Process lifecycle run #52692609893 on checker SHA `0a50027fa3eb45f6a5735f11634dcb58d1ff323f` passed the GNU89/Werror/ASan/UBSan `service_start_status.c` compile-and-run step (#45), including the Multi-WAN child-wait-status-to-EIO case; the PPP callback lock/state regression and compact rollback source contract also passed. It failed only at the final shared integration checker because an older SQM assertion still required direct `eval("/usr/lib/sqm/run.sh")` inside `start_sqm()`.
- Production `services.c` already routes SQM start/stop/restart through `sqm_run_action()`, which clears errno, captures the child wait status and operation errno, normalizes failures with `rc_service_eval_failure_errno()`, restores errno after diagnostics and returns the normalized status. Updated the checker to validate this adapter and the start configuration gate plus all three action dispatches. No production C changed.
- WAN route regression #52692470523 on `7c795fa2a7957199fe98f33f610c73b57e4e947d` passed. XY-C1 firmware validation #52692136022 on production SHA `e3a066352d10f1340e8d24a5ba9fbcc42def6519` passed Build XY-C1, TRX verification and artifact upload: artifact #18216552289 (`XY-C1-firmware-e3a066352d10f1340e8d24a5ba9fbcc42def6519`, 13,071,802 bytes). This is L3 evidence for that production SHA only; physical-router L4 remains unverified.

---

## 2026-12-30 — Match PPP rollback diagnostic after source compaction

- Exact process-lifecycle job #163071436999 on SHA `3a3108e083df77397d72407af909333c4c221a80` passed the compiled PPP callback lock/state regression and PPP rollback source-order checks, then failed at the diagnostic substring check. The source uses `"Multi-WAN cleanup command failed"`; the checker first removes all whitespace, so its compact expected phrase must be `"Multi-WANcleanupcommandfailed"`.
- Corrected the source contract matcher. No production source changed. The C source-domain regression passed compilation/execution earlier in the workflow sequence only if the dedicated status test step is present; verify its explicit test output on the new run instead of inferring it from this inline checker.

---

## 2026-12-30 — Correct PPP rollback compact diagnostic matcher

- Process inventory/lifecycle run #52692215418 reached the PPP stable callback-lock inline source checker after the PPP callback C regression and surrounding checks passed. The final assertion failed because the checker removes all whitespace before matching, but its expected diagnostic string still included a space between `Multi-WAN` and `cleanup`.
- Updated the expected compact string to match the source's actual token sequence. This is a checker-only correction; the PPP rollback implementation is unchanged. The exact-head process workflow must rerun on the new descendant.

---

## 2026-12-30 — Align deferred-WAN watchdog status contract

- Exact-SHA WAN route regression #52692135997 on `e3a066352d10f1340e8d24a5ba9fbcc42def6519` reached its deferred-watchdog contract checker and failed because it still required `launch_status` as the rollback result. The production watchdog deliberately normalizes the eval wait status first and passes `launch_errno` to both rollback status and errno parameters.
- Updated `check_wan_deferred_watchdog_status.py` to verify that normalized contract. The watchdog implementation and deferred WAN behavior are unchanged. Workflow push/pull filters already include this checker.
- On `e2352b0226e91c59430df62ee2ba753e43bfa745`, watchdog signal lifecycle #52692311328 passed after the standalone matcher correction. The PPP options file workflow passed on its production SHA; the current main descendant is pending further Actions.

---

## 2026-12-30 — Align watchdog launcher rollback contract matcher

- The watchdog workflow's main inline source contract passed after it was updated to expect normalized `launch_errno`, but the next standalone checker still asserted that raw `launch_status` was passed as the rollback callback status. Exact-head run #52692020397 failed only at step 17 on that obsolete expectation.
- Updated `check_watchdog_start_probe_errno.py` to require the normalized errno value for both rollback status and errno arguments. Production watchdog behavior is unchanged; raw launcher status remains available for diagnostics and postcondition handling.

---

## 2026-12-30 — Fix PPP rollback source-slice regression matcher

- The PPP rollback implementation and its status-domain C case are in place, but review of the new workflow checker found the Python source-slice boundary had been emitted with a double-escaped newline. That would search for literal backslash-n text instead of the next function declaration.
- Changed the boundary lookup to anchor directly on `ppp_wan_multiwan_start_rollback(void *context)`. This is a test-only correction; production code is unchanged.

---

## 2026-12-30 — Normalize Multi-WAN PPP rollback cleanup status

- Caller-backed review found `ppp_wan_multiwan_start_rollback_stop()` returned the positive child wait status from `eval("/usr/bin/mwan.sh", "--rc-lifecycle-locked", "--cleanup")` directly. Its caller passes the result through `vpn_client_pppd_start_policy_rollback_after_fence()`, whose callback contract interprets positive values as errno, so a shell exit code could escape as a bogus errno.
- The rollback now maps the eval result through `rc_service_eval_failure_errno()`, logs the raw wait status separately, restores the normalized errno after diagnostics and returns only the errno-style result. Added a focused status-domain unit case and a production callback wiring assertion to the existing process-lifecycle regression.
- The C test and source contract are wired into the existing process-lifecycle workflow, which already watches both `net_ppp.c` and `service_start_status.c` for push and pull requests. No local compile was available; exact-head Actions are the required verification.

---

## 2026-12-30 — Align exact-head lifecycle checks with normalized status contracts

- The exact-SHA Actions for parent `08d7f97731e46c4f7f1be46a066a8b32f30c500a` completed with 13 related workflows passing and three checker failures: Process inventory/lifecycle #52691391385 (step 91), watchdog signal lifecycle #52691391423 (step 16), and PID 1 notification queue #52691391404 (step 10).
- All three failures were stale integration expectations, not production regressions. The telnetd launcher now correctly supplies its normalized `failure_errno` to rollback; watchdog does the same with `launch_errno`; SCUT/MentoHUST start/restart already use `services_eval_script_action_status()` to normalize the shell wait status. Updated only the matching source contracts.
- No production source changed in this checker-only follow-up. Exact-head Actions for this follow-up are pending; no local checkout/build is claimed.

---

## 2026-12-29 — Align lifecycle integration checks with normalized launcher errors

- Exact SHA `606aba9c9d4ce1c24e446747b3bcda5f6b83a939` triggered five source-contract failures after the launcher wait-status normalization. SSHD expected raw `start_status`; watchdog expected `launch_status`; MiniUPnP expected raw `start_status`; HTTPD expected raw `launch_status`. Those production call sites now correctly pass normalized errno-style values while preserving the original wait status for diagnostics and successful-start postcondition checks.
- The PID 1 notification-queue workflow also still expected SCUT/MentoHUST restart wrappers to call `eval()` directly. They now use `services_eval_script_action_status()`; the workflow check now verifies wrapper dispatch and the shared helper's errno-clear/eval/capture/normalize/restore/return sequence.
- Updated these five integration contracts only; no production source changed. Parent checker commit `2edf50371c6909bb459dc3461d79a341904dabef` had already narrowed the overbroad optional-daemon whole-function assertion.
- Exact-SHA Process inventory #52690576857 failed at step 39 on the stale SSHD matcher; watchdog #52690576887, MiniUPnP #52690576806, HTTPD #52690576903 and PID1 queue #52690576892 failed on their corresponding stale assertions. New exact-head Actions are needed to confirm these corrections.

---

## 2026-12-29 — Scope rollback status checks to launcher-failure paths

- Exact SHA `670d6505f677a927de272003ce5a0ae453ce90e5` Process lifecycle regression run #52690273071 failed at step 91 in `check_optional_daemon_launcher_status_normalization()`. The checker correctly verified that each launcher-failure rollback call used normalized errno, then incorrectly rejected any later `start_status` rollback call across the entire function. Those later values can be positive errno-style probe results, so the whole-function negative match was too broad.
- Removed that false-positive scan while retaining exact normalized-call checks at the launcher branch. Also narrowed the new rollback regression block on the current source slice to assert required normalized calls/assignments without rejecting unrelated valid probe statuses elsewhere in the same function. No production C changed.
- The preceding `670d650` Process run passed the AliDDNS block and failed only at this unrelated assertion; AI handoff and the other listed regressions passed. XY-C1 validation on `1e99c0274eae382192d449edd755e99f2fcebb42` subsequently completed successfully, including its build/TRX workflow. Exact-head Actions for source commit `606aba9c9d4ce1c24e446747b3bcda5f6b83a939` were not yet visible at the first query; fresh Process and XY-C1 runs are required.

---

## 2026-12-29 — Normalize child wait statuses before lifecycle rollback

- Caller-backed review found a second class of status-domain leaks. `eval()`/`_eval()` returns child wait status, while several rollback adapters return their `start_status` argument unchanged and restore the separately normalized errno. Passing a positive wait status such as 37 therefore bypassed the errno captured from `rc_service_eval_failure_errno()` and leaked 37 as the service result.
- Normalized the launcher-failure status before rollback in watchdog, GPIO button, networkmap, telnetd, sshd, HTTPD, DNSMasq start/restart, MiniUPnP and Inadyn. OpenVPN server/client now pass normalized errno only for launcher failures while retaining postcondition status on launcher-success paths. Multi-WAN PPPoE cleanup now returns the normalized errno rather than the raw wait status. Raw launcher values remain available for diagnostic messages; rollback, errno preservation, lifecycle locks and postcondition behavior are otherwise unchanged.
- Added source-contract regressions for all affected call paths to `check_process_lifecycle_integration.py`; the shared service-status C regression already covers mapping child wait status 37 to EIO.
- Parent SHA `670d6505f677a927de272003ce5a0ae453ce90e5` is the AliDDNS action-adapter checker correction. Exact-head Actions for that checker-only commit were not yet visible at first query. On earlier SHA `1e99c0274eae382192d449edd755e99f2fcebb42`, Process inventory #52688859776 and AI handoff #52688859244 passed; Process lifecycle aggregate #52688859645 was cancelled before a job started. XY-C1 #52688859698 was still at Build XY-C1 step 58; TRX verification and artifact upload remained pending. No local firmware build, TRX artifact or hardware validation is claimed.

---

## 2026-12-29 — Align AliDDNS source contract with shared action adapter

- Process lifecycle regression run #52688699888 on SHA 52b4fe9d44cb781bf49243c9236d110ad529470c reached the final integration checker and failed at the stale assertion that `start_aliddns()` directly invokes `eval("/usr/bin/aliddns.sh","start")`. Production already routes start, stop and restart through `aliddns_run_action()`, which normalizes launcher wait status through `rc_service_eval_failure_errno()` and restores the resulting errno-style status.
- Replaced the direct-eval matcher with checks for the shared action adapter's errno-clear/eval/capture/normalize/restore/return sequence and for start/stop/restart dispatch through the adapter. No production source was changed in this checker-only commit.
- Main was advanced to `1e99c0274eae382192d449edd755e99f2fcebb42` by the preceding optional-daemon rollback normalization commit. Exact-head Process inventory #52688859776 and AI handoff #52688859244 passed; Process lifecycle aggregate #52688859645 was cancelled before a job started. XY-C1 firmware validation #52688859698 was still building at step 58 with TRX verification and artifact upload pending. No firmware artifact or hardware validation is claimed.

---

## 2026-12-29 — Normalize optional-daemon rollback status domains

- Caller-backed audit found the same wait-status leak previously fixed in ttyd and FRP. syslogd, klogd, rstats and LLTD each captured errno and mapped failed shell `eval()` through `rc_service_eval_failure_errno()`, but passed raw positive `start_status` into `optional_daemon_rollback_failed_start()`. Their outer logger/rstats/LLTD lifecycle lock finish helpers prioritize positive status over saved errno, allowing shell exit 37 to escape as an errno.
- Changed the four launch-failure rollback calls to pass normalized `start_errno` as both rollback status and errno. Cleanup/rollback sequencing and lock ownership are unchanged. Added source-contract checks for errno clear → eval → normalize → rollback, normalized status propagation and positive-status lock-finish behavior. The shared service-status test already covers exit 37 → EIO; its comment now refers to shell daemon launchers generally.
- Exact parent `d22f3a1...` includes the WireGuard stop checker correction from the preceding pass; this change is independently tested by Process inventory and AI handoff Actions. No local full firmware build or hardware validation is claimed.

---

## 2026-12-29 — Fix missing status-helper header dependency in auth.c

- Exact SHA 14e915f29b12fa9af0e5967d82796eec0ebfeef3 XY-C1 firmware validation run #52687528866 passed the firmware notification checker, then failed in `Build XY-C1` while linking `rc`: `auth.o` referenced undefined `rc_service_eval_failure_errno`. The helper is defined `static inline` in `service_start_status.h`, but `auth.c` called it without including that header, causing an external unresolved reference.
- Added the missing direct `service_start_status.h` include to `auth.c`. Expanded `check_service_start_errno_header.py` to parse every `rc_service_*` helper declared by the header and require one direct include in every C translation unit that references any of them. The old check only looked for `rc_service_lifecycle_restore_errno()` and missed the call that broke the link.
- Parent SHA d22f3a1 Process inventory run #52688357531 was still running at 93/157 steps with no failures at the last observation; AI handoff run #52688357583 passed. This source fix requires fresh exact-head MIPS firmware validation. No local build, successful XY-C1 image/TRX, artifact upload or hardware validation is claimed.

---

## 2026-12-29 — Align WireGuard stop contract with lifecycle action adapter

- Exact SHA 14e915f29b12fa9af0e5967d82796eec0ebfeef3 Process inventory run #52687528865 completed with one failure at step 132, `Verify shared-library and RC integration boundaries`. The source contract still required the direct `eval("/usr/bin/wireguard.sh","stop")` text, while production `stop_wireguard()` correctly delegates to `wireguard_run_action("stop")`. The adapter clears stale errno, captures the launcher errno, converts child wait-status failures through `rc_service_eval_failure_errno()`, logs and restores the normalized error.
- Updated `check_process_lifecycle_integration.py` to inspect the adapter's full clear/eval/capture/success/normalize/log/errno-restore/return ordering and confirm stop, start and restart dispatch through it. This is a checker-only repair; WireGuard production code and its authorization/lifecycle gates are unchanged.
- On the same SHA, Process inventory's earlier firmware-update notification checker step 129 passed, as did all preceding regressions; only the final stale source assertion failed. AI handoff run #52687528870 passed. XY-C1 firmware validation run #52687528866 had passed notification checker step 27 and was still building at step 58; TRX verification and artifact upload had not completed at the last check. No final firmware/TRX artifact or hardware validation is claimed.

---

## 2026-12-29 — Align AdGuardHome firmware restore source contract

- Exact SHA 48836fe6a5d5b6f4932a50d8498d8e435fd62ac9 XY-C1 firmware validation run #52687084319 completed the firmware compilation, then failed in `scripts/check_firmware_update_notification.py:561`: the source checker still expected direct `eval("/usr/bin/adguardhome.sh","start")`, but `start_adguardhome()` now correctly dispatches through `adguardhome_run_action("start")`. The preceding firmware-update stop-policy C regression passed.
- Updated the notification checker to require the adapter dispatch, reject the obsolete direct eval, and verify errno clear → eval → capture → success → normalize → log → errno restore → normalized return. The shared checker is used by Process inventory and XY-C1 validation, so this fixes both relevant workflows.
- This is checker/docs-only; no firmware source changed. Exact-SHA Process inventory #52687084336 was still in progress at Transmission startup NVRAM-read failure validation without failed steps at last check. On parent SHA 48836fe, MiniUPnP safety checks, 802.1x, AI handoff and HTTPD security had PASS results. No local firmware image or router hardware validation is claimed.

---

## 2026-12-29 — Update firmware notification checker for Shadowsocks restore adapter

- Exact SHA e482f6ce6060df6bbe610f0f88d580471a858292 Process inventory run #52686520463 passed all preceding process, snapshot/rollback, Transmission fail-closed, WireGuard, ZeroTier and storage regressions, then failed at `scripts/check_firmware_update_notification.py:183`. The check still required a direct Shadowsocks `eval(..., "start-for-firmware-restore")`, but production now routes the operation through `services_eval_script_action_status()`.
- Updated the checker to require the helper dispatch, reject the obsolete direct eval, and verify clear errno → launcher eval → errno capture → success gate → wait-status normalization → diagnostic → errno restore → normalized error return. The Process workflow path filter already includes this checker.
- This is checker/documentation-only; no production source changed. Fresh exact-SHA Process inventory and AI handoff runs are required. On parent e482f6c, FRP #52686520497, AI handoff #52686520520 and 802.1x #52686520512 were PASS; HTTPD #52686520492 was pending at last query. No local firmware build or hardware validation is claimed.

---

## 2026-12-29 — Align FRP and AdGuardHome rollback source contracts

- Exact SHA d0d73a85f09a47eaa83e28945d6496ce44c70a32 FRP run #52686323213 passed all shell, archive, async startup, managed crontab, boot/config, exact process stop, lifecycle serialization and persistent-storage tests. It failed only in the final source checker because an earlier assertion still required `return status;` in `start_frp()` after the source fix correctly changed failure returns to `return failure_errno;`. Updated the check to require normalized failure and zero success returns.
- The parent SHA 5e19dbf6eace652bdd32da2771e1cddb3421cf40 Process inventory run #52685856091 passed the compiled firmware-update service snapshot policy test, then failed a later inline source assertion that still expected direct AdGuardHome eval. Production `start_adguardhome()` delegates to `adguardhome_run_action("start")`; updated the workflow contract to require that route, forbid the obsolete direct eval, and verify the adapter's errno normalization sequence.
- Checker/workflow/documentation-only follow-up. Fresh exact-SHA FRP and Process inventory Actions are pending after this commit. No local firmware image or hardware validation is claimed.

---

## 2026-12-29 — Normalize FRP launcher errors before firmware rollback aggregation

- Caller review confirmed that `start_frp()` and `restart_frp()` already distinguish launcher wait-status failures from preflight authorization failures and map both through `rc_service_eval_failure_errno()` / `rc_service_start_failure_errno()`, then restore the errno side channel. However, both functions fell through and returned the original raw `status`. The firmware rollback callback `firmware_update_start_frp()` passes `start_frp()` into `firmware_update_service_restore_group_postcondition_status()`, which propagates a nonzero start status unchanged. Shell exit codes could therefore be exposed as the FRP rollback failure code instead of the normalized errno.
- Changed both FRP service entrypoints to return `failure_errno` directly on failure and 0 on success. Lifecycle locking, role NVRAM gates, protected-listener authorization, launch rollback and FRP process-group postcondition remain unchanged.
- Extended `check_frp_lifecycle.py` to assert start/restart wait-status mapping, preflight mapping, errno restoration, normalized error return and zero success return. The FRP workflow already watches both `services.c` and this checker, so this source change triggers exact-SHA validation.
- Parent SHA 5e19dbf: AI handoff #52685856141 PASS, Firewall Startup #52685856200 PASS and Telnetd lifecycle #52685856166 PASS. Process inventory #52685856091 was still at the Transmission stop-signal PID-snapshot regression without failed steps at the latest query. No local full firmware build or hardware validation is claimed.

---

## 2026-12-29 — Repair source-checker drift after adapter extraction

- Exact SHA ce5cf53e7632e4d85e1fdf9a8da301cd4d60f162 exposed three checker defects. Process lifecycle #52685518722 was queued at the time of this repair; its predecessor #52685017376 failed because `check_services_eval_script_action_status()` tried to extract `start_services_once()` from `RC_SOURCE` (rc.c), although PID1 startup aggregation is implemented in services.c. Corrected it to use the already loaded `services` content.
- Firewall Startup #52685518748 passed listener security, NVRAM, policy and C regression steps, then failed a stale inline matcher for the Shadowsocks firmware-restore launch. Telnetd lifecycle #52685518712 passed the cross-process lock regression but its source checker had the same stale direct-eval assumption. Updated both to require the `services_eval_script_action_status()` dispatch after the protected-listener gate and to reject a direct restore eval.
- No product source changed in this follow-up. Fresh exact-head Process inventory, Firewall Startup, Telnetd lifecycle and AI handoff runs are pending. The ttyd source fix and GNU89 exit-37→EIO unit case remain in the immediately preceding commit. No local full firmware build or hardware validation is claimed.

---

## 2026-12-29 — Normalize ttyd launcher failure status before boot aggregation

- Caller-backed review found a real status-domain mismatch in `start_ttyd_with_mode()`: after `eval("/usr/bin/ttyd.sh","start")` failed, the code mapped the child wait status and captured errno to `start_errno`, restored errno after logging, but then returned the original positive `start_status`. PID1's `rc_service_start_status_with_errno()` deliberately trusts positive status values before consulting saved errno, so an ordinary shell exit (for example 37) was being surfaced as an unrelated errno instead of EIO.
- Changed the failure branch to return `start_errno` and success to return 0. Added a source regression proving launch → errno capture/normalization → errno restoration → normalized return ordering and that the boot caller captures errno before aggregation. Added an explicit GNU89 unit assertion that child exit 37 maps to EIO.
- No changes to ttyd shell startup/rollback, listener gates, process identity or locks. Exact-SHA Process lifecycle validation is pending after the atomic commit; no local firmware build or hardware test is claimed.

---

## 2026-12-29 — Make SCUT/MentoHUST adapter contracts whitespace-insensitive

- Exact SHA 4238421b2adc39b7ba82c88ca60c9ec101824317: Shadowsocks run #52684758651 and AI handoff run #52684758600 PASS. Process lifecycle run #52684758844 was still progressing through the earlier SCUT crontab test and had not reached the optional-app source checks.
- Source review found the new SCUT/MentoHUST helper checker would reject the actual multiline C calls: it compared a contiguous string (and retained spaces inside the "SCUT client" literal) against raw source. Updated all four start/restart dispatch checks to compact the C function bodies and use the corresponding compacted tokens; simplified the config-error-before-launch ordering assertion for both start and restart wrappers.
- Checker-only follow-up. A fresh exact-head Process lifecycle and AI handoff run is required; no product source changed and no local firmware build or hardware validation is claimed.

---

## 2026-12-29 — Fix two whitespace-sensitive lifecycle source assertions and restore handoff structure

- Exact SHA 2a01f64aff444269d80a924b62f223b990b31dc3 Process lifecycle run #52684334276 passed the preceding shared process, checked-NVRAM, credential-file and ttyd tests, then failed only at the optional-app checker assertion for vlmcsd/iperf3. The code compared a whitespace-compacted function body against a matcher retaining a space after return; corrected the expected token.
- Exact SHA daf2a2f2ac730c250457795ee63c2a7c15557a87 Shadowsocks run #52684069350 passed all shell/process/lock regressions, then failed its final source checker because the firmware-restore helper call spans multiple C lines. The checker now compacts the wrapper and helper before checking the complete call and errno contract.
- Rebuilt the malformed SESSION_HANDOFF.md verification bullet into separate complete CI-history bullets and restored a real top-level “Exact first action for the next GPT” section. No product source changed. Fresh exact-head Process, Shadowsocks and AI handoff Actions are required. No local full checkout, MIPS build or hardware validation is claimed.

---

## 2026-12-29 — Align optional-app checker with AliDDNS and shared launcher adapters

- Exact parent-SHA Process lifecycle run #52683759148 on ad9ade9adacc7e3be162bc1bba3979ee41a5ef1d completed FAIL after preceding lifecycle and policy tests passed. The checker reached AliDDNS after the DNS Forwarder assertion passed, then raised ValueError because it still expected direct eval("/usr/bin/aliddns.sh","start"); production now delegates start/stop/restart through aliddns_run_action().
- Updated the shared optional-app checker to validate AliDDNS's checked enable gate and helper errno-normalization sequence, SCUT/MentoHUST start/restart helper dispatches, and Shadowsocks firmware-restore dispatch. Stop-hook expectations remain with the errno-aware stop aggregator; lifecycle locking and firmware-restore postcondition behavior are unchanged.
- Checker/handoff/log correction only; no production source changed. Fresh exact-head Process lifecycle, Shadowsocks lifecycle and AI handoff runs are required. No local full checkout, MIPS firmware build or router validation is claimed.

---

## 2026-12-29 — Normalize SCUT/MentoHUST and Shadowsocks restore launcher statuses

- Caller review confirmed `start_scutclient()` and `start_mentohust()` feed `rc_service_start_status_with_errno()` in `start_services_once()`. Their raw positive `eval()` child exit codes were therefore treated as errno-style service results. The notification merger reduces restart results to success/failure, but the same restart wrappers now return a consistent errno-style result and preserve the captured operation errno across logging.
- Added `services_eval_script_action_status()` to clear/capture errno around `eval()`, map child wait failures through `rc_service_eval_failure_errno()`, log diagnostics and restore the normalized errno. Routed SCUT/MentoHUST enabled start and single-command restart/disabled-stop actions through it; their existing checked NVRAM gates and script-owned lifecycle locking remain intact. Stop hooks still use the checked stop aggregator, which converts errno-less wait failures to EIO.
- The firmware rollback callback consumes `start_ss_for_firmware_restore()` as an errno-style result before checking the Shadowsocks process-presence postcondition. Routed that launcher through the same adapter; the script's documented local-only success mapping remains in `ssp_start_for_firmware_restore()`.
- Added source contracts for helper ordering, all wrapper dispatches, boot error aggregation and the Shadowsocks restore handoff. Existing process-lifecycle and Shadowsocks Actions already include the changed production/checker paths and compile/run the shared GNU89 ASan/UBSan service-status regression. This source slice is committed with fresh exact-SHA Actions pending. No full checkout, MIPS firmware build, firmware image or hardware validation is claimed.

---

## 2026-12-29 — Repair optional-app and AI handoff exact-head checks

- Exact SHA `8a5d65bc2af21f1919a6a73b17ea8e94f2fb5a51` Process lifecycle run #52682659102 failed at the optional-app source checker because it expected a direct DNS Forwarder `eval()` in `stop_dnsforwarder()`. The production wrapper correctly routes through `dns_forwarder_run_action()`; updated the checker to validate stop/start/restart routing and the adapter's clear → eval → capture → normalize → log → errno-restore sequence.
- Exact SHA `8a5d65bc2af21f1919a6a73b17ea8e94f2fb5a51` AI handoff docs run #52682659176 failed because the handoff heading lacked the required literal `the`. Restored the exact schema heading and recorded both failures plus the next caller-backed audit action.
- Checker and handoff governance repair only; no product source changed. Fresh exact-SHA Actions validation is pending after the atomic commit. No local full checkout, MIPS build, firmware artifact or hardware validation is claimed.

---

## 2026-12-29 — Correct optional daemon source-checker newline marker

- Review of `23c6f49564f0e03fa14eebce20c0bc9e2971ce1b` found the new `extract_c_function_body()` signature in `check_optional_app_start_status.py` had a doubled backslash before `n`, so it searched for literal backslash+n rather than the line break before the helper body.
- Corrected the marker to a single Python newline escape. Production C remains unchanged. Exact-head process-lifecycle validation is required for the corrected checker and optional daemon adapter.

---

## 2026-12-29 — Normalize vlmcsd and iperf3 start launcher statuses

- Caller-backed review found `start_vlmcsd_with_mode()` and `start_iperf3_with_mode()` returned raw `eval()` child wait statuses after protected-listener authorization and optional-daemon process-presence checks. The boot aggregator treats positive start results as errno-style failures, and notification restart paths return through these start helpers; shell exits such as 1 or 17 could be misreported as EPERM/EEXIST.
- Added one feature-guarded optional-daemon start adapter shared by vlmcsd/iperf3. It clears/captures errno, normalizes nonzero wait statuses with `rc_service_eval_failure_errno()`, logs the raw status, restores errno after logging and returns an errno-style failure. Existing enable, listener, RUNNING/ABSENT/UNKNOWN presence checks and restart stop-failure gates are unchanged; stop wrappers remain under their existing presence-aware policy.
- Extended the optional-app lifecycle checker to verify normalization order and both start-helper call paths. The existing process-lifecycle workflow already compiles/runs the shared GNU89 ASan/UBSan regression and watches the helper/test source paths.
- Parent main: `ff45dca531944d3e2aebc8562ada0ff6298f2ea4`. Exact-SHA process-lifecycle Actions validation is pending at commit creation. No local full MIPS build or hardware validation is claimed.

---

## 2026-12-29 — Fix AdGuardHome checker declaration order

- Exact SHA `3366a371d801ef10493496244349c5734eeb4443`, AdGuardHome config/security #52682016206 passed shell syntax, AdGuardHome secret/config publication regression, and the shared GNU89 ASan/UBSan child-wait-status regression. It then failed the final Python source checker with `NameError: adguard_stop is not defined`.
- The checker had placed the new wrapper assertions before creating `adguard_stop`, `adguard_start` and `adguard_restart` function-body variables. Moved extraction above the assertions; no product source changed.
- Parent main: `9c7e4199fb83081d29d3360da2e70af61bc8d49b`. Fresh exact-SHA AdGuardHome validation is required.

---

## 2026-12-29 — Fix compacted AliDDNS start-dispatch assertion

- Exact SHA `53e16074bcc0b072c0b925ea8403581401d219d6` AliDDNS workflow #52681766313 passed shell syntax, signed API transport, public IPv4 lookup, WAN IPv6 discovery, DNS/custom-script/lifecycle-lock tests, configuration fingerprint, CA bootstrap/default-script boot, HMAC privacy, and the shared GNU89 ASan/UBSan service-status regression. Its last source-contract step failed because it removed whitespace from `start_service` then searched for a string that still contained spaces.
- Corrected the compacted matcher to `returnaliddns_run_action("start");`. This is checker-only; production fix remains `53e1607...`.
- Parent main: `3366a371d801ef10493496244349c5734eeb4443`. The AliDDNS workflow on a fresh exact SHA must now rerun to validate the corrected checker.

---

## 2026-12-29 — Normalize AdGuardHome lifecycle launcher wait statuses

- Caller-backed review found `stop_adguardhome()`, `start_adguardhome()` and `restart_adguardhome()` returned raw `eval()` child wait statuses. Stop participates in the fatal pre-service firewall listener-containment group; start is collected by the boot status aggregator and firmware-restore callback; restart is merged into PID 1 notification results. Ordinary shell exits could therefore be misread as unrelated errno values.
- Added one action adapter for all three operations. It clears/captures errno, maps failed wait statuses with `rc_service_eval_failure_errno()`, logs the raw status, restores normalized errno after diagnostics and returns errno-style status. Checked enable state, protected-listener preflight and the single shell-owned stop/start transaction remain unchanged.
- Extended the AdGuardHome contract to validate normalization order, all wrapper routes and shared exit mappings (1, 17, 127, 255). The push/pull workflow now compiles and runs the shared GNU89 ASan/UBSan service-status regression.
- Parent main: `53e16074bcc0b072c0b925ea8403581401d219d6`. Exact-SHA validation will be inspected after the atomic commit. No local full checkout, MIPS cross-build, firmware image or physical-router validation is claimed.

---

## 2026-12-29 — Normalize AliDDNS lifecycle launcher wait statuses

- Caller-backed review found `start_aliddns()` already calculated `rc_service_eval_failure_errno()` and restored errno after logging, but returned the raw positive `eval()` child wait status. Firmware-update restore passes this return value into `firmware_update_service_restore_postcondition_status()`, so an ordinary shell exit such as 1 or 17 could be mistaken for EPERM/EEXIST. The notification restart path likewise consumes its return through the RC result merger.
- Added one `aliddns_run_action()` adapter for stop/start/restart. All nonzero eval wait statuses now become errno-style errors, while captured syscall errno is retained; logging preserves the normalized errno. The checked `aliddns_enable` gate remains before start, and restart remains one shell-owned serialized action rather than split stop/start calls.
- Extended the existing AliDDNS source contract to verify normalization order, shared mappings for exits 1/17/127/255 and every wrapper's routing. Its workflow now compiles/runs the shared GNU89 ASan/UBSan service-status regression.
- Parent main: `b6380bfe0ff3d266f3f537beaa73eeb3b975f9a6`. Exact-SHA AliDDNS Actions validation is pending at commit creation. No local full checkout, MIPS cross-build, firmware image or physical-router validation is claimed.

---

## 2026-12-29 — Align firewall Adbyby listener check with status adapter

- The exact `252186e9e6780a59ea9d37adc3b0018196257c5e` Firewall Startup run #52681091757 passed its earlier WireGuard authorization step but failed the next Adbyby protected-listener source contract: `scripts/check_firewall_adbyby_listener.py:35` still searched `start_adbyby()` for direct `eval("/usr/bin/adbyby.sh","start")`.
- Updated that contract to require `adbyby_run_action("start")`, verify the action adapter owns the launcher `eval()` and common errno normalization, and verify restart/update authorization preflight precedes adapter dispatch. Stop-function registration, firmware restore caller and workflow path gates remain checked.
- This is a test-only correction after the Adbyby production fix `9fc47d9...`; no firmware source is changed. Fresh exact-head Firewall Startup Actions must confirm the full suite proceeds beyond source contracts.

---

## 2026-12-29 — Restore handoff schema required by AI documentation gate

- PID1 queue #52681091822 on `252186e9e6780a59ea9d37adc3b0018196257c5e` passed. Firewall Startup #52681091757 was still in progress at the prior check. AI handoff #52681091834 failed because the new handoff omitted validator-required headings and the exact conditional-checkpoint sentence; the checker reported `current handoff does not require an end-of-session accuracy checkpoint`.
- Rebuilt `SESSION_HANDOFF.md` with the required Current repository state, Active task, Verification boundary and Exact first action sections; restored the continuous-execution and mandatory-checkpoint wording. The checkpoint is mandatory, while a document edit remains conditional on materiality.
- The Adbyby checker correction from `ab55c59f4460f9fb3f5b5bca9e18d160887d2dcd` is already present and now expects `adbyby_run_action("restart")`. This commit fixes only the handoff validator blocker and records the exact observed gate state.

---

## 2026-12-29 — Update Adbyby restart contract for normalized adapter

- Exact-SHA Adbyby run #52680557059 on `9fc47d934f27a885da6bad5978d4036225db38a3` confirmed the new shared GNU89 ASan/UBSan regression and the extensive Adbyby shell regressions all PASS, but the final source contract still searched `restart_adbyby()` for the removed direct `eval()` call and failed at line 835.
- Updated the restart assertion to require `adbyby_run_action("restart")`; the same checker already verifies the adapter's errno clear/capture/normalization/log/restore order and verifies stop/start/update routing. Production code is unchanged in this checker-only repair.
- Parent main: `252186e9e6780a59ea9d37adc3b0018196257c5e`. A fresh Adbyby workflow run on the new SHA is required to validate the complete contract.

---

## 2026-12-29 — Align dependent source contracts with normalized launch adapters

- Exact-SHA Actions review found two stale source-contract assertions after SQM/WireGuard adapter refactors: Firewall Startup Stability #52680098455 on `c763b770659abec178c8567b10864a3f85ddc09d` expected direct WireGuard `eval()`; PID 1 notification queue #52679956585 on `794fa26afff8af1137a7ac99d9d65b8a47370ebb` expected direct SQM/WireGuard launch expressions. Both failed before runtime regression steps.
- Updated the firewall checker to verify the remote authorization gate precedes `wireguard_run_action()` and the helper owns `eval()`. Updated PID 1 embedded assertions to expect `sqm_run_action()` and `wireguard_run_action()` for start/restart. Production source is unchanged in this repair.
- Parent main: `9fc47d934f27a885da6bad5978d4036225db38a3`. Fresh exact-head runs are required to validate these checker changes; older failures remain historical failures until a later SHA passes.

---

## 2026-12-29 — Normalize Adbyby lifecycle launcher wait statuses

- Caller-backed review found the RC stop/start/restart/update wrappers returned raw positive `eval()` child wait statuses. Firmware rollback calls `start_adbyby()` through an errno-style service callback, and the other wrappers feed the notification/action result contract; shell exits such as 1 or 17 could therefore leak as unrelated errno values.
- Added one Adbyby action adapter for all four operations. It clears/captures operation errno, maps failed child wait status through `rc_service_eval_failure_errno()`, logs the raw status, restores normalized errno after diagnostics, and returns the errno-style status. Protected-listener authorization and the launcher's serialized action boundary remain unchanged.
- Extended the existing Adbyby source contract to pin normalization order and each wrapper's routing. Added the shared GNU89 ASan/UBSan status regression to the Adbyby workflow and its push/pull path filters, covering child statuses 1, 17, 127 and 255 as `EIO`.
- Parent main: `9847301c17aa441233439cdaf0c1ff38f5b07148`. Exact-head Actions validation is pending at commit creation. No local full checkout, MIPS firmware build or physical-router validation is claimed.

---

## 2026-12-29 — Repair DNS Forwarder source-checker newline marker

- Post-commit review of `f91c05a3849d6574f8105112c9525836da5a2020` found that the new `function_body()` signature in `check_dns_forwarder_launch.py` contained a doubled backslash, so Python searched for the literal characters `\\n` rather than the newline between the C return type and function name. The DNS workflow would fail its source-contract lookup before exercising the regression suite.
- Corrected the Python string to use the newline escape. No production source changed. A fresh exact-head DNS workflow run is required; the earlier #52680219197 was queued when last inspected and does not validate this correction.
- Parent main: `f91c05a3849d6574f8105112c9525836da5a2020`. This checker-only correction is covered by the DNS workflow's existing push/pull path filters. No local full checkout execution is available here.

---

## 2026-12-29 — Normalize DNS Forwarder launcher wait statuses

- Caller-backed review found the DNS Forwarder stop/start/restart RC wrappers returned raw positive `eval()` child wait statuses. The normal boot aggregator interprets positive wrapper results as errno-style service failures, so shell exit codes could be misreported as unrelated errno values.
- Added a shared action adapter that clears/captures operation errno, normalizes failed child wait statuses through `rc_service_eval_failure_errno()`, logs the original wait result, restores the normalized errno after diagnostics, and returns the errno-style status. Protected-listener authorization and the shell launcher's NVRAM/lifecycle-lock behavior remain unchanged.
- Extended the existing DNS Forwarder source contract and push/pull workflow dependency set. The workflow compiles and executes the shared GNU89 ASan/UBSan service-status tests, including exit statuses 1, 17, 127 and 255 mapping to `EIO`.
- Parent main: `c763b770659abec178c8567b10864a3f85ddc09d`. WireGuard lifecycle run #52680098519 on preceding exact SHA `c763b770659abec178c8567b10864a3f85ddc09d` was queued at last check; SQM lifecycle run #52679955825 on `794fa26afff8af1137a7ac99d9d65b8a47370ebb` completed PASS. No local full checkout, full MIPS firmware build or physical-router validation is claimed.

---

## 2026-12-29 — Normalize WireGuard lifecycle launcher wait statuses

- Caller-backed review found `stop_wireguard()`, `start_wireguard()` and `restart_wireguard()` returned raw positive `eval()` child wait statuses. Boot aggregation and firmware-restore callers use errno-style positive service results, so shell exits such as 1 or 17 could be confused with `EPERM` or `EEXIST`.
- Added one action adapter for stop/start/restart. It clears and captures errno around the launcher, maps nonzero child wait status with `rc_service_eval_failure_errno()`, logs the raw launcher status, restores normalized errno after diagnostics and returns the errno-style status. Checked NVRAM and remote-listener gates plus the launcher's serialized lifecycle lock remain unchanged.
- Extended the WireGuard source contract and workflow to compile/run the shared GNU89 ASan/UBSan service-status regression (exit statuses 1, 17, 127 and 255 normalize to `EIO`).
- Parent main: `794fa26afff8af1137a7ac99d9d65b8a47370ebb`. SQM workflow #52679955825 on prior exact SHA `794fa26afff8af1137a7ac99d9d65b8a47370ebb` was IN_PROGRESS when inspected. This WireGuard change's Actions will be checked on its exact commit SHA. No local full checkout, full MIPS firmware build or physical-router validation is claimed.

---

## 2026-12-29 — Normalize SQM lifecycle launcher wait statuses

- Caller-backed review found the SQM RC wrappers returned raw positive `eval()` child wait statuses from start, stop and restart. The boot aggregator treats positive service results as errno-style failures, so ordinary shell exits such as 1 or 17 could be misreported as `EPERM` or `EEXIST` instead of `EIO`.
- Added one action adapter that clears and captures errno around `eval()`, applies `rc_service_eval_failure_errno()` to failed wait statuses, logs the original wait status, restores normalized errno after logging, and returns that errno-style status. Existing checked `sqm_enable` gates and the shell launcher's lifecycle lock are unchanged.
- Extended the SQM source contract to pin stop/start/restart routing through the adapter. The SQM workflow now compiles and runs the shared GNU89/ASan/UBSan child-wait-status regression, covering exit statuses 1, 17, 127 and 255.
- Parent main: `cf06b47db457b07cb3270aea440230f755a61d54`. Exact-head Actions validation is pending at commit creation. No local full-checkout test, MIPS cross-build, firmware L3 or physical-router L4 is claimed.

---

## 2026-12-29 — Normalize LAN authentication daemon launch failure status

- Caller-backed audit found `auth_kabinet_start_service()` returned the raw positive `eval("/usr/sbin/lanauth")` wait status to `auth_kabinet_restart_with_ops()`, which propagates callback status as the restart error. Arbitrary child exit codes could therefore be exposed as errno values; the subsequent credential-file `unlink()` could also overwrite the launcher errno before the caller reported it.
- The callback now clears errno before eval, captures it immediately after, normalizes nonzero wait status through `rc_service_eval_failure_errno()`, performs best-effort credential cleanup, and restores the launch error to errno before returning. Cleanup diagnostics cannot replace the primary launcher failure.
- Extended the LAN-auth NVRAM workflow source contract and added the shared GNU89 ASan/UBSan service-status regression, which covers child exit codes 1, 17, 127 and 255 mapping to `EIO`. No firmware cross-build or router hardware test is claimed.

---

## 2026-12-29 — Normalize iNIC detached-daemon launcher wait status

- Caller-backed review found `start_inicd_unlocked()` returned raw positive `eval("/sbin/inicd")` child wait status. The public lifecycle wrapper treats positive returns as errno values, so child exit codes such as 1 or 17 could be misreported as `EPERM`/`EEXIST` rather than a generic launcher failure.
- The launcher now clears errno before eval, captures it immediately afterward, normalizes a nonzero wait status through `rc_service_eval_failure_errno()`, sets the normalized errno and returns the error status. Existing shared regression `test_eval_child_exit_status_is_not_errno` covers child exits 1, 17, 127 and 255 mapping to `EIO`.
- Extended the iNIC signal/lifecycle workflow to compile and run the shared GNU89 ASan/UBSan service-status regression and added a source contract for clear → eval → capture → failure gate → normalize → return. No firmware cross-build or hardware test is claimed.

---

## 2026-12-29 — Correct VPNC pppd failure-gate assertion order

- Exact `c871c629ef09b1490f55c2c898119691881dc6fd` VPNC workflow #52678757554 still failed at the final static source checker. The previous multiline-matcher correction found the call and its argument lines, but incorrectly required the failure gate to occur after errno normalization. Production correctly checks `if (pppd_launch_status != 0)` first, then normalizes that failed wait status inside the branch before returning `-1`.
- Reordered the checker to enforce clear → eval → capture → failure gate → errno normalization → both call arguments → negative return. Confirmed the order against the fetched production `vpn_client.c`; no production source changed in this follow-up. The earlier rollback/sanitizer and late PID-file publication tests passed; fresh exact-head workflow run is required.

---

## 2026-12-29 — Fix VPNC multiline errno-normalization source assertion

- Exact SHA `205d0417b8de4e6e78c23c97494dca89b67aa3bf` VPNC xl2tpd workflow #52678505344 failed only in its embedded source checker: the new assertion searched for the full `rc_service_eval_failure_errno()` assignment on one line, while the production C call intentionally spans two lines. The earlier VPNC PPP rollback regression, sanitizer test, late PID-file publication test and shared xl2tpd attach tests passed.
- Updated the checker to locate the function call and its two argument lines separately, keeping the required clear → eval → capture → normalize → failure gate → `return -1` ordering. No production source change in this follow-up; a fresh exact-head run must validate the corrected matcher.

---

## 2026-12-29 — Normalize PPP VPN client pppd launch failure

- Caller-backed audit found `start_vpn_client_locked()` returned the raw positive `eval("/usr/sbin/pppd")` child exit status on launch failure, although the same function uses positive status `1` for its non-error already-running/skip outcome and returns `-1` for other failures. A pppd child exit code of `1` could therefore masquerade as that non-error outcome to callers.
- The launch now captures errno immediately after `eval()`, maps the wait status through `rc_service_eval_failure_errno()`, restores the normalized errno and returns `-1`. The shared service-status unit test already covers child exit statuses `1` and `17` mapping to `EIO`; the VPNC workflow now asserts clear → eval → capture → normalize → negative failure return ordering.
- The exact-head VPNC workflow is required to validate the source contract and existing GNU89 policy regressions. No MIPS build or hardware test is claimed.

---

## 2026-12-29 — Repair storage-hotplug shared-helper source contract

- Exact SHA `526ff36f5ac00f39235c88875b592a158cc91555` storage hotplug run #52677620570 failed at its final embedded source contract: the new helper assertions referenced undefined `ROOT` instead of the already-defined `rc_dir`. The subsequent hook-order assertion also still searched for the removed USB-local `record_usb_printer_start_status()` name.
- Replaced both file reads with `rc_dir` paths and changed the hook-order matcher to `rc_service_start_record_first_failure()`. This corrects workflow-only validation; production helper and six call sites are unchanged. The earlier f189 storage run #52677084558 passed before this shared-helper refactor. A fresh exact-head storage run is required.

---

## 2026-12-29 — Align USB printer NVRAM checker with shared first-error recorder

- Exact SHA `526ff36f5ac00f39235c88875b592a158cc91555` USB modem WDM/NDIS physical-identity run #52677620635 failed in `scripts/check_usb_printer_nvram.py` at line 236. The checker still searched for `rc_first_service_start_status()` at the optional-hook/device error merge after the USB printer implementation moved to the tested `rc_service_start_record_first_failure()` helper.
- Updated both source-order assertions, required exactly six production calls, and tied the checker to the shared helper and its errno-retention unit test. The failure was a stale static checker; the preceding modem/WAN/firewall contracts passed. Storage launch-status regression #52677620541 and AI handoff docs #52677620339 PASS; USB storage #52677620570 and XY-C1 #52677620492 were in progress.
- This is checker-only; no product source behavior changed. A fresh exact-SHA modem/USB Actions run must validate the corrected check.

---

## 2026-12-29 — Unit-test USB printer first-failure errno retention

- The p910nd launch path now normalizes wait status, and `exec_printer_daemons()` captures the errno belonging to its first failure. Replaced the USB-local, untested first-error recorder with reusable `rc_service_start_record_first_failure()` in the shared service-status policy.
- Added GNU89 unit coverage for success with stale errno, positive errno-style failures, raw `-1/errno`, negative `-errno`, and preservation against later failures. Updated the storage-hotplug source contract to verify all six production call sites and the shared helper/test; the same workflow already compiles `tests/service_start_status.c` with warnings-as-errors and sanitizers.
- Exact-head Actions are required for host regression; no MIPS build or router hardware test is claimed.

---

## 2026-12-29 — Catch up development-log rolling-window rotation

- Exact SHA `f1899e9cabb087450f52e8bf92adc0ea4da35a4c` AI handoff run #52676924866 failed because `dev_log.md` contained 163 dated records, exceeding the validator's 120-record rotation threshold. The subsequent f189 exact-head AI check was also queued while the same oversized root remained.
- Preserved the oldest 144 complete records verbatim in chronological order at `docs/dev-log/2026/12/part-095.md`, updated the canonical index with the archive Git blob SHA/byte count, and retained the newest 20 root records. This is a catch-up rotation after the root had overshot the normal threshold; no historical record was discarded or rewritten.

---

## 2026-12-29 — Align USB printer startup errno contract after source review

- The first p910nd errno commit `a06872570c2cfb02ebd6fce115df4d96ba0ccebe` correctly normalizes the launcher wait status and retains the first errno. While the matching storage-hotplug workflow was still QUEUED (#52676924886), re-reading its inline checker found one remaining index assertion that searched for the removed `rc_first_service_start_status()` hook aggregation instead of the new recorder. This was caught before that source-contract step ran; no failure is claimed for that queued job.
- Updated the hook-order assertion to follow `record_usb_printer_start_status()` and aligned the continuation indentation for all six recorder calls. No runtime behavior changed in this follow-up; the new exact-head storage workflow must exercise the corrected contract.

---

## 2026-12-29 — Normalize p910nd launch wait status and preserve first printer startup error

- `start_p910nd()` previously passed raw positive `eval()` child-exit status into the USB-printer lifecycle wrapper. Its enclosing multi-device startup continued after failures but only retained the first status; later checks could overwrite `errno` before `usb_printer_lifecycle_finish()` captured it.
- The p910nd launcher now clears/captures errno and maps failed eval wait status through `rc_service_eval_failure_errno()`. The printer startup aggregate records the first status and matching errno at the failure site, then restores that errno after all independent devices/daemons have been attempted.
- Extended the existing USB storage hotplug workflow source contract to enforce the eval normalization order and first-error/errno retention. Exact-head Actions provide the required host regression; no local MIPS build or router hardware test is claimed.

---

## 2026-12-29 — Fix PID 1 AliyunDrive compact-source matcher

- Exact SHA `65d843cdaa8de41fa5077ebb4a0259dabd5f4bdf` PID 1 run #52675662753 failed in the new source assertion at embedded Python line 580 with `ValueError: substring not found`. The checker compacts the C function using `"".join(start_body.split())`, which removes whitespace inside quoted service-name literals as well as formatting; the expected selector and protected-listener strings incorrectly retained the space in `AliyunDrive WebDAV`.
- Corrected both expected compact strings to `AliyunDriveWebDAV`. Verified locally against the fetched production `start_aldriver()` body that selector → config rejection → disabled gate → protected-listener check → errno clear → captured eval → errno normalization occurs in order.
- Workflow/checker-only correction; no production C changed. The preceding PID 1 queue compile/runtime regressions all passed; failure was isolated to the final source-contract step. Process inventory/fail-closed run #52675333538 (job `163016295547`) remained IN_PROGRESS at last inspection. New exact-head Actions are required; no local firmware build or hardware validation is claimed.

---

## 2026-12-29 — Align PID 1 AliyunDrive launcher source contract

- PID 1 notification-queue run #52674980875 on SHA `5e4c51598958786cc0ee8a88893ff14845615a64` failed its final embedded Python contract: the generic service-launcher branch expected `return eval(...)` from `start_aldriver()`. Production correctly captures eval and maps the child wait status through `rc_service_eval_failure_errno()`.
- Added a dedicated AliyunDrive branch asserting selector/config read → disabled gate → protected-listener check → errno clear → captured eval → shared eval-status normalization. Other service launchers retain their existing direct-return contract.
- On exact SHA `05e23c53013a4c570e44fd7758fb8d1bfe56c5b0`, AliyunDrive lifecycle #52675333592, HTTPD #52675333513, AI handoff #52675333567, Service ESRCH #52675333638, and the listed MiniUPnP/802.1x checks passed. Process inventory/fail-closed #52675333538 was in progress at last inspection.
- This is a workflow-contract-only correction. No production source changed; a fresh exact-head notification-queue run must verify it.

---

## 2026-12-29 — Align LLTD and AliyunDrive launcher status contracts

- Exact SHA `5e4c51598958786cc0ee8a88893ff14845615a64` AliyunDrive lifecycle #52674980835 failed at its final source/RC checker because the script still required raw `return eval(...,"start")`. The source correctly normalizes the captured eval result; the contract now requires errno clear → captured eval → `rc_service_eval_failure_errno()`.
- Corrected the Process lifecycle LLTD tuple: `start_lltd_unlocked()` is a selector/config wrapper; `start_lltd_enabled_unlocked()` contains the actual `eval("/bin/lld2d")` and its eval-status errno normalizer.
- On the 5e exact SHA, Process inventory/fail-closed #52674980785 was `in_progress` and Process inventory #52674980734 was `queued`; neither is claimed as PASS. New exact-head Actions are required.
- No production C source changed in this checker correction. No local binary or firmware build is claimed.

---

## 2026-12-29 — Normalize AliyunDrive WebDAV launch eval status

- `firmware_update_start_aldriver()` converts a positive `start_aldriver()` result to `errno` when the callee has not set errno. The prior implementation returned raw `eval()` wait status, so child exit 17 could become errno 17 (EEXIST).
- `start_aldriver()` now clears errno immediately before launch, captures the eval status, and returns `rc_service_eval_failure_errno(start_status, errno)`; enable-mode and protected-listener gates are unchanged.
- Extended `check_process_lifecycle_integration.py` to assert the source order. Existing shared `service_start_status.c::test_eval_child_exit_status_is_not_errno` covers positive child exits mapping to EIO and captured ENOENT.
- Commit `4fd4a27435fbb92864d94d50523f16cea97a2d02` WAN DHCP callback #52674480234, MiniUPnP NFQUEUE #52674480248 and 802.1x #52674480264 are PASS; Process inventory/fail-closed #52674480278 remained IN_PROGRESS when inspected. New exact-head Actions required.

---

## 2026-12-29 — Align ZCIP and rstats launch source contracts

- Exact SHA `3705372561034da3193b75244f2f54299ea5edc2` WAN DHCP callback #52674132662 failed at the inline source contract that still required raw eval returns from `start_zcip_viptv()` and `start_zcip_wan()`. Those wrappers were already normalized in `99fa0be5000cb87707c7cb98efd21464242c88b9`; updated the workflow to verify errno clear → captured eval → `rc_service_eval_failure_errno()`.
- Process inventory/fail-closed #52674132644 was still running when inspected. Its source checker tuple searched for `eval("/sbin/rstats")` in `start_rstats_unlocked()`, which is only a wrapper; the actual eval resides in `start_rstats_enabled_unlocked()` and uses `rc_service_eval_failure_errno()`. Corrected the checked function boundary; no production source changes in this slice.
- Exact SHA 370 WAN route #52674132676, AI handoff #52674132705, and WAN teardown #52674132785 were PASS. Process and DHCP regressions require new exact-SHA runs to verify the two stale matcher corrections.

---

## 2026-12-29 — Normalize detached IPTV and PPPoE launcher statuses

- Caller audit found raw eval child-exit statuses from msd_lite/udpxy, XUPnP, IGMP proxy and PPPoE relay launchers flowed into detached-daemon confirmation helpers. Those helpers preserve a failed launcher status; callers use errno-style positive codes, so child exit 17 could be reported as EEXIST instead of EIO.
- Normalized eval results at each launch boundary with `rc_service_eval_failure_errno()`. XUPnP's alternate `system("/usr/bin/xupnpd &")` path now uses `rc_service_system_command_status()` rather than returning the shell wait status as an errno.
- Extended `check_process_lifecycle_integration.py` to assert normalize-before-confirm ordering for both IPTV proxy variants, IGMP proxy, both XUPnP launch branches, and PPPoE relay. Existing `service_start_status.c` regressions cover positive eval/system wait statuses and captured syscall errno.
- The preceding detect_wan checker correction `8249eecbbf90d4c0f2203452909e4f0d96002846` had nine exact-SHA Actions queued/in-progress at last inspection. No new local test binary or firmware build is claimed.

---

## 2026-12-29 — Align detect_wan launcher source-contract regression

- Exact-head WAN route run #52673442852 for `99fa0be5000cb87707c7cb98efd21464242c88b9` failed at `scripts/check_wan_detect_wan_status.py`. The source checker still required the removed `launch_errno > 0 ? launch_errno : EIO` conditional, but the production implementation now correctly calls `rc_service_eval_failure_errno(launch_status, launch_errno)` and assigns the normalized result to `startup_status`.
- Updated the regression assertion to require the eval-specific normalizer and returned startup status. No production source changed in this checker-only correction.
- Process lifecycle #52673443108 and AI handoff #52673442926 passed; XY-C1 #52673442826 remained in progress at the last query. The new SHA needs its own exact-head Actions.

---

## 2026-12-29 — Normalize detect_wan and ZCIP eval launch statuses

- Audit of remaining `net_wan.c` eval sites found `start_detect_wan_with_readiness()` recorded EIO in `startup_errno` but still returned the raw positive eval child status via `startup_status`; callers later interpret positive statuses as errno-style failures.
- `start_zcip_wan()` and `start_zcip_viptv()` also directly returned positive eval wait statuses through WAN and IPTV start callers. All three entry points now clear errno, capture eval, and normalize via `rc_service_eval_failure_errno()` before returning.
- `check_modem_wan_start_status.py` now asserts detect_wan capture/normalization and errno reset → eval → normalization for both ZCIP wrappers. Existing `service_start_status.c::test_eval_child_exit_status_is_not_errno` covers positive child exits and captured errno; no local binary was built.
- Earlier WAN teardown/up hook corrections are in `550955f0aec6fd1d4c466b349388ba7ebf50d1cc` and `6f85d0036c99d3467c1026d83066133a929a9f84`. Exact-SHA Actions for this new commit are required.

---

## 2026-12-29 — Normalize WAN-up optional hook eval statuses

- The startup mirror of the teardown defect was confirmed by tracing `wan_up_internal_with_route_status()` into `start_wan_internal()`: post-up and PPPoE-MWAN `detect.sh` hook positive `eval()` statuses flowed into `wan_start_status`, then downstream errno normalization could misreport child exit 17 as errno 17.
- Added errno reset / eval-specific normalization before startup status aggregation for both optional hooks. Extended `check_modem_wan_start_status.py` to enforce the reset → eval → `rc_service_eval_failure_errno()` ordering. The existing shared helper regression covers positive exit-code and captured-errno mappings.
- New source/checker SHA needs exact-head Actions; the preceding WAN-down slice is in commit `550955f0aec6fd1d4c466b349388ba7ebf50d1cc`. Process lifecycle's prior stale launcher matcher was corrected in `7dfebbed884da9d3b56ad77e9ce269d64905e92d`.

---

## 2026-12-29 — Align telnetd launcher integration contract

- Exact-head Process inventory/lifecycle Action #52672196957 failed at `scripts/check_process_lifecycle_integration.py:5132`. Its assertion searched for `rc_service_start_failure_errno()` after `eval("telnetd")`, but production correctly normalized the eval return through `rc_service_eval_failure_errno()`; the generic start helper belongs to later readiness waits.
- Corrected the checker to require the eval-specific normalizer at the launch site. This changes only the test contract; source behavior is unchanged. Exact-head Process lifecycle Actions must confirm the correction.

---

## 2026-12-29 — Normalize WAN-down optional hook eval statuses

- Caller trace confirmed two raw `eval()` calls in `wan_down_internal()` (custom post-WAN down hook and PPPoE-MWAN `detect.sh`) flow into status aggregation; `stop_wan_locked()` passes the returned positive status to `wan_teardown_first_error_errno()`, which treats positive values as errno. A normal child exit 17 can be surfaced incorrectly as errno 17.
- Added errno reset and `rc_service_eval_failure_errno()` normalization around both hooks before aggregation. Extended `wan_teardown_policy.c` for child-exit→EIO, captured ENOENT and first-error precedence; `check_modem_wan_start_status.py` now enforces both source-order contracts.
- Prior route-cache workflow matcher correction `d21f4499900331c451306df900aaec0e9a7f916a` triggered WAN run #52672564172, which was QUEUED at the last query. This new source/test/checker SHA requires its own exact-head Actions.

---

## 2026-12-29 — Align WAN route-cache workflow contract

- Exact-head WAN route Action #52672196702 failed at “Verify route result propagation and cleanup ordering”, embedded Python line 371: `.github/workflows/wan-route-status.yml` still asserted the obsolete raw `return eval("ip", "route", "flush", "cache")` source shape. The new production helper had correctly captured eval and normalized its status; this is a stale source-contract assertion, not a failure of the new behavior.
- Updated the inline workflow contract to require errno clear → captured eval → `rc_service_eval_failure_errno()`, and prohibit a raw eval return. The route-policy test step precedes this assertion and remains separately observable in the run log.
- No production source changed in this workflow-contract correction. A new exact-head run is required to verify the corrected gate.

---

## 2026-12-29 — Normalize global IPv4 route-cache eval status

- Caller audit found `flush_route_caches()` was the only remaining raw IPv4 route cleanup `eval()` callback in the RC source. The WAN restart route policy preserves the positive child exit status, then `wan_start_abort_with_error_state()` passed that value to `rc_service_start_status_errno()` as though it were an errno.
- Updated `flush_route_caches()` to clear errno, capture the eval result, and return `rc_service_eval_failure_errno(command_status, errno)`.
- Extended `wan_route_flush_policy.c` with a cache-callback regression for positive child exit 17 → EIO, captured ENOENT preservation, continued cache cleanup, and first-error precedence. Extended `check_modem_wan_start_status.py` to enforce the source ordering. The shared helper's existing unit test covers its positive exit / syscall errno mapping.
- Exact parent `2585c7ad00ec250ce78dfea643163b689166e565` had ten selected push Actions completed PASS. The new source/test/checker commit still requires exact-SHA Actions. No local test binary, firmware build, artifact or hardware test is claimed.

---

## 2026-12-29 — Align IPv4 route cleanup checker contracts

- Exact-head investigation on `ed36bc14d0229329c82194efab99a76e088c6e4e` identified stale source matchers as the common cause of five failures: USB modem #52670825724, firewall #52670825766, process lifecycle #52670825769, XY-C1 #52670825688, and HTTPD #52670825737. The C/runtime policy regressions reached before these assertions passed; the old checks still required `return eval(...)` after `clear_if_route4()` had been correctly normalized.
- Updated `scripts/check_modem_wan_start_status.py` and the inline source contract in `.github/workflows/httpd-security.yml` to assert errno clear → captured eval → shared errno normalization ordering and reject raw eval returns.
- Restored the validator-required `## Active task` handoff section. Exact `ef33686847d10c751955ff38992ba21aae2f1770` AI handoff run #52671243300 had failed because the preceding handoff edit removed that literal heading.
- Immediate post-commit diff review caught that the expanded HTTPD inline Python assertions had lost the surrounding YAML heredoc indentation. Corrected the block indentation in this follow-up; the exact-SHA workflow must still validate it.
- No production C source changed in this checker/documentation correction. No local tests or firmware build were available; exact-SHA Actions for the resulting commit must confirm all corrections.

---

## 2026-12-29 — Normalize LAN IPv4 route cleanup eval result

- Fixed `clear_if_route4()` in `trunk/user/rc/src/net.c`: clear errno before eval, retain the raw child wait result locally, then return `rc_service_eval_failure_errno(command_status, errno)`. The LAN restart caller passes this result to `lan_restart_stop_errno()`, so leaving the wait status unnormalized could expose values such as 256 as errno.
- Extended `scripts/check_ipv6_service_type_status.py` to assert clear-errno → eval → normalization ordering. The shared helper regression already exercises positive wait statuses and captured errno.
- Source commit: `ed36bc14d0229329c82194efab99a76e088c6e4e`. Exact-head Actions runs `52670825737` and `52670825724` were observed failed, but their first causal steps were not yet established. No local compile, firmware artifact, or router hardware test is claimed.
- Next: inspect both exact-head failure logs, then trace all `flush_route_caches()` callers before changing any additional eval path.

---

## 2026-12-29 — WAN6 / RC launcher validation checkpoint

- Parent main SHA: `b7d205e548b8944d46a1b33bed69d5d6b73f8905`; frozen backup: `72f4f157a084f8184b9597ca5bf334b8080e5807`.
- Live source markers: SIT eval sites=8, native route eval sites=0, DHCPv6 normalized=false, runtime regression invoked=false, helper header count=1. These are source observations, not CI PASS.
- Exact-head Actions and current first task are recorded in `SESSION_HANDOFF.md`; re-query any pending run.
- Hardware L4 remains NOT VERIFIED.

---

## 2026-12-29 — RC errno / WAN6 exact-head checkpoint

- Parent main SHA: `b43757f4ba640fe8d1d5f1270f99908be65c7d57`; frozen backup remains `72f4f157a084f8184b9597ca5bf334b8080e5807`.
- Source marker state: native=not confirmed, sit=present, dhcp6c=not confirmed, runtime=not confirmed, nativeChecker=not confirmed, sitChecker=not confirmed. These source observations are not an Actions PASS.
- Exact-head workflows and their current statuses are recorded in `SESSION_HANDOFF.md`; re-query pending runs.
- Next action: Inspect the failed exact-head workflow(s) first: #52666070816 USB modem WDM/NDIS physical identity stability; #52666070847 Firewall Startup Stability Regression; #52666070780 Process inventory and lifecycle fail-closed regression; #52666070943 XY-C1 Firmware Validation. Read failed job logs, fix the originating source/test contract, and commit atomically.
- Hardware L4 remains NOT VERIFIED.

---

## 2026-12-29 — Continued RC errno and WAN6 lifecycle hardening

- Parent main SHA at this checkpoint: `453704673561110eaab2c8a3fc5110b8c990299f`; frozen backup remains `72f4f157a084f8184b9597ca5bf334b8080e5807`.
- Source tasks carried forward include the MTD Optware revoke-worker timeout, launcher errno normalization (Telnetd/watchdog/OpenVPN/HTTPD/802.1X/RPL2TP), and LLTD/RStats source-checker reconciliation. Current branch recent commit list and exact-head Actions are captured in `SESSION_HANDOFF.md`.
- WAN6 eval/wait-status work detection: SIT=not yet confirmed, native route=not yet confirmed, DHCPv6=not yet confirmed, runtime regression=not yet confirmed. Verify actual source and Actions before treating any pending part as complete.
- No physical-router validation was performed; hardware L4 remains NOT VERIFIED.

---

