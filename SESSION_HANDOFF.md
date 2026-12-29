# Cross-session execution mandate

Continue development in one atomic `main` commit per logical source/test/checker slice. Before context exhaustion, leave an accurate handoff checkpoint in Git. The backup branch is archival and immutable.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`.
- Development branch: `main` only. Latest committed source/test baseline: `3aa74558728c5bc8ed5ee61e84e80fd19aba5460`; latest documentation checkpoint: `506b47b2769af72ba127d5dbf722434bd7e35650`. Fetch live HEAD before every write and use exact `expected_sha`.
- Frozen backup: `backup/pre-plugin-overhaul-2026-11-14`, last confirmed at `72f4f157a084f8184b9597ca5bf334b8080e5807`. Immutable: never write, rename, reset, merge, prune or delete it.
- No development branches or PRs. Create all blobs, one complete tree, one commit and update `main` non-forcibly with compare-and-swap.
- Closed PR #1 valid CA trust-store work was ported to `main` in `74b66ff960457379518d13c723c44a3515e6a228`; no PR action remains.

## Completed this session

### Runtime protected-listener revocation errno

Runtime listener stop failures now preserve positive errno-style callback statuses. Exact-head Firewall Startup Stability passed 33/33 on `ac6dd04d08c30c0ad4ee546791d39fdcd4a14565` (run `52526373202`); AI handoff `52526373224`, Process lifecycle `52526373419`, Process inventory/lifecycle `52526373170`, and NVRAM audit `52526373220` passed on that same SHA.

### Bounded service-stop return-contract audit

Verified the shared stop errno normalizer and known `kill_services()` callers in DNSMasq, MiniUPnP, Samba, FTP/DMS and grouped PID 1 teardown. The Samba fastpath write helper returns positive errno and explicitly treats ENOENT as optional-hook success; existing callers capture errors before later probes/locks. No additional service-stop defect was evidenced, so this audit is closed.

### SMB fastpath status propagation

Commit `3aa74558728c5bc8ed5ee61e84e80fd19aba5460` replaces the legacy void `config_smb_fastpath(1)` call in `restart_all_sysctl()` with `config_smb_fastpath_status(1)`, merges a failure with `rc_first_service_start_status()`, and preserves the first sysctl error. This matters because PID 1 uses the returned status to decide whether to acknowledge the restart notification; the checked helper still writes a safe disabled state but previously its selector/process/address/sysfs failure was discarded. The change includes a notification-pending policy regression and a WAN DHCP workflow source contract.

## Active task

Fix first-error loss in `run_samba()` after required daemon transitions. The function accumulated only a `daemon_failed` boolean for `nmbd` and `smbd`, then performed the second daemon transition and a post-transition `config_smb_fastpath_status(1)` call before reading global `errno` at `out:`. A first `samba_ensure_daemon()` failure could therefore be replaced by the next operation or logging; the post-fastpath failure was also not captured before diagnostics. The current change clears errno before each required operation, captures each failure immediately via `rc_first_service_start_errno()`, and preserves that earliest cause at the shared `out:` path. A GNU89 policy regression and exact-source checks cover both order and precedence.

## Verificatio## Verification boundary

- Exact product SHA `3aa74558728c5bc8ed5ee61e84e80fd19aba5460`: WAN DHCP callback stability `52527717847`, Firewall Startup Stability `52527717904`, AI handoff `52527717919`, Process lifecycle `52527717898`, and Process inventory fail-closed `52527717698` all PASS.
- XY-C1 Firmware Validation `52527718146` was still IN_PROGRESS at last poll. Its host RC service-start status regression and nested storage mount/unmount tests passed; full firmware/TRX/artifact steps were not yet confirmed.
- Exact SHA `f1ce049db1f31c3a556c59d36f13ef229206e810`: AI handoff contract `52528866545` PASS. USB storage hotplug stability `52528866381` was IN_PROGRESS at last poll after the corrected deferred-start result and lock-order assertions. The previous SHA `3aa7455...` run `52527717928` failed only at the stale direct-return assertion; production unlock-before-Optware order was verified in source.
- No local checkout/toolchain is available here. No L3 full firmware or TRX pass and no physical-router L4 test is claimed without completed exact-head steps.

 action for the next GPT

1. Verify exact-head USB storage hotplug stability and AI handoff Actions for the checker-correction commit. Inspect the next first failing assertion, if any; do not change production code unless a source defect is demonstrated.
2. Poll XY-C1 run `52527718146` for product SHA `3aa74558728c5bc8ed5ee61e84e80fd19aba5460`; its host RC startup-status regression passed, but the firmware build/TRX outcome was pending.
3. Once the USB and XY-C1 gates are resolved, continue to the next independent checked service-start caller. Avoid repeating completed startup recovery and bounded service-stop audits. No firmware/TRX or hardware validation is claimed until the corresponding steps pass.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.

At each session end inspect live `main`, exact-head Actions, blockers and the first actionable next step. Update this file only when one of those facts materially changes. Do not create a no-op documentation commit for an unchanged checkpoint.

## Required execution rules

- One logical source/test/checker slice, one atomic main commit: blobs → one tree → one commit → non-forced compare-and-swap.
- Modify source, test, commit and inspect Actions for the exact SHA. PENDING does not block independent work.
- Never force-push or write the frozen backup branch. Fetch the latest main SHA before every write.
- Do not claim tests, commits, Actions, firmware builds or hardware checks th## Exact first action for the next GPT

1. Verify exact-head Samba share stability and USB storage hotplug stability Actions for this first-error patch. Inspect any first failure and correct the demonstrated contract/test issue.
2. Poll XY-C1 `52527718146` on product SHA `3aa74558728c5bc8ed5ee61e84e80fd19aba5460`; do not equate host-only checks with a firmware/TRX build.
3. If the new Samba and USB gates pass, continue to an independent checked service-start caller; avoid repeating completed branch/startup and service-stop audits.


