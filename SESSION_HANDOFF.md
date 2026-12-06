## Current repository state

- Live main at the start of this correction: 5f44539161a30d6edcfccabbb488319b1a4efc3a. WDS1–WDS3 target lookup is implemented in b8e77570e20f77b503aec49a992c936b4323947b; focused host test #47632337617 PASS and XY-C1 #47632605309 Build/TRX/artifact PASS on e1c9598829175dd731116ad6b4f8bf076d00b4fc (artifact #15980399215).
- MLME front-panel display now reads checked all-VIF status and fails closed on query errors (production SHA 7a56680cef167907a6422c32f5e811c8c7427e41); exact Wireless #47633450791 PASS.
- Frozen backup backup/pre-plugin-overhaul-2026-11-14 remains 72f4f157a084f8184b9597ca5bf334b8080e5807 and read-only.
- Main-only development; one atomic Git tree/commit per task, non-forced expected-SHA update; no branches, PRs, rewrites or force push.

## Active task

1. The aggregate runtime regression now covers all seven positions 0–6 as the sole known-UP interface: main AP, guest AP, AP-client and WDS0–WDS3. On 5f445391, GNU89 compile/runtime passed but its Python source checker still expected the prior WDS-only loop (indices 3–6); this correction updates the assertion to the seven-slot runtime test.
2. The Wireless workflow's duplicate copy of the 2.4/5 GHz VIF array contract has been removed; one remaining contract asserts all 14 exact IFNAME constants.
3. MLME display production fix is L2 verified by Wireless #47633450791 on 7a56680. Exact XY-C1 #47633450798 for that source was still IN_PROGRESS at Build at last check; TRX/artifact pending.
4. XY-C1 #47634186261 on 5f445391 remains in progress. XY-C1 #47633945310 on 52d25677 completed SUCCESS with Build/TRX/artifact all SKIPPED, because that delta had no firmware-source changes; not L3 evidence.
5. Preserve Linux 4.4/MIPS/uClibc/GNU89 and frozen backup. Continue a distinct caller-backed reliability fix while CI runs.

## Verification boundary

- WDS selector L3 VERIFIED: XY-C1 #47632605309 on e1c9598829175dd731116ad6b4f8bf076d00b4fc completed Build, TRX verification and artifact upload PASS; artifact #15980399215 (12,953,769 bytes; SHA-256 be6d4dccbff6e1b931722034f85d6a211df9f9d89eedbbe20cfb1a61a9a03d1e).
- MLME display/LED fix: Wireless #47633450791 PASS on exact production source 7a56680. XY-C1 #47633450798 remains IN_PROGRESS at Build; TRX/artifact pending. Do not claim L3 yet.
- Seven-slot runtime test compiled and ran PASS in Wireless #47634186280 on 5f445391. The later source contract step FAILED only on stale three assertions describing the old WDS-only loop. The corrected checker awaits exact-head rerun.
- AI handoff #47634186331 and workflow-size #47634186281 PASS on 5f445391. AP/router #47634186282 PASS. NVRAM audit #47634186278 and Process lifecycle inventory #47634186297 were in progress at last check.
- XY-C1 #47634186261 on 5f445391 and #47633450798 on 7a56680 are in progress; the former is a test-only descendant and the latter validates the MLME display production source.
- Hardware/router L4 NOT VERIFIED.

## Exact first action for the next GPT

Fetch live main and exact-head actions. Confirm corrected Wireless assertions now pass. Then poll XY-C1 #47633450798 and #47634186261; only claim MLME L3 if the source-equivalent #47633450798 has Build XY-C1, TRX verification and artifact upload all PASS. Continue independent caller-backed work rather than waiting.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect live repository state and exact-head CI. Record PENDING→PASS/FAIL only when it changes the active task or next action. If all facts remain accurate, make no checkpoint commit.

# Cross-session execution mandate

One continuous engineering effort across conversations. Recover once, then implement. Use complete Git blobs/tree and one atomic main commit per task, followed by non-forced expected-SHA update. Do not alter backup, ask what to do next, or rewrite history.

Before context exhaustion, finish a safe slice, commit it, inspect exact-SHA Actions and leave the next GPT a concrete first action, commit SHA, test result and CI boundary.
