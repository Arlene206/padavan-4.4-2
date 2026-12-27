# Cross-session execution mandate

Recover once, then execute. Before context exhaustion, finish the current safe slice and update this handoff with the source baseline, exact-SHA test evidence, and the next concrete task. Each logical task uses one atomic main commit: create all changed blobs and one complete Git tree before creating the commit, then advance `main` with a non-forced compare-and-swap using the expected SHA. Do not create development branches or PRs, and never alter the immutable backup.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect the live repository state, compare this handoff with the current main SHA and exact-head Actions, and record material changes before ending. If all checkpoint facts and the first action are already accurate, explicitly conclude the checkpoint with no file change and no no-op commit.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`.
- Current `main` before this slice: `c11c1894ae9fe6c4db71cbe07d55c02faf39a02c` (`test(rc): repair WAN workflow indentation`).
- Immutable backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; read-only and unchanged.
- PR #1 remains closed/unmerged. Work uses GitHub Git object APIs; no complete local checkout is available.

## Active task

- Production linker defect fixed in SHA `80f172cafca549a02b2a09433c4af0977996db8e`: removed the premature `#undef RC_BRIDGE_CAPTURE_STATUS` after `init_bridge()`; the macro now expands later `switch_config_link()`, `switch_config_storm()`, `switch_config_vlan()` and runtime VLAN restart calls. `scripts/check_bridge_init_waits.py` guards this scope.
- Exact f98 XY-C1 #52168255691 and DBDC #52168255669 proved the defect with undefined RC linker references. Exact 80f cross-builds #52169373788 and #52169373805 were still in progress at last poll. Exact c11 XY-C1 #52169751269 was also in progress; require firmware TRX and artifact upload on one exact source SHA before L3 credit.
- WAN route checker failures were layered source-contract drift, not failures in the compiled policy binaries: exact 832 failed an obsolete bridge-mode callback marker; c11 #52169751444 passed the earlier regressions then failed at inline line 122 because it expected direct `switch_config_vlan(0)` and direct `phy_ports_wan_power(0)`, while runtime now uses `RC_BRIDGE_CAPTURE_STATUS` and `rc_bridge_init_switch_power_status`. This slice aligns both runtime markers and whitespace-normalizes that extracted function.
- Process lifecycle exact 80f run #52169373669 passed prior lifecycle/PID1 tests, then failed at embedded line 630 because it expected a direct `ifconfig(IFNAME_BR, IFUP, ...)`; production correctly wraps bridge-up status with `RC_BRIDGE_CAPTURE_STATUS`. This slice updates that marker. Exact 80f Process inventory #52169373865 PASSed.
- Exact b2db WAN run #52169604714 failed before scheduling jobs due a malformed YAML literal indentation; corrected in c11, whose WAN workflow parsed and reached inline verification. c11 exact host checks other than WAN were still running at last poll. No local full firmware build or physical router L4 is claimed.
- Older SHA `549050e971202a57b9bc327584ed430d42c82bfd` has complete XY-C1 and both JCG DBDC Build/TRX/binary/artifact passes only for that old input SHA.

## Verification boundary

- Only Actions with `head_sha` exactly matching the commit under test count as evidence.
- Do not treat queued, pending, cancelled or superseded workflows as PASS.
- No local compiler/test, MIPS firmware build, TRX verification, artifact upload or physical router validation is claimed.
- Physical router L4 remains NOT VERIFIED.
## Exact first action for the next GPT

1. Inspect exact-head WAN route and Process lifecycle runs after these checker changes; require both embedded source-contract stages and downstream tests to PASS. Poll the 80f/c11 XY-C1 and DBDC build jobs, and verify Build + TRX/binary + artifact upload for each board on the same SHA.
2. If a build fails, inspect the first linker/compiler cause. Do not use older SHA 549 artifacts as validation of the fixed source.
3. Continue the negative-PVID audit: the MTK/RTL ioctl wrappers return positive errno, `switch_status_read_vlan_pvid()` normalizes it to negative errno, and `rc_notify_merge_action_result()` converts any nonzero action status to the failure-marker state. Verify that this boolean merge is intentional and that `rc_first_service_start_status()` preserves the first PVID/service error; add a focused test if any caller-visible loss remains. Keep atomic main-only trees and non-forced expected-SHA updates; backup immutable.
