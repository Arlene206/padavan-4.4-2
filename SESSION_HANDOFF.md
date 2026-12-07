## Current repository state

- Repository: `Arlene206/padavan-4.4-2`. Develop on `main` only. Parent main: `e31fc31243ee16069dddafebde8fa23dca96fcb0`; the current FRP target-only publication change is not yet committed at handoff authoring time.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains at `72f4f157a084f8184b9597ca5bf334b8080e5807`; never modify or develop from it. Legacy PR #1 is closed and unmerged.
- Recent source slices on main: `ef8b517c` PID-scoped Optware stage; `c1c97939` fail-closed RWFS erase while UBI remains attached; `d8fbae27` atomic `/home/admin` publication/rollback; `752f0baa` staged-link directory-race guard; `6e0624e1` rollback-test mock repair; `d00fd1c2` original host localtime restoration across Optware lifecycle.
- `e31fc312` is a docs/CI-only successor: it repaired the Storage workflow's stale teardown assertion and rotated 100 old development-log records to part-067. Product source remains `d00fd1c2`.
- GitHub connector only. No local checkout, local shell execution, target compiler build or physical-router test has been run.

## Active task

### FRP managed-crontab target-only publication — implemented in this slice; exact-head CI pending

`frp_manage_watchdog_cron()` validated its crontab destination, built a private same-filesystem stage, then published with plain `mv -f "$frp_cron_tmp" "$frp_cron_file"`. If a directory appears at the destination after preflight, `mv` treats it as a destination container and can succeed by moving the staged cron content inside it. The function would report success while the managed watchdog line is absent at the configured crontab path.

The current slice switches the final publication to `mv -fT`. Its caller-level regression injects a directory at the destination within the final `mv` call, requires publication failure, verifies that no nested `entry` appeared, confirms the raced directory remains empty and checks private-stage cleanup. `scripts/check_frp_lifecycle.py` pins the exact source invocation and regression marker.

Files changed:
- `trunk/user/frp/frp.sh`
- `trunk/user/frp/tests/frp_crontab.sh`
- `scripts/check_frp_lifecycle.py`
- `dev_log.md`
- this handoff

Parent exact-head verification:
- AI handoff #47939448753 completed SUCCESS on `e31fc31243ee16069dddafebde8fa23dca96fcb0`.
- Storage hotplug #47939449015 completed SUCCESS on `e31fc31243ee16069dddafebde8fa23dca96fcb0`, including the repaired Optware teardown caller contract and BusyBox 1.24.2 ash startup/teardown checks.
- Process inventory/lifecycle #47938650435 completed SUCCESS on product-source SHA `d00fd1c23afac201f87169f303d71e0ad11a7bba`.
- XY-C1 firmware validation #47938650432 was still IN_PROGRESS on product-source SHA `d00fd1c23afac201f87169f303d71e0ad11a7bba`. RWFS integration checks passed; Build, TRX verification and artifact upload had not all been confirmed. L3 remains unclaimed.
- Earlier Storage check #47938650343 on `d00fd1c2` passed Optware shell syntax, host regressions and BusyBox 1.24.2 ash build/lifecycle checks, then failed in a stale broad workflow assertion expecting `rm -f "$localtime_link"`. The corrected workflow in `e31fc312` passed in #47939449015.

### Optware host localtime lifecycle preservation — implemented; L2 Actions pass; firmware L3 pending

`d00fd1c2` added process-persistent sibling backup and absence-marker helpers in `optware_lifecycle_lock.sh`. Existing regular files/symlinks move to `.optware-backup`; a previously absent path receives an exclusive `.optware-absent` marker. Setup recovers interrupted transactions and saves the host entry before publishing; failed setup restores the prior entry; teardown restores only after confirmed unmount. With no transaction state, teardown leaves unmanaged localtime entries untouched.

Regressions cover exact symlink-object restoration, prior absence, failed setup, normal teardown, unmanaged entries, restore failure and retry. The source checker pins the helper and caller ordering. Storage #47939449015 and Process #47938650435 passed their exact Optware checks. Firmware L3 remains pending XY-C1 Build/TRX/artifact on product source SHA `d00fd1c2`.

