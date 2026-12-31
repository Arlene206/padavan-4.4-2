# Cross-session developer handoff

## 2026-12-31 — latest continuation: unify WAN/IPTV bridge selector snapshots

- Live main parent: `74754c7b45a569d1efec9f7591eb040324db5dda`. Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`; PR #1 remains closed/unmerged.
- `e308975d590f5d31cd4c36d6bcc148a512a9620d` makes LAN WAN-member selection, switch VLAN programming and later bridge multicast setup reuse one checked startup VLAN/bridge-mode snapshot. C tests cover one-shot mode handoff; source checker protects the data flow.
- `d8bc96d6774358be1ce9970a62ac08784f86cd41` adds `wan_stb_iso` to the WAN VLAN snapshot under the same NVRAM transaction as `wan_stb_x` and selected VLAN/VID values. The brwan0 setup validates and reuses the captured isolation value rather than rereading it later.
- `4b4be446a026a08a04691586f9c158bcbe63f756` updates the fake-NVRAM tests for the added key/read ordering. WAN route run #53009759287 had failed before that update on stale get-count expectations.
- LAN startup checker fixes landed in `8b694945df2436f28fe284179856c6aad1cb047f` and `50f91262898d3d9ff2c49ee50e666589177d3636`; LAN bridge-wait run #53009878116 PASS on 50f.
- `9c98678ecb871c37f6d74f2e07cf04b470d4551b` fixes `launch_viptv_wan()`: the GMAC2 path now requests bridge selector and isolation with the initial IPTV/CPU VLAN snapshot, validates both before VLAN/interface side effects, and supplies the captured isolation to `config_soft_bridge_wan_internal()`. It also corrects the WAN source checker's whitespace-normalized substring searches and adds an IPTV snapshot contract.
- `74754c7b45a569d1efec9f7591eb040324db5dda` moves the GMAC2 snapshot-flag assignment below all declarations in `launch_viptv_wan()`, retaining GNU89 declaration ordering.
- WAN route run #53010020495 had failed in `check_wan_vlan_setup.py` because the checker searched a whitespace-free token in a single-space-normalized source string. The `vinet_no_ws` correction is in 9c. Its replacement exact-head run is #53010630428 on 747.
- AI handoff run #53010235436 failed because the handoff omitted the exact conditional-document-update sentence required by the checker. This record restores that explicit rule; the new exact-head handoff Action must confirm it.
- Exact-head Actions for 747 at last poll: WAN route #53010630428 IN_PROGRESS; NVRAM transaction boundary #53010630358 IN_PROGRESS; XY-C1 firmware validation #53010630403 IN_PROGRESS; Wireless DBDC build #53010630444 QUEUED; process lifecycle inventory #53010630513 QUEUED. These statuses must be refreshed before relying on them.
- No local repository checkout is mounted, so no local C/Python test is claimed. No completed firmware Build/TRX artifact or physical-router L3/L4 result is claimed.

## Current source task / next actions

1. Refresh exact-head Actions for the current main SHA; inspect WAN route, NVRAM transaction, XY-C1, DBDC and process-inventory results. Fix any failure from its job log before accepting the source slice.
2. Continue auditing remaining WAN bridge/VLAN setup and teardown paths for selectors read in one NVRAM generation and consumed after an independent reread.
3. Keep production changes with their regression/source contracts in one atomic main commit. Pending Actions do not block independent work.

## Completed work to avoid repeating

- LAN startup WAN bridge selection, switch VLAN programming and later multicast port selection share one validated, one-shot snapshot.
- WAN bridge mode, bridge isolation, CPU/IPTV VLAN IDs, priority and selected LAN-port settings are captured together where requested.
- LAN soft-bridge mode, IGMP/M2U and optional MAC use a dedicated transaction without unrelated VLAN-filter/CPU-VID dependencies.
- `launch_viptv_wan()` now uses its initial VLAN snapshot for the bridge selector/isolation and no longer relies on the undeclared `bridge_mode` identifier.
- Historical PPP/DNSMasq/MiniUPnP/daemon lifecycle work remains in `dev_log.md` and the indexed archives.

## Exact first action for the next GPT

1. Fetch live `main` and query `actions/runs?head_sha=<main SHA>`.
2. Inspect WAN route #53010630428 and NVRAM transaction boundary #53010630358 first; retrieve any failing job log and repair the cause.
3. Recheck XY-C1 #53010630403, DBDC #53010630444 and process inventory #53010630513; do not infer success from queued/in-progress states.

## Verification boundary

- Confirmed source commits: e308975, d8bc96, 4b4be, 8b694, 50f912, 4635d1, 9c9867 and 74754c.
- Confirmed LAN bridge-wait run #53009878116 PASS on 50f912.
- WAN route run #53010020495 failed at the checker whitespace search; corrected in 9c9867. Replacement exact-head run #53010630428 was in progress at last poll.
- Current 747 exact-head NVRAM, XY-C1, DBDC and process-inventory results were pending/in progress at last poll; refresh them.
- No local C/Python tests, firmware artifact or router hardware validation is claimed.

## Mandatory handoff checkpoint

Before context exhaustion, every session MUST perform this checkpoint and verify the facts below. The checkpoint is mandatory; a document edit is conditional. Every session MUST perform a handoff checkpoint before ending. Inspect live main, relevant exact-head Actions and the backup marker; record any material status change and the next concrete source task. If the facts and first action remain accurate, explicitly conclude with no file change and no commit; do not create a no-op commit.

# Cross-session execution mandate

Continue implementation across conversations. Pending Actions do not block independent work. For multi-file tasks, create one complete Git tree and one commit; update main non-forced with expected_sha. Never force-push or mutate the frozen backup.
