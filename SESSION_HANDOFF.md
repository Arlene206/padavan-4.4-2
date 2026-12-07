# SESSION HANDOFF

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; continue on `main` only. Baseline before this AliDDNS startup-cleanup hardening: `5d38c0a6f82c57ce8dd96f42b19d31dfb5510065`.
- Completed storage/startup work: `567a1f84` and `828290d9` factory seeding; `a22c14fc` autostart publication; `24adf614` AP script migration race; `d55777f2` executable migration helper; `5677e04e` AdGuardHome default-config no-replace publication; `5f989580` AdGuardHome DNS resolver leaf-only publication/rollback. Do not repeat those audits.
- Direct production `storage_file` callers are Aria2 and Transmission; their path/durability audits are complete.
- Backup branch `backup/pre-plugin-overhaul-2026-11-14` remains frozen at `72f4f157a084f8184b9597ca5bf334b8080e5807`; never modify it. PR #1 is historical, closed and unmerged.
- Multi-file commits require one complete Git tree and one parented commit, then an expected-SHA update of `main` with `force:false`. Never create partial commits or force-push.
- L3 full MIPS/uClibc firmware/TRX and L4 router/mounted-filesystem validation remain NOT VERIFIED.

## Active task

### AliDDNS startup-cleanup PID-reuse guard

- Caller-backed defect in `trunk/user/aliddns/aliddns.sh::aliddns_start_keeper()`: after the just-launched session helper failed the exact keeper identity check, cleanup fell back to `kill -0 $!` and direct numeric-PID TERM/KILL whenever group isolation could not be proven. If the helper exits and the PID is reused, or procfs reports a different occupant, this can signal an unrelated process.
- This slice removes raw PID fallback signals. Startup cleanup sends TERM/KILL only when exact keeper argv/UID/generation and the dedicated SID/PGID are both revalidated; otherwise it logs and fails closed without signalling.
- New host fixture makes the helper exit, simulates the old numeric PID as still occupied, forces exact argv and session checks to report a different occupant, and requires that no TERM/KILL was sent. Static checker requires both exact checks before each group signal and rejects raw-PID fallback commands.
- No local shell test ran in this connector-only session. Inspect exact-head AliDDNS workflow after commit; absent run means NOT RUN. L3 firmware/TRX and L4 router validation remain NOT VERIFIED.

### ZeroTier destination-leaf publication and rollback (prior slice)

- `69e6859d` changed all remaining ZeroTier staged-file rename sites to BusyBox `mv -fT` and rollback hard-link restore sites to `ln -fT`.
- `345c6455` corrected the direct-link regression printf escape. `823c39a0` added separate directory-symlink races for private `identity.secret` publication and secret rollback restore, including forced NVRAM commit failure and full old key-pair restoration.
- `check_zerotier_lifecycle.py` reads pinned BusyBox `mv.c`/`ln.c` implementations and requires `CONFIG_MV=y` and `CONFIG_LN=y`.
- Exact SHA `f8e4b2375d8307baf59710ce03bd7ded2bc457d0` ZeroTier run #47903306579 SUCCESS, but predates the direct-target conversion.
- Exact SHA `69e6859d738ceecc81512c8d960c4c773328dbfd` ZeroTier run #47904059594 SUCCESS (shell syntax, lifecycle regression, source/RC contract, WAN-up propagation all passed).
- Exact SHA `345c645596d317e3a5443c1436b4da2223b5b39e` ZeroTier run #47904002847 SUCCESS (same substantive steps passed). XY-C1 run #47904002647 completed SUCCESS on this SHA; confirm all jobs/steps before making an L3 claim, and note this is not current production source.
- Exact-head ZeroTier queries for `823c39a0`, `1986b6c7`, and `5d38c0a6` returned no runs. They remain NOT CI-VERIFIED; `823c39a0` adds the private secret-leaf race fixtures.
- A local shallow clone failed because the execution environment could not resolve `github.com`; no local shell tests ran. Full current-source L3 MIPS/uClibc firmware/TRX and L4 physical-router/mounted-filesystem remain NOT VERIFIED.



