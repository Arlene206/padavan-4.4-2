# Cross-session execution mandate

Continue on live `main` as the same autonomous developer. Recover repository state once, then implement concrete defects. Each logical task is one atomic main commit: create all required blobs, one complete Git tree and one commit, then update `main` with `expected_sha` and `force=false`. Pending Actions do not block independent work. Never force-push, mutate the frozen backup, create development branches or PRs, publish partial multi-file changes, or claim unobserved results.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; authorized development branch: `main`.
- Parent main SHA for this packet-marking source/test slice: `9c55f86e8edf3e9b1f28de1e6080cb6d804e6955`. The preceding transactional policy-route teardown fix is `9c55f86e8edf3e9b1f28de1e6080cb6d804e6955`; earlier route/test baseline is `45544a0471877082d2048a13b6227945fedfad24`. Re-fetch live main before every later write.
- Frozen archive: `backup/pre-plugin-overhaul-2026-11-14` at `72f4f157a084f8184b9597ca5bf334b8080e5807`; never modify, recreate, delete, rename or develop from it.
- Other legacy `work/*` refs exist; do not use them. All code, tests, commits and validation remain on `main` only.
- PR #1 is CLOSED and unmerged with a stale head; its AliDDNS work is already represented on main.

## Active task

The custom startup launcher `trunk/user/wireguard/wireguard.sh` has its own IPv4 full-tunnel fwmark and policy routing path. Do not confuse it with the separate `trunk/user/wg-quick/src/wg-quick.sh` implementation: the latter already has CONNMARK/raw anti-spoof/sysctl behavior, but the custom launcher did not.

The XY-C1 Linux 4.4.198 kernel config explicitly enables `NF_CONNTRACK`, `NF_CONNTRACK_MARK`, `NETFILTER_XT_CONNMARK=y`, `NETFILTER_XT_TARGET_CONNMARK=y`, `NETFILTER_XT_MATCH_ADDRTYPE=y`, `IP_NF_MANGLE=m`, `IP_NF_RAW=m`, and `PROC_SYSCTL=y`. Several other sampled board configs (DIR-878, EA7500 and JCG-AC860M) contain the same relevant options. This slice adds to the custom launcher:
- Raw PREROUTING source-address guard for packets targeting the tunnel's configured IPv4 address from non-local sources.
- UDP POSTROUTING CONNMARK save, scoped to the WireGuard endpoint fwmark, and UDP PREROUTING CONNMARK restore.
- Enable `net.ipv4.conf.all.src_valid_mark=1` via procfs. This global compatibility setting is intentionally left enabled after stop, rather than restoring a possibly shared sysctl to zero.
- Idempotent `iptables -C` checks avoid duplicates. Partial setup rolls back only rules appended by this invocation. Stop removes packet-mark rules before policy-route teardown and restores them if later cleanup fails, keeping the interface and routing retryable.

## Verification boundary

- Exact-source parent SHA `9c55f86e8edf3e9b1f28de1e6080cb6d804e6955`: WireGuard lifecycle/key staging #51949973489 SUCCESS; AI handoff contract #51949973476 SUCCESS; Process inventory #51949973465 SUCCESS; private config staging #51949973466 SUCCESS.
- XY-C1 run #51950874160 on exact source SHA `6636f14284e05a7d62846fd8b58cf89ecfdecd40` FAILED before build: `scripts/check_samba_shared_header.py` found `.github/workflows/xy-c1-firmware-validation.yml` duplicated in its own push-filter list (lines 29 and 183). This commit removes the second occurrence. The new exact-head XY run must pass the contract and proceed through Build/TRX/artifact before L3 can be claimed.
- A historical dev-log statement says CONNMARK and `src_valid_mark` were added. That note describes the separate `wg-quick` code path, not custom `trunk/user/wireguard/wireguard.sh`; this commit addresses the audited custom launcher.
- The old parent's Actions do not validate this packet-marking source/test slice. Current exact-head Actions are pending. No local checkout is available, so no local `sh -n` or manual shell test has run. No MIPS firmware/TRX L3 or physical-router L4 is claimed.

## Current implementation checkpoint

The new helpers parse wg0's IPv4 address, add three exact rules idempotently, set src_valid_mark, and remove only newly appended rules on failed setup. Teardown preflights exact rules, removes restore/save/raw entries, and re-adds earlier removals if a later delete fails. `wg_route_down()` now removes packet-mark rules before routing and restores them if route cleanup fails. The lifecycle suite adds raw/save/restore installation failures and save/raw teardown failures, asserting rollback, retryability and no duplicates.

## Exact first action for the next GPT

Fetch live main and inspect push Actions whose `head_sha` exactly equals the current commit. Prioritize WireGuard lifecycle. Parent SHA `6636f14284e05a7d62846fd8b58cf89ecfdecd40` failed after POSIX syntax passed, with `expected status 0, got 1`; this commit adds failure-only event/state diagnostics to locate the exact failing invocation. Inspect its exact-head run and repair the first causal defect. Check all new address, CONNMARK, sysctl, idempotence and rollback cases. Inspect exact-head XY-C1 and AI handoff docs runs. The preceding XY firmware run failed before build at the unrelated Samba shared-header staging check; inspect the step log and fix its first reproducible cause in an independent atomic commit if it remains broken. If CI is pending, proceed with independent work rather than waiting.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST compare live main, the source/test baseline, exact-head Actions, the validation boundary and the precise next task before ending. If these facts remain accurate, explicitly conclude the checkpoint with no file change and no commit. Update this file only when a resumable fact materially changes; never create a no-op commit solely to synchronize a SHA.

## Before context exhaustion

Finish the current safe atomic slice before handing off. Record exact commit SHA, test evidence and run IDs/head SHAs. Keep pending, failed and unverified checks explicit. Preserve the frozen backup and main-only development rule.
