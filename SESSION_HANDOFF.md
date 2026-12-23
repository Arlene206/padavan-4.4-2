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
- Current source base: 87f1237c5a49de5018158ffe7f8d884458cf66f3; this atomic task fixes failed NAT-PMP response fields.
- Frozen backup: backup/pre-plugin-overhaul-2026-11-14 at 72f4f157a084f8184b9597ca5bf334b8080e5807. Never modify it.
- Follow AI_BOOTSTRAP_PROMPT.md and AI_DEVELOPMENT_PROTOCOL.md. Work on main only; no branches/PRs and no force pushes.

## Active task and exact Actions evidence

- NAT-PMP §3.3 retry recovery reuses already-existing explicit redirect mappings for the same client/protocol/internal port and renews only NAT-PMP-owned entries. Finite UPnP/admin mappings remain unchanged.
- A review of response serialization found that mapping failures (permission refusal, backend lookup failure or resource exhaustion) still echoed the request's suggested external port and requested lifetime. A failed mapping response must return external port 0 and lifetime 0 because neither was assigned.
- The current change adds a policy helper before public response serialization, clears external-port/lifetime only for nonzero result codes, preserves successful values, adds GNU89 tests for result codes 2/3/4 and nullable pointers, and extends the caller source checker.
- Live parent 87f1237c5a49de5018158ffe7f8d884458cf66f3 includes the preceding independent commit "fix(miniupnpd): preserve indexed iptables lookup errors". That source fix captures and restores errno around iptables init/chain/iterator calls and handle cleanup; its regression harness compiles the actual getter with errno-clobbering mocks against both legacy pointer-handle and IPTABLES_143 value-handle APIs. Exact Actions on 87f1237c5a49de5018158ffe7f8d884458cf66f3: AI handoff #51402603678 PASS; MiniUPnP config #51402603599 was IN_PROGRESS (job 158825595418); XY-C1 #51402603941 IN_PROGRESS; other host jobs also pending at last poll. Recheck rather than assuming outcomes.
- Exact prior source validation: config #51401229826 PASS on 1280420 (GNU89 ASan/UBSan + source checker); native nft callback #51400776006 PASS on production source 41d7851; 41d's NVRAM transaction audit #51400775981 PASS.

## Recent MiniUPnP protocol work already present on main

- NAT-PMP lifetime-zero deletion stages owned mappings before firewall deletion, preserves non-owned entries, and continues attempting all staged deletes after an individual failure.
- NAT-PMP optional descriptions are initialized before indexed lookup; source-address inet_ntop failure drops the packet immediately.
- PCP optional descriptions are initialized before peer/redirect/pinhole indexed lookups; PCP address conversion failures fail closed.
- NAT-PMP retry recovery covers explicit redirect rules. Transient outbound-TCP-SYN conntrack mappings are outside the indexed redirect table; conntrack-backed RFC coverage remains a separate audit and is not claimed complete.

## Verification boundary

- Parent 87f1237c5a49de5018158ffe7f8d884458cf66f3: AI handoff passed, but exact config and the concurrent indexed-getter regression were still running at the last poll. The current response-field fix is not yet tested by Actions.
- No same-SHA full firmware/TRX/artifact result or physical-router L4 test is claimed. The frozen backup remains untouched.

## Exact first action for the next GPT

Inspect exact-head Actions for this commit, especially MiniUPnP config #51402603599's indexed-getter test plus this NAT-PMP failed-response regression and source checker. Require the native nftables target build when its workflow runs. Read job logs and repair actual failures. Continue the separate conntrack-backed NAT-PMP §3.3 audit while XY-C1 #51402603941 is pending; do not idle. Firmware L3 requires a same-SHA Build, TRX verification and artifact upload; router L4 remains unverified.
