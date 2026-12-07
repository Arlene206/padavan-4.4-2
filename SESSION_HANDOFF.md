# SESSION HANDOFF

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; continue on `main` only. Baseline before this identity-secret regression follow-up: `345c645596d317e3a5443c1436b4da2223b5b39e`.
- Completed storage/startup work: `567a1f84` and `828290d9` factory seeding; `a22c14fc` autostart publication; `24adf614` AP script migration race; `d55777f2` executable migration helper; `5677e04e` AdGuardHome default-config no-replace publication; `5f989580` AdGuardHome DNS resolver leaf-only publication/rollback. Do not repeat those audits.
- Direct production `storage_file` callers are Aria2 and Transmission; their path/durability audits are complete.
- Backup branch `backup/pre-plugin-overhaul-2026-11-14` remains frozen at `72f4f157a084f8184b9597ca5bf334b8080e5807`; never modify it. PR #1 is historical, closed and unmerged.
- Multi-file commits require one complete Git tree and one parented commit, then an expected-SHA update of `main` with `force:false`. Never create partial commits or force-push.
- L3 full MIPS/uClibc firmware/TRX and L4 router/mounted-filesystem validation remain NOT VERIFIED.

## Active task

### ZeroTier destination-leaf publication audit

- Additional regression gap found after the prior slice: the directory-symlink races covered `identity.public` publication and restore but not the private `identity.secret` leaf. This follow-up injects a symlink at secret publication (second move) and secret restore (third move after a forced NVRAM commit failure), checking that the old key pair is restored and the external referent remains empty.


- `69e6859d` extends `mv -fT` to every remaining staged file publication and `ln -fT` to every hard-link rollback restore in ZeroTier: planet import/export, firewall and static-route state, Moon signature/JSON, and the identity pair.
- The production BusyBox 1.24 `mv.c` and `ln.c` implementations are both inspected by `check_zerotier_lifecycle.py`; the workflow path filters include the `ln.c` source. The host regression adds a raced symlink-to-directory planet publication and confirms hard-link restore mode never writes into the referent.
- Review caught one over-escaped `printf` format in the new hard-link test fixture. It is corrected to a single `\n`; the checker’s workflow path inventory also now explicitly tracks `coreutils/ln.c`.
- Exact parent `f8e4b2375d8307baf59710ce03bd7ded2bc457d0` Actions query returned zero runs; exact current head `69e6859d738ceecc81512c8d960c4c773328dbfd` also returned zero runs at the last check. No test execution is claimed.
- L3 full MIPS/uClibc firmware/TRX and L4 physical-router/mounted-filesystem validation remain NOT VERIFIED.

- Exact parent `345c645596d317e3a5443c1436b4da2223b5b39e`: exact-head Actions query returned no ZeroTier workflow run; the direct-link fixture correction is not CI-verified.

## Exact verification history

- Exact parent `69e6859d738ceecc81512c8d960c4c773328dbfd`: exact-head Actions query returned zero runs; the follow-up fixture correction has not yet been tested by CI.
- Exact parent `f8e4b2375d8307baf59710ce03bd7ded2bc457d0`: exact-head Actions query returned zero workflow runs; its identity-only `mv -fT` race tests and static checker were not CI-verified.
- Older `c3f987f877b29d285706ecac49be04ee01d23747`: MiniUPnP NFQUEUE/UDP, Process lifecycle, MiniUPnP select and XY-C1 runs eventually completed successfully; AdGuardHome process identity #47901439148 also passed.
- Older `9dc01a1492840da9d458a20029585d7d39e1ad4b`: HTTPD #47900749595, 802.1x #47900917185 and AI handoff #47900917205 ended `startup_failure` with empty job lists; no test steps ran.
- Earlier exact SHA `dbabc53de604ae8a3f6e7f66af9eeb300d995a7e`: NVRAM transaction audit #47900226930 completed SUCCESS with all 25 steps PASS, including raw ioctl/kernel caller audit. WAN route #47900323955 was queued; WAN DHCP callback #47900326468 and AI handoff #47900226989 ended `startup_failure`.
- No local shell regression, full MIPS/uClibc firmware/TRX build, or physical-router test was run in this session.

## Verification boundary

- L1/L2 CI validates upstream Linux Aria2 1.37.0 patch application, compilation and the listed host regressions; the cross-link smoke checks that the published MIPS/uClibc toolchain can compile and link the pinned helper API.
- L3 full MIPS/uClibc firmware image/TRX build: NOT VERIFIED. L4 physical router and mounted-filesystem behavior: NOT VERIFIED.
- This implementation is a path-confinement layer, not a complete filesystem sandbox. Pre-existing multiply-linked regular-file leaves are rejected by managed fd7/fd9 read/write opens, metadata queries, and timestamp opens. Timestamp mutation is applied to the validated open inode, not a re-resolved pathname. Concurrent hardlink creation after descriptor validation, privileged mount changes and privileged filesystem replacement races remain outside this slice.

## Exact first action for the next GPT

1. Inspect live `main` and exact-head Actions for the identity-secret race follow-up. Confirm shell syntax, the full lifecycle suite (public and secret identity publication/rollback races, the planet symlink race and hard-link target guard), source contract, and pinned BusyBox `mv -T`/`ln -T` checks. A missing exact-head run is NOT RUN, not PASS.
2. If no exact-head run appears, record that as unverified rather than PASS; inspect workflow state and continue independent source work while it remains pending.
3. On test failure, inspect the exact failing job log and repair the demonstrated cause. Do not transfer PASS/FAIL between SHAs.
4. L3 full MIPS/uClibc firmware/TRX and L4 physical-router/mounted-filesystem remain NOT VERIFIED.

# Cross-session execution mandate

Recover once, then execute. Do not repeat completed audits, do not ask what to do next, and do not stop at planning. On PASS continue; on FAIL investigate and repair; on PENDING continue independent work. Never claim local MIPS/uClibc or physical-router validation without corresponding evidence.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Before context exhaustion, inspect live main and the exact-head Actions for the latest commit, then verify that this handoff still names the correct first action and CI state. If those facts remain accurate, make no documentation edit and no no-op commit; otherwise update the checkpoint in the same atomic commit as useful work where possible. Complete this check before context exhaustion.

This work uses one atomic main commit per logical source/test slice. Before context exhaustion, the next GPT must check the new exact-SHA CI and continue independent fixes while unrelated checks are pending.
