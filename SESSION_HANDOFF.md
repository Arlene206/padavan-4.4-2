# Cross-session execution mandate

Continue development in one atomic `main` commit per logical source/test/checker slice. Before context exhaustion, leave an accurate handoff checkpoint in Git. The backup branch is archival and immutable.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`.
- Development branch: `main` only. Current source/test/checker checkpoint: `3aa74558728c5bc8ed5ee61e84e80fd19aba5460`; fetch live HEAD before every write and use exact `expected_sha`.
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

Verify exact-head Actions for the SMB fastpath status propagation in product commit `3aa74558728c5bc8ed5ee61e84e80fd19aba5460`. The WAN DHCP callback workflow and Firewall Startup workflow have passed on that SHA. Its XY-C1 host job and Process inventory job were still running at the last poll. The separate AI handoff job for the intervening documentation checkpoint `b8cbe5b9e9ab5385439fb1128fdea693d7635469` failed because this file omitted required section headings; this commit restores those headings and records the exact next validator run.

## Verification boundary

Parent SHA `ac6dd04d08c30c0ad4ee546791d39fdcd4a14565` passed Firewall Startup Stability (run `52526373202`, 33/33), AI handoff (`52526373224`), Process lifecycle (`52526373419`), Process inventory/lifecycle (`52526373170`) and NVRAM (`52526373220`). Its XY-C1 run `52526373251` completed host-only checks successfully, but firmware Build, TRX verification and artifact upload were skipped; this is not an L3 firmware-build pass.

For exact product SHA `3aa74558728c5bc8ed5ee61e84e80fd19aba5460`:
- WAN DHCP callback state stability `52527717847`: PASS.
- Firewall Startup Stability `52527717904`: PASS.
- AI handoff documentation contract `52527717919`: PASS on that exact product SHA.
- Process lifecycle inventory `52527717898`: PASS.
- XY-C1 `52527718146` and Process inventory fail-closed regression `52527717698` were IN_PROGRESS at the last poll.
- The doc-only checkpoint `b8cbe5b9e9ab5385439fb1128fdea693d7635469` AI handoff run `52527901573` FAILED because the rewritten handoff omitted the exact required headings `## Active task` and `## Verification boundary`; this commit restores both. Its successor exact-head AI handoff run must pass.

Other independent Actions were queued or in progress at that poll; inspect the exact current run list rather than assuming results. No local checkout/toolchain is available in this connector session. No physical-router L4 result is claimed.

## Exact first action for the next GPT

1. Verify the AI handoff validator for this repaired checkpoint commit, then check the still-running exact-head XY-C1 and Process inventory runs for product SHA `3aa74558728c5bc8ed5ee61e84e80fd19aba5460`.
2. If any exact-head run fails, inspect its first failed step/log and repair only the proven regression. PENDING does not block independent work.
3. After the host gates pass, continue to the next independent checked service-start caller. Do not repeat the completed startup recovery, branch audit, listener errno fix or bounded service-stop audit absent new evidence. Do not claim full firmware/TRX or hardware validation unless those steps actually pass.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.

At each session end inspect live `main`, exact-head Actions, blockers and the first actionable next step. Update this file only when one of those facts materially changes. Do not create a no-op documentation commit for an unchanged checkpoint.

## Required execution rules

- One logical source/test/checker slice, one atomic main commit: blobs → one tree → one commit → non-forced compare-and-swap.
- Modify source, test, commit and inspect Actions for the exact SHA. PENDING does not block independent work.
- Never force-push or write the frozen backup branch. Fetch the latest main SHA before every write.
- Do not claim tests, commits, Actions, firmware builds or hardware checks that were not performed.
