<!-- SESSION-UPDATE-2026-12-11-R16 -->
# 2026-12-11 Session Handoff (R16; SQM QoS failed-start rollback)

# Cross-session execution mandate
- This repository is one continuous development effort across GPT conversations. Recover once, then execute; do not repeat closed audits.
- All engineering changes and commits stay on main. No development branches, pull requests, force-push or changes to the frozen backup.
- Each multi-file logical change uses Git data APIs to create all blobs, one tree, one atomic main commit, followed by a non-forced expected-SHA compare-and-swap of main.
- Before context exhaustion, finish the current safe slice, record exact commit and CI state, and leave the next concrete task. Do not ask the user what to do next.

## Mandatory handoff checkpoint
- Every session must inspect live main, this handoff, the roadmap and relevant exact-head Actions before ending.
- The checkpoint is mandatory; a document edit is conditional.
- If the facts and first action remain accurate, leave the files untouched; do not create no-op commits.

## Current repository state
- Repository: Arlene206/padavan-4.4-2; active development branch: main.
- This checkpoint is the current main commit; fetch live main to obtain its exact SHA before continuing.
- Frozen archival branch backup/pre-plugin-overhaul-2026-11-14 remains at 72f4f157a084f8184b9597ca5bf334b8080e5807. Owner-designated read-only: never modify, delete, rename, recreate, rebase, merge or prune it.
- Startup recovery and the main/backup comparison were already completed in the preceding takeover. Do not repeat the broad startup audit; inspect this handoff, live main and relevant exact-SHA Actions.
- Legacy PR #1 is closed and unmerged. Do not resume it or create another PR.
- No local checkout/compiler test was performed in this environment. Do not claim local compilation or runtime validation.

## Active task
SQM QoS startup/teardown has been hardened across the recent source sequence:
- 72abe897caac965061b44788a6e5e481b7832d3c: checked NVRAM reads preserve backend errors during startup and VLAN-mode selection.
- 3d800790306b503c13046e99944fe256e938f8a7: mode-2 VLAN selector read failures abort before hardware changes.
- 7f1275e588479ec32df7de41314c4fd3b4c0d010 and 00729624f2bced757b0b20611aafdaa40bf4917d: preserve valid disabled VLAN values and repair the regression fixture.
- 015d5e74e9c8a4975d8fcad998c422fafc38d722: hardware-NAT transition failures propagate.
- a5cc2d73788f8e76b75d028178f8bf53f916a8d6: IFB creation failures propagate through all five in-tree profiles.
- 193395f5842805a46d9cdd057db44da05a07933d: failed/unrecognized tc IFB inspection is UNKNOWN and fails closed.
- c7de257ab06a5ebe48e3919937be0a8c4d15be10: qdisc setup failures propagate through all five profiles.
- fd0bc6f65f2b172634f998c55556ae20fc50815f: stop-sqm refuses destructive cleanup when IFB association cannot be verified.
- 58d43cb01b0913775943e3611c7711f366235f9e: iptables wrapper and simple.qos rule-setup errors propagate.
- 3f35f1bcd511257278d9145a7e90fa4a159943b0: diffserv filter installation errors propagate.
- 0320b7dcfe07aace971d0c1801f2f98e27dd0f71: the dual-stack iptables wrapper attempts both IPv4 and IPv6 operations even when the first family fails, while preserving the first error; cleanup now cannot skip IPv6 merely because IPv4 deletion failed.
- This commit closes the matching startup rollback gap: when sqm_start fails before DEV is selected, start-sqm must not ignore a failed get_ifb_associated_with_if() query and fall back to a guessed IFB name. Query failure now skips destructive shaper cleanup, retains the pre-published recovery state, logs the query status and returns the original sqm_start failure status. A successful empty query still permits the deterministic fallback; a DEV explicitly selected by the shaper remains authoritative.
- tests/start_status.sh injects an IFB-query failure (status 46) and proves no guessed-name lookup or cleanup occurs, the recovery marker remains, and the original start status 17 is returned. Existing known-DEV, existing-IFB and successful-empty-query fallback cases remain in the test.

