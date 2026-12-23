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
- Current source base: 0f01be2fd2dcb69845b3f5b20295fcda22f16fac; this is a follow-up lease-preservation correction to the NAT-PMP retry recovery commit.
- Frozen backup: backup/pre-plugin-overhaul-2026-11-14 at 72f4f157a084f8184b9597ca5bf334b8080e5807. Never modify it.
- Follow AI_BOOTSTRAP_PROMPT.md and AI_DEVELOPMENT_PROTOCOL.md. Work on main only; no branches/PRs and no force pushes.

## Active task

- NAT-PMP §3.3 retry recovery was added in 0f01be2. It locates an existing redirect by internal client, protocol, internal port and wildcard remote-host selector, then returns the assigned external port after rechecking permission policy.
- A focused follow-up review found that the first version refreshed every finite existing mapping, including finite UPnP/admin-created entries. That could silently replace an administrator's original lease with the NAT-PMP client's requested lifetime and update its metadata. Existing non-NAT-PMP mappings must be returned unchanged; only NAT-PMP-owned entries (identified by the NAT-PMP description prefix) are renewed.
- This correction removes the timestamp-based refresh classifier and only calls canonical upnp_redirect() when the existing mapping is explicitly NAT-PMP-owned. Indexed lookup no longer requests the timestamp output. The existing ownership unit test already covers NAT-PMP vs non-NAT-PMP descriptions; the source checker now requires the owner-only refresh branch and forbids timestamp-based classification.
- Parent 0f01be2 exact MiniUPnP config #51400068005 PASS (includes GNU89 ASan/UBSan redirect policy test and source checker), native nft callback #51400067794 PASS including complete native nftables miniupnpd target build, and AI handoff #51400068081 PASS. NFQUEUE #51400067863, options #51400067660, network/lease text #51400067869, UDP receive #51400067707, select bounds #51400067790, 802.1x #51400067682, SSDP M-SEARCH #51400067672, HTTPD security #51400067716 and process inventory #51400067966 PASS.
- At last poll on 0f01be2, XY-C1 firmware #51400067553 and NVRAM transaction audit #51400068029 remained IN_PROGRESS. Recheck them; no TRX/artifact result is claimed until their final workflow completion is observed.

## Recent MiniUPnP protocol work already present on main

- NAT-PMP lifetime-zero deletion stages owned mappings before firewall deletion, preserves non-owned entries, enforces protocol scope for wildcard requests, and attempts the full staged set after individual failures.
- NAT-PMP optional descriptions are initialized before indexed lookup; source-address inet_ntop failure drops the packet immediately.
- PCP optional descriptions are initialized before indexed peer/redirect lookup and pinhole-info lookup; all three PCP address conversion failures now fail closed.
- RFC 6886 §3.3 retry handling returns the existing assigned port for explicit redirect mappings. Detection of transient outbound-TCP-SYN conntrack mappings remains outside the indexed redirect-rule table and needs separate backend investigation before claiming full coverage.

## Verification boundary

- Parent config run #51400068005 and native nft callback #51400067794 passed on 0f01be2; full native nftables target compiled successfully. The current follow-up changes require exact-SHA config and nft revalidation.
- No local compiler, same-SHA full firmware/TRX/artifact result, or physical-router L4 test is claimed for this follow-up.
- The frozen backup remains untouched.

## Exact first action for the next GPT

Read live main and inspect Actions for the exact follow-up commit SHA. Require GNU89 ASan/UBSan policy tests, the redirect source checker, and full native nftables target build to pass. Then recheck the still-running parent XY-C1 #51400067553 and NVRAM #51400068029 workflows. Continue the separate conntrack-backed NAT-PMP §3.3 audit only after exact-SHA gates pass. Firmware L3 requires same-SHA Build, TRX verification and artifact upload; router L4 remains unverified.
