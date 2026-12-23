# Cross-session execution mandate

This repository is maintained continuously across ChatGPT conversations. Treat each session as the next bounded work period of the same developer. Spend effort on source fixes, focused regression tests, validation, and small atomic commits rather than repeating completed audits or writing progress-only summaries.

- Recover the live repository state once at session start; do not replay completed audits.
- For each logical slice: inspect code, make the smallest safe source change, add regression coverage, run relevant tests, create all blobs and one complete Git tree, create one commit, then move main with a non-forced expected-SHA compare-and-swap.
- Never force-push, publish partial multi-file commits, or claim unobserved test/Actions/build/device results. A pending independent workflow is not a reason to stop.
- Before context exhaustion, leave one accurate handoff checkpoint and one atomic main commit.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect the live repository state and record the exact source SHA, current Actions evidence, remaining verification boundary, and the first concrete task for the next session. A relevant exact-head Action changing from PENDING to PASS/FAIL is checkpoint information. If all checkpoint facts and the first action are already accurate, explicitly conclude the check with no file change and no commit. Keep this file as one compact live checkpoint, not a rolling archive.

## Current repository state

- Repository: Arlene206/padavan-4.4-2; active branch: main.
- Current source base: 09d0cd4ba6eaec4f8ab30e4365ed808f0f5e7ab4; this child aligns the indexed-getter errno checker with the new snapshot-based error contract.
- Frozen backup: backup/pre-plugin-overhaul-2026-11-14 at 72f4f157a084f8184b9597ca5bf334b8080e5807. Never modify it.
- Follow AI_BOOTSTRAP_PROMPT.md and AI_DEVELOPMENT_PROTOCOL.md. Work on main only; no branches/PRs and no force pushes.

## Active task and exact Actions evidence

- NAT-PMP §3.3 retry recovery reuses existing explicit redirects for the same client/protocol/internal port, rechecks permissions, and renews only NAT-PMP-owned mappings. Failed NAT-PMP mapping responses clear unassigned external port/lifetime fields; finite UPnP/admin mappings remain unchanged.
- Legacy iptables get_redirect_rule_by_index() now snapshots chain/iterator backend errors and restores them after cleanup. Its exact-production-getter regression compiles/runs under both legacy pointer-handle and IPTABLES_143 value-handle APIs, including injected init/chain/iterator failures and errno-clobbering cleanup.
- Exact 87f1237, cc0f434, and 254e89f config failures were test-harness compile/dependency issues. The fa92b43 test fixture was then corrected for match-data alignment and external-port host byte order.
- On exact 09d0cd4, the entire runtime regression step passed: both legacy and value-handle builds each reported the production IPTC helper and indexed getter PASS. The MiniUPnP config run #51404021372 then failed at the next source-checker step because its older generic assertion still expected the indexed getter to contain direct errno==0 / errno=EIO normalization, while the getter now uses lookup_errno snapshots. The indexed getter's dedicated order/capture/restore checker below already matches the new implementation.
- This child removes the stale generic assertion for the indexed getter while retaining it for get_nat_redirect_rule(), whose direct errno-normalization contract is unchanged. The indexed lookup is still checked separately for init capture, chain/iterator capture, per-call errno reset, preservation across iptc_free(), and final ENOENT normalization.
- Exact 09d0cd4 host checks passed: 802.1x #51404021600; UDP #51404021476; network/lease text #51404021594; select bounds #51404021566; AI handoff #51404021540; NFQUEUE #51404021515; SSDP M-SEARCH #51404021672; HTTPD #51404021587; options parser #51404021464. MiniUPnP config #51404021372 failed only at the stale source assertion after prior runtime/compiler steps.
- The independent next protocol defect is PCP PEER endpoint projection: when conntrack finds an existing outbound mapping, current code copies the translated port but still formats the request's Suggested External Address for the installed peer SNAT rule and response. RFC 6887 §12.3 expects the existing mapping's external address and port to be reported.
## Recent MiniUPnP protocol work already present on main

- NAT-PMP lifetime-zero deletion stages owned mappings before firewall deletion, preserves non-owned entries, and attempts all staged deletes after individual failures.
- NAT-PMP optional descriptions are initialized before indexed lookup; source-address inet_ntop failure drops the packet immediately.
- NAT-PMP §3.3 retry recovery reuses existing explicit redirects, rechecks permission, and renews only NAT-PMP-owned mappings. Finite UPnP/admin mappings are unchanged; transient outbound-TCP-SYN conntrack mappings remain a separate audit.
- Failed NAT-PMP mapping response fields now clear external port/lifetime on nonzero result codes; success fields are preserved. GNU89 cases cover result codes 2/3/4 and nullable outputs.
- PCP optional descriptions are initialized before indexed peer/redirect/pinhole lookups; PCP address-conversion failures fail closed.
- The concurrent parent commit also hardened iptables indexed getter errno propagation, with a standalone test harness covering both pointer-handle and value-handle API shapes.

## Verification boundary

- Exact 09d0cd4 MiniUPnP config #51404021372 compiled and executed all new indexed-getter runtime tests for both IPTC API variants successfully, then failed in scripts/check_miniupnpd_iptables_errno.py at a stale assertion that expected direct errno=EIO handling inside get_redirect_rule_by_index().
- This child narrows that direct-errno assertion to get_nat_redirect_rule() and retains the indexed getter's separate lookup_errno ordering checks. Exact-head CI must prove the complete config job now passes the checker and downstream steps.
- Exact 09d0 host checks listed above passed. No same-SHA firmware/TRX/artifact result or physical-router L4 test is claimed; frozen backup remains untouched.

## Exact first action for the next GPT

Check the exact-head MiniUPnP config run for the narrowed source checker and require all runtime/source steps to pass. Then continue the PCP PEER endpoint fix: on conntrack result 1, copy the translated AF_INET/AF_INET6 address into pcp_info_t-owned storage and the translated port into the response, format the SNAT address only after this selection, and add GNU89 ASan/UBSan tests for IPv4 mapping, IPv6 preservation, unsupported family, and NULL inputs. Run the native nft build when present; no idle waiting.