## Verification boundary
- On prior SHA 1ba0f5a1ce1e524e4a6b5591786064eff1191fb8, SQM #48759641764 failed at shell syntax because the initial test insertion split the successful-empty IFB fallback assertion; AI handoff #48759641933 also failed because the R14 handoff omitted the mandatory checkpoint section. The correction on 37c044f00dc943b29425864dac55eaa8572b2cfd rebuilt the test from the complete parent fixture and restored the section.
- AI handoff #48759882266 on 37c044f00dc943b29425864dac55eaa8572b2cfd then failed because the checker requires the exact level-one heading “# Cross-session execution mandate”, the literal “one atomic main commit”, and the exact heading “## Verification boundary”. This checkpoint restores those literals.
- Latest production source SHA 0320b7dcfe07aace971d0c1801f2f98e27dd0f71: SQM lifecycle #48760112187 PASS; Process lifecycle inventory #48760112000 PASS; XY-C1 #48760112027 was IN_PROGRESS at last observation. Build, TRX verification and artifact upload must all PASS on this exact source SHA before L3 is claimed. The docs-only commit in this checkpoint does not change product inputs.
- On parent SHA 3f35f1bcd511257278d9145a7e90fa4a159943b0, exact-SHA SQM regression #48759383040, Process inventory #48759383167 and XY-C1 #48759383078 were IN_PROGRESS at the last poll. The new main commit in this checkpoint changes start-sqm and its regression, so its own exact-SHA SQM, Process inventory and XY-C1 push runs are the required checks.
- The immediately preceding production source SHA 58d43cb01b0913775943e3611c7711f366235f9e had SQM lifecycle regression #48758965465 PASS and Process inventory #48758965477 PASS. Its XY-C1 #48758965482 was IN_PROGRESS (Build active, TRX and artifact pending); do not infer L3 from it.
- An earlier SQM failure is understood: run #48758099039 on fd0bc6f failed in the test harness because profile_start_failure.sh sourced defaults under nounset while SCRIPT was unset. 9a881f4e4afecbc49001ea664d475852a1d22647 disabled nounset around defaults sourcing; bdabda74afe10776c39af9a78e2a13337e153272 set SCRIPT to the current profile. The later SQM run on 58d43 passed. This was a harness failure, not a product-source runtime failure.
- The older storage source slice fa22a4c7dbbe03cf0c4ecf1ea67c32ae302e6405 did pass XY-C1 #48749314912, including Build, TRX and artifact upload. Artifact 16503122717, 13,001,436 bytes, SHA-256 4905be6f760ea9c68ef98d71863a39c13c4714d3bc50ceda30f6dfadd1b02765. L3 is verified for fa22a4c only; later production changes require their own exact-source firmware validation. Physical-router L4 remains NOT VERIFIED.
- No host/local test result is claimed for this session slice until Actions finish. A PENDING run does not block independent safe code work.

## Exact first action for the next GPT
1. Fetch live main and inspect the AI handoff run triggered by this documentation correction. Then check XY-C1 #48760112027 for exact source SHA 0320b7dcfe07aace971d0c1801f2f98e27dd0f71: Build XY-C1, TRX verification and artifact upload must all pass before recording L3.
2. If any workflow fails, inspect the first causal failing step and logs, fix the underlying issue with a focused regression, and push one atomic commit using the latest main SHA as the expected parent.
3. When all checks pass, record L3 only for the exact production source SHA used by the successful Build/TRX/artifact run. Keep physical-router L4 NOT VERIFIED.
4. Continue with a distinct caller-backed P1 item from REFACTOR_ROADMAP.md. Do not repeat completed SQM, BCrelay, storage nested-mount/canonical-path, RC LAN restart, WDS/APCLI/DBDC, WAN6, PID1 setsid or start_services_once()/init_router() audits without new evidence.
5. For each new repair: source → focused regression → one complete Git tree/one atomic commit → non-forced expected-SHA main update → exact-head Actions. A PENDING workflow does not block independent safe work.
6. Perform the mandatory handoff checkpoint at session end. Update SESSION_HANDOFF.md only when facts or the next concrete action materially change.

## Whole-repository status pointer
- REFACTOR_ROADMAP.md remains the module dashboard and priority queue; preserve its complete status matrix and hard size limit.
- dev_log.md is newest-first. This checkpoint adds one record; keep the root log below its 120-entry rotation threshold and hard size limit.