### Earlier Optware slices — do not repeat
- `ef8b517c503a475b3bbf0ec984fc93a3f7077ef5`: PID-scoped staging name.
- `c1c9793974c1fd3a7813a958d5a0b10d78b6aaaa`: fail-closed RWFS erase while UBI is attached/ambiguous.
- `d8fbae275b164683f21d368fb789102ef7cf58c9`: atomic `/home/admin` publication and rollback.
- `752f0baa714a71aee38cc23138d249450c7dd448`: `ln -sT` staging directory-race guard.
- `6e0624e17d19059f86cca2f3a462a7df1606f538`: retain mocked unmount functions in rollback regression.
- Initial d8/752 Storage failures were fixture issues caused by re-sourcing helper over the mock; the 6e fix resolved them.

## P2 review scope

The active queue is caller-backed privileged storage/configuration writes, not speculative cleanup. The FRP paired client/server config transaction already has target-only rename and rollback/raced-directory coverage; do not repeat that slice. This cron fix covers a different publisher and destination leaf. For each candidate, trace the caller from preflight through stage allocation, write, publish, rollback and cleanup. Check final-path symlink/hard-link/directory substitution, mode/owner/link count, partial writes, durability and error propagation. Add fault injection at the real caller boundary rather than only testing a helper in isolation.

The target is BusyBox ash/uClibc on XY-C1. Check applet options against the repository's configured BusyBox and existing in-tree use; host GNU behavior alone is not target evidence. Do not claim a target option works unless the firmware applet build or exact target test demonstrates it. Keep hardware evidence separate from CI.

## P2 implementation boundaries

- Private stage creation should be exclusive and bounded; predictable names require PID/attempt disambiguation and stale-name behavior that never follows an attacker-controlled object.
- Final publication should be same-filesystem and target-only when a file leaf is expected. Verify the exact destination's type, owner, mode and link count at the point of use, not only its parent.
- Rollback must preserve the last-good object if stage publication or backup restoration fails. Preserve the primary errno/status across diagnostics and cleanup; cleanup failures must remain observable.
- Tests should inject the race at the actual caller boundary and assert both the return status and the filesystem state after the cleanup trap, including leaked stage names and nested-file mispublication.
- Keep host regression, target BusyBox ash, firmware build/TRX and physical-router verification as separate evidence levels. A successful static checker cannot substitute for the caller regression.

## Verification boundary

- L1/L2: cite exact-head Actions and the exact steps that actually ran. Pending means pending.
- L3: require firmware-input detection, Build XY-C1, TRX verification and artifact upload all passing on one exact production-source SHA. A documentation/workflow-only successor does not alter product source, but record the SHA the firmware job tested.
- L4 physical router and mounted-filesystem testing: NOT VERIFIED.
- No local tests or builds were run in this connector-only session.

## Exact first action for the next GPT

1. Fetch live main and exact-head Actions attached to the new commit. Inspect FRP lifecycle steps for the `frp_crontab.sh` directory-race regression and `check_frp_lifecycle.py`; fix any real failure.
2. Poll XY-C1 #47938650432 on product source `d00fd1c2` for Build, TRX and artifact completion. Record the exact source SHA. Do not claim L3 while any required step is pending or failed.
3. Continue P2 review on distinct privileged storage/configuration writers. Do not repeat the FRP paired-config race fix or this cron-leaf fix.

## Cross-session execution mandate

Recover once, then execute. Read repository protocol, fetch live main, this handoff, roadmap and newest development-log records. Continue without re-auditing completed work. PENDING runs do not block independent tasks; a relevant FAIL must be diagnosed. Use one atomic main commit per logical slice: create all blobs, one complete tree and one parented commit, then update main using a non-forced compare-and-swap with the expected parent SHA. Never force-push, create a branch, or modify the frozen backup. Do not ask the user what to do next.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Before context exhaustion, inspect live main and exact-head Actions, distinguish product-source baseline from documentation-only successors, and verify this handoff still names the right first action and CI state. If all checkpoint facts and the first action are already accurate, explicitly conclude the check with no file change and no commit. If the current handoff remains accurate, leave it untouched. Update it only when a relevant Action changes from PENDING to PASS/FAIL or the blocker/first action materially changes.
