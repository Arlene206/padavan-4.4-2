# Cross-session execution mandate

Continue as the same autonomous maintainer on live `main`. Recover repository state once per conversation, then implement concrete defects. Each logical task is one atomic main commit: create all blobs, one complete Git tree and one commit, then update `main` with `force=false` and `expected_sha`. Never force-push, create development branches or PRs, publish partial multi-file changes, modify the frozen backup, or claim unobserved results.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; development ref: `main` only.
- Frozen archive: `backup/pre-plugin-overhaul-2026-11-14` at `72f4f157a084f8184b9597ca5bf334b8080e5807`. Never modify, recreate, rename, delete or develop from it.
- Legacy `work/*` refs are not workspaces. Closed PR #1 remains closed/unmerged; its valid AliDDNS work is already on main.
- Re-fetch live main immediately before each commit/ref update. Pending Actions do not block independent work.
- Work loop: source/test change, focused regression, atomic commit, inspect Actions attached to exact SHA, diagnose genuine failures. Keep L3 (target firmware build, TRX verification and artifact) separate from L4 (physical router).

## Active task

The safety change prevents a root-run service hook under mounted `/opt/etc/init.d` from following a leaf symlink to a host file outside `/opt`. In-tree package symlinks remain allowed. The helper resolves the full target using `readlink -f -n`, checks the canonical path is beneath the mounted root, then executes the resolved file. Start, stop and rollback share this root-aware path. Relevant files:
- `trunk/user/scripts/files/sbin/optware_lifecycle_lock.sh`
- `trunk/user/scripts/tests/optware_lifecycle_startup.sh`
- `scripts/check_optware_lifecycle_lock.py`
- callers `trunk/user/optware/opt-mount.sh`, `opt-start.sh`, `opt-umount.sh`, `opt-revoke.sh`

History and exact defects found:
- `91a95fedef18601f0785d6d48154a62622b60d5e`: initial resolver insertion was malformed; do not treat as verified.
- `1d6284b4ec49b6f6e4baca50ff827d53884c995e`: made the resolver a standalone function before the runner and corrected the checker’s function-signature newline.
- `ea36d2c4f2ed08a2ff4bd37a57f4f8f1fa8f4b43`: checker-only newline correction.
- `1d897f873f98b6876a7561a66537b5ce69fc967b` and `685e6c83239d5fcaa431a1911aeed846901f86b7`: repaired startup test placement and removed an extra `fi`. The exact shell startup test now runs the missing-directory guard separately from the symlink regression.

The current checker correction based on `685e6c83239d5fcaa431a1911aeed846901f86b7` updates the old fd-handoff assertion: the runner must resolve the in-tree hook before reading its marker, inspect the marker from `$_optware_service_exec`, and execute non-managed hooks with fd 9 closed through that same resolved path. This updates validation only; it does not change product behavior.

## Verification boundary

On `685e6c83239d5fcaa431a1911aeed846901f86b7`:
- Process inventory fail-closed #51957692217 — FAIL in the final Optware source-contract checker after the lifecycle shell tests passed. The cause was an obsolete assertion expecting `sed -n '2p' "$1"`; the resolver intentionally inspects the canonical executable path.
- Storage Hotplug #51957692264 — IN_PROGRESS at last poll, running firmware BusyBox 1.24.2 ash lifecycle tests. Earlier syntax checks and host Optware startup/teardown/symlink-hook regressions passed.
- Process inventory (non-umbrella) #51957692250 — SUCCESS.
- AI handoff #51957692255, HTTPD #51957692236, 802.1x #51957692235, MiniUPnP UDP #51957692210, M-SEARCH #51957692197, NFQUEUE #51957692258, options #51957692229, network/lease #51957692290 and select #51957692254 — SUCCESS.

XY-C1 #51957297681 is tied to product source SHA `1d6284b4ec49b6f6e4baca50ff827d53884c995e` and was still at Build XY-C1 when last polled; TRX verification and artifact upload had not completed. It is not evidence of L3 yet. The latest checker/test change requires new exact-head Actions.

No local checkout/toolchain was available; no local shell run is claimed. No firmware L3 or physical-router L4 is claimed.

