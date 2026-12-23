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

## 2026-12-23 — Reject zero remote-peer port in PCP PEER requests

- RFC 6887 §12.1 requires the PEER Remote Peer Port to be nonzero. `ValidatePCPMsg()` previously accepted a zero peer port, allowing malformed PEER requests to continue into mapping creation.
- Added an opcode-scoped validation guard that returns MALFORMED_REQUEST before external-address validation or any mapping/firewall mutation. MAP requests are unaffected.
- Extended the GNU89 ASan/UBSan production-function harness to compile the actual `ValidatePCPMsg()` alongside the production PEER NAT caller. Runtime cases cover zero-port rejection, valid nonzero PEER acceptance, and MAP isolation. The source checker enforces the validation order and errno preservation.
- Parent main SHA: `a2fdce69dd3dfc60c18318eaf0f37c91e0604351`. Local execution was unavailable because the environment could not resolve github.com for a checkout; the exact-SHA GitHub Actions run is required for validation.
- Exact-head Actions have not run yet.
- THIS COMMIT.

---

## 2026-12-23 — Correct PCP endpoint test's unchanged-pointer expectation

- Exact c680b214 config run #51413712900 passed the new shared helper's unspecified IPv4/IPv6 endpoint tests, then failed the production PCP PEER caller harness at an incorrect assertion. The test expected info.ext_ip == &info.ext_ip_storage, but the established init_info() fixture sets info.ext_ip = suggested; production rejection correctly leaves the original pointer unchanged.
- Corrected the integration assertion to verify info.ext_ip == &suggested, the original suggested port remains intact, and the pointed-to address bytes remain unchanged. The production caller still must return CANNOT_PROVIDE_EXTERNAL/EADDRNOTAVAIL without invoking the firewall callback.
- Exact c680b214 nft callback #51413712903 and XY-C1 #51413712651 were IN_PROGRESS at last poll; this corrected harness has not yet run in Actions.
- THIS COMMIT.

---

## 2026-12-23 — Reject unspecified PCP PEER conntrack addresses

- A conntrack reply may contain a present address attribute whose value is the unspecified endpoint (IPv4 0.0.0.0 or IPv6 ::). Presence checking alone treats this as a usable translated external endpoint; publishing it in a PCP PEER response would advertise a non-routable endpoint and could lead to an unusable mapping.
- The common endpoint copier now rejects INADDR_ANY and IN6_IS_ADDR_UNSPECIFIED() with EADDRNOTAVAIL before modifying either the response address or port.
- Added helper tests for IPv4 0.0.0.0 and IPv6 :: with nonzero ports; both assert outputs remain unchanged. Added an actual production CreatePCPPeer_NAT() integration case for a conntrack hit returning 0.0.0.0:45678; it must return PCP_ERR_CANNOT_PROVIDE_EXTERNAL/EADDRNOTAVAIL, preserve the suggested response tuple, and not call the firewall backend. Static checker requires both new family guards and runtime cases.
- Exact 632ecc54 config #51413143221 PASS and nft callback #51413143317 PASS. The latter ran both production conntrack reply callback tests and built the full native nftables target. Exact 9ef7ba17 firmware cross-build #51411348016 PASS with artifact #17696087355; no device test claimed.
- THIS COMMIT.

---

## 2026-12-23 — Make conntrack attribute checker whitespace-insensitive

- Exact 1f835377 config #51412770138 and nft callback #51412770160 both stopped at scripts/check_miniupnpd_pcp_peer_conntrack.py because its new assertion expected the C token sequence nfct_get_attr(ct, ATTR_...) on a single line. The production source deliberately wraps the arguments across lines, so this was a checker formatting bug, not a compile/runtime defect.
- The new production callback regression step completed successfully in the config job and printed the PASS line for both iptables and nft source copies. The nft workflow reached no native build because the checker failed before it.
- Updated the checker to verify attribute identifiers and the exact number of nullable accessor calls independently of whitespace. Corrected this session's dev-log headings from 2026-12-24 to the actual date 2026-12-23.
- THIS COMMIT.

---

## 2026-12-23 — Fail closed on incomplete conntrack reply tuples

- libnetfilter_conntrack integer attribute getters return zero when an attribute is absent. The legacy IPv4 data_cb() used nfct_get_attr_u32/u16 without checking presence; the IPv6 callback checked the address pointer but still used the integer port getter unconditionally. An incomplete reply could be marked found with an incomplete external sockaddr.
- Both production callbacks now retrieve reply address and reply port through nullable nfct_get_attr() pointers, capture accessor errors before destroying the conntrack object, and set destination family/address/port and found only after all required fields are present.
- Added scripts/test_miniupnpd_nfct_reply.py, which compiles the actual data_cb() extracted from both iptables and nft sources under GNU89 ASan/UBSan; tests valid replies, missing address/port attributes, parse errors and unsupported family. Wired it into config and nft callback workflows and path filters; strengthened the PCP checker.
- Parent exact 9ef7ba17 config #51411347973 PASS. Other completed host checks listed in SESSION_HANDOFF.md PASS; HTTPD, 802.1x, NVRAM, nft callback and XY-C1 remained running at last poll. This change's Actions have not yet run.
- THIS COMMIT.

---

## 2026-12-23 — Reject zero-port PCP PEER conntrack endpoints

- A conntrack hit returning a translated TCP/UDP endpoint with port zero was accepted by miniupnpd_pcp_peer_copy_external_endpoint(). CreatePCPPeer_NAT() then treated eport==0 as the clean-miss "use internal port" fallback and could install a firewall mapping with a public port unrelated to the conntrack entry.
- The endpoint copier now converts the translated port into a local first, rejects zero with EINVAL for AF_INET and AF_INET6 before modifying either the PCP response address or port, and copies the endpoint only after validation.
- Added standalone helper regressions for both families that assert zero-port rejection leaves both output fields unchanged. Added an actual production CreatePCPPeer_NAT() integration case where an IPv4 conntrack hit has port zero; it must return PCP_ERR_CANNOT_PROVIDE_EXTERNAL/EINVAL, preserve the suggested response tuple and never call the firewall callback. Existing clean conntrack-miss + zero suggested port fallback remains tested and valid.
- Parent 95d20f20 config #51410461501 PASS; scoped host checks including NVRAM #51410461508 PASS. Exact 95d20f20 XY-C1 firmware validation #51410461703 remains IN_PROGRESS; no artifact/device result is claimed.
- THIS COMMIT.

---

## 2026-12-23 — Reject unsupported PCP PEER NAT address families

- Both current PEER NAT backends are IPv4-only: the legacy iptables backend constructs IPv4 SNAT tuples through inet_addr/IPv4 match helpers, and the nft backend creates NFPROTO_IPV4 rules. The PCP caller previously formatted peer/external addresses from sockaddr values without verifying family compatibility; IPv6 or mixed-family tuples could reach these IPv4-only APIs and be interpreted as invalid IPv4 values.
- Added fail-closed checks to the production PCP PEER NAT caller: internal and peer endpoints must be AF_INET before conntrack; a conntrack-selected translated endpoint must be AF_INET before the response endpoint is copied; and the selected external endpoint must be AF_INET before formatting or firewall mutation. Unsupported tuples return PCP_ERR_CANNOT_PROVIDE_EXTERNAL and EAFNOSUPPORT.
- Replaced the harness's unrealistic IPv6 success test of the NAT-only caller (the real dispatch routes IPv6 clients to the separate firewall branch, which currently returns PCP_ERR_UNSUPP_OPCODE) with runtime tests for IPv6 internal rejection, IPv4-internal/IPv6-peer mismatch, IPv6 external suggestion on a conntrack miss, and IPv6 conntrack result rejection. Each asserts no firewall mutation and unchanged response endpoint; mismatch tests also assert conntrack is not queried. Existing AF_INET6 endpoint-copy unit tests remain.
- Exact parent 03cda554 config #51409389684 PASS; both indexed PCP peer getter variants passed. The current family-guard exact-head Actions have not yet run.
- THIS COMMIT.

---

## 2026-12-23 — Include the production PCP PEER getter in the errno harness

- Exact 63ba612 MiniUPnP config run #51409149309 failed at the indexed IPTC harness link step: the test main called get_peer_rule_by_index(), but the generated translation unit included only the extracted get_redirect_rule_by_index() body. The linker correctly reported undefined references. Prior production PCP PEER endpoint integration and earlier config regressions had passed in parent 653f602.
- Updated the harness to extract and link the actual production get_peer_rule_by_index() function alongside the redirect getter, so its tests execute production code rather than a duplicate implementation. Corrected mock peer transport ports to follow the production getter's existing stored-value convention.
- Parent 63ba612 host checks observed PASS: network/lease text #51409149312; UDP #51409149683; SSDP #51409149700; AI handoff #51409149281. Config #51409149309 failed as recorded above; unrelated checks were still running at last poll.
- THIS COMMIT.

---

## 2026-12-23 — Preserve clean-miss errno during PCP PEER iteration

- The legacy libiptc get_peer_rule_by_index() loop called get_redirect_desc() and then invoked iptc_next_rule() without clearing errno. A descriptor/helper call can leave unrelated errno set; when the iterator then cleanly reaches the end of the chain, the stale value is captured as a backend failure. PCP DeletePCPPeer() treats non-ENOENT lookup errors as network failures, so a normal missing mapping can be misclassified.
- Converted the peer-rule walk to explicit first/next iterator calls and clear errno immediately before every iptc_next_rule(). The result is captured before iptc_free() and restored after cleanup using the existing errno snapshot path.
- Extended the actual production-getter GNU89 ASan/UBSan harness for both legacy pointer-handle and IPTABLES_143 value-handle APIs. Its get_redirect_desc() mock deliberately clobbers errno; cases cover clean end after a formatted row, real next-rule failure, initial iterator failure, empty chain and successful peer tuple extraction. Extended the source checker to require the reset between row processing and next iterator call.
- Baseline exact 653f602 config #51408522389 PASS, including the production PCP PEER endpoint integration test. Exact 68e8df8 XY-C1 cross-build #51406244073 PASS and uploaded artifact #17694149277. This change's exact-head Actions are pending.
- THIS COMMIT.

---

## 2026-12-23 — Bound PCP PEER integration extraction to the production function

- Exact c8d00646438973983af5d5a853bf1704f21cc313 MiniUPnP config run #51407579294 failed at the newly added production PCP PEER integration compile step. GCC showed that the generated test translation unit had continued into the following CreatePCPPeer() wrapper: inet_n46top() and PCP_ERR_UNSUPP_OPCODE were then undefined, and the test functions were parsed as nested declarations. The preceding 34 regression steps passed; later steps were skipped.
- Bound extraction of CreatePCPPeer_NAT() by the exact following static void CreatePCPPeer() declaration and selected the final function-closing brace before that boundary. The integration test remains focused on executing the actual NAT implementation directly; no production runtime code changed.
- Exact c8d0064 other checks PASS: AI handoff #51407579544; workflow-size guard #51407579371; UDP #51407579258; HTTPD security #51407579200; network/lease text #51407579280; select #51407579174; options #51407579242; SSDP #51407579379; 802.1x #51407579172; NFQUEUE #51407579085. The corrected extraction has not yet been validated by Actions.
- Exact 68e8df8 XY-C1 firmware run #51406244073 remained IN_PROGRESS at last poll. No TRX/artifact or device validation is claimed.
- THIS COMMIT.

---

## 2026-12-23 — Exercise the production PCP PEER endpoint caller

- Exact parent 68e8df82f08313952b7debcd9b8ebfa0a786a2a4 config #51406244013 PASS, including the endpoint policy C regression and PCP source checker. Exact native nft callback #51406244144 PASS and built the complete native nftables miniupnpd target.
- Exact parent 68e8df8 other PASS checks: workflow file-size guard #51406243901, UDP #51406243917, HTTPD framing #51406243933, select #51406243863, SSDP #51406243912, AI handoff #51406244190, NFQUEUE #51406243882, network/lease text #51406243916, event subscription #51406243932, event callback URL #51406243840, process lifecycle #51406244059, options #51406243844, HTTPD auth #51406243864 and 802.1x #51406243892. XY-C1 #51406244073 was still IN_PROGRESS at the last poll.
- The existing PCP regression executes the endpoint-copy helper and statically checks its caller. Added scripts/test_miniupnpd_pcp_peer_endpoint.py to extract actual production FillSA(), inet_satop() and CreatePCPPeer_NAT() functions into a GNU89 ASan/UBSan translation unit with mocked conntrack and firewall operations.
- Runtime cases assert IPv4 and IPv6 conntrack hits replace both the external endpoint passed to the firewall callback and the endpoint retained for the PCP response; a clean miss preserves the request suggestion; negative and unexpected conntrack outcomes fail closed; unsupported address families do not mutate firewall state; and a zero suggested port falls back to the internal port.
- The harness pcp_info_t mirror now follows production field ordering, including the PCP_PEER-owned external-address storage, mapped address, and 64-byte description. Added the script to both workflow path-filter groups and a dedicated exact-config test step.
- Exact-head Actions for this integration test are not yet observed. No pass is claimed until the job compiles and runs the extracted production caller.
- THIS COMMIT.

---

## 2026-12-23 — Track PCP PEER helper header in all MiniUPnP build makefiles

- A source include was added for pcp_peer_endpoint_policy.h, but the BSD generic, Linux iptables and Linux nftables makefiles did not list it as a prerequisite of pcpserver.o. Clean builds see the header, but incremental builds could keep a stale pcpserver.o after the policy header changes.
- Added the dependency to all three makefiles. The Linux makefiles extend their existing pcpserver.o prerequisites; the BSD makefile gets an explicit pcpserver.o header prerequisite.
- Added the generic Makefile to both MiniUPnP workflow path-filter groups and source-checker assertions for the three dependencies.
- Exact parent 55eb2ca config #51405524527 and nft callback #51405524953 were still in progress at the last poll; earlier helper C regression passed and source checker was fixed in parent.
- THIS COMMIT.

---

## 2026-12-23 — Make the PCP response lifetime source check whitespace-tolerant

