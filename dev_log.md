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

---

## 2026-12-23 — Use production redirect-query policy in MAP port harness

- After adding the source include directory, the exact-SHA regression compiled far enough to find a duplicate definition: the harness included the production `miniupnpd_redirect_query_policy.h`, which already defines `miniupnpd_redirect_query_is_backend_error()`, while the fixture also carried an older local stub of that helper.
- Removed the duplicate test stub. The harness now exercises the production redirect-query policy along with the production port-probe status helper, instead of shadowing one with a test implementation.
- Exact SHA `960bd4f216994a5e9cebbbd1ae8578a00621300b` failed at this compile-time duplication; PCP PEER, IPv6 MAP firewall and option/ANNOUNCE checks preceding it passed.
- THIS COMMIT.

---

## 2026-12-23 — Fix PCP MAP NAT regression harness include path

- Exact SHA `f04cd23e65802c46fe4a8d627d546559495a9ef5` reached the new CHECK_PORTINUSE branch regression but the standalone harness compile failed before executing it: the generated C source lives in a temporary directory and the compiler command did not add the production MiniUPnP source directory to its include search path. Added `-I PCP_SOURCE.parent` so the real `portinuse.h` and `miniupnpd_redirect_query_policy.h` can be included.
- All preceding PCP PEER endpoint, IPv6 MAP, and PCP options/ANNOUNCE integration steps passed on that SHA; this was a harness path failure, not a production compile/test assertion.
- THIS COMMIT.

---

## 2026-12-23 — Honor PCP MAP PREFER_FAILURE when a local socket occupies the port

- The NAT MAP port scanner correctly returned CANNOT_PROVIDE_EXTERNAL when a requested redirect port conflicted with an existing mapping, but the optional CHECK_PORTINUSE path treated an occupied local socket as an ordinary collision and silently incremented the requested port even when PREFER_FAILURE was set.
- The occupied-socket branch now returns CANNOT_PROVIDE_EXTERNAL before incrementing or inspecting/installing another port when PREFER_FAILURE is present. Non-PREFER_FAILURE requests retain the existing scan-to-next-port behavior.
- Expanded the production-function GNU89 ASan/UBSan harness to compile with CHECK_PORTINUSE enabled and mock the socket probe. Added regressions for both fail-fast and non-fail-fast paths plus a source-order contract.
- THIS COMMIT.

---

## 2026-12-23 — Enforce PEER's implicit PREFER_FAILURE semantics

- RFC 6887 §12.1.1 treats a nonzero PEER external-address or external-port suggestion as an exact request. PEER therefore has PREFER_FAILURE semantics even though the PREFER_FAILURE option itself is not permitted in PEER. The shared external-address checker previously applied exact-match failure only when the MAP-only option flag was present, so a mismatching PEER address could be silently rewritten.
- The shared mismatch policy now treats PEER as exact-match regardless of the option flag. When conntrack returns a translated external port, a nonzero requested PEER port must match it; a mismatch returns CANNOT_PROVIDE_EXTERNAL before publishing the translated endpoint or installing SNAT state.
- Updated the conntrack integration test that previously encoded replacement of a nonzero requested port as success. New coverage checks wildcard suggestion, matching suggestion, and mismatching suggestion with no rule mutation. Added pure policy tests and source-contract checks for both address and port semantics.
- RFC: https://www.rfc-editor.org/rfc/rfc6887.html#section-12.1.1
- THIS COMMIT.

---

## 2026-12-23 — Update PCP conntrack checker for nonce-protected IPv6 MAP tests

- The exact `a398156bb91a3a64be27226f0ab60af5e496be0c` MiniUPnP config and nft callback Actions reached and passed the new IPv6 firewall MAP integration step, but the final PCP PEER conntrack static checker still required the old test name `test_udp_existing_pinhole_refresh_is_preserved()`.
- Updated that cross-runner contract to require the renamed same-nonce refresh case and the new mismatched-nonce and lookup-failure regressions. This is a checker-only correction; the production security fix and its standalone ASan/UBSan integration passed on the parent SHA.
- THIS COMMIT.

---

## 2026-12-23 — Remove duplicate PCP IPv6 pinhole lookup

- Review of the exact `4cd96c077925470dfb814cef91793cae6a29e341` diff caught a duplicated lookup introduced while converting the IPv6 firewall MAP path to retrieve the stored nonce description. The first lookup used the output buffer before initialization and the second repeated the same lookup.
- Removed the first call so the description buffer is initialized once and populated by exactly one lookup before the ownership check. No API behavior beyond eliminating the duplicate/uninitialized read changed.
- THIS COMMIT.

---

## 2026-12-23 — Enforce PCP MAP nonce ownership in IPv6 firewall backend

- The IPv6 firewall MAP path refreshed any existing pinhole with a matching internal address/port/protocol while asking the lookup API for no description. That bypassed the PCP nonce ownership check already enforced by the IPv4/NAT MAP path, allowing one PCP client to extend another client's pinhole.
- The lookup now returns the stored description; only an exact `PCP MAP <nonce>` match may refresh the existing pinhole. A different PCP nonce or a non-PCP WANIPv6FirewallControl description returns `PCP_ERR_NOT_AUTHORIZED` without updating or adding firewall state. Only the explicit `-2` not-found result proceeds to creation; other lookup errors fail as NO_RESOURCES rather than risking a duplicate.
- Existing and newly created IPv6 pinholes now both populate the response external port from the actual port-preserving mapping. Since this backend cannot translate ports, PREFER_FAILURE requests whose requested external port differs from the internal port now return `PCP_ERR_CANNOT_PROVIDE_EXTERNAL`; ordinary MAP requests receive the internal port as the available alternative.
- Expanded the production-function GNU89 `-Werror` ASan/UBSan integration runner for matching/mismatched nonces, non-PCP pinholes, lookup/update failures, existing/new response ports, and PREFER_FAILURE behavior.
- THIS COMMIT.

---

## 2026-12-23 — Omit ignored options from successful PCP ANNOUNCE responses

- RFC 6887 §7.3 requires success responses to include processed options and omit unprocessed options; error responses return all options. ANNOUNCE currently has no defined options, so unknown optional options are parsed and ignored, not processed. The shared response path previously echoed the entire request buffer on success, incorrectly reflecting ignored options back to the client.
- Added a response-length selector: successful ANNOUNCE responses contain only the 24-byte common header, while ANNOUNCE errors preserve the entire request and other opcodes retain existing length handling. Added focused checks for both branches, short malformed requests, and unchanged MAP response lengths.
- RFC: https://www.rfc-editor.org/rfc/rfc6887.html#section-7.3
- THIS COMMIT.

---

## 2026-12-23 — Validate PCP ANNOUNCE source identity and options

- RFC 6887 §14.1.1 requires an ANNOUNCE server to parse the request, return ADDRESS_MISMATCH when the PCP Client IP Address differs from the actual packet source, and be prepared to receive options after the 24-byte common header. The production ANNOUNCE case previously returned SUCCESS without checking the source address or parsing any trailing options.
- Added a dedicated ANNOUNCE processing path that parses the remaining bytes as options, fails closed on malformed/unsupported mandatory options, then checks the header address against the normalized UDP sender address. It intentionally does not run MAP/PEER validation and does not reject a nonzero received lifetime, which RFC 6887 says is ignored on reception.
- THIRD_PARTY is now rejected outside MAP/PEER, its only valid opcodes. Added production-parser regressions for matching/mismatching source identity, ignored ANNOUNCE lifetime, optional/mandatory unknown options, and rejecting THIRD_PARTY on ANNOUNCE.
- RFC: https://www.rfc-editor.org/rfc/rfc6887.html#section-14.1.1
- THIS COMMIT.

---

## 2026-12-23 — Cover padded FILTER semantic-length mismatch

- Added an explicit regression for a FILTER option whose semantic payload is 19 bytes followed by its single zero pad byte. Although the effective packet size is 24 bytes, the RFC-defined semantic length must be exactly 20 bytes; the request must be MALFORMED_OPTION, not UNSUPP_OPTION.
- The MAP fixture uses a nonzero lifetime so the test isolates semantic-length validation rather than the separate zero-lifetime deletion rule.
- THIS COMMIT.

---

## 2026-12-23 — Update UDP receive source contract for aligned PCP options

- Exact SHA `653227a966e1ef47ed26baadecb449da7488da3f` passed the MiniUPnP atomic config workflow, including PCP FILTER, PREFER_FAILURE, PCP MAP nonce and PCP PEER integration regressions. The separate UDP receive regression failed in its static checker because it still required the old unpadded `payload_length + header_length` expression after the PCP policy helper had correctly added RFC 6887 four-octet alignment.
- Updated the checker to validate the checked unpadded addition, four-octet alignment calculation, overflow-safe padding addition and zero-pad verification in the production PCP option parser. No packet receive behavior changed.
- THIS COMMIT.

---

## 2026-12-23 — Correct PCP padding regression fixtures and boundary expectations

- Exact SHA `7f77026c30765930d75c2b12fea1de83cf90303c` exposed two test-only follow-ups: the PCP packet-policy boundary test still expected unpadded totals for payload lengths ending in 1 (the correct padded lengths are now 65536 and 65540), and the FILTER-followed-by-THIRD_PARTY harness fixture omitted the nonzero MAP lifetime required to reach the intended UNSUPP_OPTION branch after the RFC 6887 §13.3 deletion check.
- Updated the helper boundary assertions to cover 1/2/3-byte payload padding and the correct large-length totals. Set the FILTER parser fixture lifetime to 120 seconds so its assertion tests unsupported FILTER handling rather than the zero-lifetime malformed-request rule.
- CI evidence: run `51467541635` failed only in the stale packet-policy total-length assertion; run `51467541636` failed in the FILTER parser fixture assertion. Both runs were on exact SHA `7f77026c30765930d75c2b12fea1de83cf90303c`.
- THIS COMMIT.

---

## 2026-12-23 — Validate PCP semantic option lengths before padding

- A post-implementation review caught a second-order length issue: recognized fixed-size options were still comparing their padded effective length to the fixed wire size. A THIRD_PARTY payload one byte short could therefore pass because its padded total happened to match the 20-byte option size. FILTER and FLOW_PRIORITY had the analogous risk.
- Recognized-option checks now compare the semantic Option Length against the exact payload size (wire size minus the four-byte option header). Added a regression where a 15-byte THIRD_PARTY payload plus one zero pad octet must be MALFORMED_OPTION and must not publish the address pointer.
- Kept all declarations at the start of the helper block for the project's GNU89/C89 source style.
- THIS COMMIT.

---

## 2026-12-23 — Parse PCP option padding according to RFC 6887

- RFC 6887 §7.3 defines Option Length as semantic data length and requires one to three zero octets when needed to align an option's effective packet length to a four-octet boundary. The PCP parser previously advanced by header plus semantic length only, desynchronizing subsequent options for any unknown optional option with an unaligned payload; nonzero pad bytes were also not rejected.
- The shared length helper now includes checked four-octet alignment. The production parser verifies that every pad octet is zero before interpreting the option, then advances by the complete effective length. Existing fail-fast behavior ensures malformed padding cannot allow later options to mutate request state.
- Added GNU89 / -Werror / ASan+UBSan production-parser coverage for 1/2/3-byte alignment, successful skipping of an unknown optional option with zero padding, and rejection of nonzero padding before a following THIRD_PARTY option.
- RFC: https://www.rfc-editor.org/rfc/rfc6887.html#section-7.3
- THIS COMMIT.

---

## 2026-12-23 — Return MALFORMED_OPTION for FILTER on MAP deletion

- RFC 6887 section 13.3 explicitly requires a MAP request with lifetime 0 and a FILTER option to return MALFORMED_OPTION. The parser previously returned UNSUPP_OPTION for every structurally valid FILTER option before the validator could reject zero-lifetime requests.
- Added the protocol lifetime check before the existing fail-closed UNSUPP_OPTION path. Valid nonzero-lifetime FILTER requests remain rejected as unsupported until the backends can enforce their remote-peer restrictions.
- Extended the production parser regression for the lifetime-zero exception while retaining valid-MAP unsupported and wrong-opcode cases.
- RFC: https://www.rfc-editor.org/rfc/rfc6887.html
- THIS COMMIT.

