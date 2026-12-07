# SESSION HANDOFF

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; continue on `main` only. Parent for the current AliDDNS shared-test-state repair: `c177cd08e28d3677cad81310e1fa13d60a6d05da`.
- Completed storage/startup work: `567a1f84` and `828290d9` factory seeding; `a22c14fc` autostart publication; `24adf614` AP script migration race; `d55777f2` executable migration helper; `5677e04e` AdGuardHome default-config no-replace publication; `5f989580` AdGuardHome DNS resolver leaf-only publication/rollback. Do not repeat those audits.
- Direct production `storage_file` callers are Aria2 and Transmission; their path/durability audits are complete.
- Backup branch `backup/pre-plugin-overhaul-2026-11-14` remains frozen at `72f4f157a084f8184b9597ca5bf334b8080e5807`; never modify it. PR #1 is historical, closed and unmerged.
- Multi-file commits require one complete Git tree and one parented commit, then an expected-SHA update of `main` with `force:false`. Never create partial commits or force-push.
- L3 full MIPS/uClibc firmware/TRX and L4 router/mounted-filesystem validation remain NOT VERIFIED.

## Active task

### AliDDNS startup-cleanup PID-reuse guard

- Source fix committed as `3881a8f96913ec534a31f53deff667ab6e93b6f1`: startup cleanup no longer signals a raw numeric `$!` fallback. TERM and KILL each require fresh exact keeper argv/UID/start-time identity plus the private SID/PGID; ambiguous candidates are left untouched.
- The first PID-reuse fixture passed its own no-signal assertion, but changed the shared `scriptfilepath` global to its deliberate non-matching target. The subsequent cooperative-stop regression therefore could not match its fake keeper at line 1495. This follow-up restores `scriptfilepath="$TEST_DIR/aliddns.sh"` after the fixture and requires that cleanup in the static checker (the production helper functions are also re-sourced after mocks are cleared).
- Exact SHA `3881a8f96913ec534a31f53deff667ab6e93b6f1`: AliDDNS #47905478309 FAILED in the later cooperative-stop assertion because the PID-reuse fixture had left `scriptfilepath` pointing at a deliberate non-match; the PID-reuse no-signal assertion itself passed. Process inventory #47905478510 failed at the same embedded AliDDNS fixture. The first follow-up `c177cd08` re-sourced functions but did not restore that global, so AliDDNS #47906153439 failed again at the same cooperative-stop fixture. This commit restores it.
- No local shell run was possible in this connector-only session. L3 firmware/TRX and L4 physical-router/filesystem validation remain NOT VERIFIED.

### ZeroTier destination-leaf publication and rollback (prior slice)

- `69e6859d738ceecc81512c8d960c4c773328dbfd` applies BusyBox `mv -fT` to staged-file publishers and `ln -fT` to hard-link rollback restore sites; `823c39a010fc13715f71b335e689604d5ab35f68` adds directory-symlink races for private `identity.secret` publish and rollback.
- `1986b6c7b591294a4a4ab4343ee9037b5cef394d` adds BusyBox `mv.c` to the path-filter and the static checker; the checker requires `CONFIG_MV=y` and `CONFIG_LN=y`.
- Exact SHA `69e6859d`: ZeroTier #47904059594 SUCCESS; XY-C1 #47904059807 was still IN_PROGRESS at last poll.
- Exact SHA `345c6455`: ZeroTier #47904002847 SUCCESS. XY-C1 #47904002647 ended workflow SUCCESS but the firmware Build, TRX verification and artifact-upload steps were SKIPPED by its host-only detector; this is not an L3 firmware result.
- Exact SHA `1986b6c7`: ZeroTier #47904579495 SUCCESS, validating the BusyBox path-filter/checker cleanup. Exact SHA `823c39a0` still had no ZeroTier run at last query; its secret-leaf race tests remain NOT CI-VERIFIED.
- Earlier `f8e4b237` ZeroTier #47903306579, AI handoff #47903306641 and WAN route #47903306559 completed SUCCESS; its XY-C1 run was still pending at the last recorded poll. These results predate the direct-leaf publisher expansion.

## Exact verification history

