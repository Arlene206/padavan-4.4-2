## Current repository state

- Current main parent: `5b877e14cc2a6f6c4f2ba49b7733fc3307b8d0d2`. AliDDNS production fix is `ae68adcf725df08ef18308fc9a492b960291e317`, with lifecycle fixture isolation `0ccb81d36e2c9bafa76d89445325fd3741c053a4`, and discovery-status checker correction `5b877e14cc2a6f6c4f2ba49b7733fc3307b8d0d2`. Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`, unchanged.
- AliDDNS run #47668277819 on exact `5b877e1`: shell syntax, signed API, IPv4, IPv6, DNS, custom-script, lifecycle lock, fingerprint, CA bootstrap, boot status and HMAC privacy regressions all PASS. Python source contract failed only because its generic regression marker list still expected the old `AliDDNS fingerprint NVRAM read/write failures...` message; tests now emit separate comparison/post-close persistence and close/write retry messages. THIS COMMIT updates both markers and fixes branch-substring extraction that previously searched for literal backslash-n rather than actual source newlines.
- On exact SHA `5b877e1`, MiniUPnP select #47668277808, UDP #47668277769, NFQUEUE #47668277798, HTTPD #47668277762, AI docs #47668277717 and 802.1x #47668277847 all PASS.
- XY-C1 #47667866384 remains IN_PROGRESS against product-source SHA `ae68adcf725df08ef18308fc9a492b960291e317`. Detector and all preceding host compile/regression steps passed; Build XY-C1 is in progress, TRX verification and artifact upload are pending. No L3 claim on this source.
- Earlier exact product L3 is only `d1d1abbdbcb2368921c83f97a8aae5dfd417c186` (#47663976954; Build/TRX/artifact PASS). Physical-router L4 remains NOT VERIFIED.
- Wireless checked NVRAM radio/guest contracts exact SHA `eede25a60aae20a18e6605ffe145a4ad7e2aa97f`: Wireless #47666770866, AI #47666770897, HTTPD #47666770882, 802.1x #47666770936, NFQUEUE #47666770922, UDP #47666770904, select #47666770923 and workflow-size #47666770944 all PASS. Host-only XY #47666770941 skipped firmware stages.
- AliyunDrive WebDAV source `a67b4cb0d1dba9899ea5fada914f25140d9b50d7` had lifecycle #47642662402 and process inventory #47642662399 PASS, but a new procfs audit identified an untested race: a PID cached as zombie/kernel-thread from one stat snapshot is skipped without rechecking generation and owner. This can falsely conclude ABSENT and allow duplicate keeper launch. First implement a deterministic race regression before changing the production helper.
- Legacy PR #1 is CLOSED/unmerged; all 13 paths reviewed and superseded by ancestor main import `74b66ff960457379518d13c723c44a3515e6a228`; no missing code to port.

## Active task

1. Inspect the exact-head AliDDNS run for THIS COMMIT; require shell suite, updated marker list, and explicit enabled/disabled branch-order checker to PASS.
2. Finish XY-C1 #47667866384 on product source `ae68adcf`: require Build, TRX and artifact upload PASS on same SHA before L3.
3. Prove/fix the AliyunDrive no-userspace PID-reuse skip race with a deterministic shell fixture, source checker and exact-head lifecycle/XY validation.
4. Keep the backup immutable; do not reopen PR #1.

## Verification boundary

- Parent `5b877e14cc2a6f6c4f2ba49b7733fc3307b8d0d2`: all AliDDNS shell regressions PASS, source checker FAIL only on obsolete host-test marker string. THIS COMMIT updates that marker and newline slicing; exact-head rerun pending.
- Parent `5b877e1`: MiniUPnP select/UDP/NFQUEUE, HTTPD, AI docs and 802.1x workflows PASS.
- XY-C1 #47667866384 detector and all pre-build host compile/regression steps PASS; Build running, TRX/artifact pending on product source `ae68adcf`.
- Firmware L3 proven only on `d1d1abb...`; current AliDDNS firmware change requires current XY build/TRX/artifact PASS. Physical L4 NOT VERIFIED.

## Exact first action for the next GPT

Fetch live main and this commit's exact-head AliDDNS run. Confirm the new lifecycle markers and enabled/disabled branch source contracts pass. Inspect XY-C1 #47667866384 through Build, TRX and artifact upload. Then implement the deterministic AliyunDrive no-userspace PID-generation/UID revalidation test and matching fail-closed production helper.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.
Every session MUST perform a handoff checkpoint before ending.
A relevant exact-head Action changing from PENDING to PASS/FAIL is checkpoint information.
If all checkpoint facts and the first action are already accurate, explicitly conclude the check with no file change and no commit.

# Cross-session execution mandate

Each logical task must be one atomic main commit: create all blobs, one complete Git tree, one commit parented by the immediately observed main SHA, then update main non-forcibly with expected-SHA compare-and-swap. Never split a multi-file work into partial commits, force-push, modify the frozen backup, or create a development branch or PR.

Before context exhaustion, finish a safe implementation slice, commit it, inspect exact-SHA tests and Actions, and leave the next GPT an accurate first action, commit SHA, test result and CI status.
