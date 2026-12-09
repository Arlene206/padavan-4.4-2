## 2026-12-09 — Keep VPN route journal and route side effects consistent after rename

- Audited the atomic VPN route-lease publisher. It could successfully `renameat()` the new journal, then fail the parent-directory `fsync()` and return an error without telling callers the file was already visible. The PPP up callback then skipped route installation while leaving a lease that a later cleanup would interpret as owned routes; the compatibility down path could similarly skip deletion after publishing its journal.
- Added an explicit `published` outcome to the config publisher and VPN route-journal writer. A pre-rename failure remains fail-closed; a post-rename sync failure reports its error but callbacks continue the matching route operation against the already-visible journal. The down callback clears its state marker only after route cleanup and lease removal succeed.
- Added injected GNU89/ASan/UBSan regressions for pre-rename vs post-rename fsync failure and source-order checks for both PPP callbacks. Exact-SHA Actions status will be recorded after the run completes.

---

## 2026-12-09 — Align QMI private-credential checker with mutable path signatures

- USB modem identity Actions on SHA `23a447d30feabfd4c3b82ab332a0aa406682421b` passed WDM/NDIS discovery and WAN-start/firewall propagation, then failed the private-credential source check because `scripts/check_uqmi_private_credentials.py` still attempted to extract `qmi_control_network_stop_locked(const char *device_path)`.
- Updated the stop-body lookup and asserted the internal start/rollback/stop helper signatures match the writable, bounded caller buffer. The QMI credentials C regression itself passed; rerun the full integration contract on this checker commit.

---

## 2026-12-09 — Refresh remaining QMI helper body signatures in WAN checker

- The QMI helper signature change also left two later body-extraction calls in `scripts/check_modem_wan_start_status.py` using the old `const char *device_path` signatures. The earlier checks were updated, but the later rollback and stop-body checks still raised “missing function body” in the exact WAN/firmware/process checks on SHA `4cc78abe01cecf253454959706197338c407afe2`.
- Updated both remaining source-body lookups to the mutable path signatures. This completes the static checker migration; exact-SHA Actions rerun pending.

---

## 2026-12-09 — Update QMI device-path workflow signatures

- The exact USB modem identity workflow on `d3e2972573dfff947b03dd7eb1536d283e2a840f` and `4cc78abe01cecf253454959706197338c407afe2` failed its source contract because three inline checks still searched for the previous `const char *device_path` QMI helper signatures. The production helpers now correctly accept the writable path buffer built and length-checked in `qmi_control_network()`.
- Updated the workflow's stop/start helper signature matches and explicitly asserted the mutable stop prototype/rollback helper path. The dedicated modem checker is now positioned after its parser helper definition. Exact-SHA workflow rerun pending.

---

## 2026-12-09 — Place QMI argv contract after the C body parser definition

- While inspecting the newly committed QMI mutable-argv checker, found its new assertions had been inserted above the local `body()` helper definition. That would raise `NameError` before any contract could execute.
- Moved the assertions below the C-aware function-body parser; production source changes from `d3e2972573dfff947b03dd7eb1536d283e2a840f` remain intact. Exact Actions validation pending.

---

## 2026-12-09 — Keep QMI device path mutable through argv launch helpers

- The successful XY-C1 firmware log for `47931638fdc0409acb52c461e00755c0234eda14` also showed `-Wdiscarded-qualifiers` at both `_eval(stop_argv)` and `_eval(release_argv)` in `qmi_control_network_stop_locked()`: its `const char *device_path` parameter was inserted into the mutable `char *argv[]` vectors.
- The actual path is constructed in a writable, bounds-checked `char device_path[64]` by `qmi_control_network()` and is only synchronously forwarded through the static start/rollback/stop helpers. Changed those private helper parameters and prototype to `char *` so the argv type is honest without casting or copying, and added a source contract for the writable path flow.
- Exact-SHA XY-C1 build and WAN source-contract validation pending.

---

## 2026-12-09 — Normalize compact IPTV marker-return assertion

- Exact process-lifecycle run `48339007473` on `2fb504c2b2bf4447cd262ff26d97501686bee4b2` passed the dedicated IPTV NVRAM snapshot/mode regression and all preceding test steps, then failed in the final integration checker because it searched for `return marker_status;` after the same checker had removed all whitespace from that function body.
- Corrected the compact-source assertion to `returnmarker_status;`. No production source changed; rerun the exact process-lifecycle workflow on the new checker commit.

---

## 2026-12-09 — Remove const-discard warnings from WAN post-hook argv

- The successful XY-C1 build log for `47931638fdc0409acb52c461e00755c0234eda14` identified `-Wdiscarded-qualifiers` at both `eval(script_postw, ...)` calls in `wan_up_internal_with_route_status()` and `wan_down_internal()`: the argv wrapper accepts mutable `char *` arguments, but the fixed script path was held as `const char *`.
- Changed each local to a mutable `char script_postw[] = SCRIPT_POST_WAN`; the path bytes and argv invocation are unchanged. Extended the WAN source integration contract to keep both declarations mutable and preserve argv-based execution.
- Exact-SHA WAN route and XY-C1 validation pending.

---

## 2026-12-09 — Keep WAN6 route argv integration assertions const-correct

- The exact WAN-route Actions run `48337916670` on `2151c2de0101d67f2419e1cbf8b678ea852ea428` reached the source checker but failed because `scripts/check_modem_wan_start_status.py` still expected casts from the native route delete context's old `const char *` fields. Commit `2151c2de0101d67f2419e1cbf8b678ea852ea428` made the fields `char *` to match eval's mutable argv ABI; the casts were correctly removed.
- Updated the cross-WAN integration checker to assert the cast-free argv expressions and reject reintroduction of cast-away-const. The dedicated `wan6-native-route-rollback` run `48337916873` already passed on that source SHA; WAN-route workflow rerun pending.

---

## 2026-12-09 — Align process-lifecycle integration with IPTV marker helper

- Exact-head process-lifecycle run `48336881752` on `32f1181ce56f32da514ff726bc84c6abdda6848c` failed only in the shared source checker: it still expected the old inline `nvram_set(..., "1")` after the checked marker publication had been factored into `iptv_proxy_msd_lite_marker_publish()`. All preceding test steps passed; this was stale test wiring, not a firmware/runtime failure.
- Replaced the obsolete inline-write assertions with checks for checked NVRAM error propagation and both APP_MSD_LITE/udpxy compile-time marker values before either configuration/daemon launch. The dedicated IPTV NVRAM checker remains complementary.
- Exact checker-fix commit and its process-lifecycle Actions result are recorded in the session handoff after validation.

---

## 2026-12-09 — Match native WAN IPv6 route argv storage to eval ABI

- The XY-C1 build reported `-Wdiscarded-qualifiers` in `wan6_native_route_delete()`: its callback context exposed the IPv6 gateway/interface as `const char *`, while the `eval()` argv macro builds a mutable `char *` vector. Both pointers are assigned from caller-owned mutable buffers and the rollback callback runs synchronously before those buffers leave scope; change the private context to `char *` and remove the casts.
- Extended the native-route source contract to prevent reintroducing casts that discard constness. Existing native route ownership and identity regressions remain unchanged.
- Parent main: `32f1181ce56f32da514ff726bc84c6abdda6848c`. Exact-SHA WAN6 host/sanitizer workflow pending.

---

## 2026-12-09 — Refresh the IPTV status endpoint marker for the active firmware variant

- The web UI chooses MSD Lite's `/stat` or udpxy's `/status` endpoint using persisted NVRAM key `msd_lite_enable`. The key is written as `1` only by APP_MSD_LITE builds and is absent from default NVRAM values; NVRAM survives firmware upgrades. After switching from an MSD Lite image to a standard udpxy image, the stale `1` could leave the status link pointing at the wrong HTTP endpoint.
- `start_udpxy_locked()` now republishes the marker from the current compile-time `APP_MSD_LITE` selection before daemon setup/launch; checked NVRAM-write failures still abort startup. Added a policy regression for both values, a production source contract, and wired the existing IPTV NVRAM regression into the process-lifecycle Actions workflow.
- Parent main: `7384efdc5e13fc30810940ad3db7f1c0e3ab4c3b`. Exact-SHA GNU89/ASan/UBSan and source-contract Actions pending.

---

## 2026-12-09 — Validate bridge teardown ownership guard

- Source fix commit `3da13bab7df0377aa5bc71a59d548577024d42f8`: `br_del_all_ifs()` now records only ports for which this invocation's `SIOCBRDELIF` succeeded. A concurrent EINVAL/already-absent reconciliation still succeeds but cannot authorize bringing down or deleting the VLAN of an interface this invocation did not detach.
- The first exact-SHA workflow attempt `48334069716` failed before job creation because the new Python source-contract lines were mis-indented in the YAML block scalar. Workflow-only repair commit `e3a248afa33ef4f0068d92973faaf09f44c5c59c` corrected the indentation.
- Exact SHA `e3a248a`, Bridge port teardown hotplug run `48334403535`: **PASS**. GNU89/`-Wall -Wextra -Werror` ASan/UBSan compile/runtime passed; source-order contract confirmed the successful-detach ownership gate precedes EINVAL reconciliation and is the only assignment to `detached[i]`.
- Exact SHA `e3a248a`, AI handoff contract `48334403672`: **PASS**. Other observed regression runs on the same SHA for HTTPD auth/security, 802.1x, MiniUPnP packet/input/descriptor safety and workflow-size guard passed.
- Main has since advanced to `47931638fdc0409acb52c461e00755c0234eda14` with unrelated IPTV source fixes; exact XY-C1 build is currently running on that new SHA (run `48334760678`). No firmware L3 claim for that new SHA yet.

---

## 2026-12-09 — Keep MSD Lite exec argument mutable for the eval ABI

- The XY-C1 cross-build reported `-Wdiscarded-qualifiers` at the MSD Lite `eval()` call: its argv macro builds a `char *` vector, but the destination path was declared `const char *`. Make the fixed destination a local mutable character array so the argument type matches the exec wrapper without casting away const; the path contents and launch behavior remain unchanged.
- Exact-SHA firmware compile validation pending.
- Parent main: `e3a248afa33ef4f0068d92973faaf09f44c5c59c`.

---

## 2026-12-09 — Repair bridge cleanup workflow indentation

- The first exact-SHA run for bridge ownership commit `3da13bab7df0377aa5bc71a59d548577024d42f8`, run `48334069716`, failed before creating a job because the inserted Python source-contract assertions were not indented inside the YAML block scalar.
- Corrected the workflow indentation and simplified its assertions: the successful-detach ownership gate must appear before the EINVAL membership reconciliation, and the detached list must have exactly one assignment.
- The implementation and C policy test were not executed by the malformed workflow attempt; the corrected exact-SHA workflow is required before claiming PASS.
- Parent main: `4882d1ec0abbf91ff372c6243dfbc6e9e1d7028d`.

---

## 2026-12-09 — Initialize IPTV fallback status for fail-safe flow analysis

- The XY-C1 build of source SHA `123d8021fd0e7016cd6e15abb6f1bf90733899db` emitted `-Wmaybe-uninitialized` for `fallback_wan_status` in `restart_iptv_locked()`. The value was assigned and read under matching `!is_ap_mode` guards, so the warning was a conservative control-flow diagnostic; initialize it to zero explicitly to make the safe default unambiguous and avoid leaving a genuine future read-before-write hidden in build noise.
- This does not change the current AP-mode or router-mode control flow; the WAN fallback is still validated before it can be selected. Exact-SHA firmware compile validation pending.
- Parent main: `3da13bab7df0377aa5bc71a59d548577024d42f8`.

