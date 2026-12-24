## 2026-12-24 — Fail closed on PID 1 deferred-reap failures

- `flush_pending_reaped_children()` previously ignored an invalid `init_reap_queue_drain()` result and ignored failure to restore the `SIGTSTP` mask. The first case could leave stale child PIDs unreconciled before a later fork; either case could let PID 1 continue with an invalid signal/reap boundary.
- Treat signal-set construction, mask block/restore and corrupt queue count as fatal PID 1 state errors, using the existing low-level reboot path. The existing queue unit test already proves corrupt counts are rejected without clearing the queue; the production source contract now pins every fatal branch and its ordering.
- Exact SHA `2cadd8b1cb4d52aaa5e4bae5bdf148f48d05c4eb`: all six C/ASan/UBSan tests passed; checker newline correction `87927c5` was verified by BusyBox workflow `51525353280` PASS. Signal-mask source hardening `3d7d83d95fc2ba1c5f502354ab43db8171e7bcb9` passed six C tests but exposed a source-section count bug; an initial duplicate-marker edit `0d00c37` did not fix it. The exact helper-definition locator is now corrected on `650f906e4d865e980a96c0d1243032c7b9387221`; its BusyBox run `51526572844` PASS (all six C tests plus source contract). Ten of eleven other triggered workflows PASS; AI handoff contract `51526572807` failed only because the handoff omitted the required literal sentence `The checkpoint is mandatory; a document edit is conditional.` This docs-only follow-up adds it and records the exact-SHA results. XY-C1 run `51525920587` for production SHA `3d7d83d` remains in Build with TRX/artifact pending; no L3 or physical-router L4 is claimed.

---

## 2026-12-24 — Use typed libnftnl string setters

- Replace the deprecated generic `nftnl_rule_set()` compatibility path for nft rule table/chain strings with `nftnl_rule_set_str()`. All eight string writes now use the typed API; numeric, userdata and handle setters retain their existing typed functions.
- Add a source contract that scopes the typed API to the four table/chain builder/deleter pairs and rejects accidental reintroduction of the generic setter. The checker uses explicit argument parsing so its assertions are independent of Python regular-expression escaping. Wire it into the MiniUPnP config workflow for both push and pull-request path filters.
- API compatibility was checked against libnftnl 1.0.6-era source and current distro headers. Exact SHA `3ba69f608cd84a675b31065a0b16c9c2eda96f59`: MiniUPnP config workflow `51524167824` PASS (65 steps), both complete iptables/nftables daemon builds PASS, and compiler logs contain no deprecated generic setter warnings. The RemoteHost DNAT harness mock was updated to cover the typed setter; all ten other workflows triggered on this exact SHA also PASS.

---

## 2026-12-24 — Place iptables ifname suppression in the intended function

- Exact SHA `5299d4f74ad70df71405f96e3e97b9c56afb10a0`: complete PCP PEER iptables and nftables daemon builds PASS, but config regression failed at `scripts/check_miniupnpd_iptcrdr_update.py` because `(void)ifname;` was accidentally inserted in the preceding `add_redirect_rule2()` body, which already has `UNUSED(ifname)`, rather than in `update_portmapping()`.
- The source contract correctly detected this misplacement. Remove the redundant cast from `add_redirect_rule2()` and put it at the start of the iptables `update_portmapping()` function. The function has no other use of its legacy interface argument; this is warning-only and does not alter firewall rule selection.
- Keep the checker assertion against the actual extracted `update_portmapping()` body; exact-SHA config and both backend builds must confirm this correction.
- Other 5299 checks (event callback, select, event subscription, options, SSDP, UDP, NFQUEUE, HTTPD, AI handoff, network/lease, process and 802.1x) were green; XY-C1 and NVRAM were still running at last inspection.

---

## 2026-12-24 — Clarify MiniUPnP fallthrough and iptables bounds warnings

- Parent main: `f359dec170eb5c3817ed3b36e9709025e14619a1`. Exact SHA `5ea74ded4912271899541eb71f8180a2ba9d73e4` passed both the strict async-send enum regression and the complete iptables/nftables PCP PEER daemon builds. The follow-up PCP MAP non-match cases were committed on `f359dec170eb5c3817ed3b36e9709025e14619a1`; its config run `51522509298` was still running through MAP IPv6 integration and backend setup.
- The last successful backend build isolated three additional straightforward diagnostics: intentional ECreated→EConnecting switch fallthrough; signed/unsigned target-length comparison after target-offset ordering guards; and the iptables backend's intentionally unused interface parameter.
- Add the GCC-recognized `/* fall through */` annotation, cast the already-validated nonnegative u16 target-offset differences to `size_t`, and explicitly consume `ifname` with `(void)ifname;`.
- Extend the existing event-callback, peer-deletion and update-rollback source checkers so these choices remain locked. Full exact-SHA builds must confirm warning removal and no backend regression.

---

## 2026-12-24 — Cover PCP MAP non-match against PEER address and protocol

- Parent main: `5ea74ded4912271899541eb71f8180a2ba9d73e4`. On exact SHA `5ea74ded4912271899541eb71f8180a2ba9d73e4`, the new strict async-send enum C regression passed in config job `159228262543`; the job then continued into later MAP integration checks. Full backend build, nft callback and XY-C1 Actions were pending at last inspection.
- Extend the production-function MAP deletion harness beyond its existing different-internal-port test: same local port but a different PEER internal IPv4 address, and same address/port but UDP instead of the requested TCP.
- Both mismatch cases must return idempotent MAP SUCCESS, perform no redirect deletion and complete PEER enumeration. Add source assertions that retain exact matching on internal address, protocol and internal port.
- This is regression coverage for the existing tuple-isolation rule; it does not broaden MAP deletion authority over PEER mappings.

---

## 2026-12-24 — Unify async-send queued retry state values

- Parent main: `ae12039844adee3c9fbf0c6bdd5cb1f4ac017e46`. The last full iptables/nftables build on `ad9f19d9c04c22b00fe3053f611b3e3c327fa53c` reported an enum-conversion warning at `elt->state = state` in `sendto_schedule2()`.
- The warning exposed a functional mismatch: the queued struct's anonymous enum values were 1/2/3, while the producer's separate enum restarted at 0/1/2. EAGAIN/EWOULDBLOCK and EINTR states could therefore be interpreted differently by the select loop and retry path.
- Use one named enum for both state fields, preserve values 1/2/3, add a C `-Wenum-conversion -Werror` regression and source contract, wire both into the MiniUPnP config workflow/path filters, and declare the header dependency in both Linux backend Makefiles.
- Exact-SHA config, nft callback and both daemon backend builds must confirm this correction; the previous ad9 build PASS is not a result for the new SHA.

---

## 2026-12-23 — Native backend full-build checkpoint

- Confirmed workflow run `51520914151` PASS on exact main SHA `ad9f19d9c04c22b00fe3053f611b3e3c327fa53c` for the native iptables/nftables daemon build job.
- The PCP PEER conntrack `sockaddr_storage` to `sockaddr *` call-site mismatch is fixed; no incompatible-pointer suppression is needed in the endpoint harness.
- Follow-up work was initiated for deterministic `saved_errno` initialization and PCP MAP mismatch coverage (different PEER internal address/protocol), but the resulting publication SHA was not confirmed here. Next session must inspect live main/files/Actions before claiming those changes landed.
- First action is recorded in the current handoff checkpoint; continue by verifying and completing those follow-ups, then address remaining compiler warnings with regression coverage.

---

## 2026-12-24 — Move NAT-PMP response declarations before statements

- Parent main: `4e0b5e6cf7a0ff3593d82d7cd9e84fd891939e65`. The full-daemon build on `ad9f19d9c04c22b00fe3053f611b3e3c327fa53c` passed both iptables and nftables builds but reported a C90 mixed-declaration warning in `FillPublicAddressResponse()`.
- Move the single-address and `MULTIPLE_EXTERNAL_IP` local declarations to the start of the function, before resetting `resp[3]`. This preserves the response reset/payload behavior while compiling both preprocessor branches cleanly.
- Extend `check_miniupnpd_natpmp_public_address.py` to enforce declaration order in both configurations. The exact SHA config workflow and daemon backends must rerun before marking this warning cleared.
- Prior snapshot errno fallback commit `4e0b5e6` did not show a config workflow in the visible exact-SHA run list; the handoff now records this trigger discrepancy for verification instead of claiming the checker passed.

---

## 2026-12-24 — Initialize redirect snapshot errno fallback

- The full-daemon compile on `ad9f19d9c04c22b00fe3053f611b3e3c327fa53c` completed successfully for both iptables and nftables, but GCC still reported `saved_errno` may be used uninitialized in `get_upnp_rules_state_list()`.
- Existing branches assign errno before setting their failure flags, so no failing test established an active uninitialized read. However, the compiler cannot infer the flag-to-capture invariant across build variants. Initialize the fallback to `EIO` so incomplete snapshots always return a deterministic error even if that invariant is changed later.
- Extend `check_miniupnpd_rule_state_oom.py` (already run by the config workflow) to retain the explicit fallback. This is defensive error-path hardening, not a claim that the previous runtime path was proven faulty.
- The exact `a0a97168` SOAP/config and backend build jobs were queued/running at the last read; check their results separately.

---

## 2026-12-24 — Fix SOAP action const handling and state text truncation

- Exact SHA `ad9f19d9c04c22b00fe3053f611b3e3c327fa53c`: MiniUPnP atomic config regression PASS; full-daemon backend job PASS. Both `Makefile.linux` and `Makefile.linux_nft` installed dependencies, built with PCP PEER enabled, and produced the daemon executable. AI handoff, HTTPD, NVRAM transaction, 802.1x and process-inventory workflows also passed.
- The successful full build exposed three actionable SOAP warnings: mutable cursors were assigned from a `const char *` SOAP action, the ten-byte `PortMappingNumberOfEntries` buffer could truncate a ten-digit signed integer plus its NUL, and `is_numeric()` was dead after numeric validation moved into the shared policy helper.
- Make both SOAP action cursors `const char *`, size the number buffer conservatively from `sizeof(int)`, remove the unreferenced helper, and extend the already-invoked SOAP contract checker to guard all three decisions.
- The full backend build is currently green on the parent SHA; exact-SHA Actions after this cleanup must keep it green. XY-C1 run `51520914278` on parent SHA ad9 remained in progress at last inspection; no firmware result is claimed.

---

## 2026-12-24 — Restore legacy iptables cache-hint compatibility

- Base main: `b4a3419b93823f633f2036d85022cee87edc82c6`. Exact-SHA build run `51520438124` on `b4a3419b93823f633f2036d85022cee87edc82c6`: MiniUPnP configuration regressions PASS; the full-daemon iptables build compiled the common objects and PCP endpoint path, then failed in `netfilter/iptcrdr.c` because modern Ubuntu userspace headers no longer define the legacy `NFC_IP_DST_PT`, `NFC_IP_SRC_PT` and `NFC_UNKNOWN` cache hints. The nft build was skipped.
- Padavan 4.4's own UAPI preserves the historical ABI values (`0x0400`, `0x0200`, `0x4000`). Include the IPv4 netfilter UAPI and add per-macro fallbacks guarded by `#ifndef`, so older headers keep their definitions while current host headers still build this legacy iptables backend.
- Extend the already-invoked PEER teardown checker to assert the include, fallback guards and exact legacy values. The full-daemon workflow then acts as the compile-time regression for both iptables and nftables backends.
- This is a compatibility-only repair; exact-SHA CI must prove both complete daemon builds before they are reported as passing.

---

## 2026-12-24 — Fix PCP PEER conntrack socket-address API mismatch