- `69e6859d` changed all remaining ZeroTier staged-file rename sites to BusyBox `mv -fT` and rollback hard-link restore sites to `ln -fT`.
- `345c6455` corrected the direct-link regression's printf escape. `823c39a0` added separate directory-symlink races for the private `identity.secret` publication and secret rollback restore, including forced NVRAM commit failure and full old key-pair restoration.
- `check_zerotier_lifecycle.py` reads the pinned BusyBox `mv.c`/`ln.c` implementations. This follow-up requires `CONFIG_MV=y` and `CONFIG_LN=y`, and ensures both implementation files are in the checker path inventory and the workflow push/PR path filters.
- Exact SHA `f8e4b2375d8307baf59710ce03bd7ded2bc457d0` later received ZeroTier workflow #47903306579 SUCCESS: shell syntax, the full then-current lifecycle suite, the static source contract and WAN-up status contract all passed. That run predates the broader `mv -fT`/`ln -fT` conversion and secret-leaf race additions; it does not validate descendants.
- Exact-head queries for `69e6859d`, `345c6455`, `823c39a0` and current main `1986b6c7` returned no ZeroTier run at the latest check. Those descendant changes remain NOT CI-VERIFIED. The ZeroTier workflow is active; absence is NOT RUN, not PASS.
- A local shallow clone failed because the execution environment could not resolve `github.com`; no local shell tests ran. L3 full MIPS/uClibc firmware/TRX and L4 router/mounted-filesystem remain NOT VERIFIED.

## Exact verification history

- New commit from this session will be recorded here after the atomic update; inspect exact-head Actions rather than inferring a result from older commits.
- Exact SHA `69e6859d738ceecc81512c8d960c4c773328dbfd`: ZeroTier #47904059594 SUCCESS; all substantive shell syntax, lifecycle, source/RC, and WAN-up steps passed. XY-C1 #47904059807 remained IN_PROGRESS on last poll.
- Exact SHA `345c645596d317e3a5443c1436b4da2223b5b39e`: ZeroTier #47904002847 SUCCESS. XY-C1 #47904002647 completed SUCCESS; a completed workflow alone is not an L3 claim until Build, TRX verification and artifact upload all pass on the same production SHA.
- Exact SHA `823c39a010fc13715f71b335e689604d5ab35f68`: no exact-head workflow run returned; private identity-secret race fixtures remain NOT CI-VERIFIED.
- Exact SHA `1986b6c7b591294a4a4ab4343ee9037b5cef394d`: no exact-head workflow run returned; BusyBox mv path-filter/checker cleanup is NOT CI-VERIFIED.
- Exact current baseline `5d38c0a6f82c57ce8dd96f42b19d31dfb5510065`: no ZeroTier or AI-handoff run returned in exact-head queries.
- Exact SHA `f8e4b2375d8307baf59710ce03bd7ded2bc457d0`: ZeroTier #47903306579, AI handoff #47903306641 and WAN route #47903306559 SUCCESS. XY-C1 #47903306595 was IN_PROGRESS at last check; do not claim L3 from this.
- No local shell regression or local firmware/TRX build was run in this connector-only session. L4 was not run.


