# Session Handoff

# Cross-session execution mandate

This repository is one continuing development stream across GPT conversations. Resume from live Git history and this checkpoint; do not restart completed audits or ask the user to choose the next task. Use one atomic main commit per logical source/test slice. For multi-file work, use Git data APIs to create all blobs, one tree, one commit, then move main with a non-forced expected-SHA compare-and-swap. Before context exhaustion, finish the current safe slice, validate its exact SHA as far as Actions permit, and leave an accurate handoff. Do not ask the user what to do next.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`.
- Immediately before this documentation checkpoint, live `main` was `6875ded11889b9c0960f939977ddf82ef9c0f165`. This two-file documentation commit is intended as its direct child; fetch the live ref before any subsequent write and never reuse a stale expected SHA.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`. Read-only; never update.
- Startup protocol, relay records and branch recovery were completed once in this development stream. Do not repeat broad startup recovery.
- PR #1 remains closed/unmerged and stale. Do not advance or delete legacy `work/*` refs.
- Preserve GNU89, MIPS/uClibc ABI, board compatibility, startup ordering, fail-closed behavior and rollback semantics.
- No local firmware build, target MIPS/uClibc runtime test or physical-router test was performed.

## Active task

- Source work in this pass addressed DHCP error propagation: callbacks now preserve separate errno snapshots for route setup, MTU application and retry-marker publication, and the selected errno follows the same precedence as the returned callback status (route > MTU > publish).
- The implementation is in `147c2154f6e4f0a240769885b97d778dbdbd228a`; later commits on main only adjusted source checkers and documentation/log state. The C regression explicitly covers an earlier MTU failure followed by a higher-priority route failure.
- Exact-source firmware validation remains open on source SHA `147c2154f6e4f0a240769885b97d778dbdbd228a`: XY-C1 run #52762037953 is still in `Build XY-C1`; Wireless DBDC run #52762038056 has both JCG-836PRO and JCG-Q10Pro `Cross-build firmware` steps in progress.
- The later XY-C1 run #52762623207 on `6875ded11889b9c0960f939977ddf82ef9c0f165` completed its host-only checks successfully but skipped both firmware build and TRX verification because its own changed-file detector found no production firmware input changes. Do not describe that run as a firmware build pass.
- A PENDING run is not a gate on independent work. Continue another safe, testable source slice while a separate build runs; inspect failures promptly and do not wait idly.

## Completed work in this development pass

### WAN DHCP and ZeroConf errno preservation

- `7a8b68ac53418a4affdf7ca7c8f03228b55ef55b` fixes stale errno handling while reading the fallback WAN netmask.
- `14cf48d328c205a185f8425491fdcf756fbace42` preserves the primary WAN/IPTV interface-apply or address-clear errno across diagnostics and rollback; the source checker and regression test were extended.
- `aece67d6c30585d31044fd54feb7611755e51a45` applies the same primary-errno preservation to ZeroConf WAN/IPTV address application.
- Follow-up checker corrections `9c0c35edcdb2884ce4621fe2138a6f76c10346e1`, `fab5950ab6ebe33d5768844377ebde951f7d98c4`, and `d9f59a9b29a91cf019751c43698026b9820870ac` align diagnostic-order assertions with the actual callback flow and retain the primary error from retry-marker writes.
- `8800af46589fae59c4c30770c17ac27cc653a77d` captures raw negative route/MTU/marker errno before diagnostics; `1369cab823ceb339ef66f19f39fe87f9d1d8a1ef` fixes the IPTV callback-local declaration; `fad33d628ebc9f8f7c61da42a936f5f74d3b17d8` adds the missing route-status policy include to the C regression test.
- `f73ec291b5d0e28549096696c2e5a9ff9d365b9c` ensures the second DHCP callback restores its saved errno after releasing the route-transition snapshot.
- `147c2154f6e4f0a240769885b97d778dbdbd228a` fixes the important status/errno precedence mismatch: separate `route_failure_errno`, `mtu_failure_errno` and `publish_failure_errno` side channels feed `dhcp_bound_callback_errno()`, preserving route > MTU > publish priority instead of accidentally reusing whichever error happened chronologically first. The policy regression covers route-over-MTU, MTU-over-publish, negative errno-style statuses and INT_MIN normalization.

### LAN DHCP route-cleanup rollback