- Exact SHA `54fd778eee458f2f724a2a929855685df1d997a6`: MiniUPnP configuration regression, AI handoff validation and workflow file-size guard all passed. The new full-backend build job successfully installed its Ubuntu dependencies but failed the iptables build at `pcpserver.c:848`.
- GCC rejected passing `struct sockaddr_storage *` as argument 4 to `get_nat_ext_addr()`, whose iptables and nft headers correctly declare `struct sockaddr *`. The storage object is retained for family/size safety; cast its address to the API's declared generic socket-address pointer.
- The production-function PCP PEER endpoint harness had masked the same mismatch with `-Wno-incompatible-pointer-types`. Remove the suppression and make the source contract assert the explicit cast and absence of the suppression, so the regression test no longer hides this class of compile defect.
- The iptables build exposed the mismatch before linking; the nft build was skipped because the workflow is sequential. Exact-SHA config and full-backend Actions must rerun to validate the fix and reach the nft backend.

---

## 2026-12-24 — Add full MiniUPnP iptables and nftables daemon builds

- Parent main: `a8a54a84ab6606ac6e1081187e367a4653745a4c`. The MiniUPnP config and nft callback runs on `825f8f65c85df9798d49b5da160faec645511401` exposed a source-checker substring collision; `a8a54a84ab6606ac6e1081187e367a4653745a4c` corrects the check to select the real SNAT call. The exact `a8a54a84` config and nft runs were pending at the last read.
- AI handoff run `51519830522` failed because the previous concise handoff omitted the mandatory checkpoint marker and required canonical sections. Restore the validator contract with explicit current state, active task, verification boundary and exact first action.
- Add `miniupnpd-full-backend-builds` to the MiniUPnP regression workflow. It installs Ubuntu development dependencies for xtables/libiptc, nftnl/mnl, conntrack and OpenSSL, then builds the complete `miniupnpd` daemon through `Makefile.linux` and `Makefile.linux_nft` with `--pcp-peer`. It cleans the common and backend-specific object sets and generated config between builds.
- The new exact-SHA Actions must establish package and compiler success. No local full build, target firmware image, or router runtime result is claimed.

---

## 2026-12-24 — Correct PCP PEER FlowP ordering checker call selection

- Base main: `825f8f65c85df9798d49b5da160faec645511401`. The nft callback run `51519619611` on parent `825f8f65c85df9798d49b5da160faec645511401` failed in `scripts/check_miniupnpd_pcp_peer_conntrack.py` line 155.
- The production guard and the newly added non-unicast external-address regression were reached after the previous checker assertions. The failure was a substring collision: `peer.index("add_peer_redirect_rule2(")` matched the explanatory comment before the actual FlowP block. Require the call expression `r = add_peer_redirect_rule2(` instead.
- No production source change is made in this checker correction. Exact-SHA config and nft callback runs must be rechecked for the resulting commit.

---

## 2026-12-24 — Validate PCP PEER external endpoint before FlowP mutation

- Base main: `2b6e49b596da3261f8f6622e0d6234e777b33d60`. The exact-parent MiniUPnP config run `51519436474` was still running at the last status check; the older config run on `a8a452581b414a13d06e94cbe87b6b83676c8494` exposed and then repaired stale workflow assertions. A later source checker count failure was fixed at `2b6e49b596da3261f8f6622e0d6234e777b33d60`.
- `CreatePCPPeer_NAT()` validated the internal and remote IPv4 addresses before mutation, but validated the selected external IPv4 address only inside the backend `add_peer_redirect_rule2()`. With PCP FlowP enabled, both DSCP directions were installed before that final backend check. If the invalid external address caused SNAT rejection and the compensating FlowP rollback also failed, stale FlowP rules could remain.
- Add the shared IPv4 unicast preflight immediately after external endpoint selection and before formatting/FlowP setup. Add production-function integration coverage for 0/8, loopback, multicast, reserved and limited-broadcast conntrack endpoints; require no FlowP, SNAT or rollback calls. Extend the source checker to enforce this ordering.
- This is a bounded PCP PEER hardening slice; exact-SHA Actions must validate the code and sanitizer harness. No firmware build or router runtime is claimed.

---

## 2026-12-23 — Update redirect-description checker for PEER metadata separation

- Exact-SHA MiniUPnP config run `51507367753` confirmed the old redirect-description source contract still required PCP PEER additions to call the MAP `prepare_redirect_desc()`/ `publish_redirect_desc()` list. That assumption is now intentionally false: PEER adds allocate and publish a separate full-tuple metadata record before SNAT mutation.
- Preserve the MAP allocation/order checks unchanged. Replace only the PEER expectations with prepare-before-firewall, publish-on-success, failure cleanup, and no use of the MAP description list.
- The nft callback on the same SHA completed successfully after its checker correction. Exact-SHA config must now reach and pass the IPTC metadata fixture, metadata policy test and both source contracts.

---

## 2026-12-23 — Release seeded PEER sidecar in extracted IPTC harness

- The found-PEER fixture in the preceding test correction now allocates a full-tuple metadata sidecar. The standalone harness enables AddressSanitizer leak detection, so explicitly clear that list after the tuple/description/timestamp assertions and assert the list is empty before exit.
- The reset hook also clears the list between all error and success cases. This closes the final test-owned allocation path; exact-SHA Actions confirm both handle API variants.

---

## 2026-12-23 — Seed per-flow sidecar in IPTC PEER getter regression

- Exact-SHA MiniUPnP run `51507020748` compiled the production IPTC errno harness for both handle APIs, but the found-PEER assertion still expected the old endpoint-keyed `rdr_desc` lookup to supply description and timestamp. The new implementation correctly reads the full-tuple PEER sidecar, so seed the matching translated-flow record in the successful fixture.
- Clear peer metadata on every mock reset; iterator/error cases still run with no record.
- Exact-SHA nft callback run `51507020753` failed because the timestamp checker omitted the address-of operator in its compatibility-delete assertion. Production uses `&peer_key`; correct the checker to match.
- Re-run both workflows on the new exact SHA.

---

## 2026-12-23 — Synchronize PEER metadata source harnesses

- Exact-SHA run `51506742067` failed in the extracted iptables indexed-lookup harness because it now needs the peer metadata policy, the harness-owned metadata-list symbol, and the bounded description-copy policy. Add those declarations to the standalone preamble.
- A concurrent checker-only commit updated the nft timestamp source contract for the old endpoint-keyed PEER timestamp design. Keep the MAP timestamp policy checks, but assert the new full-tuple PEER metadata prepare/find/remove hooks instead; PEER metadata intentionally no longer lives in `redirect_timestamps`.
- These are regression harness/source-contract synchronization fixes. Re-run on a new exact SHA.

---

## 2026-12-23 — Declare the iptables PEER sidecar before lifecycle hooks

- Review of the full-tuple metadata commit found the new iptables sidecar pointer was defined below `shutdown_redirect()`, although that lifecycle hook now clears it. Move the static declaration ahead of the hook so the production backend compiles with the new cleanup path.
- No behavior or public API changes; the exact-SHA MiniUPnP build must validate this declaration-order correction.

---

## 2026-12-23 — Isolate PCP PEER lease and description metadata by translated flow

- Both backends still keyed PEER timestamps by external port/protocol, and iptables also reused the MAP description list. Multiple remote flows sharing an endpoint could inherit or overwrite one another's lease/description and could collide with MAP timestamps.
- Add a shared full-tuple metadata policy. Iptables PEER metadata now uses the complete external/internal/remote address+port tuple and protocol; nftables PEER timestamps are separated from the MAP timestamp list while descriptions remain attached to their individual nft rule. Exact peer deletion, compatibility deletion and shutdown clean up corresponding peer metadata.
- Add an ASan/UBSan same-endpoint peer isolation/replacement/removal policy test and a source-contract checker wired into both push and pull-request paths. Exact-SHA Actions must validate this slice.

---

## 2026-12-23 — Synchronize IPTC indexed PEER lookup regression with full-tuple API

- The exact-SHA MiniUPnP configuration run for `e731bf10f93d328009028cc92f7479053c28e7af` failed in `scripts/test_miniupnpd_iptc_errno.py`: the standalone indexed-lookup harness retained the old `get_peer_rule_by_index()` prototype and 15-argument callers after the production API gained a full-tuple output parameter.
- Include the shared peer-key policy header, pass NULL from legacy iterator/error cases, and exercise the new output parameter on a found PEER row. The test now checks external/internal/remote addresses, all three ports and protocol.
- This is a regression-harness synchronization fix; production behavior is unchanged. Exact-SHA Actions must validate this correction.

---

## 2026-12-23 — Isolate NAT-PMP lease-response policy from generic redirect queries

- The exact-SHA config regression caught two integration hazards in the first implementation: importing lease-time helpers from the shared redirect-query header broke the PCP test translation unit, while removing that import left the NAT-PMP helpers without their clock/conversion declarations.
- Move the lifetime-cap helpers to a dedicated `miniupnpd_natpmp_policy.h` that owns its lease-policy dependency. Keep `miniupnpd_redirect_query_policy.h` independent; include the NAT-PMP header only from `natpmp.c` and the dedicated lifetime harness.
- Add the new header to both workflow path filters so edits always execute the NAT-PMP regression. Exact-SHA CI is checked after commit.

---

## 2026-12-23 — Keep the shared redirect policy header independent of lease helpers

- The first NAT-PMP lifetime-policy CI run exposed a header-coupling regression: including `miniupnpd_lease_time_policy.h` from the shared redirect-query header caused the existing PCP sanitizer harness to define its lease-clock stub twice.
- Keep `natpmp.c`'s existing direct lease-policy include and make the new standalone NAT-PMP lifetime test include that dependency explicitly. The generic redirect-query header stays reusable without importing lease helpers into unrelated test translation units.
- Exact-SHA config Actions are checked after this narrow correction.

---

## 2026-12-23 — Cap NAT-PMP retry lifetime to the existing finite mapping

- NAT-PMP retransmission lookup returned an existing endpoint's external port but did not fetch its backend expiry. For a finite UPnP-created or otherwise non-NAT-PMP-owned mapping, this could acknowledge the requested NAT-PMP lifetime even when the existing rule expires sooner.
- Read the raw expiry during the indexed mapping lookup. For finite unowned mappings, return the smaller of the requested lifetime and the actual remaining lease; an expired/stale entry or clock conversion failure now returns a network failure rather than claiming an unusable lease. Permanent mappings retain the requested lifetime, while NAT-PMP-owned mappings continue through the existing renewal path.
- Add an ASan/UBSan production-policy regression covering finite lease capping, requested-lifetime upper bound, permanent mappings, expiry and clock errors. Add the script to both workflow path filters and the MiniUPnP config regression job.
- Exact-SHA Actions are checked after the atomic commit; no firmware or hardware-router validation is claimed.

---

## 2026-12-23 — Declare the extracted API before harness test callers

- Add the production API prototype to the standalone GNU89 harness prelude because the appended extracted implementation follows the prelude's test `main()`. This avoids relying on implicit function declarations under `-Wall -Wextra -Werror`.
- Exact-SHA Actions validate the compiled harness.

---

## 2026-12-23 — Retain the production function return type in the API harness

- Ensure the extracted redirect API includes its leading `int` return type, not just the identifier, so the GNU89 `-Werror` sanitizer harness compiles the exact function definition.
- Exact-SHA Actions verify the harness compile and execution.

---

## 2026-12-23 — Fix the extracted API harness source separator

- Correct the generated C source join to insert an actual newline between the sanitizer prelude and the extracted production function; the first draft emitted a literal backslash-n sequence.
- Exact-SHA config Actions are checked after this correction.

---

## 2026-12-23 — Execute the production indexed redirect-expiry API in a sanitizer harness