---

## 2026-12-09 — Do not down ports detached by a competing bridge teardown

- `br_del_all_ifs()` snapshots the target bridge's ifindices, then attempts `SIOCBRDELIF`. When the ioctl returns `EINVAL`, it rechecks membership and rewrites the operation result to success if the port is no longer in this bridge. The old code then marked that port as `detached[]` and proceeded to lower the interface and/or remove its VLAN, despite not having detached it. A concurrent bridge reconfiguration could have moved that interface to another bridge; target-bridge absence did not establish ownership for post-detach mutation.
- The cleanup list now records only a successful detach ioctl from this invocation. An idempotent `EINVAL` + absent-membership reconciliation still returns success, but does not authorize bringing the interface down or deleting the VLAN.
- Added a policy regression for successful versus idempotent/failed detach, plus a source contract ensuring the original ioctl result is captured before the membership-race path can rewrite it.
- Parent main: `112c85f11f910e63f7f15ec19098dfcc5843ecd5`; exact GNU89/ASan/UBSan bridge teardown workflow pending.

---

## 2026-12-09 — Roll back WLAN VIF when hardware-NAT registration fails

- Found a partial-startup path in `wif_control()`: on supported MT76xx builds, `ifconfig(..., IFUP)` could succeed and `hw_nat_register=1` fail. The caller then reported startup failure before bridge membership was committed, but the VIF remained administratively up. It now attempts to bring that VIF down and preserves the registration error while reporting rollback failure separately.
- Added a policy regression for success/no-op, failed registration with successful rollback, failed rollback and missing rollback callback, plus a source-order contract in the wireless radio Actions workflow.
- Parent main: `b02b63dac79425d6f7a69bfc6eb563dad533b1bb`. Exact-SHA wireless host/sanitizer and source-contract validation pending.

---

## 2026-12-09 — Close the full-scan daemon PID-generation validation checkpoint

- ZeroTier source fix `54095fe4da2577dc0dc669e01bb4a9b81ee696ae`: exact XY-C1 run `48212107540` completed SUCCESS; Build, TRX verification and artifact upload all PASS. Artifact `XY-C1-firmware-54095fe4da2577dc0dc669e01bb4a9b81ee696ae`, ID `16241572843`, 12,977,028 bytes.
- The source commit's first host run `48212107384` exposed only a fixture escape error in the test; test-only correction `971f1bb29299cb84ac5cc177a0846ed5e6a4f3a1` passed the ZeroTier host regression `48212427927` (shell syntax, bounded lifecycle runtime, RC integration and WAN-up propagation). The source file was unchanged between the production and test-correction commits.
- Thus the ZeroTier scan/revalidation source has exact-host and XY-C1 L3 evidence; physical-router L4 remains unverified. This closes the Dec 8 roadmap pending item.
- Current main parent: `d640ee5dc281a8fe475534ba2faec6cb57d7eb35`.

---

## 2026-12-09 — XY-C1 firmware validation PASS for PID-file source

- Production-bearing source SHA `5ae9cbac38f8f8990dec2df4b67dfc117cca8004`, XY-C1 run `48328579276`: workflow/job completed SUCCESS; `Build XY-C1`, `Verify TRX output` and artifact upload all PASS on the same exact SHA.
- Published artifact `XY-C1-firmware-5ae9cbac38f8f8990dec2df4b67dfc117cca8004`, artifact ID `16298421687`, 12,984,674 bytes. The artifact is available through 2026-12-16.
- Together with host process lifecycle run `48330255651` on test/checker SHA `b26a486edbfdb71a3a46de62e247147a5c96e080`, this closes the host validation and XY-C1 L3 build slice for the PID-file authority recheck. Physical-router L4 remains unverified.
- Parent main: `d2b613ce87d2947ae4afa6381b5bd535a37d94cd`.

---

## 2026-12-09 — Validate PID-file notification and read-error gates

- Exact SHA `b26a486edbfdb71a3a46de62e247147a5c96e080`: process inventory and lifecycle fail-closed regression `48330255651`, job `148396699217`, completed PASS (146/146 steps). The service-lifecycle C build/runtime and the Python shared-library/RC integration contract both passed, including: PID-file replacement during stop validation, PID-file replacement during SIGHUP notification validation, post-validation PID-file EACCES propagation, zero-signal guarantees, and corrected read-count fixtures.
- Exact SHA process lifecycle inventory `48330255823`, job `148396470019`: PASS. This confirms the full tracked-source inventory completed with no missing candidates or read errors (10,677 tracked entries; 7,422 text files scanned).
- XY-C1 firmware Build/TRX/artifact for production-bearing PID-file source SHA `5ae9cbac38f8f8990dec2df4b67dfc117cca8004`, run `48328579276`, remains in its cross-build step; do not claim L3 until build, TRX validation and artifact upload each pass.
- Parent main: `b26a486edbfdb71a3a46de62e247147a5c96e080`.

---

## 2026-12-09 — Fail closed when the post-validation PID-file read fails

- Added a deterministic PID-file error injection after the selected process identity has been validated. The final authority re-read returns UNKNOWN/EACCES; stop must propagate EACCES and send neither TERM nor KILL.
- This complements the two replacement-during-validation tests (stop and SIGHUP notification) by exercising the fail-closed post-validation read-error path rather than only successful reads and generation mismatch.
- Added the new case to the source integration contract. Parent main: `e0dfe2cfdf68899d96dc19383f586a88507baf74`; exact-SHA process lifecycle sanitizer and contract Actions pending.

---

## 2026-12-09 — Cover PID-file replacement during notification validation

- Added a companion regression for `service_lifecycle_notify_targets()`: the second identity validation publishes a replacement PID-file generation while the selected original remains alive. The post-validation authority read must return UNKNOWN/EAGAIN and send zero SIGHUP notifications.
- The stop-path replacement-during-validation regression already passed on `c1a8bf04a986ef7615cfaacb30eb9fd65be969aa`; this adds explicit coverage for the notification path that shares the identity-validation helper but has a distinct signal operation.
- Added the regression marker to the process-lifecycle source contract. Parent main: `567436226c2d1088d12482442c05e131768893ea`; exact-SHA process lifecycle and sanitizer Actions pending.

---

## 2026-12-09 — Validate PID-file post-identity authority recheck

- Exact source/test SHA `c1a8bf04a986ef7615cfaacb30eb9fd65be969aa`: process inventory and lifecycle regression run `48328947107` completed PASS, including service lifecycle all-target preflight regression and UNKNOWN/identity-revalidation/zero-signal gates. The separate process lifecycle inventory run `48328947065` also completed PASS.
- This validates the post-`ops->validate()` PID-file authority check, the replacement-during-validation regression, and corrected PID-file read-count fixtures on the same exact SHA. All other dispatched host regression workflows for this SHA completed PASS, including 802.1x run `48328947235` and handoff documentation run `48328947357`.
- XY-C1 full build/TRX/artifact is still running on production-bearing SHA `5ae9cbac38f8f8990dec2df4b67dfc117cca8004` (run `48328579276`). Do not claim firmware L3 until all three build steps pass.
- Parent main: `c1a8bf04a986ef7615cfaacb30eb9fd65be969aa`.

---

## 2026-12-09 — Align PID-file race fixtures with the additional authority read

- Follow-up review of commit `5ae9cbac38f8f8990dec2df4b67dfc117cca8004` found fixture bookkeeping that had not been shifted for the two post-validation reads: the pre-signal identity-change fixture expected 8 reads instead of 6, and the old-exit replacement fixture still expected 6 instead of 8. Corrected both assertions to their actual control-flow positions.
- Updated the process integration checker to require three authority reads in `service_lifecycle_validate_identity()` (initial authority, absent-path recheck, post-identity-validation recheck) and to recognize the renamed `validation_state`.
- Parent main: `5ae9cbac38f8f8990dec2df4b67dfc117cca8004`. Exact-SHA process lifecycle workflow for the prior commit is pending; this correction awaits its own exact-SHA run.

---

## 2026-12-09 — Recheck PID-file authority after process identity validation

- Found a PID-file TOCTOU gap in `service_lifecycle_validate_identity()`: it verified that the authority file selected the captured PID/start-time, then validated that process, then returned the validation result without checking the authority path again. A replacement PID file published during `ops->validate()` could therefore leave the old daemon eligible for TERM/KILL/notification even though it was no longer the selected generation.
- For PID-file targets, the helper now re-reads the authority path after process validation. It preserves ABSENT only when both identity validation and the re-read say the captured process/path are absent; a still-running captured process with a missing PID file or any replacement generation is fail-closed as UNKNOWN/EAGAIN.
- Added a deterministic fake where the second identity validation publishes a replacement PID file while the old captured process remains alive. The post-validation read must block the first signal. Existing read-count race fixtures were adjusted for the two additional authority checks.
- Parent main: `dd4a958ca35145a6e73872041ca3172a7d6c9d01`. GNU89/ASan/UBSan lifecycle workflow and source integration contract await exact-SHA validation.
 
---

## 2026-12-09 — Align the 802.1x source checker with the generation guard

- Exact SHA `cb33577b8a0432e9b264efa610f92a643d2e6d6a`, workflow `48326646484`, job `148383477760`: GNU89/`-Werror` ASan/UBSan compile, the signal/reader/timeout fd-reuse executable and both RADIUS sanitizer regressions all passed. The final production source checker still searched for the old standalone `if (res <= 0)` guard and failed because production now has the combined `res <= 0 || reader-generation-changed` check.
- Updated the checker to require the combined guard after post-`pselect` signal dispatch. The new timeout/fd-reuse test therefore executed successfully on `cb33577b`; only the stale checker pattern blocked the workflow from PASS.
- Parent main: `cb33577b8a0432e9b264efa610f92a643d2e6d6a`. Exact-SHA full workflow rerun pending.

---

## 2026-12-09 — Discard stale readiness when timeout callbacks replace readers

- A remaining event-loop generation gap existed after signal and ordinary-reader callbacks were covered: an expired timeout callback runs after `pselect()` but before the old code captured `reader_generation`. If the timeout closed/replaced a registered descriptor, the stale `rfds` bit could be applied to its replacement.
- Capture the reader-registration generation immediately after post-`pselect` signal dispatch and before timeout callbacks. Skip the returned readiness set when a timeout callback changes reader registrations; retain the per-reader generation check for ordinary reader callbacks.
- Added a deterministic GNU89 fd-reuse regression where an expired timeout replaces the sole registered reader after the fake wait reports the old descriptor ready. The new reader must not be dispatched from that old readiness set.
- Exact SHA `e4c8a5ed5af54c8d540e38fb9d5cba967d04c78a`, run `48326118187`: signal/reader C runtime, RADIUS sanitizer builds and RADIUS tests passed; the final source checker failed its helper-body mock count because the marker matched the forward declaration. The assertion now counts the complete test source.
- Parent main: `e4c8a5ed5af54c8d540e38fb9d5cba967d04c78a`. Timeout-generation fix/regression await exact-SHA validation.

---

## 2026-12-09 — Correct the fd-reuse pselect test double

