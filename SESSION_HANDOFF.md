# Current authoritative handoff — 2026-12-28 (safe-remove PID 1 retry checker alignment)

Startup protocol, relay records, initial main/backup comparison, and PR #1 check were completed earlier in this work period. Do not repeat that recovery audit. Continue from live `main`; the current checker repair is based on `fb87c658d6d1f9428874d7bc7ca35f2debc0f670`.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; development remains main-only.
- Current production source checkpoint: `a507e2415806e0e8ce651b4285b7622df127ca9b` (`fix(storage): defer applet eject restarts to PID 1`). The commits since it are regression-workflow/checker/documentation only.
- Latest storage source behavior: external RC applets defer failed-stop rollback and successful targeted-eject restarts to PID 1. The checked retry queue is invoked after releasing the storage operation lock; queue failure fails an otherwise-successful safe removal while preserving first errno.
- Wireless source checkpoint: `878a57ef6cb0df5fed9565fe3a24e03bcdf86047`.
- GPIO discovery firmware path coverage is complete in `56aa3f90c0807a0347f04c2ce4f4df8f24e935ad`.
- Immutable backup: `backup/pre-plugin-overhaul-2026-11-14` at `72f4f157a084f8184b9597ca5bf334b8080e5807`; untouched/read-only.
- PR #1 remains closed/unmerged. Keep work on main; no new branch/PR and no force-push.
- Build multi-file logical changes with one complete Git tree + one commit, and advance main with `force:false` + `expected_sha`.

## Active task: close the storage hotplug regression

Production fix source SHA is `a507e2415806e0e8ce651b4285b7622df127ca9b`.

1. The first exact-source storage run `#52407976565` on `a507` failed at final inline caller-graph assertion because it expected the obsolete direct `ret = restart_dms(0);` alias. Current RC applet dispatch correctly uses `ret = notify_rc_status(RCN_RESTART_DMS);`; PID 1 notification handling invokes `restart_dms(0)`.
2. Commit `fb87c658d6d1f9428874d7bc7ca35f2debc0f670` changed the inline workflow assertion to match the actual PID 1 notification branch and updated `dev_log.md`.
3. Exact storage rerun `#52408700079` on `fb87` passed that corrected DMS assertion and preceding checks, then failed in `scripts/check_storage_safe_remove.py:3565`: another duplicate checker block still required direct `notify_rc_status("on_hotplug_mass_storage")` from the applet.
4. This current checker repair changes that block to assert `storage_queue_rollback_start_retry("safe removal", &saved_errno)` after lock release, no applet-local alarm/NVRAM retry, and the helper's actual failure log. The earlier reusable checker section already verifies the helper delegates to `rc_notify_schedule_deferred_hotplug_retry("on_hotplug_mass_storage")` and preserves the first errno.
5. Exact checker-repair run #52409385642 on ccdbecadb63862f5ff91f546cc5721fb9704d0d5 is IN_PROGRESS at the Transmission/Aria launcher syntax step (last poll). Do not mark storage PASS until all steps complete.
6. AI handoff docs #52409385679 on ccdbecadb63862f5ff91f546cc5721fb9704d0d5 FAILED because this handoff omitted the exact mandatory-checkpoint declaration sentence. Restore that sentence in this handoff; the docs-only correction triggers an exact-head rerun.

## Verification boundary

- Production source SHA `a507e2415806e0e8ce651b4285b7622df127ca9b`: XY-C1 Firmware Validation `#52407976198` completed SUCCESS, including Build XY-C1, TRX verification, and artifact upload. Non-expired artifact `18097472398`, 13,061,474 bytes.
- The same production source SHA `a507e2415806e0e8ce651b4285b7622df127ca9b`: Wireless DBDC `#52407976212` completed SUCCESS for both JCG-Q10Pro / BOARD_MT7915_DBDC and JCG-836PRO / BOARD_MT7615_DBDC. Non-expired artifacts: `18098410427` (18,521,102 bytes) and `18098146815` (21,650,088 bytes). Build/TRX/artifact steps completed for both boards.
- Exact storage checker run `#52409731619` on `b8b834e7f467f42692832cb38a430459439d5c73` reached the final inline caller-graph check (64 of 66 steps successful) and failed at stdin line 901 on the stale `ret = restart_dms(0);` assertion. Commit `fb87c658d6d1f9428874d7bc7ca35f2debc0f670` had already corrected this contract to verify the PID 1 `RCN_RESTART_DMS` handler; a later documentation tree reconstruction inadvertently restored the old `.github` subtree. This commit restores the exact corrected workflow blob from fb87. This was a checker regression, not a product-source failure.
- Storage retry-helper checker repair `ccdbecadb63862f5ff91f546cc5721fb9704d0d5` remains in place: it verifies `storage_queue_rollback_start_retry("safe removal", &saved_errno)` after releasing the lock and the helper's real PID 1 failure diagnostic. Exact corrected storage rerun after restoring the DMS contract is pending.
- AI handoff docs `#52410106586` on `109d9bfc043e380c61b34dd05d596c68102469bd` failed because the handoff lacked this exact required heading `## Verification boundary`; this update restores it. The mandatory checkpoint sentence and exact `one atomic main commit` rule are also present.
- Prior L3 source evidence remains: GPIO SHA `82e3b7b` / run `#52403534149`, storage rollback SHA `4f357395` / run `#52405355488`, and wireless SHA `878a57ef` / run `#52405607209`; each completed Build XY-C1, TRX validation and artifact upload. Prior DBDC two-board runs `#52405355618` and `#52405607190` passed on the latter two source SHAs.
- No local full-firmware build is claimed. Physical-router L4 remains NOT VERIFIED.

