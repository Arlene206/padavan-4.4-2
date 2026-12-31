# Cross-session developer handoff

## 2026-12-31 — latest continuation: bridge snapshot CI contract and IPTV bridge snapshot

- Current main parent for this checker correction: `4b4be446a026a08a04691586f9c158bcbe63f756`. Latest preceding production commit `d8bc96d6774358be1ce9970a62ac08784f86cd41` captures WAN bridge mode, isolation and dependent VLAN fields in one transaction; `4b4be446a026a08a04691586f9c158bcbe63f756` updates C test read counts/order for the added `wan_stb_iso` field.
- LAN bridge-wait static contracts are aligned: `8b694945df2436f28fe284179856c6aad1cb047f` fixed the selector-snapshot marker, and `50f91262898d3d9ff2c49ee50e666589177d3636` fixed the renamed diagnostic. Exact-head bridge-wait run #53009878116 PASS.
- WAN route run #53009759287 on d8bc96 failed in the sanitizer C regression because expected get counts/order did not include the new isolation read. Main commit 4b4be updates those assertions. Exact-head WAN route #53010020495 was IN_PROGRESS at last poll.
- Process lifecycle #53009088693 on e308975 failed on an obsolete direct checked `lan_hwaddr` getter assertion in `config_soft_bridge_lan()`. The function now gets selector, IGMP/M2U and optional MAC through `WAN_VLAN_SNAPSHOT_INCLUDE_SOFT_BRIDGE`, selects `snapshot.lan_hwaddr`, and does so before interface probing or VLAN creation. The checker correction now asserts this real contract. Exact-head process lifecycle #53010020438 was IN_PROGRESS at last poll.
- WAN teardown #53009758925 on d8bc96 PASS. XY-C1 #53009759295 and DBDC #53009759242 were still IN_PROGRESS at last poll; new builds may supersede them.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`; PR #1 remains closed/unmerged. No local test, firmware artifact or router hardware result is claimed.

## Current source task / next actions

1. Verify exact-head process lifecycle and WAN route Actions for the most recent main SHA; investigate any new failures.
2. Fix `launch_viptv_wan()` under `USE_GMAC2_TO_GPHY/USE_GMAC2_TO_GSW`: include bridge selector and isolation in its initial transactional VLAN snapshot, validate both before topology side effects, and pass the checked isolation override to `config_soft_bridge_wan_internal()`. The current call uses an undeclared `bridge_mode` identifier and does not reuse the coherent isolation snapshot.
3. Keep each production fix and its regression contract in one atomic main commit; retain the frozen backup.

## Current task: LAN soft-bridge snapshot checker

- Replace the direct MAC getter expectation with checks that `config_soft_bridge_lan()` requests the exact soft-bridge snapshot, uses `snapshot.lan_hwaddr`, validates captured mode, and completes these operations before interface probe and VLAN creation.
- This is checker maintenance only; production behavior is unchanged in this commit.

## Exact first action for the next GPT

1. Fetch live main SHA and exact-head Actions before any write.
2. Inspect WAN route #53010020495 and process lifecycle #53010020438, or their newer exact-head replacements.
3. Continue the `launch_viptv_wan()` coherent snapshot fix after resolving observed CI failures.

## Verification boundary

- No local checkout is mounted for pre-commit execution, so no local C/Python test is claimed.
- Bridge-wait run #53009878116 PASS.
- WAN route for d8bc96 failed the old test count assertion; corrected count/order fixtures are in 4b4, exact-head WAN route #53010020495 pending at last poll.
- Process lifecycle #53010020438 pending at last poll; its prior source-contract failure is addressed here.
- No firmware Build/TRX artifact or physical-router L3/L4 result is claimed.

## Completed work to avoid repeating

- WAN bridge selector, isolation, CPU/IPTV VID, priority and selected LAN-port VLAN settings are captured coherently where requested.
- LAN soft-bridge mode, IGMP/M2U and optional MAC share a dedicated transaction without unrelated VLAN filter/CPU VID dependencies.
- LAN bridge WAN member, switch VLAN setup and later multicast port reuse one validated startup selector snapshot.
- Historical PPP/DNSMasq/MiniUPnP/daemon lifecycle work remains in the development log.

## Mandatory handoff checkpoint

Before context exhaustion, preserve source SHA, exact-head Actions, test evidence, and first next action.

# Cross-session execution mandate

Continue implementation across conversations. Pending Actions do not block independent work. Make one complete tree and one commit per multi-file logical fix. Every logical task lands as one atomic main commit; update main non-forced with expected_sha. Never force-push or mutate the frozen backup.
