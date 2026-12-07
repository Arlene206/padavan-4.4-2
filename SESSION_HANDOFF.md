# SESSION HANDOFF

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; continue on `main` only. Current parent before the ZeroTier identity leaf-publication hardening: `48623cdbb8d74ccf5c024e5bbea8213559052744`.
- Completed storage/startup work: `567a1f84` and `828290d9` factory seeding; `a22c14fc` autostart publication; `24adf614` AP script migration race; `d55777f2` executable migration helper; `5677e04e` AdGuardHome default-config no-replace publication; `5f989580` AdGuardHome DNS resolver leaf-only publication/rollback. Do not repeat those audits.
- Direct production `storage_file` callers are Aria2 and Transmission; their path/durability audits are complete.
- Backup branch `backup/pre-plugin-overhaul-2026-11-14` remains frozen at `72f4f157a084f8184b9597ca5bf334b8080e5807`; never modify it. PR #1 is historical, closed and unmerged.
- Multi-file commits require one complete Git tree and one parented commit, then an expected-SHA update of `main` with `force:false`. Never create partial commits or force-push.
- L3 full MIPS/uClibc firmware/TRX and L4 router/mounted-filesystem validation remain NOT VERIFIED.

## Active task

### ZeroTier identity pair publication and rollback race

- `zerotier_prepare_identity()` stages secret/public keys privately and retains hard-link recovery snapshots, but four file-entry moves used plain `mv -f`: both initial publications and both rollback restores.
- A destination changed to a symlink-to-directory after the preflight checks could cause BusyBox `mv` to treat that symlink as a target directory and place a private identity key inside its referent. The pinned BusyBox 1.24 applet already supports `-T` (direct destination leaf); all four identity moves now use `mv -fT`.
- New deterministic host regressions race the public-key destination to a symlink-to-directory just before publication and just before rollback restoration. Both assert the link is replaced, the target directory remains empty, the old key pair is preserved on rollback, and private staging is cleaned.
- The ZeroTier workflow `.github/workflows/zerotier-lifecycle.yml` runs shell syntax, the full lifecycle suite, and the source/BusyBox contract checker. Verify its exact new-SHA run after commit.
- Parent `48623cdb` AI handoff #4790## Exact verification history

- Exact parent `48623cdbb8d74ccf5c024e5bbea8213559052744`: AI handoff #47900945145 was QUEUED. The documentation-only checkpoint commit did not run source tests.
- Exact parent `c3f987f877b29d285706ecac49be04ee01d23747`: MiniUPnP select #47900915834 and XY-C1 #47900912557 were QUEUED; the AdGuardHome process-identity workflow did not appear in the exact-head Actions query despite its declared test-file path filter, so that fixture correction is still unverified.
- Exact parent `9dc01a1492840da9d458a20029585d7d39e1ad4b`: HTTPD #47900749595, 802.1x #47900917185 and AI handoff #47900917205 ended `startup_failure` with empty job lists; no test steps ran. The WAN6 sixrd/SIT workflow did not appear in that exact-head query.
- Earlier exact SHA `dbabc53de604ae8a3f6e7f66af9eeb300d995a7e`: NVRAM transaction boundary audit #47900226930 completed SUCCESS with all 25 steps PASS, including raw ioctl and kernel NVRAM caller audit. WAN route #47900323955 was QUEUED; WAN DHCP callback #47900326468 and AI handoff #47900226989 ended `startup_failure`.
- The current slice changes ZeroTier identity secret/public publication and rollback to BusyBox `mv -fT`, adds forward/rollback symlink-race regressions, and extends the checker to verify that the pinned BusyBox applet accepts `-T`. Exact new-SHA ZeroTier Actions are required; no local shell run, full firmware/TRX L3 or hardware L4 validation is claimed.

## Verification boundary

- L1/L2 CI validates upstream Linux Aria2 1.37.0 patch application, compilation and the listed host regressions; the cross-link smoke checks that the published MIPS/uClibc toolchain can compile and link the pinned helper API.
- L3 full MIPS/uClibc firmware image/TRX build: NOT VERIFIED. L4 physical router and mounted-filesystem behavior: NOT VERIFIED.
- This implementation is a path-confinement layer, not a complete filesystem sandbox. Pre-existing multiply-linked regular-file leaves are rejected by managed fd7/fd9 read/write opens, metadata queries, and timestamp opens. Timestamp mutation is applied to the validated open inode, not a re-resolved pathname. Concurrent hardlink creation after descriptor validation, privileged mount changes and privileged filesystem replacement races remain outside this slice.

## Exact first action for the next GPT

1. Read live `main` and inspect exact-head Actions for the ZeroTier identity leaf-publication commit. Confirm `.github/workflows/zerotier-lifecycle.yml` executes shell syntax, the lifecycle regression (including both injected directory-symlink races), and the checker proving BusyBox `mv -T` support.
2. If the ZeroTier job fails, inspect its exact job log and fix the demonstrated cause before carrying on. Do not infer results from parent SHAs.
3. Continue a separate caller-backed source defect while other checks are queued; do not repeat completed storage seeding, AP migration, AdGuardHome publication or Aria2/Transmission caller audits.
4. L3 full MIPS/uClibc firmware/TRX and L4 physical-router/mounted-filesystem remain NOT VERIFIED.

# Cross-session execution mandate

Recover once, then execute. Do not repeat completed audits, do not ask what to do next, and do not stop at planning. On PASS continue; on FAIL investigate and repair; on PENDING continue independent work. Never claim local MIPS/uClibc or physical-router validation without corresponding evidence.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Before context exhaustion, inspect live main and the exact-head Actions for the latest commit, then verify that this handoff still names the correct first action and CI state. If those facts remain accurate, make no documentation edit and no no-op commit; otherwise update the checkpoint in the same atomic commit as useful work where possible. Complete this check before context exhaustion.

This work uses one atomic main commit per logical source/test slice. Before context exhaustion, the next GPT must check the new exact-SHA CI and continue independent fixes while unrelated checks are pending.
