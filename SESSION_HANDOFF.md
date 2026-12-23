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
- Current source base: 566af3b4c24d1e83c2dba64169a0dd642c16f4fd; this source/test/checker change advances main in one atomic commit.
- Frozen backup: backup/pre-plugin-overhaul-2026-11-14 at 72f4f157a084f8184b9597ca5bf334b8080e5807. Never modify it.
- Follow AI_BOOTSTRAP_PROMPT.md and AI_DEVELOPMENT_PROTOCOL.md. Work on main only; no branches/PRs and no force pushes.

## Active task

- RFC 6886 §3.3 requires a gateway to return an already-assigned external port when the same internal client/protocol/port requests another mapping, including a retransmission with the original suggested external port after an acknowledgement was lost.
- The old positive-lifetime NAT-PMP path only attempted the suggested external port, so it could allocate a duplicate mapping. The current change first enumerates existing redirect entries; it matches the internal client IPv4 address, protocol, internal port and an unrestricted remote-host selector; then reuses the assigned external port. It rechecks current permissions. Existing leased/NAT-PMP-owned entries are refreshed through canonical upnp_redirect(), preserving the stored description and backend wildcard remote-host spelling. Permanent non-NAT-PMP mappings remain unchanged. Backend lookup failures and index overflow fail closed with Network Failure.
- Added GNU89 policy regression coverage for same endpoint, wrong client/protocol/port, remote-host restrictions and refresh/permanent-entry classification. The source checker verifies scan ordering, buffer initialization, backend failure handling, permission rechecks and canonical refresh/allocation paths.
- Parent 566af3b4c24d1e83c2dba64169a0dd642c16f4fd had AI handoff #51399144214 PASS; config and nft native callback passed on preceding source/checker SHA 3b7b423 (#51398757013 and #51398757555). Exact Actions for the present NAT-PMP source commit must still be checked.
- On 3b7b423, HTTPD #51398756984 and UDP receive #51398757137 ultimately PASS. Network/lease #51398756937, 802.1x #51398757148, SSDP M-SEARCH #51398756991, NFQUEUE SSDP #51398757006, options parser #51398757001 and select bounds #51398756983 also PASS.
- On 943fb85, XY-C1 #51398367713 was still running at last poll; NVRAM #51398367699 later PASS. Recheck the XY-C1 run to completion.

## Recent MiniUPnP protocol work already present on main

- NAT-PMP lifetime-zero deletion stages owned mappings before firewall deletion, preserves non-owned entries, enforces protocol scope for wildcard requests, and attempts the full staged set after individual failures.
- NAT-PMP optional descriptions are initialized before indexed lookup; source-address inet_ntop failure drops the packet immediately.
- PCP optional descriptions are initialized before indexed peer/redirect lookup and pinhole-info lookup; all three PCP address conversion failures now fail closed.

## Verification boundary

- The source helper tests are intended to run with the existing GNU89 ASan/UBSan config regression. No local compiler or target compile is claimed by this session.
- No same-SHA full firmware build/TRX/artifact result or physical-router L4 result is claimed.
- The frozen backup remains untouched.

## Exact first action for the next GPT

Read live main and inspect the exact Actions for the current NAT-PMP commit. Require GNU89 ASan/UBSan policy test and the source checker to pass; diagnose and repair any real failure from its job log. Then continue an independent PCP/NAT-PMP backend audit. Firmware L3 needs same-SHA Build, TRX verification and uploaded artifact; router L4 remains unverified.
