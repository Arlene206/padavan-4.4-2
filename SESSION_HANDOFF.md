# Current session handoff — 2026-12-05 UTC

## Current repository state

- Main parent before the source-contract correction: 81e2108d340d9aa60a7de7cceb756555da1f8837. The bridge ioctl error normalization source slice is committed as 81e2108d340d9aa60a7de7cceb756555da1f8837.
- Frozen backup backup/pre-plugin-overhaul-2026-11-14: 72f4f157a084f8184b9597ca5bf334b8080e5807, untouched/read-only. Main-only complete-tree atomic commits, non-forced expected-parent CAS; no branches or force-pushes.
- On exact source 81e2108, AI handoff documentation #47584107437 PASS. Interface IRQ/errno #47584107434 FAILED at the production source-order script after the compiled GNU89 sanitizer regression binary PASSED. It hit stale matcher literals in ifconfig and bridge mutator code that had already normalized missing errno to EIO; the bridge membership helper's expected cleanup-call count also needed to account for the new third branch. This workflow-only commit corrects those stale assertions.
- WAN route #47584107553 and XY-C1 #47584107484 were still running; Process inventory #47584107590, workflow size #47584107405 and other independent exact-head Actions were also active.
- Latest confirmed XY-C1 L3 remains older #47581713569 on production SHA 9588b5351d808d41b33c4413066a32102b43041e (Build/TRX/artifact PASS only for that SHA). Physical-router L4 remains NOT VERIFIED.

## Active task

- Complete the source-contract correction for the bridge errno hardening. The production code now normalizes failure errno on bridge create/delete, bridge-empty inventory, bridge-name copy validation and membership snapshot failure paths.
- Update the Interface IRQ workflow's older ifconfig and bridge-mutator matcher literals to the EIO-fallback logic, and update the expected bridge membership cleanup count from two to three. The focused sanitizer executable on 81e2108 already passed; exact source-order and WAN route reruns are next.

## Exact-head verification

- Inspect the Interface IRQ/errno source-order workflow on the exact correction SHA; both sanitizer executable and Python source contract must pass.
- Inspect WAN route after its checker correction in b2e971c and the subsequent bridge source changes.
- Inspect AI handoff, workflow-size, Process inventory and XY-C1 workflows. L3 requires production detector, firmware Build, TRX verification and artifact upload to PASS on the same SHA.

## Verification boundary

The bridge source changes preserve the existing ownership, retry and topology semantics; the Interface IRQ policy executable passed on the preceding SHA, but the source-order assertions are currently being corrected. Do not treat a failed source contract as a pass. No physical-router L4 validation has been performed.

## Exact first action for the next GPT

1. Fetch live main and verify the exact source-contract correction SHA.
2. Inspect Interface IRQ/errno and WAN route runs and read any failed job logs.
3. Check exact XY-C1 Build, TRX and artifact independently; keep L3 NOT VERIFIED if any gate is missing.
4. Continue another independent P1 stability/security slice while unrelated PENDING Actions run.

## Cross-session execution mandate

Use one complete Git tree/commit per logical task, then update main with a non-forced compare-and-swap using the exact expected parent SHA; one atomic main commit per multi-file slice. Never touch the frozen backup. Before context exhaustion, update this handoff with exact SHA, test and CI state.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Before context exhaustion or every normal session end, compare live main, active task, exact-head Actions, validation boundary, blockers and the exact first action for the next GPT. If all are accurate, explicitly conclude with no file change and no commit.