- Go beyond source-text assertions: extract and compile the actual `upnp_get_redirection_infos_by_index()` implementation with backend, lease-clock and protocol-copy stubs.
- Cover finite timestamps, permanent mappings, missing rows, backend failures, invalid protocol output, clock-conversion errors and protocol-copy errors. Verify the raw expiry is zeroed before failures and remains available once the backend row is found.
- The exact-SHA parent config workflow passed the PCP MAP integration step. The expanded runtime API contract is validated by the next exact-SHA Actions.

---

## 2026-12-23 — Preserve the raw absolute expiry during PCP NAT rollback

- Use the newly exposed `existing_expiry` directly when restoring a finite mapping after failed refresh. Recomputing `now + remaining` could extend the lease by processing delay and overflow for long-lived rules near the 32-bit timestamp ceiling.
- Permanent rules still restore with timestamp zero; already-expired finite entries are not restored.
- Strengthen the sanitizer regression with a raw expiry deliberately distinct from the mock remaining duration, proving rollback reuses the exact backend timestamp.

---

## 2026-12-23 — Restore permanent PCP NAT mappings when refresh installation fails

- Existing PCP-owned rules with zero expiry have no finite remaining lease, but they still need rollback after a refresh removes them. Mark a permanent matching-nonce mapping for restoration with its original zero-expiry timestamp.
- Add production-function sanitizer coverage that injects failure on the replacement add and verifies the old port, nonce description and permanent timestamp are restored while the PCP request still reports the primary failure.
- Exact-SHA Actions are checked after commit.

---

## 2026-12-23 — Keep the requested lease while refreshing a permanent PCP-owned rule

- Tighten the permanent PCP nonce path: only a nonce mismatch gets the existing infinite lifetime copied into the response. A matching nonce keeps the new requested lifetime so refreshing a permanent PCP-owned NAT rule does not try to calculate an overflowing `UINT32_MAX`-second expiry.
- Add an indexed-tuple production-function sanitizer regression for same-nonce refresh of a zero-expiry PCP-owned mapping; selected-port same-nonce and mismatched-nonce cases are already covered.
- Exact-SHA Actions are checked after commit.

---

## 2026-12-23 — Correct the redirect API source-contract signature

- The static test now searches for the function's newline-prefixed definition rather than a literal backslash-n sequence, ensuring it actually extracts the production function before checking raw expiry output initialization and propagation.
- Exact-SHA PCP test workflow is triggered again for this checker correction.

---

## 2026-12-23 — Guard PCP lease-expiry API and CI path coverage

- Extend the PCP MAP NAT regression to assert that the production indexed redirect API initializes the optional expiry output, returns the backend's raw timestamp, and declares the output in the public header.
- Add `upnpredirect.h` to both push and pull-request path filters for the MiniUPnP configuration regression so a future header-only API edit cannot silently skip this test job.
- The previous exact-SHA PCP production-function sanitizer run passed; this follow-up's exact-SHA Actions are checked after commit.

---

## 2026-12-23 — Preserve PCP nonce ownership for permanent mappings

- Follow-up to `83c4e02b443278bec75e430bcdcfe7f679b55770`: zero expiry alone does not make a mapping static. A permanent PCP-owned mapping still carries its `PCP ` nonce description and must reject a different nonce while allowing the matching owner to refresh it.
- Refine indexed-tuple and selected-port classification: only zero-expiry rules without the PCP ownership prefix are treated as static. Permanent PCP-owned tuples retain the infinite lifetime in authorization errors.
- Add production `CreatePCPMap_NAT()` sanitizer regressions for nonce mismatch on both lookup paths and same-nonce refresh. Exact-SHA Actions are checked after commit.

---

## 2026-12-23 — Distinguish permanent NAT mappings from finite UPnP leases in PCP MAP

- Main baseline: `fa8f4cf8a37a6a9cabf4d4f28a08e16f5e262622`. PCP MAP treated a matching redirect with an empty description or the literal description `miniupnpd` as permanent, although UPnP clients control that description and can create finite leases. PCP could therefore report lifetime `0xffffffff` for a redirect that will expire.
- Extend `upnp_get_redirection_infos_by_index()` with an optional raw absolute lease-expiry output (zero means permanent); non-PCP callers pass NULL. PCP's indexed tuple scan and selected-port collision check classify permanent mappings using expiry metadata, not a user-controlled description string.
- Extend the production `CreatePCPMap_NAT()` sanitizer harness with finite-lease cases for both legacy descriptions (`miniupnpd` and empty) and the selected-port path. Static fixtures explicitly use the zero-expiry sentinel.
- Exact-SHA Actions are checked after the atomic commit. No firmware image, TRX, or hardware-router validation is claimed.

---

## 2026-12-23 — Fix IPv6 UDP/UDP-Lite pinhole match payload sizing

- Exact main `960606bd586b45d4019295f04053c9001848bf94` completed MiniUPnP configuration regression `51494633515` successfully; all steps passed, including peer SNAT/DSCP compensation and TCP xtables flag matching. HTTPD auth, workflow-size, bounds, text-input, AI handoff and network/802.1x regressions also passed on that SHA.
- A kernel/userspace ABI audit found `netfilter/iptpinhole.c:new_match()` allocated and advertised `XT_ALIGN(sizeof(struct ip6t_tcp))` for every protocol, including UDP and UDP-Lite. The in-tree Linux 4.4 UAPI defines `struct xt_tcp` with TCP option/flag members, while `struct xt_udp` only has port ranges and inverse flags; registered kernel `udp`/`udplite` matches use `sizeof(struct xt_udp)`. Kernel `xt_check_match()` rejects userspace payload lengths that differ from the registered match size, so UDP/UDP-Lite IPv6 pinhole installation could fail with `EINVAL`.
- Fix `new_match()` to size payloads by protocol, use `struct ip6t_tcp` only for TCP and `struct ip6t_udp` for UDP/UDP-Lite, and reject unsupported protocols before allocation. Add GNU89 regression cases for TCP-vs-UDP payload selection, UDP-Lite sharing the UDP layout, and invalid protocol/output preservation. Tie the source contract and sanitizer test to the production constructor.
- Base main SHA: `4b663278ac5919cf804e0229ad3c64638643a76f`. The existing Makefile already declares the pinhole policy header dependency; no new build dependency is needed. Exact-SHA Actions are pending after commit creation.
- Concurrent commit `4b663278ac5919cf804e0229ad3c64638643a76f` (PCP wildcard remote-host normalization) is preserved as this fix's parent.
- No hardware router, MIPS firmware or TRX build is claimed.

---

## 2026-12-23 — Repair MiniUPnP workflow path parity after xt_tcp update

- Exact-SHA MiniUPnP configuration runs `51494114562` (head `e4d0cbf84858219db5631478b9179accef7095ff`) and `51494361471` (head `a80671ba2b94ddeff172737c553451af3b367e22`) both passed the C regressions and PEER SNAT/DSCP source check, then failed the embedded workflow-path contract at `<stdin>:804` (`push_filters.count(path + '"') == 1`).
- The first offending contract path was `trunk/user/miniupnpd/miniupnpd-2.x/Makefile.linux`: the `94f4...` TCP flag-match change appended a second copy to `push.paths`. The TCP helper header, C test and Python checker were also watched only on push and absent from the contract tuple, leaving pull-request path coverage incomplete.
- Remove only the redundant `Makefile.linux` push entry, register the TCP helper header, test and checker in pull-request paths, and add those three paths to the workflow's embedded exact-once contract list. Keep the already-existing Makefile path in both push and PR filters.
- Main before this correction: `a80671ba2b94ddeff172737c553451af3b367e22`. The separate `test(miniupnpd): fix TCP match regression assertion` commit corrected the helper test's four-argument call; this workflow change does not alter production code or test semantics.
- No firmware/TRX or physical-router validation is claimed.

---
## 2026-12-23 — Correct WAN 6rd checker workflow ownership

- The dedicated `.github/workflows/wan6-sixrd-relay-stability.yml` already watches `scripts/check_wan6_sixrd_relay.py` in both push and pull-request filters and executes that checker. The earlier commit `4527fb44e8e2a13ec0589dcb762fd3d7c97ce7b9` mistakenly inserted those paths into `wan-dhcp-callback-stability.yml`, which does not execute the relay checker. Remove the three misplaced references from the callback workflow's two filters and its embedded path-contract tuple.
- Keep `scripts/check_wan_dhcp_6rd_renew.py` in both callback path filters; that checker is executed by the callback workflow and now has push/PR parity.
- Current main before this correction: `e4d0cbf84858219db5631478b9179accef7095ff`. Its source-checker update replaces stale `info->flags` references with the real `xt_tcp` flag fields and the shared `miniupnpd_tcp_match_has_flag_constraints()` helper. Exact-SHA MiniUPnP configuration run `51494114562` was in progress when this entry was prepared.
- This correction changes workflow ownership and handoff evidence only; production code and tests are unchanged. No MIPS firmware/TRX or physical-router validation is claimed.

---
## 2026-12-23 — Ensure WAN 6rd parser checker changes trigger validation

- Main `1ce80daf535dd0bd6ec386ece7bee00db7f038a7` fixes the previous `STORE` definition-order failure in `scripts/check_wan6_sixrd_relay.py`; its exact-SHA WAN 6rd run `51493350500` was in progress when this entry was prepared.
- The WAN DHCP callback workflow ran the 6rd source checker but did not include that Python file in either trigger filter. Its DHCP 6rd renew checker was watched by push only and omitted from pull-request paths. Register the relay checker in push, pull request, and the embedded workflow path-contract list; bring the renew checker into pull-request parity.
- This is workflow coverage and documentation only; production C and executable C regressions are unchanged. No firmware/TRX or physical-router validation is claimed.

---
## 2026-12-23 — Reject non-unicast DHCP gateway probe targets

- `detect_wan_arp_parse_gateway_address()` already rejected non-canonical IPv4 text with `inet_pton()`, but still accepted parseable loopback, class-zero, multicast and reserved/broadcast destinations. Those addresses could be treated as a silent gateway and eventually authorize an unnecessary DHCP renew.
- Reused the shared WAN endpoint unicast policy for every nonzero gateway while preserving empty and exact `0.0.0.0` as the established no-gateway sentinel. Parse failures leave the output untouched.
- Added GNU89 regression cases for class-zero, loopback, multicast, class-E and limited broadcast values, plus private and link-local unicast compatibility. Updated the ARP workflow's path filters and embedded source contract to cover the shared header and new behavior.
- Base main SHA: `239abd1b8d47494f6bf9e7ba58bb387cb41f6a83`. No MIPS firmware, live-router or physical ARP validation is claimed. Exact-SHA Actions are pending at commit creation.

---

## 2026-12-24 — Align process lifecycle integration checker with wireless first-error order

- Exact-head process lifecycle run `51489148141` on `24527603764b632e3861c122d00e9b82beb43ca0` completed FAIL at step 126, `Verify shared-library and RC integration boundaries`. The log shows all prior compilation/sanitizer and integration checks passed, including the process inventory contracts, PID-file lifecycle, WAN/PPP teardown, AP rollback, VPN, DHCP identity, DNS resolver and WAN tri-state checks. The only traceback was `scripts/check_process_lifecycle_integration.py:2360`: a cross-service checker still searched for the old `wireless_radio_restart_status(isolation_status, restart_status)` return expression after the production code had correctly changed both bands to preserve the earlier marker `restart_status`.
- Updated that checker to require `wireless_radio_restart_status(restart_status, isolation_status)`. The IAPP failure is still first merged into the accumulated later-isolation status; the final return now correctly keeps an earlier reload-marker error ahead of it.
- Base main SHA: `24527603764b632e3861c122d00e9b82beb43ca0`. Checker, dev log and handoff are a single atomic checkpoint. Fresh exact-SHA process lifecycle Actions required; no firmware or hardware validation claimed.

---

## 2026-12-24 — Update guest-isolation source checker for chronological restart status

