## Current repository state

- Repository: `Arlene206/padavan-4.4-2`. Develop on `main` only. Current main before this documentation/CI repair is `d00fd1c23afac201f87169f303d71e0ad11a7bba`; the previous product-source baseline is the same SHA. The current commit is not yet created.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains at `72f4f157a084f8184b9597ca5bf334b8080e5807`; never modify, move, delete, or develop from it. Legacy PR #1 is closed and unmerged.
- Product changes since the prior handoff: `ef8b517c` PID-scopes the Optware host-localtime stage; `c1c97939` prevents RWFS erase while UBI remains attached; `d8fbae27` makes `/home/admin` initial publication and rollback atomic; `752f0baa` rejects staging-directory races with `ln -sT`; `6e0624e1` repairs the rollback test's mocked unmount function ordering; `d00fd1c2` preserves the original host `/etc/localtime` entry through mount, rollback and unmount.
- The current commit changes only `.github/workflows/storage-hotplug-stability.yml`, the development-log archive/index, and this handoff. It does not change product source.
- GitHub-only session: no local checkout, local shell execution, MIPS toolchain build or physical-router test was available. Do not claim L4.

## Active task

### Optware host localtime lifecycle preservation — product changes implemented; exact-head CI reconciliation

The previous implementation atomically published `/etc/localtime -> /opt/etc/localtime` but later removed the host entry instead of restoring the prior regular file or symlink. It also deleted the untouched host path on teardown when Entware used a managed localtime symlink and startup intentionally skipped publication.

The current product implementation adds two helpers in `trunk/user/scripts/files/sbin/optware_lifecycle_lock.sh`:

- `optware_lifecycle_save_host_localtime(path)` moves an existing regular file or symlink to the sibling `.optware-backup`; for a previously absent path it creates an exclusive `.optware-absent` marker.
- `optware_lifecycle_restore_host_localtime(path)` restores the saved object with target-only rename, or restores prior absence. With no backup/marker it leaves unmanaged entries untouched.

`opt-mount.sh` recovers an interrupted transaction before setup, saves the host entry before publishing the Optware link, and restores it on failed setup. `opt-umount.sh` restores only after swapoff and /opt unmount have succeeded; a failed restore leaves the backup available for retry. The backup/marker names survive across the separate mount and teardown processes in the /etc tmpfs namespace during the mounted lifecycle.

Regression coverage in `optware_lifecycle_startup.sh` and `optware_lifecycle_teardown.sh` includes original symlink-object preservation, initial absence, failed-start rollback, normal teardown, unmanaged entry preservation, restore failure and retry. `scripts/check_optware_lifecycle_lock.py` pins helper semantics and call ordering.

Files in the product slice:
- `trunk/user/scripts/files/sbin/optware_lifecycle_lock.sh`
- `trunk/user/optware/opt-mount.sh`
- `trunk/user/optware/opt-umount.sh`
- `trunk/user/scripts/tests/optware_lifecycle_startup.sh`
- `trunk/user/scripts/tests/optware_lifecycle_teardown.sh`
- `scripts/check_optware_lifecycle_lock.py`

The previous exact-head Actions on product SHA `d00fd1c23afac201f87169f303d71e0ad11a7bba`:
- Storage hotplug #47938650343 failed only in its final broad caller-graph assertion. The Optware startup/teardown syntax checks, lock/status regressions, startup supervision/rollback, firmware BusyBox 1.24.2 ash build and both lifecycle regressions, RWFS/UBI error paths, BusyBox mv-race checks, NVRAM selector test and deferred Optware child-result test all passed. The failing stale assertion expected teardown to run `rm -f "$localtime_link"`; the new behavior restores with `optware_lifecycle_restore_host_localtime "$localtime_link"`. The workflow assertion has been repaired in the current commit and must be rerun.
- Process inventory/lifecycle #47938650435 completed SUCCESS, including the Optware startup/teardown and RWFS integration steps.
- Process inventory #47938650338, HTTPD Authentication #47938650326, 802.1x #47938650330 and MiniUPnP UDP/NFQUEUE/select #47938650624/#47938650218/#47938650408 completed SUCCESS.
- XY-C1 #47938650432 was IN_PROGRESS at last check. RWFS integration checks passed; Build XY-C1 was running; TRX verification and artifact upload were pending. No L3 claim until those all pass on the exact product-source SHA.
- AI handoff #47938650285 failed because root `dev_log.md` reached 120 records. The oldest 100 are now archived as `docs/dev-log/2026/12/part-067.md`; the newest 20 existing records remain in root. The current commit also repairs the stale Storage workflow contract. Rerun the AI handoff workflow on the current commit.

