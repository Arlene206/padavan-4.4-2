# Cross-session execution mandate

Continue autonomous development on `main`. Recover the repository once per handoff, then execute. One atomic main commit per logical source/test/checker slice. Before context exhaustion, finish the current safe slice and leave an accurate checkpoint. The frozen backup branch is immutable.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`.
- Live `main`: `dcca82c04b0571aa3a8a4abfd0f6f6b951353556`.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; verified unchanged at this checkpoint. Never move or otherwise modify it.
- Do not force-push, create development branches/PRs, or overwrite concurrent changes. For each multi-file task, create all blobs and one complete tree before creating the commit, then update `main` with `force=false` and `expected_sha` equal to the immediately re-read parent.
- Preserve GNU89, uClibc/MIPS and legacy ABI constraints. Tests must exercise real caller-backed behavior; do not weaken existing checks to make CI green.
- The previous handoff's `shutdown_router()`/storage-persistence follow-up was inspected in the prior session and no new missed failure gate was found. Do not repeat that review as an endpoint.

## Active source work completed

- `8658b6cf20506379a587b8f45b3567142c41eb35` — `fix(wan): preserve startup sysctl errno`.
  - `start_wan_internal()` now clears stale errno and captures the first raw `-1` errno immediately after `set_tcp_syncookies()`, `set_nf_conntrack()`, and `set_igmp_mld_version()`, before diagnostics and later work can overwrite it.
  - The mandatory TCP SYN-cookie failure branch stores the error-marker publication result, restores the first captured errno after publication, and returns the stored status.
  - Added a focused caller-level regression to `tests/service_start_status.c` and source-order assertions to `check_network_sysctl_status.py`.
- `bb10a5735b2ac46ed6be07effe66a0ba1d891726` — `fix(wan): retain first errno across sysctl writes`.
  - `rc_network_sysctl_apply()` now clears errno for each independent callback, captures errno paired with the first raw `-1`, keeps attempting the remaining writes, and restores that first cause on return. A missing errno normalizes to `EIO`; an earlier positive status remains authoritative.
  - Added mock errno regressions for later failures, later success, and missing errno.
- Follow-up checker-only commits:
  - `776d276dbedf44aeab3f2d850246d6905e02c13a` updates the WAN VLAN checker for stored abort status plus errno restoration after marker publication.
  - `0e1fc0ea02a6a489395f7dcf5e121654c73f4dfd` fixes the modem/WAN checker to assert the final NDIS errno restore with `rindex`, not the earlier TCP-cookie rollback restore.
  - `dcca82c04b0571aa3a8a4abfd0f6f6b951353556` updates the network-sysctl checker for the saved-error abort publication sequence.
- The current head's changes after the WAN source/policy edits are checker/development-log/handoff only. Do not attribute the checker-only follow-ups to additional firmware behavior changes.

## Exact-SHA verification boundary

- Exact current head `dcca82c04b0571aa3a8a4abfd0f6f6b951353556`:
  - WAN route operation status regression #52647402890: PASS.
  - AI handoff documentation contract #52647402953: PASS.
  - MiniUPnP NFQUEUE #52647402875, options parser #52647402879, select descriptor #52647402887, SSDP M-SEARCH #52647402925, UDP datagram #52647402947, network/lease input #52647402905: PASS.
  - HTTPD authentication/security #52647402954: PASS.
  - 802.1x event-loop/descriptor/RADIUS #52647402964: PASS.
- Exact source descendant `0e1fc0ea02a6a489395f7dcf5e121654c73f4dfd`:
  - Process inventory/lifecycle regression #52647286709: PASS, including the RC boot status aggregation C regression, the WAN sysctl failure-propagation check, full process lifecycle suite, and Optware checks.
  - XY-C1 firmware validation #52647286704 was still IN_PROGRESS at last inspection: all host/preflight steps passed, including the new module and WAN route/flush policies; the active step was `Build XY-C1`. Recheck this exact run before claiming firmware L3. Its production C/header tree is the same as current head; later descendants only changed checkers/docs.
- Intermediate failed runs were investigated; they were stale source-contract assertions, not a failed runtime regression:
  - #52646817127 failed because the VLAN checker still required a direct-return shape after the abort started restoring saved errno.
  - #52647058019 failed later on the same old direct-return shape in the network-sysctl checker.
  - #52647286709's earlier run state was later corrected; the completed exact run is PASS as above.
  - The exact-head WAN route run #52647402890 after the checker corrections is PASS.
- No local firmware checkout/build or physical-router testing was performed through the repository connector. Do not claim local compilation, a flashed artifact, or hardware L4 unless separately observed. Hardware L4 remains NOT VERIFIED.

## First task for the next GPT

1. Recheck live `main`, the frozen backup ref, and exact Actions on current head `dcca82c04b0571aa3a8a4abfd0f6f6b951353556`; in particular finish checking XY-C1 run #52647286704 on its exact source SHA. If it completes, inspect Build, TRX verification, and artifact upload results before recording L3.
2. Continue with a fresh unclosed P1 network/service call path from `REFACTOR_ROADMAP.md`. The WAN startup sysctl path and its errno chain are closed by the commits above; do not re-audit them. Trace real callers and failure/rollback ordering, then add a narrowly scoped regression only for a reproducible defect.
3. For each independent task: source/test change → run targeted tests → atomic tree/commit → expected-SHA non-forced main update → inspect Actions for that exact SHA. PENDING workflows do not block unrelated work.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect the live repository state, exact-head Actions, validation boundaries, blockers, and the first concrete next task before ending. If those facts and the first action are already accurate, leave the files untouched and do not create a no-op commit.

## Mandatory execution rules

- Recover once per handoff, then implement; do not loop on completed audits or write summaries in place of source fixes.
- One logical task, one atomic commit. Never create partial per-file commits, force-push, or modify the frozen backup.
- Never claim tests, Actions, firmware artifacts, or hardware validation that were not directly observed.
- Keep `SESSION_HANDOFF.md` complete and `dev_log.md` within its repository guard limits. Update the handoff before the next session ends.