## Exact first action for the next GPT

1. Fetch live `main`; poll the exact-head Process fail-closed and Storage Hotplug runs for the resolved-path checker update. If either fails, inspect the first causal log and repair only that defect. Confirm the BusyBox ash tests exercise both in-tree positive and outside-root negative symlinks.
2. Poll XY-C1 for its exact production source SHA. L3 requires Build, TRX verification and artifact upload to all pass on the same source SHA.
3. After closing this Optware slice, resume a distinct P1 WAN/wireless/router-state consistency defect with a concrete caller-backed failure and focused regression. Do not repeat completed PID-file, procfs inventory, Optware ancestor-validation or hook-resolver audits. The roadmap priority queue remains authoritative: P0 exact-SHA CI; P1 RC/PID 1 startup-result propagation; P1 service lifecycle/rollback; P1 network/wireless/router-state consistency.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Before ending, compare live `main`, source/test baseline, exact-head Actions, validation boundary, unresolved blockers and the precise first action with this file. Inspect live repository state and record the meaningful engineering baseline, active task progress, exact-head CI state and validation boundary. If any next-session-critical fact is stale or changed, update this handoff in the same source/test milestone when possible. If every fact and the first action remain accurate, explicitly conclude the checkpoint with no file change and no commit. Keep `dev_log.md` newest-first, and update `REFACTOR_ROADMAP.md` only when module status, evidence or priority materially changes. Never create a docs-only commit merely to synchronize a SHA.


## Current checkpoint — 2026-12-26

This checkpoint supersedes earlier Optware notes above.

- Live `main` when this handoff update was prepared: `8b1bd8dd4c4dbd8d1463abe3f120502003a09075`. The current Optware hook-symlink source/test checkpoint is `685e6c83239d5fcaa431a1911aeed846901f86b7` (a main ancestor).
- Frozen archive remains `backup/pre-plugin-overhaul-2026-11-14` at `72f4f157a084f8184b9597ca5bf334b8080e5807`; do not modify.
- Completed source hardening: the shared Optware lifecycle runner canonicalizes each service-hook symlink with BusyBox `readlink -f -n`, requires an executable target under the mounted `/opt` root, and executes that in-tree target. The checked runner passes the root into startup, stop, and rollback. Intentional package links to `/opt/bin` remain supported.
- Regression coverage uses a service target with a space in its pathname, verifies the in-tree target starts/stops, rejects a symlink to an outside host path, and confirms partial-start rollback stops the earlier in-tree hook. `CONFIG_FEATURE_READLINK_FOLLOW=y` is already present in the BusyBox config.
- Follow-up commits corrected an initially malformed resolver placement, a newline escape in the Process source contract, and the startup test's misplaced/duplicate `fi`. The final fixture structure was inspected after the correction; do not assume the earlier failed SHA results apply to this final checkpoint.
- Actions observed on earlier intermediate SHAs failed: Storage Hotplug #51957104383 / Process lifecycle #51957104336 on `91a95fedef18601f0785d6d48154a62622b60d5e` exposed the malformed resolver insertion; Storage Hotplug #51957297678 / Process lifecycle #51957297724 on `1d6284b4ec49b6f6e4baca50ff827d53884c995e` exposed the malformed startup fixture. Those are superseded. Exact-`685e6c83239d5fcaa431a1911aeed846901f86b7` Actions had not yet been positively verified at the last check; fetch them before claiming PASS.
- No local shell/BusyBox execution was available, and no firmware L3 or physical-router L4 result is claimed.

## Exact next action

Fetch the live `main` ref and exact-SHA Actions for `685e6c83239d5fcaa431a1911aeed846901f86b7` (or confirm it remains the relevant ancestor if main has advanced). Inspect the Storage Hotplug and Process lifecycle run results and logs. If either fails, diagnose the first concrete failing assertion and fix it with an atomic source/test commit. If they pass, continue the next P1 WAN/wireless/router-state caller-backed defect from `REFACTOR_ROADMAP.md`; don't repeat the Optware ancestry or symlink-target audits. Any pending XY-C1 run on an earlier SHA is not L3 evidence for this source checkpoint.
