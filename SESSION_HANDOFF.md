# Cross-session execution mandate

Continue development in one atomic main commit per logical source/test/checker slice. Before context exhaustion, leave an accurate handoff checkpoint in Git. The backup branch is archival and immutable.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`.
- Development branch: `main` only. This disconnect callback errno slice is based on parent `504c0799fcd45c605c6ca12e50ddfed142133c03`; fetch live main before the next write and use the exact SHA.
- Frozen backup: `backup/pre-plugin-overhaul-2026-11-14`, last confirmed at `72f4f157a084f8184b9597ca5bf334b8080e5807`. Immutable: never write, rename, reset, merge, prune or delete it.
- No development branches or PRs. Use complete blobs, one Git tree, one commit, then non-forced `update_ref` with exact `expected_sha`.
- Closed PR #1 valid CA trust-store work was ported to main in `74b66ff960457379518d13c723c44a3515e6a228`; no PR action remains.

## Active task

VPN server PPP callback errno propagation.

Committed source fixes:
- `8608915607b753e5cd08a26169f22ae566e8d87f`: preserve callback-mode NVRAM snapshot errno in `ipdown_vpns_main()` over teardown.
- `f2845d96faff8eb0476c31096d7987db0d4c1fcc`: preserve errno from successful-path PPP lease-lock and lifecycle-lock release in `ipup_vpns_main()`.
- `c0d24f9b7f2a07d9f01af6230052f02b194faccd`: add shared `rc_service_callback_gate_release_errno()` policy and preserve identity failure across lock release in VPN server/client callback gates.
- `a4caba61fac86e5468335589744b2a1256e58397` and `a64e731523b40984371f7239b58cafc3236f830f`: align exact-source checker expectations with the explicit down-callback return and shared gate errno helper.
- `504c0799fcd45c605c6ca12e50ddfed142133c03`: preserve VPN client up/down callback identity errno across authentication diagnostics.

This source slice covers four raw errno-producing failures in `ipdown_vpns_main()`: lease-lock acquisition, `vpns_prune_lease_file()`, lease-lock release and final lifecycle-lock release. Each failure now records the first errno before later cleanup can replace it. Cleanup order, lease retention rules and fail-closed behavior are unchanged.

## Verification boundary

- Baseline `4e31ba09992c3e681a13ac1834a2e34e4a4d2c72` had 15/15 push workflows pass, including XY-C1 cross-build, TRX verification and artifact upload (L3 only for that SHA).
- Exact SHA `a4caba61fac86e5468335589744b2a1256e58397`: VPN server lifecycle run `52520635095` SUCCESS and AI handoff run `52520635250` SUCCESS.
- Exact SHA `c0d24f9b7f2a07d9f01af6230052f02b194faccd`: VPN lifecycle run `52521026631` failed only on an overlapping source-check token expectation; preceding C tests passed.
- Exact SHA `a64e731523b40984371f7239b58cafc3236f830f`: VPN server lifecycle run `52521337685` SUCCESS; HTTPD run `52521337735` SUCCESS.
- Exact SHA `504c0799fcd45c605c6ca12e50ddfed142133c03`: VPN server lifecycle run `52521638530` SUCCESS; AI handoff contract run `52521638539` SUCCESS.
- Focused callback-policy tests previously passed GNU89, `-Wall -Wextra -Werror`, ASan and UBSan using production sources and the matching errno helper contract. This expanded disconnect lease-inventory slice requires exact-head CI confirmation.
- No full firmware image or physical-router flash/boot test (L4) is claimed.

## Exact first action for the next GPT

1. Verify exact-head VPN lifecycle and AI handoff Actions for this disconnect errno commit. Inspect the first failing job step/log if either fails.
2. Continue the VPN client down callback (`ipdown_vpnc_main()`) audit for concrete first-error loss across route-lease and hook cleanup. Inspect each helper contract first; distinguish errno-returning APIs from positive `_eval()` command statuses.
3. When VPN callback status/error handling has no remaining concrete gaps, move to a separate service lifecycle boundary.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.

At each session end inspect live main, exact-head Actions, available worktree state, blockers and the first actionable next step. Update this file only when one of those facts materially changes. Do not create a no-op documentation commit for an unchanged checkpoint.

## Required execution rules

- One logical source/test/checker slice, one atomic main commit; all blobs → one tree → one commit → non-forced compare-and-swap.
- Modify source, test, commit and inspect Actions for the exact SHA. PENDING does not block independent work.
- Run `python3 scripts/check_vpn_server_lifecycle.py` and relevant GNU89/Werror tests in CI; run locally when a full checkout is available.
- Do not repeat startup recovery, backup audit, NVRAM lock-release work, WAN-up notification fix or WAN-down route/conntrack audit absent new evidence.
