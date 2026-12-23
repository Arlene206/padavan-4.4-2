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
- Current source base: 917daf4e6afc6c6326caa4398ea747599dd03172; this child makes the PCP lifetime source checker whitespace-tolerant after the runtime endpoint regression passed.
- Frozen backup: backup/pre-plugin-overhaul-2026-11-14 at 72f4f157a084f8184b9597ca5bf334b8080e5807. Never modify it.
- Follow AI_BOOTSTRAP_PROMPT.md and AI_DEVELOPMENT_PROTOCOL.md. Work on main only; no branches/PRs and no force pushes.

## Active task and exact Actions evidence

- NAT-PMP §3.3 retry recovery reuses existing explicit redirects for the same client/protocol/internal port, rechecks permissions, and renews only NAT-PMP-owned mappings. Failed NAT-PMP mapping responses clear unassigned external port/lifetime fields; finite UPnP/admin mappings remain unchanged.
- Legacy iptables get_redirect_rule_by_index() snapshots chain/iterator backend errors and restores them after cleanup. Exact-production-getter GNU89 ASan/UBSan tests pass for both pointer-handle and IPTABLES_143 value-handle APIs.
- Exact 21344bec config #51404533730 PASS after its source checker was narrowed to the dedicated indexed-getter snapshot contract. All its host CI checks also PASS.
- PCP PEER endpoint selection is implemented: a conntrack hit copies IPv4 into IPv4-mapped IPv6 response storage or IPv6 verbatim, uses its host-order external port, and formats the selected sockaddr for the peer SNAT rule. The response's external-address pointer targets pcp_info_t-owned storage that survives through serialization.
- Exact 917daf4 MiniUPnP config #51405075280 compiled and ran the new GNU89 ASan/UBSan PCP endpoint test successfully (MiniUPnP PCP PEER conntrack endpoint projection: PASS), and all preceding MiniUPnP regression steps passed. It then failed only because the new source checker searched for an exact if-expression string with different whitespace from the actual if (processPCPRequest(...) ) source. Native nft callback #51405074536 failed at the same shared checker before reaching its native build. This is a checker-only mismatch, not a code/test failure.
- Exact 917daf4 other host checks PASS: 802.1x #51405075256; UDP #51405075279; select #51405075069; SSDP M-SEARCH #51405074631; NFQUEUE #51405074748; network/lease text #51405074923; AI handoff #51405075306; process lifecycle #51405074650; HTTPD #51405074576; options #51405074582; Actions file-size guard #51405074895.
- NVRAM transaction #51405074968 and XY-C1 firmware validation #51405074837 were still IN_PROGRESS at last poll; recheck them after this checker correction. The next exact config and nft callback runs must pass the corrected checker and reach later validation steps.
## Recent MiniUPnP protocol work already present on main

- NAT-PMP lifetime-zero deletion stages owned mappings before firewall deletion, preserves non-owned entries, and attempts all staged deletes after individual failures.
- NAT-PMP optional descriptions are initialized before indexed lookup; source-address inet_ntop failure drops the packet immediately.
- NAT-PMP §3.3 retry recovery reuses existing explicit redirects, rechecks permission, and renews only NAT-PMP-owned mappings. Finite UPnP/admin mappings are unchanged; transient outbound-TCP-SYN conntrack mappings remain a separate audit.
- Failed NAT-PMP mapping response fields now clear external port/lifetime on nonzero result codes; success fields are preserved. GNU89 cases cover result codes 2/3/4 and nullable outputs.
- PCP optional descriptions are initialized before indexed peer/redirect/pinhole lookups; PCP address-conversion failures fail closed.
- The concurrent parent commit also hardened iptables indexed getter errno propagation, with a standalone test harness covering both pointer-handle and value-handle API shapes.

## Verification boundary

- Exact 917daf4 config #51405075280: PCP endpoint C test compiled and passed under GNU89 ASan/UBSan. All preceding MiniUPnP runtime and source-policy steps passed; the final PCP source checker failed because it expected an exact if-expression spelling that did not match benign source whitespace.
- Exact 917daf4 nft callback #51405074536 stopped at the same checker, before the native nftables target build. This correction removes the unnecessary if-wrapper text from the match and still verifies processPCPRequest() executes before createPCPResponse().
- No full firmware/TRX artifact or physical-router L4 result is claimed. Frozen backup remains untouched.

## Exact first action for the next GPT

Check exact-head MiniUPnP config and nft callback Actions after the whitespace-tolerant source checker change. Require both the PCP endpoint runtime and source contracts to pass, then require the nft callback job to reach and pass its native miniupnpd target build. Recheck NVRAM transaction #51405074968 and XY-C1 #51405074837 to final states; continue independent PCP/NAT-PMP work while any runner is queued.
