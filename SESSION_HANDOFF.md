# Cross-session execution mandate

Recover once, then execute. Before context exhaustion, finish the current safe slice and update this handoff with the source baseline, exact-SHA test evidence, and the next concrete task. Each logical task uses one atomic main commit: create all changed blobs and one complete Git tree before creating the commit, then advance `main` with a non-forced compare-and-swap using the expected SHA. Do not create development branches or PRs, and never alter the immutable backup.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect the live repository state, compare this handoff with the current main SHA and exact-head Actions, and record material changes before ending. If all checkpoint facts and the first action are already accurate, explicitly conclude the checkpoint with no file change and no no-op commit.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`.
- Current `main` before this switch errno follow-up: `549050e971202a57b9bc327584ed430d42c82bfd` (`fix(rc): capture VLAN and wireless setup errno`).
- Immutable backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; read-only and unchanged.
- PR #1 remains closed/unmerged. Work uses GitHub Git object APIs; no complete local checkout is available.

## Active task

- Exact SHA `549050e971202a57b9bc327584ed430d42c82bfd`: bridge wait regression #52166221182 failed at `check_bridge_init_waits.py:425` because a dedicated CPU VLAN2 assertion still expected the raw assignment after the previous commit wrapped it in `RC_BRIDGE_CAPTURE_STATUS`. The checker assertion is corrected in this slice. GNU89/ASan/UBSan bridge policy executable, EINTR wait, LAN restart stop-stage and AP-DHCP recovery all passed on 549 before that stale checker assertion.
- Caller audit found RTL8367 validation methods return Linux-style negative errno such as `-EINVAL` while ioctl paths use positive errno; MTK link validation also returns `-EINVAL`. The existing bridge status normalizer handled `-1/errno` but collapsed explicit negative errno returns to `EIO`. This slice normalizes both conventions and snapshots errno at each switch callback boundary.
- Wrapped base/storm/link PHY calls, startup AP switch bridge mode, runtime iNIC isolation, and runtime VLAN restart with the existing capture macro. VLAN topology apply and WAN PHY reconcile/restore/re-quiesce policies now capture and normalize callback results. Added GNU89 policy regressions for `-1/errno`, `-EINVAL`, and stale errno precedence, plus source-contract assertions for both RTL8367 and MTK producers.
- Process inventory/lifecycle #52166221004 was IN_PROGRESS at last poll after the previous embedded PID1 workflow assertion was updated. XY-C1 #52166221221 was QUEUED; DBDC #52166221470 had both board builds IN_PROGRESS. The older production-input XY-C1 #52164936838 had passed helper-header scope and RWFS/Optware checks but Build XY-C1 was still IN_PROGRESS, TRX/artifact pending. No L3/L4 result is claimed.
## Exact first action for the next GPT

1. Inspect exact-head Actions for this commit. Require bridge wait and Process inventory/lifecycle source contracts plus the GNU89/ASan/UBSan bridge policy executable to pass.
2. Follow same-SHA XY-C1 and DBDC firmware jobs. The 549 XY-C1 run #52166221221 was queued; DBDC #52166221470 had two board builds running. Verify Build, TRX and artifact upload on the same SHA before assigning any L3 credit. The older 0457 XY-C1 job had passed RWFS/Optware integration but Build/TRX/artifact remained unverified at last poll.
3. Continue switch ABI audit into `phy_vlan_pvid_wan_get()` consumers and switch CLI paths. Distinguish positive status, `-1/errno`, and explicit `-errno`; add a focused regression before each caller change. Use main-only atomic complete-tree commits with expected-SHA non-forced updates; immutable backup stays untouched.

