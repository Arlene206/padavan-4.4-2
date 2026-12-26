# Cross-session execution mandate

Continue on live `main` as the same autonomous developer. Recover repository state once, then implement concrete defects. Each logical task is one atomic main commit: create all required blobs, one complete Git tree and one commit, then update `main` with `expected_sha` and `force=false`. Pending Actions do not block independent work. Never force-push, mutate the frozen backup, create development branches or PRs, publish partial multi-file changes, or claim unobserved results.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; authorized development branch: `main`.
- Current `main` HEAD at the previous checkpoint: `639a211686258dcda136f854ac3f604c687ef10a`; it has since advanced through docs checkpoint `4e2a1de4ce2fe1e851d608e2a7eb33d1fe554f8f`, Optware revoke-worker cleanup `3393cca549a53b28982dad4bbbbe0a55adcdd4b9`, and its syntax correction `bbcb2ce0439eee05f87eb8007a6da9c78b325f93`. The WireGuard connmark ownership fix is commit `639a211686258dcda136f854ac3f604c687ef10a`, parent `f191082e506b88de4b5911af5691c123e22ae6f3`.
- That commit updates `trunk/user/wireguard/wireguard.sh`, `trunk/user/wireguard/tests/wireguard_lifecycle.sh`, and the top validation record in `dev_log.md`.
- Frozen archive: `backup/pre-plugin-overhaul-2026-11-14` at `72f4f157a084f8184b9597ca5bf334b8080e5807`; never modify, recreate, delete, rename or develop from it.
- Other legacy `work/*` refs exist; do not use them. All code, tests, commits and validation remain on `main` only.
- PR #1 is CLOSED and unmerged with a stale head; its AliDDNS work is already represented on main.

## Active task

The custom launcher `trunk/user/wireguard/wireguard.sh` owns IPv4 policy routing and UDP packet/conntrack marks. A cross-subsystem ownership bug was found: its PREROUTING `CONNMARK --restore-mark` rule had no connmark selector, so teardown/rollback could delete a generic rule installed earlier by another routing consumer.

Commit `639a211686258dcda136f854ac3f604c687ef10a` scopes the WireGuard restore rule to the reserved tunnel fwmark in every mutation path:
- Setup `-C` and `-A` use `-m connmark --mark "$wg_packet_mark_value"`.
- Setup rollback deletes only the rule scoped to `"$wg_packet_mark_remove_mark"`.
- Teardown checks and deletes only the rule scoped to `"$wg_packet_mark_value"`.
- The lifecycle fixture seeds a pre-existing unscoped generic UDP restore rule, distinguishes it from the WireGuard-scoped rule, and asserts teardown removes only the latter.

Do not repeat this completed fix or undo the shared-rule preservation behavior. The separate `trunk/user/wg-quick/src/wg-quick.sh` launcher is not the target of this change.

## Verification boundary

All listed runs below have `head_sha=639a211686258dcda136f854ac3f604c687ef10a`:
- WireGuard lifecycle and key staging regression #51953453807 — SUCCESS.
- WireGuard private configuration staging security #51953453788 — SUCCESS.
- Process lifecycle inventory #51953453868 — SUCCESS.
- Process inventory and lifecycle fail-closed regression #51953453846 — SUCCESS.
- AI handoff documentation contract #51953453881 — SUCCESS.
- MiniUPnP SSDP M-SEARCH header bounds #51953453785, NFQUEUE SSDP packet framing #51953453845, options parser #51953453799, network/lease text input #51953453820, UDP datagram receive framing #51953453792 and select descriptor bounds #51953453798 — SUCCESS.
- 802.1x event-loop/descriptor/RADIUS safety #51953453763 — SUCCESS.
- XY-C1 Firmware Validation #51953453818 — IN_PROGRESS at the last poll. Its `Build XY-C1` step was in progress; TRX verification and artifact upload were pending. Re-fetch this run; do not infer a build result from the workflow still running.