- Exact parent 917daf4 MiniUPnP config #51405075280 successfully compiled and ran the new PCP endpoint helper regression under GNU89 ASan/UBSan, printing "MiniUPnP PCP PEER conntrack endpoint projection: PASS". All preceding MiniUPnP config regressions passed.
- The job then failed at the source checker because it searched for the literal expression "if (processPCPRequest(buff, len, &pcp_msg_info))", while production source has an extra harmless space before the closing parenthesis. Native nft callback #51405074536 failed at the same shared checker before its native build could start.
- The checker now searches for the processPCPRequest call itself, then checks that createPCPResponse follows it within ProcessIncomingPCPPacket(). This preserves the stack-storage lifetime assertion without tying it to formatting.
- Exact 917daf4 other PASS checks: 802.1x #51405075256, UDP #51405075279, select #51405075069, SSDP #51405074631, NFQUEUE #51405074748, text input #51405074923, AI handoff #51405075306, process lifecycle #51405074650, HTTPD #51405074576, options #51405074582, Actions file-size guard #51405074895. NVRAM #51405074968 and XY-C1 #51405074837 were still running at last poll.
- No production code or runtime test changed in this checker-only slice.
- THIS COMMIT.

---

## 2026-12-23 — Reuse the full conntrack endpoint for PCP PEER

- Exact parent 21344bec8d44e769b566c2226637024bb44649b9 passed all observed push Actions: MiniUPnP config #51404533730 (including both pointer/value IPTC indexed-getter runtime tests, source checker and all remaining config regressions), AI handoff #51404533920, HTTPD #51404533800, 802.1x #51404533755, SSDP #51404533747, select #51404533676, text input #51404533839, UDP #51404533753, options #51404533807 and NFQUEUE #51404533813.
- PCP PEER's existing conntrack hit previously adopted only the translated port. It left the requested Suggested External Address in the peer SNAT rule and PCP response, contrary to RFC 6887 §12.3's existing-mapping behavior.
- Added pcp_info_t-owned external-address storage and a family-aware endpoint copier: IPv4 is projected to IPv4-mapped IPv6 for the PCP response, IPv6 is preserved, and both ports are converted to host order. On a conntrack hit the selected sockaddr is also used for SNAT formatting, while the response pointer remains valid through createPCPResponse().
- Added a GNU89 ASan/UBSan helper test for IPv4, IPv6, unsupported families and NULL parameters; extended the PCP source checker and MiniUPnP workflow path filters/build step. The checker now verifies selected endpoint use by both firewall rule and response.
- Exact-head CI for this change is not yet observed. No full firmware/TRX or physical-router result is claimed.
- THIS COMMIT.

---

## 2026-12-23 — Separate direct errno normalization from indexed getter snapshots

- Exact 09d0cd4 MiniUPnP config #51404021372 passed the expanded runtime regression for both IPTC handle APIs. Logs show both variants report "MiniUPnP production IPTC errno helpers ... PASS" and "MiniUPnP indexed iptables lookup errno regression: PASS".
- The job then stopped at scripts/check_miniupnpd_iptables_errno.py: an older loop asserted direct errno==0 / errno=EIO handling in both get_nat_redirect_rule() and get_redirect_rule_by_index(). The indexed getter intentionally uses the new lookup_errno snapshot contract instead, and its dedicated checker assertions already validate the proper sequence through iptc_free().
- Restricted the generic direct-errno assertion to get_nat_redirect_rule() only, retaining all specific indexed-getter snapshot checks. No production code or test fixture changed.
- Exact 09d0 host regressions passed: 802.1x #51404021600, UDP #51404021476, text input #51404021594, select #51404021566, AI handoff #51404021540, NFQUEUE #51404021515, SSDP #51404021672, HTTPD #51404021587, options #51404021464. Config #51404021372 failed only at the stale checker after runtime tests passed.
- THIS COMMIT.

---

## 2026-12-23 — Match the IPTC mock fixture's production alignment and port representation

- Exact fa92b43 MiniUPnP config run #51403629162 compiled the explicit function prototype, but the new runtime fixture triggered UBSan because the mock ipt_entry_match omitted the leading 16-bit match_size and trailing revision fields present in the production ABI. Its data array therefore began at an odd offset. The fixture also stored the external match port with htons(), while get_redirect_rule_by_index() returns the match field as stored.
- Corrected the mock structure to include the real user/kernel union layout and aligned match data; the mock now stores external ports in host order. The production lookup code remains unchanged.
- Earlier steps, including the original helper runtime test, passed before the indexed lookup assertion failed. Exact fa92b43 config #51403629162 is not green; the next exact-SHA run must validate both pointer/value handle variants under ASan/UBSan and continue the full job.
- No firmware/TRX or physical-router result is claimed.
- THIS COMMIT.

---

## 2026-12-23 — Avoid generated config.h dependency in indexed IPTC test harness

- Exact 87f1237 and cc0f434 MiniUPnP config runs failed because the standalone indexed-getter mock caller had no declaration for get_redirect_rule_by_index(). The 254e89f follow-up included commonrdr.h, but exact config #51403273636 then failed because that public header imports generated config.h, which is absent outside the firmware configure/build.
- Replaced the generated-header include with the exact public function prototype in the isolated translation unit. This retains compile-time signature checking without a generated-config dependency; no production code changed.
- Exact 254e89f AI handoff #51403273751, UDP #51403273651, 802.1x #51403273771, text safety #51403273615, options #51403273804, select #51403273997, NFQUEUE #51403273693 and SSDP #51403273711 passed. MiniUPnP config #51403273636 failed at the missing config.h include; HTTPD #51403273807 was still running at last poll.
- The new indexed getter runtime regression is not yet claimed to pass; exact-head config must validate both handle API variants and the full suite.
- THIS COMMIT.

---

## 2026-12-23 — Include the public getter declaration in the IPTC errno harness

- Exact cc0f434885247e97073ded1e7c72e2fd71c4ae59 config run #51402875804 failed in the indexed mock translation unit: it extracts the production `get_redirect_rule_by_index()` body but the harness preamble omitted the function prototype, producing `-Werror=implicit-function-declaration`.
- Added the production `commonrdr.h` API header to the generated test translation unit so the synthetic caller compiles against the exact public signature. No production source changed.
- Earlier config steps, including the NAT-PMP response/policy regressions and production IPTC helper tests, ran before this final harness compile failed. Exact-SHA rerun must validate both pointer-handle and value-handle variants.
- On cc0f, AI handoff, process inventory, 802.1x, options, NFQUEUE, SSDP M-SEARCH, UDP receive, select bounds and network/lease text workflows passed. Native nft callback, XY-C1, NVRAM and HTTPD were still running at last poll.
- No firmware/TRX or physical-router result is claimed.

---

## 2026-12-23 — Zero unassigned NAT-PMP response fields on failure

- Mapping failures (permission refusal, backend/network error or resource exhaustion) still serialized the request's suggested public port and requested lifetime. A failed mapping response must return external port 0 and lifetime 0 because no mapping was assigned.
- Added `miniupnpd_natpmp_clear_failed_mapping_fields()`, called immediately before public response serialization. Success preserves assigned fields; nonzero result codes clear both. GNU89 policy cases cover success and result codes 2/3/4, including NULL output pointers; source checker asserts call order before wire writes.
- Parent 1280420 config #51401229826 and AI handoff #51401229732 passed. Parent 41d7851 native nft callback #51400776006 passed the full nftables target build. Concurrent parent 87f1237 indexed-getter config #51402603599 and XY-C1 #51402603941 were still in progress at last poll.
- Exact-SHA Actions for this fix remain pending. No firmware/TRX or hardware result is claimed.

---

## 2026-12-23 — Preserve legacy indexed redirect lookup backend errors

- The legacy iptables get_redirect_rule_by_index() cleared errno before iptc_init() but not before chain/iterator operations, and it did not save traversal errno across iptc_free(). A failed chain or iterator query could be converted into ENOENT by cleanup, so NAT-PMP retry logic could mistake an unreadable mapping table for a clean miss and allocate another mapping.
- The indexed getter now resets errno before the first/next iterator calls, captures chain and traversal failures before diagnostics/handle release, normalizes an unset backend failure to EIO, and returns ENOENT only after a clean completed walk.
- Extended the existing production IPTC GNU89 ASan/UBSan harness to compile the actual extracted getter against injected init, chain, first/next iterator and errno-clobbering syslog/iptc_free mocks for both legacy pointer-handle and IPTABLES_143 value-handle APIs. The existing source checker now enforces capture/reset/restore ordering; the workflow already invokes both scripts and path-filters the changed files.
- Parent main SHA: 1280420fa59aff8e296e30d9429a10cd3cbb7b0b. Exact parent config #51401229826 and AI handoff #51401229732 PASS; parent nft callback #51400776006 and NVRAM #51400775981 PASS; XY-C1 #51400775935 remained IN_PROGRESS. New exact-head config and handoff Actions must validate this slice. No local compile, firmware artifact, or router result is claimed.
- THIS COMMIT.

---

## 2026-12-23 — Remove stale NAT-PMP refresh-policy checker assertion

- Exact config run #51400775772 on parent 41d78519546505f57e0349b487436cac538c2cdb failed because the source checker still required the removed test_natpmp_existing_mapping_refresh_policy after the production design was simplified to refresh only NAT-PMP-owned entries.
- The GNU89 ASan/UBSan C policy executable passed before the checker failure. Exact nft callback #51400776006 passed, including complete native nftables miniupnpd target build; AI handoff #51400775941 passed.
- Removed the obsolete test-name assertion; the checker continues to require the owner-only refresh branch and the absence of mapping_timestamp in the positive-lifetime path. No production source changed in this checker repair.
- Parent XY-C1 #51400775935 and NVRAM #51400775981 were still running at last poll. Exact-SHA config/nft and handoff Actions will be checked for this child. No firmware artifact or hardware validation is claimed.

---

## 2026-12-23 — Preserve finite non-NAT-PMP mapping leases during retry

- Reviewing the new NAT-PMP retry path exposed an over-broad refresh condition: it treated any nonzero mapping timestamp as reason to call upnp_redirect(), which could replace a finite UPnP/admin mapping's original lease with the NAT-PMP client's requested lifetime and rewrite its description metadata.
- The RFC retry response should reuse the existing external port without mutating unrelated administrative mappings. The caller now renews only entries explicitly owned by NAT-PMP (the stored description begins with the NAT-PMP prefix). Manual/UPnP mappings, whether finite or permanent, are left unchanged. Timestamp output is no longer requested.
- Removed the unnecessary timestamp-based classifier; retained the existing description-ownership regression and strengthened the source checker to require the owner-only refresh branch and reject timestamp-based logic.
- Parent 0f01be2 config #51400068005 PASS, nft #51400067794 PASS including the complete native nftables target build, and AI handoff #51400068081 PASS. All other bounded safety jobs had completed successfully except XY-C1 #51400067553 and NVRAM #51400068029, which remained in progress at last poll.
- Exact-SHA config/nft revalidation is required for this correction. No firmware artifact or hardware validation is claimed.

---

## 2026-12-23 — Recover existing NAT-PMP mappings on lost-acknowledgement retries

- RFC 6886 §3.3 requires the gateway to return an existing mapping's assigned external port when the same internal address/protocol/port requests another mapping, including after its first acknowledgement was lost and the client retransmits the original suggested external port.
- Before allocating by the suggestion, the positive-lifetime handler now enumerates redirect entries and matches the internal client, protocol, internal port and unrestricted remote-host scope. It reuses the assigned external port, rechecks current permissions, refreshes finite/NAT-PMP-owned mappings through upnp_redirect() with the stored description and backend remote-host spelling, and leaves permanent non-NAT-PMP entries unchanged. Indexed backend errors and index overflow fail closed.
- Added GNU89 regression cases for matching and nonmatching endpoints, restricted remote hosts and refresh classification; extended the production source checker to enforce lookup-before-allocation and error/permission handling.
- Exact-SHA Actions for this commit remain to be checked. No local compile, full firmware build, or device test is claimed.

---

## 2026-12-23 — Restore mandatory end-of-session handoff checkpoint contract

- Exact AI handoff run #51398756917 on 3b7b42326ab8f0f4df5f8ef8dfcf097d2b3e8557 failed because SESSION_HANDOFF.md omitted the required checkpoint mandate and canonical section headings. The checkpoint was compact but the governance text was incomplete.
- Restored the mandatory checkpoint clause, exact first-action and validation sections, and the no-op rule when checkpoint facts are already accurate. Updated current action evidence without recreating historical checkpoint archives.
- On 3b7b423, exact MiniUPnP config #51398757013 and nft callback #51398757555 passed; text safety, 802.1x, SSDP M-SEARCH, NFQUEUE, options parser and select descriptor checks also passed. HTTPD #51398756984 and UDP receive #51398757137 were running at last poll. On parent 943fb85, XY-C1 #51398367713 and NVRAM #51398367699 were pending.
- Documentation-contract repair only; no production source changed. No firmware or device validation is claimed.

---

## 2026-12-23 — Repair PCP checker syntax after description-guard refactor

- Exact main `943fb85d21900adafb00427202b256cbcc62d63a` config run #51398367687 and nft callback run #51398367610 both failed at the PCP description source checker with a Python `SyntaxError`: the redirect-description assertion and pinhole lookup assignment had been concatenated onto one line.
- Replaced the regex-based checks with three exact raw-string source-substring assertions for the peer, redirect and pinhole description initializations, and removed the unused `re` import.
- The config job's earlier C policy/regression steps passed before reaching the syntax error. On `943fb85`, AI handoff #51398367702, UDP receive #51398367679, and network/lease text safety #51398367676 passed. HTTPD #51398367577, XY-C1 #51398367713, process inventory #51398368060 and NVRAM #51398367699 were in progress at last poll.
- No production C source changed in this repair. Exact-SHA config and nft native-build validation remain pending; no firmware/device validation is claimed.

---

## 2026-12-23 — Propagate nft rule allocation failures instead of terminating miniupnpd

- The nftables rule constructors exited the whole daemon if `nft_rule_expr_alloc()` failed for payload/cmp/meta/immediate/NAT expressions, or `nft_rule_alloc()` failed in SNAT/DNAT/filter/delete builders. A single mapping operation under memory pressure could terminate miniupnpd.
- Expression helpers now return status, clear stale errno before allocator calls, normalize an unset failure to ENOMEM, and preserve errno through logging. NAT expression setup stops if either register expression allocation fails. Rule builders check helper results, free partially built rules, and restore the original error before returning NULL. Existing `miniupnpd_nft_null_rule_errno()` handling is preserved at the netlink boundary.
- Added an isolated GNU89 `-Wall -Wextra -Werror` ASan/UBSan harness with fault injection at each expression allocation point, success-path ordering assertions, partial-rule cleanup, and errno-clobbering logging/free stubs. Added a static contract covering every builder call and wired both into config-stability.
- Parent exact-head MiniUPnP atomic configuration run #51387830146 on bdc20720bb4fafa80e03022273ff0d13f5396cd5 passed; process inventory #51387830241 passed. New exact-SHA Actions remain to be checked. No full firmware/router result is claimed.

