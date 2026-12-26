## 2026-12-26 — Autonomous development handoff

- Repository: `Arlene206/padavan-4.4-2`; active ref `main`.
- This native WAN startup errno repair is based on parent `c21c1be53da406d645a4fcc88b26bd5eae278b57`.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; read-only.
- Main-only atomic commits; no branches, PRs or force-push.

## Recent errno/lifecycle repairs

- `4bf5ea48ba1e34ab93071d71ad4ba2e74d80065c`: preserve native WAN IPv6 startup errno through rollback.
- `c2ba5346499a3d574fc0e7f8851157279a805ec8`: preserve DHCPv6 stop errno through callback lock, stop cleanup and callers.
- `7b22932a1dcd428ebe6f44312042f21704597607` / `0a466bd1fd5b1537b444cb16c2784d2f05e6180d`: preserve DHCPv6 startup errors in inner and public wrappers.
- `1b31588680dc47e8868d9122cbf34b2fb591cd3a`: preserve DHCPv6 stop errno through IPv6 restart.
- `23699685d7cbffe41cc71f379edb4f8d6d5dc1b1`: preserve SIT startup errno through macros, rollback and WAN caller.
- `c21c1be53da406d645a4fcc88b26bd5eae278b57`: preserve early `wan6_up()` config, SIT/static validation, DNS publication and DAD errors.
- This commit completes another native `wan6_up()` slice: the native operation macro clears stale errno and captures positive status or negative-operation errno before rollback. The pre-evaluated static address `eval()` path captures errno explicitly. Readiness, unsupported-mode and identity publication failures now have deterministic errno, partial-client-stop errors survive logging, and the final failure return restores errno for either status sign.
- `check_ipv6_service_type_status.py` now verifies the macro, direct-eval, rollback and partial-stop ordering. Its existing workflow runs the checker and watches `net_wan6.c`.

## CI and validation limits

- Parent `c21c1be53da406d645a4fcc88b26bd5eae278b57` exact-SHA Actions last showed WAN IPv6 native route rollback `52011823191`, WAN DHCP callback `52011823438`, IPv6 service-type `52011823128`, WAN route status `52011823284`, and XY-C1 `52011823078` queued. AI handoff docs `52011823127` and DHCPv6 config durability `52011823194` were also queued. Query Actions for this new SHA.
- No local Python checker, C host tests, cross-build, TRX validation or hardware L4 test is claimed.

## Next actions

1. Check exact-main IPv6 service-type, native route rollback, WAN DHCP callback, WAN route status and XY-C1; inspect exact failed-step logs.
2. Continue auditing `wan6_down()` and other IPv6 lifecycle aggregation for first-error errno loss after multiple cleanup operations.
3. Continue source-backed atomic fixes; do not wait for pending unrelated jobs.

## Standing invariants

- Re-fetch live main before writes; create all blobs and one complete tree/commit; update main with `force=false` and `expected_sha`.
- On a rejected lease, inspect new main and rebuild. Never force-push or touch the frozen backup.
- Separate host validation from MIPS firmware L3 and physical-router L4. Never claim tests that were not run.
