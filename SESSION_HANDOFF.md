# Current session handoff — 2026-12-03

# Cross-session execution mandate

Before context exhaustion, finish each safe source/test slice in one atomic main commit per logical task, inspect exact-SHA Actions, and perform the mandatory end-of-session accuracy checkpoint. Do not ask the user what to do next or claim tests, firmware verification or hardware validation without evidence.


## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; active branch: `main`.
- Latest source base before this slice: `f0a66da128631c16ded8dbc001fcc25b1d97eaa3` (VPN L2TP ownership/connection-state rollback contract).
- Earlier product rollback additions remain in its ancestry: `48d953dab9e4d8d280a25087670e426974ca9a92` (VPN endpoints) and `a887b73034f09e3f80bb68c53b8b17361ff86ef5` (local-only Shadowsocks restore).
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; unchanged and read-only.
- Use one main-only Git Data transaction per logical slice: all blobs → one tree → one commit with observed parent → `update_ref(force:false, expected_sha:<parent>)`. No branches, PRs or force-push.

## Active task

Serialize the VPN endpoint process/config snapshot with the same lifecycle lock used by VPN start/stop. The lock must be acquired before the snapshot and held through endpoint/residual stop; a failed snapshot must release it and preserve the original error.

## Newest base-SHA validation state

- `48d953dab9e4d8d280a25087670e426974ca9a92`: 46 Actions completed successfully; XY-C1 #47089067977 remained IN_PROGRESS at Build XY-C1. USB storage #47089067581 PASS; NVRAM transaction boundary #47089068173 PASS. No L3 claim until Build, TRX and artifact all complete.
- `85777efb34cbcd13bfdec0b72cc99696780e79eb`: introduced endpoint-ownership-aware L2TP client/server snapshot classification.
- `f0a66da128631c16ded8dbc001fcc25b1d97eaa3`: requires confirmed L2TP client up-callback state; its latest Actions were still pending/in progress at handoff preparation, including Process lifecycle #47090001568, Process inventory #47090001534, NVRAM audit #47090001629 and XY-C1 #47090001555.
- The present change moves the shared VPN lock ahead of the VPN-inclusive background snapshot; exact-SHA CI is pending.



## Latest exact-SHA checkpoint

- Parent 90862 Actions: Wireless #47086848936 PASS; AI handoff #47086848959 PASS; workflow-size guard #47086848888 PASS; MiniUPnP UDP #47086849066 PASS; NFQUEUE SSDP #47086849091 PASS; 802.1x #47086849119 PASS; MiniUPnP select #47086848987 PASS.
- XY-C1 #47086848952 completed host-only; Build, TRX and artifact steps were SKIPPED, not firmware L3.
- Firmware rollback source commit 136ab Process lifecycle #47086021996 PASS, including compiled C selective-restore regression. Initial AI handoff #47086022440 failed for a missing mandatory heading; later descendant #47086326834 PASS.
- Exact source SHA `a887b73034f09e3f80bb68c53b8b17361ff86ef5`: Shadowsocks lifecycle #47088210235 PASS (including the new local-only restore status regression); Process lifecycle #47088209832 PASS (including the firmware snapshot C test); Process inventory #47088209809 PASS. AI docs #47088210129 failed only because this handoff had lost the required `# Cross-session execution mandate` heading; restored in this documentation correction, exact rerun pending.
- XY-C1 #47088210387 is IN_PROGRESS at `Build XY-C1`; TRX verification and artifact upload are still pending. Do not claim L3.




## Recent completed source work

