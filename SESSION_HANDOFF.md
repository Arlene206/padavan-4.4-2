## 2026-12-29 continuation checkpoint — current

## Current repository state

- Main parent for this slice: `3493edd17bd6a62f386c98889ace6ac17649a0ae`; this change preserves the wrapper-level configuration and stop-postcondition errno in vlmcsd/iperf3 restarts, alongside the preceding legacy ss-tunnel errno correction.
- Frozen archive branch `backup/pre-plugin-overhaul-2026-11-14` remains immutable at `72f4f157a084f8184b9597ca5bf334b8080e5807`. Startup recovery and backup audit are complete; do not repeat.
- Recent committed errno slices include Infosvr `f131520b48de6ad5be5345cbdeeb550f5ad3dca8`; LAN readiness `f8bdac52be4c810354d6869a6ebcbf206a051f65`; listener authorization `ba27ffd84538ff5c9f5d6cae4f159b5cb9976b0b`; checked selector `000ade6212ae6abcc5f796f4ab28a7a6c0693978`; RStats `f0be6159bd31aed78128bce0459f4374b8dd0d9a`; klogd `953f4501df18840f5d21a4d9e796ee4b2f2b00f9`; crond `39ea6bf8db3ffe66c5814fb43a080ac823907467`; LLTD `c13d68bc8bc3f14f3fe0f667d0f6b89e0e6713cb`; logger `ba751b91c4d7600fd100496e56c385dddf512bd0`; ttyd startup `9aa22e9f36f29c1c6c98087c2c41194b95da0216`; ttyd restart `58f1ddf9c7636b4153ef9ddc4ec441ea5a6e7dca`; legacy ss-tunnel `3493edd17bd6a62f386c98889ace6ac17649a0ae`. Their exact-SHA CI evidence remains limited to runs explicitly recorded in earlier handoffs; later commits require fresh validation.
- Parent `3493edd17bd6a62f386c98889ace6ac17649a0ae` exact Actions at last poll: Shadowsocks #52468203673 queued, Process #52468203800 pending, XY-C1 #52468203862 queued, AI handoff #52468203860 queued. These do not validate this newer source SHA.
- Last recorded same-SHA XY-C1 L3 pass remains #52462359324 on old production SHA `21809c1a0d6c2b72981c3a9200c17fa7bbb76a9b`; every subsequent firmware source SHA requires Build, TRX verification and artifact upload to PASS on that exact SHA.
- Frozen branch remains untouched. Main-only changes use a complete Git tree, one atomic commit per logical task and non-forced ref updates with expected parent SHA. Never force push or create work branches/PRs.

## Active task

Preserve vlmcsd and iperf3 restart errno after wrapper diagnostics.

- Both wrappers logged a checked enable-selector failure after the shared selector helper returned, then returned without restoring errno.
- Both also logged an unconfirmed previous-daemon-absence failure after calculating the normalized stop/inventory cause, but did not restore it before returning.
- The source checker now requires configuration and stop-postcondition log → restore → return ordering across ss-tunnel, vlmcsd and iperf3 restart wrappers.

## Verification boundary

- Exact-SHA Actions for parent `3493edd17bd6a62f386c98889ace6ac17649a0ae` were queued/pending as listed above; they do not validate the new commit.
- This is a production C source change. Inspect exact-head Process inventory/lifecycle and same-SHA XY-C1 Build, TRX verification and artifact upload. L3 requires all firmware stages to PASS on one identical SHA.
- Physical-router L4 is NOT VERIFIED.

## Exact first action for the next GPT

Poll exact-SHA Process, Shadowsocks and XY-C1 Actions for the new main SHA. Ensure the restart errno assertions execute, diagnose failures using job logs, and verify Build XY-C1, TRX verification and artifact upload on that same SHA. While actions remain queued, continue another concrete caller-backed lifecycle/status issue. Do not repeat startup recovery or closed backup/storage/wireless/firewall/IPv6/PPP audits.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect live repository state before ending. Update only when facts materially change; otherwise do not create a no-op commit.

# Cross-session execution mandate

Before context exhaustion, finish the current safe slice, commit it atomically, and inspect exact-SHA Actions. Recover startup once only, then continue implementation without repeating completed audits. Use one atomic main commit per logical task: create all blobs, one complete tree and one commit, then update main non-forced with expected parent SHA. Never force push or expose partial multi-file commits. Do not ask the user what to do next.
