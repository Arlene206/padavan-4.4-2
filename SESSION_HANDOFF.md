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
- Current source base: 55eb2ca8429fdefc2aa3a8f49563af7025de6a46; this follow-up adds incremental rebuild dependencies for the new PCP PEER policy header to all supported MiniUPnP makefiles.
- Frozen backup: backup/pre-plugin-overhaul-2026-11-14 at 72f4f157a084f8184b9597ca5bf334b8080e5807. Never modify it.
- Follow AI_BOOTSTRAP_PROMPT.md and AI_DEVELOPMENT_PROTOCOL.md. Work on main only; no branches/PRs and no force pushes.

## Active task and exact Actions evidence

- NAT-PMP §3.3 retry recovery reuses existing explicit redirects for the same client/protocol/internal port, rechecks permissions, and renews only NAT-PMP-owned mappings. Failed NAT-PMP mapping responses clear unassigned external port/lifetime fields; finite UPnP/admin mappings remain unchanged.
- Legacy iptables get_redirect_rule_by_index() snapshots backend chain/iterator errno and restores it after cleanup. The actual-getter GNU89 ASan/UBSan runtime regression passes for both legacy pointer-handle and IPTABLES_143 value-handle APIs.
- Commit 21344bec config #51404533730 PASS, including the above runtime tests and all later MiniUPnP config checks.
- PCP PEER conntrack reuse now copies the entire existing external endpoint, not only the port: AF_INET becomes IPv4-mapped IPv6 for PCP response, AF_INET6 is preserved, host-order port is returned, the selected sockaddr formats the installed peer SNAT rule, and the response pointer remains valid through serialization.
- Exact 917daf4 helper C test PASS under GNU89 ASan/UBSan. Its config #51405075280 and nft callback #51405074536 failed only at a brittle whitespace-sensitive source checker; commit 55eb2ca changed it to locate the call independent of the enclosing if formatting.
- Exact 55eb2ca Actions: config #51405524527 and nft callback #51405524953 are in progress; AI handoff #51405524586, 802.1x #51405524552, NFQUEUE #51405524721, network/lease text #51405524687, SSDP #51405524661 and UDP #51405524584 passed. Other checks were in progress at the last poll.
- Build review found the new PCP header was not listed as a dependency of pcpserver.o. This child adds it to the BSD generic, Linux iptables and Linux nftables makefiles, adds the generic Makefile to workflow path filters, and checks all three dependency declarations. The exact 55eb2ca config/nft Actions must first validate the preceding checker correction.
- Parent 917daf4 NVRAM transaction #51405074968 and XY-C1 firmware validation #51405074837 were still running at last poll; recheck to final states. No full firmware TRX/artifact or physical router L4 result is claimed.
## Recent MiniUPnP protocol work already present on main

- NAT-PMP lifetime-zero deletion stages owned mappings before firewall deletion, preserves non-owned entries, and attempts all staged deletes after individual failures.
- NAT-PMP optional descriptions are initialized before indexed lookup; source-address inet_ntop failure drops the packet immediately.
- NAT-PMP §3.3 retry recovery reuses existing explicit redirects, rechecks permission, and renews only NAT-PMP-owned mappings. Finite UPnP/admin mappings are unchanged; transient outbound-TCP-SYN conntrack mappings remain a separate audit.
- Failed NAT-PMP mapping response fields now clear external port/lifetime on nonzero result codes; success fields are preserved. GNU89 cases cover result codes 2/3/4 and nullable outputs.
- PCP optional descriptions are initialized before indexed peer/redirect/pinhole lookups; PCP address-conversion failures fail closed.
- The concurrent parent commit also hardened iptables indexed getter errno propagation, with a standalone test harness covering both pointer-handle and value-handle API shapes.

## Verification boundary

- Exact 917daf4 PCP endpoint helper compile/run PASS. Config and nft callback then failed at the same source checker due to formatting-sensitive call matching; the source checker now handles that whitespace variance.
- The optional policy header is now explicitly a prerequisite of pcpserver.o in all three build makefiles. Exact-head CI must verify the source checker, full MiniUPnP config suite, and actual native nft build after this dependency change.
- No same-SHA firmware/TRX artifact or physical-router L4 result is claimed. Frozen backup remains untouched.

## Exact first action for the next GPT

Check the exact-head config and nft callback runs after this Makefile-dependency update. Confirm all three makefile dependency checks pass, the PCP endpoint helper regression and source checker pass, and native nftables miniupnpd target completes. Recheck parent NVRAM #51405074968 and XY-C1 #51405074837; then continue with another clearly evidenced networking defect, not documentation-only work.