### Earlier Optware fixes already present — do not repeat
- `ef8b517c503a475b3bbf0ec984fc93a3f7077ef5`: PID-specific stage names prevent stale shared staging names from blocking localtime publication.
- `c1c9793974c1fd3a7813a958d5a0b10d78b6aaaa`: RWFS erase fails closed while UBI is still attached or state is ambiguous.
- `d8fbae275b164683f21d368fb789102ef7cf58c9`: atomically publish and roll back `/home/admin`.
- `752f0baa714a71aee38cc23138d249450c7dd448`: reject a directory raced into the private stage name via `ln -sT`.
- `6e0624e17d19059f86cca2f3a462a7df1606f538`: keep injected mount/unmount test doubles active during rollback tests.
- The initial failures on d8/752 were test-harness issues: re-sourcing the helper overwrote the unmount stub. The 6e correction resolved it; do not revert it.

## Verification boundary

- L1/L2: use exact-head GitHub Actions and identify the actual steps that ran. The BusyBox 1.24.2 ash lifecycle tests are the relevant firmware-shell validation.
- L3: only claim after XY-C1 firmware-input detection, Build XY-C1, TRX verification and artifact upload all succeed on the exact product-source SHA. A documentation-only successor SHA does not change the tested product source, but record the SHA that the firmware job actually tested.
- L4 physical router / mounted filesystem validation: NOT VERIFIED.
- The original localtime backup/absence state is stored under `/etc`, which is tmpfs for the running router lifecycle. No persistent flash write is intended. If reviewing reboot behavior, remember /etc is recreated across reboot.
- No local tests were run in this connector-only session.

## Exact first action for the next GPT

1. Fetch live `main` and the exact-head Actions for the current commit. Confirm the repaired Storage hotplug workflow gets past “Verify whole storage caller graph, operation locks and failure propagation”; confirm the AI handoff validation passes after part-067 rotation.
2. Reconcile the existing XY-C1 #47938650432 result: Build, TRX verification and artifact upload must all pass for product SHA `d00fd1c23afac201f87169f303d71e0ad11a7bba` before claiming L3. If Build or another relevant check fails, inspect the precise job log and fix it; do not infer a pass from pending status.
3. After these checks, continue a caller-backed P2 audit outside the already-reviewed Optware localtime slice. Prioritize privileged storage/configuration writes and rollback boundaries; implement confirmed defects with production-boundary regressions. Do not wait idly for unrelated pending Actions.

## Cross-session execution mandate

Recover once, then execute. Read the repository protocol, fetch live main, read this handoff, roadmap and newest development-log entries. Continue the existing task without re-auditing completed work. A PENDING run does not block independent work; a relevant FAIL must be diagnosed, not hidden. Use one atomic main commit per logical slice: create all blobs, one complete tree and one parented commit, then update main using a non-forced compare-and-swap with the expected parent SHA. Never force-push, create a branch, or modify the frozen backup. Do not ask the user what to do next.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Before context exhaustion, inspect live main and exact-head Actions, distinguish the product-source baseline from a documentation-only successor, and verify this handoff still names the right first action and CI state. If all checkpoint facts and the first action are already accurate, explicitly conclude the check with no file change and no commit. If the current handoff remains accurate, leave it untouched. If a relevant Action changes from PENDING to PASS/FAIL or a blocker/first action materially changes, update this file in the same atomic commit as useful work where possible.
