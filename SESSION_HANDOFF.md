## Current repository state

- Live main at the start of this correction: 04f764767d70c887d48c291e7bf644aad4ab4da9. The production WDS selector fix is in b8e77570e20f77b503aec49a992c936b4323947b; its all-VIF host regression passed in Wireless #47632337617, and its production source passed XY-C1 Build/TRX/artifact in #47632605309 on e1c9598829175dd731116ad6b4f8bf076d00b4fc.
- Frozen backup backup/pre-plugin-overhaul-2026-11-14 remains 72f4f157a084f8184b9597ca5bf334b8080e5807 and is read-only.
- Main-only development. Use complete Git data trees, one atomic main commit per logical task and a non-forced expected-SHA update. No feature branches, PRs, history rewriting or force pushes.

## Active task

1. The latest seven-VIF aggregate test change expanded the radio snapshot fixture to seven entries and iterates WDS0–WDS3 at indices 3–6. C compilation and runtime passed, but Wireless #47633780093 then failed at a stale Python source assertion that still required the former "main AP down"/"WDS0 active"/four-entry fixture. This commit updates the source contract to the new test and checks every actual 2.4/5 GHz VIF array member.
2. The MLME display fix makes is_radio_on_wl()/is_radio_on_rt() call checked wireless_radio_power_status() and fail closed for read errors. Wireless #47633450791 passed on 7a56680cef167907a6422c32f5e811c8c7427e41, including GNU89 policy runtime, display projection tests and rc.c LED caller contract.
3. The exact production WDS selector XY-C1 #47632605309 has completed PASS: Build, TRX verification and artifact upload all succeeded on source e1c9598829175dd731116ad6b4f8bf076d00b4fc. Artifact #15980399215 is 12,953,769 bytes, SHA-256 be6d4dccbff6e1b931722034f85d6a211df9f9d89eedbbe20cfb1a61a9a03d1e.
4. The MLME display source still awaits target proof: XY-C1 #47633450798 on source 7a56680cef167907a6422c32f5e811c8c7427e41 was IN_PROGRESS at Build; TRX/artifact had not started at last inspection. The current main after 04f7647 changes only host test/workflow/docs, so this run is source-equivalent for production firmware code.
5. Continue independent caller-backed work while the target build is pending. Inspect exact failed steps/logs before any further edit.

## Verification boundary

- Wireless #47633780093 on 04f764767d70c887d48c291e7bf644aad4ab4da9: GNU89 host policy compile/run step PASS; the later source-contract step FAILED solely because its stale assertions described the previous four-entry WDS0 fixture. This correction updates those expectations and adds direct array membership checks. Exact corrected Wireless run pending.
- AI handoff #47633780043 and workflow size #47633780063 PASS on 04f764767d70c887d48c291e7bf644aad4ab4da9.
- Wireless #47633450791 PASS on 7a56680cef167907a6422c32f5e811c8c7427e41 for MLME display/LED source contract and host runtime tests.
- WDS selector L3 VERIFIED: XY-C1 #47632605309 on e1c9598829175dd731116ad6b4f8bf076d00b4fc completed Build/TRX/artifact; artifact #15980399215.
- MLME display source L3 remains pending: XY-C1 #47633450798 on 7a56680cef167907a6422c32f5e811c8c7427e41 at Build at last check. It validates the same production source as current main; the later change is test/workflow/docs only.
- Hardware L4 is NOT VERIFIED. Compatibility target remains Linux 4.4/MIPS/uClibc/GNU89.

## Exact first action for the next GPT

Fetch live main and exact-head push Actions. Confirm the corrected Wireless static contract, GNU89 regression and array membership checks pass. Then inspect XY-C1 #47633450798: Build XY-C1, TRX verification and artifact upload must all pass before marking the MLME display source L3. Continue independent work while any run is pending; do not edit the frozen backup.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect the live repository state and exact-head CI before ending. A relevant exact-head Action changing from PENDING to PASS/FAIL is checkpoint information. If all checkpoint facts and the first action are already accurate, explicitly conclude the check with no file change and no commit. Do not create a no-op commit merely to add a timestamp.

# Cross-session execution mandate

This repository is one continuous cross-conversation development effort. Recover once, then execute. Use Git data APIs to create all blobs, one complete tree and one atomic main commit per logical task. Move main only with a non-forced expected-SHA compare-and-swap. Do not alter the frozen backup. Do not ask the user what to do next.

Before context exhaustion, finish the current safe slice, commit it, inspect exact-SHA Actions and leave the next GPT a concrete first action, commit SHA, test result and CI boundary.
