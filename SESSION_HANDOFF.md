# Cross-session execution mandate

Continue autonomous development on `main`, using one atomic main commit per logical source/test/checker slice. Recover once, then execute. Before context exhaustion, finish the current safe slice and leave an accurate handoff checkpoint. The frozen backup branch is archival and immutable.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`.
- Parent SHA for this checkpoint: `f136062044c0036fb9c47c73511f474293c11923`. Fetch live `main` before every write and use non-forced expected-SHA compare-and-swap.
- Main is the only development branch. Never force-push, create a development branch/PR, or modify the frozen backup.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`.
- PR #1 remains closed and unmerged; its CA trust-store correction is on main at `74b66ff960457379518d13c723c44a3515e6a228`.

## Active task

- Latest main before this follow-up: `050c51a4a977fb3ca46193f01d50e134429e8314`.
- Wireless #52622023073 on exact SHA 050c51a passed the MLME order and APCLI errno aggregate checks, then failed at checker line 513. The checker expected positive equality text for three raw ifconfig errno policy tests, but the actual regression correctly places `!= expected` inside a failure-return condition: `(-1,EACCES) != -EACCES`, `(-1,ENODEV) != 0`, and `(-1,0) != -EIO`. Changed the three static source markers to match actual test syntax. Checker-only; no product C/test change.
- Exact SHA 050c51a PASS: AI handoff #52622023401, 802.1x #52622023142, HTTPD #52622023100 (still running at last poll), MiniUPnP options #52622023244, NFQUEUE #52622023203, network/lease #52622023155, select #52622023033, UDP #52622023099 and SSDP #52622023079. Wireless #52622023073 FAIL only at the raw APCLI errno assertion spelling; verify this new follow-up on its own SHA.
- Concurrent f136: WAN route #52621553175, AI #52621553037, workflow-size #52621553235, HTTPD #52621553104, 802.1x #52621552880 and listed MiniUPnP checks PASS; Process inventory #52621553220 PASS. XY-C1 #52621553025 was still running Build XY-C1 at last inspection; poll terminal result.
- IPv6 product fix remains `427451dd978f811feeb4530c4e04b98cf59d290a`; IPv6 service-type #52620670124 PASS after checker adjustment. f136 corrected downstream WAN/XY source contracts; WAN PASS, XY firmware build pending. Do not claim L3 for 427 until same-source Build/TRX/artifact PASS; hardware L4 NOT VERIFIED.

## Verification boundary

- Exact SHA `050c51a4a977fb3ca46193f01d50e134429e8314`: PASS — AI handoff #52622023401, 802.1x #52622023142, MiniUPnP options #52622023244, NFQUEUE #52622023203, network/lease #52622023155, select #52622023033, UDP #52622023099 and SSDP #52622023079. HTTPD #52622023100 was still in progress. FAIL — Wireless #52622023073 at APCLI raw errno assertion polarity, after MLME ordering passed.
- Exact SHA `f136062044c0036fb9c47c73511f474293c11923`: PASS — WAN route #52621553175, AI #52621553037, workflow-size #52621553235, HTTPD #52621553104, 802.1x #52621552880, MiniUPnP options #52621553527, NFQUEUE #52621553291, select #52621553056, network/lease #52621553032, SSDP #52621553002 and UDP #52621553062, Process inventory #52621553220. XY-C1 #52621553025 remained in progress during Build XY-C1; poll final state.
- Exact IPv6 service-type #52620670124 PASS on descendant `debc7b940bda81ab3761264a52476971739e4d48`; downstream XY source marker at f136 is corrected but firmware run is pending.
- L3 remains evidenced only by older product SHA `c86ccbbe267760d2a9b9b84407f810a07dcacc8c`. The IPv6 fix needs same-source XY-C1 Build/TRX/artifact PASS; physical-router L4 NOT VERIFIED.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains SHA `72f4f157a084f8184b9597ca5bf334b8080e5807`; do not touch.

## Exact first action for the next GPT

1. Verify Wireless and AI handoff Actions for this APCLI raw-errno checker correction's exact main SHA. If Wireless fails again, fix only its first causal source-contract mismatch.
2. Poll f136 XY-C1 #52621553025 and confirm Build, TRX verification, and artifact status for that exact product SHA. Keep L3 claim scoped to verified source only.
3. Continue independent network or wireless source work after closing exact-SHA validation; physical-router L4 remains NOT VERIFIED.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect the live repository state, relevant exact-head Actions, validation boundary, blockers, and exact first action before ending.

## Required execution rules

- One logical source/test/checker slice, one complete Git tree, one atomic main commit.
- Modify source, add meaningful regression coverage, test, commit with non-forced expected-SHA update, then inspect Actions for that exact SHA.
- PENDING does not block independent work. Never fabricate tests, commits, builds, firmware artifacts, or hardware validation.
