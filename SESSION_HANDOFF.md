## 2026-12-26 — Autonomous development handoff

- Repository: `Arlene206/padavan-4.4-2`; active ref `main`.
- This shared IPv6 metadata cleanup errno repair is based on parent `c75d6a44095b548567891577175db9079f16f2f6`.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; read-only.
- Main-only atomic commits; no feature branches, PRs or force-push.

## Recent completed fixes

- `4bf5ea48ba1e34ab93071d71ad4ba2e74d80065c`: native WAN startup errno through rollback.
- `c2ba5346499a3d574fc0e7f8851157279a805ec8`: DHCPv6 stop errno through callback locks and WAN callers.
- `7b22932a1dcd428ebe6f44312042f21704597607`, `0a466bd1fd5b1537b444cb16c2784d2f05e6180d`, `db4896c429a998a1b98fe0caca8e90ee983591ad`: DHCPv6 startup errno and checker corrections.
- `1b31588680dc47e8868d9122cbf34b2fb591cd3a`: DHCPv6 stop errno in IPv6 restart aggregation.
- `23699685d7cbffe41cc71f379edb4f8d6d5dc1b1`: SIT tunnel startup rollback errno.
- `c21c1be53da406d645a4fcc88b26bd5eae278b57`: early `wan6_up()` failures.
- `bbfa2193ae72a8b409e892e262bf7d1bccfd4d35`: native WAN setup macro/rollback errno.
- `d552cb1d4bb00399a7dff906f4bc225f396e7611`: first-error errno across `wan6_down()` aggregate cleanup.
- `c75d6a44095b548567891577175db9079f16f2f6`: SIT interface presence-probe errno.
- This commit repairs `wan6_clear_runtime_metadata()`: the first nonzero status and matching errno remain paired even though both DNS and interface-name cleanup callbacks are attempted.
- `wan6_identity_policy.c` adds negative-first/later-success, positive-first/later-negative and second-operation failure tests. The existing native-route rollback workflow compiles/runs the C unit with GNU89/ASan/UBSan and checks production source order.

## CI and validation limits

- Parent `c75d6a44095b548567891577175db9079f16f2f6` exact-SHA WAN native route rollback run `52012243562` had its native-route job `160817087850` queued at the last snapshot. Other workflows were queued/pending too. No PASS claimed; query exact new SHA.
- No local C/Python tests, target firmware build, TRX artifact check or physical-router test is claimed.

## Next actions

1. Check exact-main **WAN IPv6 native route rollback** and inspect its two identity regression compile/run commands and SIT checker.
2. Continue auditing `wan6_sit_route4_cleanup_record()` and other shared IPv6 helper aggregates for first errno loss.
3. Keep each fix separate and atomic; PENDING checks do not block independent work.

## Standing invariants

- Re-fetch main before each write; create all blobs and one complete Git tree/commit; update with `force=false` and `expected_sha`.
- On a rejected expected-SHA update, inspect new main and rebuild. Never force-push or touch the frozen backup.
- Separate host tests from target firmware L3 and physical-router L4; do not claim unrun checks.
