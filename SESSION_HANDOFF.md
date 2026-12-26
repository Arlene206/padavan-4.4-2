## 2026-12-26 — Autonomous development handoff

- Repository: `Arlene206/padavan-4.4-2`; active ref: `main`.
- This source/test/log/handoff transaction is based on parent `72359970bb9d54607995b441195845272bc29f38`.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; do not modify, delete or advance it.
- Main-only development; no feature branches or PRs. Each multi-file task is published as one complete Git tree and one commit using a non-forced expected-SHA update.

## Current engineering baseline

- Parent `72359970bb9d54607995b441195845272bc29f38` includes the preceding fix for negative native IPv6 startup errno loss in `wan6_up()`: capture at `native_failed:` before teardown/route rollback and restore after its last diagnostic. Its source regression is in `scripts/check_ipv6_service_type_status.py`.
- This commit continues the DHCPv6 callback lifecycle errno audit. `stop_dhcp6c()` now clears stale errno before callback-lock acquisition and process stop, normalizes negative legacy status to the underlying errno or `EIO`, and restores the primary negative stop errno after callback unlock and final logging. Both `wan6_up()` and `wan6_down()` preserve a negative stop errno across their caller-level diagnostic.
- Regression coverage: `dhcp6c_callback_generation_policy.h` contains the tested negative-status errno selector; `tests/dhcp6c_callback_generation.c` covers positive, zero, negative-with-errno and negative-without-errno cases; `scripts/check_dhcp6c_start_presence.py` asserts lock failure, stop/cleanup and both caller diagnostic orders. Existing `.github/workflows/wan-dhcp-callback-stability.yml` path-filters these files, compiles/runs the C regression with GNU89/ASan/UBSan, and runs the source checker.
- Root `dev_log.md` remains within the rolling window (21 records); the part-085 archive and index remain in place.

## Exact-SHA CI and validation boundary

- Exact push Actions for this new SHA must be queried after publication; the preceding source SHA `4bf5ea48ba1e34ab93071d71ad4ba2e74d80065c` had queued/pending downstream checks at the last snapshot, not PASS.
- No local checkout/build/test was performed. The workflow is expected to execute the C and Python host regressions, but they are not marked PASS until Actions confirms them.
- No MIPS/uClibc firmware build, TRX artifact verification, or physical-router L4 test is claimed.

## First actions for the next session

1. Query push Actions for the exact live `main` SHA and check **WAN DHCP callback state stability**, **IPv6 service-type checked-read**, and **WAN IPv6 native route rollback**; inspect exact job logs for any failure.
2. Continue a bounded caller-backed audit of `start_dhcp6c_with_settings()` and `dhcp6c_start_failure_recover()`, especially negative launch/readiness status preservation across environment cleanup, rollback and diagnostics.
3. Keep source/test slices independent and atomic; PENDING workflows do not block other safe work.

## Standing invariants

- Re-fetch live `main` immediately before each write; create all blobs, one complete tree and one commit; update `main` with `force=false` and `expected_sha`. Never force-push or publish partial multi-file changes.
- On expected-SHA conflict, inspect the new main head and rebuild against it instead of retrying stale objects.
- Do not touch the frozen backup. Distinguish source/host validation from target firmware L3 and physical-router L4.
