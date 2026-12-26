## 2026-12-26 — Autonomous development handoff

- Repository: Arlene206/padavan-4.4-2; active ref main.
- This IPv6-restart caller fix is based on parent db4896c429a998a1b98fe0caca8e90ee983591ad.
- Frozen backup backup/pre-plugin-overhaul-2026-11-14: 72f4f157a084f8184b9597ca5bf334b8080e5807; remain read-only.
- Main-only atomic commits, no feature branches/PRs/force-push.

## Recent source slices

- 4bf5ea48ba1e34ab93071d71ad4ba2e74d80065c: preserve native WAN IPv6 startup errno through rollback.
- c2ba5346499a3d574fc0e7f8851157279a805ec8: preserve DHCPv6 stop errno through callback lock, daemon stop and WAN callers.
- 7b22932a1dcd428ebe6f44312042f21704597607: preserve inner DHCPv6 startup helper validation/lock/unlock errno.
- 0a466bd1fd5b1537b444cb16c2784d2f05e6180d: preserve public DHCPv6 startup wrapper preflight errno.
- db4896c429a998a1b98fe0caca8e90ee983591ad: correct DHCPv6 startup checker function boundaries.
- This commit fixes the caller-side loss in full_restart_ipv6(): when stop_dhcp6c() establishes the first restart failure, its negative status errno is captured before logging/later operations and restored before returning the aggregate. Existing first-nonzero status behavior is unchanged.
- The integration checker now reads net6.c and asserts capture, diagnostic, aggregate status, and final restore ordering. The WAN DHCP callback workflow already path-filters net6.c.

## CI and validation limits

- Last exact-head Actions for db4896c429a998a1b98fe0caca8e90ee983591ad: WAN DHCP callback run 52011076645 queued; DHCPv6 IA publication 52011076606, 802.1x 52011076618, and other checks queued; AI handoff docs 52011076622 pending. No PASS at last observation.
- No local checker or host tests, MIPS firmware build, TRX validation, or router L4 test is claimed. Query Actions for this new exact SHA.

## Next actions

1. Check exact-main WAN DHCP callback, IPv6 service-type, native-route rollback, Process inventory and XY-C1 workflows; inspect exact job logs if failures appear.
2. Finish the stop_dhcp6c() caller audit and trace any remaining function that logs a negative result before returning or continuing lifecycle work.
3. Continue independent source-backed fixes while CI is pending.

## Standing invariants

- Fetch live main immediately before writes; create one complete Git tree/commit per logical task; use force=false with expected_sha.
- On a lease conflict, inspect new main and rebuild; never force-push or reuse stale commit objects. Keep backup frozen.
- Distinguish host test results from firmware L3 and physical-router L4.
