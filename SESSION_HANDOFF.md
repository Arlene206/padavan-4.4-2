# Padavan 4.4 — Session Handoff

# Cross-session execution mandate

Continue the same repository development work across GPT conversations. Recover once, then implement a complete safe slice with one atomic main commit. Before context exhaustion, leave a truthful handoff checkpoint and the exact first action. Do not ask the user what to do next.

## Mandatory handoff checkpoint

Every session MUST inspect live repository state before ending. The checkpoint is mandatory; a document edit is conditional. Preserve an accurate handoff without no-op commits.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`.
- Development branch: `main` only. Never create feature branches or PR detours.
- Frozen backup: `backup/pre-plugin-overhaul-2026-11-14` at `72f4f157a084f8184b9597ca5bf334b8080e5807`; never update, delete or merge it.
- Parent main SHA for this checkpoint: `a8a54a84ab6606ac6e1081187e367a4653745a4c`.
- PCP MAP and PCP PEER deletion are deliberately isolated: MAP owns DNAT/filter removal; PEER owns exact seven-field SNAT tuple and peer metadata removal.

## Active task

1. Verify the PCP PEER external IPv4 preflight change and its sanitizer-backed production-function regression at exact SHA.
2. Build the complete daemon through both `Makefile.linux` (iptables) and `Makefile.linux_nft` (nftables), with PCP PEER enabled. The new `miniupnpd-full-backend-builds` job installs Ubuntu firewall development packages and builds both paths after cleaning their shared object files.
3. Fix real compiler or regression failures using the exact Actions logs. Keep source changes and regressions in small atomic commits.

## Verification boundary

- Production commit `825f8f65c85df9798d49b5da160faec645511401` preflights selected external IPv4 unicast addresses in `CreatePCPPeer_NAT()` before FlowP. It adds a sanitizer-backed production-function test for 0/8, loopback, multicast, class-E reserved and limited-broadcast conntrack endpoints, requiring no FlowP/SNAT/rollback mutation.
- Checker correction `a8a54a84ab6606ac6e1081187e367a4653745a4c` changes the PEER source-order check to match the actual `r = add_peer_redirect_rule2(` call rather than a substring in the explanatory comment.
- On SHA `825f8f65c85df9798d49b5da160faec645511401`, MiniUPnP config run `51519619545` and nft callback run `51519619611` failed on that checker bug; HTTPD and several independent MiniUPnP regressions passed. AI handoff run `51519619602` failed because the then-current handoff omitted the mandatory checkpoint contract.
- On SHA `a8a54a84ab6606ac6e1081187e367a4653745a4c`, MiniUPnP config run `51519830462`, nft callback run `51519830624`, and HTTPD run `51519830573` were still in progress at the last status read. AI handoff run `51519830522` failed for the same missing checkpoint contract; this handoff restores the required headings and phrases. Recheck exact runs rather than carrying parent results forward.
- XY-C1 is not a firmware build unless Build, TRX verification and artifact upload steps actually run. Earlier run `51518578087` was host-only, with those steps skipped. No current firmware artifact or hardware/router L4 result is claimed.

## Exact first action for the next GPT

Fetch live `main` and inspect every push-triggered run for this checkpoint SHA, especially MiniUPnP configuration, nft callback, AI handoff documentation and the new `Build MiniUPnP iptables and nftables daemons` job. Read failed job logs and correct the first causal defect. Confirm both backend executables were produced on the exact SHA. Only then continue with a distinct production issue.

## Commit discipline

- Read `AI_DEVELOPMENT_PROTOCOL.md` if a rule needs clarification; startup recovery has already been completed for this session.
- Create all changed blobs, one complete tree, then one commit with live main as sole parent. Update main with `force:false` and `expected_sha=<observed main SHA>`.
- On an expected-SHA conflict, inspect the new main and reconcile. Never force-push.
- Keep `dev_log.md` newest-first. Do not create no-op or SHA-only commits. Preserve the 20–119 root-log entry window and archive rules.
- Before context exhaustion, perform the mandatory handoff accuracy check; change this file only when checkpoint facts or the exact next action materially change.