- Exact SHA `78725e1e2a1cb74a09abab24527bfc2545cb5d87` diagnostics showed the production reader epoch changed from 2 to 3 on unregister and 4 on replacement registration, and the second injected wait serviced the untouched reader. The test also invoked the replacement reader because its pselect mock only OR-ed the second ready fd into the incoming fd_set; it did not clear the old descriptor's bit as real pselect does.
- Corrected every injected pselect ready-set branch to call `FD_ZERO(readfds)` before setting the returned-ready descriptors. Removed temporary probes and strengthened the production/source contract checker to keep the mock's ready-set replacement semantics explicit.
- Exact-SHA 802.1x workflow `48325607725`, job `148379735788`: GNU89/`-Werror` ASan/UBSan compilation passed; runtime log showed generation 2 → 3 → 4 and then both the surviving and replacement readers ran because the mock retained the old readiness bit. This was a test-fixture defect, not evidence of a production epoch-check failure.
- Parent main: `78725e1e2a1cb74a09abab24527bfc2545cb5d87`. Corrected test/checker awaits exact-SHA rerun.

---

## 2026-12-09 — Instrument reader-generation mismatch in fd-reuse regression

- Exact SHA `73a2c541d3bba328ca274b2495b94a570bcf0598`: the reader-epoch source compiled with GNU89/`-Werror`, but the runtime regression dispatched the replacement reader. The first harness-only adjustment did not resolve it.
- Added temporary stderr probes to record generation/count across the self-replacing callback, the two injected pselect stages and dispatch of either reader. These will be removed after the event-loop control-flow defect is isolated.
- Exact run `48324779173`, job `148376766079`, failed at `replacement_reader_calls == 0`; compile passed, sanitizer executable failed. RADIUS and source-contract checks were skipped by fail-fast.
- Parent main: `73a2c541d3bba328ca274b2495b94a570bcf0598`. Diagnostics pending exact-SHA run.

---

## 2026-12-09 — Make reader-generation fd-reuse regression terminate on the surviving reader

- Exact SHA `e7df02eb9b40aa4252d8b3569bd87b70cd2e062b`: production eloop compiled with GNU89/`-Wall -Wextra -Werror` and ASan/UBSan, but the test executable failed its final synthetic-pselect-stage assertion. The intended stale-readiness guard had already restarted the loop and serviced the untouched reader; the harness then relied on a third artificial pselect turn to terminate.
- Simplified the harness so the untouched reader terminates the loop when serviced on the second injected wait. The assertion now requires exactly two injected waits. This keeps the regression focused on the behavior under test: the replacement descriptor must not consume the old readiness bit, while the unaffected reader is still serviced.
- The exact-SHA 802.1x workflow `48323942951`, job `148373757773`, passed GNU89 compile and failed only at the test assertion `reader_pselect_injection_state == 4`; the RADIUS and source-contract steps were skipped due to fail-fast.
- Parent main: `e7df02eb9b40aa4252d8b3569bd87b70cd2e062b`. Corrected regression awaits exact-SHA rerun.

---

## 2026-12-09 — Invalidate readiness when a reader callback replaces a socket

- Extended the 802.1x fd-generation fix to ordinary reader callbacks, not only signal-driven reloads. A callback can unregister and close its own RADIUS socket, open a replacement that reuses the same integer fd, and append the replacement reader while the loop is still walking the previous `pselect()` result. Without an epoch check, the shifted reader array can apply an old readiness bit to that new socket.
- Added a monotonically incremented reader-registration generation. After each reader callback, `eloop_run()` compares the generation and discards the remainder of the current readiness set if registrations changed; the next `pselect()` rebuilds from the live reader array.
- Added a deterministic regression with two ready descriptors: the first callback replaces its own fd with a new pipe at the same number, while the second descriptor remains ready. The replacement callback must not run from the old readiness set, and the untouched reader must be serviced by the next wait.
- Parent main: `62486fde03942735c74de6389b8cab9758690973`. Exact-SHA 802.1x workflow pending.

---

## 2026-12-09 — Update DHCP cleanup source contract for rollback-aware teardown

- The rollback-aware production cleanup implementation added in `bbbe06bc1d9d8dfa50f92287039fa27fdf262d24` compiled and its DHCP route ownership C regression completed successfully in WAN route run `48322191005`, but the Python integration contract failed on an obsolete assertion requiring the legacy `dhcp_route_ownership_cleanup()` wrapper to be called from `net_wan.c`.
- Updated the contract to require the production `cleanup_ex` entry point, inspect its implementation rather than the compatibility wrapper, and assert the split successful-delete versus already-absent handling.
- This correction is source-contract-only; the new exact-SHA workflow must re-run the DHCP route C regression and Python contract before PASS is claimed.

---

## 2026-12-09 — Discard stale RADIUS socket readiness after signal-driven reload

- Found a descriptor-generation race in the 802.1x event loop. `eloop_run()` builds `rfds`, enters `pselect()`, then dispatches pending signal callbacks before walking the returned readiness set. The registered `SIGUSR1`/`SIGHUP` handler reloads RADIUS state through `Radius_client_clear()` and `Radius_client_init()`, which unregisters/closes sockets and registers replacements. The OS can reuse the old descriptor number; the old `rfds` bit can then incorrectly dispatch the replacement socket even though it was never part of the completed wait generation.
- Pending-signal dispatch now returns the number of callbacks run. If any callback ran after `pselect()`, the event loop discards that readiness snapshot and restarts with the updated reader set. Timeouts remain queued and are rechecked on the next iteration.
- Added a deterministic GNU89 regression seam: the test makes `pselect` return an old descriptor as ready while delivering `SIGUSR1`; the signal callback closes it and registers a new pipe read end at the same descriptor number. The replacement reader must not be called from the stale readiness bit. The test compiles the actual production `eloop.c` in the test translation unit, under the existing ASan/UBSan workflow.
- Parent main: `bbbe06bc1d9d8dfa50f92287039fa27fdf262d24`. Exact-SHA 802.1x event-loop/RADIUS Actions pending.

---

## 2026-12-09 — Recheck PID-file authority after the captured service generation exits

- Found a remaining stop-wait race: the PID file could be absent on the first authority read, the captured process could then validate as exited, and a replacement daemon could publish a new PID file before the validator returned ABSENT. That allowed stop to report success without observing the replacement.
- The validator now re-reads the PID-file authority after confirming the captured identity is absent. A still-absent path remains STOPPED; a replacement generation returns UNKNOWN/EAGAIN; unreadable or invalid state remains fail-closed.
- Added a deterministic regression that publishes a replacement on the second authority read, plus an integration source-contract assertion requiring both reads to bracket process identity validation.
- Parent main: `6f6ced9dca93b61ba0a7ef2f94b78330a24f392f`. Exact-SHA Process lifecycle Actions pending.

---

## 2026-12-09 — Point DHCP route durability checks at the save implementation

- Exact SHA `8e1b1dedb0c978247a89f8a54080ed5069730712`: the DHCP route ownership C regression compiled under GNU89 with `-Wall -Wextra -Werror` and completed the ASan/UBSan executable successfully. Its subsequent Python source-contract failed because the older checker extracted the compatibility wrapper `dhcp_route_ownership_save()` instead of the new implementation `dhcp_route_ownership_save_ex()`, so durability-order assertions were applied to the wrapper.
- Corrected the source contract to inspect the full publication-aware save implementation. This is a checker-only correction; the production behavior and regression remain unchanged.
- Parent main: `8e1b1dedb0c978247a89f8a54080ed5069730712`. Exact-SHA WAN route workflow pending.

---

## 2026-12-09 — Keep DHCP routes consistent with a manifest published before directory-fsync failure

- Found a rollback mismatch in `dhcp_route_ownership_add_ex()`: `dhcp_route_ownership_save()` can successfully rename the complete manifest, then report an error because the parent-directory fsync failed. The add path treated every save error as pre-publication and deleted the new kernel route, leaving its owner record visible in the manifest. A later route with the same tuple could then be removed by stale ownership cleanup.
- Added a publication-aware save helper. The route is rolled back only when manifest publication did not happen; post-rename durability errors still return to the caller but keep the route paired with its visible ownership record. Shared-route rules are unchanged.
- Added a regression injecting directory-fsync failure after rename, verifying the route is not deleted and the manifest contains the entry, then clearing the fault and verifying later owner cleanup deletes exactly once. The Python source contract guards publication/rollback ordering.
- Parent main: `5550a81ccea4f2a2dbf82ed0166358c37506a044`. Exact-SHA WAN route regression pending.

---

## 2026-12-09 — Fail closed when a replacement PID file appears after the old daemon exits

- Found a race in the service-stop wait path: the first post-TERM PID-file scan could observe ENOENT, then a replacement daemon could publish a new PID file before the captured identity was revalidated. The validator saw that the original process had exited and returned ABSENT, allowing the wait loop to report STOPPED while the replacement was live.
- A PID-file generation mismatch now returns UNKNOWN/EAGAIN even when the captured generation has exited. Added a regression that removes the PID file on TERM, exits the old generation, republishes a different live generation during the next identity check, and asserts that stop sends no KILL and cannot authorize follow-up.
- Added production source-contract assertions for the unconditional mismatch failure.
- Parent main: `7a8bc80a786223cccea6332c93ed68b3fc216f2c`. Exact-SHA CI pending.

---

## 2026-12-09 — Do not treat a vanished service PID file as process exit

- Found a fail-open stop-wait edge case in `service_lifecycle_probe_targets()`: after TERM, if a service removed its PID file before its process actually exited, the scan returned ABSENT with an empty snapshot. The wait loop then reported STOPPED without validating the process identity captured at transaction start, potentially authorizing a restart while the old daemon was still alive.
- The probe now revalidates every captured identity whenever the current scan is ABSENT. A truly exited identity is accepted; a still-running PID-file identity is returned as UNKNOWN/EAGAIN; an uncertain check remains fail-closed. The same fallback also prevents process-name scans from declaring success while a captured generation still validates as running.
- Added a regression that unlinks the PID file on TERM while keeping the exact process generation alive; stop must return UNKNOWN/EAGAIN and must not send KILL or authorize follow-up. The existing never-present PID-file test remains intact.
- Parent main: `0cb5c17eced7717c078cc68a3ea5ebbe43e045d9`. Exact-SHA regression pending.

---

## 2026-12-09 — Prevent PPPD PID-file reads from resetting the EINTR budget

- The new bounded read helper was still bypassable: `read_process_start_time()` caught its final `EINTR` and continued the enclosing read loop, resetting the helper's retry counter on each pass. A persistently interrupted `/proc/<pid>/stat` read could therefore loop forever. Removed that outer retry; exhausted `EINTR` now closes the descriptor and returns the original error.
- Added a source-contract assertion preventing the outer retry from returning. The previous exact-SHA PPPD run `48314745681` on `8c7b2cfcbe16d1282f349812063e63e42d4ea601` passed its GNU89 build, ASan/UBSan policy executable and original production checker after the include-path repair; this follow-up tightens production behavior and requires a fresh exact-SHA run.
- Parent main: `8c7b2cfcbe16d1282f349812063e63e42d4ea601`.

---

## 2026-12-09 — Prevent duplicate cron jobs across crontab reloads

- The existing `delete_cronfile()` comment documented that editing an unrelated entry while a long-running job remained unchanged could start a second copy of that same job. Retired snapshots already preserve the running line; the scheduler previously ignored those snapshots when deciding whether a replacement line could start.
- Added cross-snapshot identity matching for the same user, command, effective shell and all five parsed schedule fields. A replacement is held dormant while an identical retired job/sendmail child is still tracked; changed commands, shells or schedules remain eligible. This preserves intentional duplicate lines inside one current crontab.
- Added GNU89 ASan/UBSan policy coverage for active/deleted state, child PID, user, command, shell and schedule mismatches, plus production source contracts. Exact-SHA CI pending.
- Parent main: `b37326d7a7f563a8a2d76518749c1cdc21061a28`.

