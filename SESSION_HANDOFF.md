# Cross-session execution mandate

Continue autonomous development on `main`, using one atomic main commit per logical source/test/checker slice. Recover once, then execute. Before context exhaustion, finish the current safe slice and leave an accurate handoff checkpoint. The frozen backup branch is archival and immutable.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`.
- Parent SHA for this checkpoint: `f136062044c0036fb9c47c73511f474293c11923`. Fetch live `main` before every write and use non-forced expected-SHA compare-and-swap.
- Main is the only development branch. Never force-push, create a development branch/PR, or modify the frozen backup.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`.
- PR #1 remains closed and unmerged; its CA trust-store correction is on main at `74b66ff960457379518d13c723c44a3515e6a228`.

## Active task

- Latest main before this follow-up: `282160acfd4dc479bd9ab57d2bfcbd41c06641c1`.
- Wireless exact SHA #52621697549 passed the updated MLME publication/failure-gate ordering contract and preceding AP/802.1X checks, then failed in `scripts/check_wireless_radio_control_error.py` at line 490. The checker expected positive equality literals `startup_result_with_status(0,-ENODEV)==-ENODEV` and `startup_failure_errno(0,-ENODEV)==ENODEV`; the actual regression deliberately asserts these with `!=` in its failure expression (line 1118–1119), so the CI contract was inverted relative to the C test source. Corrected the two expected source fragments to `!=`. This is checker-only; no production C/test change.
- Exact 282 SHA Actions PASS: AI handoff #52621697484, HTTPD #52621697384, 802.1x #52621697591, MiniUPnP network/lease #52621697634, options #52621697577, UDP #52621697558, NFQUEUE #52621697575, select #52621697554 and SSDP #52621697494. Wireless #52621697549 failed only at the APCLI source-contract equality/inequality mismatch; the new MLME contract itself passed.
- Concurrent f136 checker update runs remain independent: WAN route #52621553175 PASS, AI handoff #52621553037 PASS, workflow-size #52621553235 PASS, remaining listed MiniUPnP/HTTPD/802.1x PASS; XY-C1 #52621553025 and Process inventory #52621553220 were still in progress at last poll. Check their final states.
- IPv6 product order fix remains `427451dd978f811feeb4530c4e04b98cf59d290a`; exact IPv6 service-type run #52620670124 PASS on its checker-corrected descendant. f136 updated downstream XY-C1/WAN route source contracts for the helper sequence. Same-source XY-C1 is not yet confirmed; no firmware L3 claim for 427 until Build/TRX/artifact PASS. Physical-router L4 remains NOT VERIFIED.

## Verification boundary

- Exact SHA `282160acfd4dc479bd9ab57d2bfcbd41c06641c1`: PASS — AI handoff #52621697484, HTTPD #52621697384, 802.1x #52621697591, MiniUPnP network/lease #52621697634, options #52621697577, UDP #52621697558, NFQUEUE #52621697575, select #52621697554 and SSDP #52621697494. FAIL — Wireless #52621697549 at APCLI test source-marker polarity (checker expected `==`; C regression correctly contains `!=` in its fail condition). The preceding MLME order assertions passed.
- Exact SHA `f136062044c0036fb9c47c73511f474293c11923`: WAN route #52621553175, AI #52621553037, workflow-size #52621553235, HTTPD #52621553104, 802.1x #52621552880, MiniUPnP options #52621553527, NFQUEUE #52621553291, select #52621553056, network/lease #52621553032, SSDP #52621553002 and UDP #52621553062 PASS. XY-C1 #52621553025 and Process inventory #52621553220 were pending at last inspection; recheck final status.
- Exact SHA `debc7b940bda81ab3761264a52476971739e4d48`: IPv6 service-type #52620670124 PASS; XY-C1 #52620670132 failed at old reset call expectation, subsequently updated in f136.
- Firmware L3 is verified only at older product SHA `c86ccbbe267760d2a9b9b84407f810a07dcacc8c`. The IPv6 product fix needs same-source XY-C1 Build/TRX/artifact PASS. Physical-router L4 is NOT VERIFIED.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`; untouched.

## Exact first action for the next GPT

1. Inspect Wireless and AI handoff Actions for this APCLI checker correction's exact main SHA. Require both PASS; fix only the first causal assertion if further checker drift is exposed.
2. Poll f136 XY-C1 #52621553025 and Process inventory #52621553220 to terminal state. Confirm the source checker fixes before accepting firmware Build/TRX/artifact evidence.
3. Keep L3 limited to product SHA `c86ccbbe267760d2a9b9b84407f810a07dcacc8c` until a same-source XY-C1 Build/TRX/artifact passes for the IPv6 product fix. Physical-router L4 remains NOT VERIFIED.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect the live repository state, relevant exact-head Actions, validation boundary, blockers, and exact first action before ending.

## Required execution rules

- One logical source/test/checker slice, one complete Git tree, one atomic main commit.
- Modify source, add meaningful regression coverage, test, commit with non-forced expected-SHA update, then inspect Actions for that exact SHA.
- PENDING does not block independent work. Never fabricate tests, commits, builds, firmware artifacts, or hardware validation.
