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
- Current source base: 41d78519546505f57e0349b487436cac538c2cdb; this child removes an obsolete source-checker assertion only.
- Frozen backup: backup/pre-plugin-overhaul-2026-11-14 at 72f4f157a084f8184b9597ca5bf334b8080e5807. Never modify it.
- Follow AI_BOOTSTRAP_PROMPT.md and AI_DEVELOPMENT_PROTOCOL.md. Work on main only; no branches/PRs and no force pushes.

## Active task and exact Actions evidence

- NAT-PMP §3.3 retry recovery in 0f01be2 locates an existing redirect by internal client/protocol/port, reuses the assigned external port, and rechecks current permission policy.
- Follow-up commit 41d7851 corrected lease preservation: only mappings explicitly owned by NAT-PMP are refreshed. Finite UPnP/admin mappings are returned without changing their lease or metadata.
- Exact 41d7851 MiniUPnP config run #51400775772 FAILED only in the source checker: it still asserted that the removed test_natpmp_existing_mapping_refresh_policy test existed. The earlier GNU89 ASan/UBSan C policy regression passed; this is a stale checker assertion, not a production compile/test failure.
- Exact 41d7851 nft callback #51400776006 PASS, including the complete native nftables miniupnpd target build. AI handoff #51400775941 PASS.
- At last poll, XY-C1 cross-build #51400775935 and NVRAM transaction audit #51400775981 were IN_PROGRESS. Recheck their final states.
- This child removes only the obsolete checker assertion plus updates this handoff and dev log. Exact-SHA config/nft actions must validate the correction.

## Recent MiniUPnP protocol work already present on main

- NAT-PMP lifetime-zero deletion stages owned mappings before firewall deletion, preserves non-owned entries, enforces protocol scope for wildcard requests, and continues attempting staged deletes after individual failures.
- NAT-PMP optional descriptions are initialized before indexed lookup; source-address inet_ntop failure drops the packet immediately.
- PCP optional descriptions are initialized before indexed peer/redirect lookup and pinhole-info lookup; all three PCP address conversion failures now fail closed.
- NAT-PMP §3.3 retry handling reuses existing explicit redirect mappings. Transient outbound-TCP-SYN conntrack mapping discovery remains a separate backend audit and is not claimed complete.

## Verification boundary

- Parent 41d7851 full native nftables callback build passed; its config regression passed the ASan/UBSan C test but failed at the stale checker assertion.
- No same-SHA full firmware/TRX/artifact result or physical-router L4 test is claimed.
- Frozen backup remains untouched.

## Exact first action for the next GPT

Read live main and inspect exact-head Actions for this checker repair. Require MiniUPnP config regression (GNU89 ASan/UBSan policy test and source checker), full native nftables target build and AI handoff validation to pass. Then recheck parent XY-C1 #51400775935 and NVRAM #51400775981 to final states. Continue the independent conntrack-backed NAT-PMP §3.3 audit after these gates. Firmware L3 requires same-SHA Build, TRX verification and uploaded artifact; router L4 remains unverified.