---

## 2026-12-09 — Correct the killall5 parser contract for a wrapped call

- Exact-SHA run `48312517902` compiled and passed every GNU89 ASan/UBSan executable, including the expanded `killall5_scan_policy` cases, but failed in `check_busybox_pidlist_scan.py`: a source-contract substring expected the wrapped `killall5_omit_pid_is_valid()` call to keep its first argument on the same line. The C source is correct; this is a formatting-sensitive checker failure.
- Made the source contract validate the helper call and its arguments independently, retaining the full-token and positive-PID conditions.
- Parent main: `8687d0b51972ccb6100e4b5aae6b35adc2b1c648`; exact-SHA rerun pending.

---

## 2026-12-09 — Reject partial or non-positive killall5 omit-PID arguments

- `parse_killall5_omit_args()` called `bb_strtoi(arg, NULL, 10)`, so `-o123junk` was accepted as PID 123 because the conversion never checked the unconsumed suffix. It also accepted zero and negative values even though an omit entry must identify a real positive process.
- Switched to end-pointer parsing and reject conversion errors, trailing bytes, empty conversions and non-positive values before staging the omit list. Added GNU89 policy tests for exact token, suffix, zero, negative and overflow outcomes, and strengthened the production source contract.
- Parent main: `dc62b3e8068d5491909587d5c991dae656f68800`. Crond retired-snapshot cleanup regression `48311939854` PASS; its 7-step job and GNU89 ASan/UBSan crond child policy test passed. XY-C1 `48311939988` still building at last poll; other concurrent Actions for `dc62b3e8068d5491909587d5c991dae656f68800` were in progress.
 
---

## 2026-12-09 — Reclaim removed crontab snapshots after their last child exits

- BusyBox `crond` retained deleted `CronFile` snapshots after their final job/sendmail child exited; an existing FIXME in `check_completions()` documented this unbounded leak across crontab reloads. The reload path also freed only `cl_cmd`, leaking owned `cl_shell` and optional `cl_mailto` strings.
- Added shared line/file destructors and pointer-to-pointer list removal once all tracked children are finished. UNKNOWN wait states still retain the snapshot, preventing premature frees. Regression and source-contract coverage check the reclaim matrix, all owned fields and unlink-before-free ordering.
- Exact-SHA crond and XY-C1 checks pending.
- Parent main: `c483576c565bab567b728f3277f21094f2cfddd1`.

---

## 2026-12-09 — Preserve killall self-match across PID-exit races

- `killall_by_name()` already treats a self-only match as success because it deliberately excludes signaling itself. If external candidates were also seen but all vanished/reused before the preflight loop, the empty post-preflight branch incorrectly returned failure; the final signal loop did the same when all remaining external candidates exited before `kill(2)`.
- Centralized the result policy: any successful signal or the deliberate self-match means success when no hard errors occurred; real signal/identity errors retain their error count. Applied it to both no-candidate gates and the final result. Added GNU89 regression cases for self-match-only, no match, successful signal, and errors.
- Parent main: `61a61278ba5e73a2a8da158dafedb240ba283b21`. Exact-SHA BusyBox sanitizer/source-contract validation pending.
- At parent `61a61278ba5e73a2a8da158dafedb240ba283b21`, MiniUPnP config/text checks and the process lifecycle inventory passed. XY-C1 Build was in progress at last poll following the lease replay declaration repair; no firmware L3 claim until Build, TRX and artifact all pass on one SHA.

---

## 2026-12-09 — Restore the lease replay function declaration

- Exact-SHA XY-C1 run `48307879783` on `338ab33e1681516205d86d273a2697c1a7ce34c6` failed during the firmware compile. The staged-replay implementation had inherited a leading `/*` before `int reload_from_lease_file()`; the new inner explanatory comment closed that outer comment, leaving the tail of the function parsed at file scope. Removed the stale comment opener so the replay implementation is an actual function again, and strengthened the source checker to reject a commented-out declaration. On the same SHA, NVRAM transaction-boundary audit `48307879882` and MiniUPnP atomic config-stability regression `48307879910` passed.
- Parent main: `338ab33e1681516205d86d273a2697c1a7ce34c6`. Exact-SHA firmware/build and replay regression rerun pending.

---

## 2026-12-09 — Sync the current staged lease inode before publish

- A further review found replay-time remove/replace can atomically rename a new inode over the staging pathname while the retained descriptor still points to the old, now-unlinked inode. The publisher previously fsynced that stale descriptor. It now closes the retained descriptor, opens the current `staging_path`, fsyncs and closes that inode, then renames it over the persistent file. Added a regression simulating pathname replacement while the original descriptor remains open.
- Exact-SHA ASan/UBSan and replay source-contract validation pending.
- Parent main: `9069a6326f69a889f2e0aed3d8221b7dcb36c8bd`.

---

## 2026-12-09 — Match wrapped Tomato description guard exactly

- Exact SHA `826f57ba2823b673ecf2aed9983982d185652fb1`: config-stability (including lease staging/remove/replace tests and source checker) passed; bounded text-input C GNU89 ASan/UBSan regression passed. Its Python source-contract then failed at the Tomato save description guard because whitespace normalization retains one space immediately after the call's opening parenthesis. Updated the guard's normalized spelling; the prior double-escaped NUL test literal is now matched correctly. Exact-SHA rerun pending.
- Parent main: `826f57ba2823b673ecf2aed9983982d185652fb1`.

---

## 2026-12-09 — Normalize lease and Tomato source contracts

- Exact SHA `38db3bdc277d2496818c58dd6d8d4bf7e9c249de`: GNU89 ASan/UBSan C tests passed for both the lease-file policy and bounded text-input policy. The lease cleanup checker still expected a single-line path expression although the wrapper is deliberately wrapped across lines; its function body is now normalized and expects that call correctly. The text checker similarly compared a multiline Tomato description guard without whitespace normalization and expected a double-quoted NUL string instead of the C character literal. Corrected both source contracts without changing production behavior.
- Exact-SHA rerun pending.
- Parent main: `ad8dd5a571626b50cc6cecf934a7d67d42504e6b`.

---

## 2026-12-09 — Reject embedded NUL in atomic lease rewrites

- `miniupnpd_lease_file_rewrite()` used `fgets()` plus `strlen()`, so an embedded NUL truncated a non-target record and silently discarded its suffix when another lease key was rewritten. Replaced it with bounded byte-wise physical-record reading; NUL, overlong and stream I/O errors abort the temporary rewrite so the original lease snapshot remains intact.
- Added GNU89 ASan/UBSan coverage proving a NUL-corrupted non-target row is rejected rather than shortened, and a source contract for byte-wise framing and error handling. Exact-SHA Actions pending.
- Parent main: `38db3bdc277d2496818c58dd6d8d4bf7e9c249de`.

---

## 2026-12-09 — Repair lease staging source checker and text regression build

- Exact SHA `bd15f89107e44bdc906f3a510d392bf0cf83b743` exposed two test infrastructure failures. The config-stability lease checker compared a line-wrapped active-path call as a single-line literal and retained an obsolete pre-staging `lease_file_rewrite_entry(eport, ...)` assertion; normalized the extracted functions and removed duplicate/stale assertions. The independent text-policy compile also found an unused `description_length` local in the Tomato parser and two accidentally double-escaped NUL character constants (`'\\0'`) in C tests; removed the unused local and restored proper `'\0'` constants.
- The new C lease-policy test itself passed under GNU89 ASan/UBSan on `bd15f891...`. Exact-SHA rerun for both previously failing workflows pending.
- Parent main: `0421570578f2b6c9c73d6b6a940ad3a516c40501`.

---

## 2026-12-09 — Cover CR and LF description injection independently

- Corrected the serialization regression inputs so one test exercises an embedded LF and the other an embedded CR. Both are rejected by the legacy record-format guard; previously the second fixture had inherited the LF spelling during test-string normalization.
- Parent main: `bd15f89107e44bdc906f3a510d392bf0cf83b743`. Exact-SHA sanitizer validation pending.

---

## 2026-12-09 — Keep replay-time lease removals and replacements staged

- Follow-up audit found a second mutation path bypassing the staged-replay override: `lease_file_add()` appended to the staging file, but rollback via `lease_file_remove()` and existing-rule overwrite via `lease_file_replace()` still atomically rewrote the original `lease_file`. A failed firewall install during replay could therefore mutate the source snapshot while it was being read. Append, remove and replace now resolve one effective path (staging during replay, persistent file otherwise); the atomic rewrite helper accepts that path explicitly. Also removed unused parser locals from the append helper.
- Added GNU89 unit coverage for effective-path selection and source-contract checks for remove/replace routing. Exact-SHA Actions pending.
- Parent main: `920ca51088561ff90c06933e65c3bd8e46e2ec57`.

---

## 2026-12-09 — Prevent Tomato lease-file description injection and preserve empty descriptions

- The legacy Tomato snapshot format wraps descriptions in `[...]` and has no escaping. A remotely supplied mapping description containing `]` could terminate the field early; embedded CR/LF could inject additional physical lease records that `tomato_load()` later replays. Tomato save now refuses to publish a snapshot when a bounded description buffer is unterminated or contains `]`, CR or LF. The previous snapshot remains intact because the writer already uses a temporary file and publish-on-complete semantics.
- The strict parser now accepts an empty description (`[]`), preserving valid optional-description mappings. Added tests for empty/ordinary descriptions, bracket and line-terminator rejection, and an unterminated fixed-size buffer.
- Parent main: `87e1a7e0dec215e54a5ea2838f6015bd5d6acf50`. Exact-SHA GNU89 ASan/UBSan and source-contract validation pending.

---

## 2026-12-09 — Include string declarations in Tomato parser host tests

- Added the standard string header explicitly to the standalone lease-policy test because the Tomato record regression uses `strcpy`, `strlen`, and `strcmp`. This keeps the GNU89 test independent of incidental transitive includes from policy headers.
- Parent main: `9678eaaa3c36f6e476b6346cbecd758c884f142e`. Exact-SHA sanitizer validation pending.

---

## 2026-12-09 — Repair text-policy checker after staged lease replay

- Exact SHA `3c75b0b59ae6aaaaff41e8b00c29eb6b611ecdb2`: the expanded lease-file policy ASan/UBSan regression passed, the lease replay staged-publication source contract passed, and the complete MiniUPnP config-stability regression passed. The separate text-input policy job failed in its Python checker (not in C tests): it still required the removed pre-replay `unlink(lease_file)` and referenced `test` instead of the loaded `TEST` source variable. Updated both stale guards to require a staged snapshot and preserve the original path. Exact-SHA rerun pending.
- Parent main: `ee1fc31ac0dffc5aac58eee209cec40ec4cf9375`.

---

## 2026-12-09 — Preserve lease snapshot across replay I/O failures

- Defect: `reload_from_lease_file()` unlinked the only persisted lease snapshot before reading it. A later bounded-reader I/O error, failed re-append, or close failure returned early with the source file already gone. Replay now writes recoverable duplicate mappings into a same-directory staging file, keeps the original path intact throughout parsing, and atomically renames the staged snapshot only after EOF, successful input close, and fsync. Failed reads/appends/publish discard the staging file and preserve the original.
- Added GNU89 ASan/UBSan tests for stage abort preserving the prior file, successful replacement, rename failure cleanup, and invalid path bounds; updated the lease-replay source contract. Exact-SHA validation pending.
- Parent main: `04b5bd90079948bf8587ec701afbe6bab0f80054`.

---

## 2026-12-09 — Align Tomato parser contract with bounded reader

