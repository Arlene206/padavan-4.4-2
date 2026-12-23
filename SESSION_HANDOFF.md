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
- Current source base: c8d00646438973983af5d5a853bf1704f21cc313; the exact-head production PCP PEER integration harness was added here and exposed a test-extraction boundary failure.
- Frozen backup: backup/pre-plugin-overhaul-2026-11-14 at 72f4f157a084f8184b9597ca5bf334b8080e5807. Never modify it.
- Follow AI_BOOTSTRAP_PROMPT.md and AI_DEVELOPMENT_PROTOCOL.md. Work on main only; no branches/PRs and no force pushes.

## Active task and exact Actions evidence

- NAT-PMP §3.3 retry recovery reuses existing explicit redirects for the same client/protocol/internal port, rechecks permissions, and renews only NAT-PMP-owned mappings. Failed NAT-PMP mapping responses clear unassigned external port/lifetime fields; finite UPnP/admin mappings remain unchanged.
- Legacy iptables get_redirect_rule_by_index() snapshots backend chain/iterator errno and restores it after cleanup. Its actual-getter GNU89 ASan/UBSan regression passes for both legacy pointer-handle and IPTABLES_143 value-handle APIs.
- PCP PEER conntrack reuse copies the complete translated external endpoint: AF_INET becomes IPv4-mapped IPv6 for the PCP response; AF_INET6 is preserved; the host-order port is returned; the selected sockaddr formats the installed peer rule; and response storage remains valid through serialization.
- Exact 68e8df8 config #51406244013 PASS, including PCP endpoint helper regression and source checker. Exact nft callback #51406244144 PASS and built the complete native nftables miniupnpd target. The other 68e8df8 scoped host checks also passed: workflow size #51406243901; UDP #51406243917; HTTPD framing #51406243933; select #51406243863; SSDP #51406243912; AI handoff #51406244190; NFQUEUE #51406243882; network/lease text #51406243916; event subscription #51406243932; event callback #51406243840; process lifecycle #51406244059; options #51406243844; HTTPD authentication #51406243864; 802.1x #51406243892.
- Commit c8d0064 added a runtime harness extracting production FillSA(), inet_satop() and CreatePCPPeer_NAT(). Its exact config run #51407579294 FAILS at the new integration compile step: compiler diagnostics show the generated translation unit also contains the subsequent CreatePCPPeer() wrapper, causing missing inet_n46top()/PCP_ERR_UNSUPP_OPCODE symbols and nested test declarations. The preceding 34 MiniUPnP regression steps passed; steps after the failed integration compile were skipped. The extraction boundary is now being fixed explicitly at the next CreatePCPPeer() declaration.
- Exact c8d0064 other push checks PASS: AI handoff #51407579544; workflow size #51407579371; UDP #51407579258; HTTPD security #51407579200; network/lease text #51407579280; select #51407579174; options #51407579242; SSDP #51407579379; 802.1x #51407579172; NFQUEUE #51407579085.
- Exact 68e8df8 XY-C1 firmware validation #51406244073 remained IN_PROGRESS at the last poll. No same-SHA TRX/artifact or physical-router L4 result is claimed.

## Recent MiniUPnP protocol work already present on main

- NAT-PMP lifetime-zero deletion stages owned mappings before firewall deletion, preserves non-owned entries, and attempts all staged deletes after individual failures.
- NAT-PMP optional descriptions are initialized before indexed lookup; source-address inet_ntop failure drops the packet immediately.
- NAT-PMP §3.3 retry recovery reuses existing explicit redirects, rechecks permission, and renews only NAT-PMP-owned mappings. Finite UPnP/admin mappings are unchanged; transient outbound-TCP-SYN conntrack mappings remain a separate audit.
- Failed NAT-PMP mapping response fields now clear external port/lifetime on nonzero result codes; success fields are preserved. GNU89 cases cover result codes 2/3/4 and nullable outputs.
- PCP optional descriptions are initialized before indexed peer/redirect/pinhole lookups; PCP address-conversion failures fail closed.
- The concurrent parent commit also hardened iptables indexed getter errno propagation, with a standalone test harness covering both pointer-handle and value-handle API shapes.

## Verification boundary

- Parent 68e8df8 MiniUPnP config #51406244013 and nft callback #51406244144 PASS, including complete native nftables target build.
- Exact c8d0064 MiniUPnP config #51407579294 FAILS only at the newly added production PCP PEER integration harness compile step; all preceding suite steps passed. The exact failure is documented above. Re-run exact-head config after correcting the extraction boundary; require the integration executable itself to print PASS, then confirm the remaining checkers and suite steps complete.
- Exact c8d0064 AI handoff, workflow-size, UDP, HTTPD security, network/lease text, select, options, SSDP, 802.1x and NFQUEUE workflows all PASS.
- XY-C1 #51406244073 for source 68e8df8 was still IN_PROGRESS at the last poll. No firmware/TRX or physical-router L4 result is claimed. Frozen backup remains untouched.

## Exact first action for the next GPT

Inspect the exact-head MiniUPnP config run after the PCP PEER harness extraction-boundary fix. Require the generated translation unit to contain only the production FillSA(), inet_satop() and CreatePCPPeer_NAT() functions; compile and run the IPv4/IPv6 conntrack-hit, clean-miss, negative/invalid-result, unsupported-family and zero-port cases under GNU89 ASan/UBSan. Then require the PCP source checker and remaining config regression steps to pass. Keep the independent XY-C1 L3 status separate and recheck its exact source SHA.