## Work completed and continuity

### GPIO scan recovery
- `5397aed3974d338fe3aeea0b0d311af45ab99cdf` prevents incomplete sysfs scans from being cached as empty results.
- `2383ea198fc27683ad624d1a3dc08b544073b323` fixes a missing `<stddef.h>` in the GNU89 regression.
- `82e3b7bff96c0fa39f4b20dbcd4d41a38917c368` and `56aa3f90c0807a0347f04c2ce4f4df8f24e935ad` finish XY-C1 GPIO path filtering and detector coverage.

### Storage and PID 1 bridge ownership
- `4f357395602805db7bd6507e34a4c16494846c57` moves failed-stop rollback starts to PID 1.
- `a507e2415806e0e8ce651b4285b7622df127ca9b` also defers successful targeted-eject restarts from external applets and propagates retry-queue failure.
- `ddeb09fb9a1230fc57787b2ee13ff619db966544` removes a formatting-sensitive physical-eject assertion.
- `fb87c658d6d1f9428874d7bc7ca35f2debc0f670` corrects the DMS notification-dispatch assertion.

### Wireless and other PID 1 work
- Wireless error-status propagation source: `878a57ef6cb0df5fed9565fe3a24e03bcdf86047`, with contract followups `1cef05fb604d8fa1c8af6e25a53e2b2effdc8602` and `728d979ef0d2e5ebca2905f1d469111e4da4bd47`.
- Samba/MiniDLNA/networkmap bridge-dependent dispatch was moved to PID 1 in `68b2032b1f7d0d67cb9e6de509a2d56956030583`, `f8d39f45c026808db24622ab09ae19b8675669f8`, and followups.
- DHCP-bound networkmap refresh has a durable PID 1 retry marker, from `e6bf87abb9b21b97a8b2c94bbd6dba307363bfa1` through `e26f8193ca235b1a415db79c6034050f0e6af1f1`.

## Exact first action for the next GPT

1. Fetch live main and inspect the new exact-head USB storage hotplug run triggered by this checker commit. If it fails, read the failed assertion/log and repair only the demonstrated stale contract or real code defect.
2. Check XY-C1 `#52407976198` and DBDC `#52407976212` on unchanged product source SHA `a507e2415806e0e8ce651b4285b7622df127ca9b`. Claim L3 only if build, TRX and artifact stages pass.
3. Check the AI handoff docs run for this commit and update this handoff only when a verification transition changes the boundary.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.

Before ending a session, inspect live repository state and exact-head Actions relevant to changed source/test commits. Record verified PASS/FAIL/PENDING transitions. If checkpoint and next first action remain accurate, state explicitly that no file update or commit was needed. Never make a no-op commit.

# Cross-session execution mandate

Continue the same repository work across GPT conversations: recover once, then execute. Every logical source/test slice is one atomic main commit built from one complete Git tree, advanced through a non-forced compare-and-swap with expected_sha. Before context exhaustion, finish the safe current slice and record commit SHA, test evidence, CI state, and next concrete task. Do not ask the user what to do next.

## Continuity constraints

- Do not repeat startup-protocol recovery, branch audit, completed GPIO coverage, or resolved source reviews.
- Keep backup branch `72f4f157a084f8184b9597ca5bf334b8080e5807` untouched.
- Preserve first-error semantics, tri-state UNKNOWN handling, bounded waits, process identity validation, fail-closed cleanup, and firmware/kernel compatibility.
