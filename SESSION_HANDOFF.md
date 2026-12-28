# Current authoritative handoff — 2026-12-28 (storage targeted-eject PID 1 ownership)

The startup protocol, relay records, initial main/backup comparison, and PR #1 check were completed earlier in this work period. Do not repeat that recovery audit. Continue from live `main`; this refresh is documentation-only and its parent is source checkpoint `a507e2415806e0e8ce651b4285b7622df127ca9b`.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; development remains main-only.
- Source checkpoint before this handoff refresh: `a507e2415806e0e8ce651b4285b7622df127ca9b` (`fix(storage): defer applet eject restarts to PID 1`).
- Latest storage production source: `a507e2415806e0e8ce651b4285b7622df127ca9b`; failed-stop rollback deferral was introduced in `4f357395602805db7bd6507e34a4c16494846c57`.
- Latest wireless production source: `878a57ef6cb0df5fed9565fe3a24e03bcdf86047`.
- GPIO discovery firmware path coverage is complete in `56aa3f90c0807a0347f04c2ce4f4df8f24e935ad`: `gpioutils.c`, `gpioutils.h`, `gpio_scan_cache_policy.h`, and `scripts/check_gpio_scan_cache.py` are covered; the policy C test remains host-only.
- Immutable backup: `backup/pre-plugin-overhaul-2026-11-14` at `72f4f157a084f8184b9597ca5bf334b8080e5807`; untouched and read-only.
- PR #1 remains closed/unmerged. Do not create branches or PRs and do not force-push.
- Each multi-file logical task uses one complete Git tree and one commit, then a non-forced `main` update with `expected_sha`.

## Active task

Verify the successful targeted-eject PID 1 deferral and its exact-head CI.

- Caller review found that short-lived `ejata`/`ejmmc` applets could call `start_stor_apps()` directly after successful targeted safe removal when other storage mounts remained. Bridge-bound services require LAN readiness owned by PID 1, so process-local readiness in a short-lived applet was not authoritative.
- `a507e2415806e0e8ce651b4285b7622df127ca9b` generalizes the process-context policy to `storage_start_apps_defer_to_pid1()`. External applets mark a PID 1 retry request instead of starting storage apps locally; PID 1 retains its synchronous path. The retry is queued after releasing the storage operation lock. Queue failure converts an otherwise-successful safe removal into failure and preserves the first errno.
- The commit extends the policy test, reusable checker, and inline storage workflow contract for successful-path deferral, post-unlock queue ordering, and queue-failure propagation.
- Exact-head Actions at last poll:
  - USB storage hotplug `#52407976565`: IN_PROGRESS; currently at Transmission/Aria launcher syntax and startup-status checks.
  - XY-C1 firmware `#52407976198`: IN_PROGRESS; setup/cache phase, build/TRX/artifact not yet confirmed.
  - Wireless DBDC `#52407976212`: IN_PROGRESS for both JCG-Q10Pro / BOARD_MT7915_DBDC and JCG-836PRO / BOARD_MT7615_DBDC.
  - NVRAM transaction boundary audit `#52407976233`: IN_PROGRESS.
  - Process inventory/lifecycle fail-closed `#52407976637`: IN_PROGRESS.
  - Storage workflow syntax `#52407976399`: PASS.
  - AI handoff docs `#52407976077`: PASS on the source checkpoint; this docs refresh triggers a new exact-head run.
- The superseded storage run `#52407601166` on `ddeb09fb9a1230fc57787b2ee13ff619db966544` was CANCELLED when `a507e2415806e0e8ce651b4285b7622df127ca9b` superseded it. Cancellation is not a failure and does not verify the new source.

Do not change the targeted-eject path again unless exact-head tests expose a concrete defect. For a failure, inspect the exact failed step/log and fix only the demonstrated issue.

## Work completed in this continuation

### GPIO discovery and firmware build-path coverage

- `5397aed3974d338fe3aeea0b0d311af45ab99cdf` fixed `search_gpio_led()` and `search_gpio_btn()`: incomplete sysfs scans no longer publish a permanent empty cache; a successful empty scan remains cacheable.
- `2383ea198fc27683ad624d1a3dc08b544073b323` fixed the missing `<stddef.h>` in the GNU89 host regression.
- `82e3b7bff96c0fa39f4b20dbcd4d41a38917c368` and `56aa3f90c0807a0347f04c2ce4f4df8f24e935ad` completed XY-C1 path filtering and detector tests for the GPIO production source, public header, policy header, and production checker.

### PID 1 storage rollback ownership

