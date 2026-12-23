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
- Current source base: 1f835377f11977a54b4f897e652ff40b39f45e23; production conntrack callback runtime regressions passed for both iptables and nft source copies, but the source checker rejected a line-wrapped call because of an overly literal string assertion.
- Frozen backup: backup/pre-plugin-overhaul-2026-11-14 at 72f4f157a084f8184b9597ca5bf334b8080e5807. Never modify it.
- Follow AI_BOOTSTRAP_PROMPT.md and AI_DEVELOPMENT_PROTOCOL.md. Work on main only; no branches/PRs and no force pushes.

## Active task and exact Actions evidence

- NAT-PMP §3.3 retry recovery, lifetime-zero staged deletion, ownership preservation and response-field cleanup are implemented and previously tested.
- Exact 653f602 production PCP PEER integration harness extraction fix validated PASS in config #51408522389 and scoped host workflows.
- Exact 63ba612 peer-iterator errno correction config #51409149309 FAIL was a harness omission (undefined reference because production peer getter was not linked). Corrected harness in 03cda554.
- Exact 03cda554 MiniUPnP config #51409389684 PASS; both legacy and IPTABLES_143 indexed PCP peer getter tests PASS.
- Exact 95d20f20 MiniUPnP config #51410461501 PASS and scoped host/security checks PASS; NVRAM #51410461508 PASS.
- Exact 9ef7ba17 config #51411347973 PASS. Its completed host/security checks PASS; XY-C1 #51411348016 remained in progress at last poll.
- Exact 1f835377 config #51412770138 FAIL and nft callback #51412770160 FAIL at the same static checker assertion: it expected the nfct_get_attr call and attribute name on one line, while the production calls are intentionally line-wrapped. Crucially, the new runtime step completed PASS twice in the config workflow and logged the production conntrack reply attribute callback PASS for both netfilter/nfct_get.c and netfilter_nft/nfct_get.c. The static checker is being made whitespace-insensitive; native nft build was skipped because the checker failed first.
- Exact 68e8df8 XY-C1 firmware cross-build #51406244073 PASS; artifact #17694149277 (SHA-256 1fb4c350a08ad36a0c28beef919d10213f2756a903af5fdf21eead792d00c1ed). No physical-router validation claimed.
- PCP PEER NAT backends are IPv4-only; CreatePCPPeer_NAT() rejects unsupported IPv6/mixed-family input with PCP_ERR_CANNOT_PROVIDE_EXTERNAL/EAFNOSUPPORT before firewall mutation. IPv6 firewall-mode dispatch remains unsupported (PCP_ERR_UNSUPP_OPCODE); the generic address projection helper does not imply IPv6 NAT backend support.
- Exact 9ef7ba17 rejects zero conntrack-translated ports for both AF_INET/AF_INET6 before output mutation. Helper tests cover both families; production PCP PEER integration proves a conntrack hit with port zero does not use the clean-miss internal-port fallback. A clean miss with suggested port zero remains valid.
- New conntrack callback fix requires both translated address and port attributes to be present before writing the sockaddr or setting found, for both AF_INET and AF_INET6; errors survive conntrack object cleanup. Runtime regression covers valid replies, each missing address/port attribute, parse error, and unsupported family in both actual backend copies.

## Recent MiniUPnP protocol work already present on main

- NAT-PMP lifetime-zero deletion stages owned mappings before firewall deletion, preserves non-owned entries, and attempts all staged deletes after individual failures.
- NAT-PMP optional descriptions are initialized before indexed lookup; source-address inet_ntop failure drops the packet immediately.
- NAT-PMP §3.3 retry recovery reuses existing explicit redirects, rechecks permission, and renews only NAT-PMP-owned mappings. Finite UPnP/admin mappings are unchanged; transient outbound-TCP-SYN conntrack mappings remain a separate audit.
- Failed NAT-PMP mapping response fields now clear external port/lifetime on nonzero result codes; success fields are preserved. GNU89 cases cover result codes 2/3/4 and nullable outputs.
- PCP optional descriptions are initialized before indexed peer/redirect/pinhole lookups; PCP address-conversion failures fail closed.
- The concurrent parent commit also hardened iptables indexed getter errno propagation, with a standalone test harness covering both pointer-handle and value-handle API shapes.

## Verification boundary

- Exact 95d20f20 config #51410461501 PASS, including both actual IPTC getter API variants, PCP projection/integration, PCP source checker and remaining MiniUPnP regressions. NVRAM #51410461508 PASS; XY-C1 #51410461703 still running at last poll.
- Exact 9ef7ba17 config #51411347973 PASS; completed host workflows listed above PASS. HTTPD, 802.1x, NVRAM, nft callback completed PASS since the earlier poll; XY-C1 #51411348016 still in progress.
- Exact 1f835377 runtime callback regression passed twice: config job log reports the test PASS for both iptables and nft production callbacks. Config #51412770138 and nft callback #51412770160 are overall FAIL only because the static checker used an exact one-line string and did not match line-wrapped nfct_get_attr() calls. No callback runtime failure observed; native nft build did not run after early checker failure.
- Correct the static checker, then rerun both workflows. Require source checker PASS, callback runtime PASS for both copies, complete native nftables build PASS, and config suite PASS.
- No physical-router validation claimed. Frozen backup remains untouched.

## Exact first action for the next GPT

Review the checker correction commit and exact Actions. Confirm the whitespace-insensitive source checker passes in both config and nft callback workflows, callback runtime test still PASS for both backends, and the complete native nftables miniupnpd build succeeds. Poll the pending XY-C1 run and other exact-head Actions separately.

