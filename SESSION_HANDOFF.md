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
- Current source base: 3b7b42326ab8f0f4df5f8ef8dfcf097d2b3e8557.
- Frozen backup: backup/pre-plugin-overhaul-2026-11-14 at 72f4f157a084f8184b9597ca5bf334b8080e5807. Never modify it.
- Follow AI_BOOTSTRAP_PROMPT.md and AI_DEVELOPMENT_PROTOCOL.md. Work on main only; no branches/PRs and no force pushes.

## Active task

- Parent commit 943fb85d21900adafb00427202b256cbcc62d63a adds fail-closed handling for the three PCP inet_n46top conversions. Child 3b7b42326ab8f0f4df5f8ef8dfcf097d2b3e8557 fixes the PCP checker SyntaxError with exact raw-string source checks for all three optional-description initializations; no PCP production C source changed in that checker repair.
- On exact SHA 3b7b423, MiniUPnP config #51398757013 PASS and nft callback #51398757555 PASS. HTTPD #51398756984 and UDP receive #51398757137 were IN_PROGRESS at last poll; recheck. Also passed: network/lease text #51398756937, 802.1x #51398757148, SSDP M-SEARCH #51398756991, NFQUEUE SSDP #51398757006, options parser #51398757001 and select bounds #51398756983.
- AI handoff #51398756917 failed because this file lacked the mandatory end-of-session checkpoint clause and canonical section headings. This update repairs that contract. Earlier 943fb85 jobs: AI handoff #51398367702 PASS, UDP receive #51398367679 PASS, network/lease text #51398367676 PASS, HTTPD #51398367577 PASS and process inventory #51398368060 PASS. Config #51398367687 and nft #51398367610 failed on the malformed checker syntax fixed in 3b7b423. XY-C1 #51398367713 and NVRAM #51398367699 were pending at last poll; recheck.
- The checker fix follows an exact Python SyntaxError in Actions; it is not a production C failure.

## Recent MiniUPnP protocol work already present on main

- NAT-PMP lifetime-zero deletion stages owned mappings before firewall deletion, preserves non-owned entries, enforces protocol scope for wildcard requests, and attempts the full staged set after individual failures.
- NAT-PMP optional descriptions are initialized before indexed lookup; source-address inet_ntop failure drops the packet immediately.
- PCP optional descriptions are initialized before indexed peer/redirect lookup and pinhole-info lookup; all three PCP address conversion failures now fail closed.
- These slices have regression/source-contract coverage. Do not repeat them absent new evidence.

## Verification boundary

- Exact config #51398757013 and nft callback #51398757555 pass on 3b7b423; the native nft callback workflow completed successfully.
- No same-SHA full firmware build/TRX/artifact result is claimed for the PCP source changes, and no physical router L4 test is claimed.
- The frozen backup remains untouched.

## Exact first action for the next GPT

Read live main and check exact-head Actions. First settle HTTPD and UDP jobs on 3b7b423, then inspect the AI handoff run for this checkpoint commit. Also recheck pending XY-C1/NVRAM jobs for 943fb85. Once PCP gates are clean, resume the NAT-PMP RFC 6886 section 3.3 lost-acknowledgement retry audit: inspect the current positive-lifetime caller, indexed backend getters, remote-host constraints and permission checks before editing. Firmware L3 needs same-SHA Build, TRX verification and uploaded artifact; router L4 remains unverified.
