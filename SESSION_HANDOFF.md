# Current handoff — 2026-12-01

## Current repository state
- Repository: `Arlene206/padavan-4.4-2`.
- Main parent before this handoff refresh: `cc46aa7288888c61cff52f995c663f1fe07b491b` (`test(adbyby): repair static-rule preflight harness`).
- Frozen backup branch `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; do not modify.
- Startup protocol/handoff recovery was completed once. Do not repeat broad completed audits.

## Active task
- **MTK bridge/VLAN failure recovery.** The current source includes `esw_bridge_restore_previous_state()`: on a failed topology transition it temporarily loads the last committed VLAN rules, replays the previous bridge masks and previous VLAN/IGMP/MLD configuration, then restores the pending requested VLAN rules so the change remains retryable. WAN PHYs may be re-enabled only when the previous-policy replay succeeds; rollback errors are logged and leave WAN PHYs quiesced.
- This is best-effort policy replay, not register-level hardware snapshotting. Dynamic learned MAC-table entries are not restored, and the rollback transaction itself may fail. Do not describe it as full hardware rollback.

## Verification boundary
- Current main SHA at this documentation checkpoint parent: `cc46aa7288888c61cff52f995c663f1fe07b491b` (`test(adbyby): repair static-rule preflight harness`).
- Frozen backup: `72f4f157a084f8184b9597ca5bf334b8080e5807` (read-only).
- Exact-head Actions: `#46556980373 Process lifecycle inventory - cc46aa7288888c61cff52f995c663f1fe07b491b: success`; `#46556980027 MiniUPnP UDP datagram receive framing regression: success`; `#46556979889 AI handoff documentation contract: success`; `#46556979726 MiniUPnP select descriptor bounds regression: success`; `#46556979698 MiniUPnP NFQUEUE SSDP packet framing regression: success`; `#46556979691 802.1x event-loop signal and descriptor safety: success`; `#46556979669 Adbyby download and dnsmasq configuration stability regression: success`.
- MTK isolation-only source SHA `ba6b35e7a19c83403fcc1b433f7d39cf13aca6df`: Switch CLI regression #46555482316 PASS, including GNU89/ASan/UBSan tests and the source-order contract requiring WAN PHY down for isolation-only changes. XY-C1 #46555482462 was PENDING at the latest confirmed poll; no Build/TRX/artifact result is claimed for this SHA.
- Earlier product/checker SHA `c99668eb1b8de3482604501dbf1efdce35d01fd2`: XY-C1 #46552794858 PASS for Build, TRX verification and artifact upload. Artifact #15442476556, name `XY-C1-firmware-c99668eb1b8de3482604501dbf1efdce35d01fd2`, size 12,880,440 bytes. This validates that earlier SHA only.
- Firewall VTS fail-closed fix #46550876213 PASS; PID1 conntrack gate #46552362699 PASS with GNU89/ASan/UBSan coverage; DDNSTO lifecycle attempt 2 #46552026058 PASS on the same SHA after attempt 1's transient initial-start failure.
- No local kernel build, local C test, firmware build, or physical-router L4 test is claimed.

## Exact first action for the next GPT
1. Refresh current main and inspect exact-SHA Switch CLI and XY-C1 Actions associated with the latest MTK source commit. Require the C regression, Build, TRX verification and artifact upload to pass on the same product SHA before claiming L3.
2. If the rollback executor is present, inspect and diagnose any compile/runtime/source-contract failure before expanding scope. Test the failure cases with injected mask/VLAN/IGMP/MLD/MAC-table errors. Preserve WAN-PHY quiescence whenever recovery is incomplete.
3. Continue with the next evidenced Padavan stability/security defect; pending unrelated Actions do not block independent work.

## Mandatory handoff checkpoint
The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect live repository state, source/test/build baseline, exact-head Actions, unresolved blockers, validation boundary and exact first action. Relevant exact-head Actions changing from PENDING to PASS/FAIL are checkpoint facts. If all facts and the next action remain accurate, explicitly conclude the check with no file change and no commit.

## Constraints
- Keep the frozen backup branch read-only.
- Never force-push or publish a partial multi-file commit.
- Use all blobs, one complete Git tree and one atomic main commit parented to refreshed main; update with `force:false` and `expected_sha`.
- Never infer PASS from PENDING/CANCELLED. Do not claim local tests/builds not run.

# Cross-session execution mandate
Continue the same implementation stream across GPT conversations. For every logical change, create all blobs, one complete Git tree and one atomic main commit parented to live main; update main using `force:false` with `expected_sha`. Before context exhaustion, finish a safe slice, verify exact-SHA Actions, and leave the next GPT a precise first action. Do not ask the user what to do next.


