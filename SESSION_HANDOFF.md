## Latest checkpoint — 2026-12-30

- Main `32174ea95132f48df02b0b0fc2f07d310108a044`; exact push Actions 8/8 PASS, including AI handoff docs #52844045052. The previous #52842209809 failure was solely the 128-KiB roadmap-size guard; the current 129,215-byte roadmap passes. Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`, read-only.
- Latest WAN source `3e6074e83d41649f91c2826cdaa26cf3843b9a2e` (`net_wan.c` blob `4b2bb1fd285a23ba46898f81c72c088631a1ca83`, identical on current main) gates dynamic-IPoE remote listeners on configured interface, DHCP-client launch and core WAN error. WAN DHCP #52782235485, route #52782236297, XY-C1 #52782236367 and DBDC #52782235361 PASS.
- Current module-matrix reconciliation: Aria2 identity/build ordering, USB modeswitch, IPv6 cleanup, Dogcom, DHCPv6 IA, WAN DHCP/route, USB printer deferred markers and RStats have L3 evidence. LAN DHCP and broader USB/storage integration remain PARTIAL. Process lifecycle #52841313267 PASS (158/158); earlier Aria2 10-second checker timeout was raised to 30 seconds and the current lifecycle run passes.
- USB-printer deferred-marker source/test blobs match ccb4; storage/hotplug #52839764107, XY-C1 #52839764074 and DBDC #52839764308 PASS. No local compile or physical-router L4 was run.

### Next first action

Trace the firmware-abort storage snapshot restore call graph: locate production consumers of `storage_hotplug_restore_policy.h`, verify every successful mdev ADD is followed by fresh mount/swap inventory confirmation, and verify whole-disk/partition targets are restored independently without accepting replacement-disk identity. Add a GNU89 regression and source check only for a proven missing case; then run the storage/hotplug host workflow and exact XY-C1/DBDC checks.
### Next first action

Inspect current main's USB-printer deferred-event implementation and exact workflow results from the pending handoff item. Confirm marker acknowledgement occurs only after the coalesced full replug transaction completes; cover retry/ack-only and partial-failure branches. Continue independent source changes in atomic tested commits; no repeated startup audit.

# Session Handoff

# Cross-session execution mandate

This repository is one continuing development stream across GPT conversations. Resume from live Git history and this checkpoint; do not repeat completed audits or ask the user to choose the next task. Use one atomic main commit per logical source/test slice. For multi-file work, create all blobs, one complete Git tree and one commit, then move main with a non-forced expected-SHA compare-and-swap. Before context exhaustion, finish the current safe slice, validate its exact SHA as far as Actions permit, and leave an accurate handoff.

## Current repository state

- Repository `Arlene206/padavan-4.4-2`; current main `32174ea95132f48df02b0b0fc2f07d310108a044` is docs-only above the validated product source chain. Relevant source/CI evidence and module status are in `REFACTOR_ROADMAP.md`.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; immutable/read-only. Startup recovery and branch audit were completed once; do not repeat.
- Preserve GNU89, MIPS/uClibc ABI, Linux 4.4 compatibility, board support, startup ordering and fail-closed semantics. Physical-router L4 is NOT VERIFIED.
## Active task

### Verified P1 slices reconciled — L3 CLOSED

- Aria2 process identity/build ordering, USB modeswitch, IPv6 interface cleanup, Dogcom, DHCPv6 IA, WAN DHCP/route, USB printer deferred markers and RStats have exact host/firmware evidence recorded in the roadmap. Do not reopen them without a new failing test or source defect.
- USB printer group rollback and coalesced marker acknowledgement are implemented; the matching current sources/tests and host/XY-C1/DBDC Actions pass. The old handoff's printer-marker suspicion is closed.
- LAN DHCP and the broader USB/storage area remain PARTIAL; no claim of physical hardware validation.
## Verification boundary

- Wireless rollback source baseline remains unchanged. Main `960097a495c706288330f185bc73978c44cb199e`: Process inventory/lifecycle #52841313267 PASS (158 steps), 11/11 push workflows PASS. Later docs-only main `57346166cb38ccb02c11e56346e253e8268b27b9`: AI handoff docs #52842209809 FAIL solely because roadmap was 132,217 bytes (>131,072); seven other listed exact-head workflows PASS. This checkpoint compacts duplicated roadmap history and awaits exact-head revalidation.
- Wireless exact production source tree at ccb4 `ccb4f56bc53e0ed53c9d9769ccc2f01471a82710`: XY-C1 #52839764074 PASS for Build XY-C1, TRX verification and artifact upload; artifact #18278166813, 13,074,088 bytes, SHA-256 `b8b35923f7b4a2e5b810f610b37472d845715d9dea60016a5b2ff2c7804b3f43`. Wireless DBDC #52839764308 PASS for both JCG-Q10Pro/BOARD_MT7915_DBDC and JCG-836PRO/BOARD_MT7615_DBDC. Exact blob SHA comparison shows services.c, rc.c, net_wifi.c and wireless_auth_start_rollback_policy.h unchanged between 02115 production baseline and ccb4 build SHA; intervening rc.h change is documentation-only. L3 VERIFIED on the wireless rollback production tree.
- PPPoE-MWAN separate source `0c18150731cf2af3e609943fa987d40320aa8be4` XY-C1 #52825454867 PASS (artifact #18271049400); this is a separate L3 validation.
- No local compiler or physical router test was run in this pass. L4 NOT VERIFIED.


### Historical verification records

## Exact first action for the next GPT

1. Trace production call sites that consume `storage_hotplug_restore_policy.h`; the policy tests cover disk identity, independently active whole-device/partition targets, swap ADD semantics and fresh-inventory confirmation, but the full production call graph still needs reconciliation.
2. Verify no successful ADD is treated as restored without a fresh mount/swap inventory check, and no replacement disk can inherit the old snapshot. If a gap exists, add a deterministic GNU89 policy regression and checker assertion, fix it, then run storage/hotplug host + exact XY-C1/DBDC Actions.
3. Keep the frozen backup read-only. Preserve the remaining LAN DHCP and storage PARTIAL labels until their respective slices are independently closed. Physical L4 remains NOT VERIFIED.
## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Before ending a session, inspect the live repository/branch state and poll Actions for the latest relevant source SHA. Reconcile any relevant PENDING-to-PASS/FAIL transition and keep the first action accurate. If all checkpoint facts and the first action are already accurate, explicitly conclude the check with no file change and no no-op commit.

## Execution rules

- One logical source/test task per atomic commit. For multi-file work, create all blobs, one complete tree and one commit, then update main using `force:false` and `expected_sha`.
- Never force-push or alter the frozen backup. Never create multi-file half-commits.
- Never fabricate tests, commits, builds, firmware artifacts or hardware results.
- Continue safe, independent work while CI is PENDING; a pending check is not a stop condition.
- Do not create no-op commits or documentation-only churn when the live state, verification boundary and first next action are already accurate.
