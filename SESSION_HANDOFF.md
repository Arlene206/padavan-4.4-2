# Cross-session execution mandate

Recover once, then execute. Before context exhaustion, finish the current safe slice and update this handoff with the source baseline, exact-SHA test evidence, and the next concrete task. Each logical task uses one atomic main commit: create all changed blobs and one complete Git tree before creating the commit, then advance `main` with a non-forced compare-and-swap using the expected SHA. Do not create development branches or PRs, and never alter the immutable backup.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect the live repository state, compare this handoff with the current main SHA and exact-head Actions, and record material changes before ending. If all checkpoint facts and the first action are already accurate, explicitly conclude the checkpoint with no file change and no no-op commit.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`.
- Base `main` for the current SMP-affinity slice: `3697b6d203a538f0af372bf5e45712dcaa108c21` (`fix(rc): preserve WINS startup errno in PID1`). Parent `d0294d323ea3972b42633dc7c6ace37ba752a2f7` had all 12 exact-head push Actions PASS, including Process inventory #52157548112 and AI handoff documentation #52157547963.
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
- P1 SMP-affinity probe defect identified for this slice: `set_cpu_affinity()` used boolean `is_interface_exist()`, collapsing every `get_interface_flags()` failure into “absent”. RPS/XPS setup could silently skip EACCES/EPERM/socket/ioctl failures. The checked fix treats only ENODEV/ENXIO as optional absence, propagates UNKNOWN errors, adds policy/source regressions, and wires `smp.c` into XY-C1 firmware-input gating. XY-C1 config has `CONFIG_SMP=y`; `trunk/user/rc/Makefile` builds `smp.o` when CONFIG_SMP is enabled.
- Caller-backed WINS boot defect: `start_wins()` in `services_ex.c` returns `-1` with the failure in `errno` and restores its final errno after transaction/lock cleanup. The `APP_SMBD || APP_NMBD` caller in `init_router()` previously passed only `-1` into `rc_first_service_start_status()`; later boot operations could overwrite errno before PID1 reported the failure. This slice captures errno immediately and uses `rc_service_start_status_with_errno()`, with a regression for errno clobber and first-failure retention.
- Exact push Actions for production-source SHA `02542541e529e9767cfddbf0cf044787ecd09e9d` (all runs report event `push`, branch `main`, and this exact `head_sha`): the RC watchdog policy regression and other completed suites passed except Process inventory #52156804363, which failed only at final integration-check step 130. Its preceding 129 steps passed, including the CPU watchdog policy regression; the final checker still asserted the pre-change `probe_error` and direct aggregation source contract. AI handoff documentation #52156804937 also failed on the missing literal heading; it is corrected on main commit `1bcec7732134cdac88cbf19c02de0e26ba0737c5`, whose eight exact-head push Actions all PASS, including documentation #52157127283. USB storage hotplug #52156804952 subsequently PASSed. XY-C1 Firmware Validation #52156804226 and Wireless DBDC production cross-build #52156804966 remained IN_PROGRESS at the last check; do not infer L3 from a pending run.


## Verification boundary

- Only Actions with `head_sha` exactly matching the commit under test count as evidence.
- Do not treat queued, pending, cancelled or superseded workflows as PASS.
- No local compiler/test, MIPS firmware build, TRX verification, artifact upload or physical router validation is claimed.
- Physical router L4 remains NOT VERIFIED.

## Exact first action for the next GPT

1. Fetch live `main` and inspect all exact-head push Actions for the SMP-affinity commit. Require its GNU89/Werror/ASan/UBSan host regression and source checker, Process inventory, AI handoff docs, PID1 mdev/WINS contract, and XY-C1 Build + TRX verification + artifact upload to report on the matching SHA; inspect every failure log. On parent `3697b6d`, XY-C1 #52158167603, Process inventory #52158167239 and AI docs #52158166766 were QUEUED; PID1 mdev #52158167402 was IN_PROGRESS; PID1 notification #52158166783, Samba #52158167489 and AdGuardHome #52158166807 had PASSed.
2. The WINS caller errno fix in `3697b6d203a538f0af372bf5e45712dcaa108c21` is complete; do not repeat it. Verify its exact-head PID1 mdev/Process/docs Actions and inspect any failures.
3. Continue the P1 RC/PID 1 caller-backed startup-result audit with a concrete callee/return-contract finding. Do not revisit monitor/optional-script, central firewall containment, AdGuard checker, CPU-watchdog status, WINS aggregation, or this SMP interface-probe fix.
4. Reconcile old XY-C1 #52156804226 and Wireless DBDC #52156804966 on production SHA `02542541e529e9767cfddbf0cf044787ecd09e9d` only if they complete; never transfer those results to a descendant.
5. Continue source/test → one complete Git tree/commit → exact-SHA push Actions. Use non-forced expected-SHA updates only; no branches, PRs or force push.

## Prior completed verification

- `4e57daaaed334794e46d0f018e68c7c81da87bfe`: storage-daemon lock errno regression PASS.
- `314dd7d646c6ce90fed08bf7b821bdb8c38875fb`: earlier AI handoff documentation contract PASS.
- `5ac71981e4ac616052ff455f113ebf9aafb078a`: XY-C1 Build, TRX verification and artifact upload PASS on an older source baseline only; not current verification.
- Immutable backup `72f4f157a084f8184b9597ca5bf334b8080e5807` remains unchanged.