- Exact-SHA Actions for `07d86f1cafc48fa5c847248b705fe7db38bd6e96`: `Wireless restart NVRAM marker failure regression` run `51488965086` reached the source-order checker after the unit test and WISP identity step both passed. `HTTPD Authentication and Security Regression` run `51488965133` passed its previously failing step 11 (wireless config/restart cross-contract) and was still progressing through later checks.
- `Wireless radio state regression` run `51488965061` compiled and passed the radio/interface policy executable and preceding regressions, then failed in `scripts/check_guest_lan_isolation_status.py:511` because that independent source checker still demanded the old reversed final merge order. Updated it to require `restart_status` (earlier marker) before `isolation_status` and reject the old order. Other isolation-to-WAN merge ordering remains unchanged.
- Base main SHA: `07d86f1cafc48fa5c847248b705fe7db38bd6e96`. Only the stale source checker, dev log and handoff are committed atomically in this repair. Fresh exact-SHA wireless-radio Actions required. No MIPS/hardware validation claimed.

---

## 2026-12-24 — Align HTTPD cross-workflow contract with wireless first-error fix

- Exact-head run `51488617981` on `de9acee84dbf67573f4be73d7ca2d29bfd327f33` failed at HTTPD step 11 (`Verify wireless configuration files publish atomically`) because `.github/workflows/httpd-security.yml` still required the old reversed `wireless_radio_restart_status(isolation_status, restart_status)` return order. This is a stale cross-workflow contract made visible by the production fix; the HTTPD job's own Ralink atomic-config regression preceding it passed.
- The follow-up on `270798d019448ab60f10c0d9750ce282d735c7fa` fixed the wireless test's errno model, but its test run was not yet inspected when making this correction. The test now describes the distinction: a fresh operation failure normalizes to `-EIO`, while an already-accumulated `isolation_status` may be `-EACCES`; reversed order yields the wrong (later) status, correct order retains the earlier marker `-EIO`.
- Updated the HTTPD workflow's cross-module source assertion to require marker status first and reject the old argument order. Parent source/workflow evidence is from exact run `51488617981`; the corrected policy executable and updated HTTPD contract require fresh Actions on this commit.
- Base main SHA: `270798d019448ab60f10c0d9750ce282d735c7fa`. Test, HTTPD workflow, dev log and handoff committed atomically. Exact-SHA Actions PENDING. No MIPS or hardware validation claimed.

---

## 2026-12-24 — Correct wireless first-error regression to model accumulated isolation errno

- Exact-SHA runs on `de9acee84dbf67573f4be73d7ca2d29bfd327f33`: `wireless-restart-marker.yml` run `51488618025` failed at step 4 because the new unit test expected `wireless_radio_restart_status(0, -EACCES)` to preserve `-EACCES`. The helper intentionally normalizes a new operation failure to `-EIO`; however, the real `isolation_status` is already an accumulated status and can retain its original `-EACCES` before the final merge. `wireless-radio-state.yml` run `51488618010` failed at its wireless radio policy executable for the same assertion. Both runs got through their earlier checks; the source-order checker in the marker workflow was skipped after step 4.
- Corrected the regression to test both semantics: a fresh operation error normalizes to `-EIO`; an already-accumulated isolation error remains `-EACCES` when incorrectly placed first; and the correct final merge keeps the earlier marker `-EIO`. No production source change was needed in this correction.
- An unrelated HTTPD auth/security workflow on the same SHA (`51488617981`, step 11 `Verify wireless configuration files publish atomically`) also failed at an embedded Python assertion line 74; its exact log is retained for diagnosis separately and it does not involve files changed by this wireless fix.
- Base main SHA: `de9acee84dbf67573f4be73d7ca2d29bfd327f33`. Regression, dev log and handoff are updated atomically. New exact-SHA Actions are PENDING at commit creation. No MIPS or hardware validation claimed.

---

## 2026-12-24 — Preserve early wireless reload-marker error over later restart failures

- MiniUPnP IPv6 pinhole transaction repair reached exact-head host-regression PASS on `9608996bad263381d7ab0c5b058f16dc2befb508`: push run `51488074039` (miniupnpd atomic configuration publication regression) completed successfully, including step 31 `Compile and run MiniUPnP IPv6 pinhole API argument regression`. The same SHA's AI handoff, workflow-size, SSDP, UDP, network/lease, options-parser and select-descriptor checks also passed. No MIPS firmware or hardware L4 is claimed.
- Both `restart_wifi_wl()` and `restart_wifi_rt()` stored a failed `reload_svc_wl/rt` marker write in `restart_status` before radio startup, guest isolation, WAN recovery and IAPP restart. Their normal completion path nevertheless merged later `isolation_status` as the first argument, allowing a later guest-isolation failure to mask the earlier marker failure. Both final merges now put marker status first.
- Added a policy regression proving the earlier marker status survives a later guest/WAN-style error, while a later error remains visible if the earlier phase succeeded. The exact wireless-restart workflow checks the production source ordering for both bands.
- Base main SHA: `9608996bad263381d7ab0c5b058f16dc2befb508`. Source, policy test, workflow contract, dev log and handoff are committed in one atomic checkpoint. Exact-SHA Actions: PENDING at commit creation. No MIPS/physical-radio validation.

---

## 2026-12-24 — Close both pinhole builder source-extractor calls

- Exact-head MiniUPnP configuration run `51487877998`, job `159116085408`, failed at step 31 while parsing `scripts/test_miniupnpd_pinhole_api.py`: line 120's `function_body(` call lacked its closing parenthesis after the new definition-only selector. The inline workflow checker had the same malformed call. Both calls are closed explicitly; no assertion was run yet on that failed SHA.
- Source integrity repair in `32b90b7` removed the earlier malformed splice; source inspection confirmed intact `get_accept_target()`, builder and append wrapper. The test's expected errno for a failed clock read is now EIO in accordance with `miniupnpd_lease_time_to_uint()`.
- Base main SHA: `32b90b773425c6c5036576591d08913393b5da96`. Only the standalone test, embedded workflow checker, dev log and handoff are changed in this atomic correction. Exact-SHA Actions are PENDING at commit creation. No MIPS or hardware validation.

---

## 2026-12-24 — Repair pinhole refresh helper splice and test the real definition

- Exact-head run `51487621366`, job `159115224054`, failed at the standalone pinhole source assertion because the preceding checkpoint's helper extractor started at the forward declaration instead of the definition. Inspecting the full source also found the previous text rewrite had reused a pre-edit byte offset after the refresh function grew, corrupting the `get_accept_target()` / rule-builder boundary and leaving an orphaned tail. The source was restored from the clean parent and the transactional refresh/helper split re-applied with fresh boundaries after each splice.
- Both standalone and embedded Python extractors now anchor the function body using the definition's opening brace, excluding its forward declaration. The transactional harness clock-failure assertion now matches `miniupnpd_lease_time_to_uint()`: a failing `time()` with `errno=EIO` preserves EIO (rather than expecting ERANGE).
- New main parent: `c58073d86f4f943b7e9aab2735b7f81a02f7a7d4`. Source, regression, workflow checker, handoff and this record are updated atomically. Exact-head Actions: PENDING at commit creation. No hardware or firmware validation claimed.

---

## 2026-12-24 — Make IPv6 pinhole firewall refresh transactional

- Exact-head MiniUPnP configuration run `51487075528` (head `a9aa69aac7486a9cbf530022450f17107a002d7c`, job `159113452863`) failed in the embedded source contract at its stale assertion `if (!wildcard_source)`. The backend deliberately uses the parsed unspecified address as the sole wildcard representation; the checker now asserts that behavior and inspects the shared rule builder/installer rather than assuming inline construction in `add_pinhole()`.
- Firewall refresh previously committed a chain flush and then committed each ACCEPT rule separately. A later allocation/append failure could leave the chain empty or partially restored; cleanup itself could also fail. Rule construction is now separate from installation, and refresh stages the flush plus every still-live rule in one libip6tc handle and commits once. Any pre-commit failure frees the uncommitted handle, preserving the previously installed kernel rules and the primary errno.
- Added a GNU89 ASan/UBSan mock-backend regression for successful one-commit publication, expiry filtering, clock/open/chain/flush/build/append/commit failures, old-rule preservation and errno propagation. Source contracts now explicitly locate helper definitions rather than earlier callsites.
- Base main SHA: `15a74a653f4289c5660264b2704af7ff17ca0406`. Source/test/workflow/log/handoff are committed together in this atomic checkpoint. Exact-SHA Actions: PENDING at commit creation. No MIPS firmware or live-router validation was run.

---

## 2026-12-24 — Make workflow pinhole helper lookup independent of escape processing

- The shared-builder source assertion in the inline workflow had an over-escaped newline in its Python signature string. Replaced the escape-dependent marker with an explicit `chr(10)` concatenation so the extractor targets the actual C definition deterministically.
- The standalone API test already uses a valid single-newline escape and remains unchanged.
- Base main SHA: `d6cd6d20380eea5ed51cbf84a446de100b908115`. Exact-SHA workflow validation: PENDING.

---

## 2026-12-24 — Align the config-stability contract with shared pinhole rule construction

- Exact-SHA CI exposed a stale inline workflow assertion: it expected AddPinhole to apply the wildcard source mask and call `ip6tc_init_verify_append()` directly. Rule construction was factored into `append_pinhole_rule()`, where the wildcard `::` mask is applied and the ingress-interface selector is copied.
- Updated the workflow contract to inspect the shared builder, verify AddPinhole prepares/publishes the record around that builder, and assert duplicate lookup uses the current selector and matches the saved interface name/mask.
- Failing run: `51487075528`, job `159113452863`, step `Verify UPnP writer error propagation and daemon start gate`, inline assertion 264. Base main SHA: `a9aa69aac7486a9cbf530022450f17107a002d7c`. Exact-SHA CI for this workflow repair: PENDING.

---

## 2026-12-24 — Correct the pinhole helper locator escape

- The previous test-locator correction over-escaped the Python newline literal, so the source locator still searched for the two characters `\\n` rather than the newline separating the C return type and helper name.
- Corrected the Python string to contain a single `\n` escape, which resolves to the actual source newline and selects the definition rather than a call site.
- Base main SHA: `d1af5168eacbef2d52d46f4488faa87914c61e7b`. The pinhole API regression had not yet rerun on the intermediate locator commit; exact-SHA CI for this correction is pending.

---

## 2026-12-24 — Fix shared pinhole-builder test function selection

- The API source-contract test selected the first textual occurrence of `append_pinhole_rule(`, which is the refresh caller located before the helper definition, rather than the helper body. The assertion then inspected the wrong C function.
- Tightened the test locator to the helper's full `static int` definition signature. This keeps the check on the actual interface-mask and transport-port rule construction.
- Failing run: `51486624888`, job `159111959501`, assertion at test line 113. Base main SHA: `eab75fddd1d62cde6dc52317dc50659dd10cc1a5`. Exact-SHA validation: PENDING.

---

## 2026-12-24 — Scope pinhole tuple refresh to the current WAN interface

- Duplicate detection in `find_pinhole()` ignored the stored ingress-interface identity. The API wrapper also passed NULL, so a request arriving after WAN-interface change could find an old pinhole on the former interface, update its expiry, and skip creating the required rule on the current WAN interface.
- The lookup now prepares the current interface selector and requires its name/mask to match the saved pinhole record before matching the address/port tuple. The API passes `ext_if_name` instead of NULL; interface-validation errors remain fail-closed and cannot fall through to creation.
- Added source-contract checks for the API interface argument and backend name/mask matching. Existing policy tests cover exact and differing interface selectors.
- Base main SHA: `85d99f8923a6cbde6a4a84f3781798f6bf28d495`. Exact-SHA Actions: PENDING. Hardware validation: NOT RUN.

---

## 2026-12-24 — Update pinhole API regression for shared rule builder

