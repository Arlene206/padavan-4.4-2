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
- Current source base: 653f602dc5ddd0d7667ff5334a9c538f0ea340f5; this follow-up fixes error classification while enumerating PCP PEER mappings in the legacy libiptc backend and adds a production-getter regression for both libiptc handle APIs.
- Frozen backup: backup/pre-plugin-overhaul-2026-11-14 at 72f4f157a084f8184b9597ca5bf334b8080e5807. Never modify it.
- Follow AI_BOOTSTRAP_PROMPT.md and AI_DEVELOPMENT_PROTOCOL.md. Work on main only; no branches/PRs and no force pushes.

## Active task and exact Actions evidence

- NAT-PMP §3.3 retry recovery reuses existing explicit redirects for the same client/protocol/internal port, rechecks permissions, and renews only NAT-PMP-owned mappings. Failed NAT-PMP mapping responses clear unassigned external port/lifetime fields; finite UPnP/admin mappings remain unchanged.
- Legacy iptables get_redirect_rule_by_index() already clears errno before each next-rule iterator call. The actual-getter GNU89 ASan/UBSan regression covers the legacy pointer-handle and IPTABLES_143 value-handle APIs.
- PCP PEER conntrack reuse copies the complete translated external endpoint: AF_INET becomes IPv4-mapped IPv6 for the PCP response; AF_INET6 is preserved; the host-order port is returned; the selected sockaddr formats the installed peer rule; and response storage remains valid through serialization.
- Commit 653f602 fixes the PCP production-function integration test extraction boundary. Exact config #51408522389 PASS; job log confirms `MiniUPnP production PCP PEER conntrack endpoint integration: PASS`, the source checker and all remaining config regressions PASS. Exact 653f602 other push checks PASS: AI handoff #51408522339; UDP #51408522368; 802.1x #51408522436; options #51408522315; SSDP #51408522288; select #51408522471; NFQUEUE #51408522332; HTTPD security #51408522299; network/lease text #51408522377.
- Exact 68e8df8 XY-C1 firmware validation #51406244073 PASS and uploaded artifact #17694149277 (SHA-256 1fb4c350a08ad36a0c28beef919d10213f2756a903af5fdf21eead792d00c1ed). This is a successful host cross-build; no physical-router L4 validation is claimed.
- New finding: legacy get_peer_rule_by_index() called get_redirect_desc() while iterating, then called iptc_next_rule() without clearing errno. Formatting/helper calls can leave stale errno; a clean end-of-chain could therefore be reported as a backend error instead of ENOENT. This matters to PCP DeletePCPPeer(), which treats every lookup error other than ENOENT as a network/backend failure. The current commit clears errno before each next-rule operation and adds runtime coverage for clean miss, iterator failure, initial iterator failure, empty chain and found tuple under both handle APIs.
- Exact 63ba612 config #51409149309 FAIL: the new harness's indexed translation unit compiled get_redirect_rule_by_index() but initially omitted the actual get_peer_rule_by_index() definition, yielding linker "undefined reference to get_peer_rule_by_index". This is a regression-test harness assembly issue, not a production compilation failure. Correct the harness to extract both actual getters into the test translation unit; no retry yet.

- Exact-head Actions for this peer-iterator correction have not yet run.

## Recent MiniUPnP protocol work already present on main

- NAT-PMP lifetime-zero deletion stages owned mappings before firewall deletion, preserves non-owned entries, and attempts all staged deletes after individual failures.
- NAT-PMP optional descriptions are initialized before indexed lookup; source-address inet_ntop failure drops the packet immediately.
- NAT-PMP §3.3 retry recovery reuses existing explicit redirects, rechecks permission, and renews only NAT-PMP-owned mappings. Finite UPnP/admin mappings are unchanged; transient outbound-TCP-SYN conntrack mappings remain a separate audit.
- Failed NAT-PMP mapping response fields now clear external port/lifetime on nonzero result codes; success fields are preserved. GNU89 cases cover result codes 2/3/4 and nullable outputs.
- PCP optional descriptions are initialized before indexed peer/redirect/pinhole lookups; PCP address-conversion failures fail closed.
- The concurrent parent commit also hardened iptables indexed getter errno propagation, with a standalone test harness covering both pointer-handle and value-handle API shapes.

## Verification boundary

- Exact 653f602 config #51408522389 PASS, including the corrected production PCP PEER integration executable and all later MiniUPnP config tests. Exact 653f602 AI handoff, UDP, 802.1x, options, SSDP, select, NFQUEUE, HTTPD security and network/lease text workflows PASS.
- Exact 68e8df8 XY-C1 firmware cross-build #51406244073 PASS with artifact #17694149277. No physical device test is claimed.
- The PCP PEER iterator correction has been committed but its own exact-head Actions are not yet observed. Require the new indexed-PEER getter regression to print PASS in both legacy and IPTABLES_143 builds, and the source checker plus config suite to pass. Check the exact-head native nft callback if its path filter triggers.
- Frozen backup remains untouched.

## Exact first action for the next GPT

Inspect Actions for the latest main SHA. Require scripts/test_miniupnpd_iptc_errno.py to compile and run both the legacy pointer-handle and IPTABLES_143 value-handle variants, with `MiniUPnP indexed PCP peer lookup errno regression: PASS`. Confirm scripts/check_miniupnpd_iptables_errno.py and the full MiniUPnP config suite pass. Then continue with another independently evidenced networking issue; do not revisit the completed PCP endpoint test or the exact 68e8df8 cross-build.