- SQM startup: `27b6610efddb914bae5bcd4eb0deb765bf8d333e` fixes unconditional success after shaper or state-file failure; IFB rollback cleanup uses the selected, discovered or fallback interface.
- SQM stop: `c9daf45d4389ab594f606396c44d3c0bdedf2c02` propagates state-marker unlink failure while retaining idempotent best-effort qdisc/iptables cleanup.
- Shadowsocks optional tunnel: `2a74207ed3ca93adde015eb96142251348ab6224` guards the unshipped legacy `ss-tunnel.sh` helper; ENOENT is inactive, other inspection failures remain fatal.
- Storage checker: `d3ed2b5b6e4933bfbcc641b0017240bd9d2b4940` aligns hotplug static checks with the optional tunnel helper guard.
- Shadowsocks aggregate status: `f60b9336eddb007b3f1250b4b2340ab21e5cd0fd` adds tri-state status; `8a91b4074294f54d8376a6eb374caf0b913f5d32` repairs PID fixture literals.
- Firmware-update rollback now snapshots/restores the Shadowsocks proxy group using tri-state status and a 64-bit service mask; source commit `136abfa70819ed671f96883526dbe3971012ca67` includes that slice. Its exact Process lifecycle regression #47086021996 PASS, including the compiled C snapshot/rollback test. Its AI handoff run #47086022440 FAIL was only because the previous handoff text omitted the exact required heading; descendant `219b2955defdcf0bfc7d2b625dff02cc4b2426eb` restored that heading and AI handoff #47086326834 PASS.
- Wireless VIF shutdown change `219b2955defdcf0bfc7d2b625dff02cc4b2426eb`: the compiled radio state/policy tests passed, but its final legacy source-order assertion failed because it still expected the old `wif_control_success()` call. That stale assertion is corrected in this commit; exact-head rerun is pending.

## Exact-SHA CI evidence known before the current wireless slice

For source tree `8a91b4074294f54d8376a6eb374caf0b913f5d32`:
- Process lifecycle/inventory and Shadowsocks lifecycle checks passed.
- AI handoff documentation contract passed.
- XY-C1 workflow #47085016144 completed successfully but skipped Build/TRX/artifact steps (host-only); this is not L3.
- The earlier source `2a74207...` has target Build/TRX/artifact success; that does not cover later SQM, Shadowsocks or RC firmware-rollback changes.

For descendant `219b2955defdcf0bfc7d2b625dff02cc4b2426eb`:
- Process lifecycle/inventory #47086326902 and #47086326740 PASS; AI handoff #47086326834 PASS.
- Wireless radio #47086326798 FAIL only on the stale source contract, now corrected here.
- XY-C1 #47086327162 is IN_PROGRESS; Build step is running. Require the Build, TRX and artifact steps to complete on one exact source SHA before claiming L3.

## Verification boundary

- L1: local-only rollback status edge case traced to the shell contract; source, shell regression and checked service wrapper are committed in this slice.
- L2: Shadowsocks lifecycle #47088210235 PASS; Process lifecycle #47088209832 PASS; Process inventory #47088209809 PASS. AI handoff #47088210129 failed on the missing cross-session mandate heading, now restored; exact rerun pending.
- L3: current product-source SHA a887 XY-C1 #47088210387 is still building; TRX/artifact not yet verified. Parent 90862 was host-only and skipped Build/TRX/artifact.
- L4: physical router flash/boot and hardware validation NOT VERIFIED.

## Exact first action for the next GPT

1. Inspect exact-SHA Process lifecycle/source-contract, VPN lifecycle, NVRAM transaction-boundary and XY-C1 Actions for this snapshot-lock commit.
2. Verify the source contract enforces acquire-before-snapshot and release-on-snapshot-error; inspect any failures in the job logs and fix them atomically.
3. Inspect parent XY-C1 #47089067977 and the current descendant build. Do not claim L3 unless Build, TRX verification and artifact upload pass on one exact product-source SHA.
4. Continue another evidence-backed RC/service lifecycle defect while unrelated workflows remain pending; keep the backup branch frozen.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.

Before handing work to another GPT:
1. Re-read live `main` and frozen backup refs and record exact SHAs.
2. Inspect Actions for the exact current commit; mark PASS, FAIL and PENDING separately. A host-only run is not a firmware build.
3. Finish a safe source/test slice, inspect failing logs and fix root causes before claiming completion.
4. Keep the active task, first action, CI evidence and verification boundary accurate. Update `dev_log.md` for meaningful source/test work.
5. Do not make no-op documentation commits when checkpoint facts and first action are already accurate.
6. Never claim L3 or physical-router L4 without exact evidence.
7. Use one atomic Git tree and commit per logical slice, followed by a non-forced compare-and-swap update of `main`.
