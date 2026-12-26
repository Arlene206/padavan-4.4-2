# Cross-session execution mandate

Continue on live `main` as the same autonomous developer. Recover the repository state once, then implement concrete defects. Every logical source/test/workflow slice must be published as one atomic main commit: create all required blobs, one complete Git tree and one commit, then update main using `expected_sha` and `force=false`. Pending Actions do not block independent work. Do not force-push, create development branches or PRs, publish partial multi-file changes, ask the user what to do next, or claim unobserved results.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; only `main` is authorized for development.
- This checkpoint's parent main SHA: `5d32cc3be2a54a32255cf4e4bae271e12b5e59b5`; re-fetch live main on takeover.
- Immutable archive: `backup/pre-plugin-overhaul-2026-11-14`, last confirmed SHA `72f4f157a084f8184b9597ca5bf334b8080e5807`. Never modify, recreate, delete, rename or develop from it.
- Legacy PR #1 is closed/unmerged; its CA trust-store bootstrap work is already on main. Do not create or use PRs.
- Preserve Linux 4.4, MIPS/uClibc, GNU89 and BusyBox ash compatibility. No local firmware build or physical-router test is claimed.

## Active task

The production commit `5d32cc3be2a54a32255cf4e4bae271e12b5e59b5` fixes the firmware storage snapshot race. `flash_firmware()` used to read `read_disk_data_checked(&snapshot)` before the eject routine acquired the shared `storage` operation lock used by mdev ADD/REMOVE. The new `safe_remove_all_stor_devices_with_snapshot()` captures checked inventory after lock acquisition, retains it through per-device unmount/fallback/final postcondition, and transfers ownership only after physical eject completion is verified. A later `restore_home_dir()` housekeeping failure still returns that exact snapshot for rollback; incomplete/unknown eject transfers nothing. Existing checked-status and legacy APIs are preserved as wrappers.

The current follow-up commit updates the inline workflow contracts to verify this new implementation without weakening storage tests, and repairs the handoff's required structure.

### Changed in the validation-repair slice

- `.github/workflows/httpd-security.yml` — inspect snapshot-aware eject implementation and updated firmware caller.
- `.github/workflows/storage-hotplug-stability.yml` — inspect snapshot implementation, verify both compatibility wrappers, and update firmware call assertions.
- `SESSION_HANDOFF.md` — add required state/task/verification/first-action headings and the mandatory accuracy checkpoint.
- `dev_log.md` — record exact-head failures and their confirmed validation-contract causes.

## Verification boundary

Exact-head push Actions for `5d32cc3be2a54a32255cf4e4bae271e12b5e59b5`:

- HTTPD run `51924033770`: FAIL at step `Verify storage safe-eject failure gates spindown`. Root cause: its inline source check still inspected `safe_remove_all_stor_devices_with_status()` as the implementation after this function became a compatibility wrapper. Update its locator to `safe_remove_all_stor_devices_with_snapshot()` and its firmware-call assertion.
- AI handoff run `51924033788`: FAIL because the handoff lacked the exact mandatory-checkpoint phrase and required section headings. This commit restores that contract.
- USB storage run `51924033764`: IN_PROGRESS when recorded.
- XY-C1 firmware validation run `51924033563`: IN_PROGRESS when recorded; this is the exact production-source build/TRX result to verify.
- Process lifecycle run `51924033769`: IN_PROGRESS when recorded.
- NVRAM transaction audit run `51924035441`: IN_PROGRESS when recorded.

The new workflow/handoff commit does not modify production source. Until the `5d32cc3` XY-C1 Build, TRX verification and artifact upload finish successfully, current production-source L3 remains NOT VERIFIED. Router hardware L4 is NOT VERIFIED. Do not treat older `b67a0f6` or `b446b06` test results as evidence for this production fix.

## Exact first action for the next GPT

Fetch live `main` and push-triggered Actions for its exact SHA. Check the storage-hotplug workflow first, then HTTPD and AI handoff; inspect first causal logs for any remaining contract failures. Record actual run IDs/conclusions. Also track the original `5d32cc3` XY-C1 run `51924033563` because it builds the production source unchanged by this follow-up workflow/documentation commit. Do not wait idly on pending runs.

After this validation slice passes, continue P1 RC/PID 1 startup-result propagation from the roadmap: trace `init.c` entry points and service-start callers through `rc.c`, optional/fatal prerequisites, checked NVRAM, cleanup, retry behavior and first-error preservation. The `stop_services()` / `stop_services_lan_wan()` firmware/shutdown caller review is already complete; do not repeat it without new evidence.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect the live repository state before ending: verify current main and frozen backup refs, current active task, exact-head Actions status, the source SHA covered by each test, and the exact first action for the next GPT. Update the handoff only when a fact or next action materially changes; if it remains accurate, leave it untouched. Before context exhaustion, record truthful commit/test/CI evidence and any real blocker. Do not create a no-op commit merely to restate an unchanged handoff.
