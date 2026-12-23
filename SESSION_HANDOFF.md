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
- Current source base: 632ecc54720347a8956eb6beb339fcc7e6fdc3a4; conntrack reply callbacks now validate presence of address and port attributes in both iptables and nft backends. The next slice rejects unspecified translated addresses before publishing PCP endpoints.
- Frozen backup: backup/pre-plugin-overhaul-2026-11-14 at 72f4f157a084f8184b9597ca5bf334b8080e5807. Never modify it.
- Follow AI_BOOTSTRAP_PROMPT.md and AI_DEVELOPMENT_PROTOCOL.md. Work on main only; no branches/PRs and no force pushes.

## Active task and exact Actions evidence

- NAT-PMP §3.3 retry recovery, lifetime-zero staged deletion, ownership preservation and response-field cleanup are implemented and previously tested.
- Exact 653f602 production PCP PEER integration harness extraction fix validated PASS in config #51408522389 and scoped host workflows.
- Exact 63ba612 peer-iterator errno correction config #51409149309 FAIL was a harness omission (undefined reference because production peer getter was not linked); corrected in 03cda554.
- Exact 03cda554 MiniUPnP config #51409389684 PASS; both legacy and IPTABLES_143 indexed PCP peer getter tests PASS.
- Exact 95d20f20 MiniUPnP config #51410461501 PASS and scoped host/security checks PASS; NVRAM #51410461508 PASS.
- Exact 9ef7ba17 config #51411347973 PASS; all scoped host/security checks subsequently PASS. XY-C1 firmware validation #51411348016 PASS with artifact #17696087355 (13,003,539 bytes, unexpired at last inspection); no physical-router test is claimed.
- Exact 1f835377 config #51412770138 FAIL and nft callback #51412770160 FAIL due to a whitespace-sensitive source-checker assertion; the production callback runtime tests themselves passed in config for both source copies.
- Exact 632ecc54 config #51413143221 PASS, including production conntrack callback runtime checks and the full config regression suite. Exact 632ecc54 nft callback #51413143317 PASS, including PCP source checker, callback runtime test on both iptables and nft source copies, complete native nftables miniupnpd build and all nft regressions. Other exact 632 host Actions PASS: UDP #51413143119, options #51413143204, SSDP #51413143278, NFQUEUE #51413143220, network/lease #51413143124, select #51413143268, 802.1x #51413143178, AI handoff #51413143080 and HTTPD #51413143103.
- Older XY-C1 run #51412770175 (source 1f835377) remains IN_PROGRESS at last poll. It is superseded by the successful exact 9ef7ba17 firmware build/artifact above.
- PCP PEER NAT backends are IPv4-only; CreatePCPPeer_NAT() rejects non-IPv4 internal, peer, conntrack and selected external endpoints with PCP_ERR_CANNOT_PROVIDE_EXTERNAL/EAFNOSUPPORT. IPv6 firewall-mode dispatch remains unsupported (PCP_ERR_UNSUPP_OPCODE).
- Exact 9ef7ba17 helper rejects zero conntrack-translated ports for AF_INET/AF_INET6 atomically. Helper and production caller tests ensure zero-port conntrack hits do not fall through to the clean-miss internal-port fallback; clean misses with suggested port zero remain valid.
- Exact 1f835377 callback fix requires reply address and port attributes to be present before it writes sockaddr fields or sets found; accessor errno survives conntrack cleanup. GNU89 ASan/UBSan runtime harness executes actual data_cb() from both backends, covers valid replies, each missing address/port attribute, parse error and unsupported family. Both exact 632 config and nft workflow runtime steps PASS.
- New finding for this slice: conntrack may supply an address attribute whose value is the unspecified endpoint (IPv4 0.0.0.0 or IPv6 ::). Such a tuple cannot be used as a public external endpoint. The helper now rejects these values with EADDRNOTAVAIL without modifying response fields; helper and production PCP caller regressions cover both address families and verify no firewall rule is installed.
- Exact-head Actions for unspecified-address validation have not yet run.

## Recent MiniUPnP protocol work already present on main

- NAT-PMP lifetime-zero deletion stages owned mappings before firewall deletion, preserves non-owned entries, and attempts all staged deletes after individual failures.
- NAT-PMP optional descriptions are initialized before indexed lookup; source-address inet_ntop failure drops the packet immediately.
- NAT-PMP §3.3 retry recovery reuses existing explicit redirects, rechecks permission, and renews only NAT-PMP-owned mappings. Finite UPnP/admin mappings are unchanged; transient outbound-TCP-SYN conntrack mappings remain a separate audit.
- Failed NAT-PMP mapping response fields now clear external port/lifetime on nonzero result codes; success fields are preserved. GNU89 cases cover result codes 2/3/4 and nullable outputs.
- PCP optional descriptions are initialized before indexed peer/redirect/pinhole lookups; PCP address-conversion failures fail closed.
- The concurrent parent commit also hardened iptables indexed getter errno propagation, with a standalone test harness covering both pointer-handle and value-handle API shapes.

## Verification boundary

- Exact 632ecc54 config #51413143221 PASS; exact 632ecc54 nft callback #51413143317 PASS. Both include production conntrack reply attribute runtime regression on both backend copies; nft run also completed the full native nftables miniupnpd build.
- Exact 9ef7ba17 XY-C1 firmware run #51411348016 PASS, TRX step PASS, artifact #17696087355 available. No physical router L4 validation claimed.
- Older exact 1f835377 XY-C1 run #51412770175 remained IN_PROGRESS at last poll but is superseded by the successful 9ef7 run.
- The unspecified translated-address helper and caller regression is the unvalidated slice. Require the endpoint policy unit test and production PCP PEER integration harness to pass under GNU89 ASan/UBSan, static conntrack checker to pass, and exact config + nft callback workflows to pass; native nft build must complete.
- Frozen backup remains untouched.

## Exact first action for the next GPT

Poll exact-head Actions for unspecified translated-address rejection. Require both AF_INET 0.0.0.0 and AF_INET6 :: helper cases to return EADDRNOTAVAIL without changing response outputs, and the actual CreatePCPPeer_NAT() conntrack-hit case to fail closed without firewall mutation. Confirm config and nft callback workflow PASS, including native nft build. Then continue the next independent networking defect.

