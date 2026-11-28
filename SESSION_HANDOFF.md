# Session Handoff

## 2026-11-28 — Networkmap /tmp snapshot symlink hardening

- Repository: `Arlene206/padavan-4.4-2`; continue on `main` only. Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`; do not modify it.
- Parent source SHA: `3b07b2f56e4b648b6f81468e129b16b94c262813`. This atomic snapshot-output fix becomes the new main head; fetch the resulting SHA before subsequent writes.
- Preceding RAETH RX ownership commit `3b07b2f56e4b648b6f81468e129b16b94c262813`: exact-SHA Switch CLI #46199616459 PASS and AI handoff #46199616450 PASS. XY-C1 #46199616518 remained IN_PROGRESS at ccache before Build/TRX/artifact; NVRAM audit #46199616489 remained IN_PROGRESS.
- RAETH correction preserves the old ring buffer on skb allocation failure, cleans only the staged replacement and pairs DMA unmaps with original map size across PDMA, four RSS and HW-LRO paths. No local kernel build/hardware L4.
- Full same-SHA L3 remains only `9a89a0dd330593e611fe0a6086195bfd04d608bc` (Build + TRX + artifact `15283731502`). Do not transfer L3 to later SHAs.

## Current repository state

- Networkmap previously opened root-generated `/tmp/static_ip.inf` and `/tmp/static_ip.num` with `fopen("w")`; a malicious final symlink could redirect privileged writes if the path was absent or replaced.
- New `networkmap_output_file_policy.h` stages through same-directory `mkstemp`, sets mode 0644 for web-reader compatibility, checks flush/close and atomically renames. It never opens the final path; rename replaces a symlink, and failure removes staging while preserving the old target.
- Reset/update use the safe publisher; count updates only after a successful table publication. Host C regression covers symlink-target preservation, mode, abort preservation, failed rename cleanup and path bounds.
- Exact-SHA Networkmap run #46200306980 on `00cb9c3239b3ace33c68226cbc5080e442833845`: all five compiled/executed C regression steps passed, including the new symlink test. The Python source contract then failed because the workflow push filter included the new paths but its pull-request filter did not; this follow-up adds both missing PR paths. The same-SHA AI handoff #46200306973 passed. Exact-SHA XY-C1 #46200306991 and NVRAM audit #46200306935 were still in progress at last check.
- `scripts/check_networkmap_signals.py` validates integration; `networkmap-signal-stability.yml` builds/runs the GNU89 ASan/UBSan regression and filters both new paths.
- Root `dev_log.md` now has 77 newest-first entries, below the 120-entry rotation threshold. The Networkmap row in `REFACTOR_ROADMAP.md` was refreshed.

## Active task

- Validate this exact SHA through Networkmap signal/stability, AI handoff, Process lifecycle/inventory and XY-C1 Firmware Validation. Inspect only exact `head_sha` matches.
- Diagnose any test/source-contract FAIL from logs without weakening symlink or atomic-publication guarantees.
- If XY-C1 is pending, continue independent work; do not claim L3 until Build, TRX and artifact upload pass on the same SHA.
- Afterwards choose a distinct stability/security defect outside recent RAETH RX/QDMA, LAN DHCP, SmartDNS, AdGuardHome and process-identity work.

## Verification boundary

- L1: production source, helper, host regression and workflow integration are committed here; exact-SHA tests must be fetched.
- L2: preceding RAETH Switch CLI #46199616459 and AI #46199616450 passed on 3b07; its XY-C1 and NVRAM workflows remained in progress at ccache/audit last observed.
- L3: only `9a89a0dd330593e611fe0a6086195bfd04d608bc` has full same-SHA Build + TRX + artifact PASS.
- L4: no physical-router test, web UI read verification, target /tmp symlink race or concurrent publication test is claimed.

## Exact first action for the next GPT

1. Fetch live `main` and exact-SHA Actions for the PR-filter correction; confirm Networkmap source contract and AI handoff PASS on the new SHA.
2. Inspect XY-C1 #46200306991 and NVRAM audit #46200306935 outcomes for the parent snapshot commit; do not transfer statuses across SHAs.
3. Continue the next distinct source stability/security issue, then update this handoff with exact SHA and observed outcomes.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect live repository state and compare it with this handoff. Verify source baseline, active task, exact-head Actions, validation boundary, blockers and exact first action. If those facts are already accurate, do not make a documentation-only commit.

## Cross-session execution mandate

The execution rule is one atomic main commit per logical task: create all changed blobs, one complete Git tree and one commit, then update main with force:false and the expected parent SHA. Never publish partial per-file commits. Preserve the frozen backup and executable file modes.

Before context exhaustion, finish a safe bounded source slice, publish the atomic commit, inspect Actions for that exact SHA and leave the next GPT an accurate first action. PASS continues; FAIL requires causal diagnosis and repair; PENDING permits independent work without waiting. Never fabricate tests, commits, Actions results, firmware artifacts, target builds or physical-device checks.
