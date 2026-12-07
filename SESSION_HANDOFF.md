# SESSION HANDOFF

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; continue on `main` only. Parent before the ZeroTier no-process route fixture adjustment: `31ee43696f9d8ffb21650843e2ce2202ce694fe2`.
- Completed storage/startup work: `567a1f84` and `828290d9` factory seeding; `a22c14fc` autostart publication; `24adf614` AP script migration race; `d55777f2` executable migration helper; `5677e04e` AdGuardHome default-config no-replace publication; `5f989580` AdGuardHome DNS resolver leaf-only publication/rollback. Do not repeat those audits.
- Direct production `storage_file` callers are Aria2 and Transmission; their path/durability audits are complete.
- Backup branch `backup/pre-plugin-overhaul-2026-11-14` remains frozen at `72f4f157a084f8184b9597ca5bf334b8080e5807`; never modify it. PR #1 is historical, closed and unmerged.
- Multi-file commits require one complete Git tree and one parented commit, then an expected-SHA update of `main` with `force:false`. Never create partial commits or force-push.
- L3 full MIPS/uClibc firmware/TRX and L4 router/mounted-filesystem validation remain NOT VERIFIED.

## Active task

### ZeroTier procfs inventory completeness fail-open

- Prior commit `f3c01055` removed the unchecked `printf | sed` basename pipeline and its exact-SHA ZeroTier lifecycle workflow #47906976653 completed SUCCESS (shell syntax, full lifecycle regression, source/RC checker, WAN-up status checker). The same SHA Process lifecycle inventory #47906976678 completed SUCCESS.
- Follow-up review found a second fail-open: `zerotier_process_pids()` treated a readable `/proc` root containing no non-init PID directories (for example, a partial view exposing only PID 1) as a complete empty inventory and returned success; `zerotier_process_state()` then interpreted that as ABSENT. Add a non-init numeric-directory observation guard; truly empty PID inventory remains UNKNOWN.
- Regression now distinguishes a complete inventory with one unrelated process (legitimate ABSENT) from a PID-1-only view (UNKNOWN). Both `kill_z` and `start_zero` must fail closed in the latter case without signalling or starting.
- Exact SHA `31e59cbd459c70e1ec1db917bbe0271a9b33d6e0`: ZeroTier lifecycle #47907932328 passed shell syntax and the new PID-1-only guards, then failed at graceful TERM stop. The fixture removed its only non-init task, leaving an incomplete synthetic procfs view for the post-stop ABSENT check; no production failure is established.
- Add an unrelated visible task to the graceful TERM and TERM-resistant/SIGKILL fixtures, preserving the explicit PID-1-only UNKNOWN case. No local shell tests ran; the exact-head ZeroTier rerun must validate the correction.
- Exact SHA `e4bcd6451772c8243f953dedec9253ec1a037e20`: follow-up #47908444731 passed graceful TERM and TERM-resistant/SIGKILL, then failed at the configured-launcher status assertion. The unavailable-proc-root test had reset the synthetic procfs to an empty directory; this next fixture must restore a non-init caller task so the inventory is complete and launcher-status propagation can be tested.
- This commit adds that unrelated task only to the configured-launcher fixture; production ZeroTier source remains unchanged. Exact-head rerun is required.
- A further pass over all `test_proc_reset` sites found the later already-absent-route idempotence case also reset procfs to empty before `stop_zero()`. It needs the same unrelated live caller task; without it, the new inventory contract correctly returns UNKNOWN before route cleanup is exercised.
- Add that task only to the route fixture. The `31ee4369` ZeroTier workflow #47908799347 and its siblings were IN_PROGRESS at the latest poll; no result is claimed.

### AliDDNS startup-cleanup PID-reuse hardening

