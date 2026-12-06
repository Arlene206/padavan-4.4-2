## Current checkpoint — 2026-12-06 UTC

### Recovery baseline

- Live main at the start of this checkpoint: 2413fccb81f07233902e1f036d3680fc2bed0bf8. It already contained the WDS0–WDS3 interface-selection source fix and its initial host regression.
- Frozen backup backup/pre-plugin-overhaul-2026-11-14: 72f4f157a084f8184b9597ca5bf334b8080e5807. Read-only; do not update or merge it.
- Development remains main-only. Use complete blobs, one tree, one commit, then a non-forced expected-SHA update. No feature branches, PRs, amend/reset/rewrite or force push.

### Current wireless source slice

- trunk/user/shared/src/rtutils.c now makes find_wlan_if_up() search the primary AP, guest AP, AP-client and WDS0–WDS3 interfaces for each supported band. This closes the mismatch where net_wifi.c's radio-state aggregate recognized WDS1–WDS3 as active but the shared command-interface selector could not choose one.
- The selector policy/test are trunk/user/shared/src/wlan_ifname_lookup_policy.h and trunk/user/shared/src/tests/wlan_ifname_lookup_policy.c. The initial focused Wireless run #47632288773 failed only because test_null_entries_are_skipped expected two callback probes even though a NULL slot is correctly skipped. This checkpoint corrects the expectation to one probe for active wds2; production behavior is unchanged.
- The initial commits omitted rtutils.c and the lookup-policy header from XY-C1 path filters. This checkpoint adds the production paths and host-test path to the XY-C1 workflow, with detector regression coverage. The detector already classifies unknown non-test source/header paths as firmware inputs.
- Exact-head Wireless and XY-C1 Actions for this follow-up are pending after this commit. No WDS L3 claim until Build XY-C1, TRX verification and artifact upload all PASS on the same SHA.

### Verified prior boundaries

- PPP peer-DNS source fa632c5481caa1a84c1cf2b74d17613e40e14e17: WAN DHCP callback #47630269143 PASS; XY-C1 #47630269064 PASS for Build, TRX verification and artifact upload. L3 is verified for that PPP DNS source slice.
- The preceding radio aggregate source 58061d724a41bd5e51f0ea3d1cd4b8b241c51729: Wireless #47631492207 PASS and XY-C1 #47631492078 PASS for Build/TRX/artifact. The later rtutils.c WDS lookup source change requires its own exact-head L3 run.
- No physical-router or hardware L4 validation is claimed.

### Active task

1. Fetch live main first. Inspect exact push-event Actions for the SHA that contains this handoff: Wireless radio state, XY-C1 Firmware Validation, workflow-size and AI handoff. Confirm the WDS null-slot test passes and XY-C1 Build/TRX/artifact all pass on that same SHA.
2. If any run is PENDING, continue another independent caller-backed task; do not wait idle. If a run FAILS, inspect that exact failed step and its log before changing source or tests.
3. Once the WDS lookup slice is green, continue with a separate concrete defect. Avoid re-auditing closed lifecycle areas without new caller-level evidence.
4. Keep the backup read-only and preserve conservative PPP/L2TP UNKNOWN-to-PPP_WAIT behavior absent a proven defect.

### Verification and handoff rules

- AI_DEVELOPMENT_PROTOCOL.md is authoritative for architecture, compatibility, validation, branch safety and handoff requirements.
- Required production compatibility remains Linux 4.4, MIPS, uClibc and GNU89. Do not claim local firmware builds, target runtime or router flashing unless actually performed.
- Exact-SHA Actions are the available full-repository validation evidence. PENDING is not PASS; an unrelated SHA's green run does not validate the current production source.
- Before ending, fetch live main, inspect its exact-head workflow state, finish the current safe slice, and leave the next GPT a concrete first action and accurate validation boundary.
