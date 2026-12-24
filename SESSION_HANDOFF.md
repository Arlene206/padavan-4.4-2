# Padavan 4.4 — Session Handoff

## Current checkpoint

- Repository: `Arlene206/padavan-4.4-2`; development happens on `main` only.
- Parent main SHA for this checkpoint: `2b6e49b596da3261f8f6622e0d6234e777b33d60`.
- Frozen backup: `backup/pre-plugin-overhaul-2026-11-14` at `72f4f157a084f8184b9597ca5bf334b8080e5807`. Immutable: do not update, delete, or merge it.
- The MiniUPnP PCP MAP and PEER teardown paths are intentionally separate. MAP owns DNAT/filter cleanup; PEER uses an exact seven-field tuple API for SNAT and metadata teardown. Preserve that boundary.
- Startup protocol was restored in this session. Do not repeat broad repository audits or old PCP deletion reviews.

## Changes in this checkpoint

- Preflight the selected PCP PEER external IPv4 endpoint with the shared unicast address policy before FlowP mangle rules are installed. The iptables and nft backends already repeat the same full-tuple key validation, but performing it only after FlowP installation required compensation and could leave stale DSCP state if rollback failed.
- Extend the production-function PCP PEER endpoint harness with invalid conntrack external addresses (0/8, loopback, multicast, reserved, and limited broadcast). The regression requires zero FlowP additions, zero SNAT additions, and zero rollback attempts.
- Extend `scripts/check_miniupnpd_pcp_peer_conntrack.py` to enforce the preflight ordering.
- Exact parent config run `51519436474` was still in progress at the last observation; the latest prior failure on parent `a8a452581b414a13d06e94cbe87b6b83676c8494` was a stale TCP xtables source-checker call count, since fixed by `2b6e49b596da3261f8f6622e0d6234e777b33d60`. Verify the new exact-SHA run before claiming PASS.

## Remaining work

1. Inspect MiniUPnP configuration and nft callback Actions for this checkpoint SHA. Fix any real exact-SHA failures by reading their logs; do not weaken source contracts.
2. Add/execute actual full daemon builds for both `Makefile.linux` (iptables) and `Makefile.linux_nft` (nftables), using their required development headers/libraries and isolated clean build steps. The previous XY-C1 run `51518578087` reported host checks only; its firmware build, TRX verification and artifact upload were skipped because no firmware production inputs changed.
3. Only after the above, move to a new independent production defect. No hardware/router L4 result is currently claimed.

## Commit and validation rules

- Read `AI_DEVELOPMENT_PROTOCOL.md` before making further source changes.
- For a multi-file logical task, create all blobs, one complete Git tree based on freshly fetched `main`, one commit with the observed main SHA as its sole parent, then update `main` using `force:false` and `expected_sha=<observed parent>`.
- If the expected-SHA update is rejected, inspect the new main head and reconcile; never force-push.
- No development branches or PR detours. Never modify the frozen backup.
- Keep `dev_log.md` newest-first. Update this handoff only when active state or the exact next action materially changes; no SHA-only follow-up commits.
