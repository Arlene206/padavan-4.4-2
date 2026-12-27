# Cross-session execution mandate

Recover once, then execute. Before context exhaustion, finish the current safe slice and update this handoff with the source baseline, exact-SHA test evidence, and the next concrete task. Each logical task uses one atomic main commit: create all changed blobs and one complete Git tree before creating the commit, then advance `main` with a non-forced compare-and-swap using the expected SHA. Do not create development branches or PRs, and never alter the immutable backup.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect the live repository state, compare this handoff with the current main SHA and exact-head Actions, and record material changes before ending. If all checkpoint facts and the first action are already accurate, explicitly conclude the checkpoint with no file change and no no-op commit.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`.
- Main parent for this handoff repair: `cac04cd104df081a4c4c1b077651e6b8922c0d86`.
- Immutable backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; read-only.
- PR #1 remains closed/unmerged. Work was performed with GitHub Git object APIs; no local checkout was used.

## Active task

- `450d0ddb03ef70aff64cc301bda33d2a581b3f8f` preserves the captured startup errno in PID 1's required `detect_link` and `detect_internet` boot-monitor result aggregation.
- `a4d5f93c7bcf16676c891d14310fe316e240cf77` preserves the captured errno from PID 1's optional `/etc/storage/started_script.sh` and `/usr/bin/autostart.sh` launchers; both call sites now capture errno immediately and use `rc_service_start_status_with_errno()`.
- For exact `a4d5f93c...`, Process inventory run #52152889223 PASS, detect_link lifecycle #52152886989 PASS, detect_internet lifecycle #52152887374 PASS, and USB storage hotplug #52152887187 PASS.
- Exact a4d5 XY-C1 run #52152887009 FAILED in `scripts/check_rc_boot_module_loads.py:102`: an obsolete checker assertion expected detect_link to use `rc_first_service_start_status()`. All preceding policy C tests passed; the failing step was the source-contract checker, so this run does not establish a target firmware Build/TRX result.
- Exact a4d5 mdev run #52152887434 also failed only at stale optional-script expectations in `check_dev_init_boot.py`. Main descendants `fe6e56de5d4b01a6a04dfb4e8a51fced95fb231e` and `d4e664a6650c81285b0a8a72f9d274718bf639ac` removed these obsolete assertions.
- Current checker correction `cac04cd104df081a4c4c1b077651e6b8922c0d86` updates `check_rc_boot_module_loads.py` to require the errno captures and errno-aware merges for both boot monitors, while retaining the simple status aggregation contract for dnsmasq and WINS.
- The handoff contract was repaired after exact AI documentation Action #52152385672 failed for missing mandatory checkpoint language; exact AI documentation Action #52153350576 on descendant `52976175435f1d599117e0f4c2310db4f794e528` PASS. The current checker-correction SHA must still pass its own Actions.
- No local compiler/test, MIPS firmware build, TRX validation, artifact upload or physical router test was performed in this connector-only session.

## Verification boundary

- Do not describe pending or cancelled Actions as PASS.
- Require exact-head Process lifecycle regression and XY-C1 Firmware Validation to pass before claiming the corresponding host/test or target build verification.
- Physical router L4 remains NOT VERIFIED.
- Do not repeat the completed `try_start_stor_apps()` hotplug retry audit or the storage-daemon lock errno audit; both were previously checked and recorded.

## Exact first action for the next GPT

1. Fetch live `main` and inspect all push Actions for the new handoff-repair commit. Require `AI handoff documentation contract` to pass; inspect its exact job log if it fails.
2. Reconcile the exact `cac04cd104df081a4c4c1b077651e6b8922c0d86` Actions, especially XY-C1 #52153706224 and AI handoff #52153706279; fetch all current run IDs because later main pushes can cancel older runs. Pending is not PASS.
3. Confirm `check_rc_boot_module_loads.py` checks the errno-aware monitor aggregation and that `check_dev_init_boot.py` no longer contains legacy expectations for the optional script callers.
4. Once those checks pass, continue a separate, caller-backed P1 PID 1/service-start result path from `REFACTOR_ROADMAP.md`; do not repeat the monitor or optional-script audits already fixed above.
5. Continue source/test → one complete Git tree/commit → exact-SHA Actions. Use non-forced expected-SHA updates only; no branches, PRs or force push.

## Prior completed verification

- `4e57daaaed334794e46d0f018e68c7c81da87bfe`: storage-daemon lock errno regression PASS.
- `314dd7d646c6ce90fed08bf7b821bdb8c38875fb`: earlier AI handoff documentation contract PASS.
- `5ac71981e4ac616052ff455f113ebf9aafb078a`: XY-C1 Build, TRX verification and artifact upload PASS (prior source state only; not evidence for current head).
- Immutable backup `72f4f157a084f8184b9597ca5bf334b8080e5807` remains unchanged.
