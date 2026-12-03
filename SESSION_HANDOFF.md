# Current session handoff — 2026-12-03

# Cross-session execution mandate

Before context exhaustion, finish each safe source/test slice in one atomic main commit per logical task, inspect exact-SHA Actions, and perform the mandatory end-of-session accuracy checkpoint. Do not ask the user what to do next or claim tests, commits, builds, firmware artifacts or hardware checks without evidence. Keep work implementation-led, avoid repeating completed audits, and preserve the frozen backup branch.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session must inspect the live main SHA, exact-head Actions, active source/test baseline, remaining risks and the precise first action for the next session. Update this file only when one of those facts materially changes; never create a no-op commit merely to refresh a timestamp.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; active branch: `main`.
- Main parent before the VPN client route-lease policy foundation: `2cded457d66da0901fc409fa05535b7869fb2c17`; server cleanup and its exact-head VPN checker repair are complete on this ancestor.
- Frozen backup: `backup/pre-plugin-overhaul-2026-11-14` at `72f4f157a084f8184b9597ca5bf334b8080e5807`; it remains unchanged/read-only.
- Main is 3 commits ahead of `8615cf5e08dc5215beb2f87071affea699607e89`. The compare contains only checker/workflow files; the firmware production source tree is unchanged from the successful XY-C1 source run on 8615.
- Recent source commits:
  - `44816ce69c8d726a775745091218daeaad487a9c`: merge initial detect_link LED notification errors into PID 1 boot status; add service-start status regression.
  - `8615cf5e08dc5215beb2f87071affea699607e89`: stop firmware rollback from killing the WAN-owned PPPD process through a broad residual service-name kill; use VPN endpoint ownership.
- Test-only follow-ups:
  - `f2f9b7446dea4469bd628753d8bf48a866aade97`: correct both normalized source-order checks for LED boot status.
  - `0d0b8580fa812f41299b008a95cf338cd440d4ad`: update VPN firmware-stop checker to endpoint-specific teardown.
  - `f0bd0dc03afc5ec1be6260402c190e08cf207341`: align optional-app, detect-internet and HTTPD test contracts with the WAN-PPP-safe endpoint stop design.
- Use one main-only Git Data transaction per logical slice: all blobs → one tree → one commit with the observed parent → `update_ref(force:false, expected_sha:<parent>)`. Never force-push; do not modify the backup branch.

## Active task

VPN client PPP route teardown now uses a versioned exact-route lease at a private volatile path. ip-up first replays any stale lease, builds the lease from checked NVRAM and callback identity, atomically publishes it before adding routes, then applies the exact route tuple. ip-down replays the saved tuple (and journals a reconstructed tuple for a pre-lease legacy session) and only clears vpnc_state_t after all route removals and lease unlink succeed. After PPP teardown, stop-owner repeats the saved deletions before clearing L2TP/client state markers. Partial route cleanup retains the lease for retry; independent route deletions continue after one failure.

The secure file helper uses /tmp/vpnc/route.lease, a pinned no-symlink parent directory, atomic rename/fsync, and owner, regular-file, single-link and 0600-mode checks. Its focused ASan/UBSan regression was added in aa7003523333bda79bdccbd375851ea3b313715c. Production route lease wiring is committed at 3f71ff3c7d3b503a4c5add9ff98a4a2b294e315d. Exact-head VPN lifecycle run #47105232533 failed only at the source checker due to an expected indentation string (C policy/file regressions all passed); its assertion is corrected in this follow-up. Re-run exact SHA, then review restart and firmware rollback interactions.

## Exact-SHA validation state

- Server cleanup base 2cded457d66da0901fc409fa05535b7869fb2c17: VPN lifecycle #47101405411 PASS. The earlier #47100776750 failure was a stale down-callback order contract, corrected by a checker-only descendant.
- AI handoff documentation #47100776327 PASS on the prior documentation ancestor. 802.1x #47100776727, MiniUPnP UDP #47100776329, select descriptor #47100776540 and NFQUEUE #47100776467 PASS.
- Route-policy parser correction `f9574474723f95b10dfd155ccf10c42bd8491ad5`: VPN lifecycle #47103340166 PASS; AP/router #47103340145 PASS; Process inventory #47103340243 PASS. NVRAM audit #47103340172 was still IN_PROGRESS at last poll. The secure file-helper commit is a new exact-head test target; Actions pending.
- The server production delta and new client route integration have no current exact-source XY-C1 Build/TRX/artifact result. L3 is NOT VERIFIED. No local C test, firmware build or physical-router check is claimed.


## Recent completed source work

- PID 1 initial LED notification failures now contribute to the first-error boot status while independent startup stages continue.
- Firmware rollback uses VPN endpoint ownership instead of broad process-name killing, keeping unrelated WAN PPP sessions outside VPN stop sets.
- Lease-record parsing landed on parent `c5beec1`; this commit integrates stop-owner peer cleanup and retry retention.


## Verification boundary

- L1: implementation and source-contract review are included; exact-main Actions are pending.
- L2: the C lease cleanup/retry regression is wired into the VPN lifecycle workflow. No local host C execution is claimed in this connector-only workspace.
- L3: NOT VERIFIED for this source checkpoint. Parent XY-C1 #47098027269 was IN_PROGRESS; earlier L3 evidence on `8615cf5e...` predates these VPN edits.
- L4: physical router flash, boot and runtime behavior remain NOT VERIFIED.


## Exact first action for the next GPT

Refresh live main and inspect the exact-head route-lease C regression. Fix any test failure from its first causal log. Then wire the policy into vpn_client.c: securely publish exact route intent before route adds, replay it in down callback, and replay after PPP stop before DNS/status markers are cleared. Do not touch the frozen backup.
