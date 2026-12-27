# Cross-session execution mandate

Recover once, then execute. Before context exhaustion, finish the current safe slice and update this handoff with the source baseline, exact-SHA test evidence, and the next concrete task. Each logical task uses one atomic main commit: create all changed blobs and one complete Git tree before creating the commit, then advance `main` with a non-forced compare-and-swap using the expected SHA. Do not create development branches or PRs, and never alter the immutable backup.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect the live repository state, compare this handoff with the current main SHA and exact-head Actions, and record material changes before ending. If all checkpoint facts and the first action are already accurate, explicitly conclude the checkpoint with no file change and no no-op commit.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`.
- Current `main` before this checker compatibility follow-up: `df1f65c04c666e874c5db76dffe676e3ac825d16` (`fix(rc): normalize switch backend errno returns`).
- Immutable backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; read-only and unchanged.
- PR #1 remains closed/unmerged. Work uses GitHub Git object APIs; no complete local checkout is available.

## Active task

- Exact SHA `df1f65c04c666e874c5db76dffe676e3ac825d16` was published with the switch negative-errno normalization and its three exact-head Actions (LAN bridge wait, Process inventory, Switch CLI regression) were QUEUED at last poll.
- Exact parent 549 bridge run #52166221182 passed GNU89/ASan/UBSan bridge policy, EINTR wait, LAN restart stop-stage and AP-DHCP recovery before its source checker failed at line 425: a dedicated CPU VLAN2 assertion expected the old direct assignment. Fixed in df1. Process run #52166221004 failed its embedded workflow at line 508 because its line filter included the direct-call semicolon, so wrapped macro calls were not counted; changed the filter to match the call expression. WAN route run #52166221033 failed at `check_wan_vlan_setup.py:552` on the same stale direct VLAN2 contract; updated it to the wrapper call.
- The production switch errno slice is commit `df1f65c04c666e874c5db76dffe676e3ac825d16`: normalizes `-1/errno` and `-errno`; wraps base/storm/link PHY calls, AP switch bridge mode, runtime iNIC isolation and VLAN restart callers; policy callbacks now capture/normalize. GNU89/ASan/UBSan compile/run had passed on 549 before the bridge source-checker failure.
- On 549, XY-C1 #52166221221 had passed RWFS mount/Optware integration and was BUILDING XY-C1; TRX/artifact pending. DBDC #52166221470 had both board builds running, TRX/artifact pending. Exact df1 bridge, Process and Switch CLI Actions were QUEUED. No firmware-artifact or L4 status is claimed.
## Exact first action for the next GPT

1. Check exact-head Actions for `df1f65c04c666e874c5db76dffe676e3ac825d16`: LAN bridge wait, Process inventory/lifecycle and Switch CLI. Then verify the two checker-only corrections in this commit on their own exact SHA: Process bridge-member call count and WAN VLAN2 caller contract.
2. Follow XY-C1 #52166221221 and DBDC #52166221470 on production-input SHA 549. Both passed/ran the host-side checks but firmware builds were still running, with TRX and artifact uploads pending. Report L3 only after same-SHA Build, TRX and artifact-upload success.
3. Continue the switch ABI audit into `phy_vlan_pvid_wan_get()` consumers and switch CLI callers. Verify whether every negative-errno return is normalized at its call boundary; add policy/source regressions for any demonstrated loss. Maintain main-only complete-tree commits, expected-SHA non-forced updates, and preserve the immutable backup.

