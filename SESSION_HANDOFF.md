# Current session handoff — 2026-12-03

# Cross-session execution mandate

Before context exhaustion, finish each safe source/test slice in one atomic main commit per logical task, inspect exact-SHA Actions, and perform the mandatory end-of-session accuracy checkpoint. Do not ask the user what to do next or claim tests, firmware verification or hardware validation without evidence.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; active branch: `main`.
- Current main: `c79ddd96e38c99b070406d2f331155ab33ae2288`.
- Latest production-source commit: `646665855420027f129d64ebd679cb6294329ce9`; the c79 descendant changes only checker/workflow files, not firmware source.
- VPN firmware rollback work is layered in this ancestry: `48d953dab9e4d8d280a25087670e426974ca9a92` (VPN endpoint snapshots/restore), `85777efb34cbcd13bfdec0b72cc99696780e79eb` (shared L2TP transport ownership), `f0a66da128631c16ded8dbc001fcc25b1d97eaa3` (confirmed client up-state), `2f0d64ca422bd2b0108f7532a2cba9c63fe01ad6` (lifecycle lock across snapshot/stop), and `646665855420027f129d64ebd679cb6294329ce9` (fail closed when OpenVPN backend is unavailable).
- Checker-only follow-up: `c79ddd96e38c99b070406d2f331155ab33ae2288` updates the process-lifecycle and HTTPD source-order assertions to identify the final lock release, not the earlier error-path unlock.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; unchanged and read-only.
- Use one main-only Git Data transaction per logical slice: all blobs → one tree → one commit with observed parent → `update_ref(force:false, expected_sha:<parent>)`. No branches, PRs or force-push.

## Active task

The VPN firmware rollback slice is implemented. The shared VPN lifecycle lock is acquired before the coherent endpoint snapshots and retained across client/server/residual teardown. On snapshot failure, the lock is released and the original snapshot error is preserved. L2TP snapshot state is endpoint-specific rather than inferred from a shared `xl2tpd` process; the client also requires confirmed `vpnc_state_t`. Builds without the OpenVPN backend classify an enabled OpenVPN profile as UNKNOWN/ENOTSUP instead of falling through to a PPP/PPTP identity check.

The latest checker follow-up corrects only stale test assumptions. The process-lifecycle and HTTPD contracts previously selected the first lock release in the snapshot-error branch; they now select the final normal teardown release with `rindex()`. No production source changed in c79.

## Newest base-SHA validation state

- Source commit `646665855420027f129d64ebd679cb6294329ce9`: VPN server lifecycle #47090533990 PASS; NVRAM transaction-boundary #47090533868 PASS; process inventory #47090533972 PASS; OpenVPN client credential staging #47090533825 PASS; PPP options #47090533965 PASS; DNSMasq #47090533953 PASS; firewall startup #47090533876 PASS; WAN route #47090533874 PASS; AP/router checked-consumer #47090533996 PASS.
- The initial Process lifecycle fail-closed run #47090533832 and HTTPD regression #47090533994 failed on the same stale lock-order source-contract assumption, not on a production compile/runtime result. Checker/workflow correction is commit c79; exact descendant reruns are PASS below.
- XY-C1 #47090533879, job 144197976997, is still building at the `Build XY-C1` step. All preceding host regressions and production-input detection passed; TRX verification and artifact upload remain PENDING. L3 is NOT VERIFIED until all three target steps pass on this same source SHA.
- Exact c79 checker/doc validation: Process lifecycle #47091196516 PASS; HTTPD authentication/security #47091196557 PASS; AI handoff documentation #47091196599 PASS; workflow-size guard #47091196506 PASS.
- Frozen backup remains unchanged at `72f4f157a084f8184b9597ca5bf334b8080e5807`.

## Latest exact-SHA checkpoint

