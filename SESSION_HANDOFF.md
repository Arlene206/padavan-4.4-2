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
- Current source base: c680b2147f75b8126d3c5bf31986b6ca34f209db; unspecified translated IPv4/IPv6 addresses are rejected by the shared PCP endpoint copier with EADDRNOTAVAIL. Helper tests passed; first production-caller harness run exposed an incorrect test expectation about the pre-existing ext_ip pointer, now corrected.
- Frozen backup: backup/pre-plugin-overhaul-2026-11-14 at 72f4f157a084f8184b9597ca5bf334b8080e5807. Never modify it.
- Follow AI_BOOTSTRAP_PROMPT.md and AI_DEVELOPMENT_PROTOCOL.md. Work on main only; no branches/PRs and no force pushes.

## Active task and exact Actions evidence

- Exact 632ecc54 config #51413143221 PASS; exact 632ecc54 nft callback #51413143317 PASS, including actual conntrack reply runtime tests for iptables/nft, whitespace-insensitive source checker and complete native nftables miniupnpd build. All exact-head host checks listed below passed.
- Exact 9ef7ba17 XY-C1 firmware run #51411348016 PASS with TRX artifact #17696087355; no physical-router validation is claimed. Older 1f835377 XY-C1 run #51412770175 remained in progress but is superseded by the 9ef7 result.
- Exact c680b214 config run #51413712900 FAIL only at the new PCP PEER integration test's final assertion: the test expected info.ext_ip to be &info.ext_ip_storage, but init_info() intentionally initializes it to point at the caller's suggested address. The production helper returned EADDRNOTAVAIL as expected, conntrack was hit once, and the firewall callback was not called; helper-level IPv4/IPv6 unspecified-address tests had already passed. Corrected the assertion to verify the original pointer and pointed-to value remain unchanged.
- Exact c680b214 nft callback #51413712903 and XY-C1 firmware #51413712651 were IN_PROGRESS at last poll; poll them separately.
- Exact c680 source/test change: shared endpoint copier rejects IPv4 0.0.0.0 and IPv6 :: before mutating PCP response fields. Helper tests assert EADDRNOTAVAIL/output preservation; production PCP integration test asserts no firewall callback for conntrack hit 0.0.0.0:45678.
- Latest commit will rerun the exact config and nft callback workflow with corrected test. Do not claim PASS until observed.

## Recent MiniUPnP protocol work already present on main

- NAT-PMP lifetime-zero deletion stages owned mappings before firewall deletion, preserves non-owned entries, and attempts all staged deletes after individual failures.
- NAT-PMP optional descriptions are initialized before indexed lookup; source-address inet_ntop failure drops the packet immediately.
- NAT-PMP §3.3 retry recovery reuses existing explicit redirects, rechecks permission, and renews only NAT-PMP-owned mappings. Finite UPnP/admin mappings are unchanged; transient outbound-TCP-SYN conntrack mappings remain a separate audit.
- Failed NAT-PMP mapping response fields now clear external port/lifetime on nonzero result codes; success fields are preserved. GNU89 cases cover result codes 2/3/4 and nullable outputs.
- PCP optional descriptions are initialized before indexed peer/redirect/pinhole lookups; PCP address-conversion failures fail closed.
- The concurrent parent commit also hardened iptables indexed getter errno propagation, with a standalone test harness covering both pointer-handle and value-handle API shapes.

## Verification boundary

- Exact 632ecc54 config #51413143221 PASS; exact 632ecc54 nft callback #51413143317 PASS including production data_cb runtime harness on both source copies and complete native nft build.
- Exact 9ef7ba17 XY-C1 firmware #51411348016 PASS with uploaded TRX artifact #17696087355. No physical-router test claimed.
- Exact c680b214 helper-level tests passed in config before the PCP caller harness failed. The caller harness failure was a bad pointer expectation (ext_ip remains &suggested by init_info()), not a production source or sanitizer failure. Corrected in this commit; exact-head config/nft/firmware Actions still pending.
- Frozen backup remains untouched.

## Exact first action for the next GPT

Poll Actions for the corrected main SHA. Require config workflow PASS, including PCP endpoint helper and production caller integration tests, then require nft callback workflow PASS and full native nftables build. Poll XY-C1 firmware build separately and verify TRX artifact if that exact SHA produces one.