- `c27c5c2c60ed4bd14c3dd7757c5ccc0ae6d0f680` captures the original LAN DHCP route-manifest cleanup errno before logging and best-effort rollback, then restores it before returning. Added a regression case in `lan_dhcp_callback_policy.c` and a source-order contract in `check_lan_dhcp_deconfig.py`.
- `b8ed9dad19128a8f6df5b00723d695b5fa5f49e5` fixes the checker to compare whitespace-normalized source rather than a multi-line spelling.
- `6875ded11889b9c0960f939977ddf82ef9c0f165` avoids shadowing the checker's existing spaced source snapshot with a second compact representation.

### Bridge errno normalization and route-checker follow-ups

- `b0bd0608f6d916bc872333807a4387fdc20de19b` guards bridge status normalization against INT_MIN signed overflow and adds regression assertions for bridge setup and guest-isolation paths.
- `94cfa3b8dd6ddfd5406441d3156224ac3167b19c` and `a82c83404f6b99ec8c2f223d2988159e2ba0922d` align WAN manual-gateway route assertions with intentional errno capture around idempotent route-add normalization.
- No formatting-only or unverified runtime change was made.

## Verification boundary

- Exact SHA `6875ded11889b9c0960f939977ddf82ef9c0f165`:
  - WAN DHCP callback workflow #52762623168: PASS (the policy C regression and the updated DHCP source checker completed successfully).
  - HTTPD authentication/disclosure workflow #52762623173: PASS.
  - XY-C1 workflow #52762623207: host-only job SUCCESS, but `Build XY-C1` and TRX verification were SKIPPED by its production-input detector. This is not a firmware build pass.
- Exact SHA `a82c83404f6b99ec8c2f223d2988159e2ba0922d`:
  - WAN route status #52762436337: PASS.
  - WAN interface teardown #52762436448: PASS.
  - The later commits through `6875ded11889b9c0960f939977ddf82ef9c0f165` did not change the production files exercised by those two checks.
- Exact SHA `c27c5c2c60ed4bd14c3dd7757c5ccc0ae6d0f680`: manual LAN resolver route-failure workflow #52761324411: PASS.
- Earlier failures were real checker defects and were fixed in follow-up commits: the LAN checker initially searched a single-line errno-capture expression although production used a wrapped call; it then shadowed the checker's spaced source snapshot. The fixes are included on current main, and current-head WAN DHCP callback #52762623168 passes.
- Firmware runs still pending on source SHA `147c2154f6e4f0a240769885b97d778dbdbd228a`:
  - XY-C1 #52762037953: `Build XY-C1` in progress; TRX verification pending.
  - Wireless DBDC #52762038056: JCG-836PRO and JCG-Q10Pro `Cross-build firmware` both in progress; RC binary/TRX checks and artifact steps pending.
- Physical WAN/LAN behavior and on-device rollback remain NOT VERIFIED. Never infer hardware success from host or cross-build jobs.

## Exact first action for the next GPT

1. Fetch live `main` and confirm this handoff/log commit is the expected direct child of `6875ded11889b9c0960f939977ddf82ef9c0f165`; confirm the frozen backup is still `72f4f157a084f8184b9597ca5bf334b8080e5807`. Do not repeat the completed startup audit.
2. Poll XY-C1 #52762037953 and Wireless DBDC #52762038056 on source SHA `147c2154f6e4f0a240769885b97d778dbdbd228a`. Inspect the exact failed step/logs or final TRX/artifact verification; repair a real failure with a small source/test commit.
3. Poll the AI handoff documentation workflow for this new docs commit. If those checks or cross-builds remain PENDING, continue an independent safe code slice rather than waiting.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Before ending a session, inspect the live repository/branch state and poll Actions for the latest relevant source SHA. Reconcile any relevant PENDING-to-PASS/FAIL transition and keep the first action accurate. If all checkpoint facts and the first action remain accurate, explicitly conclude the check with no file change and no no-op commit; otherwise update this handoff and `dev_log.md` with verified facts.

## Execution rules

- One logical source/test task per atomic commit. For multi-file work, create all blobs, one complete tree and one commit, then update main using `force:false` and `expected_sha`.
- Never force-push or alter the frozen backup. Do not create commits file-by-file for a multi-file change.
- Never fabricate tests, commits, builds, firmware artifacts or hardware results.
- Continue safe, independent work while CI is PENDING; a pending check is not a stop condition.
- Do not create a no-op commit or documentation-only churn when the live state, verification boundary and first next action are already accurate.
