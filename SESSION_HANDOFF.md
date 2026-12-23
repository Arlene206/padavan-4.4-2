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
- Current source base: cc0f434885247e97073ded1e7c72e2fd71c4ae59; this atomic follow-up completes a missing prototype in the IPTC indexed-lookup test harness.
- Frozen backup: backup/pre-plugin-overhaul-2026-11-14 at 72f4f157a084f8184b9597ca5bf334b8080e5807. Never modify it.
- Follow AI_BOOTSTRAP_PROMPT.md and AI_DEVELOPMENT_PROTOCOL.md. Work on main only; no branches/PRs and no force pushes.

## Active task and exact Actions evidence

- Exact cc0f434885247e97073ded1e7c72e2fd71c4ae59 MiniUPnP config run #51402875804 failed in the new indexed IPTC getter test harness. The harness extracted `get_redirect_rule_by_index()` from production `iptcrdr.c` but omitted its public declaration, so compiling the synthetic caller failed under `-Werror=implicit-function-declaration`. Earlier MiniUPnP policy regressions passed; this is a test-harness include defect, not a production-code compile failure.
- Fix adds the canonical `commonrdr.h` declaration to the generated indexed test translation unit. This keeps the test using the same public API as production.
- Exact cc0f runs already passed: AI handoff #51402875902; process inventory #51402875814; 802.1x #51402876027; options #51402876295; NFQUEUE #51402875975; SSDP M-SEARCH #51402875864; UDP receive #51402876090; select bounds #51402875993; network/lease text #51402875914.
- Still running at last poll on cc0f: native nft callback/build #51402875948, XY-C1 #51402875941, NVRAM transaction #51402876020, and HTTPD security #51402875833. Recheck their final statuses.
- The failed-response NAT-PMP helper is already part of cc0f; the exact config job reached the later indexed-getter harness failure, but its full action must pass after this declaration fix.

## Recent MiniUPnP protocol work already present on main

- NAT-PMP lifetime-zero deletion stages owned mappings before firewall deletion, preserves non-owned entries, and attempts all staged deletes after individual failures.
- NAT-PMP optional descriptions are initialized before indexed lookup; source-address inet_ntop failure drops the packet immediately.
- NAT-PMP §3.3 retry recovery reuses existing explicit redirects, rechecks permission, and renews only NAT-PMP-owned mappings. Finite UPnP/admin mappings are unchanged; transient outbound-TCP-SYN conntrack mappings remain a separate audit.
- Failed NAT-PMP mapping response fields now clear external port/lifetime on nonzero result codes; success fields are preserved. GNU89 cases cover result codes 2/3/4 and nullable outputs.
- PCP optional descriptions are initialized before indexed peer/redirect/pinhole lookups; PCP address-conversion failures fail closed.
- The concurrent parent commit also hardened iptables indexed getter errno propagation, with a standalone test harness covering both pointer-handle and value-handle API shapes.

## Verification boundary

- Exact cc0f config has a harness-only missing declaration failure; the policy tests ran before that last test compilation.
- Native nft callback, XY-C1, NVRAM, and HTTPD runs on cc0f were pending at last poll. No full firmware/TRX/artifact or physical-router L4 validation is claimed.
- The frozen backup remains untouched.

## Exact first action for the next GPT

Inspect exact-SHA Actions for this harness correction. Require MiniUPnP config regression to pass all GNU89 ASan/UBSan tests, the source checker, and both IPTC indexed getter mock API builds. Recheck native nft callback/build, XY-C1, NVRAM, and HTTPD parent jobs. Then continue the separate conntrack-backed NAT-PMP §3.3 audit. Firmware L3 requires same-SHA Build, TRX validation and artifact upload; router L4 remains unverified.
