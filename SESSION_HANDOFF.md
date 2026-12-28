# Current authoritative handoff — 2026-12-28 (PID 1 dispatch and GPIO discovery retry)

The repository startup protocol, relay records, main/backup refs, and PR #1 were recovered once in this work period. Do not repeat that startup audit. Continue from live `main`; the handoff/documentation commit itself may advance the branch.

## Repository state

- Repository: `Arlene206/padavan-4.4-2`; development remains on `main`.
- Main before this handoff checkpoint: `82e3b7bff96c0fa39f4b20dbcd4d41a38917c368`.
- Immutable backup: `backup/pre-plugin-overhaul-2026-11-14` at `72f4f157a084f8184b9597ca5bf334b8080e5807`; untouched.
- PR #1 remains closed/unmerged. Do not force-push or create side branches for this workflow.
- Use one complete Git tree and one commit for every multi-file logical task, then update `main` with `force:false` and `expected_sha`. Re-fetch and inspect if the expected SHA no longer matches.

## Work completed in this continuation

### PID 1 ownership of bridge-dependent service starts

- `68b2032b1f7d0d67cb9e6de509a2d56956030583`: changed the `run_samba` and `run_minidlna` RC aliases to enqueue PID 1 events. The short-lived command applet does not own the authoritative `br0` readiness result.
- `f8d39f45c026808db24622ab09ae19b8675669f8`: changed the `restart_networkmap` alias to enqueue `RCN_RESTART_NETWORKMAP`.
- `b262cf02e6f682debc7d8a9aa7c4dd2de100a01f`, `b725e1ad969db147616707153ae8fba9263da575`, and `06bf873387b20599c87ad0ce3de5ee8f8814cdb8`: aligned the affected Samba/networkmap workflow source assertions and whitespace normalization with the PID 1 dispatch contract.

### DHCP callback / retry durability

- `e6bf87abb9b21b97a8b2c94bbd6dba307363bfa1`: changed the short-lived `udhcpc` bound callback to queue a networkmap refresh through PID 1 instead of calling the bridge-readiness-dependent restart in the child process.
- `b60ee8d7ebf729cb8057cb9847124d320069aa32`, `59faeb46f2ddc18feab39ebe8c03e2784c869d43`, `9501b680ba8052e61d9c17574f7f266aa1fbb09c`, `f16a8ad20e921dc5f5d476abf1f925db82ea64a8`, `66439e8593a0317a97fddcb262e8dbc14713895b`, and `e26f8193ca235b1a415db79c6034050f0e6af1f1`: added durable private retry-marker handling and corrected the source/test contracts. Do not revert this marker flow without tracing its lock and PID 1 incomplete-marker interactions.

### GPIO discovery cache defect

- `5397aed3974d338fe3aeea0b0d311af45ab99cdf`: fixed `search_gpio_led()` and `search_gpio_btn()` in `trunk/user/shared/src/gpioutils.c`. A transient `opendir`, `readdir`, or `closedir` failure no longer becomes a permanently cached empty device mask. The cache is published only after a complete successful directory read; a successful empty scan remains a valid cached result.
- Added `gpio_scan_cache_policy.h`, a GNU89 host regression, a static caller/source contract checker, and `.github/workflows/gpio-scan-cache-regression.yml`.
- The first exact GPIO run on `5397aed` failed at compile time because the test used `NULL` without including `<stddef.h>`. `2383ea198fc27683ad624d1a3dc08b544073b323` fixes that test-only include. The standalone local GNU89 `-Wall -Wextra -Werror` ASan/UBSan policy test then passed.
- `82e3b7bff96c0fa39f4b20dbcd4d41a38917c368` adds the production GPIO source/header to the XY-C1 firmware workflow path filters and adds a detector regression, ensuring changes to these production inputs trigger a target cross-build.

## Exact-SHA verification boundary

- On `2383ea198fc27683ad624d1a3dc08b544073b323`:
  - GPIO sysfs/device-tree discovery retry regression #52402863262: PASS.
  - Process lifecycle inventory #52402863305: PASS.
  - NVRAM transaction boundary audit #52402863276: PASS.
- On current code/workflow head `82e3b7bff96c0fa39f4b20dbcd4d41a38917c368`:
  - Process inventory and lifecycle fail-closed regression #52403534225: PASS.
  - Workflow file-size guard #52403534260: PASS.
  - AI handoff documentation contract #52403534333: PASS (this was before the current handoff commit).
  - XY-C1 Firmware Validation #52403534149: IN_PROGRESS at last poll. All pre-build host checks were successful; `Build XY-C1` was in progress; TRX verification and artifact upload were still pending. Do not claim L3 until build, TRX verification, and artifact upload all succeed on an exact source-containing SHA.
- Wireless DBDC production cross-build #52402753653 on ancestor source SHA `5397aed3974d338fe3aeea0b0d311af45ab99cdf` was still IN_PROGRESS at last poll. It is not L3 evidence until both DBDC board build/TRX/artifact sequences finish successfully.
- Earlier WAN DHCP exact-head run #52402469659 on `e26f8193ca235b1a415db79c6034050f0e6af1f1` passed. The earlier failure on `66439e8` was a stale checker contract and was corrected by the e26 successor.
- No full local firmware build is claimed. Physical-router testing is NOT VERIFIED; L4 is not claimed.

## Active task and exact first action

1. Poll XY-C1 run #52403534149 on `82e3b7bff96c0fa39f4b20dbcd4d41a38917c368`. Confirm `Build XY-C1`, `Verify TRX output`, and artifact upload. If any fails, inspect that step's logs and fix it. Also recheck DBDC run #52402753653, but do not wait on it before independent development.
2. Continue P1 RC/PID 1 startup-result propagation with a new caller-backed slice. A candidate requiring resolution—not yet a confirmed defect—is the unchecked `init_gpio_leds_buttons()` call inside `init_router()`: locate its actual declaration/definition and establish whether it is result-bearing or intentionally optional before changing anything. Do not infer a return contract from the call alone.
3. For any confirmed defect, modify source, add a focused C/policy regression plus source contract, run the local/host test, commit atomically, and inspect Actions for the exact commit SHA. PENDING jobs do not block unrelated work.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.

Before ending this session, inspect the live repository state, compare the current `main` and immutable backup refs, and recheck exact-head Actions for any material source/test commit. Record resolved PASS/FAIL/PENDING changes that alter the verification boundary. If all checkpoint facts and the first action are already accurate, explicitly conclude the check with no file change and no commit. Do not create a no-op commit merely to change a recorded SHA.

# Cross-session execution mandate

Continue the same repository work across GPT conversations: recover once, then execute. Every logical source/test slice uses one atomic main commit, created from one complete Git tree and updated by a non-forced compare-and-swap. Before context exhaustion, finish the safe current slice, record the exact commit SHA, test evidence, CI state and the next concrete task in this handoff. Do not ask the user what to do next.

## Continuity constraints

- Do not repeat the startup protocol/branch audit completed at the beginning of this work period.
- Keep backup branch `72f4f157a084f8184b9597ca5bf334b8080e5807` untouched.
- Preserve first-error semantics, tri-state UNKNOWN handling, bounded waits, process identity validation, fail-closed cleanup, and firmware/kernel compatibility.
- Keep `dev_log.md` chronological and rotate only when the repository protocol's entry threshold is reached.
