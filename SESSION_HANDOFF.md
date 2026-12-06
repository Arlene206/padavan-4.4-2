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

## Current repository state

- Production wireless radio aggregation is in `58061d724a41bd5e51f0ea3d1cd4b8b241c51729`; the shared WDS1-WDS3 control-target fix is in `b8e77570e20f77b503aec49a992c936b4323947b`. Test-only corrections are in `2413fccb81f07233902e1f036d3680fc2bed0bf8` and `506c2784e71d75adb547aa4ff21f9360d37f7465`.
- `e1c9598829175dd731116ad6b4f8bf076d00b4fc` updates the XY-C1 firmware input detector and its regression coverage to include shared RTUtils source. `e45b1ebe9eca3c1c33e05b467bc5992c01d7fe35` is documentation-only.
- Development remains main-only. Never modify frozen backup `backup/pre-plugin-overhaul-2026-11-14` (`72f4f157a084f8184b9597ca5bf334b8080e5807`).

## Active task

1. Check exact XY-C1 run #47632605309 on SHA `e1c9598829175dd731116ad6b4f8bf076d00b4fc`. Verify the detector decides firmware inputs changed, then Build XY-C1, TRX verification and artifact upload. Do not claim WDS L3 until all three pass on the same SHA.
2. Wireless source regression #47632337617 passed on `506c2784e71d75adb547aa4ff21f9360d37f7465`; check only newly triggered exact-head work. The earlier #47632288773 null-slot assertion failure is superseded.
3. AI handoff run #47632605436 failed because this handoff omitted the mandatory end-of-session checkpoint sentence. This commit restores the required checkpoint section; confirm the new exact-head AI handoff run passes.
4. Continue another independent caller-backed task while CI is pending. Preserve backup read-only and conservative PPP/L2TP UNKNOWN-to-PPP_WAIT behavior absent a proven defect.

## Verification boundary

- AI_DEVELOPMENT_PROTOCOL.md is authoritative for architecture, compatibility, validation, branch safety and handoff requirements.
- Required production compatibility remains Linux 4.4, MIPS, uClibc and GNU89. Do not claim local firmware builds, target runtime or router flashing unless actually performed.
- Exact-SHA Actions are the available full-repository validation evidence. PENDING is not PASS; an unrelated SHA's green run does not validate the current production source.
- Before ending, fetch live main, inspect its exact-head workflow state, finish the current safe slice, and leave the next GPT a concrete first action and accurate validation boundary.

## Mandatory handoff checkpoint

Every session MUST perform a handoff checkpoint before ending. Every GPT MUST inspect the live repository state and exact-head CI before ending. The checkpoint is mandatory; a document edit is conditional. A relevant exact-head Action changing from PENDING to PASS or FAIL is checkpoint information. If all checkpoint facts and the first action are already accurate, explicitly conclude the check with no file change and no commit.

## Exact first action for the next GPT

Fetch live `main`, confirm exact-head XY-C1 run #47632605309 on source tree `e1c9598829175dd731116ad6b4f8bf076d00b4fc`, and inspect Build, TRX verification and artifact upload. Then confirm the AI handoff check on current `main` is green. Do not claim WDS L3 until the exact source tree has Build/TRX/artifact PASS.

# Cross-session execution mandate

Continue this repository as the same developer across GPT conversations. Recovery is read-only after the startup protocol has been performed; do not repeat broad audits without new evidence. Make one logical source slice per one atomic main commit; create all blobs and one complete tree before creating the commit, then update main using a non-forced expected-SHA compare-and-swap. Before context exhaustion, finish the current safe slice and record the exact commit SHA, tests, exact-head CI status and the concrete first action for the next GPT. Do not ask the user what to do next.

