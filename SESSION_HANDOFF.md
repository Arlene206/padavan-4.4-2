# Session Handoff

# Cross-session execution mandate

This repository is one continuing development stream across GPT conversations. Resume from the live Git history and this checkpoint; do not restart completed audits or ask the user to select the next task. Use one atomic main commit per logical source/test slice. For multi-file work, create all blobs, one complete Git tree, and one commit, then update main with a non-forced expected-SHA compare-and-swap. Before context exhaustion, finish a safe slice, validate its exact commit SHA as far as Actions permit, and leave an accurate handoff.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`.
- This handoff refresh is based on source checkpoint `4c3fd6383645d5a8f77849a254e43ad103a8686d`; the resulting documentation commit is its direct child. Always fetch live `main` before the next write.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`. It is read-only; never update it.
- Startup protocol, prior handoff/relay records and branch recovery were completed once in this development stream. Do not repeat the broad startup audit.
- PR #1 remains closed/unmerged and stale. Do not advance or delete legacy `work/*` refs.
- Preserve GNU89 compatibility, MIPS/uClibc ABI, board support, boot ordering, fail-closed process identity, rollback behavior and required test coverage.

## Active task

### Completed source fix

- `b931e82dce57577f511be2d007091c2d0eaa9478` fixes `stop_vlmcsd()` and `stop_iperf3()` in `trunk/user/rc/src/services.c`. Both now capture errno immediately after `eval()`, normalize the child wait/exit status through `rc_service_eval_failure_errno()`, restore the normalized errno channel, and only then call `optional_daemon_stop_status()`.
- Before the fix, a nonzero child exit code could escape as a service status (for example 37 or 127), even though errno was normalized to EIO. This violated the errno-style service-result contract and could leak an invalid status into the shared stop aggregation.
- The same commit extends `tests/optional_daemon_policy.c`: child exit statuses 1/37/127/255 normalize to EIO; a true launcher execution error preserves ENOENT; success remains zero despite stale errno. `scripts/check_optional_app_start_status.py` checks capture → normalize → restore → postcondition ordering.
- The first checker revision in `b931e82...` expected a literal single-case call while the regression correctly used an array/loop. `4c3fd6383645d5a8f77849a254e43ad103a8686d` corrects only those checker tokens to match the real regression cases. The source/test implementation remains in `b931e82...`.
- The startup-result investigation from the previous handoff is closed without code changes: `router_runtime_nvram_reset_apply()` validates the batch before side effects, attempts all resets, and preserves the first failing operation's status and errno. Existing GNU89 tests cover first failure vs later failure and zero-errno first failure; no defect was demonstrated there.

## Verification boundary

- On source SHA `b931e82...`, 46 push workflows were observed: 40 completed successfully, four remained in progress (XY-C1 Firmware Validation #52744198145, Wireless DBDC production cross-build #52744198148, NVRAM transaction boundary audit #52744198635, USB storage hotplug stability #52744198319), and two overlapping runs were cancelled after the checker-only follow-up. No failing run was observed in that snapshot.
- On exact SHA `4c3fd6383645d5a8f77849a254e43ad103a8686d`, three workflows were observed: LLTD daemon lifecycle #52744291025 PASS; HTTPD Authentication and Security #52744291244 PASS; Process inventory and lifecycle fail-closed #52744291046 still IN_PROGRESS at the checkpoint.
- Within #52744291046, the optional-daemon regression compile/run step #86 and the SCUT/vlmcsd/iperf3/mentohust/ttyd/OpenSSH/Dropbear lifecycle status source check step #91 both completed successfully. Steps 1–119 were successful; later steps remained pending/in progress. Re-poll the exact SHA rather than treating the parent result as final.
- The earlier AI handoff workflow failures are recorded accurately: #52743696197 on `44d9256...` first exposed the missing mandatory checkpoint; #52744103060 on `2f960425...` then exposed the missing cross-session execution mandate and structured handoff headings. This handoff now includes both required checkpoint text and the full required cross-session/state/task/verification sections. The docs validator triggered by this refresh must still be checked on its exact SHA.
- No local firmware build, MIPS/uClibc runtime test or physical-router test was performed. Target runtime and physical L4 remain NOT VERIFIED.

## Exact first action for the next GPT

1. Fetch live `main` and confirm it is the documentation child of `4c3fd6383645d5a8f77849a254e43ad103a8686d`; do not assume the ref has not advanced concurrently.
2. Re-poll exact push Actions for `4c3fd6383645d5a8f77849a254e43ad103a8686d`, especially Process inventory #52744291046, and for the new handoff-refresh commit. Inspect any failing step/log before edits. Also reconcile the four in-progress `b931e82...` workflows listed above.
3. Once those checks are closed, continue with a focused caller-backed review of remaining VPN/PPP callback command-result boundaries (start with the `vpn_server.c` callback paths). Do not blindly normalize child wait statuses where the caller intentionally maps them to a sentinel or -1; trace each API boundary and add a regression only for a demonstrated leak.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Before ending a session, inspect the live repository and branch state, re-poll Actions for the latest source SHA, and reconcile any relevant PENDING-to-PASS/FAIL transitions. Confirm that the handoff's current main SHA, verification boundary, and first next task are accurate. If all checkpoint facts and the first action already remain accurate, explicitly conclude the check with no file change and no no-op commit; otherwise update this handoff and `dev_log.md` with the verified facts.

## Execution rules

- One logical source/test task per atomic commit. For multi-file work, create every blob, one complete tree, one commit, then a non-forced expected-SHA main update.
- Never manufacture PASS claims. Record exact commit SHAs, test names, Action run IDs and pending/failing status.
- A PENDING run is not a gate on independent work. Continue another safe independent task while the exact run proceeds.
- Do not create documentation-only churn unless the live state, verification boundary or next action materially changed.
- Keep `dev_log.md` below its 120-record / 384-KiB rotation guard; do not rotate archives before reaching the guard.