- The exact-SHA MiniUPnP text-policy run compiled and passed the GNU89 ASan/UBSan executable, then failed because the source checker still expected the previous `fgets()` loop and `%7s` `sscanf()` format. Updated clock-preflight ordering to require the bounded physical-line reader and removed both stale Tomato-load scanf assertions; a separate scanf assertion for the unrelated Tomato delete action remains intact.
- Parent main: `5cb5813502e0aa26f13db1ff33607e95279fb1e3`. Failed run `48304886183`, job `148306539155`; corrected exact-SHA source-policy rerun pending.

---

## 2026-12-09 — Parse Tomato lease records without scanf overflow or line fragments

- `tomato_load()` still used `%hu` and `%u` `sscanf` conversions on a persistent file. C scanf numeric conversion has undefined behavior when the converted result cannot be represented by the destination object; a malformed oversized port/timestamp could therefore trigger undefined behavior before the existing five-field count check. Its `fgets()` loop also treated an overlong physical record as multiple fragments.
- Replaced the scanf path with a bounded physical-line reader and an exact decimal parser for 16-bit ports and 32-bit expiry timestamps. It rejects overlong/NUL-containing lines, signs, numeric overflow, malformed brackets and trailing junk, while preserving UDP-Lite protocol names and in-buffer description lifetime. Read errors stop replay; malformed rows are skipped without changing the following record.
- Added GNU89 regression coverage for valid rows, port overflow, internal-port overflow, timestamp overflow, missing brackets, trailing tokens and undersized protocol buffers. The source contract now requires bounded line reads and the strict parser.
- Parent main: `74cbe14cbbdde4bec62ba85f0755df2dfc37f61c`. Exact-SHA GNU89 ASan/UBSan/source-contract and XY-C1 validation pending.

---

## 2026-12-09 — Confirm exact-SHA MiniUPnP output-safety regression

- Final MiniUPnP network/lease text-policy run `48303694881` on exact main SHA `5eeb7c9620662255fd6dbda586c9d4eacf43cf30` passed GNU89 compilation with `-Wall -Wextra -Werror`, ASan/UBSan runtime, and the production source-contract checker. The checker-only failures on earlier SHAs (stale Tomato `%3s` assertion, then `mapping_count` NameError) are fixed; they were not C sanitizer failures.
- On the same SHA, AI handoff `48303694680`, HTTPD `48303694748`, SSDP M-SEARCH `48303694666`, UDP framing `48303694687`, NFQUEUE SSDP `48303694756`, select bounds `48303694817`, options parser `48303695082`, and 802.1x `48303694825` all completed PASS.
- XY-C1 firmware run `48303670690` and NVRAM audit run `48303670730` remain in progress on production-bearing parent `c5e0ead94f0bc9a0ef002e579c063fb90d3e9fb4`; the last observed XY step was Build XY-C1, with TRX verification/artifact upload pending. No L3/L4 claim.
- Parent main before this checkpoint update: `5eeb7c9620662255fd6dbda586c9d4eacf43cf30`.

---

## 2026-12-09 — Fix mapping-count checker variable reference

- The exact-SHA sanitizer build and runtime passed, but the source-contract step stopped before evaluating the new mapping-count assertions: they referenced mapping_count while the extracted function variable is named number_of_entries. Corrected both assertions to use the existing extraction; production code is unchanged.
- Parent main: c5e0ead94f0bc9a0ef002e579c063fb90d3e9fb4. Exact-SHA source-contract rerun pending.

---

## 2026-12-09 — Declare the bounded lease-replay parser state

- The `XY-C1` cross-build stopped in `upnpredirect.c` because the bounded lease-file replay refactor referenced `line_status`, `line_length`, three numeric-field pointers/lengths, and `numeric_value` without local declarations. Added all missing C89-compatible locals and extended the text-policy source contract to require them. This is a compile-time repair; the earlier firmware run did not reach the build's later target stages.
- Parent main: `6352f275570dcfe4103aa9e86244f52c0ee9eed3`. The failed cross-build was run `48302282107`; corrected exact-SHA text-policy and XY-C1 validation pending.

---

## 2026-12-09 — Propagate mapping-count lookup failures

- The indexed-entry API now returns distinct clock and output-buffer errors, but the PortMappingNumberOfEntries helper treated any nonzero lookup result as ordinary end-of-list and silently returned a partial count. It now propagates those error codes; QueryStateVariable maps a failed/incomplete count to SOAP ActionFailed rather than publishing a misleading value. The indexed SOAP handler also maps an output-buffer error to ActionFailed.
- Parent main: c811875b9e129cd8a77f540c45e6f75ca20ca344. Exact-SHA source-policy rerun pending.

---

## 2026-12-09 — Align Tomato protocol-width source contract

- The exact-SHA GNU89 compile and ASan/UBSan runtime passed for the bounded protocol-name regression. The MiniUPnP source-contract step then failed because its pre-existing Tomato-load assertion still expected the old three-character %3s parser width after production code was widened to %7s. The following commit also closed the remaining mapping-count caller; the current checker now asserts the production width consistently.
- Parent main: f26fc24124a2ba7d76ebcfa3467a0edd28a25e33. Exact-SHA sanitizer/source-contract rerun pending.

---

## 2026-12-09 — Update the remaining indexed lookup caller for bounded protocol output

- The capacity-aware `upnp_get_redirection_infos_by_index()` change updated SOAP and Tomato consumers, but `upnp_get_portmapping_number_of_entries()` still used the old argument list and a four-byte protocol buffer. That left a compile-time API mismatch and a too-small buffer for UDP-Lite. Updated the final in-tree caller to pass `sizeof(protocol)` and use the shared eight-byte protocol-name capacity; added a caller-contract assertion.
- Parent main: `1846e57499ad4a5cab865b5407ee5c193b45b1ad`. Exact-SHA MiniUPnP source-policy and firmware validation pending.

---

## 2026-12-09 — Bound indexed UPnP protocol-name output

