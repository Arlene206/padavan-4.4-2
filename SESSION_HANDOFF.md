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
- Current source base: 03cda55423370eb216785e90b7bdf0542850ffb2; this slice rejects unsupported IPv6/mixed-family PCP PEER tuples before they reach the IPv4-only NAT rule backends. Regression coverage replaces a non-production IPv6 NAT success case with explicit fail-closed cases.
- Frozen backup: backup/pre-plugin-overhaul-2026-11-14 at 72f4f157a084f8184b9597ca5bf334b8080e5807. Never modify it.
- Follow AI_BOOTSTRAP_PROMPT.md and AI_DEVELOPMENT_PROTOCOL.md. Work on main only; no branches/PRs and no force pushes.

## Active task and exact Actions evidence

- NAT-PMP §3.3 retry recovery, lifetime-zero staged deletion, ownership preservation and response-field cleanup are implemented and previously tested.
- Exact 653f602 production PCP PEER integration harness extraction fix validated PASS in config #51408522389 and the other listed 653f602 host workflows.
- Exact 63ba612 peer-iterator errno correction config #51409149309 FAIL was a harness omission (undefined reference because production peer getter was not linked). Corrected harness in 03cda554.
- Exact 03cda554 MiniUPnP config #51409389684 PASS. Logs confirm both legacy and IPTABLES_143 builds print MiniUPnP indexed PCP peer lookup errno regression: PASS; production PCP endpoint integration and source checker pass. Other exact-head host checks PASS: options #51409389680, AI handoff #51409389659, network/lease #51409389785, select #51409389732, NFQUEUE #51409389668, 802.1x #51409389734, HTTPD #51409389992, SSDP #51409389708 and UDP #51409389719.
- Exact 68e8df8 XY-C1 firmware cross-build #51406244073 PASS; artifact #17694149277 (SHA-256 1fb4c350a08ad36a0c28beef919d10213f2756a903af5fdf21eead792d00c1ed). No physical-router L4 validation claimed.
- New finding: PCP PEER's current iptables and nft rule builders are IPv4-only (iptables uses IPv4 inet_addr/SNAT target; nft creates NFPROTO_IPV4 rules). The PCP NAT caller previously accepted an IPv6 or mixed-family peer/external endpoint and passed formatted IPv6 strings into those IPv4 APIs, where they could be parsed as invalid IPv4 values instead of being rejected.
- This commit requires AF_INET for internal and peer endpoints before conntrack, then requires AF_INET for a conntrack-selected or suggested external endpoint before adding a rule. It returns PCP_ERR_CANNOT_PROVIDE_EXTERNAL / EAFNOSUPPORT without conntrack or firewall mutation for unsupported combinations. Tests cover IPv6 internal, IPv4-internal/IPv6-peer mismatch, IPv6 external suggestion on miss, and IPv6 conntrack endpoint hit. The independent AF_INET6 endpoint-copy helper tests remain.
- Exact-head Actions for the family guard are pending.

## Recent MiniUPnP protocol work already present on main

- NAT-PMP lifetime-zero deletion stages owned mappings before firewall deletion, preserves non-owned entries, and attempts all staged deletes after individual failures.
- NAT-PMP optional descriptions are initialized before indexed lookup; source-address inet_ntop failure drops the packet immediately.
- NAT-PMP §3.3 retry recovery reuses existing explicit redirects, rechecks permission, and renews only NAT-PMP-owned mappings. Finite UPnP/admin mappings are unchanged; transient outbound-TCP-SYN conntrack mappings remain a separate audit.
- Failed NAT-PMP mapping response fields now clear external port/lifetime on nonzero result codes; success fields are preserved. GNU89 cases cover result codes 2/3/4 and nullable outputs.
- PCP optional descriptions are initialized before indexed peer/redirect/pinhole lookups; PCP address-conversion failures fail closed.
- The concurrent parent commit also hardened iptables indexed getter errno propagation, with a standalone test harness covering both pointer-handle and value-handle API shapes.

## Verification boundary

- Exact 653f602 config #51408522389 and scoped host checks PASS, including the production PCP PEER conntrack endpoint integration executable.
- Exact 03cda554 config #51409389684 PASS. Logs confirm the indexed redirect and PCP PEER production getter tests pass under both legacy pointer-handle and IPTABLES_143 value-handle modes, plus the PCP endpoint projection/integration, source checkers and remaining MiniUPnP regressions. All nine other exact-head host Actions listed above PASS.
- Exact 68e8df8 XY-C1 firmware cross-build #51406244073 PASS with artifact #17694149277. No hardware device test is claimed.
- PCP PEER IPv4-backend family validation is the current unvalidated slice. Require the next exact-head config run to print integration PASS with all new unsupported-family tests, and require PCP conntrack source checker to pass.
- Frozen backup remains untouched.

## Exact first action for the next GPT

Inspect exact-head Actions for the IPv4-only PCP PEER backend guard. Require the production integration harness to pass all family rejection cases and the existing IPv4 conntrack-hit/miss/error cases; confirm PCP source checker and full MiniUPnP config suite pass. Then continue to the next independent networking defect, keeping physical-router validation separate.