---
## 2026-12-23 — Fix the legacy IPTC replacement mock branch

- Exact config run #51386779126 on `9b180b6d9557360cdc7977982e3c056259f9a562` failed in the extended IPTC errno harness before tests could execute: `iptc_replace_entry` was undefined in the legacy handle build. The mock for the pointer-to-handle signature had accidentally been inserted in the `IPTABLES_143` preprocessor branch alongside the value-handle mock.
- Moved the pointer-to-handle replacement mock into the legacy `#else` branch. The production errno-preservation fix and source checker were not implicated; the config job's earlier regression steps passed. Re-run both legacy and `IPTABLES_143` compile/run variants on the new SHA.
- Exact 9b180 push Actions were otherwise queued/in progress, including XY-C1 firmware and process inventory; no L3/L4 result is claimed.

---
## 2026-12-23 — Preserve IPTC errno for in-place mapping updates

- Review found `update_rule_and_commit()` returned failure after `iptc_strerror()`, `syslog()` and `iptc_free()` without saving the actual backend errno. All three can overwrite errno; the existing IPTC regression harness deliberately models these clobbers for delete/insert/append helpers, but did not include the mapping-update helper. As a result NAT-PMP could report unrelated stale errors after a failed atomic update/rollback.
- The helper now snapshots errno immediately for init, replace and commit failures, uses EIO when a failed backend leaves errno unset, and restores the saved value after diagnostic logging and handle release.
- Extended the production-helper GNU89 ASan/UBSan test for legacy and IPTABLES_143 handle APIs with init, replace, commit, no-errno and success cases. Added a source contract checking the save/log/free/restore ordering.
- New exact-head MiniUPnP config and IPTC errno Actions are pending. No local full firmware/router validation is claimed.

---
## 2026-12-23 — Stabilize the positive-lifetime NAT-PMP checker anchor

- The NAT-PMP text-policy guard introduced a scope restriction after the old whole-handler `_upnp_delete_redir()` assertion falsely rejected the correct lifetime-zero explicit-delete path. The first scoped version used an over-escaped `\\t` fragment in its `case 1` search and was brittle against actual tab formatting.
- The renewal slice now starts from the stable `case 1:` token and finds its `while(resp[3] == 0)` loop. The delete-first prohibitions therefore apply only to positive-lifetime creation/renewal, while explicit lifetime-zero delete remains permitted.
- Commit `e33d60a7e135f931eccbfd0d6b973550a6b859be` removed the obsolete NAT-PMP `r` backend-error assertion because the indexed delete scan explicitly checks `lookup_result`; its config run #51386024997 and HTTPD #51386025146 were in progress at last poll.
- New exact-head text-policy and config Actions must be checked. No local firmware/device validation is claimed.

---
## 2026-12-23 — Remove duplicated IPTC append-helper declaration

- Review of main at 6eb2e32c9e4aedab7150c2cc6d30447146d498de found two consecutive `static int` declarations before `iptc_init_verify_and_append()`. The production C file would not compile; the previous Python/ASan harness missed it because it extracts and compiles only the function body.
- Removed the duplicate declaration and extended the existing IPTC errno source checker to assert the production declaration has exactly one return-type prefix. The config-stability workflow already invokes this checker.
- Parent exact-head Actions: config-stability #51383059311 PASS; process inventory #51383059279 PASS; HTTPD #51383059328 PASS; XY-C1 #51383059359 and NVRAM #51383059295 were still in progress at last poll. New SHA validation remains pending. No local full firmware build is claimed.

---
## 2026-12-23 — Preserve requested NAT-PMP lease expiry during renewal

- `ProcessIncomingNATPMPPacket()` computed a fresh expiry from the requested lifetime before replacing an existing same-client mapping, but the subsequent `get_redirect_rule()` lookup also wrote its old expiry through `&timestamp`. The replacement therefore reused the old deadline and could make a successful renewal expire at its previous time.
- The existence lookup now passes `NULL` for the optional timestamp output. It still reads the existing internal address/port while leaving the freshly calculated requested expiry intact for `upnp_redirect_internal()`.
- Extended `check_miniupnpd_redirect_query.py` to assert the ordering and prevent the lookup from clobbering the requested expiry. The config-stability workflow already triggers on both changed paths and runs this source-contract checker.
- Parent: `f6334378115df856d736f33fd6ec2b7cca4d39b0`. Exact-head Actions are pending after this atomic push. No local compiler, firmware build, or router test is claimed.

---

## 2026-12-23 — Fail closed when PCP PEER conntrack inspection fails

- `CreatePCPPeer_NAT()` previously treated every result other than 1 from `get_nat_ext_addr()` as “no existing connection”. A negative backend failure therefore fell through into peer mapping creation using a guessed external port.
- The PCP caller now distinguishes 1 (reuse existing translated endpoint), 0 (clean miss; allocation may proceed), and negative/invalid results (PCP_ERR_NETWORK_FAILURE). It preserves lookup errno and stops before DSCP or peer-rule mutation.
- Both legacy-iptables and nftables conntrack backends now initialize socket/conntrack resources safely, check Netlink send/receive/callback failures, treat only kernel ENOENT as a clean miss, support translated IPv4/IPv6 endpoints, and conditionally release allocated resources. Procfs fallback rejects unsupported IPv6 and propagates open/read/truncation/close failures instead of returning a false clean miss.
- Added a source-contract regression and wired it into config-stability and NFT callback workflows; path filters include the corresponding backend and checker. Exact-head Actions will be checked after this atomic push; no local compile/device test is claimed.

---

## 2026-12-23 — Correct procfs parser byte order and generated escapes

- Post-commit review found the initial procfs slice had doubled C newline/NUL escapes in the scanner/helper/test and doubled shell continuation slashes in the workflow. It also assigned decoded IPv4 octets in reverse memory order.
- Corrected character constants and CI command continuations, restored the expected network-memory byte order for `struct in_addr`, and extended the checker to guard the exact byte layout and NUL/newline handling. Earlier exact-head results are superseded; validate this corrected SHA.

---

## 2026-12-23 — Fail closed on malformed Linux procfs socket rows

- The Linux `port_in_use()` scan previously ignored any line that did not match its loose `sscanf` format. A truncated or malformed socket row could therefore be silently treated as an empty/available port table.
- Added a strict parser for the fixed-width IPv4 local-address/port fields in `/proc/net/tcp` and `/proc/net/udp`. The scanner now validates the procfs header, rejects malformed or truncated rows, preserves read/close/open errors, and returns UNKNOWN before firewall checks instead of declaring a port free.
- Added GNU89 ASan/UBSan regression cases for loopback TCP, wildcard UDP, short/long/bad hexadecimal fields, and null arguments. Both iptables and nftables make dependencies and both config-stability trigger filters now include the helper/test; the existing redirect-query checker enforces the fail-closed integration.
- Exact-head Actions are queued by the main push; no local compiler, firmware build or router test is claimed.

---

## 2026-12-23 — Correct IPTC peer getter declaration boundary

- A post-commit source inspection caught a duplicated comment/return-type prefix around `get_peer_rule_by_index()` introduced while replacing the getter body. Removed the duplicate declaration prefix before relying on compile validation.
- Added a source-contract assertion against the malformed duplicated prefix. Exact-head config/native/firmware Actions must validate the corrected SHA; the prior PCP error-propagation behavior is unchanged.

---

## 2026-12-23 — Preserve PCP PEER deletion and lookup failures

- `DeletePCPPeer()` previously returned after a failed firewall delete without changing the default PCP result code, so clients could receive PCP_SUCCESS even though their mapping remained. The indexed peer walk also treated every getter failure as an ordinary end-of-list.
- The PCP peer delete path now checks errno-aware lookup results, maps backend-read failures to PCP_ERR_NETWORK_FAILURE and a clean miss to PCP_ERR_NO_RESOURCES. A failed `_upnp_delete_redir()` now sets an explicit result code and preserves the distinction between a missing rule and a backend failure; the index loop also guards integer overflow.
- The legacy iptables `get_peer_rule_by_index()` now clears stale errno, reports failed table initialization as a concrete backend error, distinguishes a clean absent chain/index from errors, and restores lookup errno after logging and handle cleanup. Extended the existing libiptc source contract to cover this getter and the PCP caller; config-stability already runs that checker and builds both IPTC handle-API variants.
- Exact-head Actions for the resulting commit are pending until the main push completes; no local compiler or router test is claimed.

---

## 2026-12-23 — Fail closed when the external IPv4 interface cannot be resolved

- `port_in_use()` previously replaced a failed `getifaddr()` lookup with 0.0.0.0 and continued its local-socket and firewall checks. That could classify a port as available even though the external interface address was unknown.
- The probe now preserves the lookup errno (or supplies EIO when the helper leaves errno unset), logs the failure and returns -1 before reading procfs or firewall state. Its existing tri-state caller policy therefore rejects the mapping rather than proceeding with an incomplete occupancy check.
- Extended the redirect-query source contract to assert that the interface lookup fails closed and cannot fall through into procfs enumeration. The existing GNU89 regression already verifies that a negative probe result maps to UNKNOWN.
- Exact-head config-stability validation for this change is queued by the main push; no local compiler, firmware build or router test is claimed.

---

## 2026-12-23 — Distinguish legacy libiptc lookup misses from backend failures

- Added explicit errno classification to the legacy iptables NAT lookup and indexed redirect getter: errno is cleared before libiptc access, a failed table initialization is EIO (unless libiptc reports a more specific errno), and a completed lookup with no match is ENOENT.
- Added `scripts/check_miniupnpd_iptables_errno.py` and wired it into MiniUPnP config stability; the workflow now watches the modified backend and checker.
- This removes the ambiguity that would make shared PCP/NAT-PMP consumers treat backend failure as an ordinary absent mapping. Caller-side port occupancy and NAT-PMP atomic bulk deletion remain queued; exact-head Actions for this commit are pending.

---

## 2026-12-23 — Correct PCP peer checker comment capitalization

- Exact-head NFT callback run #51361906384 on `50249ea3f2b11469a692c85dcd195b88144a63ab` passed the update/delete guard and GNU89 ASan/UBSan timestamp-policy test, then stopped in the timestamp integration guard because its new assertion used `"No DNAT primary"` while the production comment is `"PCP peer mappings have no DNAT primary"` (lowercase “no”). The failure is solely a case-sensitive source-guard mismatch; native build/link remained skipped.
- Corrected the assertion to the exact lowercase source phrase. The next exact-head run must verify the PCP peer timestamp integration, native NFT compile/link, and all remaining policy/ownership/cache checks.

## 2026-12-23 — Fix NFT timestamp checker after PCP peer deletion refactor

- Exact-head NFT callback run #51361453837 on `d9adc780a92b36d4f73c08567ebc8ce43318bd4c`: the update/delete API guard passed and GNU89 ASan/UBSan timestamp metadata tests passed. The integration checker then failed because it asserted an exact old sentence for DNAT-without-filter cleanup; the PCP peer-delete refactor now expresses this as “PCP peer mappings have no DNAT primary” and continues to a tuple-scoped peer SNAT search. Native compile/link was skipped by the workflow after the checker failure.
- Updated the timestamp checker to assert the new no-DNAT behavior and the peer-SNAT table/chain/type/handle cleanup contract rather than matching the obsolete comment. This is a source guard correction; exact-head native build and remaining sanitizer/ownership/cache guards must be confirmed on the next SHA.
- On SHA `d9adc780a92b36d4f73c08567ebc8ce43318bd4c`, the other MiniUPnP, atomic-config and process/NVRAM audit workflows were successful or still running; the XY-C1 firmware build and NVRAM audit were pending when last checked. Earlier firmware XY-C1 run #51360066893 on SHA `d6cae80adf15cce38c1f567e010d11e353372d05` completed SUCCESS.

## 2026-12-23 — Add nft PCP peer-SNAT cleanup

- PCP peer deletion calls the common `_upnp_delete_redir(eport, proto)` cleanup path, but the nft backend previously returned `ENOENT` when no DNAT rule existed. PCP peers are SNAT rules in `miniupnpd-pcp-peer`; the backend could add/enumerate them but did not remove them via this API.
- The delete path now treats an absent DNAT as a completed primary scan and then deletes only an SNAT rule matching the nat table, PCP peer chain, protocol and translated external port. When a regular DNAT is removed, its matching filter is cleaned/compensated as before, then the associated peer SNAT is cleaned too. The timestamp side table is cleared only after successful cleanup.
- Added a null-safe peer-SNAT tuple matcher and GNU89 sanitizer regression for wrong chain/table/type/protocol/port and null inputs. The preceding PCP timestamp/SNAT-port fix is on main at `42cfbb5eae2c539495015cefb49ac288d72d5c10`; exact-head validation for this peer deletion slice remains pending.

## 2026-12-23 — Preserve PCP peer lease timestamps and SNAT external ports

- Caller tracing showed PCP peer enumeration and delete paths also consume `get_peer_rule_by_index(..., &timestamp, ...)`; the nft backend still returned a hard-coded zero and its `add_peer_redirect_rule2` discarded the lease timestamp. Extended the existing `(external port, protocol)` metadata table to publish PCP peer timestamps only after successful SNAT creation and return them from the peer getter.
- Fixed a second parser defect found in the same path: `rule_set_snat` writes the translated port into `NFT_REG_2`, but `parse_rule_nat` only copied SNAT `eport` when the proto-min register was `NFT_REG_1`. SNAT external ports were therefore cached as zero. The parser now records the decoded proto-min value for SNAT and the source checker asserts that contract.
- Updated the lease timestamp integration checker; existing GNU89 ASan/UBSan unit coverage already verifies protocol-scoped metadata replacement and removal. Exact-head native build/source checker validation is pending.

## 2026-12-23 — Align rule-state OOM checker with combined snapshot failure guard

- Exact-head configuration regression #51359648868 on `eaf5211be3a27960cdbe63193d3bae95a3476880` failed at `scripts/check_miniupnpd_rule_state_oom.py` after all preceding compile/runtime regressions and source checkers passed.
- The production expiry snapshot intentionally uses `if (snapshot_failed || allocation_failed)` so either an interrupted backend read or allocation failure discards the partial list. The checker still searched for the old allocation-only guard and raised `ValueError` before verifying cleanup ordering.
- Updated the checker to anchor at the combined guard and assert list release, saved backend errno restoration, early return and no expiry-delete pass on incomplete snapshots. This is a checker-only repair; Actions for the repair commit must rerun the exact-head configuration regression.