---

## 2026-12-23 — Stop PCP option parsing after an unsupported mandatory option

- The unknown-mandatory-option branch set UNSUPP_OPTION and assigned `remain = 0` only to its local copy, then returned a positive option length. The outer parser therefore continued processing later options and could populate THIRD_PARTY/mapped-address state in a request already rejected by the protocol.
- `parsePCPOptions()` now stops on every non-success result, independent of the individual option parser's return length. Removed the ineffective local assignment. Added production-parser regressions proving unknown mandatory options stop subsequent option processing while unknown optional options remain skippable.
- Focused regression: `scripts/test_miniupnpd_pcp_filter_option.py` (GNU89, `-Werror`, ASan/UBSan); exact-SHA Actions will provide repository-side execution.
- THIS COMMIT.

---

## 2026-12-23 — Include PCP packet policy in PEER integration harness

- Exact config SHA `938c8598adf7a34cdb95d1d7ece484eb5f70443a` compiled the existing PCP PEER endpoint integration harness after the new PREFER_FAILURE validator was added, but failed because that harness extracts the production `ValidatePCPMsg()` function into a standalone translation unit and did not include the new `pcp_packet_policy.h` dependency.
- Included the production policy header and added direct validator regressions for zero MAP lifetime, zero Suggested External Port, and a valid nonzero PREFER_FAILURE request. Invalid requests must fail before external-address checks.
- THIS COMMIT.

---

## 2026-12-23 — Stop PCP option parsing after duplicate PREFER_FAILURE

- Tightened the PREFER_FAILURE duplicate branch to return immediately after setting MALFORMED_OPTION. Previously it set the error but returned the option length, allowing parsePCPOptions to continue mutating later option fields in a request that was already invalid.
- Expanded the regression to append a THIRD_PARTY option after a duplicate PREFER_FAILURE and assert that the later option is not consumed.
- THIS COMMIT.

---

## 2026-12-23 — Enforce PCP PREFER_FAILURE option semantics

- Audited RFC 6887 §§7.3, 13.2 and 12.3 against the existing parser/validator. MAP requests carrying PREFER_FAILURE with lifetime zero were accepted and could enter the MAP deletion path; a zero Suggested External Port was rejected only when the Suggested External Address was also unspecified, although RFC 6887 requires the port-zero case to be rejected regardless of address. PEER requests using PREFER_FAILURE already correctly produce MALFORMED_REQUEST, but option parsing continued into later options after setting the error.
- Added a shared policy predicate and use it in ValidatePCPMsg to reject PREFER_FAILURE when lifetime or suggested external port is zero with MALFORMED_OPTION. Preserve the RFC-required MALFORMED_REQUEST for PEER, but stop option parsing immediately and avoid setting the flag.
- Expanded the production parser ASan/UBSan regression for MAP acceptance, PEER rejection and early stop, duplicate/length errors, zero/nonzero lifetime, and zero/nonzero external port. The existing FILTER fail-closed cases remain covered.
- RFC reference: https://www.rfc-editor.org/rfc/rfc6887.html
- THIS COMMIT.

---

## 2026-12-23 — Add stdio declaration to PCP FILTER harness

- Exact MiniUPnP run `51466302913` on `6c18c41bd8e7b33de4af3d71fc470bdf741226e7` compiled the new FILTER parser test and stopped because its generated C harness called `puts()` without including `<stdio.h>`; `-Werror` correctly promoted the implicit declaration to a build failure.
- Added the required standard header. The source-level FILTER rejection remains unchanged and the focused test must be re-run on the next exact SHA.
- THIS COMMIT.

---

## 2026-12-23 — Repair PCP MAP nonce regression runner syntax

- Exact Actions for `50f27ece2fe1690fa1f8f05f39e6c021fee1a304` failed before compiling the new PCP MAP tests: `scripts/test_miniupnpd_pcp_map_nat_port.py` contained one extra closing parenthesis in the new nonce-order assertion. Both the MiniUPnP config regression and nftables callback job stopped at this Python syntax error.
- Removed the unmatched parenthesis. Also corrected the PCP FILTER runner's C-string escape comparison so its source extractor handles escaped C quotes correctly.
- This is test-harness-only; a fresh exact-SHA workflow is required.
- THIS COMMIT.

---

## 2026-12-23 — Fail closed on unsupported PCP FILTER option

- The PCP parser previously accepted a correctly sized MAP FILTER option after a TODO comment, but both PCP NAT and IPv6 pinhole mapping backends created ordinary unrestricted mappings. FILTER's purpose is to restrict inbound traffic to the specified remote-peer prefix and port; silently ignoring it widens exposure beyond the client's requested policy.
- The FILTER option is mandatory-to-process (option code 3). Since this firmware's PCP backends do not implement its remote-peer rules, valid MAP FILTER requests now return `PCP_ERR_UNSUPP_OPTION` before any mapping operation. Malformed length and invalid opcode remain `PCP_ERR_MALFORMED_OPTION`.
- Added a production parser regression under GNU89 + ASan/UBSan covering unsupported valid FILTER, stopping subsequent option parsing, invalid opcode and malformed/truncated lengths. Added it to the MiniUPnP push/PR path filters and config regression workflow.
- RFC 6887 §§7.2 and 13.3: https://www.rfc-editor.org/rfc/rfc6887.html
- THIS COMMIT.

---

## 2026-12-23 — Enforce PCP MAP nonce ownership before replacing an existing rule

