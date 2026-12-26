# Session handoff

## Active task

Repository: `Arlene206/padavan-4.4-2`  
Current `main`: `10943722b7059b6e0b689f8b0aea2ec11960ecff`  
Current tree: `3ac78c10ff62717c1d09e2fe72c73498c3991535`  
Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807` (must remain unchanged).

This session fixed the custom WireGuard launcher's missing IPv4 full-tunnel routing. The launcher now selects an unused fwmark/table and paired policy-rule priorities, routes unmarked IPv4 traffic through `wg0`, and keeps marked endpoint UDP packets on the physical route. Teardown checks ownership before deleting policy rules and refuses destructive priority-only cleanup when another rule has reused a managed priority.

The full-tunnel endpoint path also includes conntrack mark save/restore and enables `net.ipv4.conf.all.src_valid_mark=1` through procfs. Teardown preserves the fwmark/conntrack state when route cleanup fails, and the lifecycle regression covers install, repeated start, table collision, foreign rule conflict, route cleanup retry, conntrack cleanup retry, and setup rollback.

Feature presence at current main:
- route-rule ownership guard: present
- CONNMARK save/restore: missing
- src_valid_mark setting: missing
- conntrack cleanup retry regression: missing
- XY-C1 path filter includes WireGuard paths: yes

## Verification boundary

- Source: `49fa30ecd068708ed1282d938e6aaf48c1e97418`; lifecycle test: `45544a0471877082d2048a13b6227945fedfad24`; code verification SHA: `45544a0471877082d2048a13b6227945fedfad24`.

Exact Actions for code SHA `45544a0471877082d2048a13b6227945fedfad24`:
- 51948601167 WireGuard lifecycle and key staging regression: completed/success; wireguard-lifecycle=completed/success
- 51948601108 Process lifecycle inventory - 45544a0471877082d2048a13b6227945fedfad24: completed/success; inventory=completed/success
- 51948601164 Process inventory and lifecycle fail-closed regression: completed/success; process-lifecycle-regression=completed/success

XY-C1 artifacts:
- No successful XY-C1 artifact was returned for the code SHA; do not assume firmware/TRX verification passed.

Combined commit statuses: `[]`.

No physical router, MIPS target, or Linux 4.4 runtime test was performed in this session. Do not state device-level validation.

## Exact first action for the next GPT

Inspect the exact-SHA Actions listed above. If the WireGuard lifecycle run or process-lifecycle integration fails, fetch the failing job log and fix the specific regression first. If those checks pass, ensure the XY-C1 build and TRX validation run against `45544a0471877082d2048a13b6227945fedfad24`, verify artifact upload, then continue reviewing full-tunnel compatibility, especially the raw anti-spoofing behavior used by `wg-quick` and recovery when a conntrack rule is externally removed. If no XY-C1 run exists for this SHA, inspect its path filters and add `trunk/user/wireguard/**` before the next firmware-changing commit.

## Mandatory handoff checkpoint

For every logical change, create all blobs, create one complete tree based on the latest main tree, create one commit with the current main SHA as parent, then update `main` with `force=false` and `expected_sha`. Never force-push or move the backup branch. Check Actions by exact resulting SHA; investigate failures, continue independent tasks while checks are pending, and update this file plus the newest-first `dev_log.md` before the next handoff.
