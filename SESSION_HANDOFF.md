## 2026-12-26 — Autonomous development handoff

- Repository: `Arlene206/padavan-4.4-2`; active development ref: `main`.
- This atomic source/test/handoff commit is based on parent `56eeb5407a5507e39b42101861f09edba4d30876`; its tree contains the current resumable engineering baseline.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`. It remains read-only and must never be modified or deleted.
- All development, commits and push validation remain main-only. No development branches or PRs.

## Current engineering baseline

- Recent main-line work has continued the caller-backed errno-preservation audit through LAN DHCP, PID 1 boot paths, optional services, VPN/UPnP, Samba, DDNS, firmware rollback, IPv6 configuration, firewall snapshot cleanup, storage-daemon stops, deferred Optware startup, and USB modem removal/reconnect.
- This commit fixes a remaining native WAN IPv6 startup rollback defect in `trunk/user/rc/src/net_wan6.c`: `wan6_up()` now captures a negative primary status's errno at `native_failed:` before DHCP/client teardown, sysctl/address/route rollback, identity reconciliation or diagnostic logging can overwrite it. The original errno (or deterministic `EIO`) is restored after the final startup-failure diagnostic. Positive status returns and the existing precedence of a failed partial-client stop are unchanged.
- The production integration regression is in `scripts/check_ipv6_service_type_status.py`; it requires failure-errno capture before cleanup and restoration after the last diagnostic. `.github/workflows/ipv6-service-type-stability.yml` already path-filters both files and runs this checker alongside its GNU89/ASan/UBSan IPv6 policy tests.
- The root `dev_log.md` rolling window was above its 119-record cap. This commit losslessly archives the oldest complete records in `docs/dev-log/2026/12/part-085.md`, updates `docs/dev-log/INDEX.md`, and leaves the newest 20 records in the root log.

## Validation boundary and exact-head CI

- No local repository checkout or local execution of the Python checker/GNU89 host tests was available in this session.
- Inspect push-triggered GitHub Actions for the exact current `main` SHA. The primary gate for this slice is **IPv6 service-type checked-read regression**; inspect its first causal failing step/log if it fails. PENDING is not PASS and does not block independent tasks.
- No target MIPS/uClibc cross-build, complete firmware/TRX/artifact validation, or physical-router L4 test is claimed.

## First actions for the next session

1. Query push Actions for the exact live `main` SHA and verify the IPv6 service-type checked-read regression; triage any failure from its exact job log rather than weakening the checker.
2. Continue the focused DHCPv6 errno audit at `stop_dhcp6c()`: its callback-session lock-acquisition failure logs the captured errno then returns `-1` without restoring it. Trace the callback-lock helper and callers before making a separate bounded fix with regression coverage.
3. Continue only where a caller/callee trace demonstrates loss of a negative return's errno or a failed rollback identity; keep each source/test slice atomic.

## Standing invariants

- Modify source, test it, create one complete Git tree/commit per logical multi-file slice, then update `main` with `force=false` and `expected_sha`; never publish partial multi-file commits or force-push.
- Re-fetch live `main` immediately before each write. If compare-and-swap fails, inspect the new head and rebuild/retest on top of it.
- Keep the backup frozen, do not use PRs or feature branches, and distinguish L1/L2/L3/L4 evidence. Update this handoff only when the active task or next first action materially changes.
