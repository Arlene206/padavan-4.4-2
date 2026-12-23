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
- Current source base: 254e89feb69dcb8f7226b62e3743de49b8298edb; this child removes a generated-config dependency from the IPTC indexed-lookup test harness.
- Frozen backup: backup/pre-plugin-overhaul-2026-11-14 at 72f4f157a084f8184b9597ca5bf334b8080e5807. Never modify it.
- Follow AI_BOOTSTRAP_PROMPT.md and AI_DEVELOPMENT_PROTOCOL.md. Work on main only; no branches/PRs and no force pushes.

## Active task and exact Actions evidence

- NAT-PMP §3.3 retry recovery reuses existing explicit redirects for the same client/protocol/internal port, rechecks permissions, and renews only NAT-PMP-owned mappings. Failed NAT-PMP mapping responses now clear unassigned external port/lifetime fields; finite UPnP/admin leases remain unchanged.
- Legacy iptables get_redirect_rule_by_index() now preserves backend chain/iterator errno across diagnostics and iptc_free(). The exact-production-getter harness has separate builds for pointer-handle and IPTABLES_143 value-handle variants.
- Exact 87f1237 config #51402603599 and cc0f434 config #51402875804 first failed because the synthetic caller lacked the getter prototype. Exact 254e89f config #51403273636 then failed because including commonrdr.h pulled in unavailable generated config.h. Exact fa92b43 config #51403629162 passed compilation with the explicit prototype but failed at runtime in the mock: its ipt_entry_match fixture omitted the real leading match_size/revision layout, producing UBSan unaligned tcp data access; it also stored external match ports in network byte order although the production getter returns the value as stored.
- This child corrects the mock ABI layout (16-bit match_size + name + revision before aligned data) and stores the fixture's external port in host order. Production source is unchanged in this test-only slice.
- Exact fa92b43 config #51403629162: earlier suite steps and the original IPTC helper runtime passed; the new getter fixture then triggered the UBSan/assertion failure described above, so remaining config steps were skipped.
- Exact fa92b43 concurrent results: 802.1x event-loop, descriptor and RADIUS safety #51403629171; MiniUPnP select descriptor bounds regression #51403629495; MiniUPnP NFQUEUE SSDP packet framing regression #51403629536; MiniUPnP SSDP M-SEARCH header bounds regression #51403629425; MiniUPnP options parser whitespace and pointer safety #51403629500; MiniUPnP UDP datagram receive framing regression #51403629636; AI handoff documentation contract #51403629503; HTTPD Authentication and Security Regression #51403629279; MiniUPnP network and lease text input safety #51403629544.
- Prior independent validation: exact 41d785 native nft callback/build #51400776006 and NVRAM #51400775981 PASS; exact 1280420 config #51401229826 PASS before indexed-getter coverage was added.
## Recent MiniUPnP protocol work already present on main

- NAT-PMP lifetime-zero deletion stages owned mappings before firewall deletion, preserves non-owned entries, and attempts all staged deletes after individual failures.
- NAT-PMP optional descriptions are initialized before indexed lookup; source-address inet_ntop failure drops the packet immediately.
- NAT-PMP §3.3 retry recovery reuses existing explicit redirects, rechecks permission, and renews only NAT-PMP-owned mappings. Finite UPnP/admin mappings are unchanged; transient outbound-TCP-SYN conntrack mappings remain a separate audit.
- Failed NAT-PMP mapping response fields now clear external port/lifetime on nonzero result codes; success fields are preserved. GNU89 cases cover result codes 2/3/4 and nullable outputs.
- PCP optional descriptions are initialized before indexed peer/redirect/pinhole lookups; PCP address-conversion failures fail closed.
- The concurrent parent commit also hardened iptables indexed getter errno propagation, with a standalone test harness covering both pointer-handle and value-handle API shapes.

## Verification boundary

- Exact fa92b43 MiniUPnP config #51403629162 compiled the explicit getter prototype and ran the original IPTC helper regression, then failed in the new indexed-getter test due to a misaligned mock match-data layout and incorrect test-fixture external-port byte order. The reported UBSan alignment diagnostic points to the test fixture; production iptcrdr.c is not changed in this correction.
- The fixture is corrected here. The next exact-SHA config run must pass the new runtime checks for both IPTC APIs and continue through the full source-checker/config suite.
- No same-SHA full firmware/TRX/artifact result or physical-router L4 test is claimed. Frozen backup remains untouched.

## Exact first action for the next GPT

Inspect the exact-head MiniUPnP config job for the corrected IPTC mock fixture. Require both handle API runtime variants to pass with sanitizers, then require the legacy getter source checker and all later MiniUPnP regression steps to complete. Once green, continue the independent PCP PEER endpoint audit: a conntrack hit currently updates the external port but not the external IP used by the SNAT rule and PCP response.
