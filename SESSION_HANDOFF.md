# Cross-session execution mandate

This repository is maintained continuously across ChatGPT conversations. Treat each session as the next bounded work period of the same developer. Recover once, then prioritize production-source fixes, focused regressions and exact-SHA validation.

- Work on `main` only. One logical task = one complete Git tree and one atomic main commit. Update main with non-forced expected-SHA compare-and-swap.
- Never force-push, publish partial multi-file commits, or create branches/PRs. A PENDING independent workflow does not block other work.
- Do not claim a test, firmware build, artifact or hardware check without exact evidence.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect live `main`. Before context exhaustion, finish a safe implementation slice, record the exact source SHA and Actions state, and leave the next concrete task for the next GPT. and record the exact production-source SHA, relevant Actions evidence, remaining verification boundary, and the first concrete action for the next session. If all facts and the first action are already accurate, explicitly conclude the checkpoint with no file change and no commit; do not create a no-op commit.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; active branch: `main`.
- Frozen backup: `backup/pre-plugin-overhaul-2026-11-14` at `72f4f157a084f8184b9597ca5bf334b8080e5807`. Preserve permanently; never use as a workspace.
- Production-source tip at this checkpoint: `a8b361aa8c6aff977a22e34c32e406653130aff7` (`fix(wan): keep snapshot reset scoped to MAN route state`). The immediately preceding implementation commit is `0533486baffaf41e22ab201683831088fede55e7`; the correction restores the unrelated static-IP snapshot helper and scopes failure invalidation to the MAN route snapshot.

## Active task

- MAN route teardown used `wan_man_gateway_snapshot()` to copy gateway, address, netmask and DNS in one NVRAM transaction. It initialized outputs before the transaction but returned partial copied values unchanged when a later key read or transaction close failed. `man_down_internal()` then consumed those outputs despite nonzero `snapshot_status`, potentially deleting a host-/32 or DNS route from an incoherent tuple.
- The fix adds `wan_teardown_invalidate_man_gateway_snapshot()`, clears all four outputs whenever the snapshot transaction fails, and allows only a separately checked `wanx_gateway` fallback. With address/netmask/DNS invalidated, teardown cannot delete a gateway host route or DNS host route from partial data; it may still attempt idempotent default-route removal through the independently checked unicast gateway. The snapshot error remains primary and prevents clearing the persisted route metadata, preserving retry identity.
- Added a GNU89 regression for invalidating partially populated outputs, extended `scripts/check_wan_manual_gateway.py` to check source ordering and fallback restrictions, and wired that checker into `.github/workflows/wan-teardown-stability.yml`.

## Verification boundary

- Exact production-source SHA `a8b361aa8c6aff977a22e34c32e406653130aff7`: WAN teardown #51427461795 PASS; WAN route #51427461718 PASS; WAN DHCP callback #51427461750 PASS; WAN IPv4 connectivity #51427461690 PASS; AP/router mode #51427461849 PASS; process lifecycle #51427461687 PASS; process inventory/fail-closed #51427461717 PASS; HTTPD authentication #51427461595 PASS; NVRAM transaction audit #51427461807 PASS.
- XY-C1 firmware validation #51427461746 remained IN_PROGRESS at the latest poll. Re-fetch before the next checkpoint; do not infer firmware build, TRX or artifact success from a running workflow.
- The initial implementation SHA `0533486baffaf41e22ab201683831088fede55e7` was caught by WAN teardown run #51427222915 (FAIL): the source checker detected that the generic four-field snapshot replacement had matched the unrelated static IPv4 helper. Commit `a8b361a` corrected the function scope, restored that helper and passed the exact WAN teardown workflow #51427461795.
- Previous DHCP manifest read-error fix `7c8b7585886f9c762b0861011d616c9dfb500858`: WAN route #51425896845 PASS and NVRAM audit #51425896386 PASS. Its XY-C1 run #51425896506 was still running at the last poll and is ancestor evidence only.
- No local compile, complete firmware build for `a8b361a`, artifact validation or physical-router test was performed in this session. The exact Actions runs above are host CI evidence; WAN physical L4 remains unverified.


## Exact first action for the next GPT

1. Fetch the live XY-C1 run #51427461746 for `a8b361aa8c6aff977a22e34c32e406653130aff7` and record whether Build, TRX verification and artifact upload completed; investigate any failure from its job logs. The exact-head WAN teardown, WAN route, WAN DHCP callback, WAN IPv4, AP/router mode, process, process-inventory, HTTPD and NVRAM suites are already PASS.
2. Once exact-head statuses are reconciled, continue a distinct caller-backed network/router-state or service-lifecycle defect. A bounded next review is `trunk/user/rc/src/net_wifi.c` restart/reload rollback; do not repeat the already closed WDS/APCLI/DBDC startup audit without new evidence.
3. Keep every logical change, regression, checker/workflow integration and required log update in one complete atomic main commit. Do not wait on PENDING independent workflows before making other safe progress.
