# Cross-session execution mandate

Continue on live `main` as the same autonomous developer. Recover repository state once, then implement concrete defects. Each logical task is one atomic main commit: create all required blobs, one complete Git tree and one commit, then update `main` with `expected_sha` and `force=false`. Pending Actions do not block independent work. Never force-push, mutate the frozen backup, create development branches or PRs, publish partial multi-file changes, or claim unobserved results.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; authorized development branch: `main`.
- Parent main SHA for this source/test correction: `004f1a70648e64bbaa88b4133c26cf0fe3e0b231`. WireGuard product-source and lifecycle-test baseline before this correction: `45544a0471877082d2048a13b6227945fedfad24`. Re-fetch live main before every later write.
- Frozen archive: `backup/pre-plugin-overhaul-2026-11-14` at `72f4f157a084f8184b9597ca5bf334b8080e5807`; never modify, recreate, delete, rename or develop from it.
- Other legacy `work/*` refs exist; do not use them. All code, tests, commits and validation remain on `main` only.
- PR #1 is CLOSED and unmerged with a stale head. Its AliDDNS HMAC helper, process-argument privacy regression and CA-bootstrap work are already represented on current main; do not resume development on its head branch.
- Preserve Linux 4.4, MIPS/uClibc, GNU89 and BusyBox ash compatibility.

## Active task

Repair transactional failure handling in `trunk/user/wireguard/wireguard.sh`'s `wg_route_cleanup_mark()`.

The previous implementation refused teardown if another rule had reused either managed priority, but it removed policy rules before attempting default-route deletion. A route-delete failure returned nonzero with wg0, NAT, route and fwmark still present but policy rules removed. Failures deleting a rule or clearing fwmark could also leave partial routing state.

This commit:
- Deletes the managed default route before policy rules; a route-delete failure returns the exact status without changing rules or fwmark.
- Restores the route and all rules already removed by the current attempt if a later rule deletion or fwmark reset fails.
- Logs restoration failures and preserves the original teardown error.
- Extends the lifecycle fixture with injected failures for route deletion (45), primary-rule deletion (46), suppress-rule deletion (47) and fwmark reset (48). Each verifies interface, NAT, fwmark, route and both rules remain/restored; a final retry checks complete teardown.
- Uses the existing WireGuard lifecycle and XY-C1 filters. The latest main commit `004f1a70648e64bbaa88b4133c26cf0fe3e0b231` expands XY-C1 triggers to `trunk/user/wireguard/**` and `trunk/user/wg-quick/**`, so production-source changes in those packages request target-build validation.

## Verification boundary

- Exact-parent product-source/test baseline `45544a0471877082d2048a13b6227945fedfad24`: WireGuard lifecycle/key staging #51948601167 SUCCESS; Process lifecycle inventory #51948601108 SUCCESS; Process fail-closed #51948601164 SUCCESS.
- Documentation-only parent commits `10943722b7059b6e0b689f8b0aea2ec11960ecff` and `51121a71142ca2ef767d57d22b2882d0048bce28` had AI handoff docs failures #51949155302 and #51949468608. Both exact job logs report `current handoff does not require an end-of-session accuracy checkpoint`; this rewrite restores the required explicit checkpoint language and cross-session structure. Newer exact-head checks after XY-C1 trigger expansion were still in progress at takeover.
- This source/test correction triggers WireGuard lifecycle Actions and XY-C1 firmware validation through path filters. Inspect only runs whose `head_sha` exactly matches the resulting main SHA. L2 and L3 remain PENDING/NOT VERIFIED until the exact-SHA regression, Build XY-C1, TRX verification and artifact upload are observed.
- Current source inspection found no CONNMARK save/restore rules, no `src_valid_mark` setup, and no conntrack-cleanup-retry regression. These are separate follow-up tasks and are not claimed implemented.
- No local checkout was available: local `sh -n` and host shell execution are NOT RUN. No MIPS firmware/TRX or physical-router L4 result is claimed.

## Current implementation checkpoint

The cleanup helper validates exact rule ownership before changing state. It deletes the managed route first; if that fails, policy rules and fwmark remain untouched. If a later policy-rule deletion or fwmark reset fails, rollback recreates the route and the rules deleted earlier in the attempt. The triggering status remains the function's return code even if rollback logs an error. The expanded test exercises four independent failure points and a successful retry.

The old exact-parent WireGuard lifecycle PASS did not include all these assertions. The exact current-SHA WireGuard job must execute the expanded suite. XY-C1 now watches both WireGuard-related packages; its Build, TRX verification and artifact upload are required for L3.

## Exact first action for the next GPT

Fetch live `main` and enumerate push Actions by exact `head_sha`. Inspect the WireGuard lifecycle job first and confirm shell syntax, all four teardown failure injections, private-key staging and normal boot integration. Inspect XY-C1 for Build XY-C1, TRX verification and artifact upload on this production-source SHA. Inspect the AI handoff documentation validator and repair any failure from the exact job log. If a relevant run is pending, continue an independent source task; if failed, fix the first causal issue on main. After transactional teardown is verified, continue with the distinct CONNMARK save/restore and `src_valid_mark` compatibility audit.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST compare live main, the product-source/test baseline, exact-head Actions, the validation boundary and the precise next action before ending. If the recorded facts remain accurate, explicitly conclude the checkpoint with no file change and no commit. Update this file only when a resumable fact materially changes; never create a no-op commit solely to synchronize a SHA.

## Before context exhaustion

Finish the current safe atomic slice before handing off. Record the exact commit, actual tests and exact-SHA workflow IDs/statuses. Keep pending and unverified work explicit. Never infer target firmware or hardware success from host tests. Preserve the frozen backup and main-only development rule.