- `4f357395602805db7bd6507e34a4c16494846c57` moved failed-stop rollback starts from external RC applets to PID 1 and queues the retry after releasing the storage operation lock.
- `a507e2415806e0e8ce651b4285b7622df127ca9b` closed the successful targeted-eject path and makes retry-queue failure fail an otherwise-successful safe removal.
- `ddeb09fb9a1230fc57787b2ee13ff619db966544` made the physical hotplug inline assertion whitespace-tolerant; it changed workflow/test contract and dev log only.
- Follow-up source-contract fixes include `8ad5b91f6af9c22f0bb3afab28063789b9e970b7`, `4c277df185008a00857912f380468ca5b9e5b6dd`, `f794363f529624603f5a8568c77f7c9a34f53b4f`, and `4ece7a9090cd77f2c34243ee1f68fed161e70c91`.

### Wireless restart error propagation

- `878a57ef6cb0df5fed9565fe3a24e03bcdf86047` preserves the original wireless configuration-generator failure status before authentication/radio teardown, rather than collapsing it to `-1`.
- `1cef05fb604d8fa1c8af6e25a53e2b2effdc8602` and `728d979ef0d2e5ebca2905f1d469111e4da4bd47` aligned duplicate preflight assertions; later exact-head HTTPD and wireless regression runs passed on its descendants.

### PID 1 bridge dispatch and DHCP retry durability

- `68b2032b1f7d0d67cb9e6de509a2d56956030583`, `f8d39f45c026808db24622ab09ae19b8675669f8`, and follow-ups route Samba, MiniDLNA, and networkmap bridge-dependent operations through PID 1.
- `e6bf87abb9b21b97a8b2c94bbd6dba307363bfa1` and descendants through `e26f8193ca235b1a415db79c6034050f0e6af1f1` make DHCP-bound networkmap refresh durable through PID 1 using a separate private retry marker. Preserve the shared queue lock and marker lifecycle.

## Verification boundary

- GPIO source SHA `82e3b7bff96c0fa39f4b20dbcd4d41a38917c368`: XY-C1 Firmware Validation `#52403534149` PASS; Build XY-C1, TRX verification, and artifact upload succeeded. Artifact `18096920070`, 13,061,650 bytes.
- Storage failed-stop rollback source SHA `4f357395602805db7bd6507e34a4c16494846c57`: XY-C1 `#52405355488` PASS including build/TRX/artifact; artifact `18097335940`, 13,061,450 bytes. DBDC `#52405355618` PASS for both JCG-Q10Pro and JCG-836PRO boards.
- Wireless source SHA `878a57ef6cb0df5fed9565fe3a24e03bcdf86047`: XY-C1 `#52405607209` PASS including build/TRX/artifact; artifact `18097371672`, 13,061,856 bytes. DBDC `#52405607190` PASS for both boards.
- Source checkpoint `a507e2415806e0e8ce651b4285b7622df127ca9b`: workflow syntax `#52407976399` PASS; storage `#52407976565`, XY-C1 `#52407976198`, DBDC `#52407976212`, NVRAM audit `#52407976233`, and process lifecycle `#52407976637` were IN_PROGRESS at last poll. Check their exact run records before claiming PASS/FAIL.
- AI handoff docs `#52407976077` PASS on `a507e2415806e0e8ce651b4285b7622df127ca9b`; this handoff-only commit requires a new exact-head doc-contract run.
- `#52406829059` on `4ece7a9090cd77f2c34243ee1f68fed161e70c91` was host-only: detector passed, Build XY-C1/TRX/artifact steps were skipped. Do not treat it as L3.
- No local full-firmware build is claimed. Physical-router testing is NOT VERIFIED; L4 is not claimed.

## Exact first action for the next GPT

1. Fetch live `main` (this handoff is a documentation-only child of `a507e2415806e0e8ce651b4285b7622df127ca9b`) and poll exact runs `#52407976565`, `#52407976198`, `#52407976212`, `#52407976233`, and `#52407976637`. If any fails, inspect that run's failed step/log before changing code.
2. Check the AI handoff docs run triggered by this docs-only commit. Record only outcomes confirmed on the exact SHA.
3. After the current source verification closes, proceed to another caller-backed defect only when source or test evidence establishes one. Do not re-audit startup protocol, backup branch, or already-verified GPIO coverage.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.

Before ending a session, inspect live repository state and exact-head Actions relevant to changed source/test commits. Record PASS/FAIL/PENDING transitions that change the verification boundary. If checkpoint facts and the first action remain accurate, explicitly conclude with no file change and no commit. Never create a no-op commit just to refresh a SHA.

# Cross-session execution mandate

Continue the same repository work across GPT conversations: recover once, then execute. Every logical source/test slice uses one atomic main commit built from one complete Git tree and advanced by a non-forced compare-and-swap. Before context exhaustion, finish the safe current slice and record the exact commit SHA, test evidence, CI status, and next concrete task. Do not ask the user what to do next.

## Continuity constraints

- Do not repeat the startup protocol/branch audit completed in this work period.
- Keep backup branch `72f4f157a084f8184b9597ca5bf334b8080e5807` untouched.
- Preserve first-error semantics, tri-state UNKNOWN handling, bounded waits, process identity validation, fail-closed cleanup, and firmware/kernel compatibility.