- Source commit `3881a8f96913ec534a31f53deff667ab6e93b6f1` removes raw numeric-`$!` TERM/KILL fallback, revalidating exact keeper argv/UID/start-time and private SID/PGID before each group signal.
- Test-harness follow-ups `c177cd08` and `199b91c6` restore production functions and `scriptfilepath` after the injected PID-reuse fixture. On `3881a8f`, the original PID-reuse assertions passed but the later cooperative-stop fixture failed because the test changed a shared path global. On `c177cd08`, the second attempt still failed for the same un-restored global; `199b91c6` now restores it.
- Exact SHA `199b91c632e963a36fecd873b7177db7ca3f76fd`: AliDDNS signed API #47906769840, Process lifecycle inventory #47906769986 and Process inventory umbrella #47906769793 all completed SUCCESS.
- Do not repeat the keeper stop/group, exact argv/NUL framing, signed transport, CA trust or HMAC audits unless a new exact-head failure demonstrates a defect.

### ZeroTier destination-leaf publication and rollback (earlier slice)

- `69e6859d` applies BusyBox `mv -fT` to staged-file publishers and `ln -fT` to hard-link rollback restore sites; `823c39a0` adds directory-symlink races for private `identity.secret` publish and rollback.
- `1986b6c7` adds BusyBox `mv.c` to the path-filter and static checker; exact ZeroTier run #47904579495 SUCCESS on that SHA.
- Exact SHA `69e6859d`: ZeroTier #47904059594 SUCCESS. Exact SHA `345c6455`: ZeroTier #47904002847 SUCCESS; its XY-C1 host workflow skipped Build/TRX/artifact, so no L3 claim. Exact SHA `823c39a0` still has no ZeroTier run at last query; secret-leaf races remain NOT CI-VERIFIED.

## Exact verification history

- Exact SHA `31ee43696f9d8ffb21650843e2ce2202ce694fe2`: ZeroTier lifecycle #47908799347, Process inventory #47908799209, WAN route #47908799521, AI handoff #47908799397, 802.1x #47908799381, MiniUPnP UDP #47908799598, NFQUEUE #47908799743, select #47908799318 and XY-C1 #47908799415 were IN_PROGRESS at latest poll. No exact-head conclusion yet.
- Exact SHA `e4bcd6451772c8243f953dedec9253ec1a037e20`: ZeroTier lifecycle #47908444731 FAILED at the configured-launcher status assertion after the graceful TERM/SIGKILL cases passed. Root cause is an empty synthetic procfs view after the preceding unavailable-root test reset; this fixture needs an unrelated caller task. Process inventory #47908444713, WAN route #47908444579, AI handoff #47908444959 and MiniUPnP/802.1x siblings passed. XY-C1 #47908444479 was IN_PROGRESS.
- Exact SHA `31e59cbd459c70e1ec1db917bbe0271a9b33d6e0`: ZeroTier lifecycle #47907932328 FAILED at the graceful TERM post-stop inventory; shell syntax and the new PID-1-only cases passed. Process inventory #47907932423, WAN route #47907932314 and AI handoff #47907932432 completed SUCCESS. XY-C1 #47907932528 remained IN_PROGRESS; no L3 claim.
- Exact parent `f3c0105504145f362006f8f92d48e8cbe46c73cc`: ZeroTier #47906976653 and Process inventory #47906976678 both completed SUCCESS. ZeroTier shell syntax, lifecycle regression, source/RC contract and WAN-up status checks all passed. XY-C1 #47906976572 remained IN_PROGRESS at the latest poll; do not claim L3 until Build, TRX verification and artifact upload all pass.
- Exact SHA `199b91c632e963a36fecd873b7177db7ca3f76fd`: AliDDNS signed API #47906769840, Process lifecycle inventory #47906769986 and Process inventory umbrella #47906769793 all completed SUCCESS.
- Exact SHA `c177cd08e28d3677cad81310e1fa13d60a6d05da`: AI handoff, MiniUPnP select/NFQUEUE/UDP, 802.1x, Process lifecycle sibling, HTTPD and Process inventory sibling concluded SUCCESS; AliDDNS #47906153439 FAILED at the later cooperative-stop fixture because `scriptfilepath` remained set to the injected nonmatching target. Process inventory umbrella #47906153453 was still IN_PROGRESS at last poll.
- Exact SHA `3881a8f96913ec534a31f53deff667ab6e93b6f1`: AliDDNS #47905478309 and Process inventory #47905478510 failed at the new fixture teardown; the first PID-reuse assertions passed.
- Exact SHA `1986b6c7b591294a4a4ab4343ee9037b5cef394d`: ZeroTier #47904579495 SUCCESS, validating the BusyBox applet path/filter checker.
- Exact SHA `69e6859d738ceecc81512c8d960c4c773328dbfd`: ZeroTier #47904059594 SUCCESS; XY-C1 #47904059807 last observed IN_PROGRESS.
- Exact SHA `345c645596d317e3a5443c1436b4da2223b5b39e`: ZeroTier #47904002847 SUCCESS; XY-C1 #47904002647 completed workflow SUCCESS but Build/TRX/artifact steps were SKIPPED.
- Exact SHA `823c39a010fc13715f71b335e689604d5ab35f68`: no exact-head ZeroTier run returned; private identity-secret leaf races are NOT CI-VERIFIED.
- Earlier `f8e4b2375d8307baf59710ce03bd7ded2bc457d0`: ZeroTier #47903306579, AI handoff #47903306641 and WAN route #47903306559 SUCCESS; XY-C1 #47903306595 was still IN_PROGRESS at the last poll.
- No local shell regression or firmware/TRX build ran in this connector-only session. L3 MIPS/uClibc firmware/TRX and L4 physical-router/mounted-filesystem remain NOT VERIFIED.

