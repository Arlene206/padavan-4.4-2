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
- Current source base: 21344bec8d44e769b566c2226637024bb44649b9; this task makes PCP PEER reuse the complete conntrack-translated external endpoint, not only its port.
- Frozen backup: backup/pre-plugin-overhaul-2026-11-14 at 72f4f157a084f8184b9597ca5bf334b8080e5807. Never modify it.
- Follow AI_BOOTSTRAP_PROMPT.md and AI_DEVELOPMENT_PROTOCOL.md. Work on main only; no branches/PRs and no force pushes.

## Active task and exact Actions evidence

- NAT-PMP §3.3 retry recovery reuses existing explicit redirects for the same client/protocol/internal port, rechecks permissions, and renews only NAT-PMP-owned mappings. Failed NAT-PMP mapping responses clear unassigned external port/lifetime fields; finite UPnP/admin mappings remain unchanged.
- Legacy iptables get_redirect_rule_by_index() snapshots chain/iterator backend errors and restores them after cleanup. Its actual-production-getter regression runs under both legacy pointer-handle and IPTABLES_143 value-handle APIs, including injected init/chain/iterator failures and errno-clobbering cleanup.
- Exact 09d0cd4 config #51404021372 ran and passed the new getter runtime tests for both APIs, but failed at a stale source-checker assertion. Commit 21344bec removed that outdated generic assertion while retaining the dedicated indexed-getter snapshot-order checks.
- Exact 21344 Actions are now all PASS: MiniUPnP config #51404533730 (all regression steps including both indexed getter API runtime tests, checker and remaining suite); AI handoff #51404533920; HTTPD #51404533800; 802.1x #51404533755; SSDP M-SEARCH #51404533747; select bounds #51404533676; network/lease text #51404533839; UDP receive #51404533753; options parser #51404533807; NFQUEUE #51404533813.
- PCP PEER defect fixed in this task: when conntrack matches an existing implicit outbound mapping, the old code reused its translated port but continued to format the request's suggested external IP for both the installed peer SNAT rule and PCP response. RFC 6887 §12.3 requires the suggested endpoint be ignored on a matching mapping and the existing external address and port returned.
- The new implementation copies AF_INET conntrack addresses into PCP IPv4-mapped IPv6 response storage, copies AF_INET6 addresses verbatim, updates the host-order external port, uses the selected sockaddr for SNAT formatting, and keeps the response pointer valid in pcp_info_t-owned storage until serialization. A GNU89 ASan/UBSan helper regression covers IPv4, IPv6, unsupported families and NULL arguments; the existing PCP source checker additionally verifies selection, response-storage lifetime and rule/response order.
- Exact-head Actions for this PCP change must validate the new compile/run step, source contract, and full MiniUPnP suite. No physical router or full firmware/TRX result is claimed.
## Recent MiniUPnP protocol work already present on main

- NAT-PMP lifetime-zero deletion stages owned mappings before firewall deletion, preserves non-owned entries, and attempts all staged deletes after individual failures.
- NAT-PMP optional descriptions are initialized before indexed lookup; source-address inet_ntop failure drops the packet immediately.
- NAT-PMP §3.3 retry recovery reuses existing explicit redirects, rechecks permission, and renews only NAT-PMP-owned mappings. Finite UPnP/admin mappings are unchanged; transient outbound-TCP-SYN conntrack mappings remain a separate audit.
- Failed NAT-PMP mapping response fields now clear external port/lifetime on nonzero result codes; success fields are preserved. GNU89 cases cover result codes 2/3/4 and nullable outputs.
- PCP optional descriptions are initialized before indexed peer/redirect/pinhole lookups; PCP address-conversion failures fail closed.
- The concurrent parent commit also hardened iptables indexed getter errno propagation, with a standalone test harness covering both pointer-handle and value-handle API shapes.

## Verification boundary

- Exact 21344bec config #51404533730 PASS, including both indexed-getter mock API runtime builds, source checker and all later MiniUPnP config regressions. Its AI handoff, HTTPD, 802.1x, SSDP M-SEARCH, select, network/lease text, UDP, options and NFQUEUE host checks also PASS.
- PCP PEER conntrack endpoint changes are prepared as a five-file atomic slice; exact-head CI must confirm the new helper compiles/runs under GNU89 ASan/UBSan and the PCP source checker and full config job pass.
- No same-SHA full firmware/TRX artifact or physical-router L4 validation is claimed. Frozen backup remains untouched.

## Exact first action for the next GPT

Inspect the exact-head MiniUPnP config Actions for the PCP PEER endpoint patch. Require the new helper's IPv4-mapped IPv6, IPv6-preservation, unsupported-family and NULL tests to pass with ASan/UBSan; require source ordering checks and the complete config suite to pass. Also check native nftables build coverage because pcpserver.c is compiled with PCP_PEER, then continue with an independent PCP/NAT-PMP conntrack audit. Firmware L3 still needs a same-SHA Build/TRX/artifact and router L4 is unverified.
