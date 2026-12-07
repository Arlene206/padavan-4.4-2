# SESSION HANDOFF

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; continue on `main` only. Parent before the ZeroTier procfs PID-scan fail-open hardening: `199b91c632e963a36fecd873b7177db7ca3f76fd`.
- Completed storage/startup work: `567a1f84` and `828290d9` factory seeding; `a22c14fc` autostart publication; `24adf614` AP script migration race; `d55777f2` executable migration helper; `5677e04e` AdGuardHome default-config no-replace publication; `5f989580` AdGuardHome DNS resolver leaf-only publication/rollback. Do not repeat those audits.
- Direct production `storage_file` callers are Aria2 and Transmission; their path/durability audits are complete.
- Backup branch `backup/pre-plugin-overhaul-2026-11-14` remains frozen at `72f4f157a084f8184b9597ca5bf334b8080e5807`; never modify it. PR #1 is historical, closed and unmerged.
- Multi-file commits require one complete Git tree and one parented commit, then an expected-SHA update of `main` with `force:false`. Never create partial commits or force-push.
- L3 full MIPS/uClibc firmware/TRX and L4 router/mounted-filesystem validation remain NOT VERIFIED.

## Active task

### ZeroTier procfs inventory PID-basename fail-open

- Caller-backed defect in `trunk/user/zerotier/zerotier.sh::zerotier_process_pids()`: the scan derived each numeric PID with `printf | sed` but ignored that command's status. If BusyBox `sed` failed, `zt_scan_pid` became empty, the directory was silently skipped, and a complete-looking empty inventory could be returned as ABSENT, permitting duplicate launch or skipping a necessary stop.
- Replace the external pipeline with shell parameter expansion `zt_scan_pid="${zt_proc_dir##*/}"`. This operation cannot fail due to an unavailable helper and preserves the existing numeric validation and tri-state handling.
- Regression makes a valid managed procfs fixture while overriding `sed` to fail, then requires the PID to remain in the process inventory and confirms the helper was never called. Static checker requires parameter expansion and forbids the old sed basename pipeline.
- No local shell test ran in this connector-only session. Inspect exact-SHA ZeroTier lifecycle and Process inventory Actions after commit; absent runs are NOT RUN, not PASS.

### AliDDNS startup-cleanup PID-reuse hardening

- Source commit `3881a8f96913ec534a31f53deff667ab6e93b6f1` removes raw numeric-`$!` TERM/KILL fallback, revalidating exact keeper argv/UID/start-time and private SID/PGID before each group signal.
- Test-harness follow-ups `c177cd08` and `199b91c6` restore production functions and `scriptfilepath` after the injected PID-reuse fixture. On `3881a8f`, the original PID-reuse assertions passed but the later cooperative-stop fixture failed because the test changed a shared path global. On `c177cd08`, the second attempt still failed for the same un-restored global; `199b91c6` now restores it.
- Exact SHA `199b91c632e963a36fecd873b7177db7ca3f76fd`: AliDDNS signed API, Process lifecycle inventory and Process inventory reruns were IN_PROGRESS at the last poll. Other triggered checks were also queued/running; no final PASS/FAIL was recorded yet.
- Do not repeat the keeper stop/group, exact argv/NUL framing, signed transport, CA trust or HMAC audits unless a new exact-head failure demonstrates a defect.

### ZeroTier destination-leaf publication and rollback (earlier slice)

- `69e6859d` applies BusyBox `mv -fT` to staged-file publishers and `ln -fT` to hard-link rollback restore sites; `823c39a0` adds directory-symlink races for private `identity.secret` publish and rollback.
- `1986b6c7` adds BusyBox `mv.c` to the path-filter and static checker; exact ZeroTier run #47904579495 SUCCESS on that SHA.
- Exact SHA `69e6859d`: ZeroTier #47904059594 SUCCESS. Exact SHA `345c6455`: ZeroTier #47904002847 SUCCESS; its XY-C1 host workflow skipped Build/TRX/artifact, so no L3 claim. Exact SHA `823c39a0` still has no ZeroTier run at last query; secret-leaf races remain NOT CI-VERIFIED.

## Exact verification history

- Exact parent `199b91c632e963a36fecd873b7177db7ca3f76fd`: reruns for AliDDNS #47906769840, Process lifecycle inventory #47906769986 and Process inventory #47906769793 were IN_PROGRESS at last poll; no conclusion yet. Exact SHA status must be checked again.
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

1. Inspect exact-head Actions for the new ZeroTier procfs inventory commit and the AliDDNS repair at `199b91c6`. Confirm ZeroTier shell syntax, full lifecycle suite and checker; also poll AliDDNS and both Process inventory runs for the repaired shared-state fixture. Missing exact-SHA runs are NOT RUN, not PASS.
2. Once both reruns pass, continue a distinct open roadmap item. The ZeroTier procfs inventory still derives the PID basename through an unchecked external `sed` pipeline; inspect whether that command failure can be mistaken for an empty inventory.
3. If Actions remain absent, continue independent source work while preserving the ZeroTier slice as unverified. On an actual failing job, inspect the exact log and repair the demonstrated defect.
4. L3 full MIPS/uClibc firmware/TRX and L4 physical-router/mounted-filesystem remain NOT VERIFIED.

# Cross-session execution mandate

Recover once, then execute. Do not repeat completed audits, do not ask what to do next, and do not stop at planning. On PASS continue; on FAIL investigate and repair; on PENDING continue independent work. Never claim local MIPS/uClibc or physical-router validation without corresponding evidence.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Before context exhaustion, inspect live main and the exact-head Actions for the latest commit, then verify that this handoff still names the correct first action and CI state. If those facts remain accurate, make no documentation edit and no no-op commit; otherwise update the checkpoint in the same atomic commit as useful work where possible. Complete this check before context exhaustion.

This work uses one atomic main commit per logical source/test slice. Before context exhaustion, the next GPT must check the new exact-SHA CI and continue independent fixes while unrelated checks are pending.