## Verification boundary

- L1/L2 CI validates upstream Linux Aria2 1.37.0 patch application, compilation and the listed host regressions; the cross-link smoke checks that the published MIPS/uClibc toolchain can compile and link the pinned helper API.
- L3 full MIPS/uClibc firmware image/TRX build: NOT VERIFIED. L4 physical router and mounted-filesystem behavior: NOT VERIFIED.
- This implementation is a path-confinement layer, not a complete filesystem sandbox. Pre-existing multiply-linked regular-file leaves are rejected by managed fd7/fd9 read/write opens, metadata queries, and timestamp opens. Timestamp mutation is applied to the validated open inode, not a re-resolved pathname. Concurrent hardlink creation after descriptor validation, privileged mount changes and privileged filesystem replacement races remain outside this slice.

## Exact first action for the next GPT

1. Inspect exact-head Actions for the ZeroTier fixture adjustments. The `31ee4369` run was in progress; this commit also adds an unrelated task to the already-absent-route test, which otherwise starts with an empty fake procfs root.
2. After the ZeroTier rerun passes, continue a distinct open roadmap item; do not repeat the completed PID-basename fix, AliDDNS keeper lifecycle, or storage publication audits.
3. If Actions remain absent, continue independent source work while preserving the ZeroTier slice as unverified. On an actual failing job, inspect the exact log and repair the demonstrated defect.
4. L3 full MIPS/uClibc firmware/TRX and L4 physical-router/mounted-filesystem remain NOT VERIFIED.

# Cross-session execution mandate

Recover once, then execute. Do not repeat completed audits, do not ask what to do next, and do not stop at planning. On PASS continue; on FAIL investigate and repair; on PENDING continue independent work. Never claim local MIPS/uClibc or physical-router validation without corresponding evidence.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Before context exhaustion, inspect live main and the exact-head Actions for the latest commit, then verify that this handoff still names the correct first action and CI state. If those facts remain accurate, make no documentation edit and no no-op commit; otherwise update the checkpoint in the same atomic commit as useful work where possible. Complete this check before context exhaustion.

This work uses one atomic main commit per logical source/test slice. Before context exhaustion, the next GPT must check the new exact-SHA CI and continue independent fixes while unrelated checks are pending.