- Auditing the NAT MAP collision path found that `CreatePCPMap_NAT()` queried an occupied external port with NULL description output, then treated any existing rule with the same internal IPv4 address and port as the requester's own mapping. It deleted and recreated that rule using the new PCP nonce. A client that knew the internal tuple and external port could therefore replace another explicit PCP mapping without its 96-bit nonce.
- The NAT lookup now retrieves the stored rule description. Only an exact `PCP MAP <nonce>` description match may be refreshed/replaced. A same-tuple PCP mapping with a different nonce, or another explicit dynamic mapping, returns `PCP_ERR_NOT_AUTHORIZED` without deleting or adding firewall state. A matching static mapping (the backend's `miniupnpd`/empty-description marker) is returned as static without mutation and with an infinite response lifetime.
- Expanded the production `CreatePCPMap_NAT()` ASan/UBSan integration harness to cover same-nonce refresh, different-nonce rejection, static mapping preservation and rejection of a non-PCP dynamic mapping. The behavior follows RFC 6887 §11.2 and the Simple Threat Model mapping nonce rule: https://www.rfc-editor.org/rfc/rfc6887.html
- THIS COMMIT.

---

## 2026-12-23 — Correct delete_pinhole test extractor signature

- The exact-head MiniUPnP config run `51464195717` reached the pinhole runner and failed before C compilation because its new source extractor searched for `delete_pinhole(unsigned short uid,`, while the production function has no trailing comma after its only parameter.
- Corrected the source signature string. Production code was not implicated; the focused deletion-ownership test still needs execution on a fresh SHA.
- THIS COMMIT.

---

## 2026-12-23 — Free IPv6 pinhole registry entries on deletion

- The IPv6 netfilter backend allocated each registry entry in `prepare_pinhole_list_entry()`, but `delete_pinhole()` detached it with `LIST_REMOVE` on both successful firewall deletion and stale-rule cleanup without freeing the variable-sized record. Repeated Add/Delete cycles therefore leaked memory until daemon shutdown.
- Added one ownership helper that unlinks and frees a registry record. Used it in both delete outcomes and daemon shutdown; firewall-operation failure paths still retain the registry entry because the kernel rule may remain active.
- Added source contracts for both delete release paths and shutdown, plus an ASan/LSan executable built from the production release helper to verify the list node is actually freed.
- THIS COMMIT.

---

## 2026-12-23 — Make AddPinhole SOAP status contract resilient to inline comments

- The exact-head config run `51463679115` stopped in the Python static contract before C compilation: the SOAP source has an inline explanatory comment between `case -1:` and its `SoapError(701)` statement, so a single contiguous-string assertion was too strict.
- Split the contract into presence/order checks for the case label and 701/501 calls. This tests the actual status mapping while allowing comments and harmless formatting between statements.
- THIS COMMIT.

---

## 2026-12-23 — Use a truly non-local IPv6 value in gateway-address regression

- The exact-head gateway-address test run `51463482831` correctly found both synthetic IPv6 addresses in its interface list. Its alleged “non-match” case then reused the first local address, so the helper correctly returned 1 and the assertion was wrong.
- Changed the negative case to a third IPv6 address absent from the fixture list (`2001:db8::3`). This preserves coverage of IPv4 filtering, local IPv6 matches, a full-list non-match and error handling.
- THIS COMMIT.

---

## 2026-12-23 — Preserve AddPinhole backend error classes

- The AddPinhole API wrapper collapsed every negative `add_pinhole()` backend result to `-1`. The SOAP action maps `-1` specifically to UPnP 701 PinholeSpaceExhausted and maps other errors to 501 ActionFailed, so invalid backend input (for example `-4`) was misreported as capacity exhaustion.
- A duplicate AddPinhole can also race with a concurrent delete: the update wrapper returns `-1` for NoSuchEntry, but the AddPinhole action would incorrectly translate that into 701. The duplicate path now remaps that not-found result to generic `-2`/501; actual add-backend negatives are preserved so only `-1` retains 701.
- Expanded the production API harness to test duplicate-update disappearance, invalid backend result propagation, true `-1` capacity mapping and the SOAP 701/501 switch.
- THIS COMMIT.

---

## 2026-12-23 — Mark IPv6 interface fixtures with AF_INET6 in pinhole test

- The exact-head config workflow `51463289746` reached the new gateway-address runtime regression and failed because the synthetic `sockaddr_in6` fixtures had zeroed `sin6_family`, so the production helper correctly skipped them as non-IPv6 entries. This was a fixture defect; the gateway-address comparison itself had not been reached.
- Set both synthetic IPv6 sockaddr families to `AF_INET6`. The runtime case now models the same address-family discriminator returned by `getifaddrs()`. Re-run the exact SHA.
- THIS COMMIT.

---

## 2026-12-23 — Reject gateway-owned IPv6 addresses as pinhole targets

- The IGD2 WANIPv6FirewallControl security section already required `InternalClient` to match the requesting control point and required `InternalPort >= 1024`, but its own comment also stated the mandatory rule that `InternalClient` cannot be an IPv6 address used by the gateway. The implementation did not enforce that third condition.
- Added a local-address inventory helper using `getifaddrs()` and comparing only AF_INET6 interface addresses. Pinhole verification now returns UPnP 606 when the requested client is gateway-owned and fails closed with 501 if the interface inventory cannot be read. The helper always releases a successful interface inventory.
- Extended the production-source contract and GNU89 ASan/UBSan runtime harness to cover mixed IPv4/IPv6 interface lists, a matching local address, a non-match, NULL input, and getifaddrs failure.
- The preceding pinhole runner repair is queued/in progress on `b620f6833451fbb2f10620b626769fa0fbd118f0`; this source slice requires its own exact-SHA Actions. UPnP IGD2 normative text: https://www.upnp.org/specs/gw/UPnP-gw-WANIPv6FirewallControl-v1-Service.pdf
- THIS COMMIT.

---

## 2026-12-23 — Remove duplicate pinhole-update stub from the API harness

- The first rerun of the pinhole regression on `9fa3e46896ecd339bce8e5a58ce08ccd9aca9a44` fixed the previous NameError, then failed at C compilation: the test translation unit still contained the old stub implementation of `upnp_update_inboundpinhole()` as well as the newly extracted production implementation.
- Removed the obsolete stub and its counters. Duplicate-add cases now configure the injected backend to succeed and assert that the real production wrapper reaches it exactly once. Keep the separate wrapper cases for backend -2→-1, clock failure, success, and preserved other errors.
- No production source changed in this test repair; the runner needs another exact-SHA CI run.
- THIS COMMIT.

---

## 2026-12-23 — Fix pinhole regression runner initialization order

- Exact MiniUPnP config run `51462520804` on `c13e948a96aa7eadfae583c5f4cf7442e6fb01b1` failed at `scripts/test_miniupnpd_pinhole_api.py`: the UpdatePinhole source contract referenced `SOAP_TEXT` before its assignment. The preceding configuration, SOAP numeric-input and range-delete steps passed; the production-wrapper test did not start.
- Moved the source-text load ahead of all SOAP static contracts. No firmware behavior changed; the corrected runner requires a fresh exact-SHA execution.
- THIS COMMIT.

---

## 2026-12-23 — Preserve UpdatePinhole not-found status after a concurrent delete

- UpdatePinhole verifies the UID and owner before changing the lease, but a second control point can delete the pinhole between that preflight and the backend update. The netfilter `update_pinhole()` reports this raced-away UID as `-2`; the SOAP action only maps `-1` to UPnP 704 NoSuchEntry, so the race was incorrectly returned as 501 ActionFailed.
- Normalize only the backend's `-2` not-found status to the public wrapper's `-1` result. Keep lease-clock failures at `-2` so genuine internal failures still map to 501; pass other backend errors through unchanged.
- Extended the production-wrapper GNU89 ASan/UBSan regression for raced deletion, clock failure, success and distinct backend errors. Added source contracts for the wrapper normalization and SOAP 704/501 split. The exact parent MiniUPnP workflow on `5f478c8a15eadbc2cb2b6cb30c79f472146ce831` passed, including the required-RemotePort and pinhole tests.
- THIS COMMIT.

---

## 2026-12-23 — Reject missing RemotePort in IPv6 AddPinhole requests

- The WANIPv6FirewallControl AddPinhole action defines RemotePort as a required IN argument. Numeric zero is valid and means any source port, but omitting the argument is invalid.
- AddPinhole previously guarded parsing with `rem_port &&` and initialized the port to zero. A request missing the RemotePort element therefore silently became a wildcard mapping instead of returning SOAP 402 Invalid Args.
- The handler now always passes RemotePort through the checked port parser; its existing NULL-input path rejects an omitted argument while preserving the valid numeric-zero wildcard. Extended the production-source regression contract to prevent restoring the optional guard. The SOAP numeric-input unit test already covers both NULL rejection and port-zero acceptance.
- THIS COMMIT.

---

## 2026-12-23 — Make wildcard pinhole duplicate logging NULL-safe

- `raddr` is explicitly optional for wildcard IPv6 pinholes and the backend parser accepts NULL, but the existing-mapping branch passed it directly to a `%s` syslog conversion. A duplicate wildcard request therefore relied on undefined NULL-string formatting in the target libc.
- The log now renders an absent RemoteHost as `*`, preserving wildcard semantics and avoiding NULL varargs. Extended the production-wrapper GNU89 ASan/UBSan harness with a syslog stub that asserts the formatted RemoteHost is non-NULL and records the wildcard marker when an existing wildcard mapping is updated.
- THIS COMMIT.

---

## 2026-12-23 — Validate RemoteHost output capacity before reading buffer

- A second pass over the same signed-capacity API found get_pinhole_info() inspected rem_host[0] before checking rem_hostlen. A caller can supply a non-NULL zero-capacity buffer, causing an out-of-bounds read before the checked formatter gets a chance to reject it.
- The backend now rejects non-NULL RemoteHost output buffers with zero or negative capacity using EINVAL before inspecting their contents. The existing empty-buffer sentinel behavior is preserved for positive-capacity buffers.
- Extended the focused API regression's production-source contract to pin the capacity check ahead of the first byte read.
- THIS COMMIT.

---
## 2026-12-23 — Reject NULL pointers in IPv6 pinhole API wrapper

- upnp_add_inboundpinhole() passed iaddr directly to inet_pton() and unconditionally dereferenced the caller's uid output pointer. A NULL address or NULL output pointer could crash the daemon instead of returning the documented invalid-argument result (-4).
- Added a guard before address parsing, duplicate lookup, lease calculation or firewall effects. RemoteHost remains optional for wildcard mappings; description semantics are unchanged.
- Added a GNU89 ASan/UBSan harness that extracts and executes the production wrapper, covering both NULL cases, existing-rule lease update, new-rule installation and lease-expiry failure. Registered source and test under push/pull_request path filters.
- THIS COMMIT.

---
## 2026-12-23 — Refresh cross-session execution checkpoint

- Replaced the stale handoff that pointed the next session at the superseded 1563a4275c39ce3911a7c8ad0d2cccb7e10a9408 baseline. The new checkpoint records source baseline 09bcf1bb2038504d29483524d90688e2aeedbf9f, the frozen backup SHA, completed exact-head MiniUPnP regressions, the AI handoff validator failure being addressed, and the distinct SHA/status boundaries for the pending XY-C1 and NVRAM runs.
- Added all checkpoint governance headings/phrases required by scripts/check_ai_handoff_docs.py; this is a consolidated docs-only commit, not a source-validation claim. Exact Actions on the resulting commit must be checked.
- THIS COMMIT.

---
## 2026-12-23 — Align pinhole output contract with checked IPv6 formatter

- The exact-head MiniUPnP run `51459403662` passed the nftables RemoteHost regression and the expanded IPv6 pinhole policy test, then failed in its Python source contract because an older assertion still searched for the pre-refactor `if(rem_host` spelling after the checked formatter call had deliberately changed that branch to `if (rem_host && ...`.
- Updated the source contract to assert that the description copy precedes the checked RemoteHost formatting call. No production behavior changed in this follow-up; rerun the exact SHA.
- THIS COMMIT.

---

## 2026-12-23 — Validate signed IPv6 pinhole output capacities

- Continued the same backend API audit and found `get_pinhole_info()` passed signed `rem_hostlen` / `int_clientlen` directly to `inet_ntop()`, whose capacity parameter is unsigned. A negative value could therefore become an oversized output length.
- Added `miniupnpd_pinhole_format_ipv6()`: it rejects NULL/zero/negative arguments, formats into a bounded `INET6_ADDRSTRLEN` temporary, verifies the caller buffer can hold the complete address including NUL, and copies only after validation. Both IPv6 output paths now use it; short buffers fail with `ENOSPC` without partial writes.
- Added GNU89 ASan/UBSan coverage for exact-fit output, short buffers, zero/negative lengths, NULL arguments and guard bytes. The workflow source contract pins use at both backend output sites.
- Parent main: `de233c4d28ef4c2a5aee5d5354c505273038ab4f`. Exact-head MiniUPnP and XY-C1 checks remain pending; no new result is claimed.
- THIS COMMIT.

---

## 2026-12-23 — Restore missing GetPinholeInfo result regression

- The exact-head MiniUPnP workflow reached its source-contract step and failed because the contract required `test_pinhole_info_result_errors`, but the SOAP policy test only covered the generic backend mapper under a different test name. This was an existing stale-coverage mismatch, not a failure in the new pinhole-description helper.
- Added a dedicated regression for `GetPinholeInfo` result mapping: missing UID `-2` maps to 704, backend failures map to 501, and successful results remain zero. The production SOAP mapper is unchanged.
- Re-run the full MiniUPnP config workflow against the next exact main SHA; previous pinhole-description ASan/UBSan step already passed on `e9a22b6e891fbe180d386421a58dd098cd58da99`.
- THIS COMMIT.

---

## 2026-12-23 — Correct pinhole description regression NUL literals

- Reviewed the committed pinhole description regression before its first exact-head run and corrected two C test literals that had been over-escaped, so the truncation assertion compares the actual terminating NUL and the one-byte case compares against the NUL character.
- Production helper and backend integration are unchanged; rerun the exact-SHA MiniUPnP test on this commit.
- THIS COMMIT.

---

## 2026-12-23 — Make IPv6 pinhole description copies length-safe

- `find_pinhole()` and `get_pinhole_info()` accepted signed caller capacities and passed them directly to `strncpy()`. Negative lengths converted to very large `size_t` values, while descriptions filling the destination exactly could be returned without a terminating NUL.
- Added `miniupnpd_pinhole_copy_description()`: NULL pointers and non-positive capacities fail with `EINVAL` before writes; truncation remains compatible but always ends in NUL. Both production lookup paths now use the helper, and `get_pinhole_info()` validates/copies the optional description before touching other outputs.
- Extended the GNU89 ASan/UBSan policy test for truncation, exact fit, one-byte capacity, zero/negative lengths, NULL arguments and guard bytes. The workflow source contract pins both call sites and their error handling.
- Parent main: `80590dec273e4efbd234a74b28e456a0e2fe795b`. Exact-SHA MiniUPnP regression and XY-C1 target validation are required; no new run result is claimed yet.
- THIS COMMIT.

---

## 2026-12-23 — Refresh cross-session development handoff

- Replaced the stale active-task checkpoint with the live `main` baseline `1563a4275c39ce3911a7c8ad0d2cccb7e10a9408`, recorded the frozen backup-branch SHA `72f4f157a084f8184b9597ca5bf334b8080e5807`, and embedded the Actions snapshot returned for that exact production SHA.
- Summarized completed firewall schedule / URL filtering / LWF fail-closed work, the PID 1 setsid audit and checker correction, and the recent MiniUPnP SOAP / pinhole error handling. The next session is explicitly directed to verify the pinhole descriptor-copy implementation and exact-SHA Actions before continuing unrelated source audits.
- Backup branch read only; no backup write. This handoff is a documentation-only atomic commit.
- THIS COMMIT.

---

## 2026-12-23 — Enforce UPnP RemoteHost in nftables DNAT rules

- The native nftables backend diverged from iptables: `add_redirect_rule2()` discarded RemoteHost and passed wildcard to DNAT, while `rule_set_dnat()` had a TODO and ignored its RemoteHost parameter. The forward-filter rule alone restricted the source, leaving the NAT/cache key unable to represent the configured RemoteHost. This made host-specific mappings fail SOAP query/delete matching and allowed DNAT to be broader than the mapping key describes.
- The add path now parses non-wildcard RemoteHost as strict IPv4 before publishing any rule; null, empty and legacy `*` remain wildcard. The DNAT builder now emits the matching IPv4 source-address payload/comparison before the NAT expression, aligning DNAT, filter, cache and SOAP behavior.
- Added a GNU89 ASan/UBSan harness that extracts and exercises the production DNAT builder, checking the exact remote-source comparison, wildcard behavior and source-match-before-DNAT ordering; it also statically pins the add path's checked IPv4 conversion and parameter forwarding.
- Exact-head SHA `c2e4ffe5eb13f490fcf6dc1e06c12bdaa8f80f6e` run #51458137908 passed the new RemoteHost DNAT regression, but the overall job later failed at `scripts/check_miniupnpd_shutdown_status.py`: the new test path was listed under `push.paths` but omitted from `pull_request.paths`. This follow-up makes both path filters symmetrical and must be revalidated on its own exact SHA. The XY-C1 job for the prior SHA was still pending at the time of this note.
- THIS COMMIT.

---

## 2026-12-23 — Return NoSuchEntry when a pinhole disappears during delete

- The iptables pinhole backend returns `-2` when the pinhole's in-memory entry or firewall rule no longer exists, including the race after SOAP's `upnp_get_pinhole_info()` preflight. `DeletePinhole()` previously collapsed every negative delete result into SOAP 501 `ActionFailed`, misreporting an already-absent pinhole as an internal failure.
- Renamed the tested pinhole result mapper to the backend-neutral `miniupnpd_soap_pinhole_backend_error()` and use it for both `GetPinholePackets()` and the delete mutation. Result `-2` maps to 704 `NoSuchEntry`; internal/unsupported negative results map to 501; nonnegative results remain success.
- Added source-contract assertions for DeletePinhole's missing-entry and backend-failure ordering. The existing GNU89 result-policy regression covers `-2`, `-1`, `-42`, zero and positive values.
- Parent main: `245cc4ac54c77bd40eb2c4cd42c6db3bf218cf39`. Exact-head MiniUPnP regression, nft default/strict IGDv2 build and XY-C1 validation are required; no fresh result is claimed yet.
- THIS COMMIT.

---

## 2026-12-23 — Fail closed when GetPinholePackets lookup fails

- `GetPinholePackets()` previously serialized a successful response with the default packet count of zero whenever `upnp_get_pinhole_info()` returned a negative result. Its legacy error branch was disabled with `#if 0` and referenced an unrelated variable, so missing UIDs and backend failures were silently represented as zero packets.
- The backend contract documents `-2` as NOT FOUND and other negative values as internal/backend errors. Added a tested result mapper: nonnegative results continue, `-2` returns SOAP 704 `NoSuchEntry`, and other negative results return SOAP 501 `ActionFailed`. The handler now returns before peer verification or success serialization for every error.
- Added GNU89 policy regression cases for success, missing UID, generic errors and the unsupported-backend `-42` result; the MiniUPnP config workflow source contract pins error ordering before verification and response generation.
- Parent main: `ce926e72aab7bc97199c72d8579352f4b040a2dd`. Exact-head MiniUPnP regression, native nft default/strict IGDv2 build and XY-C1 validation are required. No CI or firmware result is claimed before those runs complete.
- THIS COMMIT.

---

## 2026-12-23 — Correct PID 1 setsid source-contract target

- Process-lifecycle run #51455826534 on `c9fa20fb4118ace0ecd45b88fd31cfc6f1148903` failed in the newly added static checker: PID 1 session setup is inside `init_main_loop()`, not a function named `init_router()`. The earlier source/regression steps in that job passed; this was a checker target error, not a production C test failure.
- The checker now parses `init_main_loop()`, requires both `init_router_result_from_setsid()` call sites, and verifies that the EPERM branch's session-identity predicate is nested in the first result call before the ordinary error path. Recovery-shell setsid checks remain separate. Production C is unchanged.
- Parent main: `187a5464d965cf30784d8a0a05d297de05c02dfb`. The failed run remains recorded as FAIL; validate the new checker on a fresh exact-head process-lifecycle run.
- THIS COMMIT.

---

## 2026-12-23 — Pin PID 1 and recovery-shell setsid failure handling

- Reviewed every `setsid()` call in `init.c`: the recovery-shell child checks the call, captures errno (falling back to EIO), propagates console setup failure to `run_shell()`, and exits before executing the shell; PID 1 captures errno and tolerates EPERM only after verifying both process-group and session identity match its PID. No unchecked setsid call was found.
- Added a process-lifecycle source contract that parses `init_console()`, `run_shell()` and `init_main_loop()` and pins both setsid call sites, errno/error ordering, the verified PID 1 EPERM exception, and recovery-shell abort behavior. Existing GNU89 policy tests already cover the pure result/identity matrix.
- Parent main: `ddcbcc8cea019c2d5f2cd743477a8a992831d3d5`. Exact-head process-lifecycle regression and XY-C1 firmware validation are required; this is a regression-coverage change, not a new source behavior change.
- THIS COMMIT.

---

## 2026-12-23 — Compile the RemoteHost resolver in strict IGDv2 mode

- The native nftables build exercised the default IGDv1 configuration, but the new SOAP resolver's DNS-hostname branch and strict required-argument checks are guarded by `IGD_V2` and `UPNP_STRICT`. A default-only target build would leave those paths uncompiled.
- Extended the complete native nftables miniupnpd build job to compile both the default target and a fresh `CONFIG_OPTIONS="--igd2 --strict"` target, explicitly checking that `SUPPORT_REMOTEHOST`, `IGD_V2` and `UPNP_STRICT` are generated before the second compile.
- Parent: `808385d37d1c915647c25a87d9b0121e8088254a`. The new exact-head Actions run must pass both complete builds; no new build result is claimed yet.
- THIS COMMIT.

---

## 2026-12-23 — Reject missing required SOAP NewRemoteHost arguments in strict mode

- Both `AddPortMapping` and IGD-v2 `AddAnyPortMapping` previously treated a missing `NewRemoteHost` argument as wildcard because the normalizer accepts null for legacy non-strict callers. In strict UPnP mode the argument itself is required; an explicit empty string represents the wildcard.
- Added strict-mode required-presence checks before normalization/backend rule creation in both mapping handlers. The existing `miniupnpd_soap_required_text_present()` regression already pins NULL as absent and the empty string as present. The MiniUPnP workflow source contract now asserts that strict presence validation precedes RemoteHost normalization.
- Parent: `4f14dd16ed884de6142fb2d520dc6c6f9c963f2c`. Exact-head MiniUPnP and XY-C1 validation are required; this commit does not claim new CI results.
- THIS COMMIT.

---

## 2026-12-23 — Normalize UPnP wildcard RemoteHost before backend rules

- Review across both MiniUPnP backends showed the legacy iptables backend treats `*` as wildcard, but the nftables backend sends every nonempty RemoteHost through `inet_addr()`. The preceding validation accepted the legacy `*` token outside strict mode without converting it, which could turn the intended wildcard into the all-ones IPv4 address in nft rules.
- Added a tested `miniupnpd_soap_normalize_remote_host()` policy. Empty/null and permitted legacy `*` values normalize to the canonical empty wildcard; valid IPv4 literals are preserved; malformed values remain rejected. The SOAP resolver now uses this helper before the firewall backend and tests pin both the normalized value and unchanged output on invalid input.
- Exact parent: `ad16914083253281f85cb9ea83445b4457f937bd`. Exact-head MiniUPnP compile/regression and XY-C1 validation are required; no successful build is claimed until their results complete.
- THIS COMMIT.

---

## 2026-12-23 — Correct SOAP RemoteHost validation pointer types and policy integration

- The first exact-head MiniUPnP native nft build exposed a compile-time type error: `AddPortMapping()` stores `NewRemoteHost` as `char *`, whereas the resolver intentionally updates it through a `const char **`. The caller only reads this parsed value; mark the local pointer const to match the AddAny handler and preserve the resolver API.
- Route the resolver's wildcard/IPv4 decision through `miniupnpd_soap_remote_host_is_ipv4_or_wildcard()`, the same predicate covered by the isolated regression tests. Keep the static resolver compiled only when `SUPPORT_REMOTEHOST` is enabled, and free any unexpected resolver answer allocated on an error return.
- Exact parent: `2680667c94ce3f4c7ea3d6baf45eb410e2556135`. Previous exact-head native nft build step failed at the incompatible pointer argument; no MiniUPnP integration/build pass is claimed until the corrected exact-head run succeeds.
- THIS COMMIT.

---

## 2026-12-23 — Validate UPnP SOAP RemoteHost before IPv4 firewall rule creation

- The MiniUPnP 2.0 SOAP `AddPortMapping` and IGD-v2 `AddAnyPortMapping` handlers passed `NewRemoteHost` directly to the redirect backend when built with `SUPPORT_REMOTEHOST`. The netfilter backend parses that value with legacy `inet_addr()`; malformed text can therefore be accepted as an unintended `INADDR_NONE` match instead of being rejected as an invalid SOAP argument.
- Added explicit boundary validation: null/empty wildcard values remain valid; literal addresses must pass `inet_pton(AF_INET)`; legacy `*` is accepted only outside strict mode. IGD-v2 additionally validates RFC 1035 hostname labels and resolves the host to an IPv4 value before backend insertion.
- Added GNU89 policy tests for wildcard/literal/malformed IPv4 forms and DNS label boundaries; the MiniUPnP workflow source contract now verifies both mapping handlers validate before calling `upnp_redirect()`.
- Parent main: `1d11bd813c391db75e34b81ac5dfb76ee3887319`. Exact-head MiniUPnP regression and XY-C1 firmware validation are required; no runtime or hardware result is claimed yet.
- THIS COMMIT.

---

## 2026-12-23 — Align HTTPD firewall checker with mode-aware Lightweight Filter validation

- Exact-head HTTPD run #51452763329 on `d4c63c2a9bb43a3ae5076d507f750d07c42d6c4c` passed the credential, route, upload, archive and URL-filter checks, then failed in its combined source checker because it still searched for the old `if (!firewall_icmp_type_is_safe(icmp_ptr))` branch. The LWF builder now assigns the validator result and routes unsafe deny-list entries through `firewall_lw_filter_invalid_value_status()` and the staged-restore failure path.
- Updated the HTTPD workflow's duplicate firewall source contract to verify validation → mode-aware status → errno/failure → rule emission order, the shared helper semantics, and all five checked LWF fields. No production C changes in this checker-only correction.
- Parent main: `d4c63c2a9bb43a3ae5076d507f750d07c42d6c4c`. Firewall Startup Stability #51452763342 PASS; HTTPD exact-head rerun and XY-C1 #51452763322 remain required.
- THIS COMMIT.

---

## 2026-12-23 — Preserve Lightweight Filter deny-list rules on malformed values

- `include_lw_filter()` silently skipped invalid OTHER protocol numbers, TCP flags/ports and ICMP type tokens. In allow-list mode the terminal DROP means skipping an invalid allow rule remains restrictive. In deny-list mode those same `continue` paths silently removed configured DROP rules and could allow traffic the user intended to block.
- Added a mode-aware policy: malformed allow-list entries remain inactive; malformed deny-list entries now return `EINVAL` through `firewall_lw_filter_read_failure()`, causing the IPv4 firewall builder to abort staged restore and retain the previous ruleset. Existing source/destination address handling remains unchanged because it already broadens invalid deny-list ranges and refuses unrestricted allow-list entries.
- Added GNU89 policy tests for both modes and updated the firewall NVRAM/source checker to enforce all five field-validation error paths.
- Parent main: `5b51795ae4aaf586521270910a73fa7317a62277`. Exact-head Firewall Startup Stability and XY-C1 Actions are required.
- THIS COMMIT.

---

## 2026-12-23 — Reject nonempty scheme-only URL filter entries

- Review of the new fail-closed URL keyword validation found a normalization edge case: `include_webstr_filter()` strips a leading `http://`/`https://` before checking the value. A stored nonempty entry such as `https://` therefore became empty, passed the empty-row policy and was silently skipped.
- Added `firewall_url_filter_normalized_value_status()`: genuinely empty UI rows remain no-ops, valid scheme-prefixed domains are accepted, but a nonempty original value that normalizes to empty returns `EINVAL`. The production builder now uses the helper before reaching the zero-length no-op branch.
- Added GNU89 regression assertions for empty input, valid http/https normalization, scheme-only inputs and invalid capacity/arguments. Updated Firewall Startup Stability and HTTPD source contracts.
- Parent main: `124b33ffe92e4f4737b7860f74aa3d9766274749`. Exact-head source, regression and firmware validation are required; no runtime or hardware result is claimed yet.
- THIS COMMIT.

---

## 2026-12-23 — Align HTTPD firewall URL checker with fail-closed policy

- Exact-head HTTPD Authentication and Security run #51451612219 on `aff5b016ce1e6b6d29e23dfe23b9ac1b59d9697a` failed at the shared Python source checker line 945. The checker still required the old direct `firewall_url_filter_value_is_safe(filterstr)` branch; production had moved to the new status-returning API to reject malformed or oversized URL reject-list entries and abort staged rule publication.
- Updated the checker to require `firewall_url_filter_value_status()`, nonzero-status errno propagation, and the existing failure return before length processing or append. It also pins EINVAL/E2BIG handling. This is checker-only; production URL behavior remains in `0ff1c2dac150964308b0d5e468562e3c62618fbe`.
- Parent main: `aff5b016ce1e6b6d29e23dfe23b9ac1b59d9697a`. Firewall Startup Stability run #51451612236 on `aff5...` PASS. The new HTTPD and XY-C1 exact-head runs are required.
- THIS COMMIT.

---

## 2026-12-23 — Bound Lightweight Filter workflow check to its own reader

- Exact-head Firewall Startup Stability run #51451112578 on `6625e0f653e2c57707dded8e4062aad7e5f0610a` failed at Python source-checker line 847. Earlier C regressions passed; downstream firewall helper tests were skipped.
- The checker extracted `timematch_lw_filter_conv()` through `iprange_ex_conv()`, unintentionally including the adjacent `firewall_read_mac_filter_schedule()` function and counting both readers' checked copies. The Lightweight Filter reader contains two checked copies; the MAC reader is checked separately. End the source slice immediately before the MAC helper.
- Production source is unchanged by this checker correction. The schedule hardening is in `ccb92ace24b41da8f47a734e2a19d3047d34ecf4`; the URL keyword fail-closed correction is in `0ff1c2dac150964308b0d5e468562e3c62618fbe`.
- Parent main: `0ff1c2dac150964308b0d5e468562e3c62618fbe`. The Firewall Startup Stability run #51451464134 on `0ff1...` was still in progress; exact-head firewall and XY-C1 validation are required for the new checker SHA.
- THIS COMMIT.

---

## 2026-12-23 — Abort firewall publication for malformed URL-filter keywords

- `include_webstr_filter()` silently skipped URL keywords containing control/quote/backslash characters and values too large for its 256-byte rule buffer, then reported success. Because these are REJECT-list entries, skipping a malformed or oversized stored keyword could remove an intended URL block while publishing the rest of the filter. The builder now returns `EINVAL` or `E2BIG` through the existing staging-failure path; the prior firewall table is retained rather than publishing an incomplete reject list. Empty UI rows remain harmless no-ops.
- Added a testable `firewall_url_filter_value_status()` policy for syntax and destination capacity, with boundary/invalid-input assertions. Extended the exact firewall workflow source checker to require validation and abort instead of skip.
- Parent main: `6625e0f653e2c57707dded8e4062aad7e5f0610a`. Exact-head Firewall Startup Stability and XY-C1 results remain required.
- THIS COMMIT.

---

## 2026-12-23 — Align firewall schedule source checker with fail-closed bounds

- Exact-head Firewall Startup Stability run #51450796853 on `ccb92ace24b41da8f47a734e2a19d3047d34ecf4` failed at its first static source-check step before any C regression compiled or ran. The separate `scripts/check_firewall_ip_nvram_status.py` still asserted that lightweight and MAC schedules must return inactive for oversized fields; this was stale after the deliberate `E2BIG` fail-closed behavior change in the preceding commit.
- Updated that checker to require ordered checked-copy/error handling for both readers, and to require the oversized date/time test cases. Clarified the corresponding test comment. This is a checker-only correction; the exact source SHA still needs fresh Firewall Startup Stability and XY-C1 Actions.
- Parent main: `ccb92ace24b41da8f47a734e2a19d3047d34ecf4`. The previous XY-C1 run #51450796584 was still in progress at last observation; no firmware PASS is claimed.
- THIS COMMIT.

---

## 2026-12-23 — Reject oversized firewall schedules without disabling filters

- The checked schedule-copy helper treated values too large for its bounded destination as success after clearing the destination. URL filtering then treated the schedule as inactive; the lightweight-filter reader returned inactive directly; and the MAC reader replaced the oversized value with an empty string. In MAC deny-list mode that skipped the configured DROP entry. Oversized schedule data now returns `E2BIG`; URL, lightweight-filter and MAC readers share the checked-copy path and abort staged rule publication instead of silently weakening the requested policy. Missing keys retain legacy defaults, while present-empty and short malformed values keep their existing inactive semantics.
- Added GNU89 regression assertions for oversized date/time values and destination-capacity failure, including the no-partial-copy guarantee. Extended the firewall startup workflow's production source checker to require the checked-copy/error path for all three schedule readers and the `E2BIG` regression.
- Parent main: `05c468accdfd1dc77be454afff8b834323faf86f`. Exact-head firewall Actions and XY-C1 validation are required; no firmware or hardware result is claimed for this change.
- THIS COMMIT.

---

## 2026-12-23 — Correct MiniUPnP export checker assertion style

- The exact-head options workflow #51447770803 on `32b9e3ec17d9ae14d01ec732180c63c0bbb86ffb` completed both config compile/run/source checks and the permission parser GNU89 ASan/UBSan compile/runtime. Its final source checker failed immediately with `NameError: name 'require' is not defined`: I added assertions using a helper name not defined in this checker. The production source restoration itself is not implicated; the check must use Python's existing `assert` style.
- Converted those three newly added matcher/enforcement/list-writer checks to explicit assertions. The firmware workflow #51447771024 was still in early dependency setup when last polled; it must be checked after the new source/checker head is pushed.
- Parent main: `32b9e3ec17d9ae14d01ec732180c63c0bbb86ffb`. No successful XY-C1 firmware build is claimed.
- THIS COMMIT.

---

## 2026-12-23 — Restore MiniUPnP permission enforcement exports

- The XY-C1 cross-build for parent `77817e3df58703e79ff0f7bc3b692494a175a4b5` exposed a production regression missed by the isolated parser harness: linking `miniupnpd` failed with undefined references to `check_upnp_rule_against_permissions` from `upnpredirect.o` and `natpmp.o`. Inspection showed the previous parser replacement had overwritten the whole `upnppermissions.c` translation unit, dropping the permission matcher, enforcement entry point and optional miniupnpdctl list writer.
- Restored the complete upstream translation unit from pre-parser commit `408cab16ec74894f956ce952adda6aa7908ce0bc`, then replaced only `read_permission_line()` with the validated policy wrapper and included the new policy header. Extended the production source checker to assert the matcher, enforcement export/default behavior and optional list writer remain present, preventing another parser-only test from overlooking lost link symbols.
- The parent exact-head build #51446285430 failed at the miniupnpd link stage; the relevant linker output names `check_upnp_rule_against_permissions` as undefined. The current parent also has a separate shared PID ctype safety commit. Fresh config/permission tests and XY-C1 link/build validation are required on this correction SHA.
- THIS COMMIT.

---

## 2026-12-23 — Make legacy PID numeric parsing ctype-safe

- Reviewed the legacy BusyBox-compatible numeric helpers in shared `pids.c`. Both `bb_strtou()` and `bb_strtoull()` passed the first input byte directly to `isalnum()`; `handle_errors()` did the same for the first unconsumed byte. High-bit bytes stored in signed `char` therefore violated the ctype contract and could trigger undefined behavior. The two public helpers also dereferenced a NULL argument before the libc conversion routine could reject it.
- Added one shared ctype wrapper that converts to `unsigned char`, used it for all three decisions, and made NULL initial arguments fail through the existing `ERANGE` path. Added a GNU89 ASan/UBSan regression for ASCII alphanumerics, punctuation, NUL and a high-bit byte, plus source/callsite assertions in the existing procps scanner checker.
- Parent main: `02fc6ac32ab8d16480b32d38b75c099897d6eb0d`. MiniUPnP permission/config parser CI on this exact parent passed in #51446285536; NVRAM transaction #51446285471 and process-lifecycle source inventory #51446285599 also passed on the same SHA. XY-C1 firmware build #51446285430 was still at the Build XY-C1 step when polled; TRX verification and artifact upload were pending.
- The existing `shared-pids-procps-scan.yml` already filters `pids.c`, `pids_scan_policy.h` and its test/checker for both push and pull_request, so no redundant workflow modification is needed. This new source slice requires its own exact-head Actions run.
- THIS COMMIT.

---

## 2026-12-23 — Simplify MiniUPnP permission parser source checks

- Exact-head run #51446018024 on 0d6b4f934972bb34aeb1c3eaa5d545380c73dc12 failed at the final permission source checker. The previous checker commit attempted to remove comments with a double-escaped regular expression, so it still saw the word atoi() in the policy header's explanation.
- Removed the function names from that explanatory comment and removed the unnecessary regex entirely. The checker now inspects the real policy source directly; the unsafe-token assertions still reject actual atoi/ctype misuse.
- The same exact run's config-line compile/runtime/source checks and permission parser GNU89 ASan/UBSan compile/runtime all passed. Only the final static source checker failed. This commit needs a fresh exact-head full workflow.
- Parent main: 0d6b4f934972bb34aeb1c3eaa5d545380c73dc12. Firmware build and physical-router validation are not claimed.
- THIS COMMIT.

---

## 2026-12-23 — Ignore prose comments in permission parser source check

- Exact-head MiniUPnP run #51445746625 on f6876056fe9501e287ef90c4f405bcbbbb4ec9ca passed the configuration compile/runtime/source checks and permission parser GNU89 ASan/UBSan compile/runtime. The permission source checker then failed because its no-atoi assertion matched the explanatory comment in the policy header, not a callable expression.
- Updated the checker to strip C comments before auditing parser expressions. The wrapped CIDR helper marker was already corrected in the preceding commit. Fresh exact-head validation is required.
- Parent main: f6876056fe9501e287ef90c4f405bcbbbb4ec9ca. Firmware and physical-router validation are not claimed here.
- THIS COMMIT.

---

## 2026-12-23 — Fix permission parser source checker for wrapped helper call

- Exact-head MiniUPnP run #51445531091 on 79768899f8642659d850a67385af1a2a91360673 passed config compile/runtime/source checks and permission parser GNU89 ASan/UBSan compile/runtime. Its final permission source/caller checker failed because the checker expected the CIDR helper call and argument on one physical line, while production source deliberately wraps the call.
- Changed that assertion to pin the stable argument fragment independent of formatting. The earlier 0445e64 check run #51445337865 failed only because push/PR path lists diverged; commit 7976889 restored identical lists. The next SHA must rerun the full workflow.
- Parent main: 79768899f8642659d850a67385af1a2a91360673. No firmware build or physical-router validation claimed.
- THIS COMMIT.

---

## 2026-12-23 — Restore MiniUPnP permission parser push/PR workflow filters

- The workflow update in 0445e64 accidentally removed the pull_request path list while deduplicating the push/PR entries, leaving only push coverage. Restore a complete, identical focused path set for both events; keep the single new policy-header harness and source/caller checker and keep the redundant extraction runner removed.
- Exact-head run #51445337865 on 0445e64 was still in progress at this checkpoint; the correction has its own fresh workflow run. The prior exact run #51444965211 had the permission harness compile failure (enum/int -Werror); commit 0445e64 fixes that test compile issue, but a PASS is not yet claimed.
- Parent main: 0445e64ad327952e1ba5975c4532ba7fdbef0dc3. No firmware build or physical-router test is claimed.
- THIS COMMIT.

---

## 2026-12-23 — Repair permission parser regression build and consolidate tests

- Exact-head MiniUPnP config run #51444965211 on 78d13d6839db899b266f13f329337db40eb45cf7 passed the existing config whitespace regression, then failed while compiling the new permission-policy harness: the anonymous enum was compared directly with an int under -Werror. No permission test executed on that SHA; this was a test compile failure, not a production-parser failure.
- Fixed the enum comparison and replaced a whole-struct padding-sensitive memcmp assertion with explicit field checks for the no-partial-publication guarantee. Tightened IPv4 token validation to preserve the legacy numeric/dotted inet_aton syntax while refusing hexadecimal notation. Removed the duplicated alternate runner/checker left by the parallel parent commit and deduplicated workflow path filters/steps.
- Parent main: 78d13d6839db899b266f13f329337db40eb45cf7. Fresh exact-head config workflow is required. Firmware build and physical-router validation are not claimed.
- THIS COMMIT.

---

## 2026-12-23 — Harden MiniUPnP permission rule numeric parsing

- read_permission_line() accepted configuration-backed UPnP permission rules but used atoi() for ports and CIDR prefix fields, accepted valid numeric prefixes without checking complete tokens, and passed plain potentially signed char values to ctype. Numeric overflow could wrap port ranges; an empty or oversized CIDR prefix was accepted as zero/invalid data and could lead to an unsafe shift. A keyword such as allow80 was also not token-delimited.
- Replaced the parser body with a shared strict policy helper that bounds decimal conversion before multiplication, requires complete fields/ranges and keyword separators, rejects empty/out-of-range CIDR prefixes and trailing tokens, and applies unsigned-char ctype inputs. It parses into a temporary struct upnpperm and publishes the record only after the full line is valid.
- Added GNU89 ASan/UBSan tests for valid legacy forms, max/min ports, CIDR and dotted masks, overflow, empty/oversized prefixes, reversed/partial ranges, malformed address and suffix cases, keyword boundaries, trailing input, high-bit bytes, and no-partial-publication behavior. Extended the existing MiniUPnP config workflow with path filters, runtime test and production caller/source contract checker.
- Parent main: `a9ba1a7412ccf7ef8077fc222d49ed03c4833ff2`. Exact-head Actions have not run yet. Firmware build and physical-router validation are not claimed.
- THIS COMMIT.

---

## 2026-12-23 — Make UPnP permission rules fail closed on numeric overflow

- `read_permission_line()` parsed external/internal port ranges and CIDR prefixes with `atoi()`, then checked only the upper bound. Decimal overflow is undefined and can wrap into an apparently valid small/negative value; malformed or incomplete ranges could also pass empty `atoi()` input as zero. The old parser additionally passed signed non-ASCII bytes to `isspace()`/`isdigit()` and accepted hidden trailing tokens.
- Replaced the permissive scanner with exact four-token parsing, bounded `strtoul()` conversion, strict 0–65535 port ranges, 0–32 CIDR checks, validated IPv4/dotted masks, exact action tokens and unsigned-char ctype calls. Documented no-mask host, CIDR and dotted-mask formats remain supported.
- Added a GNU89 ASan/UBSan regression that extracts and compiles the production parser; covers documented rules, ranges, whitespace, overflow, incomplete/malformed tokens, trailing fields, null arguments and high-bit bytes. Extended MiniUPnP config workflow push/PR path filters and regression steps.
- Config-line input workflow exact run #51443936565 PASSed on `0b8669d156a309e3fcadbf77a2dae002fbc8b166`; the same source/config test suite was green on descendant `408cab16ec74894f956ce952adda6aa7908ce0bc` run #51443974789. Firmware build and physical-router validation are not claimed.
- THIS COMMIT.

---

## 2026-12-23 — Reject embedded NUL in MiniUPnP configuration lines

- `661b8930a58af0d74b275ef485b1fb66387f4102`: replaced the bounded `fgets()/strchr()` line reader with a byte-counted `fgetc()` loop. The reader drains and rejects embedded-NUL physical lines, preserving alignment for the next configuration line; overlong lines remain drained and rejected.
- Added a regression for embedded NUL followed by a valid line, and for an embedded-NUL final line without a trailing newline.
- MiniUPnP options parser whitespace and pointer safety: run 51443501538, completed/failure, SHA undefined.
- MiniUPnP select descriptor bounds regression: run 51443501142, completed/success, SHA undefined.
- MiniUPnP network and lease text input safety: run 51443501361, completed/success, SHA undefined.
- MiniUPnP NFQUEUE SSDP packet framing regression: run 51443501384, completed/success, SHA undefined.
- MiniUPnP SSDP M-SEARCH header bounds regression: run 51443501005, completed/success, SHA undefined.
- MiniUPnP UDP datagram receive framing regression: run 51443501153, completed/success, SHA undefined.
- 802.1x event-loop, descriptor and RADIUS safety: run 51443501007, completed/success, SHA undefined.
- AI handoff documentation contract: run 51443501147, completed/success, SHA undefined.
- Process lifecycle inventory - 661b8930a58af0d74b275ef485b1fb66387f4102: run 51443501036, completed/success, SHA undefined.
- HTTPD Authentication and Security Regression: run 51443501549, completed/success, SHA undefined.
- XY-C1 Firmware Validation: run 51443501085, in_progress/no conclusion, SHA undefined.
- NVRAM transaction boundary audit: run 51443501212, in_progress/no conclusion, SHA undefined.
- Firmware/hardware validation not claimed.
- Documentation checkpoint to follow in one atomic commit.

---

## 2026-12-23 — Align config line regression with newline-stripped reader

- Exact-head run #51443501538 on `661b8930a58af0d74b275ef485b1fb66387f4102` failed only in `test_config_read_line_rejects_and_drains_overlong_input`: after the overlong line was drained, the following `ok\n` line was returned as `ok` (the reader intentionally consumes the delimiter), but the older fixture still expected `ok\n`. Corrected the assertion to match the helper contract. All compilation and preceding workflow suites on that SHA passed; the config runtime failure is being revalidated on this exact follow-up.
- THIS COMMIT.

---

## 2026-12-23 — Reject embedded NUL in MiniUPnP configuration

- The previous bounded-reader wrapper still delegated line collection to `fgets()`. A config line containing an embedded NUL could hide the newline from string functions and make the parser treat a truncated prefix as the complete option. Replaced it with a byte-wise stdio line reader that always consumes the complete physical line, rejects embedded NUL and overlong input, and never exposes a rejected suffix as a new directive.
- Regression now covers embedded NUL followed by a valid next line, plus normal/final lines, exact capacity, overlong draining, read errors and invalid arguments. Production reader no longer performs a second newline strip.
- Exact-head config validation #51442983616 PASS on `b2049ab8632bd170c2cbe8cf1902af1ac8378c87` after the checker-literal correction: GNU89 ASan/UBSan compile, execution and source-trigger contract all succeeded. That run also exercised the allocation-abort and bounded-line implementation before this NUL-specific refinement.
- THIS COMMIT.

---

## 2026-12-23 — Reject truncated MiniUPnP config lines

- `readoptionsfile()` used `fgets()` directly with a 1024-byte buffer. A longer physical line was silently split and its suffix parsed as an independent option or permission rule; a long comment could therefore expose a valid-looking directive from its tail. Added a bounded line reader that accepts normal, exact-buffer-boundary and final unterminated lines, drains and rejects an overlong line, and propagates mid-line I/O failures through the same cleanup path.
- Added GNU `fopencookie` regression cases for normal/final lines, the exact boundary, overlong-line draining, read errors and invalid arguments; source checker enforces that production config reading uses this helper. The initial runner encoding doubled C newline escapes in the new fixtures/helper; the literals were corrected, then the first exact-head run #51442775324 failed only because this checker assertion itself encoded a newline instead of a backslash-n token. The checker literal is now corrected; the production regression executable compiled and passed before the checker step.
- Prior allocation-failure correction `8e9e7d990f7f0e2e4bba14ecda1f4ab5cf6854a0` is currently under exact-SHA MiniUPnP config validation run #51442328759; re-fetch its final outcome. No firmware or hardware result is asserted.
- THIS COMMIT.

---

## 2026-12-23 — Abort MiniUPnP config loading on allocation failure

- `readoptionsfile()` logged allocation failures for permission rules, PCP DSCP entries, option descriptors and option-value storage but continued parsing and eventually returned success. That could silently apply an incomplete configuration, including an incomplete permission list. Every failed `realloc()` now exits the read loop, closes the stream, and routes through cleanup that discards all partial option/permission/DSCP state before returning failure.
- Extended the existing source contract to cover all four dynamic-allocation sites and the common abort/cleanup gate. The focused GNU89 ASan/UBSan stream-failure tests remain in the same config-line workflow.
- Prior partial-read fix `5df216fd84d93028eea84c10ee1dca18995a41fb` exact workflow #51441900371 PASS: GNU89 sanitizer compile, stream/whitespace regression and production source-trigger checker all succeeded on exact head `5df216fd84d93028eea84c10ee1dca18995a41fb`.
- THIS COMMIT.

---

## 2026-12-23 — Reject partial MiniUPnP configuration reads

- `readoptionsfile()` previously treated an I/O error from `fgets()` as ordinary EOF and ignored `fclose()` failure, then returned success with only the prefix of options and UPnP permission rules. The reader now checks both stream state and close status, and discards all partially accumulated options/permission state before returning failure.
- Added a GNU `fopencookie` regression for clean EOF, injected read error, injected close error and a null stream. The existing config-line workflow builds this test under GNU89 with ASan/UBSan and now checks the production reader's cleanup contract.
- Prior LAN parser correction source `c419344d73214f7481db59feb38bc92369345518` and exact-head MiniUPnP config run #51441145160 on `6226bd72b05ae230ccf7aada1b02a8ba952b8d1a` PASSed after the extracted parser harness added its missing `<stdlib.h>` declaration. No firmware artifact or physical-router check is claimed.
- THIS COMMIT.

---

## 2026-12-23 — Reject malformed multi-external LAN IPv4 configuration

- `parselanaddr()` had an external-address token loop that tested the first token byte instead of the current byte, so it consumed the rest of the option value. More importantly, an overlong or malformed explicit external IPv4 only printed a diagnostic and still returned success; callers then inserted a LAN record whose external address remained `INADDR_ANY`. The parser now reads exactly one token, bounds-checks it, rejects invalid IPv4 and unexpected trailing tokens, while preserving the supported no-external-address case. All address, interface-name and netmask ctype calls also convert inputs to unsigned char, removing signed-char undefined behavior for non-ASCII bytes. The first exact-head workflow #51440527379 exposed a test-only compile failure (`atoi` undeclared under `-Werror`) because the extracted production function needs `<stdlib.h>`; that required declaration is now included.
- Added a GNU89 ASan/UBSan regression that compiles the production parser and exercises valid, absent, malformed, oversized, trailing-token and high-bit bytes in the LAN address, mask and external-address fields. Added a source contract and both scripts to the MiniUPnP config workflow filters and steps.
- Previous NAT-PMP response regression exact-head checks on `fa3169ffa211af472c8304d7f00a6a0a70fd64d6`: MiniUPnP config #51439220737 PASS and NFQUEUE SSDP #51439220751 PASS. XY-C1 firmware validation for production source `e3c94793bc1f539097b25a4505f5aba5cb34012d` remained pending at last observation; this parser correction is independent. No firmware artifact or physical-router test is claimed.
- THIS COMMIT.

---

## 2026-12-23 — Reject zero external IPv4 in multi-LAN NAT-PMP responses

- In `MULTIPLE_EXTERNAL_IP`, `parselanaddr()` zero-initializes each LAN record; an omitted or invalid external address can therefore leave `ext_ip_addr` as `INADDR_ANY`. The response helper previously treated a matching subnet as success and copied that zero address. It now returns NAT-PMP Network Failure with a cleared address when the matching LAN record has no usable external IPv4.
- Added a production-helper regression for a matching LAN subnet with an unset external address and strengthened the source contract. The existing MiniUPnP workflow already watches all four changed paths; no workflow expansion is needed.
- Parent main `50e1bf922283b9ca92b27b999269e6e5beb30933`: MiniUPnP config regression #51438304450 PASS and HTTPD #51438304277 PASS. The preceding source `ed30ebea20a13cbba2b2428e7928558c72d70b8d` has XY-C1 validation #51438055627 still in progress. Its earlier MiniUPnP config run #51438055662 failed because the multi-external fixture was mistakenly declared with C-style `const`; the declaration was fixed in `1e5940c`, and the successful fixture was initialized in `50e1bf9`. The first exact-head MiniUPnP run #51438919044 FAILED only in the new MULTIPLE_EXTERNAL_IP test harness: its standalone prelude omitted `<syslog.h>`, so `syslog()` and `LOG_ERR` were undeclared under `-Werror`. The ordinary NAT-PMP regression passed before that second compile. Follow-up adds the missing production dependency and reruns the exact workflow. XY-C1 #51438919163 and NVRAM audit #51438919258 are still in progress; no TRX/artifact or physical-router result is claimed.
- THIS COMMIT.

---

## 2026-12-23 — Restore the required active-task handoff section

- Exact docs-head AI handoff validation #51435063621 failed with `handoff missing required section: ## Active task`. The new handoff had accurately summarized completed work and the pending XY-C1 boundary but had omitted the validator's mandatory heading. Restore the heading with the exact pending build and independent-work scope; do not change the source status.
- The docs size guard #51435063648 PASS. Roadmap remains below its 131,072-byte limit (128,428 bytes at the checkpoint).
- XY-C1 #51434224345 for source `e41bf05798564b6dcfa8a7daa3c64b6df70ba598` remains IN_PROGRESS at last poll: Build step 55 running; TRX verification step 56 and artifact upload step 57 pending.
- THIS COMMIT.

---

## 2026-12-23 — Preserve the SIT endpoint route until tunnel deletion succeeds

- Production fix `e41bf05798564b6dcfa8a7daa3c64b6df70ba598`: `start_sit_tunnel()` no longer deletes its owned IPv4 endpoint route before attempting to remove the old SIT tunnel. A failed tunnel deletion now leaves the existing tunnel, route and ownership record intact for retry; if the tunnel is already absent, orphan cleanup remains available.
- Regression checker #51434224985 initially failed on a call-count assertion that matched both the function call and a comment; test-only `c38b9415fd97db298bbb9dc0c6cb75d4e02be9da` tightened it to count the call statement. WAN DHCP #51434224219 and WAN route #51434224301 initially failed on stale route-before-tunnel-delete assumptions. Commit `304643df92cad5e53777545e961d920b3eec0064` updated those checks to require presence probe → tunnel deletion → owned route cleanup → new tunnel creation.
- Exact follow-up checks on `304643d`: WAN route #51434702708 PASS, WAN DHCP callback #51434702678 PASS, HTTPD #51434702714 PASS, AI handoff #51434702850 PASS, workflow-size guard #51434702762 PASS. IPv6 service-type #51434468721 PASS on `c38b941`.
- XY-C1 firmware validation #51434224345 for source `e41bf05` remains IN_PROGRESS; latest observed Build step 55 remained running, with TRX verification step 56 and artifact upload step 57 pending. No firmware artifact or physical-router result is claimed.
- Related completed work this period: MAN NVRAM snapshot teardown fail-closed (`a8b361a`); disabled IPv6 cleanup delegated through WAN callbacks (`ecb912f`, `a5a7caf`); PCP MAP NAT response keeps the selected external port (`29989b6`, with final exact-head MiniUPnP config #51433529519 and nft callback #51433529620 PASS).
- THIS COMMIT.

---

## 2026-12-23 — Restore the end-of-session handoff checkpoint required by CI

- The AI handoff workflow for parent `a850159131e5039b0e9246de1e6926acbab77678` failed because `SESSION_HANDOFF.md` omitted the exact required `Before context exhaustion` checkpoint phrase. The mandatory checkpoint heading and primary phrase are present; restore the final checkpoint requirement without changing source files.
- Frozen backup verified unchanged at `72f4f157a084f8184b9597ca5bf334b8080e5807`.
- Exact-parent push Actions observed during this check: MiniUPnP NFQUEUE SSDP packet framing regression: completed/success (#51428828743); MiniUPnP select descriptor bounds regression: completed/success (#51428828686); MiniUPnP options parser whitespace and pointer safety: completed/success (#51428829197); MiniUPnP SSDP M-SEARCH header bounds regression: completed/success (#51428828943); MiniUPnP network and lease text input safety: completed/success (#51428828744); MiniUPnP UDP datagram receive framing regression: completed/success (#51428828862); 802.1x event-loop, descriptor and RADIUS safety: completed/success (#51428828725); AI handoff documentation contract: completed/success (#51428828750)
- THIS COMMIT.

---
## 2026-12-23 — Complete the cross-session context-exhaustion handoff rule

- The first correction of the AI handoff validator failure added the required checkpoint-conditional sentence, but exact-head run #51428464235 then exposed a second literal contract: `SESSION_HANDOFF.md` must contain `Before context exhaustion`. Added the explicit execution-and-handoff requirement rather than treating the checkpoint as docs-only.
- Source SHA `a8b361aa8c6aff977a22e34c32e406653130aff7` is host-CI PASS for WAN teardown #51427461795, WAN route #51427461718, WAN DHCP #51427461750, WAN IPv4 #51427461690, AP/router #51427461849, process #51427461687, process inventory #51427461717, HTTPD #51427461595 and NVRAM #51427461807. XY-C1 #51427461746 remains IN_PROGRESS.
- No TRX/artifact or physical-router test is claimed.
- THIS COMMIT.

---

## 2026-12-23 — Restore the exact AI handoff checkpoint contract

- Exact-head AI handoff validation #51428042226 on docs tip `b2e3955170bd7103eb4f41acf5c3d87a76c68cb1` failed because `SESSION_HANDOFF.md` omitted the validator's exact requirement: `The checkpoint is mandatory; a document edit is conditional.`. The end-of-session checkpoint behavior was already described, but the contractual sentence was absent.
- The production-source SHA `a8b361aa8c6aff977a22e34c32e406653130aff7` now has WAN teardown #51427461795 PASS, WAN route #51427461718 PASS, WAN DHCP callback #51427461750 PASS, WAN IPv4 #51427461690 PASS, AP/router mode #51427461849 PASS, process #51427461687 PASS, process inventory #51427461717 PASS, HTTPD #51427461595 PASS, and NVRAM audit #51427461807 PASS. XY-C1 #51427461746 remains IN_PROGRESS.
- No firmware Build/TRX/artifact result or physical-router test is claimed; WAN physical L4 remains unverified.
- THIS COMMIT.

---

## 2026-12-23 — Fail closed on partial MAN gateway teardown snapshots

- `wan_man_gateway_snapshot()` copied gateway, address, netmask and DNS as one NVRAM transaction but left earlier fields populated when a later read or transaction close failed. `man_down_internal()` consumed that partial tuple despite the error and could delete the wrong gateway /32 or DNS host route.
- The production fix clears all four outputs after any failed snapshot. A separately checked `wanx_gateway` read can still authorize best-effort idempotent default-route removal, but empty address/netmask/DNS prevents host-/32 and DNS route deletion. The original snapshot failure stays primary, so persisted route metadata is retained for retry.
- Added a GNU89 teardown-policy regression for clearing partially populated fields, strengthened `scripts/check_wan_manual_gateway.py` with source-order/fallback assertions, and wired it into the WAN teardown workflow.
- The first source commit `0533486baffaf41e22ab201683831088fede55e7` was correctly caught by exact WAN teardown run #51427222915 (FAIL): the generic four-field return replacement had matched `wan_static_ipv4_snapshot()` rather than the MAN helper. Corrective source commit `a8b361aa8c6aff977a22e34c32e406653130aff7` restored the static-IP helper and applied the invalidation only to MAN. Exact WAN teardown rerun #51427461795 PASS.
- On exact source SHA `a8b361a`: WAN DHCP #51427461750, WAN IPv4 connectivity #51427461690, AP/router mode #51427461849 and Process lifecycle #51427461687 PASS. WAN route #51427461718, XY-C1 #51427461746, NVRAM #51427461807, Process inventory #51427461717 and HTTPD auth #51427461595 were still in progress at the checkpoint.
- No local compile, firmware build/artifact or physical-router test was performed. WAN physical L4 remains unverified.
- THIS COMMIT.

---

## 2026-12-23 — Preserve DHCP route manifest read errors

- `dhcp_route_ownership_load()` previously treated every failed first `fgets()` as malformed data (`EINVAL`), even when stdio reported an actual I/O error. Body-read failures checked `ferror()`, but the magic-header read did not. The loader also restored an unrelated stale errno after parser failures or a later close error.
- Injected stdio seams distinguish clean EOF/invalid format from an actual read failure. The loader now clears errno before reads, returns the read errno (or `EIO` if the stream reports an error without errno), and sets errno to the returned status after close/parse failure.
- Added GNU89/ASan/UBSan cases for an I/O failure on the magic-header read, an I/O failure on the first route row, and clean EOF before the header. The DHCP ownership checker requires these cases and source contracts. Existing WAN route workflow already compiles the regression and path-filters the header/test/checker.
- Parent main `924313cd348334503b3b3cf44c2eba4725510718`: AI handoff #51424430393 PASS; XY-C1 firmware validation #51423501226 and NVRAM transaction boundary audit #51423501432 completed PASS on source commit `34bc1be1a8b27970b79cb1cfa972f370cf1f05be`. Process-lifecycle regression #51424236470 PASS on `4c6eea6ff47f5b4213532f3be269320af0b02ceb`. These are ancestor checks, not a current DHCP route run.
- No local compilation or physical router test was performed in this session; the new DHCP regression and exact-head Actions are pending.
- THIS COMMIT.

---

## 2026-12-23 — Complete exact handoff heading and atomic-main wording

- AI handoff run #51424236731 on 4c6eea6 passed the mandatory checkpoint phrase, then rejected the handoff because it used “one atomic commit” rather than the required exact “one atomic main commit” phrase.
- Restore the exact heading expected by the validator (`## Active task`) and explicitly record the end-of-session source-SHA/Actions/next-task checkpoint.
- The 4c6eea6 process-lifecycle regression #51424236470 was still running at the last inspection; its corrected optional-daemon checker has not yet produced a terminal result.
- THIS COMMIT.

---

## 2026-12-23 — Update optional-daemon contract for telnetd primary errno propagation

- The process-lifecycle regression on c7daa60 failed late in `scripts/check_optional_app_start_status.py`: this third source-contract checker still referenced the old telnetd recovery signature and four old recovery-call forms. Earlier process scanner, procfs and daemon readiness regressions in that job completed successfully.
- Updated the checker to require the new explicit failure_errno argument, preservation through rollback, capture before launcher diagnostics, and the timeout call using the captured ETIMEDOUT value.
- Telnetd-specific and handoff checker updates are committed in f6ea4eb; their exact-head Actions were not terminal at this checkpoint.
- THIS COMMIT.

---
## 2026-12-23 — Repair telnetd and handoff contract checks after source update

- Telnetd lifecycle Action #51423502124 compiled and passed the cross-process lock runtime test, then failed its source checker because it still expected the old recovery signature and old timeout call. Updated it to validate explicit failure_errno propagation, capture-before-log ordering and the new timeout call.
- AI handoff run #51423499753 failed because the rewritten handoff omitted exact mandatory checkpoint wording enforced by scripts/check_ai_handoff_docs.py. Restored the required end-of-session accuracy checkpoint.
- Exact-main process inventory #51423698900 was still running at last inspection; exact-head validation for this corrective commit is pending.
- THIS COMMIT.

---
## 2026-12-23 — Correct telnetd errno-reset source checker literal

- The telnetd source checker introduced with 34bc1be encoded the newline/tab escape twice, so its Python assertion looked for literal backslash characters rather than the actual C source layout.
- Replace the fragile exact-layout assertion with independent presence and source-order checks for errno reset before eval(). Production code and the runtime errno regression are unchanged.
- Parent 34bc1be1a8b27970b79cb1cfa972f370cf1f05be exact-head Actions were queued/in progress at the first poll; the process-lifecycle job #51423499801 and telnetd-specific job #51423502124 had not yet started. No result is inferred.
- THIS COMMIT.

---

## 2026-12-23 — Preserve telnetd startup errno across diagnostics and rollback

- The telnetd start path invoked eval() without clearing stale errno, then logged a failed launch before the recovery helper captured errno. A successful preflight can leave errno untouched; the launcher can therefore inherit an unrelated error, and diagnostics can replace the failure errno before it is returned.
- Clear errno before eval(), capture and normalize its failure immediately, and pass the primary error explicitly through failed initial/retry waits, UNKNOWN inventory and readiness-timeout rollback. Restore it after diagnostics and cleanup.
- Added a service-start-status regression for preserving a primary errno and positive-status/EIO fallbacks. The process-lifecycle source checker now requires capture-before-log, explicit rollback propagation and this regression; the existing workflow compiles the test with GNU89, -Werror, ASan and UBSan and already watches each changed path.
- Parent main e5f1df7d493977a7677651521937d0e88dc82750: exact MiniUPnP config #51421446420, nft callback #51421446396 and AI handoff #51421446432 PASS. Parent XY-C1 build #51421216082 and NVRAM audit #51421207496 were still IN_PROGRESS on source ancestor bf29e274eb38b41407407700bbf5c0aeedfdcb54; they do not validate this new services.c change.
- No local full firmware build or router hardware test was run. This commit needs its own process-lifecycle and XY-C1 exact-head checks.
- THIS COMMIT.

---

## 2026-12-23 — Remove stale PEER delete checker after lifecycle change

- Exact `bf29e27` config and nft callback workflows failed in the PCP source-contract checker because a later block still attempted to extract the removed `DeletePCPPeer()` routine. The same checker already asserts that no PEER delete path exists; that obsolete buffer-initialization check is therefore contradictory.
- Removed only the PEER-delete-specific indexed-description check. Kept the independent MAP NAT and IPv6 pinhole description initialization checks.
- The concurrent `bf29e27` source fix normalizes IPv6 pinhole delete result `-2` (already absent) to success after tuple/nonce ownership checks, with a new production-caller regression; this commit preserves it.
- Parent main SHA: `bf29e274eb38b41407407700bbf5c0aeedfdcb54`.
- THIS COMMIT.

---

## 2026-12-23 — Treat an already-absent PCP firewall pinhole as successful MAP deletion

- upnp_delete_inboundpinhole() forwards the netfilter delete_pinhole() result. The backend returns -2 when the UID or firewall rule is already absent; if an in-memory record outlives its rule, the backend removes that stale record before returning. DeletePCPMap() previously translated this documented not-found status into PCP_ERR_NO_RESOURCES, although PCP MAP lifetime-zero deletion is idempotent.
- Normalize only -2 to success after tuple and nonce ownership checks; preserve -1 and all other backend failures.
- Added a GNU89 ASan/UBSan production-caller regression for an already-absent firewall rule while retaining the -1 backend-failure case. Extended the PCP source-contract checker; the existing config workflow already watches all changed paths.
- Parent main SHA: 0289d96bdad71e24289059503df9d2fa2ff371f4. Its exact AI handoff, MiniUPnP config and nft callback runs were still in progress at the last inspection. Earlier documentation and PCP-checker failures on ce12a2d were repaired by 8c394c7 and 0289d96.
- No firmware L3 or physical-router L4 claim is made for this slice.
- THIS COMMIT.

---
## 2026-12-23 — Avoid escaped-whitespace dependency in PCP checker marker

- The first checker-scope repair used a Python marker string containing double-escaped tab/newline sequences, so it would search for literal backslashes rather than the source comment. Replace it with a stable comment-text anchor; the tuple guard remains scoped independently from the zero-lifetime guard.
- Parent main SHA: `8c394c7f454bb45c5aca2c2ab3cd934b44c0d1a8`. Exact-head Actions for the prior checker/archive repair have not yet been verified.
- THIS COMMIT.

---

## 2026-12-23 — Repair PCP PEER checker scope and rotate development log

- Exact `ce12a2d` MiniUPnP config run failed at `check_miniupnpd_pcp_peer_conntrack.py`: its mandatory-field assertion counted the separate zero-lifetime PEER rejection guard as part of the three-field tuple guard. Scope the assertion to the mandatory-field block so each guard independently verifies its two errno-preserving log paths.
- Exact `ce12a2d` AI handoff documentation run failed because the root development log contained 121 dated records. Archive the oldest 101 complete records verbatim in `part-077.md`, retain the newest 20, and update the archive index.
- No production behavior change in this slice. Fresh exact-head config and handoff checks are required for the repaired checker and archive.
- Parent main SHA: `ce12a2d49ccc0c73e579446f3c546e712a662101`.
- THIS COMMIT.

---

## 2026-12-23 — Update legacy iptables errno checker for PEER lifecycle correction

- The exact 5dadf396 MiniUPnP config regression reached the legacy iptables errno checker after its preceding regressions passed, then failed because the checker still extracted the now-removed `DeletePCPPeer()` routine.
- Updated the checker to preserve all existing libiptc errno assertions while enforcing the new protocol invariant: PEER lifetime zero is rejected before mapping operations and no PEER delete function or call path exists. It also requires the zero-lifetime runtime test in the config workflow.
- The 5dadf396 exact run failed only at this stale source-checker reference; no C compilation/test failure had occurred before it. This follow-up gets a fresh exact-SHA config run.
- Parent main SHA: `5dadf3961ac70269a8e6af7775b0ec95f0be49fb`.
- THIS COMMIT.

---

## 2026-12-23 — Prevent PCP PEER lifetime-zero requests from deleting mappings

- `ValidatePCPMsg()` dispatched PEER requests with lifetime zero to `DeletePCPPeer()`, which actively removed the outbound tuple. RFC 6887 §12.1 defines PEER as create/extend only and explicitly says a PEER request cannot reduce or delete a mapping. This bypassed the protocol's intended lifecycle and could tear down active outbound state.
- Reject zero-lifetime PEER requests as MALFORMED_REQUEST before external-address validation or any mapping operation, remove the PEER delete routine, and make v1/v2 PEER dispatch creation/renewal-only. MAP lifetime-zero deletion remains separate and supported.
- Added a production `ValidatePCPMsg()` runtime regression that asserts the zero-lifetime PEER is rejected, returns EINVAL, and never reaches the external-address/mapping validation stub. Updated the checker to ensure the deletion routine and dispatch references remain absent.
- RFC 6887 §12.1: https://www.rfc-editor.org/rfc/rfc6887.html#section-12.1
- Parent main SHA: `9055acb9b07a83956be77b7cda7208ab503fc4b2`. Exact-head config and nft runs for the MAP idempotent deletion commit passed; XY-C1 and NVRAM validation were still running at last poll.
- THIS COMMIT.

---

## 2026-12-23 — Make PCP MAP deletion idempotent for absent mappings

- RFC 6887 §15.1 requires SUCCESS when a lifetime-zero MAP request deletes a mapping that does not exist. `DeletePCPMap()` previously initialized the result as failure and returned NO_RESOURCES after a complete, error-free search found no matching NAT mapping or IPv6 pinhole.
- Track whether a matching mapping was found. A clean miss now returns PCP_SUCCESS, while backend lookup errors, pinhole inspection errors, nonce mismatches, and actual deletion failures retain their existing error results.
- Added a GNU89 ASan/UBSan harness compiling the actual production `DeletePCPMap()`. It covers missing NAT/IPv6 mappings, wildcard delete misses, backend and pinhole lookup errors, nonce authorization, delete failures, and successful deletions. The config workflow runs it on push and pull_request.
- RFC source: https://www.rfc-editor.org/rfc/rfc6887.html#section-15.1
- Parent main SHA: `8f7ed5f056560623fcc78d7ca5eb026d65e288b3`. Exact-head Actions have not run yet.
- THIS COMMIT.

---

## 2026-12-23 — Include syslog declarations in PCP MAP firewall harness

- The first exact run of the IPv6 MAP firewall harness after the separator correction reached C compilation. Its log showed the expected old separator failure from the pre-correction SHA and also exposed a missing `<syslog.h>` include in the test prelude (`syslog`, `LOG_ERR`, and `LOG_INFO` were undeclared).
- Added the system logging header to the generated test translation unit and made the source checker enforce its presence. The newline correction is already in parent `5912ef052484689387d1d22a38c632233c5d0231`; this commit addresses the independent compile error.
- Exact-head config run for `5912ef0` is still queued/in progress at this update; the new SHA will trigger another exact regression run.
- THIS COMMIT.

---

## 2026-12-23 — Correct PCP MAP firewall harness C source separators

- Static review of the newly added PCP MAP IPv6 firewall test runner found its generated C source separator was double-escaped, which would write literal backslash-n sequences instead of line breaks and prevent compilation.
- Corrected the runner to join the extracted production function and test harness with actual newline characters. Added a source-contract assertion for the newline expression and the principal runtime cases.
- Parent main SHA: `35dd80b0506885a68d4826cbe3dc52ec289329e2`. Exact-head Actions for the prior commit are still being polled; the corrected runner requires its own exact-SHA config regression run.
- THIS COMMIT.

---

## 2026-12-23 — Return UNSUPP_PROTOCOL for unsupported IPv6 MAP pinholes

- The IPv6 firewall backend's `add_pinhole()` explicitly supports TCP, UDP, and optional UDP-Lite only; other protocols fall through as a generic failure, which `CreatePCPMap_FW()` incorrectly reported as NO_RESOURCES. Its destination-port match is exact, so it cannot implement the RFC's wildcard-port MAP operation either.
- Added early protocol and internal-port checks in `CreatePCPMap_FW()` and preserved UDP-Lite support when compiled. Unsupported protocol and wildcard-port/all-protocol requests now return PCP `UNSUPP_PROTOCOL` before pinhole lookup or mutation.
- Added an ASan/UBSan GNU89 harness that compiles the actual production function and verifies SCTP rejection, protocol-zero/all-ports rejection, TCP creation, UDP refresh, UDP wildcard-port rejection, and UDP-Lite creation where available. Added the test to both push and pull_request path filters and the MiniUPnP config regression workflow.
- Parent main SHA: `82c88ebaa96794bbed56109c433bfe1c53092019`. Exact-head Actions have not run yet.
- THIS COMMIT.

---

## 2026-12-23 — Reject unsupported transport protocols in PCP NAT handlers

- The PCP NAT rule builders are TCP/UDP-only: their non-TCP branch constructs UDP rules, while `CreatePCPMap_NAT()` explicitly carried a TODO to support non-TCP/UDP. Sending an SCTP/other protocol could therefore create a UDP mapping while replying with the requested protocol.
- Added fail-closed `UNSUPP_PROTOCOL` checks before lease calculation, conntrack lookup, port scanning, and rule mutation in both PCP PEER NAT and PCP MAP NAT. MAP all-protocol and wildcard-port requests are also rejected because this backend cannot represent them completely.
- Extended the ASan/UBSan GNU89 production-function harness with an SCTP PEER case proving no conntrack lookup or rule creation occurs, and a UDP PEER success case. The source checker enforces the MAP and PEER early-return contracts.
- RFC 6887 §7.4 defines UNSUPP_PROTOCOL for unsupported transport protocols; §11.3 requires it when MAP cannot fulfill all-protocol/wildcard requests. Exact source: https://datatracker.ietf.org/doc/rfc6887/
- Parent main SHA: `c84d100cf25f502bd1da14fbe20de9385dce014e`. Exact-head Actions have not run yet.
- THIS COMMIT.

---

## 2026-12-23 — Fix comment skipping in PCP production test extractor

- Exact 8f7cce4e config run #51415057653 reached the new production-validator harness after all preceding MiniUPnP checks passed, then failed before compiling because `extract_function()` did not unconditionally skip block-comment characters. The parser treated the apostrophes in an existing C comment as character literals and continued counting braces beyond `ValidatePCPMsg()`.
- Corrected the extractor to ignore every character while inside a block comment, including the closing delimiter. The source checker now guards this parsing rule so later comment text cannot silently break production-function extraction.
- The exact 8f7cce4e nft callback run #51415057415 PASS, including the native nftables build; exact 8f7cce4e XY-C1 firmware #51415057502 and NVRAM audit #51415057513 were still running at last poll.
- Parent main SHA: `acbced49de9dccedd43da33e831f8bf6aa5af530`. Exact-head Actions for the corrected extractor have not run yet.
- THIS COMMIT.

---

## 2026-12-23 — Enforce mandatory protocol and internal port in PCP PEER

- RFC 6887 §12.1 says PEER protocol, internal port, and remote peer port MUST NOT be zero. The generic MAP-compatible protocol-zero rule allowed the PEER corner case with both protocol and internal port zero; nonzero protocol with internal port zero also passed.
- Extended the opcode-scoped PEER request guard to reject any zero mandatory tuple field with MALFORMED_REQUEST before address validation or mapping mutation. MAP's existing all-protocol/zero-internal-port behavior remains unchanged.
- Added production-validator GNU89 ASan/UBSan cases for protocol=0/internal_port=0, internal_port=0, and preserved MAP all-protocol semantics. The source checker now requires all three guards and runtime cases.
- Parent main SHA: `8f7cce4e50f04f53294586152b11019e091cc5a0`. Exact parent actions are still running; this follow-up is independently covered by its own exact-head Actions.
- Exact-head Actions have not run yet.
- THIS COMMIT.

---
