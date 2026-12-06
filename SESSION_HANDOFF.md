## Current repository state

- Main parent: `4e1d36e2663f99827d266b5162139dccd210b92b`. AliyunDrive no-image PID-reuse source fix is commit `4e1d36e2663f99827d266b5162139dccd210b92b`; exact-head lifecycle shell regression PASS, source-contract step failed due checker-only matching/marker issues. THIS COMMIT corrects both; exact rerun pending.
- Tests run procfs fallback and direct `pidof` path with PID 12345 reporting zombie on first stat read, then live with new starttime on second; both require UNKNOWN after two reads. Production helper revalidates generation, no-image state, UID and generation again before skipping.
- Exact 4e lifecycle #47669132751: shell syntax PASS, QEMU CLI PASS, lifecycle regression PASS, early private-lock PASS; source/RC integration checker FAIL only on the source contract/marker issue. Process inventory #47669132689 and MiniUPnP UDP #47669132697 PASS.
- AliDDNS production fix `ae68adcf725df08ef18308fc9a492b960291e317` separates read-only fingerprint comparison from checked persistence after keeper close. Its XY-C1 #47667866384 is success against exact product SHA `ae68adcf725df08ef18308fc9a492b960291e317`; Build/TRX/artifact outcome must remain verified against job steps before L3.
- AliDDNS checker/docs commit `3c93b86a4bdd5004347ef8d30c79496f586d7011` workflow run states at snapshot: AliyunDrive WebDAV lifecycle stability regression failure. Refresh all exact-head host Actions.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`, unchanged.
- Wireless radio/guest checked NVRAM contracts exact SHA `eede25a60aae20a18e6605ffe145a4ad7e2aa97f`: Wireless #47666770866, AI docs #47666770897, HTTPD #47666770882, 802.1x #47666770936, NFQUEUE #47666770922, UDP #47666770904, select #47666770923 and workflow-size #47666770944 PASS.
- Prior firmware L3 on `d1d1abbdbcb2368921c83f97a8aae5dfd417c186` was Build/TRX/artifact PASS; AliDDNS exact-source XY #47667866384 still requires exact job verification here; AliyunDrive source L3 pending. Physical-router L4 NOT VERIFIED.
- Legacy PR #1 CLOSED/unmerged; its 13 paths, CA bootstrap/HMAC port superseded by ancestor `74b66ff960457379518d13c723c44a3515e6a228`; no missing code to port.

## Active task

1. Inspect exact-head AliyunDrive source-contract rerun for THIS COMMIT; require lifecycle shell and source checker PASS.
2. Inspect same-SHA XY-C1 detection, Build, TRX and artifact upload for AliyunDrive source commit `4e1d36e`; claim L3 only on complete success.
3. Refresh exact-head host runs for `3c93b86a` and confirm AliDDNS XY-C1 #47667866384 Build/TRX/artifact.
4. Continue the next caller-backed reliability issue; preserve backup and PR status.

## Verification boundary

- Parent `4e1d36e2663f99827d266b5162139dccd210b92b`: AliyunDrive syntax/QEMU/lifecycle/early-lock PASS; source checker FAIL due outdated matcher/marker construction. THIS COMMIT is checker-only; exact rerun pending.
- Process inventory and UDP exact-parent Actions PASS.
- AliDDNS XY #47667866384 is success for product source `ae68adcf725df08ef18308fc9a492b960291e317`; check job details and artifact before recording L3.
- AliyunDrive L3 pending; physical router L4 NOT VERIFIED.

## Exact first action for the next GPT

Fetch live main and THIS COMMIT's AliyunDrive lifecycle Action. Confirm source/RC checker passes after normalized callsite matching and marker conjunction repair. Then inspect same-SHA XY-C1 detector, Build, TRX and upload. Refresh the AliDDNS source build and 3c93b86a exact-host runs.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.
Every session MUST perform a handoff checkpoint before ending.
A relevant exact-head Action changing from PENDING to PASS/FAIL is checkpoint information.
If all checkpoint facts and the first action are already accurate, explicitly conclude the check with no file change and no commit.

# Cross-session execution mandate

Each logical task must be one atomic main commit: create all blobs, one complete Git tree, one commit parented by the immediately observed main SHA, then update main non-forcibly with expected-SHA compare-and-swap. Never split a multi-file work into partial commits, force-push, modify the frozen backup, or create a development branch or PR.

Before context exhaustion, finish a safe implementation slice, commit it, inspect exact-SHA tests and Actions, and leave the next GPT an accurate first action, commit SHA, test result and CI status.
