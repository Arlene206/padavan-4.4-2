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
- Current source base: 9ef7ba17f2501540a2dc4ded58f6b7c1143ebfc3; this follow-up makes both conntrack backends reject incomplete reply tuples before marking the lookup as found.
- Frozen backup: backup/pre-plugin-overhaul-2026-11-14 at 72f4f157a084f8184b9597ca5bf334b8080e5807. Never modify it.
- Follow AI_BOOTSTRAP_PROMPT.md and AI_DEVELOPMENT_PROTOCOL.md. Work on main only; no branches/PRs and no force pushes.

## Active task and exact Actions evidence

- NAT-PMP §3.3 retry recovery, lifetime-zero staged deletion, ownership preservation and response-field cleanup are implemented and previously tested.
- Exact 653f602 production PCP PEER integration harness extraction fix validated PASS in config #51408522389 and scoped host workflows.
- Exact 63ba612 peer-iterator errno correction config #51409149309 FAIL was a harness omission (undefined reference because production peer getter was not linked). Corrected harness in 03cda554.
- Exact 03cda554 MiniUPnP config #51409389684 PASS; both legacy and IPTABLES_143 indexed PCP peer getter tests PASS.
- Exact 95d20f20 MiniUPnP config #51410461501 PASS and scoped host/security checks PASS; NVRAM #51410461508 PASS. XY-C1 #51410461703 was still running at last poll.
- Exact 9ef7ba17 zero translated-port commit config #51411347973 PASS, NFQUEUE #51411348003 PASS, network/lease #51411347805 PASS, SSDP #51411348225 PASS, select #51411347768 PASS, options #51411347762 PASS, UDP #51411347818 PASS, process lifecycle #51411347903 PASS and AI handoff #51411347806 PASS. HTTPD #51411347871, 802.1x #51411348268, NVRAM #51411348243, nft callback #51411348075 and XY-C1 #51411348016 were still running at the last poll.
- Exact 68e8df8 XY-C1 firmware cross-build #51406244073 PASS; artifact #17694149277 (SHA-256 1fb4c350a08ad36a0c28beef919d10213f2756a903af5fdf21eead792d00c1ed). No physical-router validation claimed.
- PCP PEER NAT backends are IPv4-only; CreatePCPPeer_NAT() rejects unsupported IPv6/mixed-family input with PCP_ERR_CANNOT_PROVIDE_EXTERNAL/EAFNOSUPPORT before firewall mutation. IPv6 firewall-mode dispatch remains unsupported (PCP_ERR_UNSUPP_OPCODE); the generic address projection helper does not imply IPv6 NAT backend support.
- Exact 9ef7ba17 rejects zero conntrack-translated ports for both AF_INET/AF_INET6 before output mutation. Helper tests cover both families; production PCP PEER integration proves a conntrack hit with port zero does not use the clean-miss internal-port fallback. A clean miss with suggested port zero remains valid.
- New finding for this slice: libnetfilter_conntrack integer getters return zero when an attribute is absent. IPv4 data_cb() used integer address/port getters without checking presence, while IPv6 checked its address pointer but not its reply-port attribute. Both production callbacks now require address and port attributes via nullable nfct_get_attr() pointers, preserve accessor errno across object destruction, and publish output/found only after all attributes are present.
- Exact-head Actions for callback-attribute validation have not yet run.

## Recent MiniUPnP protocol work already present on main

- NAT-PMP lifetime-zero deletion stages owned mappings before firewall deletion, preserves non-owned entries, and attempts all staged deletes after individual failures.
- NAT-PMP optional descriptions are initialized before indexed lookup; source-address inet_ntop failure drops the packet immediately.
- NAT-PMP §3.3 retry recovery reuses existing explicit redirects, rechecks permission, and renews only NAT-PMP-owned mappings. Finite UPnP/admin mappings are unchanged; transient outbound-TCP-SYN conntrack mappings remain a separate audit.
- Failed NAT-PMP mapping response fields now clear external port/lifetime on nonzero result codes; success fields are preserved. GNU89 cases cover result codes 2/3/4 and nullable outputs.
- PCP optional descriptions are initialized before indexed peer/redirect/pinhole lookups; PCP address-conversion failures fail closed.
- The concurrent parent commit also hardened iptables indexed getter errno propagation, with a standalone test harness covering both pointer-handle and value-handle API shapes.

## Verification boundary

- Exact 95d20f20 config #51410461501 PASS, including both actual IPTC getter API variants, PCP projection/integration, PCP source checker and remaining MiniUPnP regressions. NVRAM #51410461508 PASS; XY-C1 #51410461703 still running at last poll.
- Exact 9ef7ba17 config #51411347973 PASS; completed host workflows listed above PASS. HTTPD #51411347871, 802.1x #51411348268, NVRAM #51411348243, nft callback #51411348075 and XY-C1 #51411348016 were IN_PROGRESS at last poll.
- Exact 9ef7ba17 conntrack callback attribute change is the current unvalidated slice. Require the runtime harness to compile/execute actual data_cb() from both iptables and nft sources under GNU89 ASan/UBSan; missing IPv4/IPv6 address/port attributes must fail without output mutation; config and nft callback Actions must pass.
- No physical-router validation is claimed. Frozen backup remains untouched.

## Exact first action for the next GPT

Inspect exact-head config and nft callback Actions for conntrack reply validation. Require `MiniUPnP production conntrack reply attribute callback: PASS` for both iptables and nft source copies. Verify missing IPv4/IPv6 address/port attributes fail without output mutation; confirm PCP endpoint integration, source checker and native nft build pass. Also poll the older XY-C1/NVRAM Actions and keep hardware validation separate.