---

## 2026-12-23 — Align rule-state OOM checker with fail-closed snapshot semantics

- Exact-head configuration regression #51359109475 on SHA `a7fad900b4ca5a49fa8494c38978a435fac13392` passed all compile/runtime policy checks through NAT/filter compensation, SOAP input, lease persistence/replay and deletion integration, then failed in `check_miniupnpd_rule_state_oom.py`.
- The production snapshot loop now suppresses PCP peer enumeration when either allocation or redirect-snapshot retrieval failed, and uses a combined `snapshot_failed || allocation_failed` cleanup guard. The checker still asserted the older allocation-only condition. Updated it to assert the stronger combined fail-closed conditions and the guard ordering.
- On the same exact SHA, the nft callback workflow #51359109618 completed SUCCESS including GNU89 timestamp metadata test, source integration checker, full native nftables miniupnpd build/link, all ownership/output/cache guards. Text-input #51359109658 also passed. XY-C1 firmware validation #51359109535 was still in progress at this log entry.

## 2026-12-23 — Restore nft UPnP lease timestamp semantics

- A caller trace showed the nft backend discarded UPnP lease timestamps: add and both update APIs ignored their timestamp parameters, while the direct/indexed redirect getters left caller output undefined. That breaks remaining-lease reporting and rollback metadata.
- Added a daemon-owned side table keyed by external port/protocol. Add/update allocate metadata before modifying nft state and publish only after the associated firewall operation succeeds; direct and indexed redirect getters now return it. Successful delete and backend shutdown remove/clear entries. PCP peer getter explicitly returns zero because PCP peer lease tracking is not stored in this UPnP-only table.
- Fixed partial setup cleanup: when a DNAT rule exists but its filter half was never installed, deleting DNAT is complete cleanup rather than an error path that recreates the orphan. A real filter-delete failure still triggers NAT compensation.
- Added GNU89 ASan/UBSan policy regression and production-source integration checker to the focused nft workflow. Exact-head test and native build are pending; no firmware L3 or router L4 claim is made.
- Follow-up CI evidence on checker commit `c5dc278a4d91ec041941a4ce74bccbc502bbaaa6`: text-input safety #51358356022 passed. NFT callback #51358356069 and atomic-config regression #51358356005 compiled/passed their earlier test stages but failed only because the cache checker still expected the old SOAP loop spelling `for (i = 0;`; production uses `for(i = 0;`. This commit corrects that final source-guard mismatch.

## 2026-12-23 — Repair whitespace-sensitive MiniUPnP CI source guards

- Exact-head SHA `97923a6ea2de768e3ced1e1e07865f9334771d8a` exposed two stale source-checker assumptions, not runtime/build failures: `check_miniupnpd_text_policy.py` expected the old `while(get_redirect_rule_by_index(...))` expiry scan after production changed to a bounded `for (;;)` scan with explicit errno classification; `check_miniupnpd_nft_cache.py` expected `if (number == 0)` although the production SOAP style is `if(number == 0)`.
- Updated the text-policy guard to verify the new loop form and its per-iteration errno reset/call, and corrected the normalized SOAP token assertion. The GNU89/ASan input regression and all earlier compile/test steps passed before the stale checker failed.
- Exact SHA #51357784546 also confirmed the nft cache caller workflow compiled and all tests/source guards through output and callback ownership passed; it stopped only at the same whitespace-sensitive SOAP assertion. The configuration regression #51357784347 stopped at that same checker, after its earlier policy tests passed.
- This is checker maintenance based on live source syntax; rerun all affected workflows on the next commit. No native build, firmware L3 or router L4 claim is added here.

## 2026-12-23 — Propagate nft cache failures through UPnP callers

- The exact-head MiniUPnP nft callback workflow #51356322111 / job #158664719546 passed on `eff82d5f16e44710c73c80e11524543aa31c6477`: complete native nftables build, GNU89 ASan/UBSan regression tests, and the cache/output/callback source checkers all passed.
- The preceding cache-getter fix made failed nft refreshes return `NULL`/error instead of an authoritative empty range. Tracing the consumers found remaining false-success paths: SOAP range deletion could report PortMappingNotFound, SOAP list could emit an empty list, mapping lookup could report missing/index-invalid, and expiry cleanup could treat a partial index scan as complete.
- Added a distinct redirect backend-error result, explicit `ENOENT` on genuine nft lookup misses, error propagation through the shared lookup wrappers and SOAP actions, NULL-range failure handling, and partial-snapshot discard before UPnP expiry cleanup. The count helper now propagates backend failure too.
- This source slice is committed as one atomic tree with the cache checker, workflow path filters, dev log and handoff. Its own native build and exact-head Actions remain pending; no local compile or router test is claimed.
- At the parent SHA, HTTPD auth/security #51356321983, NVRAM transaction #51356322046 and process inventory #51356322139 completed SUCCESS. XY-C1 #51356321973 / job #158664718910 had passed its host checks and was building XY-C1; TRX verification and artifact upload were pending when inspected.

---

## 2026-12-23 22:29 (Asia/Shanghai) — Tighten nft rule replacement and deletion rollback