- The first exact-SHA run for the firewall-rebuild recovery change compiled and passed the preceding MiniUPnP regressions, then failed in `test_miniupnpd_pinhole_api.py` because an older source assertion still expected AddPinhole to construct and append the ip6tables entry inline.
- Rule construction now intentionally lives in `append_pinhole_rule(record)` and is shared by initial creation and firewall refresh. Updated the API contract to assert validated interface preparation occurs before calling that helper; the helper's own assertions continue to verify interface name/mask, ports and libip6tc append.
- Failing run: `51486429757`, job `159111314047`, assertion at test line 74. Base main SHA: `506ca70966b1f56b63f08edac4317ecae63b8dd4`. Exact-SHA rerun: PENDING. No router hardware test performed.

---

## 2026-12-24 — Restore live IPv6 pinholes after firewall table rebuilds

- The RC firewall-restart path rebuilt the IPv6 filter table and sent SIGUSR1 to a running MiniUPnP daemon only when the IPv4 NAT lease file existed. SIGUSR1 previously notified public-address changes and replayed IPv4 leases, but never restored the daemon's in-memory IPv6 pinhole registry; active IPv6 pinholes were silently lost until clients renewed.
- Factored IPv6 ACCEPT-rule construction into `append_pinhole_rule()`. Added `refresh_iptpinhole()` to flush the restored dedicated chain and reinstall every still-live registry entry, preserving exact ingress-interface masks, transport ports and remaining expiry. If an append fails, it clears the partial rebuild and preserves the primary errno.
- The daemon now runs this refresh in normal event-loop context while handling SIGUSR1, not in the signal handler. RC sends SIGUSR1 even when the v4 lease file is absent, ensuring IPv6-only pinhole state is recovered after firewall rebuilds; missing lease files remain non-fatal to v4 replay.
- Added source-contract checks for reconstruction, expiry filtering, fail-closed rollback, event-loop integration and unconditional post-firewall signal dispatch.
- Base main SHA: `180b3143792a5164b12ce1db95374fb56cbaf989`. Exact-SHA Actions: PENDING. Live-router/firewall-restart validation: NOT RUN.

---

## 2026-12-24 — Repair pinhole lifecycle CI source-signature mismatch

- The exact-SHA configuration regression reached the pinhole API source-contract stage but the test helper searched for a same-line C function signature while the implementation split the return type and identifier across lines.
- Normalized the private helper declaration to a single line so the existing extractor can locate and inspect the production function. No runtime behavior changed.
- Failing exact-SHA run: `51485546396`, job `159108369243`, step `Compile and run MiniUPnP IPv6 pinhole API argument regression`. The other preceding config regression steps passed.
- Base main SHA: `1e2207b0ca0e75a0d8c10e08f4c577f228d71a53`. This correction's exact-SHA Actions: PENDING.

---

## 2026-12-24 — Remove orphaned IPv6 pinhole ACCEPT rules on daemon lifecycle

- The daemon reset its in-memory pinhole registry at startup but left the dedicated IPv6 `upnp` filter chain untouched. A crash or uncoordinated daemon restart could therefore leave ACCEPT rules with no registry entry or lease timer to expire them.
- Added a checked libip6tc chain flush before registry initialization; startup now aborts if the dedicated pinhole chain cannot be verified and cleared. Graceful shutdown flushes the same chain before releasing the registry. The firewall builder explicitly reserves this chain for IGDv2 IP6FC/PCP pinholes.
- Extended the pinhole API regression to enforce the flush/commit sequence, fail-closed startup ordering, and shutdown cleanup ordering. Exact-SHA Actions will validate the production build and test harness; no live-router test was run.
- Base main SHA: `d967c1930d81bf00617753d0a5aa60b20f38233c`. Exact-SHA Actions: PENDING at commit creation.

---

## 2026-12-24 — Reject unspecified IPv6 pinhole endpoints

- The remote-host parser accepted an explicit `::` as a specific source while representing wildcard `*` with the same zero address. Tuple lookup could therefore conflate an unspecified source with the wildcard selector, and `::` is not a valid network endpoint.
- Both remote source and internal destination parsers now reject IPv6 unspecified `::` before writing outputs. Added regressions proving the output remains untouched on rejection.
- Base main SHA: `2ed49be5b56a6bda73b1661769415f8bef2af368`. Exact-SHA Actions: PENDING at commit creation. Hardware validation: NOT RUN.

---

## 2026-12-24 — Exercise pinhole firewall deletion retry behavior

- The earlier expiry-cleanup harness validated clock failures and normal expiration, but did not inject a firewall deletion failure. Added a second expired entry and deterministic delete outcomes to verify cleanup continues after the first failure, preserves its errno, and schedules the 60-second retry earlier than the next future expiry.
- Added the complementary stale-registry case: a delete result of `-2` removes the stale record and does not schedule a spurious retry.
- Base main SHA: `c817b1bc29ba0dccf6ae87b780f90bf69a984f87`. Exact-SHA Actions: PENDING at commit creation. Hardware validation: NOT RUN.

---

## 2026-12-24 — Match pinhole firewall rules by ingress interface identity

- After pinhole rules began enforcing `iniface_mask`, the registry still stored only addresses, protocol and ports. Both `delete_pinhole()` and counter lookup matched rules without their ingress-interface selector; an identical tuple installed on another interface could therefore be mistaken for this pinhole and deleted/read.
- Pinhole records now retain the validated interface name and mask used at installation. Delete and counter lookup require both to match before considering the address/port tuple.
- Added GNU89 policy coverage for exact interface identity, another interface with the same tuple, a different mask, and invalid arguments; the production API harness checks both call sites and record persistence.
- Base main SHA: `cf1cdd4530d504d6f22b02df1b9cd55422ac0d9f`. Exact-SHA Actions: PENDING at commit creation. Hardware validation: NOT RUN.

---

## 2026-12-24 — Fix IPv6 pinhole cleanup harness after retry integration

- Exact-SHA Actions exposed two compile-only issues in the new cleanup retry slice: the clock-error path still referenced the removed `saved_errno` local, and the extracted cleanup harness did not include the header declaring the retry helper.
- Reused the existing `cleanup_errno` local for clock failures and included `miniupnpd_redirect_cleanup_policy.h` in the isolated GNU89 harness. The original Actions run failed at the pinhole API/expiry-cleanup regression compile; this correction is committed separately for exact-SHA rerun.
- Base main SHA: `8af29f0dca45c0d78a645eaa5e692339b1d143cd`. Prior failing Actions run: `51483709381` (job `159102277290`). Hardware validation: NOT RUN.

---

## 2026-12-23 — Refresh handoff checkpoint after PCP MAP WAN guard

- Main checkpoint: `f5b5d75c35b1abde689515c0ab0e1feba85e6d11`; frozen backup remains `72f4f157a084f8184b9597ca5bf334b8080e5807` and was not modified.
- Latest main subject: fix(miniupnpd): retry failed IPv6 pinhole cleanup.
- Exact-SHA Actions observed at checkpoint: 802.1x event-loop, descriptor and RADIUS safety: in_progress (run 51483709379); MiniUPnP options parser whitespace and pointer safety: in_progress (run 51483709494); miniupnpd event subscription resource stability regression: completed/success (run 51483709512); miniupnpd atomic configuration publication regression: in_progress (run 51483709381); XY-C1 Firmware Validation: in_progress (run 51483709429); Process lifecycle inventory - f5b5d75c35b1abde689515c0ab0e1feba85e6d11: in_progress (run 51483709401); HTTPD Authentication and Security Regression: in_progress (run 51483709413); MiniUPnP NFQUEUE SSDP packet framing regression: completed/success (run 51483709570); MiniUPnP network and lease text input safety: in_progress (run 51483709373); MiniUPnP SSDP M-SEARCH header bounds regression: completed/success (run 51483709897); miniupnpd HTTP request framing stability regression: completed/success (run 51483709442); MiniUPnP UDP datagram receive framing regression: in_progress (run 51483709404); NVRAM transaction boundary audit: in_progress (run 51483709415); AI handoff documentation contract: completed/success (run 51483709462); miniupnpd event callback URL and buffer bounds regression: completed/success (run 51483709572); MiniUPnP select descriptor bounds regression: completed/success (run 51483709340)
- Next work: validate PCP MAP WAN-state guard against the real WAN-state API and regression fixtures, then continue refresh-rollback/deletion edge cases. Hardware validation is not claimed.

---

## 2026-12-24 — Retry failed IPv6 pinhole cleanup promptly

- Expired pinhole deletion previously stopped at the first backend error without setting a retry deadline. The event loop then fell back to its unrelated SSDP notification timeout, delaying firewall cleanup; it also stopped processing later expired records.
- Cleanup now continues across the list, treats an already-absent firewall rule as a resolved stale registry entry, remembers the first real deletion error, and schedules a bounded 60-second retry while preserving any earlier future expiry. The error is retained in errno for callers.
- Added a static production-contract regression and the explicit Makefile header dependency.
- Base main SHA: `8827addd7bde5bf9113052515be7993270cca624`. Exact-SHA Actions: PENDING at commit creation. Hardware validation: NOT RUN.

---

## 2026-12-24 — Reject IPv6 pinhole creation without a WAN interface

- `ext_if_name` is initialized to NULL and is populated later during daemon setup. The interface-mask helper deliberately treats NULL/empty names as "any interface" for its generic policy API, but passing a missing WAN identity through the production pinhole call site would therefore create a broad ACCEPT rule.
- The iptables pinhole backend now rejects NULL/empty interface names before allocating a UID or creating a firewall rule. Added a production call-site guard assertion to the pinhole API regression.
- Base main SHA: `c139559930b828db940a5dfded86f18cd5a72aaf`. Exact-SHA Actions: PENDING at commit creation.

---

## 2026-12-24 — Fail closed when AddPinhole lookup fails

- `upnp_add_inboundpinhole()` previously proceeded to install a new firewall rule for every negative lookup result, even though only `-2` means a confirmed missing tuple; backend errors and the `-42` unsupported sentinel could be mistaken for absence.
- Creation now proceeds only after explicit `-2`; other negative lookup results are returned unchanged. Added ASan/UBSan harness coverage for generic lookup failure and unsupported enumeration, proving expiry calculation and rule creation are skipped.
- Base main SHA: `d70c4d1b8b16fed593d0c165e7a8d307f868fe70`. Exact-SHA Actions: PENDING at commit creation.

---

## 2026-12-24 — Bound pinhole interface-name scanning to the destination capacity

- Tightened the interface selector helper so it never reads the byte at the destination capacity when searching for a NUL terminator. Fixed-width unterminated input now fails closed with ENAMETOOLONG instead of reading beyond the interface-name buffer.
- Updated boundary regressions for the longest valid exact name and a maximum-length trailing-`+` prefix selector.
- Base main SHA: `54c01f38a4dff7daa49aede1c0b7359edccc8b5a`. Exact-SHA Actions: PENDING at commit creation.

---

## 2026-12-24 — Enforce WAN interface matching for IPv6 pinholes

- The iptables pinhole backend populated `ip6t_entry.ipv6.iniface` but left `iniface_mask` zeroed by calloc. Netfilter therefore ignored the configured WAN interface and the ACCEPT pinhole rule could match traffic arriving on other interfaces.
- Added bounded interface preparation that generates an exact match mask or an ip6tables-style trailing-`+` prefix mask, rejects overlong names before allocating a UID, and copies the name and mask into the kernel rule together.
- Added GNU89 ASan/UBSan policy coverage for exact, wildcard, empty, overlong, and malformed interface selectors plus a production-callsite contract check.
- Base main SHA: `d163864957259578efa15e1bbab64bfc4c3119e4`. Source/test commit: THIS COMMIT. Exact-SHA Actions: PENDING at commit creation. Firmware/hardware validation: NOT RUN.

---

## 2026-12-24 — Restore PCP MAP state when a refresh install fails

