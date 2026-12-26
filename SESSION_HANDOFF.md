## 2026-12-26 — Autonomous development handoff

- Repository `Arlene206/padavan-4.4-2`; active ref `main`.
- This SIT presence-probe repair is based on parent `d552cb1d4bb00399a7dff906f4bc225f396e7611`.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; read-only.
- Main-only atomic commits; no feature branches, PRs or force-push.

## Recent IPv6 lifecycle fixes

- `4bf5ea48ba1e34ab93071d71ad4ba2e74d80065c`: preserve native startup errno through rollback.
- `c2ba5346499a3d574fc0e7f8851157279a805ec8`: preserve DHCPv6 stop errno through callback lock, stop and WAN callers.
- `7b22932a1dcd428ebe6f44312042f21704597607`, `0a466bd1fd5b1537b444cb16c2784d2f05e6180d`, `db4896c429a998a1b98fe0caca8e90ee983591ad`: DHCPv6 start errno and source checker corrections.
- `1b31588680dc47e8868d9122cbf34b2fb591cd3a`: preserve DHCPv6 stop errno through IPv6 restart.
- `23699685d7cbffe41cc71f379edb4f8d6d5dc1b1`: SIT setup rollback errno.
- `c21c1be53da406d645a4fcc88b26bd5eae278b57`: WAN startup preflight errno.
- `bbfa2193ae72a8b409e892e262bf7d1bccfd4d35`: native WAN setup macro/rollback errno.
- `d552cb1d4bb00399a7dff906f4bc225f396e7611`: first-error errno across `wan6_down()` aggregate cleanup.
- This commit fixes `stop_sit_tunnel()`: a presence probe failure is translated to -1, so it now retains the positive probe status or negative-operation errno across logging. Its existing deletion behavior and success result are unchanged.
- `check_wan6_sit_identity_rollback.py` now requires the source-order contract; existing native route rollback workflow runs the checker.

## CI and validation limits

- Parent `d552cb1d4bb00399a7dff906f4bc225f396e7611` exact push Actions had IPv6 service-type `52012121248`, WAN native route rollback `52012121430`, WAN DHCP callback `52012121250`, WAN route status `52012121197`, and XY-C1 `52012121235` queued at last observation; HTTPD `52012121240` was pending. No PASS was observed.
- No local Python/C host tests, MIPS cross-build, TRX inspection or physical-router test is claimed. Query Actions for exact new SHA.

## Next actions

1. Query exact-main WAN native route rollback and inspect its SIT checker, plus IPv6 service-type and WAN DHCP callback results.
2. Continue the `wan6_down()` helper/caller audit for any cleanup routine which itself logs and returns negative status with lost errno.
3. Continue independent safe source slices without waiting on pending CI.

## Standing invariants

- Re-fetch live main before writes; create all blobs and one complete Git tree/commit, then update using `force=false` and `expected_sha`.
- On compare-and-swap conflict inspect new main and rebuild. Never force-push or modify the frozen backup.
- Distinguish host test evidence from firmware L3 and physical-router L4; never claim unrun validation.
