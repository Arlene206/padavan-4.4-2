# Cross-session execution mandate

Continue development in one atomic main commit per logical source/test/checker slice. Before context exhaustion, leave an accurate handoff checkpoint in Git. The backup branch is archival and immutable.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`.
- Development branch: `main` only. The invalid-peer EINVAL capture-before-diagnostic source change is in `6a072423cc37be1dd6218ff59c748259761d62eb`; this policy-regression/handoff slice is based directly on that parent. Fetch live main before the next write and use its exact SHA.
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

The disconnect errno work now covers the server route and relay failure paths as well as the lease inventory:
- `ipdown_vpns_main()` captures positive errno-style remote-LAN route statuses (including invalid peer rejection) before diagnostics and later teardown.
- Both `ipup_vpns_main()` and `ipdown_vpns_main()` now capture UNKNOWN/invalid bcrelay process inventory through `process_inventory_presence_errno()` before releasing the snapshot, then retain it in the callback's first-error aggregate.
- The earlier lease-lock acquisition, safe lease-file pruning, lease-lock release and final lifecycle-lock release failures retain their first raw errno.
- `ipdown_vpnc_main()` was audited separately: route operations return positive errno values, route journal read/remove normalize raw `-1`/errno at the call boundary, DNS/NVRAM and hook helpers return positive statuses, and the sole raw lifecycle-lock release failure is captured when no prior status exists. No distinct raw-errno loss was found there.
- Positive `_eval()` command exit statuses remain command statuses and are not cast to errno.

## Verification boundary
- Exact SHA `f40458a0b54c062acc3231295558e0eddab756a8`: AI handoff run `52523440747` SUCCESS. VPN lifecycle run `52523440832` passed every C policy regression but failed in the Python source checker because invalid-peer EINVAL capture followed the diagnostic. Source-only correction `6a072423cc37be1dd6218ff59c748259761d62eb` moved the positive status capture before logging; its VPN run `52523908825` and related workflows were still in progress at last poll.

- Baseline `4e31ba09992c3e681a13ac1834a2e34e4a4d2c72` had 15/15 push workflows pass, including XY-C1 cross-build, TRX verification and artifact upload (L3 only for that SHA).
- Exact SHA `a4caba61fac86e5468335589744b2a1256e58397`: VPN server lifecycle run `52520635095` SUCCESS and AI handoff run `52520635250` SUCCESS.
- Exact SHA `c0d24f9b7f2a07d9f01af6230052f02b194faccd`: VPN lifecycle run `52521026631` failed only on an overlapping source-check token expectation; preceding C tests passed.
- Exact SHA `a64e731523b40984371f7239b58cafc3236f830f`: VPN server lifecycle run `52521337685` SUCCESS; HTTPD run `52521337735` SUCCESS.
- Exact SHA `504c0799fcd45c605c6ca12e50ddfed142133c03`: VPN server lifecycle run `52521638530` SUCCESS; AI handoff contract run `52521638539` SUCCESS.
- Exact SHA `bc4f024da677ef9963a330db07704e9eff568bb7`: VPN server lifecycle run `52521999754` SUCCESS and AI handoff contract run `52521999689` SUCCESS. This validates the preceding lease-inventory errno slice.
- Exact SHA `952e602a5729a327405abdb870ae26e30fd69c73`: AI handoff run `52522597457` SUCCESS. VPN lifecycle run `52522597522` FAILED at callback-policy test compilation because the newly included `process_inventory.h` is in `trunk/user/shared/src`, which the test compile command had not added to its include path. The C0fd source/checker correction was pushed before a complete exact-SHA run appeared; this workflow correction adds that include directory and triggers fresh exact-head CI.
- Focused callback-policy tests previously passed GNU89, `-Wall -Wextra -Werror`, ASan and UBSan using production sources and the matching errno helper contract. This expanded disconnect lease-inventory slice requires exact-head CI confirmation.
- No full firmware image or physical-router flash/boot test (L4) is claimed.

## Exact first action for the next GPT

1. Verify exact-head VPN lifecycle, AI handoff and process-lifecycle Actions for the invalid-peer route errno ordering plus EINVAL policy regression. The current source-only head `6a072423cc37be1dd6218ff59c748259761d62eb` has VPN lifecycle run `52523908825` in progress; confirm the new exact SHA's full VPN/source checker result.
2. After validation, continue with a separate service lifecycle boundary; the VPN client down callback audit found no additional raw-errno loss after checking route, journal, DNS/NVRAM and hook contracts.
3. Do not reinterpret positive `_eval()` exit codes as errno or revisit fixed VPN callback paths absent new evidence.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.

At each session end inspect live main, exact-head Actions, available worktree state, blockers and the first actionable next step. Update this file only when one of those facts materially changes. Do not create a no-op documentation commit for an unchanged checkpoint.

## Required execution rules

- One logical source/test/checker slice, one atomic main commit; all blobs → one tree → one commit → non-forced compare-and-swap.
- Modify source, test, commit and inspect Actions for the exact SHA. PENDING does not block independent work.
- Run `python3 scripts/check_vpn_server_lifecycle.py` and relevant GNU89/Werror tests in CI; run locally when a full checkout is available.
- Do not repeat startup recovery, backup audit, NVRAM lock-release work, WAN-up notification fix or WAN-down route/conntrack audit absent new evidence.
