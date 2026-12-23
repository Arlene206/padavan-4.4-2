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

