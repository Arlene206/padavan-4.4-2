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
- Current source base: 254e89feb69dcb8f7226b62e3743de49b8298edb; this child removes a generated-config dependency from the IPTC indexed-lookup test harness.
- Frozen backup: backup/pre-plugin-overhaul-2026-11-14 at 72f4f157a084f8184b9597ca5bf334b8080e5807. Never modify it.
- Follow AI_BOOTSTRAP_PROMPT.md and AI_DEVELOPMENT_PROTOCOL.md. Work on main only; no branches/PRs and no force pushes.

## Active task and exact Actions evidence

- NAT-PMP §3.3 retry recovery reuses existing explicit redirects for the same client/protocol/internal port, rechecks permissions, and renews only NAT-PMP-owned mappings. Finite UPnP/admin mappings remain unchanged. Failed NAT-PMP mapping responses now clear unassigned external port/lifetime fields.
- Legacy iptables get_redirect_rule_by_index() now preserves chain/iterator backend errors across diagnostics and iptc_free(). Its regression extracts the actual production getter and compiles it with injected errors/clobbering mocks for both legacy pointer-handle and IPTABLES_143 value-handle APIs.
- Exact 87f1237 config #51402603599 failed because the isolated generated caller omitted the getter prototype (-Werror=implicit-function-declaration). Exact cc0f434 config #51402875804 reproduced that failure. The pre-existing IPTC helper runtime regression passed before the new indexed-getter compile.
- The first follow-up 254e89f attempted to include commonrdr.h, but exact config #51403273636 then failed because that public header requires generated config.h, which is unavailable in this standalone harness. This is still a test-harness dependency issue, not a production source compile error.
- This child uses the exact public function prototype in the isolated translation unit without including commonrdr.h or generated config.h. The next exact config run must compile/run both getter API variants and continue through the source checker and full config suite.
- On exact 254e89f, AI handoff #51403273751, UDP framing #51403273651, 802.1x #51403273771, network/lease text #51403273615, options #51403273804, select bounds #51403273997, NFQUEUE #51403273693 and SSDP M-SEARCH #51403273711 passed; HTTPD #51403273807 was IN_PROGRESS at last poll. MiniUPnP config #51403273636 failed at the missing generated config.h include.
- Prior independent source validation: exact 41d785 native nft callback/build #51400776006 PASS and NVRAM #51400775981 PASS; exact 1280420 config #51401229826 PASS before the indexed-getter harness was added.
## Recent MiniUPnP protocol work already present on main

- NAT-PMP lifetime-zero deletion stages owned mappings before firewall deletion, preserves non-owned entries, and attempts all staged deletes after individual failures.
- NAT-PMP optional descriptions are initialized before indexed lookup; source-address inet_ntop failure drops the packet immediately.
- NAT-PMP §3.3 retry recovery reuses existing explicit redirects, rechecks permission, and renews only NAT-PMP-owned mappings. Finite UPnP/admin mappings are unchanged; transient outbound-TCP-SYN conntrack mappings remain a separate audit.
- Failed NAT-PMP mapping response fields now clear external port/lifetime on nonzero result codes; success fields are preserved. GNU89 cases cover result codes 2/3/4 and nullable outputs.
- PCP optional descriptions are initialized before indexed peer/redirect/pinhole lookups; PCP address-conversion failures fail closed.
- The concurrent parent commit also hardened iptables indexed getter errno propagation, with a standalone test harness covering both pointer-handle and value-handle API shapes.

## Verification boundary

- Exact 254e89f MiniUPnP config #51403273636 failed only when the isolated indexed-getter test translation unit included commonrdr.h and encountered missing generated config.h. Earlier policy tests and the original production IPTC helper test passed.
- This child replaces the header include with the matching public function prototype. No test pass is claimed until the exact-head config run compiles and executes both API variants, passes the source checker, and completes remaining steps.
- Exact 254e89f AI handoff #51403273751 passed; HTTPD #51403273807 was still IN_PROGRESS at last poll. No same-SHA firmware/TRX/artifact result or physical-router L4 test is claimed. Frozen backup remains untouched.

## Exact first action for the next GPT

Inspect the exact-head MiniUPnP config run for this test-prototype correction. Require the extracted production getter and the injected legacy pointer-handle plus IPTABLES_143 value-handle mocks to compile/run, followed by the source checker and all remaining regression steps. Then fix any real failure before continuing the independent PCP PEER conntrack endpoint audit: existing conntrack results currently reuse the external port but leave the request's suggested external address in the rule and response.
