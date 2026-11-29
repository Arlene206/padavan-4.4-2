# Current continuation checkpoint — 2026-11-29

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; authorized branch: `main`.
- Parent main SHA for this RAETH source-checker correction: `4353b184cc2075d3ee3fd747d74e2ef56e4f0ec0`; this checker/handoff update is THIS COMMIT.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`. Preserve; do not modify.
- One-time startup/protocol recovery is complete. Continue directly from live main.

# Cross-session execution mandate

Continue one implementation stream across GPT conversations. Prefer source fixes and focused regression tests over planning. Use one complete Git tree and one atomic main commit per logical task; update main with `force:false` and `expected_sha`. Never force-push, create working branches or open PRs. Check each landed SHA's Actions. PASS continues, FAIL is diagnosed and repaired, PENDING permits independent work. Before context exhaustion, leave a precise first action and verification boundary.

## Active task

### Enforce the NAPI RX budget exactly across all RAETH receive backends

- The six PDMA receive loops (normal PDMA, HW-LRO and RSS rings 0–3) used `rx_processed++ > budget` in a combined budget/descriptor-ready check. Since post-increment advances before the comparison, each loop could consume `budget + 1` packets; on an empty ring it could also report one unit of work despite processing no descriptor.
- Added a shared budget predicate that treats zero/negative budgets as exhausted and stops when processed work reaches the supplied budget. The counter increments only after confirming a descriptor is CPU-owned, so empty queues report zero and a poll never consumes more than its assigned budget.
- Added GNU89 ASan/UBSan regression coverage for zero, negative, one-packet, exact-boundary and over-boundary cases. The existing six-function source checker now enforces budget guard → DDONE check → count increment ordering for all six receive backends. The existing RAETH RX workflow compiles the new fixture.
- The three GNU89/Werror ASan/UBSan policy executables passed on exact SHA `4353b184cc2075d3ee3fd747d74e2ef56e4f0ec0`. The source checker then failed on a test-only brittle anchor: normal PDMA does not contain the HW-LRO/RSS prefetch comment. Replaced it with the common RX buffer allocation anchor; exact-head source-contract rerun is pending on THIS COMMIT. No local checkout is mounted, so no local compilation is claimed. XY-C1 Build/TRX/artifact remains pending.
- Prior exact-head DHCP hardening `d7e77f9cc6db41af16a00d26586e2eb4f99640cf`: DHCP server select policy #46316682066 PASS; AI handoff #46316682023 PASS; Process inventory #46316682060 PASS; DHCP lease deadline #46316682033 PASS; DHCP DECLINE/RELEASE #46316682311 PASS; DHCP ARP probe #46316681972 PASS; MiniUPnP bounds #46316682006 PASS; udhcpc script status #46316682073 PASS. NVRAM #46316682092 and USB storage #46316682068 were still running; XY-C1 #46316682052 had not started Build (Build/TRX/artifact pending).
- Parent NVRAM transaction audit #46316178383 later completed PASS. Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`; do not touch it.

## Verification boundary

- RAETH target, mapped-length and NAPI budget fixtures passed on `4353b184cc2075d3ee3fd747d74e2ef56e4f0ec0`; source contract failed on the checker-only prefetch-comment anchor and is corrected in THIS COMMIT, pending rerun.
- XY-C1 Build, TRX verification and artifact upload: pending for THIS production-source SHA; earlier firmware runs on different SHAs do not verify this change. MIPS DMA/packet behavior and physical GE2 routing remain unverified.
- d7 exact-head DHCP select policy and handoff-document checks PASS. That commit's XY-C1 #46316682052 was still pending at Build XY-C1 when last checked; no L3 claim for d7.

## Exact first action for the next GPT

1. Inspect the exact-head RAETH RX target workflow for THIS COMMIT; confirm the source checker now passes all six functions after switching to the common allocation anchor.
2. Inspect exact-head XY-C1 Build, TRX verification and artifact upload separately; do not substitute older-SHA evidence.
3. Continue an independent stability/security fix while unrelated Actions are pending. Preserve the frozen backup and one-tree/one-commit expected-SHA workflow.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.

Every session MUST compare live repository state with this checkpoint before ending: source/test/build baseline, active task, relevant exact-head Actions, validation boundary, blockers and exact first action. A relevant exact-head Action changing from PENDING to PASS/FAIL is checkpoint information. Update the handoff when those facts materially change; if still accurate, state that explicitly and do not create a no-op commit. This is a required accuracy check, not a requirement to edit documentation every session.

