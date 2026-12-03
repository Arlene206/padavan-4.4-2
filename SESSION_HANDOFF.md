# Current session handoff — 2026-12-03

# Cross-session execution mandate

Before context exhaustion, finish each safe source/test slice in one atomic main commit per logical task, inspect exact-SHA Actions, and perform the mandatory end-of-session accuracy checkpoint. Do not ask the user what to do next or claim tests, commits, builds, firmware artifacts or hardware checks without evidence. Keep work implementation-led, avoid repeating completed audits, and preserve the frozen backup branch.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session must inspect the live main SHA, exact-head Actions, active source/test baseline, remaining risks and the precise first action for the next session. Update this file only when one of those facts materially changes; never create a no-op commit merely to refresh a timestamp.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; active branch: `main`.
- Main parent before this checker repair: `6c5151ca3b2ddd3dd1596f8eed42aea078b170d4`; server cleanup implementation is committed there, with one source-checker signature correction in this commit.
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

The VPN server skipped-down-callback cleanup gap now has a production implementation in this checkpoint. The stop owner reads the complete bounded lease snapshot under lifecycle → lease lock order, idempotently removes each peer's firewall permission and remote-LAN route, and only then deletes the OpenVPN PID fence and lease inventory. The normal PPP down callback also removes its route and firewall permission before pruning the row; any failed side effect retains the row as retry state.

The parser prerequisite landed on parent `c5beec1`: lease rows now expose interface, local address, remote address and peer name. This update adds an all-record cleanup iterator, production stop-owner integration with O_NOFOLLOW/root/regular-file/single-link/private-mode/size validation, and check-before-delete firewall semantics. Partial failures preserve the complete inventory; previously completed effects can be replayed safely.

The deterministic C test models PPPD's 5-second asynchronous child wait versus the VPN lifecycle lock's 10-second wait, then verifies owner replay after one peer's route cleanup fails. The source checker ties that model to the actual `options.c` default, `childwait_end()` SIGTERM, asynchronous IPCP callback and production stop ordering.

Do not relax PID/start-time identity checks, add lockless callback paths, broaden VPN stop sets to WAN PPP, or touch the frozen backup. The separate VPN client split-route cleanup gap remains open.

## Exact-SHA validation state

- Parent `6c5151ca3b2ddd3dd1596f8eed42aea078b170d4`:
  - VPN server lifecycle #47100504788: FAIL. Every C regression before the final source checker passed, including `VPN server lease inventory policy: PASS`. The first causal failure was the checker asking for a K&R function signature without its `void *arg;` declaration; this commit corrects the matcher to the actual PPPD source.
  - AI handoff documentation #47100504586: PASS, including the mandatory checkpoint section repair.
  - XY-C1 Firmware Validation #47100504821: IN_PROGRESS at last check; no Build/TRX/artifact success inferred.
  - HTTPD #47100505420, 802.1x #47100504875, Firewall Startup #47100504737, MiniUPnP UDP #47100504835, NFQUEUE #47100504590, select descriptor #47100504793, AP/router #47100504712, PPP options #47100504644, workflow-size guard #47100505070, and Process lifecycle #47100504855: PASS.
  - NVRAM transaction audit #47100504697 and process inventory/lifecycle fail-closed #47100504785 were still IN_PROGRESS.
- This checker repair is a new exact-head commit. Its VPN workflow and Actions must be checked separately; do not transfer parent VPN FAIL or PASS to the new SHA.
- Firmware L3 is NOT VERIFIED for the server source change until exact-source XY-C1 Build/TRX/artifact finishes successfully.
- No local C test, firmware build or physical router test is claimed.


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

Refresh live `main` and inspect the exact-head VPN workflow for the K&R signature matcher repair. If it passes, continue the independent VPN client stop gap: find all client split-default and remote-LAN route ownership markers and make teardown retry-safe without clearing identity before successful route deletion. Check the outstanding XY-C1 result; do not repeat startup audits or touch the frozen backup.