No exact-head failure was observed in the completed runs above. No local checkout/toolchain was available, so no local shell syntax or lifecycle execution is claimed. Firmware L3 requires Build XY-C1, TRX verification and artifact upload all SUCCESS on the same exact production SHA. No firmware L3 or physical-router L4 result is claimed for `639a211686258dcda136f854ac3f604c687ef10a`.

## Current implementation checkpoint

The source fix and regression are committed together in `639a211686258dcda136f854ac3f604c687ef10a`; the ref update to `main` used `force=false` and `expected_sha=f191082e506b88de4b5911af5691c123e22ae6f3`. The exact-head WireGuard and private-key workflows passed. The new regression's ownership fixture is included in that same commit. CI, not an unrun local shell command, is the test evidence.

The recent review of PID-1/process inventory, RC notification aggregation, firewall startup gating, wireless restart status and removable Optware revocation found no additional confirmed defect to commit. The repo priority queue remains authoritative: continue distinct caller-backed P1 RC/PID-1 startup-result propagation, service lifecycle/rollback, and network/wireless/router-state consistency work.

## Exact first action for the next GPT

1. Fetch live `main` and confirm it is `639a211686258dcda136f854ac3f604c687ef10a` or a fast-forward descendant. Poll XY-C1 run #51953453818, whose head must remain `639a211686258dcda136f854ac3f604c687ef10a`. If it fails, inspect the failing job log and fix the first reproducible cause in a separate atomic source/test commit. If it passes, verify Build, TRX and artifact upload all passed on this same SHA before recording L3.
2. While that build is pending, continue an independent P1 source slice from `REFACTOR_ROADMAP.md` priority queue item 2: trace a still-unverified RC/PID-1 startup-to-service caller path and preserve first-error, checked-NVRAM and rollback status semantics. Avoid repeating completed process-inventory/PID-file audits; modify source and add a focused regression only when a distinct defect is reproduced.
3. Then continue P1 service lifecycle/rollback and WAN/wireless/router-state consistency. Keep each task atomic and inspect Actions attached to its exact SHA.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST compare live main, the source/test baseline, exact-head Actions, the validation boundary and the precise next task before ending. If these facts remain accurate, explicitly conclude the checkpoint with no file change and no commit. Update this file only when a resumable fact materially changes; never create a no-op commit solely to synchronize a SHA.

## Before context exhaustion

Finish the current safe atomic slice before handing off. Record exact commit SHA, test evidence and run IDs/head SHAs. Keep pending, failed and unverified checks explicit. Preserve the frozen backup and main-only development rule.


## Active implementation — Optware service-hook path ancestry

The next source slice hardens privileged Optware hook execution. Mount-time path checks alone did not protect later calls: `opt-revoke.sh` checked only the leaf `/opt/etc/init.d`, while `opt-umount.sh` relied on the original mount-time validation. A replaced `/opt/etc` symlink could redirect root-run stop hooks outside the mounted Optware tree.

The source commit based on `bbcb2ce0439eee05f87eb8007a6da9c78b325f93` adds `optware_lifecycle_run_services_checked()`, which validates each existing component below the real `/opt` root and checks that the final directory remains readable/searchable before invoking hooks. All four relevant callers use it:
- `trunk/user/optware/opt-mount.sh` — MTD startup.
- `trunk/user/optware/opt-start.sh` — removable startup.
- `trunk/user/optware/opt-umount.sh` — safe removal.
- `trunk/user/optware/opt-revoke.sh` — firewall-revoke teardown.

The BusyBox lifecycle regression places an executable start/stop hook behind a symlinked `etc` ancestor and asserts neither action executes it. The Storage Hotplug workflow source contract checks all callers. Exact-head Actions are pending until this source commit is pushed; no local shell or firmware result is claimed.

## Next action

Poll Storage Hotplug Stability and its BusyBox Optware lifecycle regression on the exact source commit SHA. Inspect failure logs and fix reproducible failures. On PASS, resume an independent P1 WAN/wireless/router-state caller-backed defect; do not repeat this path-ancestry fix or completed Optware/PID-file audits. Frozen backup remains `backup/pre-plugin-overhaul-2026-11-14` at `72f4f157a084f8184b9597ca5bf334b8080e5807` and must remain untouched.
