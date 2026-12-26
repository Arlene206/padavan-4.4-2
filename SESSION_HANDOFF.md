# Cross-session execution mandate

Continue on live main as the same autonomous developer. Recover repository state once, then implement concrete defects. Every logical slice is one atomic main commit: create all required blobs, one complete Git tree and one commit, then update main using expected_sha and force=false. Pending Actions do not block independent work. Never force-push, mutate the frozen backup, create development branches or PRs, publish partial multi-file changes, ask what to do next, or claim unobserved results.

## Current repository state

- Repository: Arlene206/padavan-4.4-2. Only main is authorized for development.
- Current main before the validation-contract follow-up: a133f2f688fd393cb6b9ceff60dd382f7442bbe4. The updated bridge wait checker is published in THIS COMMIT; fetch live main before every later write.
- Frozen archive: backup/pre-plugin-overhaul-2026-11-14 at 72f4f157a084f8184b9597ca5bf334b8080e5807. Never modify, recreate, delete, rename, or develop from it.
- Preserve Linux 4.4, MIPS/uClibc, GNU89 and BusyBox ash. Physical-router L4 is not verified.

## Production repair under validation

Commit a133f2f688fd393cb6b9ceff60dd382f7442bbe4 moved LAN bridge activation after radio settle/config restoration, guest LAN isolation and required guest-AP fail-closed rollback. The new rc_bridge_init_bridge_up_block_status_after_guest_rollback() preserves setup/wait first-error precedence and blocks br0 if rollback/verification fails. Failure leaves lan_bridge_start_allowed=0 so start_lan() cannot retry unsafe activation. C policy regression, Process source-order contract and this dedicated bridge-wait checker are being aligned with the new ordering.

## Exact-head Actions on production SHA a133f2f688fd393cb6b9ceff60dd382f7442bbe4

- There are 31 push-triggered Actions on this exact SHA.
- LAN bridge/wireless settle run 51930270705 FAIL. Its C tests all passed: GNU89 bridge init policy, EINTR-safe service wait, LAN restart stop-stage policy and AP-DHCP rollback ordering. The only observed failure was stale source assertion scripts/check_bridge_init_waits.py:97 expecting the old bridge gate and pre-radio-settle activation ordering. This commit updates those assertions and expected ordering.
- Process inventory/lifecycle run 51930270671 and inventory run 51930270631 were still in progress at last observation; their exact-head results remain to be checked.
- Other workflows were mostly queued or in progress at last poll. Re-fetch the exact-head run list; do not infer their outcomes from unrelated runs.

## Verification boundary

- L1 source review: guest isolation and rollback now precede the new bridge-up gate and br0 IFUP; start_lan() preflight remains in place. C tests passed on exact production SHA a133f2f688fd393cb6b9ceff60dd382f7442bbe4.
- This follow-up updates stale Python source assertions; local script execution remains NOT RUN (no local checkout). Exact-head Actions on this validation-only commit are still required.
- No new L3 firmware build or L4 hardware verification is claimed. Existing storage L3 evidence is scoped to an older source SHA only.

## Exact first action for the next GPT

Fetch live main, inspect all Actions whose head_sha exactly equals THIS COMMIT, and confirm the updated LAN bridge wait regression, Process inventory/lifecycle and guest Wi-Fi isolation checks pass. For failures, inspect the first causal log and repair the checker or product code in a separate atomic commit. Then resume P1 PID 1 startup-result propagation and continue to another caller-backed lifecycle/network defect. Do not repeat already green storage/process audits without new evidence.

## Mandatory handoff checkpoint

Before context exhaustion, compare live main, production source baseline, exact-head Actions, validation boundaries, blockers and next task. Update this file only if facts materially change.