- A same-nonce PCP MAP refresh deletes the previous redirect before installing its replacement. When the replacement failed, the request returned NO_RESOURCES but left the previously valid mapping removed.
- Before deleting a still-live mapping, compute a rollback expiry from its remaining lease. On replacement failure, best-effort restore the original external port, internal tuple, description, and remaining lease. Compensation failure is logged while the original install errno and requested external-port response value are preserved.
- Extended the production-function GNU89 ASan/UBSan harness to verify successful restoration and primary-errno preservation when restoration also fails.
- Base main SHA: `da21a3a8ec790f8fb36bfd53e90a7b19c75d7278`. Source/test commit: THIS COMMIT. Exact-SHA Actions: PENDING at commit creation. Firmware/hardware validation: NOT RUN.

---

## 2026-12-23 — Fail closed when PCP MAP pinhole enumeration is unsupported

- `upnp_get_pinhole_uid_by_index()` explicitly returns `-42` when the selected firewall backend does not implement pinhole enumeration. `DeletePCPMap()` previously treated every negative UID as end-of-list and returned idempotent SUCCESS, falsely acknowledging an IPv6 mapping deletion it could not inspect.
- Distinguish the documented `-42` unsupported sentinel from ordinary negative end-of-list: return `PCP_ERR_NO_RESOURCES`, set `errno=ENOSYS`, and do not inspect or delete any pinhole.
- Added a production-function ASan/UBSan regression and source-order contract for the unsupported-backend path; normal `-1` empty-list deletion remains idempotent SUCCESS.

---

## 2026-12-23 — Assert the entire list remains intact on negative clock values

- The first expiry-cleanup harness run reached the new negative-time regression and exposed a stale fixture assertion: the test still expected the list head to be the first finite entry after the fixture gained a permanent timestamp-zero entry.
- Updated the regression to assert the permanent, expired and future entries all remain linked when the checked clock conversion rejects a negative value. The production path had already returned before traversal.

---

## 2026-12-23 — Preserve permanent IPv6 pinholes during expiry cleanup

- Pinhole lease timestamp `0` is the established permanent-lease sentinel (`miniupnpd_lease_expiry_from_time()` returns zero for an unlimited lease). Cleanup previously compared zero to the current epoch and treated it as already expired, unlike UPnP redirect cleanup which explicitly skips zero timestamps.
- Skip timestamp-zero entries both when deciding whether to delete and when selecting the next finite expiry deadline. The expiry cleanup harness now keeps a permanent entry in front of an expired and a future finite entry while deleting only the expired one.

---

## 2026-12-23 — Match pinhole timestamp overflow assertion to shared policy errno

- The shared `miniupnpd_lease_time_to_uint()` helper reports `ERANGE` for timestamps that are negative or outside the unsigned lease field; aligned the upper-bound regression with that contract.

---

## 2026-12-23 — Reuse the shared checked clock conversion for pinhole cleanup

- Consolidated pinhole cleanup's clock validation on `miniupnpd_lease_time_to_uint()`, the same checked `time_t`→32-bit expiry conversion already used by UPnP redirect cleanup and lease replay.
- Include the shared policy header directly, preserve the helper's EIO/ERANGE errno semantics, and keep the no-mutation early return plus zeroed next-cleanup deadline.
- The production-function ASan/UBSan harness now compiles against the real shared helper instead of duplicating its range checks.

---

## 2026-12-23 — Attach pinhole expiry harness execution to the test runner

- Kept the extracted `clean_pinhole_list()` harness at module scope and moved its compile/run block into `main()` alongside the existing API and registry ASan/UBSan binaries.

---

## 2026-12-23 — Fail closed when IPv6 pinhole expiry cleanup cannot read the clock

- `clean_pinhole_list()` cast `time(NULL)` directly to `unsigned int`; the standard failure value `(time_t)-1` became `UINT_MAX`, making every finite pinhole appear expired and eligible for firewall-rule deletion.
- Reset the next-cleanup deadline before reading time, reject clock failure, negative time and values not representable by the stored unsigned timestamp before traversing the pinhole list. Preserve the clock errno (or supply EIO if the failure did not set one); report EOVERFLOW for invalid timestamp ranges.
- Extended the existing ASan/UBSan production-function pinhole harness with clock-failure, negative-time, timestamp-overflow and normal-cleanup regressions. No pinhole is deleted on an invalid clock.

---

## 2026-12-23 — Keep the static pinhole test initializer literal-free

- Replaced the static description fixture's escaped character literal with integer zero to avoid Python raw-string/C multi-character-constant ambiguity.

---

## 2026-12-23 — Model the IPv6 static-pinhole regression as nonce-less

- Corrected the permanent-static-pinhole fixture to use an empty description, representing a nonce-less backend entry rather than an IGD AddPinhole record (the IGD action enforces a finite 1–86400 second lease).
- Clarified the source comment: zero expiry is treated as static only when the pinhole description is not PCP-owned; a PCP-owned permanent entry remains protected.

---

## 2026-12-23 — Preserve nonce ownership for permanent PCP pinholes

- Tightened the preceding IPv6 pinhole lifetime fix: an expiry of zero is a permanent lease, but it does not by itself mean the pinhole is a non-PCP static mapping. PCP-created permanent pinholes must still reject a different nonce.
- Only permanent pinholes whose descriptions are not PCP-owned are returned as static identity mappings. Permanent PCP-owned tuples remain NOT_AUTHORIZED with an infinite remaining lifetime.
- Added a regression and source-contract assertion for a permanent PCP MAP pinhole with a different nonce.

---

## 2026-12-23 — Report correct remaining lifetime for existing IPv6 PCP MAP pinholes

- `upnp_find_inboundpinhole()` returns the backend's absolute expiry timestamp, but `CreatePCPMap_FW()` discarded it. A different nonce therefore received the request's requested lifetime instead of the existing pinhole's remaining lease.
- Capture the expiry timestamp, return `0xffffffff` and the identity external port for a permanent non-PCP pinhole, and convert finite expiry to remaining seconds before returning NOT_AUTHORIZED. Clock conversion failure now fails closed without refreshing or adding a rule.
- Extended the production-function ASan/UBSan firewall harness and its source contract for finite mismatch, permanent static mapping, and failed-clock regressions. Exact-SHA Actions pending.

---

## 2026-12-23 — Fix raw PCP peer test prelude NUL character constants

- Exact-SHA configuration Actions reached the PCP PEER endpoint harness and failed compilation because its Python raw C prelude emitted `'\\0'` (a multi-character constant) instead of `'\0'` (the C NUL character) in two reset helpers.
- Corrected both prelude literals. The production PCP PEER code and policy tests were reached successfully before this harness compilation failure.

---

## 2026-12-23 — Align PCP PEER cleanup checker with dynamic rule inventory

- Exact-SHA configuration publication failed after the standalone policy header compiled: `check_miniupnpd_iptcrdr_peer_delete.py` still expected the pre-refactor `indices[count++]` array.
- Production now keeps each matched rule's index, DSCP value, and direction in a capacity-checked `rules` vector, then deletes by descending saved indices. Updated the static contract to verify that actual allocation and inventory policy instead of the removed array.

---

## 2026-12-23 — Correct zero-port PCP MAP existing-tuple scan expectations

- The exact-SHA MiniUPnP nft callback run exposed two test expectations that counted an unnecessary end-of-table read after an existing internal tuple had already been found.
- Static mappings return immediately and dynamic mappings proceed directly to refresh/install, so each case performs one indexed read. Aligned both PREFER_FAILURE + zero-suggestion assertions with the existing production control flow; behavior is unchanged.

---

## 2026-12-23 — Make the FlowP update policy header self-contained

- The atomic MiniUPnP configuration regression exposed that `iptcrdr_update_policy.h` declares `uint16_t`/`uint32_t` parameters without including their defining header; production included it transitively, but its standalone regression did not.
- Added the direct `<stdint.h>` dependency so both the header and its host test compile independently.
- Exact-SHA CI for the correction is pending.

---

## 2026-12-23 — Remove duplicate pre-rollback FlowP install path

- The restored PCP PEER baseline still contained its original uncompensated FlowP add block. Removed that duplicate so the per-request compensated block is the only FlowP installer.
- The PCP_FLOWP-enabled endpoint harness now exercises one install per requested direction, zero-lifetime rejection before any conntrack/FlowP mutation, and rollback-state isolation across requests.
- Exact-SHA Actions for the source correction are pending; no hardware validation has been performed.

---

## 2026-12-23 — Restore PCP PEER validation around FlowP rollback

- Restored PCP PEER protocol/lifetime validation, IPv4 family checks, fail-closed conntrack endpoint selection, and external-port suggestion handling that were accidentally dropped while adding FlowP rollback.
- FlowP DSCP installation now runs only after endpoint validation and uses per-request local success flags; downstream and final SNAT failures selectively roll back only rules installed by this request.
- Added FlowP-enabled regressions proving zero-lifetime requests mutate no mapping state and per-request rollback flags cannot leak into a later non-FlowP request. Strengthened PCP PEER source-ordering assertions.
- Corrected the IPTC ownership checker to expect the three real NAT/filter/PEER deletion helper call sites.

---

## 2026-12-23 — Make PCP PEER teardown tolerate an unavailable mangle table

- PCP PEER teardown is also used when the opt-in PCP_FLOWP feature is disabled. The DSCP cleanup helper previously treated `iptc_init("mangle")` returning `ENOENT` as a PEER deletion failure, even though an unavailable table cannot contain FlowP entries.
- Delete-all cleanup now treats `ENOENT`/`ENOPROTOOPT` from mangle-table initialization as an already-clean state. Selective rollback remains fail-closed, because a missing table during compensation must not be silently reported as successful cleanup.
- Added a source-contract assertion for the asymmetric behavior.
- Exact-SHA Actions pending; hardware validation not performed.
- THIS COMMIT.

---

## 2026-12-23 — Refresh handoff at a7168b0f15c8b40a3dee2e9c8ce73363aa39ebb5

- Recorded current main HEAD `a7168b0f15c8b40a3dee2e9c8ce73363aa39ebb5`, current exact-SHA Actions state, and frozen backup ref `72f4f157a084f8184b9597ca5bf334b8080e5807`.
- FlowP creation rollback source/test presence: pcp_tracks_successful_directions=yes, pcp_selective_rollback=yes, backend_selective_rollback=yes, public_api=yes, harness_compiles_flowp=yes, harness_has_failure_tests=yes, pcp_static_contract=yes, peer_delete_contract=yes.
- First follow-up: FlowP creation compensation source/tests are present; prioritize exact-SHA CI failures, then validate selective rollback semantics and old-rule preservation.
- THIS COMMIT.

---

## 2026-12-23 — PCP PEER FlowP creation rollback

- PCP PEER creation now records which upstream/downstream FlowP DSCP entries were successfully appended by the current request.
- If downstream DSCP installation fails, only the upstream entry from this request is selectively removed. If the final PEER SNAT install fails, only the successfully installed FlowP direction(s) from this request are removed. An upstream add failure does not bulk-delete existing same-tuple rules.
- Refactored the netfilter cleanup path to support both delete-all on PEER teardown and selective rollback by latest matching exact tuple + DSCP + direction. Symmetric endpoint tuples with equal DSCP values select the two latest appended indexes. All selected indexes are removed in descending order and committed once.
- The original installation errno is restored if compensation fails. Added five PCP_FLOWP sanitizer-harness cases and static source-contract assertions; PCP_FLOWP remains disabled in the firmware default configuration.
- Exact-SHA Actions and hardware/router validation remain pending.
- THIS COMMIT.

---

## 2026-12-23 — PCP PEER bidirectional FlowP teardown