- Confirmed libnftables' rule-add path combines `NLM_F_CREATE` with the caller's `NLM_F_REPLACE`; adjusted handle-based replacements to use the same required flag combination.
- Made nft redirect deletion restore the original DNAT rule when the paired filter rule cannot be removed, and report `primary_removed=0` only after that rollback succeeds. Interface matching and description userdata are retained on restoration.
- The callback workflow for commit `4d67447b33ff50d27d0f017a891d2cf9800dbbcf` was queued, then entered its native build job (run #51355526132, job #158661930856). Its final result is not yet known; this follow-up is being pushed as an independent correctness improvement while that run executes.

## 2026-12-23 22:17 (Asia/Shanghai) — Repair MiniUPnP nft backend link/API contract

- Fixed the exact-main native nftables link failure by implementing the missing nft backend APIs for port-mapping description updates, full mapping updates, and delete-with-primary-removal reporting.
- Handle-based nft rule changes now use the rule handle attribute and `NLM_F_REPLACE`; delete requests no longer carry add-only `NLM_F_APPEND|NLM_F_CREATE` flags. Mapping updates restore the original DNAT rule if filter replacement fails.
- Added UDP-specific transport-header matching for nft filter rules and a source-contract regression checker wired into the nft callback workflow.
- Validation before push: edits and workflow wiring were inspected, but no local native build was performed. Exact-SHA Actions validation is pending after this commit. The previously observed failing native build was run #51351060758 on parent SHA `2354d779e722e885687dac76a56b4334b1275749`, with undefined references to these three APIs.
- Firmware CI on parent SHA `2354d779e722e885687dac76a56b4334b1275749` passed XY-C1 Build, TRX verification, and artifact upload (run #51351060713); this is not a validation result for the new commit.

## 2026-12-23 — Bridge legacy nftables backend names to the modern libnftnl API

- The native CI build on `9408303572c03c5413a1708d25c53f7ee5e9dcc8` exposed a toolchain/API mismatch: the product backend still used libnftnl's historical `nft_*` compatibility names, but the Ubuntu runner's current `libnftnl-dev` headers expose the `nftnl_*` API (the compiler consistently suggested the renamed public declarations).
- Added `nftnlrdr_compat.h` with explicit type, function and enum mappings from the old backend names to the supported `nftnl_*` interface. Included it before the backend shared declarations and guarded `nftnlrdr_misc.h` against repeated inclusion. The modern API declarations and enum names were cross-checked against libnftnl's public `common.h`, `rule.h` and `expr.h`.
- Added `check_miniupnpd_nft_compat.py`, which enumerates legacy tokens used by both backend C files and the shared header, requires each to be mapped, and checks the targets are public NFTNL names. The focused native-build workflow now runs it and includes the shim/checker in both push and pull_request path filters.
- Exact failing native build: run #51349289403 / job #158640428559 on parent `9408303572c03c5413a1708d25c53f7ee5e9dcc8`. The exact-head native build must confirm the compatibility repair and link, not just the source contract. No local native compile or firmware build was performed.

---

## 2026-12-23 — Repair native nftables header types and stale cache/handoff contracts

- Investigated exact-head failures on `0b8c0cf217797b4507fbea1ce1c823855d779c34`: MiniUPnP native nft build #51348769296 / job #158638624925, config policy run #51348769686 / job #158638626714, and handoff check #51348769469 / job #158638627174.
- Native build found real shared-header defects: `LIST_ENTRY(rule_t)` used the typedef name instead of the actual struct tag `rule_`; `struct nft_rule` lacked a file-scope forward declaration; and nft NAT/peer/forward chain globals were referenced without header declarations. This commit repairs all three.
- The config workflow's policy test had already passed, but its cache checker still expected inline frees after cleanup had been factored into `clear_nft_cache_views()`. The checker now validates the helper call in the failure branch and continues checking the helper's two free/NULL operations.
- The handoff workflow found an exact-text mismatch in the checkpoint contract. Restored its required sentence and live-state inspection wording without changing the established main-only/no-op policy.
- Parent: `0b8c0cf217797b4507fbea1ce1c823855d779c34`; source commit: THIS COMMIT. New exact-head native build, cache checker, handoff docs and XY-C1 Actions pending after push.

---

## 2026-12-23 — Retry interrupted nftables rule dumps without publishing partial snapshots

- Fixed a netfilter dump failure path: libmnl returns `MNL_CB_ERROR` with `errno=EINTR` when the kernel marks an nftables dump interrupted (`NLM_F_DUMP_INTR`). The old code treated every negative callback/receive result as fatal and exited miniupnpd, although libmnl explicitly requires a fresh dump retry. 
- The refresh now retries interrupted dumps up to three times, reopening the netlink socket so delayed messages from an earlier request cannot be mistaken for the new sequence. Each retry discards partially parsed rules and resets both counters before issuing a new dump. Other errors remain fatal, preserving the fail-closed behavior.
- Added explicit completion tracking: a cache refresh is accepted only after `mnl_cb_run()` reports `MNL_CB_STOP` (the `NLMSG_DONE` control path). A zero-byte receive/end without that terminator now fails rather than silently publishing an empty or partial rule set.
- Cache arrays are unpublished before freeing the rule list, avoiding stale pointer views during refresh. The existing cache policy test now covers bounded EINTR retry decisions; the source checker verifies cleanup, socket replacement, completion and publication ordering.
- Parent: `41ef9075a2ec5d638f305c3db3bc7ab762d0056a`; source commit: THIS COMMIT. Exact-head nft callback/XY-C1 Actions pending after push; no local full firmware build or physical-router test.

---

## 2026-12-23 — Unpublish partial nftables cache views after failed refresh

- Closed a cache-publication gap in `reflesh_nft_cache()`: the refresh status helper correctly rejected a snapshot unless both peer and redirect views succeeded, but the successful half remained in its global pointer when the other allocation failed. The corresponding index getter only checks its own pointer, so it could expose one partial view despite the overall snapshot remaining invalid.
- The incomplete-refresh branch now frees and NULLs both pointer arrays before returning. The next consumer retries from a fresh rule dump; neither index getter can observe a half-published snapshot.
- Extended `check_miniupnpd_nft_cache.py` to require both unpublish operations inside that failure branch. Added the existing GNU89 cache sentinel/status test and source checker to the focused nftables workflow's push/pull_request trigger contract and job steps.
- Local scratch GNU89 `-Wall -Wextra -Werror` ASan/UBSan cache policy regression: PASS. Parent: `fda2d99bfa9f831e36baf13f0bdc9af1de4775ba`; source commit: THIS COMMIT. Exact-head GitHub Actions pending at checkpoint; no full firmware or hardware test.

---

## 2026-12-23 — Refresh nftables UPnP port-mapping snapshots before range queries

- Fixed a stale/empty enumeration path in `get_portmappings_in_range()`: nft rule writes invalidate the cached rule snapshot, but the range getter previously traversed `head` without refreshing it. The first UPnP range/list query after a rule change could therefore miss current mappings.
- The getter now validates its output-count pointer (`EINVAL` on NULL), resets the count, refreshes the IPv4 nft snapshot, and only then traverses the list. Existing regular-chain DNAT, protocol and inclusive-port filters remain intact.
- Extended the existing MiniUPnP nft API source-contract checker to require the NULL guard and to prove the cache refresh occurs before `LIST_FOREACH`. The focused workflow already runs this checker on changes to the nft source and checker.
- Parent: `a181a40cf1dbde55f01e3da5c89c29c35f4c472f`; source commit: THIS COMMIT. Exact-head workflow and XY-C1 firmware validation were pending at the checkpoint; no local full firmware build or hardware test.

---

## 2026-12-23 — Fix MiniUPnP expression-callback cleanup source checker

- Triaged MiniUPnP nftables callback workflow #51346593468 on `7975e2d1f365e96eaa2ee1e6a22e0fb133e1027d`. The GNU89 ASan/UBSan expression-name, userdata, output-buffer and redirect-lookup tests all passed, as did the API output source checker. The final callback source checker failed on an incorrectly scoped assertion.
- The checker compared the expression-loop error path with the first `goto cleanup` in the whole callback body, which belongs to earlier allocation/metadata error handling. It now scopes the assertion to the expression failure branch and confirms that the branch marks an error, jumps to shared cleanup, and the cleanup path destroys a still-live iterator.
- Production callback code already followed this cleanup path; this commit repairs the false-negative checker rather than changing runtime behavior. Exact failing run: #51346593468, job #158631132507. Other workflow test steps completed PASS.
- Parent: `7975e2d1f365e96eaa2ee1e6a22e0fb133e1027d`; source commit: THIS COMMIT. The corrected exact-head Actions run must be checked after push.

---

## 2026-12-23 — PID 1 deferred retry fallback when ITIMER_REAL setup fails

- Fixed a liveness gap in `init_schedule_alarm_earliest()`: failed `getitimer()`/`setitimer()` previously only logged, leaving PID 1 able to sleep indefinitely in `sigsuspend()` with deferred mdev/hotplug work pending.
- Added a normal-context earliest-deadline fallback. While idle, PID 1 uses interruptible one-second polling, ticks only after a completed wait, and raises the normal `alarm_pending` event at expiry; any actual SIGALRM clears the fallback because it services the shared retry queue.
- Added GNU89 policy tests for invalid/zero inputs, retaining the earliest of multiple failed deadlines, countdown/expiry, and clearing. Source checker asserts scheduling failure, bounded polling, event publication and real-alarm reset integration.
- Parent: `71f06b98cf6aabf762e741858212d6b4696b513a`; source commit: `789091c97af1b6feeb799ccc0273ba810a849e88`.
- Exact PID1 regression #51338933633 PASS (ASan/UBSan compile+run and source checker). XY-C1 #51338933670 / job #158604922529 on the same production-source SHA remained at Build; TRX/artifact pending at checkpoint. No local build or hardware test.

---

## 2026-12-23 — Close libudns DBDC mirror download and firmware verification

- DBDC run #51337091842 on source `9d1ebd691300d2998371d7169b1b6c2e38af3439` completed SUCCESS after the Debian orig-source mirror repair.
- Both JCG-Q10Pro/MT7915 and JCG-836PRO/MT7615 passed the archive+SHA-256 preflight, firmware cross-build, RC/TRX verification and artifact upload. Artifacts: #17665196519 (18,468,714 bytes) and #17664272648 (21,587,252 bytes).
- DBDC L3 is verified for these two board variants on that source SHA only; no router L4 claim.
- The 789 PID1 source change does not modify the DBDC package/build inputs. The DBDC result is therefore retained as a component-specific verified baseline.

---

## 2026-12-23 — Require the USB modeswitch message-allocation helper in CI trigger contract

- The workflow push and pull-request path filters already listed `usb_modeswitch_message_alloc_policy.h`, and the Makefile listed it as a dependency, but the source checker’s required-path set omitted it. Removing it from both event filters would not have failed the checker.
- Added the omitted header to the required path set; the checker already requires push and pull_request path sets to be identical.
- Parent `789091c97af1b6feeb799ccc0273ba810a849e88`; commit `cdf4d8dea1f0f860f840c762ca2460b49638a563`.
- Exact USB modeswitch workflow #51339826747 PASS: production syntax compile, GNU89 ASan/UBSan boundary regression, wrapper syntax and parser/CI trigger contract. HTTPD security #51339826663 PASS.

---

## 2026-12-23 — Repair libudns mirror resilience and restore cross-session handoff contract

- DBDC run #51334953131 on `7b49d79d1ae12b2f0d57abb5c24a8619cc19dedc` showed that switching to the original upstream HTTPS URL did not eliminate the JCG-Q10Pro connection-reset failure; the OpenWrt mirrors then returned 404. Replaced the package archive name with Debian's orig-source filename and added MIT + Debian mirrors while preserving the original upstream SHA-256 pin.
- Source commit: `9d1ebd691300d2998371d7169b1b6c2e38af3439`. Exact DBDC run #51337091842: the archive download+SHA-256 preflight passed on both JCG-Q10Pro and JCG-836PRO; both cross-build jobs were still IN_PROGRESS, with RC/TRX and artifact steps PENDING at this checkpoint. HTTPD #51337091663 and workflow-size #51337091843 passed.
- AI handoff #51337091911 on the same source SHA failed because the R54 handoff omitted the required `# Cross-session execution mandate` and exact section headings. Restored the required mandate, atomic-main/expected-SHA rule, context-exhaustion checkpoint, and checker-required section names in this docs update.
- No firmware L3 or physical-router L4 claim; no local checkout/build/test was performed.
- Parent main SHA: `9d1ebd691300d2998371d7169b1b6c2e38af3439`.
- THIS COMMIT.

---

## 2026-12-23 — Restore mandatory handoff checkpoint contract after exact-head CI failure

- AI handoff documentation contract #51336170019 on `bb4d0f6ac471003a3ec427dbf4d76b6b48cea550` failed because the updated live handoff had dropped the required `Mandatory handoff checkpoint` heading and exact conditional-edit rule, although the development protocol still required them.
- Restored the live checkpoint section with explicit end-of-session state verification, conditional document edits, and exact-head PENDING-to-PASS/FAIL recording. This is a documentation-governance repair triggered by the exact-head CI failure; no product source changed.
- DBDC #51334953131 on product baseline `7b49d79d1ae12b2f0d57abb5c24a8619cc19dedc` remains in progress. JCG-836PRO downloaded `udns-0.6.tar.gz` successfully from the official HTTPS URL (85,129 bytes) and continued to extract/patch/configure it; JCG-Q10Pro was still compiling OpenSSL/gettext at last log poll. Both builds still need RC/TRX and artifact success.
- Parent main SHA: `bb4d0f6ac471003a3ec427dbf4d76b6b48cea550`.
- THIS COMMIT.

---

## 2026-12-23 — Include libudns source changes in DBDC pull-request validation

- The HTTPS repair in `cb0f43289b1ceaaeb3bf8fcfd8e3f61b3bcf37af` added `trunk/libs/libudns/Makefile` to push path filtering; rechecking the workflow showed the pull-request filter was still missing the same source path.
- Added the package Makefile to the PR path filter so its HTTPS/SHA-256 preflight and both DBDC cross-build legs also run for pull requests that change it.
- Exact push workflow-size guard #51334953356 PASS. Exact DBDC #51334953131: both board checks, HTTPS/SHA-256 preflight and optional restore-callback checks PASS; both cross-builds IN_PROGRESS and TRX/artifact steps PENDING. HTTPD #51334953183 and AI handoff #51334953093 PASS.
- DBDC L3 is not claimed until both firmware legs pass build, RC/TRX verification and artifact upload. No local build or physical-router test performed.
- Parent: `cb0f43289b1ceaaeb3bf8fcfd8e3f61b3bcf37af`; commit: `7b49d79d1ae12b2f0d57abb5c24a8619cc19dedc`.

---

## 2026-12-23 — Switch libudns 0.6 download to official HTTPS endpoint

- DBDC #51332293878 on `aad946f08f3de9340c67a7974a271e60513059de` failed in JCG-Q10Pro/MT7915 while fetching the HTTP upstream tarball: transfer reset after 42%, and configured OpenWrt fallback mirrors returned 404. JCG-836PRO/MT7615 passed. Failure occurred before compilation.
- Upstream index lists `udns-0.6.tar.gz`; its SHA-256 `696a2d0d518da985d975a65e11d166f3f57cdbd1d42376a0b85307f49601c6e8` matches the existing pin. Changed `PKG_SOURCE_URL` to `https://www.corpit.ru/mjt/udns/`; digest unchanged.
- Added DBDC workflow preflight requiring the official HTTPS endpoint and a 64-character SHA-256 pin. Package Makefile was added to push filtering; PR filtering followed in the commit above.
- Descendant DBDC #51334953131 on `7b49d79...` passed the HTTPS/SHA-256 preflight on both matrix legs; cross-build, RC/TRX and artifact steps remained pending at checkpoint. No L3 inference from preflight.
- No local compile or physical-router test performed.
- Parent: `e523f22d946dd77883f497b86044bcc157cfaf84`; commit: `cb0f43289b1ceaaeb3bf8fcfd8e3f61b3bcf37af`.

---

## 2026-12-23 — Guard storage-only stop_ftpsamba command dispatch

- The exact JCG-Q10Pro/BOARD_MT7915_DBDC cross-build on `207b19931c5e05a9045b03b02cb4a1e091626681` reached RC linking and failed with `rc.o: undefined reference to stop_ftpsamba`.
- `trunk/user/rc/Makefile` adds `services_stor.o` only when `STORAGE_ENABLED=y`, while `rc.c` unconditionally referenced `stop_ftpsamba()`. The JCG-Q10Pro configuration disables USB/storage, so the implementation object was intentionally absent.
- Wrapped only the `stop_ftpsamba` CLI dispatcher with `#if defined (USE_STORAGE)`. The ROMFS Makefile installs the matching command symlink only within the storage-enabled branch, so no no-storage product command is lost.
- Extended the DBDC preflight source checker to assert that this storage-only reference remains enclosed by `USE_STORAGE`. The next exact DBDC run is the link regression.
- JCG-836PRO/BOARD_MT7615_DBDC on the prior run was still building; its log included the legacy libusb Automake 1.8.3 vs runner 1.18.1 version diagnostic but had not reached a terminal result at last poll.
- Parent main SHA: `2f80484607602d77924575664b8f85188db3760e`.
- THIS COMMIT.

---

## 2026-12-23 — Correct the Aria2 applet checker scope

- The first exact-head Aria2 workflow #51331320198 ran shell syntax successfully but failed in `check_aria2_process_identity.py` before the process regression. The checker searched for the explanatory comment inside a substring beginning at the function signature; the comment correctly precedes that signature.
- Corrected the source-contract assertion to inspect the comment in the full production script, while retaining checks that the function uses BusyBox hexdump, never calls od, and the board config disables OD/enables HEXDUMP.
- The Aria2 process regression was skipped by Actions after the checker failure; it has not yet passed. Rerun on this commit.
- Parent main SHA: `0ea3e0912b940c981b55eb994fcb943e34a9542c`.
- THIS COMMIT.

---

## 2026-12-23 — Use the BusyBox applet shipped by the firmware for Aria2 identity

- Found a production applet mismatch in `aria_process_cmdline_matches()`: it called `od` unconditionally, but `trunk/configs/boards/busybox.config` explicitly disables `CONFIG_OD` while enabling `CONFIG_HEXDUMP`. On the actual firmware, a readable managed aria2c process therefore produced UNKNOWN identity because the helper executable was absent.
- Replaced the `od` invocation with BusyBox `hexdump -v -e '1/1 "%02x"'`, preserving NUL-delimited argv parsing and the existing fail-closed behavior for unreadable procfs data.
- Extended the Aria2 lifecycle regression with a hexdump test double that validates the exact option/format argv and records calls; host `od` is used only inside that test double to model equivalent byte output. The source-contract checker now verifies the target applet configuration and forbids `od` in the production cmdline reader.
- Added `busybox.config` to the Aria2 workflow's push/PR path filters so a future applet configuration change reruns the contract and lifecycle tests. Exact-head Actions and firmware validation remain pending; no physical-router test is claimed.
- Parent main SHA: `5e9367087fb58ba460d3870578324cfb053194f2`.
- THIS COMMIT.

---

## 2026-12-23 — Verify Ralink IAPP daemon firmware boundary

- Rechecked the exact product-source commit `46500bf82774dc6c9fe1c9bcbe30f3f0727995a0`. The Ralink IAPP lifecycle regression #47651174791, signal-safe termination regression #47651174833, Process inventory #47651174767 and AI handoff contract #47651174775 all completed SUCCESS.
- XY-C1 Firmware Validation #47651174784 completed SUCCESS on that same product SHA. Its `Build XY-C1`, `Verify TRX output` and artifact-upload steps each completed SUCCESS; the optional event-log MIPS compile was also successful in the dedicated lifecycle workflow.
- Compared the exact product files with current main: `trunk/user/ralinkiappd/src/rtmpiapp.c`, its source checker and workflow retain the same blob SHAs as commit `46500bf...`; no later product-source change invalidates this slice's L3 evidence.
- Roadmap status advanced from XY-C1 L3 pending to L3 verified for this IAPP slice. Physical roaming and router L4 remain NOT VERIFIED.
- THIS COMMIT.

---

## 2026-12-23 — Guard optional SmartDNS firmware-update rollback callback

- The CMake 4 compatibility override was effective in DBDC run #51327065160 on source SHA `a6f655e57953a3e95a062daada36afdc46e23a82`: both JCG-Q10Pro/MT7915 and JCG-836PRO/MT7615 passed dependency setup and reached RC compilation. Both then failed at the same production compile error, `rc.c:3242:41: start_smartdns undeclared`.
- `start_smartdns()` is declared and defined only under `APP_SMARTDNS`, while both representative DBDC product templates disable SmartDNS. Firmware-update snapshots already record that optional service as ABSENT when the app is not built, but the restore switch still unconditionally referenced its callback.
- Guarded only the callback assignment with `#if defined(APP_SMARTDNS)`, matching the existing TTYD, Shadowsocks tunnel, ZeroTier, DNS Forwarder, iperf3, vlmcsd, MentoHUST and SCUT optional-callback pattern. Runtime behavior is unchanged on products that include SmartDNS; products without it no longer fail to compile because of an unreachable restore slot.
- Added `scripts/check_firmware_update_optional_service_guards.py` to verify all nine optional callback references are correctly feature-gated, and wired it into the DBDC matrix. The DBDC workflow now triggers for `rc.c` and this checker on both push and pull requests.
- Exact-head production builds on the new commit must pass both RC/TRX verification and artifact publication before DBDC L3 is claimed. No local firmware cross-build or physical-router L4 test is claimed.
- Parent main SHA: `fdd154d86d7a8c7ab720e89d7f6e405c3b7a9be8`.
- THIS COMMIT.

---

## 2026-12-23 — Reject OpenVPN DEFAULT CCD fallback username

- OpenVPN 2.5.10's server configuration uses `client-config-dir` lookup by exact client name; when there is no matching per-client file, it loads the reserved file named `DEFAULT`. The server ACL writer used NVRAM usernames directly as CCD filenames, so a user named `DEFAULT` with a remote-route entry could publish a shared fallback config (including `iroute` and optionally `ifconfig-push`) that applies to clients without their own CCD file.
- Added a dedicated CCD filename policy that retains existing path-component checks and rejects exact reserved `DEFAULT`. The OpenVPN ACL snapshot applies it before reading route data or publishing files. Added tests for `DEFAULT` rejection, case-sensitive ordinary names, null/empty/dot and path traversal inputs.
- Extended the VPN lifecycle source-contract checker and workflow path filters so source integration and the host regression run on relevant changes. The test compiles through the existing OpenVPN server lease policy test step.
- OpenVPN 2.5 manual documents this fallback behavior: https://openvpn.net/community-docs/community-articles/openvpn-2-5-manual/ . No local compile or router runtime test is claimed; exact-head Actions must pass.
- Parent main SHA: a6f655e57953a3e95a062daada36afdc46e23a82.
- THIS COMMIT.

---

## 2026-12-23 — Make DBDC firmware cross-build compatible with CMake 4

- Exact-head DBDC run #51324741958 on 909c56b581cc2dda9f533d8295058b4bc0019031 exposed a reproducible build-system failure for JCG-Q10Pro/BOARD_MT7915_DBDC: vendored Mbed TLS 2.28.8 requests a CMake minimum older than 3.5, and current Ubuntu runner CMake 4 rejects that compatibility range before the DBDC RC object is compiled. The MT7615 leg was still running at diagnosis.
- Added `-DCMAKE_POLICY_VERSION_MINIMUM=3.5` to the Mbed TLS package's CMake options, matching CMake's own diagnostic without changing the pinned dependency source. The DBDC workflow now asserts this compatibility setting before building.
- Narrowed the DBDC workflow header path filters from two whole-directory wildcards to the exact local headers included by `net_wifi.c`; added only Mbed TLS and shared build-system inputs that affect this firmware compile. Push and pull_request paths remain identical. This prevents unrelated RC headers (including the preceding VPN policy change) from launching two full firmware builds.
- Validation boundary: the CMake override must allow both matrix targets to reach RC binary/TRX verification and artifact upload on the new exact SHA. No local cross-build or physical-router L4 test is claimed.
- Parent main SHA: 909c56b581cc2dda9f533d8295058b4bc0019031.
- THIS COMMIT.

---

## 2026-12-23 — Reject wildcard PPP VPN ACL usernames

- Confirmed the vendored PPPD 2.4.7 implementation defines ISWILD(word) as an exact single-asterisk client name and scan_authfile() accepts it as a match for any peer. A persisted vpns_user_xN="*" could therefore turn one user-specific CHAP secret into an all-client wildcard, contrary to the VPN ACL's per-client identity contract.
- vpn_server_acl_usernames_unique() now rejects the reserved wildcard identity; the existing VPN server ACL snapshot already calls this validator before publishing secrets. Added a policy regression proving * is rejected while valid distinct and case-sensitive usernames remain accepted.
- Exact-head VPN server lifecycle and relevant firmware Actions must pass on the resulting source SHA before this fix is treated as validated. No local compile or physical-router test is claimed.
- Parent main SHA: b4d6d452bfe6652262b6f9df9ab87718df5fe331.
- THIS COMMIT.

---

## 2026-12-11 — Verify xTun firmware CI L3 on exact production SHA

- XY-C1 run #48783642659 for exact production/test SHA `378994b853edcff3849180670ea6f80ef6eb3d31` completed SUCCESS. `Build XY-C1`, `Verify TRX output` and artifact upload all concluded SUCCESS; non-expired artifact #16523736436 (`XY-C1-firmware-378994b853edcff3849180670ea6f80ef6eb3d31`) is 13,001,543 bytes.
- xTun lifecycle #48783642699 and Process inventory #48783642455 had already passed on the same SHA. Firmware CI L3 is now VERIFIED for this exact source; physical-router L4 remains NOT VERIFIED.
- The prior docs checkpoint commit `ef65214083d9d8622c2fbce5367dc6d2e7eddb95` passed all eight triggered exact-head documentation/related suites, including AI handoff #48785212497 and workflow-size guard #48785212418.
- Updated the xTun roadmap row to L3 and changed the next handoff task to the next distinct caller-backed P1 item. No local compile or hardware test claim.
- THIS COMMIT.

---

## 2026-12-11 — Fix xTun empty-DNS startup and checkpoint DDNSTO L3

- Found a startup/teardown asymmetry in `trunk/user/xTun/xTun.sh`: teardown skipped DNS route deletion for an empty optional `DNS`, but startup still queried routes and attempted `ip route add "$DNS"`. An empty setting could therefore fail after earlier tunnel setup work. Commit `378994b853edcff3849180670ea6f80ef6eb3d31` guards DNS-specific route discovery/addition; its regression proves empty DNS does not trigger route discovery or an empty destination and that the tunnel default route remains installed.
- Exact xTun lifecycle #48783642699 and Process inventory #48783642455 PASS on `378994b...`. XY-C1 #48783642659 on the exact same SHA remains IN_PROGRESS: 50 validation steps passed and Build XY-C1 was active; TRX verification and artifact upload pending. No xTun L3 claim yet.
- Reconciled older DDNSTO evidence: source `60d7d13e31eedf2a1fa4c4a308bf2f72b749b340`, test descendant `10d3833abde74925734764f267f21cff34cbe71d`, DDNSTO #48260177231 PASS, Process #48260177245 PASS, XY-C1 #48259889154 Build/TRX/artifact PASS, artifact #16263476267 (12,979,123 bytes). Firmware L3 is verified only for `60d7d13...`; device L4 remains unverified.
- Parent main SHA: `378994b853edcff3849180670ea6f80ef6eb3d31`. No local compile or physical router test claim.
- THIS COMMIT.

---

## 2026-12-11 — Close IPTV bridge readiness, Process contract and AI handoff checks

- Process workflow/checker commit `667ca8aa7938e255fcd91ccd5183e85f00189b4f` replaces a stale direct bridge-config assignment assertion with the actual checked sequence: `bridge_config_status=config_bridge(...)`, status copy, then first-error aggregation. Exact Process lifecycle #48780261130 PASS (150/150).
- The same commit restored the literal cross-session mandate but AI validation identified the exact required `Before context exhaustion` phrase. Handoff commit `42504cf4811d82afc02db8d33507a51487e41d90` now carries it and the mandatory checkpoint; exact AI handoff #48780442104 PASS (7/7).
- Exact-main MiniUPnP SSDP-header #48780441968, select bounds #48780442175, network/lease input #48780442072, NFQUEUE framing #48780441993, options parser #48780441961, UDP datagram framing #48780441953 and 802.1x #48780442019 PASS.
- XY-C1 #48778365064 completed Build/TRX/artifact PASS on production source `1a9f74aec0aadae4cc0e21a6fa53d44b99f79515`; artifact #16520136547 is 13,001,553 bytes with SHA-256 `cbbddbf45ec92f83efed020f0b4f3dd716e56986a3d886bf4ec6d42752c8814b`. L3 verified for this source only; physical L4 unverified.
- No local compile or physical-router test was performed. Parent main SHA: `42504cf4811d82afc02db8d33507a51487e41d90`.
- THIS COMMIT.

---

## 2026-12-11 — Restore exact AI handoff checkpoint phrase

- Exact AI handoff run #48780261141 on `667ca8aa7938e255fcd91ccd5183e85f00189b4f` found one remaining literal contract: handoff must include the exact phrase “Before context exhaustion”. This documentation-only correction aligns the active handoff with the bootstrap validator without changing implementation.
- Process lifecycle #48780261130 on the same SHA remained IN_PROGRESS at last poll; its prior exact-head run #48779658550 had failed at the stale direct bridge-status assignment in the IPTV checker, now replaced by the actual bridge_config_status → operation_status → first-error sequence.
- Parent SHA: `667ca8aa7938e255fcd91ccd5183e85f00189b4f`. New AI check pending. XY-C1 production L3 PASS on source `1a9f74a` (Build/TRX/artifact all SUCCESS). No router L4 claim.
- THIS COMMIT.

---

## 2026-12-11 — Align IPTV checker and handoff contracts with live source

- Exact Process run #48779658550 on `55fb760abb4f2b554a912cf3058431b91adb7139` passed the revised LAN start-order check and then failed at the following IPTV contract: current code assigns `bridge_config_status=config_bridge(is_ap_mode)`, copies it to `operation_status` and records the first error. Replace the stale direct-assignment assertion with this normalized actual sequence.
- Exact AI run #48779930909 on `0382b48e77e379d7603411220f32ef065fb2f9d5` found that the handoff needed the canonical `# Cross-session execution mandate` header and phrase `one atomic main commit` plus the required task, verification and next-action sections. Restore those rather than weakening the validator.
- XY-C1 run #48778365064 on production SHA `1a9f74aec0aadae4cc0e21a6fa53d44b99f79515` completed SUCCESS: Build, TRX verification and artifact upload all PASS; artifact #16520136547 is non-expired (13,001,553 bytes). Firmware CI L3 PASS; router L4 NOT VERIFIED.
- Parent SHA: `0382b48e77e379d7603411220f32ef065fb2f9d5`. The corrected Process and AI checks for this commit are pending. No local compile or physical test claim.
- THIS COMMIT.

---

## 2026-12-11 — Restore mandatory handoff checkpoint and record XY-C1 L3

- Exact-head AI handoff run #48779658480 failed because the R18 handoff dropped the protocol-mandated `Mandatory handoff checkpoint` section and its explicit “document edit is conditional” rule. Restore the required contract and record the newly completed firmware validation without changing production sources.
- XY-C1 run #48778365064, exact production SHA `1a9f74aec0aadae4cc0e21a6fa53d44b99f79515`, is now completed SUCCESS: Build XY-C1, TRX output verification and artifact upload all PASS. Non-expired artifact #16520136547 (13,001,553 bytes) belongs to that exact SHA. Firmware CI L3 PASS; router L4 NOT VERIFIED.
- Parent SHA: `55fb760abb4f2b554a912cf3058431b91adb7139`. AI #48779658480 FAIL on the missing checkpoint section; Process #48779658550 still IN_PROGRESS at last poll. No local compile or router test claim.
- THIS COMMIT.

---

## 2026-12-11 — Repair Process regression workflow indentation

- The normalized LAN startup contract edit in parent `3a99deeb042d5bd580616ab77799b2c3583ac06a` accidentally omitted the heredoc's YAML block indentation on its assertion line. Actions run #48779499661 was registered as a failed workflow-file validation with no regression job returned.
- Restore the exact indentation while retaining the whitespace-normalized assertion that verifies config_bridge → first-error aggregation → return ordering in `start_lan()`. This is a workflow-only correction; no production C behavior changes.
- Parent SHA: `3a99deeb042d5bd580616ab77799b2c3583ac06a`. New Process and AI exact-head checks pending. XY-C1 #48778365064 on production source SHA `1a9f74a` was still in Build XY-C1; TRX/artifact pending. No local tests, firmware L3 or router L4 claim.
- THIS COMMIT.

---

## 2026-12-11 — Make LAN startup integration contract whitespace-stable

- Exact checker commit `ae3ee999881e6d76c9913547a9e3a8eed9a5ca3b` fixed the standalone IGMP helper argument/readiness assertions. Its Process regression #48778594881 reached the inline LAN startup integration step, then failed at line 310 on the `start_lan()` bridge-result aggregation source contract.
- The production `start_lan()` sequence configures the bridge, folds that result into its first-error status, and returns the accumulated status. Replace the brittle raw-text check with a whitespace-normalized ordered assertion over config → aggregation → return; no production C behavior is changed in this test-only correction.
- Parent SHA: `ae3ee999881e6d76c9913547a9e3a8eed9a5ca3b`. Exact-head HTTPD #48778594844 and LLTD #48778594733 PASS; Process #48778594881 FAIL at the stated inline assertion. New exact-head Process and AI validation pending. XY-C1 #48778365064 on production source SHA `1a9f74a` was still building at last inspection; TRX/artifact pending. No local compile, firmware L3 or router L4 claim.
- THIS COMMIT.

---

## 2026-12-11 — Fail closed before starting IPTV listeners on an unready bridge

- restart_iptv_locked() accumulated config_bridge() failure but still launched listeners whose downstream/listener interface is br0. AP-mode start_iptv_proxies() and standalone WAN-triggered IGMP start also lacked an explicit check of lan_interface_readiness_status().
- Add iptv_proxy_bridge_start_status(): startup is allowed only when bridge configuration and live LAN readiness both return zero; negative/unknown statuses normalize to EIO. GNU89 policy tests cover success, either failure source, precedence and unknown values.
- Gate AP boot before udpxy/xupnpd. Router restart passes config_bridge() status into the snapshot-based start helper; that helper still stops old listeners first, then gates all replacements. AP restart also stops old processes before checking and starting replacements. Standalone IGMP start passes bridge status zero and checks live readiness.
- Parent SHA: `815c70762a925d5605bcf66aca2c95ad1ea4c6ba`. Existing exact-head LAN/wait #48774051020, WAN status #48774051043 and AI #48774051329 PASS; Process checker correction 63ad exact run #48775132587 PASS. XY-C1 #48774051179 on firmware source 6868 remained in Build, TRX/artifact pending. New exact-head validation pending. No local test/build claim.
- THIS COMMIT.

---

## 2026-12-11 — Align Process lifecycle integration with bridge readiness rollback

- Exact source SHA `6868b29f21de62d01e1023a8009fdbb0555a4686` corrected the C selector/function shadowing in the shared LAN bridge-service restore helper. Its Process lifecycle run #48774051181 then exposed one remaining stale source-contract block: the checker expected direct `start_lltd()`, `start_infosvr()` and `start_networkmap(1)` calls inside `full_restart_lan()`, while production correctly routed them through the readiness helper.
- Test-only commit `63ad5b9dfc501b883b38a170c865626eefb9540a` now verifies the helper's LAN readiness gate, all three `should_start_*` selector branches and each rollback call's `rc_service_restart_after_stop()` argument.
- Exact 63ad Actions: Process lifecycle #48775132587 PASS; LLTD lifecycle #48775132544 PASS; HTTPD security #48775132613 PASS. On source SHA 6868, LAN/wait #48774051020, DNSMasq #48774051148, WAN DHCP #48774051259, AI handoff #48774051329, Process inventory #48774050971, AP/router #48774051039 and NVRAM #48774050875 PASS. XY-C1 #48774051179 remains in Build; TRX/artifact pending. No local compile or router test claim.
- THIS COMMIT.

---

## 2026-12-11 — Fix bridge helper function-name shadowing

- C source review found the bridge helper's integer selector parameters were named `start_lltd`, `start_infosvr` and `start_networkmap`, identical to the functions the helper calls. Those parameters shadowed the functions in C's ordinary identifier namespace, making the call expressions invalid.
- Rename the selectors to `should_start_lltd`, `should_start_infosvr` and `should_start_networkmap`; preserve actual function calls and all caller stop predicates. Add source-contract assertions against the shadowing declarations.
- Parent SHA: `f0e40c98e5cc7ede6fa05667baf1be2df1fd6ce2`. Exact parent LAN workflow #48773536344 PASS and AI handoff #48773536358 PASS; that checker/docs-only commit did not run a firmware build. This production-source correction awaits exact-head Actions. No local compile claim.
- THIS COMMIT.

---

## 2026-12-11 — Align LAN rollback contracts with the shared bridge readiness gate

- Exact SHA `4bdab38a338130bbd6b8e986d39d83a7f8632671` exposed three stale source-contract assumptions after bridge-bound services were centralized: LAN bridge/wait #48773258676 expected a whitespace variant of the helper call (corrected on `e1ef7606`); DNSMasq #48773258422 still required direct LLTD/infosvr/networkmap calls in rollback blocks; WAN DHCP callback #48773259030 made the same direct-call assumption in the LAN rollback contract.
- The latter two production paths correctly route those launches through `lan_restart_start_ready_bridge_services()`, carrying all three `rc_service_restart_after_stop()` predicates. Their checkers now pin the helper call and its per-service stop-success predicates while retaining the direct logger restore contract.
- This is checker-only; no production source changed. Exact-head DNSMasq, WAN DHCP, LAN bridge/wait, Process and AI checks are required after this test synchronization. No local test or firmware build claim.
- THIS COMMIT.

---

## 2026-12-11 — Fix bridge source-contract whitespace assertion

- Exact 4bd LAN workflow reached and passed both GNU89 C regressions, then failed only because the source checker expected no space after the normal helper call's opening parenthesis. The checker first collapses C whitespace with `" ".join(...)`, so the expected call must contain that space.
- Correct the expected compact text; the substantive helper checks (all five call sites, all three launch bodies, and four rollback predicates) were evaluated before the failed assertion.
- Parent SHA: `4bdab38a338130bbd6b8e986d39d83a7f8632671`. Process #48773258908 and AI #48773258369 PASS. LAN #48773258676 had the single source-contract assertion failure after C tests PASS. XY-C1 #48773259164 still building at last poll. New exact-head validation pending.
- THIS COMMIT.

---

## 2026-12-11 — Gate every LAN restart bridge-bound service restoration

- The first `e338b229` readiness check covered only the normal full_restart_lan() path; four early-abort rollback branches separately restored LLTD, infosvr and networkmap after confirmed stop operations. Those calls could bypass the new br0 readiness gate.
- Centralize all five launch groups in one helper. Normal path requests all three daemons; recovery paths retain each rc_service_restart_after_stop() predicate and restore only confirmed stops. The helper checks current LAN readiness before any launch and preserves the readiness failure if it refuses startup.
- Strengthen the workflow source contract to require exactly five helper call sites, all three launch functions only inside the helper, and all four recovery predicates. Existing policy tests cover success and nonzero/unknown readiness.
- Parent SHA: `e338b2294074af552972e727042c3daea25873bb`. LAN bridge/wireless wait #48772716859, Process #48772716596, AI #48772716732 and AP/router consumer #48772716450 PASS. XY-C1 #48772716692 was still building; TRX/artifact pending. New exact-head validation pending. No local test/build claim.
- THIS COMMIT.

---

## 2026-12-11 — Gate LAN-bound daemons on confirmed bridge readiness

- full_restart_lan() stopped infosvr, LLTD and networkmap before changing the LAN interface, but restarted them unconditionally after start_lan(). If start_lan() failed before configuring br0, these daemons could still launch against an unready bridge.
- Recheck lan_interface_readiness_status() and only restart the three IFNAME_BR-bound services on confirmed success. Otherwise leave them stopped and preserve/log the readiness error.
- Add GNU89 policy coverage for success and nonzero/unknown readiness, plus source-contract assertions that all three production launches remain inside the readiness gate.
- Base SHA: `9c977a54c0560908f664ceeeab8a1e67388844a9`. xTun lifecycle #48771569426, Process #48771569309 and AI handoff #48771569307 PASS. XY-C1 #48771569324 was host-only; Build/TRX/artifact SKIPPED. New exact-head validation pending. No local test/build claim.
- THIS COMMIT.

---

## 2026-12-11 — Align route-unknown xTun test with independent cache flush

- Exact-head xTun lifecycle #48771291746 failed because an older assertion rejected every `ip` command when checked route NVRAM was unavailable. The production contract now permits exactly one independent operation in that state: `ip route flush cache`.
- Tighten the fixture to require exactly one logged `ip` invocation and verify that it is the cache flush. This still rejects route/rule inventory and per-interface mutation; the separate status-62 injection test remains.
- Parent SHA: `66a9163d871ba2f89ab8d5adbeb1fc2a5ebbbd5d`. Previous exact-head xTun test was FAIL at the stale assertion; Process #48771292309 and AI handoff #48771291794 PASS. XY-C1 #48771291928 had not started Build XY-C1. New exact-head validation pending.
- THIS COMMIT.

---

## 2026-12-11 — Isolate the xTun route-cache failure-injection stub

- The cache-flush regression follows a teardown idempotence fixture that overrides shell `ip()`. A scoped ip stub is installed for this case to log to XTUN_NETWORK_LOG and return the injected status 62 for `ip route flush cache`; this prevents the earlier fixture's default-success return from masking a skipped call.
- This test-only correction verifies the prior net_stop source change, which attempts cache invalidation with unknown checked config while avoiding route-specific operations.
- THIS COMMIT.

---

## 2026-12-11 — Preserve gateway routes during xTun route ownership checks

- DNS and default route matchers compared destination and exact `dev` tokens but still accepted a route containing `via`. Such a gateway route is not the direct route xTun installs; teardown could delete a foreign route, and startup could skip its required direct route.
- Both matchers now reject gateway routes. Regression covers DNS and default routes with `via` on the same interface: startup does not claim them and teardown leaves them untouched.
- Parent SHA: `2a0b2acc38ca3ebfb87b7e15780a6a25b1a82292`. xTun lifecycle #48770138909, Process inventory #48770138933 and AI handoff #48770138868 PASS; XY-C1 #48770139010 was pending before Build XY-C1. Exact-head validation for this source change is pending. No local test/build claim.
- THIS COMMIT.

---

## 2026-12-11 — Make xTun default-route setup idempotent and interface-exact

- net_start() unconditionally added the policy-table default route, so repeated starts or partially retained routing could fail with EEXIST. It now queries the target table and adds only when an exact "default ... dev <IFACE>" entry is absent.
- net_stop() previously used substring matching for "default dev $IFACE", which could confuse tun0x with tun0. Start/stop now share an iproute2 field matcher for the exact default destination and device token; query failures propagate rather than being treated as absence.
- Regressions cover a near-match interface, idempotent repeated start, exact route deletion and a failed route-table snapshot (status 68) blocking both insertion and deletion.
- Parent SHA: 19d5ee6cd5793019652bce96d1989591bcbcea68. xTun #48769837083, Process #48769837153 and AI #48769837117 PASS. XY-C1 #48769837195 was in progress before firmware-input detection; Build/TRX/artifact pending. This source SHA requires its own exact firmware run.
- THIS COMMIT.

---

## 2026-12-11 — Match xTun fwmark rules using canonical exact tokens

- xTun passed `0x023/0x023` to iproute2, but the bundled 5.12 formatter prints the same 32-bit value as `0x23/0x23`. The literal grep therefore missed the already-installed rule and could add duplicates on each start; its table substring check could also accept `lookup 2001`.
- Normalize the mark and use exact `fwmark` and `lookup` field comparisons. Lifecycle regressions cover canonical existing rules, a longer table ID, and a different mask.
- Parent source SHA: `5cc37b8cb42baca9d32e476ebb997cb8cc64bca0`. xTun lifecycle #48769188277, Process inventory #48769188346 and AI handoff #48769188492 PASS; XY-C1 #48769188485 had Build XY-C1 IN_PROGRESS. Exact-head checks for this change are pending. No local shell test or firmware build is claimed.
- THIS COMMIT.

---

## 2026-12-11 — Match xTun DNS routes by exact destination and device

- net_start() and net_stop() used substring grep for "$DNS dev $IFACE". A route to the configured DNS address through a similarly prefixed interface (for example tun0x while xTun uses tun0) could be mistaken for the exact route: start would skip installing the required DNS route, and stop could try to remove a route it did not own.
- Added one iproute2 field matcher requiring exact destination field and exact token following "dev"; both start and teardown use it. Lifecycle regressions cover a near-match interface, an exact existing route that must not be duplicated, a near-match route that must not be deleted, and exact route removal.
- Parent source SHA: 2760a1fb7bd0b2c2b246131457c11ec40312ebaf. xTun lifecycle #48768663492, Process inventory #48768663865 and AI handoff #48768663600 PASS. XY-C1 #48768663536 was pending before input detection; new source SHA needs its own exact Build/TRX/artifact check.
- THIS COMMIT.

---

## 2026-12-11 — Keep xTun startup chains intact when hook detach fails

- net_start() previously treated any iptables -N failure as “chain exists”, ignored failure to remove the parent jump, and proceeded to flush/zero the chain. This could mutate an active NAT/filter/mangle chain while it was still referenced.
- The start path now checks the exact chain declaration snapshot, returns the original creation error if the chain is absent, checks every parent-hook detach, and flushes only after all relevant hooks are gone. Added independent NAT/filter/mangle failure injections (65/66/67) with assertions that -F and -Z are not called after detach failure.
- Exact parent SHA 9af4e1caca5cc1eaa34e3f9b4b76ecd57806a260 passed xTun lifecycle #48767701145, Process inventory #48767701327 and AI handoff #48767701191. XY-C1 source builds for prior 32f/a92 SHAs and test-only 9af validation were still pending; this new xTun source SHA requires its own Build/TRX/artifact gate.
- THIS COMMIT.

---

## 2026-12-11 — Match exact xTun policy route-table names during start

- net_start() selected stale policy rules with substring index($0, "lookup " table), so table xTun could also match and delete policy rules for xTun_backup or xTun2. Replaced it with token-by-token lookup-name equality and numeric priority validation.
- Added regression input with three similar table names; only the priority using exact table xTun may be deleted.
- The 51b xTun run #48767299844 passed syntax and failed-status checks but the success subprocess inherited XTUN_NVRAM_FAIL_KEY=xTun_iface/status 48 from the previous test. This test-only follow-up clears those two variables for that child.
- In parallel, source SHA 32f exposed a malformed CLI regression block in xTun run #48766982692. The corrected test-only 51b commit rebuilds the full block; its exact Actions were pending at last poll. XY-C1 #48766982691 for source 32f had reached Build XY-C1; TRX/artifact pending.
- THIS COMMIT.

---

## 2026-12-11 — Repair xTun CLI regression block after exact-head test failure

- Source SHA 32f763ec17a6d340ef4338267408d7ebbabba949 passed POSIX syntax and earlier network-start, ACL, network-stop and idempotence tests, but xTun lifecycle #48766982692 failed at the newly inserted NVRAM/CLI block. Job log showed a malformed grep line split the words "must not configure routes" into separate path arguments; this was a test fixture assembly error.
- Rebuilt the entire block from the clean 515dae3 parent fixture. It tests first-error status 48 vs later net_stop 62, the actual stop subprocess status 49, successful status 0 and unknown command status 1.
- AI handoff #48766982756 PASS. Process inventory #48766982721 and XY-C1 #48766982691 were still running. The latter is the exact production source SHA 32f and should be followed through Build/TRX/artifact.
- THIS COMMIT.

---

## 2026-12-11 — Preserve xTun teardown and command-dispatch exit status

- Caller-level review found xtun_teardown() overwrote an initial checked-NVRAM failure with a later net_stop error instead of preserving the first error. It now retains the NVRAM status while continuing firewall cleanup, ACL deletion and daemon signalling.
- The top-level dispatcher invoked stop/start/restart but its final conditional returned success for most non-127 failures. It now resolves commands before invocation, preserves argument boundaries, and exits with the lifecycle function's exact status.
- Regression extends the status-48 case with later net_stop status 62, tests the actual xTun.sh stop process with status 49, checks successful stop status zero, and rejects an unknown command.
- Parent main SHA: 515dae3dfaa13f1d59e4b381ff3ba6ea06d0d392. Exact-head xTun, Process inventory, AI handoff and XY-C1 Build/TRX/artifact checks required after this source change. No local test/build claim.
- THIS COMMIT.

---

## 2026-12-11 — Add xTun package to exact-source XY-C1 firmware validation

- xTun lifecycle #48766147149, Process lifecycle inventory #48766147093, AI handoff #48766147111 and the seven triggered MiniUPnP/802.1x regressions all PASS on exact source SHA 432cbe44b477e8185cb856996dc7d6269f574cef.
- XY-C1 did not run for that source because its push path filter omitted trunk/user/xTun/**. The package Makefile's romfs target installs xTun.sh into firmware; add the full package path to the XY-C1 trigger so later xTun source changes get Build, TRX verification and artifact validation.
- The next source slice is a CLI dispatcher status propagation defect found in xTun.sh. No firmware L3 or physical-router L4 is claimed for prior xTun changes.
- THIS COMMIT.

---

## 2026-12-11 — Guard xTun chain cleanup when firewall detach fails

- Exact xTun run #48765434777 on 0f88a7f first exposed a test stub that ignored the production -t filter -S table argument; 54a1b2e corrected the assertion, but the fixture still needed independent nat/filter/mangle state to test idempotent cleanup accurately.
- net_stop now skips flushing/removing a chain if its parent jump could not be detached, preventing cleanup from silently weakening the still-active firewall. Independent tables and routes are still attempted and the first status is returned.
- The regression models hook removal and per-table state, retains the status-63 failure case, and verifies repeated stop on absent resources. The roadmap entry is compressed after AI check #48765434761 reported 131168 bytes against the 131072-byte cap.
- Parent main SHA: 54a1b2e02602fcca949395d7e58b618152bfed2d. Exact-head xTun, Process inventory and AI handoff checks are required.
- THIS COMMIT.

---

## 2026-12-11 — Fix xTun filter-cleanup assertion exposed by lifecycle CI

- The xTun lifecycle run #48765747948 on a6bb599 failed in the pre-existing production net_stop regression before reaching the new checked-NVRAM cases. The filter helper passes the explicit iptables table argument (`iptables -t filter -D FORWARD -j xTun`), but its test searched for a command without `-t filter`; the assertion was stale relative to the function's interface.
- Corrected the expected command line to match the actual table-qualified invocation. Shell syntax passed on the failing run; the remaining xTun lifecycle coverage must rerun on the corrected SHA.
- The same SHA's Process lifecycle inventory #48765747970 and 802.1x safety #48765747921 passed. AI handoff #48765748027 failed solely because the roadmap was 131,168 bytes, 96 bytes over its 131,072-byte hard limit; retain this as a separate documentation repair.
- Parent main SHA: a6bb599d6c944cf046929bfcf0cccf9e2481a3a2. No local shell test result is claimed.
- THIS COMMIT.

---

## 2026-12-11 — Make xTun distinguish failed NVRAM reads from empty configuration

- A direct audit of the bundled NVRAM CLI confirmed that legacy `nvram get` deliberately returns success even when `nvram_get_checked()` fails: the `get` branch only prints a non-NULL value and never sets the CLI error status. The explicit `get_checked` command is required to distinguish backend failure from a successfully absent/empty key.
- xTun previously performed eight unchecked legacy reads at script load. A backend failure could leave IFACE, CIDR, server, port, key, DNS and blacklist empty while the command returned success; `start` could then launch a malformed tunnel and mutate routes/firewall with incomplete configuration.
- Removed eager reads and added an all-or-nothing checked snapshot. Startup returns the first read status before daemon or network mutation. Teardown remains available during an NVRAM outage: it still attempts static firewall cleanup and daemon signalling, reports the read error, and skips interface-specific route changes while the route configuration is UNKNOWN.
- Updated the NVRAM test double to the checked CLI, added status-47 startup and status-48 stop failure regressions, and directly asserted that production `net_stop` skips route commands when configuration is unknown while still removing independent firewall hooks.
- Parent main SHA: 0f88a7fbc5baacc796a5931103b918c9ebd4a060. Exact xTun lifecycle, Process inventory and AI handoff workflows must pass on the new commit. No local shell execution or firmware build is claimed.
- THIS COMMIT.

---

## 2026-12-11 — Preserve xTun network teardown failures and idempotent stop

- net_stop() ignored iptables, route and policy-rule deletion failures; the trailing route-cache flush could mask an earlier error and make teardown report success while firewall/routing state remained.
- Teardown now checks live iptables/routing snapshots before mutation, propagates inventory and deletion errors, treats confirmed absence as a no-op, removes duplicate hooks with a bound, attempts independent cleanup stages, and returns the first error.
- The lifecycle regression injects NAT hook removal status 63, requires filter/mangle and route-cache cleanup to continue, and verifies repeated stop with absent resources succeeds.
- Parent main SHA: 10c81f8ccdf8cc588ce84ed7e77f6ae9f45a0172. Exact-head xTun lifecycle and Process inventory Actions are required after this commit. No local checkout or shell test claim.
- THIS COMMIT.

---

## 2026-12-11 — Correct xTun ACL regression fixture newline escaping

- The first xTun ACL workflow run #48764694516 failed at the new test with “ACL add hid an earlier ipset failure”. The production ACL function correctly processed the fixture as a single item because its host test had emitted literal backslash-n sequences instead of two newline-separated entries; the ipset stub also logged a literal escape sequence.
- Corrected the two POSIX `printf` formats to emit actual newlines. The network-start propagation regression passed in the same run; this correction changes the ACL fixture only.
- Parent main SHA: 891fe9cd200a892f1d75488f290952dc7e49a28a. Re-run the xTun lifecycle regression and inspect exact-head Process / AI documentation checks. No local test result is claimed.
- THIS COMMIT.

---

## 2026-12-11 — Preserve the first xTun ACL entry error

- Follow-up caller review found that `acl()` had the same status-masking pattern as the previous `net_start()`: its `while read` loop returned only the last `ipset` operation's status. A failed first blacklist entry followed by a successful later entry could let startup report complete ACL installation.
- Reworked ACL parsing to use `IFS= read -r`, quote the list path and every ipset argument, validate add/delete action, and retain the first failed ipset status while still attempting later entries. A missing optional list remains a successful no-op.
- Added production-function regressions for both add and delete: the first entry returns status 61/62, the second succeeds, and the function must retain the first error while proving both entries were attempted.
- Parent main SHA: dd26c71e30db2347fd2d45bbc80d0e833b303248. The xTun network-start fix at dd26c71 is pending its exact-SHA workflow result; this commit triggers a fresh xTun lifecycle validation for the combined state.
- THIS COMMIT.

---

## 2026-12-11 — Make xTun network setup fail on its first incomplete operation

- A caller-backed P1 defect appeared in the new xTun lifecycle path: `start()` now checks `net_start`, but the production `net_start()` ignored the status of sysctl, rp_filter writes, iptables/ipset and route commands, then returned the status of its final `ip route flush cache`. A failed firewall installation could therefore be reported as successful and prevent the caller's rollback.
- Added immediate status propagation for the ordered network setup, checked procfs writes, quoted interface/rule arguments, and checked route/rule discovery before mutation. Existing-chain reset operations are checked instead of allowing a later success to hide a failed flush/zero.
- Extended the xTun lifecycle fixture to call the real production `net_start()` against a temporary procfs root and injected command stubs. An injected NAT rule failure (status 53) must be returned unchanged and must prevent later POSTROUTING/routing operations; the ordinary start orchestration still uses its separate injected `net_start` stub.
- Parent main SHA: 21ed8de70520dfbca17a8e2519aa1dada1fdacfa. Exact xTun lifecycle, Process inventory and XY-C1 validation are required on the new SHA. No local checkout or firmware build claim.
- THIS COMMIT.

---

## 2026-12-11 — Keep the Adbyby firewall fixture compatible with checked NVRAM

- Exact-SHA Adbyby run #48763035040 on 91d44f1 passed the newly added checked-selector regression and all earlier lifecycle, process-identity, download and DNS publication tests, then stopped in `firewall_snapshot.sh` after the firewall/ipset postcondition marker.
- Root cause: that host fixture's fake `nvram` executable accepted only legacy `get`. After `adbyby_refresh_nvram_state()` correctly switched to `get_checked`, the mock's permissive catch-all returned success with empty values. The later blockip fixture then ran with an invalid configuration snapshot. This is a stale test double, not a failure of production NVRAM code.
- The fixture now maps `get` and `get_checked` to identical deterministic values. The source checker requires the checked form so a future lifecycle snapshot API change cannot silently leave this fixture stale. The dedicated lifecycle test separately injects checked-read status 41 and verifies no NVRAM write or daemon teardown.
- Parent main SHA: cf7dc743ef3903acf230fe93590cd60c19848169; concurrent xTun startup/teardown commits c6cae77 and cf7dc74 are retained unchanged. Process inventory #48763035049 and AI handoff #48763035051 PASS on 91d44f1. XY-C1 #48763035075 was still in progress at last poll. Exact-SHA Adbyby rerun and current-head CI remain to be checked.
- THIS COMMIT.

---

## 2026-12-11 — Fail closed when Adbyby restart cannot read checked NVRAM state

- `adbyby_refresh_nvram_state` used legacy `nvram get` for the enable selector and the rest of the restart snapshot. A backend read failure that the legacy getter presents as an empty value could pass the existing empty-selector allowance; restart would then stop the running daemon and treat the service as disabled.
- Switched all eight lifecycle snapshot reads to `nvram get_checked`, preserving the backend status before transient-state writes or daemon teardown.
- Extended `tests/lifecycle_lock.sh` to make the legacy getter succeed with an enabled value while the checked selector read fails with status 41. The regression requires status 41 to propagate and verifies there are no NVRAM writes, stop calls or replacement starts. Existing stop cleanup on read failure remains covered.
- Updated the source checker to require checked reads for all eight values and the regression marker. The existing Adbyby workflow already includes this test and checker.
- Parent main SHA: bbef7e1de7b36e41cd5e46952e19f3f8f40bca30. Exact-SHA Adbyby configuration/lifecycle, Process inventory and XY-C1 Actions are pending for the new commit. No local checkout/runtime test is claimed.
- THIS COMMIT.

---

## 2026-12-11 — Restore exact cross-session handoff contract headings

- AI handoff run #48759882266 on 37c044f failed because the handoff used a second-level cross-session heading, omitted the literal phrase “one atomic main commit”, and labelled the verification section “Verification state”. The validator requires the exact heading and wording, in addition to the end-of-session checkpoint that was restored in R15.
- Normalized the handoff headings and atomic-commit wording without changing production source or regression code.
- Latest product-source SHA 0320b7d: SQM regression #48760112187 PASS; Process inventory #48760112000 PASS; XY-C1 #48760112027 IN_PROGRESS at last check. L3 remains pending on exact Build/TRX/artifact completion.
- THIS COMMIT.

---

## 2026-12-11 — Repair SQM rollback regression splice and restore handoff checkpoint contract

- The R14 source guard commit was correct, but its start_status.sh insertion had split the existing successful-empty IFB fallback assertion, causing SQM #48759641764 to fail at shell syntax. Rebuilt the test from the complete parent fixture, kept the empty-result fallback assertion intact, and added the failed-query/no-cleanup/recovery-marker regression.
- AI handoff check #48759641933 also caught that the R14 checkpoint had omitted the mandatory end-of-session accuracy checkpoint. Restored the required section and retained the exact-SHA validation boundary.
- Both failures were identified from their actual Actions job logs. This correction changes the test harness and handoff only; the start-sqm production guard remains in the preceding main commit. New exact-head SQM, AI handoff, Process and XY-C1 runs must be checked after this commit.
- THIS COMMIT.

---

## 2026-12-11 — Fail closed when SQM startup rollback cannot verify IFB association

- start-sqm previously ignored a nonzero get_ifb_associated_with_if() status when sqm_start failed before populating DEV. An unreadable or unrecognized tc filter snapshot was then treated like an empty result, and rollback could delete the interface-derived IFB despite lacking evidence that it belonged to this shaper.
- The rollback path now distinguishes successful-empty discovery from a failed/UNKNOWN observation. On query failure it logs the tc status, skips destructive cleanup, retains the pre-published state marker for a later retry, and returns the original shaper-start status. An explicitly selected DEV and a successful-empty legacy fallback retain their existing behavior.
- Extended start_status.sh with tc-discovery status 46; the regression asserts no IFB-name fallback, no shaper cleanup, recovery-marker retention and preservation of the primary start status 17. Existing successful discovery/fallback cases remain covered.
- Parent main SHA: 3f35f1bcd511257278d9145a7e90fa4a159943b0. The exact-SHA SQM, Process inventory and XY-C1 runs on the new commit must be checked after push. Parent SQM #48759383040, Process inventory #48759383167 and XY-C1 #48759383078 were still IN_PROGRESS at last observation. No local checkout/test or new L3 claim.
- Historical SQM run #48758099039 failed because the test harness sourced defaults with nounset enabled while SCRIPT was unset; 9a881f4 and bdabda74 corrected the harness. The later SQM regression #48758965465 on 58d43cb passed.
- THIS COMMIT.

---

## 2026-12-11 — Validate complete mount-source paths before hotplug classification

- `services_stor.c::is_valid_storage_device()` previously accepted any `/dev/sd` prefix. A lookalike such as `/dev/sda-backup` cannot match a `/proc/partitions` row and could be mistaken for an ejected disk while the real backing device remained mounted.
- Added `storage_hotplug_device_path_is_valid()` to validate full `/dev/` sources against canonical SCSI/MMC names. The central mount filter and swap-mount lookup now share it. GNU89 policy cases cover valid SCSI/MMC paths, feature gating, malformed suffixes, prefix aliases, UUID/mapper aliases and unsupported NVMe names; the workflow contract binds both callers to the regression.
- Source/test/workflow commit: `fa22a4c7dbbe03cf0c4ecf1ea67c32ae302e6405`.
- Exact-SHA Actions: storage hotplug #48749314895 PASS; NVRAM #48749315152 PASS; Process inventory #48749314906 PASS; storage workflow syntax #48749315357 PASS; workflow-size guard #48749315095 PASS. XY-C1 #48749314912 was IN_PROGRESS: host/source steps PASS, Build running, TRX/artifact pending. No local checkout/compiler; L3 NOT VERIFIED for fa22a4c; L4 NOT VERIFIED.

---

## 2026-12-11 — Match swap files to the deepest mounted filesystem

- Storage eject previously associated a swap-file path with any matching ejected ancestor mount, even when a deeper active mount shadowed that directory. The classifier now selects the deepest matching mountpoint before checking its backing device, preventing an unaffected nested disk's swap file from being passed to `swapoff()`.
- Source sequence: `ae297144967aab43d151378ebe26cb9e9570866c` (initial deepest-mount slice), `16ffa1b2b9c4869565eb64ce2cf6c6ee1bcf622e` (empty-string guard correction), `6aff16d6f77022129c63d1725c1d0e217e19df47` (device-aware lookup), `1c6be7b7fba0dde4eda95e402f22080db45c64ed` (source-contract sync), `0e7ab62616dadb78578ca805bdc5b0d68a28c9c5` (canonical swap-mount names), and `fa22a4c7dbbe03cf0c4ecf1ea67c32ae302e6405` (shared full-path validation).
- Final exact-head storage hotplug regression #48749314895 PASS; XY-C1 #48749314912 still requires Build, TRX and artifact upload before L3 can be assigned. Physical-router L4 NOT VERIFIED.

---

## 2026-12-11 — Classify swap files by their deepest mounted filesystem

- `storage_ejected_swap_file_is_on_ejected_mount()` previously returned true when a swap-file path was below any ejected mount ancestor, even if a deeper mount on an attached disk shadowed that ancestor. This could unnecessarily `swapoff()` a swap file backed by an unaffected nested disk.
- The caller now selects the deepest matching mountpoint before testing whether that mount's device is absent. Added `storage_ejected_mountpoint_is_more_specific()`, cases for nested/parent/root depth, and a workflow source contract binding the production selection to the policy test.
- Source/test/workflow commit: `ae297144967aab43d151378ebe26cb9e9570866c`; follow-up `16ffa1b2b9c4869565eb64ce2cf6c6ee1bcf622e` corrected the helper's empty-string guard before validation.
- Exact final-SHA Actions last observed: storage hotplug #48747114267 IN_PROGRESS (eject regression pending); XY-C1 #48747114159 IN_PROGRESS (Build/TRX/artifact pending); process inventory #48747114265, NVRAM #48747114133 and HTTPD #48747114220 IN_PROGRESS; AP/router #48747114127 PASS. The previous ae297 run #48747037369 was cancelled after the follow-up push. No local host compile; no L3 claim for 16ffa1b. L4 NOT VERIFIED.

---



## 2026-12-23 — nftables native build and parser hardening

- Added production nftables daemon compilation to the MiniUPnP nft callback workflow so backend code is compiled against native libmnl/libnftnl headers.
- Hardened nft expression parsing against missing/short attributes, invalid register selectors, NULL register pointers, stale register state, OIF/IIF mix-up, unaligned reads, and parser fallthrough.
- Table callback now discards a single unsupported/malformed expression rule without failing the whole rule-list dump.
- Native build verification remains an explicit gate; see workflow run #51349289403 and the handoff diagnostic block above. No claim of successful native build is made here.
