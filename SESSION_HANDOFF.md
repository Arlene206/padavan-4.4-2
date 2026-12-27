# Cross-session execution mandate

Recover once, then execute. Before context exhaustion, finish the current safe slice and update this handoff with the source baseline, exact-SHA test evidence, and the next concrete task. Each logical task uses one atomic main commit: create all changed blobs and one complete Git tree before creating the commit, then advance `main` with a non-forced compare-and-swap using the expected SHA. Do not create development branches or PRs, and never alter the immutable backup.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect the live repository state, compare this handoff with the current main SHA and exact-head Actions, and record material changes before ending. If all checkpoint facts and the first action are already accurate, explicitly conclude the checkpoint with no file change and no no-op commit.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`.
- Current `main`: `02542541e529e9767cfddbf0cf044787ecd09e9d` (`fix(watchdog): preserve errno on absent CPU module`).
- Immutable backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; read-only and unchanged.
- PR #1 remains closed/unmerged. Work uses GitHub Git object APIs; no complete local checkout is available.

## Active task

- `450d0ddb03ef70aff64cc301bda33d2a581b3f8f` preserves captured errno from PID 1's required `detect_link` and `detect_internet` boot-monitor launches.
- `a4d5f93c7bcf16676c891d14310fe316e240cf77` preserves captured errno from PID 1's optional `/etc/storage/started_script.sh` and `/usr/bin/autostart.sh` launches.
- `cac04cd104df081a4c4c1b077651e6b8922c0d86` updates the XY-C1 boot-module checker for errno-aware monitor aggregation.
- `5ece246666b2be4ba835c4786771fa034b5c04da` and `01411f155278d3767023cb68e7ed6947c45026ac` align AliyunDrive, AdGuardHome and Shadowsocks checker contracts with centralized pre-service firewall listener containment. Stop callbacks are registered in `services_protected_listener_boot_stop_functions[]`; `services_prepare_boot_listener_policy()` performs checked cleanup; `init_router()` aborts before `start_services_once()` if containment is not confirmed. Per-service startup branches are firewall gated and use errno-aware aggregation; do not reintroduce duplicate listener stops into individual startup branches.
- `40a185c094b4b527e906e09183397d79704d633a` repaired an AdGuardHome source-checker syntax error. Exact Actions on that SHA: AdGuardHome config security #52156047194 FAIL (the next commit corrected a bad source/compacted-string offset); AI handoff documentation #52156047212 PASS; HTTPD Authentication/Security #52156047164 PASS; MiniUPnP NFQUEUE #52156047210 PASS; select descriptor #52156047251 PASS; UDP receive framing #52156047242 PASS; M-SEARCH bounds #52156047181 PASS; options parser #52156047192 PASS; network/lease input #52156047196 PASS; 802.1x #52156047252 PASS.
- `4a0d5ccda4940428ef5c29993f595215e14fe44d` corrected the AdGuardHome offset assertion by checking the marker in the compacted string. Exact-head AdGuardHome config security #52156242532 PASS and HTTPD authentication #52156242451 PASS.
- P1 CPU-watchdog audit: `start_watchdog_cpu()` is in `trunk/user/rc/src/services.c`. It returns positive errno-style status values, so the previous `rc_first_service_start_status()` call retained numeric failure status. But the confirmed-ABSENT module postcondition returned `EIO` without synchronizing errno, unlike config/probe errors. This slice centralizes LOADED/ABSENT/UNKNOWN normalization, restores errno after diagnostics for failed postconditions, captures errno at the boot call site, and extends policy tests plus the watchdog workflow source contract.
- Exact-head Actions for `02542541e529e9767cfddbf0cf044787ecd09e9d`: watchdog signal lifecycle #52156805028 PASS; Firewall Startup Stability #52156804957 PASS; GitHub Actions Workflow File Size Guard #52156804926 PASS. AI handoff documentation #52156804937 FAILED only because this section used `## Active work and exact-SHA evidence` instead of the required `## Active task`; `scripts/check_ai_handoff_docs.py` enforces that literal heading and its run log confirms the mismatch. XY-C1 Firmware Validation #52156804226 was IN_PROGRESS at the last check; build, TRX verification and artifact upload must all pass on one production-source SHA before claiming L3.


## Verification boundary

- Only Actions with `head_sha` exactly matching the commit under test count as evidence.
- Do not treat queued, pending, cancelled or superseded workflows as PASS.
- No local compiler/test, MIPS firmware build, TRX verification, artifact upload or physical router validation is claimed.
- Physical router L4 remains NOT VERIFIED.

## Exact first action for the next GPT

1. Fetch live `main` and inspect every exact-head push Action for the CPU watchdog errno-contract commit. Require the watchdog signal/CPU policy regression, XY-C1 build/firmware validation and documentation checks to pass; inspect every failure log.
2. If watchdog/CPU Actions pass, continue the next highest-priority caller-backed startup status audit without repeating monitor/optional-script, firewall-containment or AdGuard checker work already completed.
3. Preserve this distinction: status-style functions returning positive errno codes retain their numeric failure through `rc_first_service_start_status()`; only negative `-1`-style failures require captured errno conversion. Do not "fix" working positive-status aggregation.
4. Continue source/test → one complete Git tree/commit → exact-SHA Actions. Use non-forced expected-SHA updates only; no branches, PRs or force push.

## Prior completed verification

- `4e57daaaed334794e46d0f018e68c7c81da87bfe`: storage-daemon lock errno regression PASS.
- `314dd7d646c6ce90fed08bf7b821bdb8c38875fb`: earlier AI handoff documentation contract PASS.
- `5ac71981e4ac616052ff455f113ebf9aafb078a`: XY-C1 Build, TRX verification and artifact upload PASS on an older source baseline only; not current verification.
- Immutable backup `72f4f157a084f8184b9597ca5bf334b8080e5807` remains unchanged.
