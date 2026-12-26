# Cross-session execution mandate

Continue on live main as the same autonomous developer. Recover repository state once, then implement concrete defects. Every logical slice is one atomic main commit: create all required blobs, one complete Git tree and one commit, then update main using expected_sha and force=false. Pending Actions do not block independent work. Never force-push, mutate the frozen backup, create development branches or PRs, publish partial multi-file changes, ask what to do next, or claim unobserved results.

## Current repository state

- Repository: Arlene206/padavan-4.4-2. Only `main` is authorized for development.
- Parent for the current Process lifecycle source-contract repair: `248b4969b2ba24ab0ebdc04e313aca724d3283ed`. The repair is published in THIS COMMIT; fetch live main before every later write.
- Frozen archive: `backup/pre-plugin-overhaul-2026-11-14` at `72f4f157a084f8184b9597ca5bf334b8080e5807`. Its root preservation notice was checked. Never modify, recreate, delete, rename, or develop from it.
- Legacy PR #1 is closed/unmerged; the CA bootstrap/HMAC helper changes cited in its final comment are already on main. Do not create or use PRs.
- Preserve Linux 4.4, MIPS/uClibc, GNU89 and BusyBox ash. Physical-router L4 is not verified.

## Active task

The production fix `7bfe7b6eb77a23e6980acbb097915e2ba43a320b` passes the checked `vpn_server_start_allowed` decision from PID 1 to `/usr/bin/autostart.sh` as an explicit second argv entry. The persistent `/etc/storage/started_script.sh` remains argument-free. Missing/malformed arguments deny WireGuard autostart; only the exact value `1` permits it.

The remaining current-main failure was validation-only. Process inventory run `51928368865` on exact head `248b4969b2ba24ab0ebdc04e313aca724d3283ed` failed at `scripts/check_process_lifecycle_integration.py:4582`: its detached-helper locator still searched for the old one-argument `start_detached_script(const char *script_path)` signature. The live implementation in `trunk/user/rc/src/rc.c` is two-argument and builds argv as `{ script_path, script_argument, NULL }`. The helper locator is corrected in THIS COMMIT to match the signature and assert the forwarded argument. No production C or shell source was changed by this checker repair.

## Exact-head CI state before this repair

On `248b4969b2ba24ab0ebdc04e313aca724d3283ed`, 12 of 13 push-triggered workflows completed successfully. The sole failure was Process inventory/lifecycle fail-closed regression:
- Run `51928368865`, job `160551538964`, failing step 127, “Verify shared-library and RC integration boundaries”.
- First causal error: `IndexError: list index out of range` at the stale one-argument signature split. All preceding process lifecycle runtime regressions and source-contract assertions in that job passed.
- The other 12 exact-head runs passed, including USB storage `51928368880`, AI handoff documentation `51928369113`, PID 1 mdev `51928368999`, HTTPD `51928368920`, AliyunDrive `51928369003`, 802.1x `51928368871`, and the six listed MiniUPnP suites.
- The new repair commit's exact-head push runs must be checked before considering this validation slice complete.

## Verification boundary

- L1: live `rc.c` signature/argv forwarding was compared with the checker contract; the checker now asserts both.
- Local execution of `scripts/check_process_lifecycle_integration.py` and `scripts/check_ai_handoff_docs.py`: NOT RUN (no local checkout is available in this session). Exact-head GitHub Actions are the required L2 gate.
- Storage rollback snapshot fix `5d32cc3be2a54a32255cf4e4bae271e12b5e59b5`: XY-C1 run `51924033563` passed Build, TRX verification and artifact upload. This L3 evidence applies only to that exact production source SHA, not later production changes.
- No new L3 firmware build or L4 hardware validation is claimed.

## Exact first action for the next GPT

Fetch live `main`, then inspect every push-triggered Actions run whose `head_sha` exactly equals THIS COMMIT. Confirm the Process inventory/lifecycle regression and AI handoff documentation contract pass; diagnose the first causal failure from its job log if either fails. Also confirm all other relevant exact-head runs pass. Do not treat a green older SHA as validation of this commit.

After the exact-head gate is green, resume the roadmap's P1 RC/PID 1 startup-result propagation work, then rotate to a distinct caller-backed service lifecycle or network/router-state defect. Do not repeat the completed storage rollback or process-inventory audits without new evidence.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Before context exhaustion, compare live main, the last meaningful production-source baseline, exact-head Actions, validation boundaries, blockers and the next first action. Update this file only if those resumable facts materially change; never create a no-op commit merely to restate an unchanged handoff.
