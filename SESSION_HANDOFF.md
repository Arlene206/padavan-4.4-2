## 2026-12-26 — Autonomous development handoff

- Repository: `Arlene206/padavan-4.4-2`; active ref `main`.
- This direct SIT startup errno slice is based on parent `eb5ba85c21a6461f92ab154a57e04c3cbfe77b88`.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; keep read-only.
- Main-only atomic commits; no feature branches, PRs or force-push.

## Recent completed repairs

- `4bf5ea48ba1e34ab93071d71ad4ba2e74d80065c`: native WAN startup rollback errno.
- `c2ba5346499a3d574fc0e7f8851157279a805ec8`: DHCPv6 stop errno through callback locks and callers.
- `7b22932a1dcd428ebe6f44312042f21704597607`, `0a466bd1fd5b1537b444cb16c2784d2f05e6180d`, `db4896c429a998a1b98fe0caca8e90ee983591ad`: DHCPv6 startup errno and checker fixes.
- `1b31588680dc47e8868d9122cbf34b2fb591cd3a`: DHCPv6 stop errno in IPv6 restart.
- `23699685d7cbffe41cc71f379edb4f8d6d5dc1b1`: SIT startup macro/rollback errno.
- `c21c1be53da406d645a4fcc88b26bd5eae278b57`: early WAN startup preflight errno.
- `bbfa2193ae72a8b409e892e262bf7d1bccfd4d35`: native WAN macro and partial-stop errno.
- `d552cb1d4bb00399a7dff906f4bc225f396e7611`: first-error errno across `wan6_down()`.
- `c75d6a44095b548567891577175db9079f16f2f6`: SIT presence-probe errno.
- `f0dd1311e2320f4331140b76235bfb8d82118b87`: first errno in shared runtime metadata cleanup.
- `eb5ba85c21a6461f92ab154a57e04c3cbfe77b88`: first errno in native route rollback with retryable route ownership.
- This commit fixes direct `start_sit_tunnel_with_snapshot()` operations not covered by `WAN6_SIT_CHECK`: endpoint route add, route identity publish, WAN address formatting, LAN address persistence and final SIT interface identity publish. Each now captures the operation's error before common rollback; pointer-returning preflight `inet_ntop()` calls clear stale errno and fall back to EIO if needed.
- `check_wan6_sit_identity_rollback.py` asserts these direct-operation contracts and remains part of the existing WAN IPv6 native route rollback workflow.

## CI and validation limits

- Parent `eb5ba85c21a6461f92ab154a57e04c3cbfe77b88` exact-main Actions showed the native route rollback workflow `52012724426` queued; WAN DHCP callback `52012724374`, WAN route status `52012724377`, XY-C1 `52012724460`, and other checks were queued too. No PASS observed. Query the exact new SHA after publication.
- No local Python/C tests, MIPS firmware build, TRX artifact validation or physical-router test is claimed.

## Next actions

1. Query exact-main **WAN IPv6 native route rollback**, **IPv6 service-type**, **WAN DHCP callback**, **WAN route operation**, and **XY-C1** Actions; inspect exact job logs.
2. Continue auditing remaining SIT teardown/rollback callbacks for secondary cleanup failures that obscure recovery identity or the primary status.
3. Continue source-backed atomic fixes while PENDING workflows run independently.

## Standing invariants

- Re-fetch live main before every write; create all blobs and one complete Git tree/commit; update with `force=false` and `expected_sha`.
- On expected-SHA rejection, inspect latest main and rebuild; never force-push or touch frozen backup.
- Separate host tests from firmware L3 and physical-router L4; never claim unrun validation.
