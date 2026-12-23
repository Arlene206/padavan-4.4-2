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
- Current source base: 95d20f20ffa8ed98d70ff4131dfa3e8105b5b48f; next slice validates that a conntrack-derived PCP PEER translated endpoint cannot have port zero.
- Frozen backup: backup/pre-plugin-overhaul-2026-11-14 at 72f4f157a084f8184b9597ca5bf334b8080e5807. Never modify it.
- Follow AI_BOOTSTRAP_PROMPT.md and AI_DEVELOPMENT_PROTOCOL.md. Work on main only; no branches/PRs and no force pushes.

## Active task and exact Actions evidence

- NAT-PMP §3.3 retry recovery, lifetime-zero staged deletion, ownership preservation and response-field cleanup are implemented and previously tested.
- Exact 653f602 production PCP PEER integration harness extraction fix validated PASS in config #51408522389 and scoped host workflows.
- Exact 63ba612 peer-iterator errno correction config #51409149309 FAIL was a harness omission (undefined reference because production peer getter was not linked). Corrected harness in 03cda554.
- Exact 03cda554 MiniUPnP config #51409389684 PASS; both legacy and IPTABLES_143 indexed PCP peer getter tests PASS. Nine other exact-head host checks listed in prior log were PASS.
- Exact 95d20f20 MiniUPnP config #51410461501 PASS. Logs show both indexed getters pass in both handle API modes; PCP endpoint projection and production integration PASS; PCP source checker and remaining regressions PASS.
- Exact 95d20f20 independent checks PASS: SSDP #51410461722, select #51410461645, AI handoff #51410461682, network/lease text #51410461779, NFQUEUE #51410461659, options #51410462039, UDP #51410461785, HTTPD #51410461647, nft callback #51410461828, process lifecycle #51410461632, 802.1x #51410461605 and NVRAM #51410461508.
- Exact 95d20f20 XY-C1 firmware validation #51410461703 is still IN_PROGRESS. No artifact/TRX or physical-device validation is claimed for this SHA.
- Current verified implementation: PCP PEER NAT backends are IPv4-only; CreatePCPPeer_NAT() rejects non-IPv4 internal, peer, conntrack-translated and selected external endpoints with PCP_ERR_CANNOT_PROVIDE_EXTERNAL/EAFNOSUPPORT before firewall mutation. IPv6 firewall-mode dispatch remains unsupported (PCP_ERR_UNSUPP_OPCODE); the address-projection helper's IPv6 unit case does not imply IPv6 NAT backend support.
- New finding for this slice: the generic conntrack endpoint copier accepts port zero. In CreatePCPPeer_NAT(), a conntrack hit with translated port zero would otherwise fall into the zero-external-port fallback and substitute the internal port, potentially installing a mapping for the wrong public port. The next commit rejects zero translated ports for both AF_INET and AF_INET6 before mutating response outputs, and tests both helper and actual PCP caller behavior.
- Exact-head Actions for zero-port validation have not yet run.

## Recent MiniUPnP protocol work already present on main

- NAT-PMP lifetime-zero deletion stages owned mappings before firewall deletion, preserves non-owned entries, and attempts all staged deletes after individual failures.
- NAT-PMP optional descriptions are initialized before indexed lookup; source-address inet_ntop failure drops the packet immediately.
- NAT-PMP §3.3 retry recovery reuses existing explicit redirects, rechecks permission, and renews only NAT-PMP-owned mappings. Finite UPnP/admin mappings are unchanged; transient outbound-TCP-SYN conntrack mappings remain a separate audit.
- Failed NAT-PMP mapping response fields now clear external port/lifetime on nonzero result codes; success fields are preserved. GNU89 cases cover result codes 2/3/4 and nullable outputs.
- PCP optional descriptions are initialized before indexed peer/redirect/pinhole lookups; PCP address-conversion failures fail closed.
- The concurrent parent commit also hardened iptables indexed getter errno propagation, with a standalone test harness covering both pointer-handle and value-handle API shapes.

## Verification boundary

- Exact 95d20f20 config #51410461501 PASS, including both actual IPTC getter API variants, PCP projection/integration, PCP source checker and remaining MiniUPnP regression tests.
- All other exact 95d20f20 host/security checks listed in the active evidence section PASS, including NVRAM #51410461508.
- Exact 95d20f20 XY-C1 firmware validation #51410461703 remains IN_PROGRESS at the last poll. Do not claim artifact/TRX or device validation until that exact SHA completes.
- Zero translated-port validation is the next unvalidated source/test slice. Require helper unit tests, production PCP integration harness and full config workflow to pass.
- Frozen backup remains untouched.

## Exact first action for the next GPT

Poll exact-head Actions for the zero translated-port guard. Require pcp_peer_endpoint_policy_test to pass for both IPv4 and IPv6 zero-port cases, and the production PCP PEER integration harness to prove a conntrack hit with port zero returns CANNOT_PROVIDE_EXTERNAL/EINVAL without calling the firewall backend, while a clean miss with suggested port zero still uses the internal port. Confirm PCP source checker and full config suite; then continue the next independent networking issue.

