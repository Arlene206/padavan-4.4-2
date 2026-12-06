# SESSION HANDOFF

## Latest active slice — XUPnPD trusted storage path enforcement

- Live main before this slice: `66c38e33a2d180d837cacd8335cdfc6d8b12888e`.
- `start_xupnpd_locked()` previously checked only that `/etc/storage` was a real directory before root created directories and published Lua config. It did not check the ownership or group/world write permissions of either `/etc` or `/etc/storage`; a writable storage root would let an unprivileged process replace daemon configuration entries. This mirrors the existing Firefly/FRP trusted-parent boundary.
- Added a trusted-directory validator requiring a real directory, expected effective-UID owner, and no group/world write bits. XUPnPD startup now checks `/etc` and `/etc/storage` before any storage mutation. Regression covers foreign-owner expectation, group/world write modes, symlink, file and missing paths; a new GNU89 ASan/UBSan workflow compiles/runs the suite and checks production call ordering.
- Exact current MSD Lite regression #47709960344 passed on source `66c38e33a2d180d837cacd8335cdfc6d8b12888e`. Exact current XY-C1 #47709960156 was still building at last poll: all host checks and input detection passed; Build step 44 IN_PROGRESS, TRX step 45 and artifact upload step 46 PENDING. AI handoff #47709960125 passed.
- No local checkout: XUPnPD GNU89/ASan/UBSan test NOT RUN; this commit triggers its dedicated workflow and the XY-C1 firmware validation due to net.c/helper/test path filters. Physical router L4 remains NOT VERIFIED.
- Exact first action: inspect exact-head XUPnPD storage-trust workflow for sanitizer regression and source-call ordering, then exact-head XY-C1 Build/TRX/artifact. Fix any causal failure; continue a separate caller-backed task while other Actions remain pending.

## Cross-session execution mandate

Recover once, then execute. Use one atomic main commit per logical slice: create all blobs, one complete tree and one commit; update main only with force:false and expected_sha equal to the parent head. Never force-push. Before context exhaustion, close the active safe slice, commit it, and leave an accurate first task with exact SHA/test/CI state for the next session. Do not repeat the completed startup audit.

## Current repository state

- Repository: Arlene206/padavan-4.4-2; parent main before the current atomic slice: `b786639a0b9497539b1302d88c125efa45a5265c`.
- Frozen backup branch `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; unchanged and read-only.
- Root dev_log.md has 60 dated records before this slice and will have 61 after it, below the 120-record rotation threshold.

## Active task

1. P0 — Inspect the exact Samba share-stability workflow and AI handoff Actions for the current main commit. The host regression must prove the hard-linked lock path is rejected before chmod and the 0644 alias target remains unchanged.
2. Check the exact-source XY-C1 run for this RC source change; require Build XY-C1, TRX verification and artifact upload all SUCCESS before recording L3.
3. Poll the older `_eval` XY-C1 run #47708769279 on source SHA `d53e45cc6fe421054667e8fa42165d47957a1e2a`; if still pending, continue an independent source-backed task rather than waiting.
4. Continue only with a distinct confirmed caller-backed defect; keep Actions evidence SHA-specific and the frozen backup read-only.

## Verification boundary

- No local full checkout is available; local GNU89 compilation and test execution for this slice are NOT RUN. The exact Samba GitHub Actions run is the host-verification gate.
- WAN teardown fix `822a448a0ee89b2614fefbae368eb6f7138180e0` has exact WAN teardown #47686180522 PASS and XY-C1 #47686180396 Build/TRX/artifact SUCCESS (L3 for that exact source SHA only).
- The current Samba hard-link guard must receive its own exact-source XY-C1 Build/TRX/artifact SUCCESS to claim L3. Host regression L2 and firmware artifact L3 are separate.
- The `_eval` source SHA `d53e45cc6fe421054667e8fa42165d47957a1e2a` has XY-C1 #47708769279 still IN_PROGRESS at last poll: Build running; TRX and artifact pending.
- Physical router L4 remains NOT VERIFIED.

## Exact first action for the next GPT

Fetch live main (the current commit is the single child of parent `b786639a0b9497539b1302d88c125efa45a5265c`), then inspect its exact-push Samba share-stability run and AI handoff run. Confirm the lock hard-link regression and source contract pass, then check that same commit's XY-C1 Build/TRX/artifact gate. Also poll older `_eval` run #47708769279; do not transfer any SHA's CI result to another commit.

## Verification discipline

Report exact SHA/run evidence only. Never claim a test, build, TRX or artifact upload that did not complete successfully. Do not infer firmware L3/L4 from host-only checks.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Before ending, inspect live main, exact-SHA Actions, root dev-log count and frozen backup SHA. If all facts and the next first action are already accurate, explicitly conclude the checkpoint without another commit.
