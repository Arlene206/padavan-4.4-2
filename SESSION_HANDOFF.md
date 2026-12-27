# Cross-session execution mandate

Recover once, then execute. Before context exhaustion, finish the current safe slice and update this handoff with the source baseline, exact-SHA test evidence, and the next concrete task. Each logical task uses one atomic main commit: create all changed blobs and one complete Git tree before creating the commit, then advance `main` with a non-forced compare-and-swap using the expected SHA. Do not create development branches or PRs, and never alter the immutable backup.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect the live repository state, compare this handoff with the current main SHA and exact-head Actions, and record material changes before ending. If all checkpoint facts and the first action are already accurate, explicitly conclude the checkpoint with no file change and no no-op commit.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`.
- Parent for the current syntax-only checker repair: `01411f155278d3767023cb68e7ed6947c45026ac`.
- Immutable backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; read-only and unchanged.
- PR #1 remains closed/unmerged.
- Work uses GitHub Git object APIs; no complete local checkout is available.

## Active task and recent exact-SHA evidence

- `450d0ddb03ef70aff64cc301bda33d2a581b3f8f` preserves captured errno from PID 1's required `detect_link` and `detect_internet` boot-monitor launches.
- `a4d5f93c7bcf16676c891d14310fe316e240cf77` preserves captured errno from PID 1's optional `/etc/storage/started_script.sh` and `/usr/bin/autostart.sh` launches.
- `cac04cd104df081a4c4c1b077651e6b8922c0d86` updates the XY-C1 boot-module checker for errno-aware monitor aggregation.
- `5ece246666b2be4ba835c4786771fa034b5c04da` and `01411f155278d3767023cb68e7ed6947c45026ac` align AliyunDrive, AdGuardHome and Shadowsocks checker contracts with the existing centralized firewall listener containment design: stop functions are registered in `services_protected_listener_boot_stop_functions[]`; `services_prepare_boot_listener_policy()` performs central checked cleanup; and `init_router()` returns fatal before `start_services_once()` when containment cannot be confirmed. Per-service boot branches remain firewall-gated and use errno-aware startup aggregation. Do not reintroduce duplicate stop calls inside individual startup branches.
- Exact `01411f155278d3767023cb68e7ed6947c45026ac` Actions: Shadowsocks proxy process lifecycle #52155736130 PASS; HTTPD Authentication/Security #52155736138 PASS; AdGuardHome config security #52155736055 FAIL only because `scripts/check_adguardhome_config.py` has a duplicated incomplete `require(... and` line, producing Python `SyntaxError: '(' was never closed` at line 549. The preceding AdGuardHome lifecycle, redirect, argv, PID and startup shell regressions all passed. This commit removes only that orphan line.
- No product C is changed by the syntax repair. Parent Action results do not transfer to the resulting commit; check every new exact-head run.

## Verification boundary

- Treat only Actions whose `head_sha` equals the commit under test as evidence for that commit.
- Do not describe pending, queued, cancelled or superseded Actions as PASS.
- No local Python compile, C compile, MIPS firmware build, TRX verification, artifact upload or physical router validation is claimed here.
- Physical router L4 remains NOT VERIFIED.

## Exact first action for the next GPT

1. Fetch live `main` and all push Actions for the syntax-repair commit. Require the exact-head AdGuardHome config security, Shadowsocks, Firewall Startup Stability, AliyunDrive WebDAV and AI handoff documentation checks to pass; inspect any failed job log.
2. If AdGuardHome still fails, inspect its precise log and fix only the demonstrated checker issue; do not change product C to satisfy a stale source assertion.
3. Continue the P1 PID 1/service-start audit at `start_services_once()`'s `rc_first_service_start_status(start_status, start_watchdog_cpu())` call. First locate the actual `start_watchdog_cpu()` definition and establish its return/errno contract; prior searches in likely `trunk/user/rc/src/*.c` files did not locate it. Do not change the aggregator without proof of lost errno.
4. Continue source/test → one complete Git tree/commit → exact-SHA Actions. Use non-forced expected-SHA updates only; no branches, PRs or force push.

## Prior completed verification

- `4e57daaaed334794e46d0f018e68c7c81da87bfe`: storage-daemon lock errno regression PASS.
- `314dd7d646c6ce90fed08bf7b821bdb8c38875fb`: earlier AI handoff documentation contract PASS.
- `5ac71981e4ac616052ff455f113ebf9aafb078a`: XY-C1 Build, TRX verification and artifact upload PASS on an older source baseline only; not current verification.
- Immutable backup `72f4f157a084f8184b9597ca5bf334b8080e5807` remains unchanged.
