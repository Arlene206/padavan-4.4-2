## Current repository state

- Current main parent: `3c93b86a4bdd5004347ef8d30c79496f586d7011`. Latest AliDDNS checker/docs commit `3c93b86a4bdd5004347ef8d30c79496f586d7011` refreshed post-close fingerprint regression markers and newline-delimited branch extraction. Its exact-head workflows started as #47668778633 (AI docs), #47668778678 (select), #47668778588 (802.1x), #47668778690 (HTTPD), #47668778662 (AliDDNS), #47668778573 (UDP) and #47668778674 (NFQUEUE); fetch exact final states.
- AliDDNS production fix `ae68adcf725df08ef18308fc9a492b960291e317` separates read-only fingerprint comparison from checked NVRAM persistence after successful old-keeper shutdown. Lifecycle fixture isolation `0ccb81d36e2c9bafa76d89445325fd3741c053a4`; discovery status checker correction `5b877e14cc2a6f6c4f2ba49b7733fc3307b8d0d2`. Do not claim AliDDNS L3 until XY-C1 #47667866384 for exact product SHA ae68 has Build/TRX/artifact PASS; at last poll detector and pre-build host tests passed, Build in progress, TRX/artifact pending.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`, unchanged.
- Wireless checked NVRAM contracts exact SHA `eede25a60aae20a18e6605ffe145a4ad7e2aa97f`: Wireless #47666770866, AI docs #47666770897, HTTPD #47666770882, 802.1x #47666770936, NFQUEUE #47666770922, UDP #47666770904, select #47666770923 and workflow-size #47666770944 PASS. Host-only XY #47666770941 skipped firmware stages because no product files changed.
- Earlier verified firmware L3 remains exact source SHA `d1d1abbdbcb2368921c83f97a8aae5dfd417c186`, run #47663976954 (Build/TRX/artifact PASS). Physical-router L4 NOT VERIFIED.
- AliyunDrive source parent `3c93b86a4bdd5004347ef8d30c79496f586d7011` previously revalidated live process generation/UID/executable before publishing live PIDs, but excluded zombie/kernel-thread snapshots immediately using cached state/flags. A numeric PID reused after that stat could be omitted and make the inventory falsely ABSENT. THIS COMMIT adds `ald_confirm_no_userspace_identity()` to re-read generation, require fresh no-image status, check UID and re-read generation in both procfs fallback and direct pidof paths. New deterministic shell tests make PID 12345 zombie on first stat, then live with new starttime on the second; both paths must return UNKNOWN after two reads.
- Legacy PR #1 is CLOSED/unmerged; all 13 paths and CA/HMAC port reviewed and superseded by ancestor main import `74b66ff960457379518d13c723c44a3515e6a228`; no code remains to port.

## Active task

1. Inspect exact-head AliyunDrive lifecycle shell regression and Python source checker for THIS COMMIT. Require procfs-fallback and pidof no-image PID-reuse regression tests PASS.
2. Inspect matching XY-C1 detector, Build, TRX and artifact upload for THIS exact product-source SHA. Claim L3 only if all Build/TRX/artifact stages PASS.
3. Refresh exact-head AliDDNS/host workflow results for `3c93b86a` and finish AliDDNS XY-C1 #47667866384 against `ae68adcf`.
4. Keep frozen backup unchanged and PR #1 closed.

## Verification boundary

- Parent `3c93b86a4bdd5004347ef8d30c79496f586d7011`: AliDDNS/host runs #47668778633/#47668778662/#47668778573/#47668778674/#47668778678/#47668778690/#47668778588 were in progress at capture; no outcome inferred.
- Prior AliyunDrive lifecycle/process-inventory Actions #47642662402/#47642662399 passed on older source `a67b4cb0d1dba9899ea5fada914f25140d9b50d7`; the new race fix requires fresh exact-head lifecycle and XY-C1 validation.
- AliDDNS XY-C1 #47667866384 remains COMPLETED on source `ae68adcf725df08ef18308fc9a492b960291e317`; detector and pre-build host tests passed, Build running, TRX/artifact pending. No L3 claim.
- Earlier firmware L3 `d1d1abb...` only; physical router L4 NOT VERIFIED.
- PR #1 preservation review complete.

## Exact first action for the next GPT

Fetch live main and inspect THIS COMMIT's AliyunDrive lifecycle run and logs. Confirm both deterministic no-image PID-reuse cases and Python source contract pass. Inspect XY-C1 detector, Build, TRX and artifact upload for this exact product SHA. Refresh the exact-head runs from `3c93b86a` and resolve AliDDNS build #47667866384.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.
Every session MUST perform a handoff checkpoint before ending.
A relevant exact-head Action changing from PENDING to PASS/FAIL is checkpoint information.
If all checkpoint facts and the first action are already accurate, explicitly conclude the check with no file change and no commit.

# Cross-session execution mandate

Each logical task must be one atomic main commit: create all blobs, one complete Git tree, one commit parented by the immediately observed main SHA, then update main non-forcibly with expected-SHA compare-and-swap. Never split multi-file work into partial commits, force-push, modify the frozen backup, or create a development branch or PR.

Before context exhaustion, finish a safe implementation slice, commit it, inspect exact-SHA tests and Actions, and leave the next GPT an accurate first action, commit SHA, test result and CI status.