- Parent/source `3881a8f96913ec534a31f53deff667ab6e93b6f1`: AI handoff #47905478972, MiniUPnP select #47905478266, MiniUPnP NFQUEUE #47905478225, MiniUPnP UDP #47905478370, 802.1x #47905478249, Process inventory sibling #47905478547, HTTPD #47905478971 all SUCCESS. AliDDNS #47905478309 and Process inventory #47905478510 FAILED at the same AliDDNS test teardown (“aliddns_keeper_pid_matches: not found”); fix is in this follow-up. XY-C1 #47905478203 was IN_PROGRESS at last poll; no Build/TRX/artifact PASS recorded.
- Exact SHA `69e6859d738ceecc81512c8d960c4c773328dbfd`: ZeroTier #47904059594 SUCCESS; XY-C1 #47904059807 last observed IN_PROGRESS.
- Exact SHA `345c645596d317e3a5443c1436b4da2223b5b39e`: ZeroTier #47904002847 SUCCESS; XY-C1 #47904002647 host checks passed but Build/TRX/artifact were SKIPPED.
- Exact SHA `1986b6c7b591294a4a4ab4343ee9037b5cef394d`: ZeroTier #47904579495 SUCCESS.
- Exact SHA `823c39a010fc13715f71b335e689604d5ab35f68`: no exact-head ZeroTier run was returned; private secret-leaf race additions are NOT CI-VERIFIED.
- Earlier `f8e4b2375d8307baf59710ce03bd7ded2bc457d0`: ZeroTier #47903306579, AI handoff #47903306641 and WAN route #47903306559 SUCCESS; XY-C1 #47903306595 was still IN_PROGRESS at the last poll.
- No local shell regression ran in this session. L3 MIPS/uClibc firmware/TRX and L4 physical-router/mounted-filesystem remain NOT VERIFIED.

## Verification boundary

- L1/L2 CI validates upstream Linux Aria2 1.37.0 patch application, compilation and the listed host regressions; the cross-link smoke checks that the published MIPS/uClibc toolchain can compile and link the pinned helper API.
- L3 full MIPS/uClibc firmware image/TRX build: NOT VERIFIED. L4 physical router and mounted-filesystem behavior: NOT VERIFIED.
- This implementation is a path-confinement layer, not a complete filesystem sandbox. Pre-existing multiply-linked regular-file leaves are rejected by managed fd7/fd9 read/write opens, metadata queries, and timestamp opens. Timestamp mutation is applied to the validated open inode, not a re-resolved pathname. Concurrent hardlink creation after descriptor validation, privileged mount changes and privileged filesystem replacement races remain outside this slice.

## Exact first action for the next GPT

1. Inspect exact-head Actions for this AliDDNS shared-test-state repair. Confirm AliDDNS and Process inventory run the lifecycle fixture; all steps must pass, including the PID-reuse no-signal case and the subsequent cooperative-stop test. Missing exact-head runs are NOT RUN, not PASS.
2. Once both reruns pass, continue a distinct open roadmap item. The ZeroTier procfs inventory still derives the PID basename through an unchecked external `sed` pipeline; inspect whether that command failure can be mistaken for an empty inventory.
3. If Actions remain absent, continue independent source work while preserving the ZeroTier slice as unverified. On an actual failing job, inspect the exact log and repair the demonstrated defect.
4. L3 full MIPS/uClibc firmware/TRX and L4 physical-router/mounted-filesystem remain NOT VERIFIED.

# Cross-session execution mandate

Recover once, then execute. Do not repeat completed audits, do not ask what to do next, and do not stop at planning. On PASS continue; on FAIL investigate and repair; on PENDING continue independent work. Never claim local MIPS/uClibc or physical-router validation without corresponding evidence.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Before context exhaustion, inspect live main and the exact-head Actions for the latest commit, then verify that this handoff still names the correct first action and CI state. If those facts remain accurate, make no documentation edit and no no-op commit; otherwise update the checkpoint in the same atomic commit as useful work where possible. Complete this check before context exhaustion.

This work uses one atomic main commit per logical source/test slice. Before context exhaustion, the next GPT must check the new exact-SHA CI and continue independent fixes while unrelated checks are pending.
