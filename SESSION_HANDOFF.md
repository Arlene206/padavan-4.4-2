# Padavan 4.4 — Session Handoff

## Current checkpoint

- Repository: `Arlene206/padavan-4.4-2`; continue on `main` only.
- Parent main SHA for this checkpoint: `825f8f65c85df9798d49b5da160faec645511401`.
- Frozen backup: `backup/pre-plugin-overhaul-2026-11-14` at `72f4f157a084f8184b9597ca5bf334b8080e5807`; never update, delete or merge it.
- MAP and PCP PEER teardown remain intentionally isolated. MAP deletes DNAT/filter; PEER teardown owns exact SNAT + full tuple metadata.
- Startup protocol was recovered once this session. Don't repeat completed general audits.

## Last source change

Commit `825f8f65c85df9798d49b5da160faec645511401` added selected external IPv4 unicast preflight in `CreatePCPPeer_NAT()` before FlowP setup and added a sanitizer-backed production-function regression over non-unicast conntrack endpoints (0/8, loopback, multicast, class-E reserved, limited broadcast). It also extended the PCP PEER source checker and regression workflow path coverage.

## Exact-SHA CI findings

- SHA `825f8f65c85df9798d49b5da160faec645511401` MiniUPnP config run `51519619545` was still in progress at last inspection; its C regression harness had reached the PCP PEER tuple policy test. Recheck its final state, but note it may have been superseded by the workflow-contract correction below.
- Same SHA nft callback run `51519619611` failed at `scripts/check_miniupnpd_pcp_peer_conntrack.py` line 155. The external-IP guard assertions passed; a pre-existing FlowP ordering assertion used `peer.index("add_peer_redirect_rule2(")`, which selected the string inside the explanatory comment rather than the actual call. This checkpoint narrows it to `peer.index("r = add_peer_redirect_rule2(")`. No production failure was shown by this CI failure.
- Other same-SHA checks were still running at the last read. Fetch exact SHA runs/jobs/logs before marking anything PASS or FAIL.
- Prior XY-C1 run `51519619553` on the parent SHA was in progress. The earlier result `51518578087` was host-only; actual firmware build, TRX verification and artifact upload were skipped. Do not report firmware output as built.

## Next tasks

1. Inspect exact-SHA Actions for this checker fix: MiniUPnP config, nft callback, HTTPD, XY-C1 firmware and AI handoff. Resolve failures from their exact logs.
2. Add real full-daemon compile coverage for both `Makefile.linux` (iptables) and `Makefile.linux_nft` (nftables). Use a fresh Ubuntu GitHub Actions job and the Ubuntu 24.04 development packages: `libxtables-dev libiptc-dev libip4tc-dev libip6tc-dev libnfnetlink-dev libnftnl-dev libmnl-dev libnetfilter-conntrack-dev libssl-dev libcap-ng-dev uuid-dev pkg-config build-essential`. Check each build's exact compiler/linker errors; don't assume package/header availability. Build with `--pcp-peer` enabled and isolate/clean the two backend object sets.
3. Continue with any independent real production issue after those build paths are green. No hardware/router L4 validation is claimed.

## Commit discipline

- Read `AI_DEVELOPMENT_PROTOCOL.md` if protocol details are needed; no repeated startup audit.
- For multi-file work, create all blobs, one complete tree from freshly fetched `main`, one commit with that current SHA as sole parent, and update `main` using `force:false` + `expected_sha=<parent>`.
- On lease rejection, inspect and reconcile live main. Never force push.
- No feature branches or PR detours. Frozen backup untouched.
- Keep `dev_log.md` newest-first. Update this handoff only when resumable state or exact next action changes; avoid SHA-only follow-up commits.
