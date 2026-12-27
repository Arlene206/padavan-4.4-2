# Cross-session execution mandate

Recover once, then execute. Before context exhaustion, finish the current safe slice and update this handoff with the source baseline, exact-SHA test evidence, and the next concrete task. Each logical task uses one atomic main commit: create all changed blobs and one complete Git tree before creating the commit, then advance `main` with a non-forced compare-and-swap using the expected SHA. Do not create development branches or PRs, and never alter the immutable backup.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect the live repository state, compare this handoff with the current main SHA and exact-head Actions, and record material changes before ending. If all checkpoint facts and the first action are already accurate, explicitly conclude the checkpoint with no file change and no no-op commit.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`.
- Base `main` for this PID1 regression-workflow header dependency repair: `88bca201dd7d605acb3214a6dacea69c70e55324` (`test(rc): align boot-init checker with SMP probe status`).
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
- Process inventory checker failure on parent `7b242c281bf50513dd9e08f2fec09950191b0508`: run #52158862263 reached `scripts/check_dev_init_boot.py:822` and failed because the checker expected three `smp_affinity_record_status()` calls. The checked RPS/XPS interface-probe fix correctly adds two more first-error aggregation points (five total); this commit aligns the integration checker and ensures checker changes trigger a full XY-C1 build. Parent `7b242c2` Process lifecycle inventory #52158862276 PASSed; SMP affinity #52158862233 and AI docs #52158862310 also PASSed. On exact SHA `88bca201dd7d605acb3214a6dacea69c70e55324`, the corresponding boot-init checker assertions are fixed; Process inventory #52159390051 and XY-C1 #52159389977 were IN_PROGRESS at the last poll.
- P1 SMP-affinity probe defect identified for this slice: `set_cpu_affinity()` used boolean `is_interface_exist()`, collapsing every `get_interface_flags()` failure into “absent”. RPS/XPS setup could silently skip EACCES/EPERM/socket/ioctl failures. The checked fix treats only ENODEV/ENXIO as optional absence, propagates UNKNOWN errors, adds policy/source regressions, and wires `smp.c` into XY-C1 firmware-input gating. XY-C1 config has `CONFIG_SMP=y`; `trunk/user/rc/Makefile` builds `smp.o` when CONFIG_SMP is enabled. The first exact-head host workflow #52158593263 on `8a360f3` exposed a test-only compile defect (`NULL` without `<stddef.h>`); commit `7b242c281bf50513dd9e08f2fec09950191b0508` adds that include, and its exact-head SMP regression #52158862233 subsequently PASSed (GNU89/Werror/ASan/UBSan plus the source checker).
- Caller-backed WINS boot defect: `start_wins()` in `services_ex.c` returns `-1` with the failure in `errno` and restores its final errno after transaction/lock cleanup. The `APP_SMBD || APP_NMBD` caller in `init_router()` previously passed only `-1` into `rc_first_service_start_status()`; later boot operations could overwrite errno before PID1 reported the failure. This slice captures errno immediately and uses `rc_service_start_status_with_errno()`, with a regression for errno clobber and first-failure retention.
- Exact push Actions for production-source SHA `02542541e529e9767cfddbf0cf044787ecd09e9d` (all runs report event `push`, branch `main`, and this exact `head_sha`): the RC watchdog policy regression and other completed suites passed except Process inventory #52156804363, which failed only at final integration-check step 130. Its preceding 129 steps passed, including the CPU watchdog policy regression; the final checker still asserted the pre-change `probe_error` and direct aggregation source contract. AI handoff documentation #52156804937 also failed on the missing literal heading; it is corrected on main commit `1bcec7732134cdac88cbf19c02de0e26ba0737c5`, whose eight exact-head push Actions all PASS, including documentation #52157127283. USB storage hotplug #52156804952 subsequently PASSed. XY-C1 Firmware Validation #52156804226 and Wireless DBDC production cross-build #52156804966 subsequently both PASSed on their exact older source SHA `02542541e529e9767cfddbf0cf044787ecd09e9d`; these results do not validate later descendants.

- WINS checker failure on parent `3697b6d203a538f0af372bf5e45712dcaa108c21`: XY-C1 #52158167603 failed at `scripts/check_rc_boot_module_loads.py:114` on the obsolete direct aggregate expectation. Commit `e04df01f5ae274eb955a7238bf0f8ee7b0b5ca73` repaired that contract and added the checker to the full-XY firmware gate; exact-head XY-C1 #52159092873 was still IN_PROGRESS at this checkpoint.

- PID1 mdev security workflow failure on `88bca201dd7d605acb3214a6dacea69c70e55324`: run #52159390056 compiled several tests successfully, then `service_start_status.c` failed because `optional_daemon_policy.h` includes `process_inventory.h` from `trunk/user/shared/src`, which was absent from that compile step's include flags. This commit adds the shared include directory and tracks the header in both push/PR path filters. WINS checker repair's exact XY-C1 run #52159092873 failed earlier during toolchain setup because raw.githubusercontent.com returned repeated HTTP 503 while downloading `sys/queue.h`; it did not reach the boot checker. On `88bca201`, AI handoff docs #52159390022 PASSed.

## Verification boundary

- Only Actions with `head_sha` exactly matching the commit under test count as evidence.
- Do not treat queued, pending, cancelled or superseded workflows as PASS.
- No local compiler/test, MIPS firmware build, TRX verification, artifact upload or physical router validation is claimed.
- Physical router L4 remains NOT VERIFIED.

## Exact first action for the next GPT

1. Fetch live main and inspect exact-head Actions for this PID1 regression-workflow include-path fix. Require `init-mdev-security.yml` to compile and run `service_start_status.c`; also inspect Process inventory #52159390051 and XY-C1 #52159389977 on parent 88b for their exact outcomes.
2. The prior WINS checker repair commit e04df01 XY-C1 run #52159092873 failed during external toolchain setup after repeated HTTP 503 from raw.githubusercontent.com while downloading sys/queue.h; it never reached the checker. Verify the newer exact-head XY-C1 run for a complete MIPS build, TRX and artifact upload rather than inferring success.
3. The 88b boot-init checker repair aligns both duplicated source-contract blocks with five SMP status aggregates and places the checker in the XY-C1 build gate. Do not redo that analysis unless its exact-head CI reveals a distinct failure.
4. Continue the next distinct P1 RC/PID 1 startup-result path; trace callee return ABI, errno, cleanup and retry before modifying callers. Avoid repeating completed monitor/script, firewall, AdGuard, CPU-watchdog, WINS and SMP probe fixes.
5. Continue source/test → one complete Git tree/commit → exact-SHA push Actions, with expected-SHA non-forced updates only.

## Prior completed verification

- `4e57daaaed334794e46d0f018e68c7c81da87bfe`: storage-daemon lock errno regression PASS.
- `314dd7d646c6ce90fed08bf7b821bdb8c38875fb`: earlier AI handoff documentation contract PASS.
- `5ac71981e4ac616052ff455f113ebf9aafb078a`: XY-C1 Build, TRX verification and artifact upload PASS on an older source baseline only; not current verification.
- Immutable backup `72f4f157a084f8184b9597ca5bf334b8080e5807` remains unchanged.
