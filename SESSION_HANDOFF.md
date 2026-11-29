## 2026-11-29 — LLMNR unicast TCP responder checkpoint

- Latest main parent before this atomic LLMNR source slice: `7857d3434b0f86b87a763a9d3fedf7e42559272a`. The new commit includes production source, transport policy, host regression, source contract, host workflow, XY-C1 path coverage, development log, roadmap and this handoff.
- Confirmed defect: `wsdd2.c` registered IPv4/IPv6 LLMNR TCP listeners, but `llmnr_recv()` called `recvfrom()` on the listening socket. It never accepted a client, consumed DNS/TCP's two-byte length prefix or sent a response on the accepted connection. RFC 4795 requires unicast LLMNR queries to use TCP and requires the response to use the same connection. The new path accepts, reads one bounded frame under a five-second monotonic deadline, sends a length-prefixed response on the same stream and closes the client. Listener and accepted stream set IPv4 TTL / IPv6 unicast hop limit to 1. UDP now rejects truncated datagrams.
- Isolated GNU99/`-Werror`/ASan/UBSan TCP framing policy test: PASS locally. Full source-contract integration and exact-head Actions are pending; no MIPS runtime, firmware build or L4 hardware result is claimed.
- Prior exact-head evidence: DHCP DECLINE/RELEASE contract #46256580776 PASS on `f9b3330b510df84ce2244aa2ff86cd2c7a2c2bd0`. MiniUPnP checks and Process inventory #46256538113, #46256538355, #46256538112 and #46256538229 PASS on `8514d4b0836fab8636062a71d40122672659ab07`. NVRAM audit #46256538156 and XY-C1 #46256538133 were still in progress on that older source SHA when last checked; they do not validate the LLMNR change.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14` last confirmed at `72f4f157a084f8184b9597ca5bf334b8080e5807`; never modify. Legacy PR #1 remains closed/unmerged.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; development only on `main`.
- Startup recovery was completed once. Do not repeat earlier repository-wide audits or reopen the immutable backup.
- Active engineering slice: restore the nonfunctional LLMNR unicast TCP response path and validate the exact production SHA.

## Active task

1. Inspect the exact-head `wsdd2 LLMNR unicast TCP framing regression` job first. Diagnose the first causal failure only; the standalone policy test passed locally, but the repository source-contract checker has not yet run in GitHub Actions.
2. Inspect the new XY-C1 run on the exact production-source SHA. L3 requires Build, TRX verification and artifact upload all to pass on the matching SHA.
3. Resolve the final outcomes of NVRAM audit #46256538156 and XY-C1 #46256538133 on their own SHA `8514d4b...`; do not transfer them to a newer source head.
4. Continue with a distinct P1 userland stability/security defect while unrelated checks remain pending.

## Verification boundary

- LLMNR TCP prefix/read/send policy test: PASS locally in an isolated GNU99/`-Werror`/ASan/UBSan harness.
- LLMNR source contract and exact-head workflow: PENDING until the Actions run for the new main commit completes.
- LLMNR UDP truncation rejection: source change included; integrated Action pending.
- L3: NOT VERIFIED until same-source XY-C1 Build, TRX verification and artifact upload complete.
- L4: NOT VERIFIED; no physical-router or live LLMNR interoperability result is asserted.

## Exact first action for the next GPT

Fetch live `main`, capture its exact SHA and inspect the `wsdd2 LLMNR unicast TCP framing regression` run triggered by this commit. Then inspect the matching XY-C1 run's Build/TRX/artifact steps and complete the pending NVRAM audit on its original SHA. Continue independently with the next P1 stability/security defect; do not restart bootstrap or repeat finished module audits.

## Mandatory handoff checkpoint

Compare live main and the source SHA containing this checkpoint before ending. Refresh this file only when the active task, validation result, blocker or first next action materially changes. Do not create a docs-only commit solely to record completed CI results.

# Cross-session execution mandate

Continue the same authorized development work without asking the user what to do next or requesting repeated authorization. For each logical fix, inspect relevant callers and error paths, add regression tests, run tests and publish one atomic main commit. For multi-file changes, create all blobs, one complete tree based on the fetched main tree, and one commit with the fetched main SHA as its sole parent; update main via non-forced compare-and-swap against that exact parent. Never force-push, create a development branch/PR or modify the frozen backup. Pending Actions do not block independent tasks. Before context exhaustion, finish a safe slice, verify exact-SHA Actions and leave an accurate first next action. Never claim unrun tests, artifacts or hardware validation.
