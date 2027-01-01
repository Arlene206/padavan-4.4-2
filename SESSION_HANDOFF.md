# Cross-session execution mandate

## Current repository state

- Live `main` at this checkpoint: `a4a4d257c235bde09f6648b0b5da359ef8bd85bd`; the next checker-only correction is committed as THIS COMMIT. Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; read-only.
- The prior production change `bb03e3f` drains BusyBox `zcip` callbacks before WAN teardown. Both IPTV and broadband ZeroConf monitors are stopped non-forcibly with `kill_services(svcs_zcip,30,0)` before the IPTV lifecycle lock; the later `svcs_wan[]` inventory excludes them. IPTV dynamic rollback drains only `zcip-viptv`.
- Exact `a4a4d25` Actions: WAN interface teardown #53190844219 PASS; Firewall Startup #53190844241 PASS; workflow-size #53190844249 PASS; AI handoff docs #53190844245 PASS. WAN DHCP callback #53190844236 failed only because `check_wan_dhcp_retry_intent.py` still expected a forced `kill_services(services,3,1)` in the IPTV stop adapter. WAN route #53190844240 failed only because `check_wan_vlan_setup.py` still expected ZeroConf processes inside the later `svcs_wan[]` inventory and old force-kill ordering. The two checker contracts are corrected in THIS COMMIT; no production source behavior is changed in this slice.
- Process-lifecycle #53190844186 was still in progress at the last exact-head poll. Recheck only by exact `head_sha`. Earlier parent `bb03e3f` host callback-drain regression and source checker passed before the stale checker failure; no local checkout/toolchain is available.
- The most recent full XY-C1 Build/TRX/artifact evidence remains tied to production source SHA `2f1e7eecdf46186d52ec8be9311c4bd42f919b64`, artifact #18419853368. It does not validate the later ZCIP production change. No later firmware artifact or physical-router L4 result is claimed.

## Active task

### Align all ZeroConf stop contracts with the graceful pre-lock drain

- Reviewed every current WAN ZeroConf stop caller in `net_wan.c`: `wan_viptv_dynamic_stop_callback()` stops only `zcip-viptv` with a bounded non-forced drain; `stop_wan_locked()` drains both `zcip-viptv` and `zcip` through `svcs_zcip[]` before acquiring the IPTV lifecycle lock, then stops the separate `svcs_wan[]` list.
- The production teardown order is intentional and required: a ZCIP deconfig callback may acquire the IPTV lifecycle lock, so draining after acquiring that lock can deadlock. Never re-add either ZeroConf process to the later WAN daemon list or replace the bounded non-forced drain with a force-kill.
- Exact `a4a4d25` failures were stale source contracts only: `check_wan_dhcp_retry_intent.py` expected the old forced IPTV monitor stop; `check_wan_vlan_setup.py` expected both monitors in `svcs_wan[]`. THIS COMMIT updates both checkers to the graceful-stop design and asserts the two stop phases and their ordering. Production C is unchanged.
- The candidate WAN identity-to-lease snapshot generation race was reviewed and not established: stop/restart drains the relevant DHCP/ZeroConf callbacks before WAN identity reselection. Do not invent a source fix without a deterministic interleaving.
- Next independent work should be a caller-backed service-lifecycle/network-state defect outside this now-reviewed ZeroConf stop path.

## Verification boundary

- On exact SHA `a4a4d25`, WAN teardown #53190844219 passed; Firewall Startup #53190844241, workflow-size #53190844249 and AI handoff docs #53190844245 passed.
- WAN DHCP callback #53190844236 stopped at the stale assertion in `check_wan_dhcp_retry_intent.py`; all preceding host regressions in that job passed, including GNU89/ASan/UBSan ZeroConf callback-drain coverage. WAN route #53190844240 stopped at the stale `check_wan_vlan_setup.py` assertion. The corresponding checker expectations are corrected in THIS COMMIT and require exact-head reruns.
- Process-lifecycle #53190844186 remained pending at last poll. Do not report an exact-head result until it completes.
- The ZCIP production C change has no new XY-C1 Build/TRX/artifact proof; current physical-router L4 remains NOT VERIFIED. Older L3 artifact evidence applies only to source SHA `2f1e7e`.

## Exact first action for the next GPT

1. Check exact push Actions for THIS COMMIT. WAN DHCP callback and WAN route must pass the updated graceful-stop source contracts; WAN teardown must remain PASS. Diagnose any new failure from its own failing job log.
2. Recheck process-lifecycle #53190844186 only if its `head_sha` matches `a4a4d25`; retain its exact run ID and outcome.
3. Continue a distinct caller-backed stability defect outside the reviewed ZeroConf stop paths. Do not reopen the unproven WAN identity-generation hypothesis without a deterministic reproduction.
4. Preserve the validation boundary: no new XY-C1 firmware artifact or physical L4 proof exists for the ZCIP production source change.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Before context exhaustion, finish the active safe slice, verify its exact commit SHA and relevant Actions, inspect live `main` and the frozen backup ref, and leave the next task explicit. If no material fact changes, do not create a no-op documentation commit.

## Continuous execution rules

- One logical slice, one atomic main commit: create every changed blob, one complete Git tree, and one commit using the current main parent; then update `main` with the expected SHA and a non-forced compare-and-swap. Never publish per-file partial commits or force-push.
- A PENDING Action never blocks independent work. Diagnose FAIL from its job logs; use exact-head PASS only for the SHA that actually ran.
- Preserve the frozen backup and historical handoff archives byte-for-byte. Do not claim tests, commits, firmware artifacts or hardware checks that were not actually performed.
- Before context exhaustion, finish the current safe slice and leave the next GPT the exact first task, commit SHA, tests and CI state.
