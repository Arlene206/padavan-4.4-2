# SESSION HANDOFF

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; continue on `main` only. Current parent before the ZeroTier identity leaf-publication hardening: `48623cdbb8d74ccf5c024e5bbea8213559052744`.
- Completed storage/startup work: `567a1f84` and `828290d9` factory seeding; `a22c14fc` autostart publication; `24adf614` AP script migration race; `d55777f2` executable migration helper; `5677e04e` AdGuardHome default-config no-replace publication; `5f989580` AdGuardHome DNS resolver leaf-only publication/rollback. Do not repeat those audits.
- Direct production `storage_file` callers are Aria2 and Transmission; their path/durability audits are complete.
- Backup branch `backup/pre-plugin-overhaul-2026-11-14` remains frozen at `72f4f157a084f8184b9597ca5bf334b8080e5807`; never modify it. PR #1 is historical, closed and unmerged.
- Multi-file commits require one complete Git tree and one parented commit, then an expected-SHA update of `main` with `force:false`. Never create partial commits or force-push.
- L3 full MIPS/uClibc firmware/TRX and L4 router/mounted-filesystem validation remain NOT VERIFIED.

## Active task

### ZeroTier staged-file destination and rollback leaf confinement

- The previous slice `f8e4b2375d8307baf59710ce03bd7ded2bc457d0` hardened `identity.secret`/`identity.public` publish and restore paths with BusyBox `mv -fT` plus injected publication/rollback races.
- The audit then found the same symlink-to-directory destination race in the remaining ZeroTier staged publishers: NVRAM/uploaded planet files, firewall and static-route checkpoints, and Moon JSON/signature files. Their rollback hard-link restores had the equivalent directory-target issue.
- This slice applies `mv -fT` to every remaining file publication and `ln -fT` to every rollback hard-link restore. The target BusyBox 1.24 applets are source-checked for their `-T` behavior. A second injected planet publication race exercises the shared move semantics; the lifecycle suite also checks hard-link direct-target behavior.
- Exact parent `f8e4b237` Actions query returned zero runs; no test execution was observed. This slice's ZeroTier workflow path filters include both shell/checker files and the pinned BusyBox `ln.c` source so the full host regression and source contract are triggered.
- L3 full MIPS/uClibc firmware/TRX and L4 physical-router/mounted-filesystem validation remain NOT VERIFIED.

## Exact verification history

- Exact parent `f8e4b2375d8307baf59710ce03bd7ded2bc457d0`: exact-head Actions query returned zero workflow runs; ZeroTier changes from that SHA were not CI-verified.
- Older `c3f987f877b29d285706ecac49be04ee01d23747`: MiniUPnP NFQUEUE/UDP and Process lifecycle jobs #47901439337/#47901439058/#47901439054, MiniUPnP select #47900915834 and XY-C1 #47900912557 were in progress at the last recorded inspection. The AdGuardHome process-identity workflow did not appear in that exact-head query.
- Older `9dc01a1492840da9d458a20029585d7d39e1ad4b`: HTTPD #47900749595, 802.1x #47900917185 and AI handoff #47900917205 ended `startup_failure` with empty job lists; no test steps ran.
- Earlier exact SHA `dbabc53de604ae8a3f6e7f66af9eeb300d995a7e`: NVRAM transaction audit #47900226930 completed SUCCESS with all 25 steps PASS, including raw ioctl/kernel caller audit. WAN route #47900323955 was queued; WAN DHCP callback #47900326468 and AI handoff #47900226989 ended `startup_failure`.
- No local shell regression, full MIPS/uClibc firmware/TRX build, or physical-router test was run in this session.

## Verification boundary

- L1/L2 CI validates upstream Linux Aria2 1.37.0 patch application, compilation and the listed host regressions; the cross-link smoke checks that the published MIPS/uClibc toolchain can compile and link the pinned helper API.
- L3 full MIPS/uClibc firmware image/TRX build: NOT VERIFIED. L4 physical router and mounted-filesystem behavior: NOT VERIFIED.
- This implementation is a path-confinement layer, not a complete filesystem sandbox. Pre-existing multiply-linked regular-file leaves are rejected by managed fd7/fd9 read/write opens, metadata queries, and timestamp opens. Timestamp mutation is applied to the validated open inode, not a re-resolved pathname. Concurrent hardlink creation after descriptor validation, privileged mount changes and privileged filesystem replacement races remain outside this slice.

## Exact first action for the next GPT

1. Inspect live `main` and exact-head Actions for the current ZeroTier leaf-confinement commit. Confirm the workflow runs shell syntax, the complete lifecycle regression (including identity and planet symlink races), the static source contract, and the pinned BusyBox `mv -T`/`ln -T` checks.
2. On a test failure, inspect the exact failing job log and fix only the demonstrated cause; do not transfer PASS/FAIL status between SHAs.
3. Continue a separate caller-backed source defect while Actions are pending. Do not repeat completed storage seeding, AP migration, AdGuardHome publication, or Aria2/Transmission caller audits.
4. L3 full MIPS/uClibc firmware/TRX and L4 physical-router/mounted-filesystem remain NOT VERIFIED.

# Cross-session execution mandate

Recover once, then execute. Do not repeat completed audits, do not ask what to do next, and do not stop at planning. On PASS continue; on FAIL investigate and repair; on PENDING continue independent work. Never claim local MIPS/uClibc or physical-router validation without corresponding evidence.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Before context exhaustion, inspect live main and the exact-head Actions for the latest commit, then verify that this handoff still names the correct first action and CI state. If those facts remain accurate, make no documentation edit and no no-op commit; otherwise update the checkpoint in the same atomic commit as useful work where possible. Complete this check before context exhaustion.

This work uses one atomic main commit per logical source/test slice. Before context exhaustion, the next GPT must check the new exact-SHA CI and continue independent fixes while unrelated checks are pending.
