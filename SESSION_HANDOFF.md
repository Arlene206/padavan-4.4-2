# Cross-session execution mandate

## Current repository state

- Live `main` base for this source fix: `5c19725601787ff070402191a5ceb427c65ef7ff`.
- Frozen backup: `backup/pre-plugin-overhaul-2026-11-14` = `72f4f157a084f8184b9597ca5bf334b8080e5807`; read-only and unchanged.
- Current source product history includes the user-added RT3352 iNIC selector snapshot at `a3a642f2f960251a7534aff3143c3dfe121cd9d7`. Later commits `1d596203`, `e3627d64` and `d6033b46` repaired stale wireless/USB source contracts; no production C changed in those checker-only descendants.
- Exact push Actions on `d6033b463d50db2818c6c04e4e0698633cd84ce9`: Wireless radio #53179907087 PASS, 802.1X event-loop #53179907109 PASS, AI handoff docs #53179907042 PASS, HTTPD #53179907064 PASS, six MiniUPnP regressions #53179907080/#53179907067/#53179907068/#53179907020/#53179907070/#53179907130 PASS. No exact-head XY-C1 Build/TRX/artifact is claimed for this checker-only tree.
- No local checkout, target cross-toolchain or physical router is available.

## Active task

### Reconcile stale WINS DHCP publication after a failed storage-hotplug Samba start

- Caller trace: `start_stor_apps()` snapshots nmbd inventory, calls `run_samba()`, snapshots inventory again, and previously queued DNSMasq refresh only when the process-presence pair changed.
- If nmbd had already crashed before the first snapshot and the subsequent `run_samba()` retry failed, both snapshots remained `PROCESS_PRESENCE_ABSENT`; the old gate skipped refresh although DNSMasq could still retain the previous local WINS DHCP option.
- The repository's watchdog path has no nmbd recovery/refresh monitor; explicit restart notification handlers are separate from this storage-hotplug startup path.
- Added `samba_nmbd_dhcp_refresh_required(before, after, samba_start_status)`: retain normal process transitions and also refresh after a failed Samba start with nmbd absent at both endpoints. Stable absent + successful start and stable running + unrelated failure remain no-refresh.
- The caller still checks `wins_enable` through the existing fail-closed WINS selector policy before enqueuing DNSMasq restart, so WINS-disabled configurations do not receive an unnecessary refresh.

## Verification boundary

- Previous WINS selector-generation fix: Samba share stability #53181656332 PASS (22 steps, including GNU89 process-policy regression, inline source order and standalone checker); workflow-size #53181656429 PASS.
- Previous checker-only descendant: AI handoff docs #53181884107 PASS, MiniUPnP NFQUEUE #53181884083 PASS, 802.1X event-loop #53181884110 PASS.
- This commit adds the stable-absent failed-start regression and updates the storage-hotplug source contract. Exact-head Samba and storage-hotplug Actions are required for verification.
- No local host tests (no checkout), no new target firmware/TRX artifact, and no physical-router L4 validation are claimed.

## Exact first action for the next GPT

1. Inspect exact push-SHA Samba share stability and storage-hotplug workflows for the new stable-absent failed-start regression and source contracts; check AI handoff docs and workflow-size too.
2. Recheck XY-C1 #53181237335 on product SHA `96f8484...`, storage hotplug #53181237289, and process lifecycle #53181237436. Do not claim firmware build unless Build XY-C1, TRX verification and artifact upload all pass.
3. If the WINS hotplug fix is green, continue a distinct P1 service-lifecycle/network-state defect outside the fixed WINS, iNIC and MAN snapshot slices.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Before context exhaustion, finish the active safe slice, verify its exact commit SHA and relevant Actions, and leave the next task explicit.

Inspect live main and exact-head relevant Actions before ending. Record material CI transitions and the next unfinished source task. Finish the current safe slice and leave an explicit SHA-scoped validation boundary. If these facts remain accurate, do not create a no-op documentation commit.

## Continuous execution rules

- one atomic main commit: stage all changed blobs in one complete tree and create one commit, then update main with the expected parent SHA using a non-forced compare-and-swap. Never publish per-file partial commits or force-push. Preserve unchanged tree entries.
- PENDING does not block independent work. Diagnose FAIL from full logs. Never claim unrun tests, firmware artifacts or hardware checks.
- Recover the project once per handoff. Do not ask what to do next or request repeated authorization. Preserve the frozen backup and all historical handoff archives byte-for-byte.