- Exact parent `1986b6c7b591294a4a4ab4343ee9037b5cef394d`: exact-head push/commit workflow queries returned zero runs. The `mv.c`/`ln.c` path-filter and enabled-applet checker changes are NOT CI-VERIFIED.
- Exact parent `823c39a010fc13715f71b335e689604d5ab35f68`: exact-head Actions query returned zero runs. The new secret-leaf publication and rollback fixtures plus source contracts have not executed in CI.
- Exact parent `345c645596d317e3a5443c1436b4da2223b5b39e`: exact-head Actions query returned zero runs; the planet publication race and hard-link target guard remained untested by Actions.
- Exact parent `69e6859d738ceecc81512c8d960c4c773328dbfd`: exact-head Actions query returned zero runs.
- Exact source `f8e4b2375d8307baf59710ce03bd7ded2bc457d0`: ZeroTier run #47903306579 SUCCESS (all six substantive steps passed: shell syntax, lifecycle regression, source/RC contracts and WAN-up propagation). AI handoff #47903306641 and WAN route status #47903306559 also SUCCESS. XY-C1 #47903306595 was still IN_PROGRESS at last poll; do not claim firmware L3.
- Older `c3f987f877b29d285706ecac49be04ee01d23747`: MiniUPnP NFQUEUE/UDP, Process lifecycle, MiniUPnP select, XY-C1 and AdGuardHome process-identity regressions eventually completed successfully.
- Older `9dc01a1492840da9d458a20029585d7d39e1ad4b`: HTTPD #47900749595, 802.1x #47900917185 and AI handoff #47900917205 ended `startup_failure` with empty job lists; no test steps ran.
- Earlier exact SHA `dbabc53de604ae8a3f6e7f66af9eeb300d995a7e`: NVRAM transaction audit #47900226930 completed SUCCESS with all 25 steps PASS, including raw ioctl/kernel caller audit. WAN route #47900323955 was queued; WAN DHCP callback #47900326468 and AI handoff #47900226989 ended `startup_failure`.
- No local shell regression, full MIPS/uClibc firmware/TRX build, or physical-router test was run in this session.

## Verification boundary

- L1/L2 CI validates upstream Linux Aria2 1.37.0 patch application, compilation and the listed host regressions; the cross-link smoke checks that the published MIPS/uClibc toolchain can compile and link the pinned helper API.
- L3 full MIPS/uClibc firmware image/TRX build: NOT VERIFIED. L4 physical router and mounted-filesystem behavior: NOT VERIFIED.
- This implementation is a path-confinement layer, not a complete filesystem sandbox. Pre-existing multiply-linked regular-file leaves are rejected by managed fd7/fd9 read/write opens, metadata queries, and timestamp opens. Timestamp mutation is applied to the validated open inode, not a re-resolved pathname. Concurrent hardlink creation after descriptor validation, privileged mount changes and privileged filesystem replacement races remain outside this slice.

## Exact first action for the next GPT

1. Inspect exact-head Actions for the new AliDDNS startup-cleanup commit. Run `aliddns-api-transport.yml`; verify shell syntax, full AliDDNS lifecycle suite (including the PID-reuse no-signal case) and source contract. Missing exact-head run is NOT RUN, not PASS. The last successful ZeroTier L2 run was #47903306579 on older source `f8e4b237`, before the direct-target publisher expansion and secret-key races.
2. Continue the AliDDNS partial audit only with a new caller-backed issue. Existing keeper stop/group, exact argv/NUL framing, signed transport, CA trust and HMAC helper audits are not to be repeated.
3. If Actions remain absent, continue independent source work while preserving the ZeroTier slice as unverified. On an actual failing job, inspect the exact log and repair the demonstrated defect.
4. L3 full MIPS/uClibc firmware/TRX and L4 physical-router/mounted-filesystem remain NOT VERIFIED.

# Cross-session execution mandate

Recover once, then execute. Do not repeat completed audits, do not ask what to do next, and do not stop at planning. On PASS continue; on FAIL investigate and repair; on PENDING continue independent work. Never claim local MIPS/uClibc or physical-router validation without corresponding evidence.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Before context exhaustion, inspect live main and the exact-head Actions for the latest commit, then verify that this handoff still names the correct first action and CI state. If those facts remain accurate, make no documentation edit and no no-op commit; otherwise update the checkpoint in the same atomic commit as useful work where possible. Complete this check before context exhaustion.

This work uses one atomic main commit per logical source/test slice. Before context exhaustion, the next GPT must check the new exact-SHA CI and continue independent fixes while unrelated checks are pending.
