# Current session handoff — 2026-12-03

## Repository and branch safety

- Repository: `Arlene206/padavan-4.4-2`; active branch: `main`.
- Main before the current SQM startup-failure slice: `0d17e1499bc8e27af690c692a15c16aa1c18c5ec`.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`. It is immutable and must never be updated.
- Work only on `main`. For every logical slice, write all blobs, create one complete Git tree and one commit with the observed parent, then update `main` with `force:false` and `expected_sha`. Never force-push, create a working branch, or open a PR.

## Completed SQM rollback slice

- Added read-only SQM state inspection (RUNNING/ABSENT/UNKNOWN), idempotent inactive stop, first-error-preserving stop-all, firmware-update pre-teardown snapshot and selective rollback through the normal checked `start_sqm()`/NVRAM gate, plus C policy and shell/source regressions.
- Main repair commit `0d17e1499bc8e27af690c692a15c16aa1c18c5ec` restored the proper SESSION_HANDOFF / Process workflow / XY-C1 workflow / SQM shell-test file mappings after a prior four-file content mix-up.
- On that exact SHA, Process lifecycle and fail-closed regression #47077504157 PASS, AI handoff contract #47077504117 PASS, Workflow File Size Guard #47077504388 PASS, and Process inventory #47077504136 PASS. The Process run included the SQM state shell regression, C snapshot/rollback regression and firmware notification source checks.
- XY-C1 Firmware Validation #47077504106 was still IN_PROGRESS at last inspection: host-side checks had passed and target Build `XY-C1` had started; TRX verification and artifact upload had not yet run. Do not claim L3 until Build, TRX verification and artifact upload succeed on the same production-source SHA.

## Active source fix

- The SQM `start-sqm` launcher had a concrete fail-open bug: it used `sqm_start && write_state_file ... && sqm_log ...` but then unconditionally exited 0. Thus a qdisc/shaper failure or state-file publication failure could look like a successful service start even though the state marker was absent/partial.
- The current slice changes `start-sqm` to preserve the original failure code, call the shaper cleanup hook after failed setup/publication, remove a partial state marker, and report success only after both startup and state publication succeed.
- New regression `trunk/user/sqm-qos/tests/start_status.sh` covers shaper failure, partial state-file write failure, cleanup-error status preservation, and successful startup. Process workflow path filters, execution step, and the firmware notification source checker are updated with it.
- The regression logic was prototype-executed in the session container using mock SQM helpers; exact Actions on the committed repository source are authoritative. No cross-build result for this new slice is known yet.

## Shadowsocks follow-up (not started)

- Current tracked `trunk/user/shadowsocks/scripts/` does not contain `ss-tunnel.sh`, although `services.c` still calls `/usr/bin/ss-tunnel.sh` for the `ss-tunnel_enable` service and the package Makefile installs that scripts directory wholesale.
- A historical `ss-tunnel.sh` exists at commit `cc82d0ae9c0353e551e1e71623a977652b25d59a`; it used old `ss-local`/SSR symlink and legacy NVRAM settings. Do not restore that old implementation blindly. First establish whether current UI/config still exposes the feature, how current binaries are packaged, and what exact process identity/state contract is safe.
- Recursive current `trunk/user` tree inspection found no remaining path named `ss-tunnel`/equivalent. Continue only after confirming the feature's current intended lifecycle and gates.

## Verification boundary

- L1: reviewed fetched source and repository history.
- L2: exact-head GitHub Actions are the required evidence for shell/C/source contracts.
- L3: XY-C1 target Build + TRX verification + artifact upload on the same source SHA. Pending/unrun steps are not PASS.
- L4: physical router flash/boot and hardware validation are NOT VERIFIED. No physical router was available.

## Exact first action for the next GPT

1. Fetch live `main` and frozen backup refs; inspect exact push Actions for the current source commit. Confirm the new SQM startup rollback regression, firmware notification source contract, Process inventory, docs and file-size checks.
2. Inspect XY-C1's exact run and job logs. Confirm target Build, TRX verification and artifact upload all completed successfully on that same production-source SHA; otherwise fix the root cause and rerun the proper exact-SHA workflow.
3. Continue the current SQM task only if CI reveals a real failure; otherwise resume the unresolved Shadowsocks tunnel audit by checking present UI/NVRAM references, current script consumers, packaging and process identity contracts before changing code.
4. Keep commits small and atomic, update `dev_log.md` for each meaningful source/test slice, and keep this handoff factual. The frozen backup remains untouched.

## Mandatory handoff checkpoint

Before handing off, re-read live `main` and frozen backup refs, inspect Actions for the exact current commit, mark every run PASS/FAIL/PENDING separately, finish any safe source/test slice, and update this document only when its active task, first action, CI evidence or verification boundary materially changes. Never claim local tests, target firmware, TRX/artifact success, or physical-router L4 without exact evidence.
