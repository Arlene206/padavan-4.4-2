# 2027-01-02 — Current handoff checkpoint

## Current repository state
- Parent main SHA: `eb791f030914524add740ca5c94b20aa99f64854`. Frozen `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807` (read-only, untouched); PR #1 is closed and unmerged.
- Main `eb791f0` changed `trunk/user/transmission/download_source.sh` from Git mode 100644 to 100755, resolving the exact `Permission denied` condition seen in Transmission #53321108507. This slice also invokes the helper through `sh` explicitly.
- Prior exact failures: #53320599572 caught GNU tar's zero-member false success; #53320854703 caught a stale TLS source assertion; #53321108507 caught the helper execute-bit mismatch; AI handoff #53321108469 found 120 root-log records. The root log is now rotated in this commit.
- Last poll on the parent SHA: XY-C1 Firmware Validation #53321787139: in_progress/PENDING; Transmission executable identity lifecycle regression #53321787168: completed/success; Process lifecycle inventory - eb791f030914524add740ca5c94b20aa99f64854 #53321787381: completed/success. Reconcile these results on the next exact SHA; do not infer completion from another commit.

## Active task
- This commit updates the Transmission Makefile, TLS source regression, Python integration checker and handoff/log records. The Make graph is serialized download → extract → configure, and both source contracts enforce the order. The source helper already has its execute bit restored by `eb791f0`.
- The parent `dev_log.md` contained 120 dated entries. The oldest 100 complete records are archived verbatim in `docs/dev-log/2027/01/part-103.md`; `docs/dev-log/INDEX.md` records the original source blob and archive blob. The root keeps its newest 20 plus this milestone.

## Verification boundary
- Isolated mock-wget source regression PASS; isolated `make -n -j8 all` confirms target order. Exact-SHA host CI must be checked after this commit. No firmware C changed; L3 is not applicable. Hardware L4 NOT VERIFIED.
- Vendor Makefile HTTPS/TLS scanner is a separate active slice on main; preserve and validate its own workflow. Do not repeat already closed SoftEther, APCLI, FRP, DHCPv6 ABA, PPP stale-owner or RT3352 audits recorded below.

## Exact first action for the next GPT
- Fetch live main and inspect its push Actions. Check Transmission #53321787168's successor run and AI handoff documentation first; read and fix any first causal failure. Reconcile the process inventory and XY-C1 runs, then check the separate vendor TLS scanner and resume the next open roadmap stability item.

# Cross-session execution mandate
Use one atomic main commit per coherent slice. Never create or use development branches or PRs, never force-push, and re-check main with expected SHA immediately before every ref update. Before context exhaustion, finish the current safe slice and preserve its exact first action here.