- Added an exact IPv4/TCP-or-UDP tuple-direction matcher for PCP PEER DSCP rules. Wildcards, address prefixes, port ranges, inverted matches and interface-qualified entries are excluded; identical endpoints map to both direction bits.
- Added one-transaction mangle-table cleanup for both FlowP directions on PEER teardown. Candidate indexes are collected before mutation and removed in descending order; one commit publishes the complete cleanup.
- Tightened PEER SNAT discovery to require the SNAT target, exact source/destination masks and ports, and the primary internal endpoint. The captured internal/peer address+port tuple now determines which DSCP rules can be removed.
- Retained the existing compensating PEER SNAT restoration when DSCP cleanup fails, preserving the first cleanup errno.
- Added pure tuple-direction regression tests, strengthened the peer-delete source contract, and tracked the policy header in the Linux Makefile dependency.
- PCP_FLOWP remains disabled by default. Hardware/router runtime validation has not been performed; exact-SHA Actions will validate available compile and source regression paths.
- THIS COMMIT.

---

## 2026-12-23 — Update PCP MAP PREFER_FAILURE source contract

- The exact-HEAD Actions on `7f362acfa0e12ad6ac89b00b8fc925440c091e3f` showed both the configuration-publication and nft callback workflows failing at the same source assertion in `test_miniupnpd_pcp_map_nat_port.py`.
- Production now returns CANNOT_PROVIDE_EXTERNAL on a socket collision only when PREFER_FAILURE is present and the original suggested external port was nonzero. A zero suggestion remains unspecified and may advance to the next port. Updated the static contract to assert that exact guard; the ASan/UBSan runtime test for zero-port PREFER_FAILURE allocation remains enabled.
- THIS COMMIT.

---

## 2026-12-23 — Allow dynamic PCP MAP port selection when zero was suggested

- Refined the local-socket PREFER_FAILURE guard: a nonzero Suggested External Port is an exact request and still fails when occupied, but zero means the client did not request a particular port. When the implementation starts probing from the internal-port-derived candidate and that socket is occupied, a zero-port request may continue to the next available port even with PREFER_FAILURE.
- Added a production NAT regression with zero external-port suggestion plus PREFER_FAILURE: the initial candidate is occupied, the next candidate is free, and the request succeeds there. The existing nonzero-suggestion PREFER_FAILURE regression still verifies fail-fast behavior.
- THIS COMMIT.

---

## 2026-12-23 — Treat zero PCP MAP external-port suggestion as unspecified

- Corrected the existing-mapping PREFER_FAILURE check: a zero Suggested External Port is not an exact port request, so it must not cause CANNOT_PROVIDE_EXTERNAL merely because the existing mapping uses a nonzero assigned port. PREFER_FAILURE still requires an exact match when the client supplied a nonzero port.
- Added production NAT regressions for zero-port PREFER_FAILURE against both a static mapping and a same-nonce dynamic mapping. They must return/use the existing assigned external port, with no duplicate mapping and normal dynamic refresh behavior.
- THIS COMMIT.

---

## 2026-12-23 — Align PCP MAP harness contract with remote-host lookup

- The exact-SHA configuration and nft callback workflows for `5bae3c80fc12e3f440b331abe7f9f0e2f1e7d8a1` both failed in the PCP MAP NAT harness's source contract. Production now asks the backend for the redirect remote-host restriction, but the static assertion still required the previous `NULL, 0` arguments.
- Updated the assertion to require the new `rhost_old, sizeof(rhost_old)` arguments. The two new runtime regressions for filtered existing tuples and requested-port collisions remain enabled.
- THIS COMMIT.

---

## 2026-12-23 — Exclude remote-host-filtered redirects from PCP MAP reuse

- PCP MAP has no remote-host filter field. An IGD redirect restricted to a particular remote host is not equivalent to a PCP MAP mapping and must not be adopted as existing unrestricted mapping state or treated as an identical rule on a candidate port.
- The existing internal-tuple scan now fetches each redirect's remote-host restriction and only reuses rows with an empty restriction. Requested-port collision lookup also retrieves the remote-host field and treats filtered rows as collisions.
- Added production-function harness regressions for a filtered row matching the internal tuple at a different external port and a filtered row occupying the requested candidate port.
- THIS COMMIT.

---

## 2026-12-23 — Reset PCP MAP loop state after mapping-table enumeration

- Exact-SHA Actions for `69d45cade295aa14ece31bae38b7877a755c061f` passed the static-mapping and same-nonce refresh cases but both the configuration and nft callback workflows then failed `test_occupied_socket_scans_next_port_without_pfailure`.
- Root cause: `CreatePCPMap_NAT()` stores the mapping-enumeration end sentinel (`r == -1`) in the same variable used by the later `do/while (r == 0)` external-port selection loop. When the first socket probe finds an occupied port, `continue` reaches the loop condition and prematurely exits instead of probing the next candidate. This can lead to installing a mapping on an occupied port.
- Reset `r = 0` after a successful end-of-table miss and before entering the port-candidate loop. The existing sanitizer regression drives an empty mapping-table enumeration, an occupied first socket port, and a free next port.
- THIS COMMIT.

---

## 2026-12-23 — Correct PCP MAP refresh scan-call expectations

- The first exact-SHA retry after fixing the static-mapping assertion passed that case, then exposed the same incorrect expectation in the two same-nonce refresh tests.
- `CreatePCPMap_NAT()` returns to the installation path immediately after finding the existing internal tuple; it does not enumerate the table again. Corrected both the successful-refresh and failed-replacement tests to expect one enumeration call.
- THIS COMMIT.

---

## 2026-12-23 — Correct PCP MAP static-mapping scan regression count

- The exact-SHA Actions runs for `439bc37edd47e573c79dd402850434da97ab3cfb` failed in the PCP MAP NAT port sanitizer harness because `test_static_mapping_is_found_by_internal_tuple()` expected two enumeration calls after a static mapping match.
- Production returns immediately after identifying and returning the static mapping, so one lookup is correct. Updated only that test's call-count assertion; no mapping implementation behavior changed.
- The MiniUPnP configuration regression and nft callback workflow both reached this same failing test; all preceding steps in both runs passed.
- THIS COMMIT.

---

## 2026-12-23 — Enforce existing PCP MAP tuple ownership before selecting a new NAT port

- RFC 6887 §11.3 identifies an existing MAP by internal address, protocol, and internal port, not by the client's current suggested external port. The NAT path previously inspected only the requested external port, allowing a client to evade an existing mapping's nonce ownership by changing its suggestion or to create duplicate redirects for the same internal tuple.
- `CreatePCPMap_NAT()` now enumerates the redirect table first, matches the internal tuple, checks PREFER_FAILURE against the assigned external port, rechecks the configured external-port permission against the existing mapping, returns static mappings with lifetime `0xffffffff`, refreshes same-nonce dynamic mappings on their original external port, and reports NOT_AUTHORIZED plus the existing remaining lifetime for a nonce mismatch. Enumeration/backend errors fail closed.
- Added production-function GNU89 / `-Werror` / ASan+UBSan regression coverage for static mapping reuse, exact/mismatched PREFER_FAILURE, existing mapping ACL denial, cross-port nonce mismatch, same-nonce refresh at the assigned port, replacement-install failure response fields, backend enumeration failure, and unrelated internal tuples.
- Error response fields now retain the original suggested external port when a refresh/new redirect installation fails; the assigned port is published only after successful installation.
- RFC: https://www.rfc-editor.org/rfc/rfc6887.html#section-11.3
- THIS COMMIT.

---

## 2026-12-23 — Preserve suggested port on PCP MAP refresh failure

- Tightened the internal-tuple refresh path so it does not overwrite the request's suggested external port until the existing mapping has been successfully removed. If the replacement redirect cannot be installed, the error response restores the original suggested port, as required for PCP error responses.
- Added a regression where an explicit dynamic mapping matches by nonce but the replacement add fails; it verifies NO_RESOURCES, one delete/one add attempt, and that the returned error fields retain the client's original port suggestion.
- The same original-suggestion restoration is applied to a failed new redirect installation after fallback port selection.
- THIS COMMIT.

---

## 2026-12-23 — Match existing PCP MAP state by the internal tuple

- RFC 6887 §11.3 requires existing mappings to be found by internal address, protocol, and internal port, independent of the requested external port. A matching static mapping must be returned with its actual external endpoint (SHOULD use lifetime 2^32-1); a matching explicit dynamic MAP mapping must be refreshed at its existing external endpoint. A nonce mismatch on an explicit dynamic mapping MUST return NOT_AUTHORIZED with the existing mapping's remaining lifetime. PREFER_FAILURE takes precedence when the suggested external port differs from that existing endpoint.
- `CreatePCPMap_NAT()` previously looked up mappings only by the requested external port. A new suggestion could therefore create a second redirect for the same internal tuple and bypass the existing nonce ownership check. It now enumerates the NAT mapping table through `upnp_get_redirection_infos_by_index()` before selecting a candidate port, matches the internal address/protocol/port, handles static and PCP-owned dynamic mappings as specified, and fails closed on an incomplete/backend-failed enumeration.
- Expanded the production-function sanitizer harness for static mappings at a different external port, exact and mismatched PREFER_FAILURE, dynamic refresh at the existing port, cross-port nonce mismatch with remaining-lifetime reporting, backend enumeration errors, and unrelated tuples.
- RFC: https://www.rfc-editor.org/rfc/rfc6887.html#section-11.3
- THIS COMMIT.

---

## 2026-12-23 — Fix PCP MAP deletion regression source path

- The exact-SHA config workflow for `9c811d6c3b8e4a4207e56371460ab7b70a9e4c98` reached the new IPv6 delete log-port source contract but failed with `NameError: ROOT is not defined`. This runner intentionally imports `BASE` and `extract_function` from the PEER harness; it must read the source through the imported `BASE` path rather than an undeclared `ROOT`.
- Corrected the source lookup to `(BASE / "pcpserver.c").read_text()`. The earlier production PCP deletion sanitizer binary and all preceding PCP PEER, MAP firewall, option parser, and MAP NAT regressions passed in that run.
- THIS COMMIT.

---

## 2026-12-23 — Initialize IPv6 PCP MAP deletion log port

- `DeletePCPMap()` uses one shared success log after the NAT and IPv6 pinhole deletion branches. The NAT path fills `eport2`, but the firewall path only retrieves the pinhole's internal service port `iport2`; it previously reached the shared `%hu` log conversion without initializing `eport2`, which is undefined behavior and can report a garbage external port.
- The IPv6 firewall mapping is port-preserving, so copy `iport2` to `eport2` immediately before deleting the pinhole. Extended the existing PCP MAP deletion regression runner with a production-source contract that requires this assignment in the IPv6 lookup/delete branch.
- THIS COMMIT.

---

## 2026-12-23 — Preserve ignored external-address fields on PCP MAP deletion

- RFC 6887 §15.1 requires the Suggested External Address and Port fields on a zero-lifetime MAP request to be ignored on reception and copied into the assigned fields of the response. `CheckExternalAddress()` previously replaced an unspecified or mismatching suggested address with the current WAN address and could fail the deletion if interface-address lookup failed. `createPCPResponse()` then serialized the rewritten address rather than echoing the request field.
- MAP zero-lifetime validation now sets only the NAT-vs-firewall backend flag and returns before external-address lookup or suggestion normalization. This preserves the received address pointer/data for the response and lets deletion proceed independently of WAN address discovery. Nonzero-lifetime MAP and PEER checks keep the normal external-address policy.
- Extended the production-function sanitizer harness with IPv4/IPv6 deletion cases (zero and nonzero ignored suggestions) and a control proving nonzero-lifetime creation still requires external-address discovery.
- RFC: https://www.rfc-editor.org/rfc/rfc6887.html#section-15.1
- THIS COMMIT.

---

## 2026-12-23 — Match wildcard PCP MAP deletes only to wildcard mappings

