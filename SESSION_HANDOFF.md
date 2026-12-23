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
- Current source base: 1280420fa59aff8e296e30d9429a10cd3cbb7b0b; this child hardens legacy iptables indexed redirect lookup against false ENOENT on backend failures and adds dual-API regression coverage.
- Frozen backup: backup/pre-plugin-overhaul-2026-11-14 at 72f4f157a084f8184b9597ca5bf334b8080e5807. Never modify it.
- Follow AI_BOOTSTRAP_PROMPT.md and AI_DEVELOPMENT_PROTOCOL.md. Work on main only; no branches/PRs and no force pushes.

## Active task and exact Actions evidence

- NAT-PMP §3.3 retry recovery on 0f01be2 reuses an existing mapping's assigned external port for repeated requests to the same internal address/protocol/port. Follow-up 41d7851 correctly limits lease/metadata refresh to mappings explicitly owned by NAT-PMP; finite UPnP/admin mappings remain unchanged.
- Exact current-parent 1280420 MiniUPnP config run #51401229826 PASS, including the existing GNU89 ASan/UBSan IPTC helper regression and legacy lookup source checker; AI handoff #51401229732 PASS. Options parser #51401229750, NFQUEUE #51401229746, text input #51401230068, UDP framing #51401229697, SSDP M-SEARCH #51401229902, select bounds #51401229747, 802.1x #51401229752 and HTTPD #51401229758 also PASS.
- Parent 41d785 nft callback #51400776006 PASS, including complete native nftables miniupnpd target build; NVRAM audit #51400775981 PASS. XY-C1 #51400775935 remained IN_PROGRESS at last observation and is not a reason to idle.
- New active defect: legacy iptables get_redirect_rule_by_index() did not reset/capture errno around chain/iterator operations and did not preserve a negative iterator result across iptc_free(). A backend error could therefore be misreported as clean ENOENT, allowing NAT-PMP retry logic to allocate against an unreadable mapping table.
- This child adds errno capture/reset/restoration, compiles the extracted production getter against errno-clobbering mocks for both legacy pointer-handle and IPTABLES_143 value-handle APIs, and tightens the source-order checker. The new exact-head MiniUPnP config run is the validation gate.
## Recent MiniUPnP protocol work already present on main

- NAT-PMP lifetime-zero deletion stages owned mappings before firewall deletion, preserves non-owned entries, enforces protocol scope for wildcard requests, and continues attempting staged deletes after individual failures.
- NAT-PMP optional descriptions are initialized before indexed lookup; source-address inet_ntop failure drops the packet immediately.
- PCP optional descriptions are initialized before indexed peer/redirect lookup and pinhole-info lookup; all three PCP address conversion failures now fail closed.
- NAT-PMP §3.3 retry handling reuses existing explicit redirect mappings. Transient outbound-TCP-SYN conntrack mapping discovery remains a separate backend audit and is not claimed complete.

## Verification boundary

- Exact 1280420 MiniUPnP config run #51401229826 passed all reported steps, including the existing IPTC helper runtime test and indexed redirect query source checker; AI handoff #51401229732 passed.
- Parent 41d785 nft callback #51400776006 passed the complete native nftables miniupnpd target build; NVRAM #51400775981 passed. XY-C1 #51400775935 was still IN_PROGRESS at last observation.
- This child adds the indexed-getter regression to the existing config job; its exact-head compile/run and source-contract results must be checked after push. No local compiler execution is claimed.
- No same-SHA firmware Build/TRX/artifact result or physical-router L4 test is claimed. Frozen backup remains untouched.

## Exact first action for the next GPT

Inspect push Actions on the new exact main SHA. Require miniupnpd atomic configuration publication to compile/run the actual get_redirect_rule_by_index() body under both IPTC handle APIs with injected init, chain, first/next iterator, and errno-clobbering cleanup failures; require clean exhaustion to remain ENOENT and require the source checker to pass. Continue the independent PCP/NAT-PMP conntrack-backed retry audit while XY-C1 #51400775935 remains pending; do not wait idly. Firmware L3 requires one exact-SHA Build, TRX verification and artifact upload; router L4 remains unverified.
