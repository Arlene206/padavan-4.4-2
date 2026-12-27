# Cross-session execution mandate

Recover once, then execute. Before context exhaustion, finish the current safe slice and update this handoff with the source baseline, exact-SHA test evidence, and the next concrete task. Each logical task uses one atomic main commit: create all changed blobs and one complete Git tree before creating the commit, then advance `main` with a non-forced compare-and-swap using the expected SHA. Do not create development branches or PRs, and never alter the immutable backup.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect the live repository state, compare this handoff with the current main SHA and exact-head Actions, and record material changes before ending. If all checkpoint facts and the first action are already accurate, explicitly conclude the checkpoint with no file change and no no-op commit.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`.
- Base `main` for this focused SMP regression compile repair: `8a360f3a22894313709a4fa9c1ccca2eaad010d6` (`fix(rc): preserve SMP affinity interface probe errors`).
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
- P1 SMP-affinity probe defect identified for this slice: `set_cpu_affinity()` used boolean `is_interface_exist()`, collapsing every `get_interface_flags()` failure into “absent”. RPS/XPS setup could silently skip EACCES/EPERM/socket/ioctl failures. The checked fix treats only ENODEV/ENXIO as optional absence, propagates UNKNOWN errors, adds policy/source regressions, and wires `smp.c` into XY-C1 firmware-input gating. XY-C1 config has `CONFIG_SMP=y`; `trunk/user/rc/Makefile` builds `smp.o` when CONFIG_SMP is enabled. The first exact-head host workflow #52158593263 exposed a test-only compile defect (`NULL` was used without `<stddef.h>`); this commit adds the missing standard header. The test binary had not yet run on SHA `8a360f3`.
- Caller-backed WINS boot defect: `start_wins()` in `services_ex.c` returns `-1` with the failure in `errno` and restores its final errno after transaction/lock cleanup. The `APP_SMBD || APP_NMBD` caller in `init_router()` previously passed only `-1` into `rc_first_service_start_status()`; later boot operations could overwrite errno before PID1 reported the failure. This slice captures errno immediately and uses `rc_service_start_status_with_errno()`, with a regression for errno clobber and first-failure retention.
- Exact push Actions for production-source SHA `02542541e529e9767cfddbf0cf044787ecd09e9d` (all runs report event `push`, branch `main`, and this exact `head_sha`): the RC watchdog policy regression and other completed suites passed except Process inventory #52156804363, which failed only at final integration-check step 130. Its preceding 129 steps passed, including the CPU watchdog policy regression; the final checker still asserted the pre-change `probe_error` and direct aggregation source contract. AI handoff documentation #52156804937 also failed on the missing literal heading; it is corrected on main commit `1bcec7732134cdac88cbf19c02de0e26ba0737c5`, whose eight exact-head push Actions all PASS, including documentation #52157127283. USB storage hotplug #52156804952 subsequently PASSed. XY-C1 Firmware Validation #52156804226 and Wireless DBDC production cross-build #52156804966 remained IN_PROGRESS at the last check; do not infer L3 from a pending run.

- WINS checker failure on parent `3697b6d203a538f0af372bf5e45712dcaa108c21`: XY-C1 #52158167603 failed at `scripts/check_rc_boot_module_loads.py:114`, because it still required direct `rc_first_service_start_status()` aggregation for `wins_start_status`; production `init_router()` now captures `wins_start_errno` immediately and calls `rc_service_start_status_with_errno()`. The following checker slice must update that assertion and make checker changes require a full XY-C1 build.

## Verification boundary

- Only Actions with `head_sha` exactly matching the commit under test count as evidence.
- Do not treat queued, pending, cancelled or superseded workflows as PASS.
- No local compiler/test, MIPS firmware build, TRX verification, artifact upload or physical router validation is claimed.
- Physical router L4 remains NOT VERIFIED.

## Exact first action for the next GPT

1. Fetch live `main` and inspect exact-head Actions for the SMP regression compile fix. Require SMP affinity #52158593263's replacement run to compile with GNU89/Werror and pass ASan/UBSan + its source checker. On parent `8a360f3`, the SMP workflow #52158593263 failed before execution because test line 51 used `NULL` without `<stddef.h>`; AI docs #52158593290 passed; XY-C1 #52158593226 and Process inventory #52158593182 were still running; Process lifecycle inventory #52158593266 was queued.
2. Fix the independent WINS checker mismatch before claiming XY-C1: parent `3697b6d` XY-C1 #52158167603 failed at `scripts/check_rc_boot_module_loads.py:114`, whose expected direct status aggregation is obsolete. Update it to assert immediate errno capture and `rc_service_start_status_with_errno()`, and add the checker to `FIRMWARE_VALIDATION_CHECKERS` so this checker change runs a full target build.
3. Reconcile old XY-C1 #52156804226 and Wireless DBDC #52156804966: both now PASSed on their exact older production SHA `02542541e529e9767cfddbf0cf044787ecd09e9d`; do not transfer those results to descendants.
4. After these CI repairs, continue the next distinct P1 RC/PID 1 startup-result path. Do not repeat monitor/optional-script, central firewall containment, AdGuard, CPU-watchdog, WINS aggregation or SMP probe audits.
5. Continue source/test → one complete Git tree/commit → exact-SHA push Actions. Use non-forced expected-SHA updates only; no branches, PRs or force push.

## Prior completed verification

- `4e57daaaed334794e46d0f018e68c7c81da87bfe`: storage-daemon lock errno regression PASS.
- `314dd7d646c6ce90fed08bf7b821bdb8c38875fb`: earlier AI handoff documentation contract PASS.
- `5ac71981e4ac616052ff455f113ebf9aafb078a`: XY-C1 Build, TRX verification and artifact upload PASS on an older source baseline only; not current verification.
- Immutable backup `72f4f157a084f8184b9597ca5bf334b8080e5807` remains unchanged.