- \`upnp_get_redirection_infos_by_index()\` emitted the eight-byte \`UDPLITE\` name without a destination capacity. Tomato save/delete callers supplied \`char proto[4]\`, overwriting adjacent stack data; Tomato reload/delete parsing also limited tokens to three bytes, so saved UDP-Lite mappings could be truncated to UDP. Added a capacity-aware protocol-copy policy, a GNU89 regression for TCP/UDP/UDP-Lite and undersized buffers, and explicit capacities at SOAP/Tomato call sites. Tomato persistence now retains the full seven-character protocol name.
- Parent main: \`e50632227f0ff2fc9493639e6e17ef4d246f790e\`. Exact-SHA Actions pending at commit creation.

---

## 2026-12-09 — Reject incomplete Tomato lease records

- `tomato_load()` accepted `sscanf()` results with only four conversions even though the format contains five non-suppressed fields. A truncated or malformed line could therefore pass the guard and read `timestamp` without it having been assigned, creating an arbitrary/indefinite lease or undefined behavior. The parser now initializes `timestamp` for each row and processes a row only when all five conversions succeeded.
- Added a shared conversion-count predicate, GNU89 boundary tests for incomplete/exact/extra conversion counts, and source-contract checks for initialization and strict completeness gating.
- Parent main: `c3f9e84597691d07024a38e5951e0f329886b0ed`. Exact-SHA text-policy sanitizer/source-contract validation pending.

---

## 2026-12-09 — Prevent subscriber deletion on a failed clock read

- The event loop removed expired subscriptions using a raw `curtime > sub->timeout` comparison. If `time()` returned `(time_t)-1` on an unsigned `time_t` target, the failure sentinel could compare as a very large timestamp and delete every idle subscription. Moved the expiry decision into a checked policy helper that rejects the clock failure sentinel and negative values before comparing deadlines; active notifications and unexpired subscriptions retain their state.
- Added GNU89 boundary coverage for `-1`, other negative values, infinite deadlines, not-yet-expired deadlines and the first expired second. The existing event subscriber regression now verifies cleanup uses the helper instead of a raw comparison.
- Parent main: `688c7dc4161dde1f5115d0676f0f6dac476277aa`. Exact-SHA event sanitizer/source-contract validation pending.

---

## 2026-12-09 — Fix event clock helper declaration order

- The first exact-SHA `miniupnpd event subscription resource stability` build failed at the GNU89 compile step: `miniupnpd_event_timeout_deadline_for_limit()` called `miniupnpd_event_time_is_valid()` before its static inline definition, so `-Werror=implicit-function-declaration` rejected the header. Moved the helper above its first use and added a source-order assertion to prevent the regression.
- Parent main: `a0957edc56499f106ac6f201b6c343ce9ec4195f`. The prior run failed before executing ASan/UBSan or the Python source contract; rerun pending on the corrected commit.

---

## 2026-12-09 — Validate strict subscription renewal against one clock snapshot

- `upnpevents_renewSubscription()` computed the new deadline from one `time(NULL)` result, then under `UPNP_STRICT` called `time(NULL)` a second time to decide whether the existing SID had already expired. If that second read failed (`(time_t)-1`), the signed comparison was false and an expired subscription could be renewed. Strict renewal now reads the clock once, rejects an invalid sentinel, uses that same validated value for the old deadline check and the new deadline calculation, and does not renew on clock failure.
- Added a shared wall-clock validity predicate to the event timeout policy and GNU89 boundary coverage for zero, positive, negative, and `time_t` failure-sentinel values. The existing source-contract workflow now checks that strict renewal uses one validated snapshot and contains no second raw clock call.
- Parent main: `0c90fa7ddd6e7f044ae5bca7b2fdced0de11e629`. Exact-SHA event subscription sanitizer/source-contract validation pending.

---

## 2026-12-09 — Watch the public mapping lookup contract header

- The clock-error lookup result is now a public `upnpredirect.h` contract consumed by the daemon and SOAP handlers. Added that header to the MiniUPnP text-policy workflow's identical push/PR path filters and its watched-path assertion so a future API-result change cannot bypass the regression.
- Parent main: `56f483d6e7eccf007d12d1abe1234d0a43cd196a`. Exact-SHA source-policy validation pending.

---

## 2026-12-09 — Align Tomato source contract with named lookup error

- The source checker retained one earlier assertion for the by-index getter's temporary literal `-2` after the API was promoted to `UPNP_REDIRECTION_INFO_CLOCK_ERROR`. The production getter and Tomato consumer already used the named constant; updated the stale assertion to the current contract.
- Parent main: `31bcc437ca9540ed1b78a64e68706e3a66989ea8`. Exact-SHA source-policy validation pending. The preceding exact-SHA checker run failed only on this stale assertion after the preceding commit's quote-literal syntax error had been corrected.

---

## 2026-12-09 — Correct IGD error-contract checker literals

- The new SOAP assertions needed Python single-quoted literals around the embedded `ActionFailed` string; escaped double quotes were emitted with an extra backslash and made the checker syntactically invalid. Also updated Tomato's source assertion from the earlier numeric `-2` to the public `UPNP_REDIRECTION_INFO_CLOCK_ERROR` constant.
- Parent main: `b6e322a8b06ede892aeaa6b374dfb448defcda4e`. Exact-SHA source-policy rerun pending.

---

## 2026-12-09 — Propagate lease-clock errors through IGD mapping queries

- Finite port-mapping queries now return a named `UPNP_REDIRECTION_INFO_CLOCK_ERROR` result distinct from a missing mapping or out-of-range index. SOAP specific/generic lookups translate clock failures to ActionFailed rather than 714/713; range listing aborts with cleanup instead of emitting a partial listing. Tomato persistence uses the named result to reject a partial snapshot.
- Parent main: `b4f4aa600160fb9a6ffb5cac59bb71f4b7abd4be`. Exact-SHA source-policy and firmware validation pending.

---

## 2026-12-09 — Preserve Tomato snapshot line framing

- Corrected the Tomato persistence rewrite's C string escape so each saved mapping is terminated by an actual newline (not the two literal characters `\\n`), and normalized the nested clock-guard indentation in `tomato_load()`. The checked expiry and publish-on-complete behavior is unchanged.
- Parent main: `d704e784ba79a4c7165e8d8232f6fa7ebc27c0c7`. Exact-SHA checks pending.

---

## 2026-12-09 — Make Tomato lease persistence fail closed on clock errors

- Tomato's save path reconstructed absolute mapping expiry with unchecked `time(NULL) + leaseduration`; a failed/overflowing clock could overwrite its persisted mapping file with invalid timestamps. It now uses the shared checked expiry helper and publishes the temporary file only after all writes and close succeed.
- The by-index mapping query now returns a distinct `-2` for clock conversion errors, allowing Tomato save to discard rather than rename a partial snapshot. Tomato load validates the clock into the backend's unsigned epoch domain before replaying any stored mapping; a failure skips replay and leaves the data file intact.
- Parent main: `47e7c44cf9574e2611c0bc3c898873c6c1b4491a`. Exact-SHA source-policy and firmware validation pending.

---

## 2026-12-09 — Keep pinhole timestamp local scoped to supported firewall builds

- Scoped the new-pinholes expiry local to the `USE_PF`/`USE_NETFILTER` build condition. This avoids an unused-local warning in configurations where IGD pinhole support is compiled without either firewall backend; the checked timestamp is only referenced in those backend branches.
- Parent main: `05f2908a5c3812b85a6e08e98c3e22deadee7534`. Exact-SHA firmware validation pending.

---

## 2026-12-09 — Fix IPv6 pinhole lease renewal and clock handling

- `upnp_add_inboundpinhole()` calculated an absolute expiry, then passed that absolute timestamp to `upnp_update_inboundpinhole()`, which treated it as a duration and added the current time a second time. Existing pinholes could therefore receive wrapped or far-future expiry values. Renewal now passes the original `leasetime`; only new pinholes calculate a checked timestamp before insertion.
- Pinhole add/update now fail closed on clock errors and 32-bit expiry overflow, while pinhole info returns an internal error instead of reporting a finite lease as zero/permanent when the clock fails. Added the checked remaining-now helper, GNU89 no-clock sentinel tests, and source/workflow contracts.
- Parent main: `5b812b245d74e7f3dba299c8d7815621610b6277`. Exact-SHA Actions validation pending.

---

## 2026-12-09 — Validate lease expiry before NAT-PMP and PCP mapping replacement

- NAT-PMP and PCP MAP/PEER still computed expiry with unchecked `time(NULL) + lifetime`. A clock error or a value outside the unsigned 32-bit backend timestamp range could install an invalid expiry; NAT-PMP could also delete an existing same-client mapping before calculating the replacement timestamp. Added a checked `miniupnpd_lease_expiry_now()` entry point and require it before NAT-PMP's replacement loop and before either PCP NAT mapping path can add peer/redirect rules.
- Removed NAT-PMP's dead alternate timestamp calculation; added a GNU89 regression for the helper's permanent-lease no-clock path and NULL output; extended the MiniUPnP source contract and workflow path filters to cover both protocol handlers.
- Parent main: `020b9d952aead826669524764f042ddb67086e7c`. Exact-SHA Actions validation pending.

---

## 2026-12-09 — Remove obsolete predicate calls from lease-time regression

- The exact-SHA GNU89 build caught three stale test assertions still calling the removed `miniupnpd_lease_time_is_valid()` predicate after the tests and production paths were consolidated on `miniupnpd_lease_time_to_uint()`. The failure occurred at compile time before ASan/UBSan execution; the regression now exercises the replacement conversion API only.
- Parent main: `6087a6baa9cce12a31eb0d11accfad0f3315863c`. Exact-SHA GNU89, ASan/UBSan and source-contract validation pending.

---

## 2026-12-09 — Align lease clock range assertion with conversion helper

- The time-domain consolidation renamed the widened intermediate from `now_value` to `wide_value` inside `miniupnpd_lease_time_to_uint()`. Updated the source checker to assert the active intermediate used by the centralized range check.
- Parent main: `b078e252344fcd26c0b9f09ac8696cd76d5810a9`. Exact-SHA sanitizer/source-contract validation pending.

---


## 2026-12-09 — Validate the full lease clock domain before expiry comparisons

- The shared lease policy initially rejected only `time_t == -1` and checked the uint32 range when adding or querying durations. The two destructive/read paths (persisted lease replay and active rule cleanup) also cast the raw `time_t` directly; a negative pre-epoch value other than `-1` could still become a huge unsigned value. Added one `time_t`-to-uint32 conversion policy and applied it before replay unlinks the file or rule cleanup enumerates/deletes entries. Negative and out-of-range clock values now fail closed with EIO/ERANGE.
- Removed the duplicate bool-only time predicate and replaced its regression with boundary tests for zero, positive values, `(time_t)-1`, other negative values, values beyond UINT_MAX where representable, and NULL output. Lease expiry/remaining helpers now share the checked conversion.
- Parent main: `5e8c2a9ef0535ceea9bfd83d11495cd7f159227c`. Exact-SHA Actions validation pending.

---

## 2026-12-09 — Remove obsolete lease-query clock locals

- After moving mapping-info clock handling into the checked lease-time wrapper, both public query functions retained unused `time_t current_time` declarations. Removed those declarations so firmware builds remain warning-clean; the source contract now verifies the wrappers own the only clock reads.
- Parent main: `25550e3c377bf6e101c7a3185dc7b1313fc89aca`. Exact-SHA host and firmware validation pending.

---

## 2026-12-09 — Align lease-clock checker with shared predicate

- The follow-up lease-time policy moved the expired-rule cleanup guard from an inline `(time_t)-1` comparison to `miniupnpd_lease_time_is_valid()`. The production assertion already required the shared helper before the NAT scan, but a duplicated earlier assertion still searched for the removed expression. Updated that stale source contract to inspect the active guard and retain its ordering/error-path checks.
- Parent main: `b31bd422fb8eea4407d6367c0a05017e97b89820`. The first exact-SHA run for the implementation is still in progress; this checker-only follow-up is pending validation.

---

## 2026-12-09 — Check all UPnP lease timestamp calculations

- Four remaining `time(NULL)` paths could silently change UPnP lease semantics: mapping creation/update added unsigned durations to a possibly failed or overflowing clock value, while two mapping-info APIs converted a failed clock read into duration zero (the UPnP permanent-lease sentinel). A shared policy now rejects `(time_t)-1`, detects values outside the 32-bit expiry domain and prevents addition overflow. Mapping changes fail before touching firewall state; query APIs return an error instead of claiming a finite lease is permanent.
- Reused the same time sentinel predicate in expired-rule cleanup and added GNU89 ASan/UBSan boundary tests for finite/permanent leases, error sentinels, maximum expiry, overflow, NULL outputs and remaining-duration calculations. The dedicated workflow now watches the shared policy header.
- Parent main: `dee750c6ff9a7853d0a9e51c108bda1313e7e264`. Exact-SHA Actions validation pending.

---

## 2026-12-09 — Skip UPnP expiry cleanup when the wall clock is unavailable

- `get_upnp_rules_state_list()` cast `time(NULL)` directly to unsigned comparisons. When the clock returned `(time_t)-1`, every finite mapping appeared expired and the cleanup loop deleted valid port mappings. The function now checks the clock result before enumerating rules, frees its staging allocation, preserves errno (or supplies EIO), and skips the entire cleanup pass.
- Extended the MiniUPnP text-policy source contract to require the failure guard before the NAT rule scan and to check that no staged record or deletion path is reached on clock failure. The existing GNU89 ASan/UBSan test already exercises the shared `time_t` error-sentinel predicate.
- Parent main: `4e62a32d635237ec8c12a772a2f50286c29b29bb`. Exact-SHA Actions validation pending.

---

## 2026-12-09 — Preserve lease records when system time is unavailable

- Lease replay unlinked its persisted lease file before calling `time(NULL)`. If the clock call returned the POSIX error sentinel `(time_t)-1`, the existing comparison cast it to unsigned and could classify every non-zero expiry as already expired; because the file had already been unlinked, those mappings could not be retried.
- Moved the clock read and explicit error check before unlinking. On failure, replay closes the descriptor, preserves the errno (or uses EIO), and leaves the persisted file intact. Added a GNU89 regression for valid zero/positive times and the failure sentinel, plus a production order contract.
- Parent main: `dbd9d1e4b46fc8e7249c632626c6c4e23b8a0fd5`. Exact-SHA text policy validation pending.

---

## 2026-12-09 — Scope the lease numeric-conversion source assertion

- The exact-SHA text workflow compiled and ran the GNU89 ASan/UBSan regression successfully, but its source checker then rejected the substring `atoi(` because the unrelated, intentionally retained `proto_atoi()` helper matched it. Scoped the assertion to an actual unqualified `atoi()` call using a word-boundary-aware regex; protocol conversion remains explicitly checked against TCP/UDP/UDPLITE.
- Parent main: `5c721b6e14ab1f3bc5501448880d629aac72627d`. Exact-SHA source-check workflow pending.

---

## 2026-12-09 — Exercise lease text trimming from a real nonzero field offset

- Extended the bounded-text regression with a delimiter-prefixed lease record, ensuring the helper trims only the description slice and returns the exact in-buffer field pointer. The existing last-byte, whitespace-only, high-bit and missing-terminator cases remain.
- Parent main: `cc04be37d8d1960eef68dee4d88e5a5164183637`. Exact-SHA regression rerun pending.

---

## 2026-12-09 — Refresh lease replay source contracts for bounded reader

- Exact-SHA runs for the first byte-reader integration exposed two stale static contracts, not C regressions: the text policy checker still required the superseded `fgets()` lookahead helper, and the atomic lease replay checker still searched for the old `while(fgets(...))` loop.
- Updated both checkers to require the active byte-counted reader, its INVALID/ERROR result handling and current numeric-field regressions. The earlier GNU89/ASan/UBSan reader test and lease serialization tests had passed before those checker-only failures.
- Parent main: `ba7b953bce844d1cd733228fe4965c7be1acd444`. Corrected exact-SHA Actions pending.

---

## 2026-12-09 — Validate numeric fields before replaying UPnP leases

- Lease replay still used `atoi()` for external/internal ports and `strtoul()` without an end pointer for expiry timestamps. Corrupt values such as signed, overflowing or partially numeric strings could be silently converted, including port wraparound; unknown protocols fell through `proto_atoi()` to TCP. Replaced those conversions with exact bounded decimal parsing, require both ports in 1..65535, accept timestamp 0 as the established infinite-lease sentinel, cap timestamps at `UINT_MAX`, and reject unsupported protocols.
- Added GNU89 tests for valid boundaries, zero ports, negative/positive signs, overflow, trailing junk, empty and NULL fields; source checker now rejects any return to unchecked conversions in the replay function.
- Parent main: `4874de521696ec514e36d0350583970b787e3840`. Exact-SHA text-policy and firmware validation pending.

---

## 2026-12-09 — Read lease records as bounded byte lines

- The previous line-completion lookahead fixed truncated `fgets()` fragments but relied on `strchr(line, '\\n')` and C-string scanning. An embedded NUL before a newline hid the physical line ending; the lookahead could then consume the next record's first byte and discard that otherwise valid record. A corrupted line could also expose partially parsed strings.
- Replaced the fgets/lookahead path with a single-pass bounded reader that counts actual bytes, rejects embedded NUL and overlong records, consumes invalid records through their newline, supports a final EOF-terminated record, and distinguishes I/O errors from invalid input. Added GNU89 tmpfile regressions proving the next valid record survives both NUL and overlong records.
- Parent main: `dc9ee60e171e79dd64c4fe665b25187a7589e04b`. Exact-SHA text-policy and firmware validation pending.

---

## 2026-12-09 — Reject truncated lease-file continuation fragments

- The lease reload path used `fgets(line, 128, ...)` but did not verify that it had consumed the physical line ending. A record longer than the buffer could be parsed as a truncated first record, with its continuation bytes presented as a separate record on the next iteration. The lease writer already emits bounded descriptions, but replay must also fail closed on manually edited, stale or corrupted files.
- Added a bounded lookahead: complete newline-terminated lines and a final EOF-terminated line are accepted; a continuation fragment is drained through its newline and discarded; read errors abort replay without interpreting partial data. Added GNU89 policy tests for newline, EOF, continuation and read-error cases, plus source-contract assertions.
- Parent main: `704c414ab4d884c670feb038242e00d49e258488`. Exact-SHA text policy and firmware validation pending.

---

## 2026-12-09 — Correct MiniUPnP source-checker false positives after parser hardening

- The new lease/SOAP ctype checker searched for the substring `isspace(rem_host[0])`, which also matched the suffix of the safe wrapper name `miniupnpd_safe_isspace()`. Replaced it with an exact raw-call pattern; the ASan/UBSan executable had passed before this checker-only failure.
- The strict SSDP checker retained an obsolete required-header assertion for MAN/MX/ST alone after the parser was correctly tightened to require HOST as well. Removed that stale assertion; the preceding exact-SHA run failed only in this source-contract step.
- Parent main: `ab36bcd5faa2aba38b75505a65d4f68791babc37`. Corrected source contracts are pending exact-SHA rerun.

---

## 2026-12-09 — Keep strict SSDP parser declarations GNU89-compatible

- The strict duplicate-header guards were placed before the existing local declarations in the ST/MX/MAN blocks. Reordered each declaration to the start of its block so the parser follows the firmware's GNU89 declaration-before-statement convention.
- Extended the production source checker to enforce declaration ordering in all three header branches.
- Parent main: `cea30fde267f16afe50fd50012a5896fc14b0dc6`. Exact-SHA regression and firmware workflows pending.

---

## 2026-12-09 — Bound MiniUPnP lease descriptions and network ctype input

- The lease-file reload path advanced `p` with `*(p+1)` before checking the buffer end. An empty description at the end of the fixed `fgets()` buffer could dereference one byte past `line[128]`; the trimming loops also passed persisted bytes directly to `isspace()`, which is undefined for negative signed-char values. A SOAP `RemoteHost` trim had the same ctype issue for network-supplied bytes.
- Added a bounded, terminator-checked field trimmer and an unsigned-char-safe ctype wrapper. Lease reload now trims within its fixed input buffer and rejects missing terminators; SOAP remote-host whitespace uses the safe wrapper. GNU89 ASan/UBSan regressions cover the final-byte empty field, absent terminator, whitespace-only and high-bit input. A dedicated production source contract and workflow are included.
- Parent main: `905c565e75487170ce09b9d679ef20193631133a`. Exact-SHA Actions and firmware validation are pending.

---

## 2026-12-09 — Reject trailing body bytes in strict M-SEARCH datagrams

- UPnP M-SEARCH requests have no message body. Strict parsing previously stopped at the terminating empty line and ignored any remaining bytes in the datagram, so malformed body data was silently accepted. It now rejects non-empty bytes after the CRLF terminator before marking the header block complete.
- Added GNU89 tests for empty and non-empty trailing spans; the production source checker requires the bound to be calculated from the received packet end and checked before response selection.
- Parent main: `f1233adf09458c4afcc532abd722e0fa96add549`. Exact-SHA Actions pending.

---

## 2026-12-09 — Require a visible HOST value in strict SSDP searches

- The strict M-SEARCH parser required MAN/MX/ST but still ignored the mandatory HOST field. It now accepts exactly one HOST header and rejects an empty or non-visible value; ASCII control bytes, embedded NUL and non-ASCII octets are rejected after optional surrounding SP/HTAB. This does not assume multicast-only addressing, so unicast HOST names remain possible.
- Added GNU89 tests for multicast address, unicast hostname, surrounding whitespace, empty values, embedded NUL, controls and high-bit bytes; the production checker requires HOST to participate in the required-header gate.
- Parent main: `b063769ed8486a370344ee100380eaf5b1e3750d`. Exact-SHA Actions pending.

---

## 2026-12-09 — Require the mandatory strict M-SEARCH request line and headers

- UPnP Device Architecture 1.1 requires the request line `M-SEARCH * HTTP/1.1` plus MAN, MX and ST headers; the parser previously only checked the eight-byte method prefix, validated MAN if present, and silently accepted duplicate field overrides. Strict mode now validates the complete request line, requires exactly one MAN/MX/ST field, and rejects duplicates before responding.
- Added GNU89 tests for exact request-line matching and one-time header tracking, and extended the production source contract to require all three gates. The change is strict-mode only; delay-only legacy behavior remains unchanged.
- Parent main: `257b23b1b92dcd04343383d15d3cbe68997d1ddf`. Exact-SHA Actions pending.

---

## 2026-12-09 — Require an exact SSDP target version suffix

- A follow-up review found that strict ST matching only parsed the final colon-delimited component. A target such as `...:WANIPConnection:garbage:1` therefore retained a valid final integer and passed the known-type prefix check, despite having an invalid extra component. Added a bounded candidate-specific matcher: rootdevice must be exact, while device/service targets must have one positive integer immediately after the known type prefix and no trailing components.
- Added GNU89 tests for exact rootdevice, exact service version, zero, unsupported versions, extra colon components, suffix garbage, missing version and invalid prefix lengths; the production checker requires the new matcher in the response-selection path.
- Parent main: `8340ea557a193d2c766089ee1afb0b8f5d62f687`. Exact-SHA SSDP Actions pending.

---

## 2026-12-09 — Reject zero-valued UPnP service versions

- Strict SSDP ST parsing used the general non-negative decimal helper, so a malformed `...:0` service version was classified as version zero and could match any implemented positive version. UPnP type versions are one-based; use the existing positive-decimal helper for the ST suffix so zero is treated as invalid and cannot trigger a response.
- Added a GNU89 regression proving zero is rejected without modifying the caller's value, while version one remains valid; production checker now requires the positive parser on the ST version path.
- Parent main: `3092f011f4bcc097407ebc74cba53dc8eb7881ab`. Exact-SHA SSDP Actions pending.

---

## 2026-12-09 — Bound HTTP SID/NT token scanning and sanitize ctype input

- The optional UPnP event headers `SID:` and `NT:` scanned tokens with `isspace(p[n])` directly on network-supplied signed `char` bytes. High-bit bytes violate the ctype argument contract and can trigger undefined behavior; the loops also relied solely on a later CRLF to remain inside the header buffer.
- Added a bounded HTTP token-length helper using `isspace((unsigned char)byte)`; both header paths now limit scanning to the parsed header region. GNU89 ASan/UBSan policy tests cover high-bit input, multiple whitespace forms, and a non-NUL-terminated slice. The existing HTTP workflow and source contract exercise the change.
- Parent main: `7f47b60a8e8274a1448a32df9723dd133240b460`. Exact-SHA HTTP validation is pending.

---

## 2026-12-09 — Make SSDP CRLF checker independent of escaped character spelling

- The previous checker expression omitted the single quotes around the C character literal, so its expected token did not match the helper source. Replaced it with separate structural checks for the two-byte bound and second-byte comparison.
- Parent main: `9891910dcd4c72b8d092c53ac2ca84b6400458cb`. Exact-SHA CI pending.

---

## 2026-12-09 — Align SSDP framing checker with extracted CRLF helper

- Removed the obsolete source assertion for the inline packet-end scan after framing validation moved into `miniupnpd_ssdp_find_crlf_line()`; the checker now verifies the extracted helper's definition and bounded two-byte CRLF guard directly.
- Parent main: `138fd7db93a3e7816c785fbd0ebf4fc6479a559a`. Exact-SHA CI pending.

---

## 2026-12-09 — Reject incomplete SSDP M-SEARCH header blocks

- The bounded parser stopped scanning on missing/bare-LF/truncated CRLF but then continued using any earlier fields already parsed. It also did not require the terminating empty line. Added a bounded CRLF-line helper and require a complete header terminator before MX validation or response selection.
- Added GNU89 regression coverage for normal CRLF, the empty terminator, bare LF, missing line terminator and a one-byte truncated CRLF pair; the source checker requires the production parser to reject incomplete blocks.
- Parent main: `8a1c68c60df6bbe4a5a11c8981246b2e6880faf0`. Exact-SHA Actions validation pending; firmware and router validation not claimed.

---

## 2026-12-09 — Restore SSDP M-SEARCH MX response-window policy

- The bounded parser correctly rejects non-positive MX values, but the previous post-scan policy had been removed: strict mode still accepted a request without MX and oversized values were not capped; delay-only mode could pass the -1 sentinel into unsigned delay arithmetic. Restored protocol handling through a shared normalizer: strict mode rejects missing/invalid MX, delay-only mode defaults it to one second, and both cap values at five seconds.
- Added GNU89 regression coverage for absent, zero, default, boundary and oversized values, plus source-contract assertions that normalization precedes all response calculations.
- Parent main: `d68415c6d56819eab94232dce297ebb998768f33`. Exact-SHA Actions validation pending; no local firmware build or router validation claimed.

---

## 2026-12-09 — Bound SSDP M-SEARCH header parsing to the received datagram

- MiniUPnP's M-SEARCH parser dereferenced ST/MX/MAN field bytes before checking packet bounds and passed non-NUL-terminated datagram slices to `atoi()`. A short MAN value was compared as 15 bytes regardless of its received length. In delay-response builds, `MX: 0` could also reach an integer division-by-zero expression.
- Reworked the header scan to require complete CRLF lines and use bounded slices throughout. Added checked decimal parsing with explicit length and INT_MAX overflow rejection; malformed/zero MX now takes the existing missing-MX path (or the documented default in delay-only builds), and MAN requires an exact bounded value. GNU89 ASan/UBSan policy tests and production/path checks are wired into a dedicated workflow.
- Added a dedicated positive-MX parser regression so zero and overflow values are rejected by the same helper used in production, not only by a source-level assertion.
- Parent main: `9a3a533f8e55a2fb6829b0b52d7c30ea52defb04`. Exact-SHA regression and firmware cross-build validation are pending.

---

## 2026-12-09 — Remove pointer-before-buffer arithmetic from MiniUPnP config parsing

- `readoptionsfile()` decremented the newline pointer before checking the lower bound. Empty lines and all-whitespace lines could form a pointer one byte before the buffer; the `equals - 1` trim also formed a before-buffer pointer for malformed lines beginning with `=`. In addition, passing a negative signed `char` to `isspace()` is undefined unless it is converted to `unsigned char`.
- Added bounded left/right whitespace helpers and replaced all raw ctype calls in the parser with unsigned-char-safe policy use. GNU89 ASan/UBSan regression covers empty and whitespace-only lines, an empty key, ordinary key/value trimming and high-bit input bytes. The dedicated workflow and source contract are pending exact-SHA execution.
- Parent main: `0a8df7ff22874dde2827b31c95d04e02d95a3ede`.

---

## 2026-12-09 — Close stale 802.1x RADIUS sockets during configuration reload

- The reload path discarded the old RADIUS client sockets by setting their descriptor fields to `-1` without unregistering the event-loop readers or closing the file descriptors. This could leave stale descriptors monitored indefinitely and leak sockets on every reload. Added `eloop_unregister_read_sock()` to remove all registrations for a descriptor; RADIUS cleanup now cancels retry timers, flushes pending requests, unregisters and closes sockets, and uses the same cleanup path after initialization failures.
- GNU89 ASan/UBSan event-loop regression covers duplicate descriptor unregistration and preserving other readers. Exact SHA `adb691c6224b0be0eb730141f26d0f69cec7238e`: all sanitizer tests passed, but the Python source contract failed because it still required the old direct `Radius_client_flush()` reload call; the implementation now calls `Radius_client_clear()`, which performs the flush and socket cleanup. The next exact-SHA run exposed a second checker-only mismatch: its function marker omitted the `*rtapd` parameter in `Radius_client_deinit(rtapd *rtapd)`. Updated that source marker too; exact-SHA rerun is pending.
- Parent main: `adb691c6224b0be0eb730141f26d0f69cec7238e`.

---

## 2026-12-09 — Reject undersized and length-wrapped PCP options

- `ProcessIncomingPCPPacket()` read the PCP response bit at byte 1 even when the received datagram contained only one byte. The fixed receive buffer was zero-filled, but the parser still interpreted a byte that was not part of the datagram. Separately, `parsePCPOption()` stored the 16-bit option payload length plus its 4-byte header in `unsigned short`; values near 65535 wrapped to tiny totals and could make bytes inside an invalid option be parsed again as new options.
- Added a received-length guard for the response bit and an overflow-checked `unsigned int` option total-length calculation. GNU89 ASan/UBSan regressions cover short headers, 16-bit addition boundaries and overflow; source/trigger checks verify production use.
- Commit `19590b4ce658254537feea448f5d195e42bcc75d`: PCP GNU89/ASan/UBSan regression and production/path contract passed in MiniUPnP UDP run #48286893776; MiniUPnP select #48286893615, NFQUEUE #48286893798, HTTPD #48286893582, 802.1x #48286893768, process inventory #48286893876, workflow-size guard #48286893583 and handoff contract #48286893602 also passed. XY-C1 #48286894147 was still at Build XY-C1 (TRX/artifact pending); NVRAM #48286893557 was cancelled during the raw ioctl/kernel API audit, after its preceding regression checks passed.

---

## 2026-12-09 — Handle MiniUPnP control-socket accept failures safely

- The UNIX control listener logged `clientname.sun_path` with an unbounded `%s` immediately after `accept()`, before checking the return value. A failed accept left the peer address uninitialized, allowing an out-of-bounds stack read into logs; a successful accept could also return a non-NUL-terminated pathname.
- The daemon does not use the peer address, so it now calls `accept(sctl, NULL, NULL)`, handles failures before allocating or queuing a client, suppresses expected EINTR/EAGAIN diagnostics, and logs only the accepted descriptor. Added a GNU89 ASan/UBSan errno-policy regression and production source/CI contract.
- Parent main: `54497dea9d3579054d91e901c001fde022180649`. Exact-SHA MiniUPnP regression and firmware build checks are pending.

---

## 2026-12-09 — Prevent 32-bit timeout deadline wrap in the 802.1x event loop

- `eloop_register_timeout()` added unsigned API fields directly to signed `timeval` fields. On ILP32, usual arithmetic conversions can wrap before the microsecond carry is normalized, causing a timeout to be scheduled much earlier than requested; the final seconds field can also overflow.
- Added checked 64-bit intermediate arithmetic, explicit `LONG_MAX` range validation and fail-before-queue behavior. GNU89 ASan/UBSan regression covers maximum unsigned microseconds, simulated 32-bit deadline boundaries, overflow and invalid input; source/workflow checks cover production wiring.
- Parent main: `448e6e14286e19190fd33ec89d36da871ee91ea3`. Exact-SHA 802.1x sanitizer and source-contract checks are pending.

---

## 2026-12-09 — Drop RADIUS requests when retransmission timer allocation fails

- `Radius_client_list_add()` ignored failure from `eloop_register_timeout()` when opening the retransmission queue. It still linked the message, leaving it permanently pending with no timer to retry it. The timer callback also ignored failure to schedule its next run, leaving all remaining messages stranded.
- First-schedule failure now frees only the new request before it enters the list. A later reschedule failure flushes the existing pending queue, preventing stale unretriable packets and memory retention. A small GNU89/ASan/UBSan policy regression covers both failure classes, with production-order and workflow contracts.
- Exact SHA `504773c3e50f22702b9a99c2f9b8eca1eb897fac`: both sanitizer executables passed, but the first source-contract run failed because the checker compared the flush against an earlier empty-queue `return`. The assertion now searches for the return after the flush; a clean exact-SHA rerun is pending.
- Parent main: `1135d6b0b4b17d32bfdc9b497d7c4fc3e757c77d`. Exact-SHA 802.1x sanitizer and source-contract results are pending.

---

## 2026-12-09 — Include 802.1x daemon sources in XY-C1 firmware validation triggers

- The XY-C1 firmware workflow watches numerous userland packages but omitted the complete `trunk/user/802.1x/` directory. Changes to the Ralink 802.1X daemon—including the event-loop and RADIUS receive fixes—could therefore merge without scheduling a firmware cross-build.
- Added the directory to the workflow's `push` path filters. The workflow file itself is also watched, so this commit schedules a current-main build and TRX verification.
- Parent main: `46b73a15937b80e0900a30694161c67ccc797b4f`. Exact-SHA firmware build, TRX validation and artifact upload are pending; this is CI trigger coverage, not a build result.

---

## 2026-12-09 — Bound 802.1x RADIUS packet debug dumps to received data

- `Radius_client_receive()` unconditionally inspected `buf[0]` even for an empty UDP datagram and printed a fixed 24-byte prefix for shorter datagrams. The bytes beyond `recv()`'s returned length were uninitialized stack contents and could be exposed in debug logs.
- Added a shared prefix-length policy, skip first-byte inspection for empty datagrams, and clamp debug output to the actual received length. Added GNU89 ASan/UBSan boundary cases and production source/CI path contracts.
- Parent main: `aff065be68d092654a384e0fc19b7085e12bbb6d`. Exact-SHA 802.1x sanitizer and source-contract checks are pending.

---

## 2026-12-09 — Reject null 802.1x timeout callbacks before queueing

- `eloop_register_timeout()` accepted a NULL callback, inserted it into the timeout queue, and later dereferenced it in `eloop_run()`. The read-socket and signal registration APIs already reject NULL callbacks, but timeout registration lacked the same guard.
- Added an `EINVAL` rejection before allocation/queue insertion, GNU89 ASan/UBSan regression cases for NULL rejection and valid callback queue/cancel, and a source-order contract ensuring validation precedes allocation.
- Parent main: `301ef145ca424301c22f5a2427e013bd809fcb5e`. Exact-SHA 802.1x sanitizer and contract checks are pending.

---

## 2026-12-09 — Keep 802.1x event loop alive for signal-only registrations

- `eloop_run()` stopped whenever no timeout or read descriptor existed, even if one or more signals had been registered. A signal-only consumer therefore returned before waiting for or dispatching its requested signal. The existing tests always registered a pipe reader alongside signals and missed this case.
- Included `signal_count` in the event-loop continuation condition. Added a fork-based regression that sends SIGUSR2 into a signal-only `pselect(0, ...)` wait and verifies the callback runs inside the loop, plus a source-contract assertion.
- Parent main: `b3369c4cbb6b6e7badefc3c1be7bf4f615fad4a2`. Exact-SHA GNU89/ASan/UBSan regression is pending; no router/device test is claimed.

---

## 2026-12-09 — Do not treat arbitrary libusb probe errors as modem disappearance

- `checkSuccess()` treated every negative `libusb_claim_interface()` result as proof that the original modem had disconnected. That includes `LIBUSB_ERROR_BUSY`, `LIBUSB_ERROR_ACCESS`, and other failures that do not establish removal; with no target VID/PID supplied, the false disappearance was reported as a successful mode switch.
- Added a small result policy: only `LIBUSB_ERROR_NO_DEVICE` from claim or release proves disappearance. Other claim/release errors now fail the success check; release is attempted only after a successful claim.
- Added GNU89 ASan/UBSan cases for present, NO_DEVICE, BUSY, ACCESS and unexpected statuses, plus a production source-order contract and workflow/Makefile dependencies.
- Parent main: `05da8cd08dd0c72b7f04dbe0f8aa42a05a76d570`. Exact-SHA USB regression is pending; no firmware-build or device-level result is claimed.

---

## 2026-12-09 — Show all supported config input forms in CLI usage

- The interactive help synopsis only advertised `-c filename` although the same help text and man page also support the mutually exclusive `-f text` and `-t` sources. Expanded the synopsis to show all three accepted input forms.
- Added a production-source checker assertion so the synopsis cannot silently regress. The focused USB modeswitch workflow already watches both changed files.
- Parent main: `9ee9f0dd9d5320aa5544cb4e43b978ec88af35ba`. Exact-head GNU89/ASan/UBSan and Python source/CI contract results are pending; no firmware or hardware validation is claimed.

---

## 2026-12-09 — Finish bounded USB config string and source contracts

- `ParseParamString` now routes its four existing fixed-buffer fields through `usb_modeswitch_copy_config_string`, checking the actual destination capacity before copying and preserving the destination on failure. The regression covers exact-fit success, one-byte overflow rejection and invalid arguments.
- The CLI's `-c`, `-f` and `-t` config sources are mutually exclusive because the parameter loader caches the first stream. This is enforced before loading a second source and documented in `usb_modeswitch.1`.
- `ReadParseParam` now rejects a 51st valid stored parameter instead of silently ignoring subsequent config settings; line length and embedded NUL handling remain bounded.
- Commits: `6ed936e59b98ce22c7a60afcd5bf26cbbe05dc56` (single config source); `91bf3cbe1c778b4289ef90b2712ed43044057e2d` (repair newline-sensitive switch source contract); `866d3d6310559c163a8c65727f9b9d39c436057e` (bounded ParseParamString copy and regression); `8a71c3bc47b0979734cee777df4cf1adb7561e5a` (diagnostic newline); `4b53c6c9ce312a8276be0f200269653f51209e17` (checker loads usb_modeswitch.h); `d57b4b3d46b023f400ef904dc1db9f1a3e8d27e9` (destination contract in checker, initial regex was over-escaped); `80f5d5c65ac5ce565b9713fae6196fb721f89aa9` (correct the checker regex).
- Exact USB #48279690181 PASS on #80f5, including GNU89 ASan/UBSan policy tests and source/trigger contract. HTTPD #48279690242 is pending at the last poll. NVRAM #48279238736 PASS on production-bearing #8a71. XY-C1 #48279238703 remains in progress at Build XY-C1 after 47 preparation checks; TRX verification and artifact upload have not completed. No L3 or L4 claim.
- AI handoff validation on #495c49 and #866d3d failed because `SESSION_HANDOFF.md` did not include the mandatory `## Active task` section. This checkpoint adds it and updates the first next-GPT action.

---

