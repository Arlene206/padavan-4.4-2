## 2026-12-26 — Autonomous development handoff

- Repository: `Arlene206/padavan-4.4-2`; active ref `main`.
- This native route rollback errno fix is based on parent `f0dd1311e2320f4331140b76235bfb8d82118b87`.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; read-only, never modify or delete.
- Main-only atomic commits; no branches, PRs or force-push.

## Recent lifecycle errno repairs

- `4bf5ea48ba1e34ab93071d71ad4ba2e74d80065c`: native WAN startup errno through rollback.
- `c2ba5346499a3d574fc0e7f8851157279a805ec8`: DHCPv6 stop errno through callback lock, process stop and callers.
- `7b22932a1dcd428ebe6f44312042f21704597607`, `0a466bd1fd5b1537b444cb16c2784d2f05e6180d`, `db4896c429a998a1b98fe0caca8e90ee983591ad`: DHCPv6 startup errno and checker fixes.
- `1b31588680dc47e8868d9122cbf34b2fb591cd3a`: DHCPv6 stop errno in IPv6 restart aggregation.
- `23699685d7cbffe41cc71f379edb4f8d6d5dc1b1`: SIT startup rollback errno.
- `c21c1be53da406d645a4fcc88b26bd5eae278b57`: early WAN startup preflight errno.
- `bbfa2193ae72a8b409e892e262bf7d1bccfd4d35`: native WAN setup macro/rollback errno.
- `d552cb1d4bb00399a7dff906f4bc225f396e7611`: first-error errno across `wan6_down()` cleanup.
- `c75d6a44095b548567891577175db9079f16f2f6`: SIT presence-probe errno.
- `f0dd1311e2320f4331140b76235bfb8d82118b87`: first errno in shared runtime metadata cleanup.
- This commit fixes `wan6_native_route_rollback()`: it preserves the errno paired with the first failed route-delete status while continuing all independent deletes and retaining failed ownership bits for retry. Positive statuses remain authoritative; negative results preserve callback errno or EIO.
- `wan6_native_route_policy.c` now tests negative-first, positive-first and last-delete negative errno behavior. `check_wan6_native_route_rollback.py` checks production order and test registration; existing native route workflow runs the C regression under GNU89/ASan/UBSan.

## CI and validation limits

- Parent `f0dd1311e2320f4331140b76235bfb8d82118b87` exact-main Actions had WAN IPv6 native route rollback run `52012489414` queued at the last snapshot; this SHA also had WAN DHCP callback `52012489429`, Process inventory `52012489397`, and XY-C1 `52012489550` queued. No PASS was recorded. Query exact new SHA.
- No local C/Python test, MIPS firmware build, TRX validation or physical-router test is claimed.

## Next actions

1. Check exact-main **WAN IPv6 native route rollback** and inspect the native route unit, identity unit and checker steps; triage the first causal failure.
2. Continue the shared route/SIT cleanup caller audit for negative status + errno mismatch and first-error aggregation.
3. Keep each demonstrated source/test repair in a separate atomic commit. PENDING checks do not block unrelated safe work.

## Standing invariants

- Re-fetch live main before every write; create all blobs, one complete Git tree and one commit; update with `force=false` and `expected_sha`.
- On expected-SHA rejection, inspect latest main and rebuild; never force-push or reuse stale objects. Do not touch frozen backup.
- Distinguish host regression from firmware L3 and physical-router L4; never claim unrun validation.
