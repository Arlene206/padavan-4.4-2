# Current continuation checkpoint — 2026-11-29

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; authorized branch: `main`.
- Parent main SHA for this Ethernet LED publication slice: `59002f4de4d8a409fe5e4120ba38a1201c49d656`; this source/test correction is THIS COMMIT.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`. Preserve it; do not modify.
- One-time startup/protocol recovery is complete. Do not repeat broad recovery/audits for completed work.

# Cross-session execution mandate

Continue one implementation stream across conversations. Prefer concrete source fixes plus regression tests over planning. Use one complete Git tree and one atomic main commit per logical slice; update main with `force:false` and `expected_sha`. Never force-push or create development branches/PRs. Validate every commit against exact-SHA Actions; PASS continues, FAIL is diagnosed and fixed, PENDING permits independent work. Before context exhaustion, leave a precise next action and validation boundary.

## Active task

### LED NVRAM publication must gate refresh

- Parent `59002f4de4d8a409fe5e4120ba38a1201c49d656` contained two parallel RC defects:
  - `show_hide_front_leds()` ignored `nvram_set_int_temp("led_front_t", ...)` failure and still sent SIGHUP to `detect_link`.
  - `show_hide_ether_leds()` ignored `nvram_set_int_temp("led_ether_t", ...)` failure and still called `update_ether_leds()`, which would re-read the old `led_ether_t` state and drive hardware from stale configuration.
- Front LED fix landed as `59002f4de4d8a409fe5e4120ba38a1201c49d656`; its exact-head detect-link workflow #46314259911 PASS, including GNU89 Werror + ASan/UBSan tests and the caller source contract.
- This slice generalizes the publication gate and applies it to Ethernet LEDs too. Both RC commands now propagate the NVRAM write status; neither refreshes/applies stale state after a failed write. Successful refresh behavior stays unchanged (front SIGHUP / Ethernet direct hardware update).
- The shared policy regression covers error preservation, skipped callbacks after failed writes, one callback after success, and missing callback rejection. The detect-link workflow verifies both wrappers, dispatcher return propagation and callback destinations.

### Previous networkmap PID startup gate

- Commit `0bc55045d2aee93f309b24ff1881bd3a2091775c` makes networkmap exit nonzero and clean resources before scan initialization when mandatory PID-file publication fails.
- Exact-head networkmap signal lifecycle #46313510372 PASS; AI handoff #46313510343 PASS; MiniUPnP #46313510336 PASS; Process inventory #46313510350 PASS; NVRAM boundary #46313510382 PASS.

### Firmware / exact-head verification

- XY-C1 workflow #46314259826 is for parent `59002f4de4d8a409fe5e4120ba38a1201c49d656`; at last poll Build XY-C1 was not yet reached (setup action running), TRX and artifact pending. The new commit starts a new exact-head run.
- Earlier product source `f5a1a24c91ce636e93a547880c2c13abe054d375` has completed XY-C1 Build, TRX verification and artifact upload PASS (#46312438205); that L3 evidence does not transfer to later source descendants.
- Hardware L4 remains NOT VERIFIED.

## Verification boundary

- Front LED publication gate: PASS on exact SHA `59002f4de4d8a409fe5e4120ba38a1201c49d656` detect-link run #46314259911.
- Ethernet LED publication gate and shared policy expansion: pending exact-head detect-link Actions for THIS COMMIT.
- Networkmap PID fail-closed regression: PASS on exact `0bc55045...` (#46313510372).
- AI docs, MiniUPnP, Process inventory and NVRAM transactions: PASS on exact `0bc55045...` (#46313510343, #46313510336, #46313510350, #46313510382).
- XY-C1 #46314259826 on `59002f4...` was IN_PROGRESS; the exact-head run for THIS COMMIT remains pending.
- Only product SHA `f5a1a24c...` is L3 verified. Hardware L4 NOT VERIFIED.

## Exact first action for the next GPT

1. Inspect detect-link Actions for THIS COMMIT and confirm both front/Ethernet publication gates plus the new tests pass; diagnose the first failing step if not.
2. Inspect XY-C1 Build, TRX verification and artifact upload for the exact new commit SHA; do not inherit the f5a1 L3 result.
3. Continue the next concrete P1 stability/security task independently of any pending workflow.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.

Every session MUST compare live Git state with this checkpoint, including source/test baseline, relevant exact-head Actions, validation boundary, blockers and the precise first action. A relevant exact-head Action changing from PENDING to PASS/FAIL is checkpoint information. Update this file only when facts materially change; otherwise explicitly conclude that the checkpoint remains accurate and do not create a no-op commit. This is a required end-of-session accuracy check, not a requirement to create a documentation commit every session. The product-source baseline may predate live main when subsequent commits change only tests/docs.