- RFC 6887 §15.1 defines a zero internal-port deletion as deletion of a previous wildcard/all-ports mapping for that protocol. `DeletePCPMap()` previously treated `int_port == 0` as a wildcard search over every individual mapping, so a wildcard delete could remove an ordinary single-port mapping (or return NOT_AUTHORIZED because of an unrelated mapping's nonce).
- Both NAT redirect enumeration and IPv6 pinhole enumeration now require the stored internal port to equal the requested port, including zero. Nonexistent wildcard mappings remain idempotent SUCCESS; an actual wildcard tuple can still be matched and deleted.
- Expanded the production `DeletePCPMap()` sanitizer harness for NAT and firewall backends: wildcard requests must ignore existing ordinary mappings, even with matching or mismatching nonces, and match a stored zero-port wildcard mapping exactly.
- RFC: https://www.rfc-editor.org/rfc/rfc6887.html#section-15.1
- THIS COMMIT.

- 2026-12-23: Handoff checkpoint at source HEAD `d89973a0073e211d59a561f8647d7b503c6c8937` (`test(miniupnpd): declare redirect API in harness`). UDPLite-specific IPv6 pinhole match payload sizing is NOT fully present; do not assume this fix landed. Inspect helper arity and calls first. All returned push workflows for the current SHA report success. No local firmware build is claimed; source SHA and workflow statuses are recorded in SESSION_HANDOFF.md.


## 2026-12-23 — Report UDP-Lite correctly in PCP MAP firewall refresh logs

- Review of the IPv6 firewall MAP path confirmed that UDP-Lite is explicitly supported, but the same-nonce refresh log used a UDP-versus-everything-else ternary and mislabeled UDP-Lite as TCP.
- Added a protocol-name helper that distinguishes TCP, UDP and UDP-Lite, plus an ASan/UBSan production-function integration regression that refreshes a same-nonce UDP-Lite pinhole and checks the emitted log.
- The MiniUPnP configuration workflow already watches both `pcpserver.c` and this integration script in push and pull-request filters; no workflow-filter change was needed.
- Parent main SHA: `6033ac0b0211cd022b790e4723b85c180e819f77`. Exact-SHA Actions for the atomic commit are required before calling the regression validated. No firmware/TRX or physical-router validation is claimed.


## 2026-12-23 — Complete PCP MAP UDP-Lite diagnostic coverage

- Exact-SHA Actions run `51501836434` exposed a test-harness extraction defect: the helper extractor was passed only the function name, so the generated C translation unit lost the `static const char *` return type and failed under `-Werror`. Production behavior was not reached by that run.
- Corrected the extraction anchor to include the full declaration.
- Extended the shared protocol-name helper to the top-level PCP MAP success/failure summary and all firewall pinhole deletion authorization/success/failure diagnostics. Those code paths can receive UDP-Lite; NAT-only TCP/UDP diagnostics remain unchanged because that backend rejects UDP-Lite.
- Added a production `CreatePCPMap()` sanitizer integration case that checks its UDP-Lite summary label, and source-contract assertions for every `DeletePCPMap()` log path.
- No claim of test success until the exact new commit's Actions run passes.


## 2026-12-23 — Normalize the Python extractor newline token

- A post-commit source inspection caught one remaining harness-only issue before the follow-up workflow started: the Python argument contained a double-escaped newline token. Normalized it to a single Python `\n` escape so `extract_function()` receives the actual two-line C declaration.
- The production fix and broader protocol-label regression remain unchanged. The next exact-SHA Actions run is the validation authority.


## 2026-12-23 — Fix UDP-Lite xtables module auto-loading

- Kernel review found that `xt_tcpudp.c` registers the `udplite` match for IPv4 and IPv6, but module metadata exposed no `ipt_udplite` or `ip6t_udplite` aliases.
- The 4.4 xtables loader composes family-specific module names and calls `request_module()`; when this match is built as a module, UDP-Lite may be registered in code but not auto-loaded by the names requested for either family.
- Added both aliases and a source-contract checker covering aliases, IPv4/IPv6 registrations, protocol IDs, the UDP-sized payload, loader prefix/request construction and Makefile inclusion. Wired the checker and its source dependencies into both push and pull-request workflow filters.
- The shared `struct xt_udp` match payload remains correct for UDP-Lite; no nonexistent `struct ip6t_udplite` was introduced.


## 2026-12-23 — Include the protocol formatter in PCP MAP deletion integration

- Exact-SHA MiniUPnP workflow run `51502280551` failed at the production PCP MAP deletion harness. The expanded production `DeletePCPMap()` function called the shared `pcp_map_protocol_name()` helper, but the standalone test translation unit extracted only `CheckExternalAddress()` and `DeletePCPMap()`, leaving an implicit declaration under `-Werror`.
- The production path compiled in the full firmware source; the defect was the test assembly dependency. Added extraction of the exact helper declaration to the test's generated C translation unit before `DeletePCPMap()`.
- The harness fix is awaiting the next exact-SHA Actions run.


## 2026-12-23 — Normalize PCP delete harness helper signature escape

- Static inspection immediately after the previous checkpoint found that the generated Python source still held two literal backslashes before the helper declaration's `n`, so Python would search for a literal backslash instead of a line break. Corrected the script to use one Python `\n` escape, matching the already-correct PCP MAP firewall test harness.
- This is an extraction-string correction only; the production formatter and deletion branches are unchanged. Await exact-SHA Actions for confirmation.


## 2026-12-23 — Update PCP peer checker for MAP harness dependencies

- Exact-SHA MiniUPnP run `51502687669` executed the new kernel UDP-Lite alias checker successfully, and both production PCP MAP sanitizer integrations (firewall MAP and idempotent deletion) passed.
- The run then failed in `scripts/check_miniupnpd_pcp_peer_conntrack.py` because its source-contract assertion still expected the old MAP firewall test assembly string, before the newly extracted protocol-name helper and top-level `CreatePCPMap()` were added.
- Updated that checker to require the current generated C translation-unit composition. No production source change was needed for this CI failure.
- The updated assertion awaits a new exact-SHA Actions run.


## 2026-12-23 — Make kernel UDP-Lite alias changes trigger target firmware validation

- The XY-C1 4.4 kernel config enables `CONFIG_NETFILTER_XTABLES=y`; the updated `xt_tcpudp.c` is therefore part of the target kernel build even though this board does not exercise module autoload at runtime.
- Added `trunk/linux-4.4.x/net/netfilter/xt_tcpudp.c` to the XY-C1 firmware workflow's production-input filter so future edits compile in the target MIPS firmware build rather than receiving only host source-contract coverage.
- Added a firmware-input detector unit test asserting that the file appears exactly once in the workflow filter and is treated as a production input.
- The latest PCP / netfilter exact-SHA MiniUPnP validation on parent `362df2b544a2a789ca62dff5e109cc6a40997669` is PASS across all 11 runs. The target firmware build for this new workflow-trigger update is pending its own SHA.


## 2026-12-23 — Guard the UDP-Lite PCP MAP NAT rejection boundary

- IPv6 PCP MAP firewall handling now explicitly exercises UDP-Lite, while the NAT mapping builders remain TCP/UDP-only and must reject other protocols before touching the mapping table.
- Added an ASan/UBSan production-function integration case for `CreatePCPMap_NAT()`: UDP-Lite returns `PCP_ERR_UNSUPP_PROTOCOL` with `EPROTONOSUPPORT`, preserves the requested external port, and performs no mapping enumeration, lookup, deletion, rule addition, lease calculation or port probing.
- The existing MiniUPnP workflow already watches and runs this test script for push and pull requests. The new exact-SHA run is the validation authority.


## 2026-12-23 — Keep UDP-Lite out of the PCP PEER NAT backend

- PCP MAP's IPv6 firewall path has explicit UDP-Lite support, but the PEER NAT redirect builders still construct only TCP/UDP tuples. The backend returns `PCP_ERR_UNSUPP_PROTOCOL` for other protocol IDs before conntrack or rule mutation.
- Added an ASan/UBSan production `CreatePCPPeer_NAT()` regression specifically for `IPPROTO_UDPLITE`, asserting `EPROTONOSUPPORT` and no conntrack lookup, FlowP rule addition/rollback, or redirect rule addition.
- The existing workflow already runs this peer endpoint integration test and watches its path. Exact-SHA Actions must pass before marking the guard validated.


## 2026-12-23 — Update TCP xtables source contract for exact PCP PEER deletion

- Exact-SHA MiniUPnP run `51506012678` passed all checks except the existing TCP xtables flag-match source contract. The checker expected exactly two calls to `miniupnpd_tcp_match_has_non_port_constraints()`; the new exact PCP PEER SNAT deletion path correctly added a third call to reject TCP rules carrying non-port constraints.
- Updated the source contract to expect three call sites and explicitly verify that the exact PEER deletion branch checks the real xt_tcp option, flag-mask, flag-compare and inversion fields. This is a stale test expectation, not a production compile or runtime failure.
- Re-run the full exact-SHA MiniUPnP workflow after this checker-only repair.


## 2026-12-23 — Tighten nftables PEER timestamp regression/checker

- Follow-up review removed an unnecessary function-address assertion from the C unit test; with the workflow's `-Werror` flags such an assertion can trigger GCC's `-Waddress` diagnostic and does not test behavior.
- The nft timestamp source checker now inspects the complete backend source for both exact peer deletion and parent-MAP cleanup sidecar removal, rather than relying on the MAP deletion helper's local substring alone.


## 2026-12-23 — PCP PEER exact-rule enumeration and restart cleanup

- Restricted iptables PEER enumeration to bounded, exact TCP/UDP SNAT entries in the shared postrouting chain; shared-chain MASQUERADE and non-peer entries no longer consume PEER indexes.
- Restricted nftables PEER enumeration to TCP/UDP SNAT rules from the peer chain.
- Added startup cleanup of orphaned exact PEER kernel rules after clearing process-local metadata, preventing lease timestamps/descriptions lost on restart from leaving stale mappings permanent.
- Added exact-SNAT classifier policy cases and an iptables harness case with a MASQUERADE entry preceding the actual PEER SNAT mapping.
- Fixed CI-only contracts based on exact job logs: the PEER getter checker now selects the function definition rather than the startup helper call and follows the new `peer_index`/result variables; the metadata checker reads the dedicated rule-policy header.
- Validation: MiniUPnP config run `51512788251` and HTTPD regression run `51512788182` both passed on `900e27f2341648035837e299f80338cbe2980600`. nftables callback regression `51512471283` passed on `5fbb6051e74a0bd67930a3d99d5ea54b832147d2`; nft production code was unchanged after that tested source revision.
- No target firmware image or router runtime validation is claimed. Next: audit wildcard/unspecified PCP PEER address reachability and startup-cleanup ownership, then build both target firewall backends.


## 2026-12-23 — PCP PEER deletion hardening

- Tightened iptables PEER deletion to match the same exact single-tuple SNAT rule shape used by enumeration. Reject malformed offsets, extra match payloads, non-SNAT targets, multi-range/expanded external tuples, ranged TCP/UDP ports, and non-port match flags before deleting.
- Validate the PEER tuple key before chain traversal; use the validated `next_offset` as the backup length.
- Added source-contract assertions for the delete path. Exact-SHA Actions state: miniupnpd atomic configuration publication regression: completed/success (#51516404233); XY-C1 Firmware Validation: in_progress (#51516404105); Process lifecycle inventory - 244fa8533f59402483b2276fefa97b803724429e: completed/success (#51516404103); NVRAM transaction boundary audit: in_progress (#51516404056); HTTPD Authentication and Security Regression: completed/success (#51516404017). XY-C1 run #51515216745: in_progress.
- Next: verify Actions on `244fa8533f59402483b2276fefa97b803724429e`, then validate both iptables and nftables target builds. No firmware/runtime claims for this latest source checkpoint.
