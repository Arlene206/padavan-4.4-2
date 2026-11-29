## 2026-11-29 — LLMNR unicast TCP responder checkpoint

- Product-source SHA: `4f74e34ce8867c42d56f5feaaf5a88eceff6714f`; it adds accepted DNS/TCP framing, same-stream response, monotonic deadline, hop-limit 1 and UDP datagram truncation rejection. The isolated GNU99/`-Werror`/ASan/UBSan policy regression passed locally and the exact-head Actions regression binary ran before the Python source contract failed.
- Exact-head LLMNR TCP workflow #46257567356 failed at the checker assertion for the UDP length guard because the checker expected a `size_t` cast while production correctly compared the `ssize_t` return from `recvfrom(MSG_TRUNC)`. This corrective commit changes only that checker assertion; exact-head rerun pending.
- On source SHA `4f74e34...`, bounded LLMNR question regression #46257567178 and MiniUPnP descriptor bounds #46257567227 passed. NVRAM audit #46257567216, XY-C1 #46257567192, Process inventory #46257567183, Process lifecycle #46257567264 and AI docs #46257567235 were still running at last check. None of those pending results is yet transferable to a later SHA.
- Previous baseline evidence remains in Git history; do not repeat repository-wide audits. Frozen backup `backup/pre-plugin-overhaul-2026-11-14` last confirmed at `72f4f157a084f8184b9597ca5bf334b8080e5807`; never modify. Legacy PR #1 remains closed/unmerged.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; development only on `main`.
- Startup recovery completed once. Do not reopen the immutable backup or repeat completed module inventories.
- Active task: correct the signed-`ssize_t` expectation in the LLMNR TCP source checker, then validate its exact SHA.

## Active task

1. Inspect the exact-head LLMNR TCP source-checker rerun for this correction. Repair only the first causal failure.
2. Inspect XY-C1 on the latest production-source SHA: Build, TRX verification and artifact upload must all pass for L3.
3. Complete the pending NVRAM, Process inventory/lifecycle and AI-handoff runs against their own recorded SHAs; don't mistake PENDING for PASS.
4. Continue an independent P1 stability/security defect while builds and audits are pending.

## Verification boundary

- LLMNR TCP framing policy regression: PASS locally in GNU99/`-Werror`/ASan/UBSan harness; exact-head job reached the source-contract step and failed on the checker cast expectation.
- LLMNR TCP checker correction: committed here; exact-head rerun pending.
- Existing LLMNR question parser check: PASS on `4f74e34...`.
- L3: NOT VERIFIED until exact production-source XY-C1 Build, TRX and artifact upload all pass.
- L4: NOT VERIFIED; no MIPS runtime, physical router or live LLMNR interoperability is claimed.

## Exact first action for the next GPT

Fetch live `main`, inspect its exact SHA's `wsdd2 LLMNR unicast TCP framing regression` run first, then inspect XY-C1 Build/TRX/artifact steps for the matching production SHA. Finish NVRAM and Process checks on their own SHAs and continue the next independent P1 stability/security fix.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect the live repository state and compare the active source SHA, exact-head CI transitions and first independent next action before ending. If all checkpoint facts and the first action are already accurate, explicitly conclude the check with no file change and no commit; do not create a no-op commit.

Compare live main and the product-source SHA before ending. Update this file only when active task, validation, blocker or exact next action materially changes. Do not create a docs-only follow-up solely to record completed CI.

# Cross-session execution mandate

Continue the same authorized development work without asking the user what to do next or requesting repeated authorization. For each logical fix, inspect callers and error paths, add regression tests, run tests and publish one atomic main commit. For multi-file changes, create all blobs, one complete tree based on the exact fetched main tree, and one commit with the fetched main SHA as its sole parent; update main via non-forced compare-and-swap against that exact parent. Never force-push, create a development branch/PR or modify the frozen backup. Pending Actions do not block independent tasks. Before context exhaustion, finish a safe slice, verify exact-SHA Actions and leave an accurate first next action. Never claim unrun tests, artifacts or hardware validation.
