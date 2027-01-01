# Cross-session execution mandate

## Current repository state

- Live `main` at this handoff: `bb03e3faaa57b197a7aaf6850313fa8ffac597df` (parent `dc6ca7b73468a6d998eeb7977ed960067afce6c7`). Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; read-only.
- The prior manual wireless PID 1 dispatch slice was completed at `879d64e403638632c0129e06e14b90741bff732d`; its exact Wireless radio-state workflow #53187013703 PASS. Earlier production firmware build proof remains XY-C1 run #53185931321 on source SHA `2f1e7eecdf46186d52ec8be9311c4bd42f919b64`, artifact #18419853368 (13,099,245 bytes). Do not claim a firmware artifact for later commits.
- Current source commit `bb03e3f` changes BusyBox `zcip` shutdown and WAN teardown ordering. Its exact WAN DHCP callback run #53190462992 failed only in the pre-existing `scripts/check_iptv_nvram_status.py` source contract, which still required ZeroConf names inside the later `svcs_wan[]` list and expected forced `kill_services(...,3,1)`. The new design deliberately moves both monitors into `svcs_zcip[]`, drains them using `kill_services(svcs_zcip,30,0)` before taking the IPTV lifecycle lock, and keeps other daemons in `svcs_wan[]`. The new GNU89/ASan/UBSan callback-drain regression and `check_wan_zcip_lifecycle.py` both PASS in that failed run.
- Exact WAN teardown run #53190463172 on `bb03e3f` also failed at its embedded workflow assertion requiring both ZeroConf names in `svcs_wan[]`; preceding DHCP release, LAN IPv6 and bridge IPv6 policy tests passed. This commit updates both stale source contracts to validate the pre-lock graceful drain and post-lock non-ZeroConf inventory.
- The process-lifecycle run #53190462629 and storage-hotplug #53190463175 were still in progress at last poll; DBDC builds #53190463028 were also in progress. Recheck exact SHA results after this correction. WAN interface inventory run #53190462945 passed.
- No local checkout/toolchain or physical router is available. The GitHub-hosted regression ran successfully for the new C test and source checker; no production BusyBox firmware build or physical L4 validation is established.

## Active task

### Drain ZeroConf callback children before WAN teardown

- BusyBox `zcip` runs synchronous rc-script callbacks using `spawn_and_wait()`. A generic SIGTERM to the monitor alone could otherwise leave a callback child alive while WAN teardown proceeds.
- The source change in `bb03e3f` installs a SIGTERM latch and nonblocking, close-on-exec self-pipe; the monitor polls that pipe and checks the stop request after callbacks, allowing `spawn_and_wait()` to reap an in-flight callback before monitor exit.
- `stop_wan_locked()` now drains both `zcip-viptv` and `zcip` non-forcibly before acquiring the IPTV lifecycle lock. On timeout/error, teardown fails closed and resumes Internet detection. The later daemon list excludes both monitor names. The IPTV dynamic rollback callback also uses a bounded non-forced stop.
- The signal/callback child ordering regression is `trunk/user/busybox/busybox-1.24.x/networking/tests/zcip_shutdown_policy.c`; the source contract is `scripts/check_wan_zcip_lifecycle.py`. Both passed in run #53190462992. The monitor's existing `spawn_and_wait(argv + 1)` semantics are retained.
- Separate WAN identity-to-lease snapshot review did not establish a concrete stale-callback generation race: stop/restart drains the matching udhcpc callback before later WAN variable reset/reselection. Do not invent a production race without deterministic reproduction.

## Verification boundary

- The new ZCIP host regression compiled with GNU89, `-Wall -Wextra -Werror`, ASan and UBSan and ran PASS in WAN callback job #164714405413 (run #53190462992). `scripts/check_wan_zcip_lifecycle.py` also PASS.
- The same run failed later at `scripts/check_iptv_nvram_status.py` because its old daemon inventory/forced-kill expectations had not been updated; no ZCIP regression failure occurred.
- WAN teardown run #53190463172 failed at the old embedded `svcs_wan[]` assertion. Exact corrective SHA must be checked in WAN DHCP and WAN teardown workflows.
- Current production firmware build, XY-C1/TRX packaging and physical-router L4 are NOT VERIFIED for `bb03e3f`.

## Exact first action for the next GPT

1. Check the exact-head WAN DHCP callback and WAN teardown Actions for the checker correction commit. Confirm the new graceful pre-lock ZeroConf drain, updated IPTV inventory contract, and teardown order all PASS.
2. Recheck process-lifecycle #53190462629, storage-hotplug #53190463175 and DBDC builds #53190463028 for their exact `bb03e3f` outcomes; diagnose any FAIL from full job logs.
3. Continue a distinct caller-backed service-lifecycle or network-state defect after reviewing all ZeroConf stop callers and verifying no stale source contract remains.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Before context exhaustion, finish the active safe slice, verify its exact commit SHA and relevant Actions, inspect live `main` and the frozen backup ref, and leave the next task explicit. If no material fact changes, do not create a no-op documentation commit.

## Continuous execution rules

- One logical slice, one atomic main commit: create every changed blob, one complete Git tree, and one commit using the current main parent; then update `main` with the expected SHA and a non-forced compare-and-swap. Never publish per-file partial commits or force-push.
- A PENDING Action never blocks independent work. Diagnose FAIL from its job logs; use exact-head PASS only for the SHA that actually ran.
- Preserve the frozen backup and historical handoff archives byte-for-byte. Do not claim tests, commits, firmware artifacts or hardware checks that were not actually performed.
- Before context exhaustion, finish the current safe slice and leave the next GPT the exact first task, commit SHA, tests and CI state.
