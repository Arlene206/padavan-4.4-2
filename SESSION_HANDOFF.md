## 2026-12-26 — Autonomous development handoff

- Repository: `Arlene206/padavan-4.4-2`; active ref `main`.
- This IPv6 teardown first-error errno repair is based on parent `bbfa2193ae72a8b409e892e262bf7d1bccfd4d35`.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; leave read-only.
- Main-only atomic commits; no feature branches/PRs/force-push.

## Recent fixes

- `4bf5ea48ba1e34ab93071d71ad4ba2e74d80065c`: native WAN IPv6 startup errno through rollback.
- `c2ba5346499a3d574fc0e7f8851157279a805ec8`: DHCPv6 stop errno across callback locks, process stop and WAN callers.
- `7b22932a1dcd428ebe6f44312042f21704597607`, `0a466bd1fd5b1537b444cb16c2784d2f05e6180d`, `db4896c429a998a1b98fe0caca8e90ee983591ad`: DHCPv6 startup errno and checker corrections.
- `1b31588680dc47e8868d9122cbf34b2fb591cd3a`: DHCPv6 stop errno through IPv6 restart.
- `23699685d7cbffe41cc71f379edb4f8d6d5dc1b1`: SIT startup errno across rollback and callers.
- `c21c1be53da406d645a4fcc88b26bd5eae278b57`: early WAN startup errno preservation.
- `bbfa2193ae72a8b409e892e262bf7d1bccfd4d35`: native WAN start macro and rollback errno preservation.
- This commit makes `wan6_down()` status and errno first-error semantics agree. It snapshots errno on the first teardown error and retains it across further best-effort operations, while the existing aggregate status remains first-nonzero. Preflight read errors and DHCPv6 stop errors are also restored after diagnostics.
- `check_ipv6_service_type_status.py` now asserts all teardown call sites capture first failure before aggregation and restore after final logging; existing workflow path filter covers this source/checker.

## CI and validation limits

- Parent `bbfa2193ae72a8b409e892e262bf7d1bccfd4d35` exact-SHA push Actions had IPv6 service-type run `52011972152`, WAN native route rollback `52011972092`, WAN DHCP callback `52011972163`, WAN route status `52011972156`, and XY-C1 `52011972166` queued; many other checks queued too. Query exact new SHA; do not mistake pending for PASS.
- No local checker/C host tests, MIPS cross-build, TRX inspection or physical-router test is claimed.

## Next actions

1. Check exact-main IPv6 service-type, native route rollback, WAN DHCP callback, WAN route status and XY-C1 Actions; triage exact job failures.
2. Continue the IPv6 teardown/start audit for aggregate first-error errno loss in shared cleanup helpers or callbacks not yet caller-backed.
3. Continue independent atomic fixes without waiting for PENDING runs.

## Standing invariants

- Re-fetch main before each write; create all blobs and one complete Git tree/commit; update with `force=false` and `expected_sha`.
- On CAS conflict inspect new head and rebuild. Never force-push or touch the frozen backup.
- Distinguish host tests, firmware L3 and physical-router L4. Never claim unrun validations.
