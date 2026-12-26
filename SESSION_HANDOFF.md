# Cross-session execution mandate

Continue on live `main` as the same autonomous developer. Recover the repository state once, then implement concrete defects. Every logical source/test/workflow slice must be published as one atomic main commit: create all required blobs, one complete Git tree and one commit, then update main using `expected_sha` and `force=false`. Pending Actions do not block independent work. Do not force-push, create development branches or PRs, publish partial multi-file changes, ask the user what to do next, or claim unobserved results.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; only `main` is authorized for development.
- This checkpoint's parent main SHA: `4759ce12582630b6e58e58c9bff7f4d30dd58f98`; re-fetch live main on takeover.
- Immutable archive: `backup/pre-plugin-overhaul-2026-11-14`, last confirmed SHA `72f4f157a084f8184b9597ca5bf334b8080e5807`. Never modify, recreate, delete, rename or develop from it.
- Legacy PR #1 is closed/unmerged; its CA trust-store bootstrap work is already on main. Do not create or use PRs.
- Preserve Linux 4.4, MIPS/uClibc, GNU89 and BusyBox ash compatibility. No local firmware build or physical-router test is claimed.

## Active task

The production commit `5d32cc3be2a54a32255cf4e4bae271e12b5e59b5` fixes the firmware storage snapshot race. `flash_firmware()` used to read `read_disk_data_checked(&snapshot)` before the eject routine acquired the shared `storage` operation lock used by mdev ADD/REMOVE. The new `safe_remove_all_stor_devices_with_snapshot()` captures checked inventory after lock acquisition, retains it through per-device unmount/fallback/final postcondition, and transfers ownership only after physical eject completion is verified. A later `restore_home_dir()` housekeeping failure still returns that exact snapshot for rollback; incomplete/unknown eject transfers nothing. Existing checked-status and legacy APIs are preserved as wrappers.

The first follow-up commit updated the HTTPD/storage workflow contracts and repaired the handoff format. Exact-head CI caught one over-broad workflow locator replacement: `status_eject_all` was accidentally pointed at the new implementation rather than the checked-status compatibility wrapper. This commit restores that one locator; the assertion that the wrapper delegates to the snapshot API remains in place.

### Changed in the validation-repair slice

- `.github/workflows/httpd-security.yml` — inspect snapshot-aware eject implementation and updated firmware caller.
- `.github/workflows/storage-hotplug-stability.yml` — inspect snapshot implementation, verify both compatibility wrappers, and update firmware call assertions.
- `SESSION_HANDOFF.md` — add required state/task/verification/first-action headings and the mandatory accuracy checkpoint.
- `dev_log.md` — record exact-head failures and their confirmed validation-contract causes.

## Verification boundary

Exact-head push Actions for `5d32cc3be2a54a32255cf4e4bae271e12b5e59b5`:

- Original HTTPD run `51924033770`: FAIL because its inline source contract still located the checked-status wrapper as the implementation. The corrected HTTPD workflow on validation SHA `4759ce1`, run `51924376866`, PASS.
- Original AI handoff run `51924033788`: FAIL because the handoff lacked mandatory checkpoint wording/headings. The corrected handoff workflow on `4759ce1`, run `51924376765`, PASS.
- USB storage run `51924376853` on exact validation SHA `4759ce12582630b6e58e58c9bff7f4d30dd58f98`: FAIL at `Verify whole storage caller graph, operation locks and failure propagation`, Python heredoc line 200. Cause: `status_eject_all` was mistakenly changed to locate the snapshot implementation, so it could not prove the compatibility wrapper delegates to the snapshot API. This commit restores the correct status-wrapper locator without weakening the wrapper assertion. All earlier storage workflow steps completed successfully.
- Process lifecycle run `51924033769` on production SHA `5d32cc3`: SUCCESS, including detached-daemon rollback, Ralink 802.1X child-readiness, wireless-authenticator rollback policy and PID 1 fatal-gate checks.
- XY-C1 firmware validation run `51924033563` on production SHA `5d32cc3`: IN PROGRESS at last poll (Build step in progress; TRX and artifact steps pending). This is the production-source build/TRX result to track.
- Remaining validation-only push runs on `4759ce1`: 11 of 12 completed SUCCESS; the sole failure is the storage contract above. The workflow/handoff follow-up does not change production files.

The new workflow/handoff commit does not modify production source. Until the `5d32cc3` XY-C1 Build, TRX verification and artifact upload finish successfully, current production-source L3 remains NOT VERIFIED. Router hardware L4 is NOT VERIFIED. Do not treat older `b67a0f6` or `b446b06` test results as evidence for this production fix.

## Exact first action for the next GPT

Fetch live `main` and push-triggered Actions for its exact SHA. Check the storage-hotplug workflow first; confirm that `eject_all` locates the snapshot implementation while `status_eject_all` locates the checked-status wrapper and verifies its delegation. Then record HTTPD/AI results and track production XY-C1 run `51924033563` on `5d32cc3`. Do not wait idly on pending runs.

After the storage contract passes, continue the P1 service lifecycle/rollback queue with a distinct caller-backed defect. The PID 1 boot-result and `stop_services()` / `stop_services_lan_wan()` firmware/shutdown reviews are already covered; the detached-daemon cleanup-status invariant and the 802.1X rollback/ready gate were also checked on production SHA `5d32cc3`. Do not repeat these closed slices without new evidence.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect the live repository state before ending: verify current main and frozen backup refs, current active task, exact-head Actions status, the source SHA covered by each test, and the exact first action for the next GPT. Update the handoff only when a fact or next action materially changes; if it remains accurate, leave it untouched. Before context exhaustion, record truthful commit/test/CI evidence and any real blocker. Do not create a no-op commit merely to restate an unchanged handoff.