- `48d953dab9e4d8d280a25087670e426974ca9a92`: VPN server lifecycle #47089068119, OpenVPN credential staging #47089067513, NVRAM boundary #47089068173 and Process inventory #47089067770 PASS. XY-C1 #47089067977 remained in progress.
- `85777efb34cbcd13bfdec0b72cc99696780e79eb`: VPN server lifecycle #47089798708, OpenVPN client credential #47089798450, DNSMasq #47089799484 and Process inventory #47089798303 PASS. Other overlapping jobs were cancelled by later descendant pushes; XY-C1 #47089798569 was still building.
- `f0a66da128631c16ded8dbc001fcc25b1d97eaa3`: Process inventory #47090001534/#47090001568 and VPN server lifecycle #47090001530 PASS. NVRAM audit was cancelled by a descendant push; XY-C1 #47090001555 remained in progress.
- `2f0d64ca422bd2b0108f7532a2cba9c63fe01ad6`: Process inventory #47090322750 PASS. The first Process lifecycle, NVRAM and VPN lifecycle runs were superseded/cancelled by the descendant source push; XY-C1 #47090323054 was in progress.
- `646665855420027f129d64ebd679cb6294329ce9`: the source checks listed above passed except the two stale checker assumptions subsequently corrected and rerun on c79. XY-C1 #47090533879 is the current target build checkpoint.
- `c79ddd96e38c99b070406d2f331155ab33ae2288`: all four exact-head runs (Process lifecycle, HTTPD security, AI handoff docs and workflow size) completed PASS.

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

## Exact-SHA checkpoint — 5d4841621a4d9b10f2391e8840b3aa4f13721028

- Current main source/doc checkpoint: 5d4841621a4d9b10f2391e8840b3aa4f13721028; frozen backup: 72f4f157a084f8184b9597ca5bf334b8080e5807 (unchanged).
- Workflows attached to this exact SHA:
- AI handoff documentation contract #47092300180: completed/success.
- 802.1x event-loop signal and descriptor safety #47092300241: completed/success.
- MiniUPnP NFQUEUE SSDP packet framing regression #47092300172: completed/success.
- MiniUPnP UDP datagram receive framing regression #47092300170: completed/success.
- MiniUPnP select descriptor bounds regression #47092300165: completed/success.
- Earlier product-source SHA 646665855420027f129d64ebd679cb6294329ce9 had XY-C1 XY-C1 Firmware Validation #47090533879: completed/success (head 646665855420027f129d64ebd679cb6294329ce9) and NVRAM audit NVRAM transaction boundary audit #47090533868: completed/success (head 646665855420027f129d64ebd679cb6294329ce9). The XY run must complete Build, TRX and artifact on that same source SHA before any L3 claim.
- The VPN lock test correction is test-only: both source contracts now distinguish the snapshot-preflight unlock from the final post-teardown unlock and verify primary errno preservation.

## Verification boundary

- L1/source regression: VPN snapshot ownership/status helpers and the selective restore C regression are included in the Process lifecycle suite; exact checker follow-up #47091196516 PASS.
- L2: source-level VPN lifecycle #47090533990, NVRAM boundary #47090533868, Process inventory #47090533972, OpenVPN credential #47090533825 and PPP options #47090533965 PASS. Earlier Process/HTTPD contract failures were fixed in c79; exact descendant reruns #47091196516 and #47091196557 PASS.
- L3: NOT VERIFIED. XY-C1 #47090533879 is at Build XY-C1; TRX and artifact upload are PENDING on product-source SHA `646665855420027f129d64ebd679cb6294329ce9`. The host-only checks and production-input detector passed, but the target firmware image has not yet been confirmed.
- L4: physical router flash/boot and hardware validation NOT VERIFIED. No local target build or physical-router test was performed in this session.

## Exact first action for the next GPT

1. Review the exact-SHA Actions above; repair any actual failing step, while treating cancellation or superseded pending runs separately from code failures.
2. Resolve the product-source XY-C1 status for SHA 646665855420027f129d64ebd679cb6294329ce9. L3 requires successful Build, TRX verification and artifact upload on one source SHA.
3. Continue the VPN lifecycle audit by checking whether endpoint stop waits synchronously for PPPD up/down callbacks that contend for the lifecycle lock; add a deterministic regression before changing lock policy.
4. Keep the backup branch frozen and continue small source/test/commit/Actions slices.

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
