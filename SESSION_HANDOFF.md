## 2026-12-29 continuation checkpoint — current

## Current repository state

- Main parent for this slice: `58f1ddf9c7636b4153ef9ddc4ec441ea5a6e7dca`; this change repairs errno propagation in the compatibility-only legacy Shadowsocks tunnel RC hooks and clears expected ENOENT when the helper is absent.
- Frozen archive branch `backup/pre-plugin-overhaul-2026-11-14` remains immutable at `72f4f157a084f8184b9597ca5bf334b8080e5807`. Startup recovery and backup audit are complete; do not repeat.
- Recent committed errno fixes: Infosvr `f131520b48de6ad5be5345cbdeeb550f5ad3dca8`; LAN `f8bdac52be4c810354d6869a6ebcbf206a051f65`; listener authorization `ba27ffd84538ff5c9f5d6cae4f159b5cb9976b0b`; checked enable selector `000ade6212ae6abcc5f796f4ab28a7a6c0693978`; RStats `f0be6159bd31aed78128bce0459f4374b8dd0d9a`; klogd `953f4501df18840f5d21a4d9e796ee4b2f2b00f9`; crond `39ea6bf8db3ffe66c5814fb43a080ac823907467`; LLTD `c13d68bc8bc3f14f3fe0f667d0f6b89e0e6713cb`; logger locks `ba751b91c4d7600fd100496e56c385dddf512bd0`; ttyd startup `9aa22e9f36f29c1c6c98087c2c41194b95da0216`; ttyd restart config `58f1ddf9c7636b4153ef9ddc4ec441ea5a6e7dca`. Exact-SHA validations for later source changes remain pending unless explicitly stated.
- Parent `58f1ddf9c7636b4153ef9ddc4ec441ea5a6e7dca`: Process #52467730110 and AI handoff #52467729702 pending; Shadowsocks #52467730206 and XY-C1 #52467730322 queued; HTTPD #52467730470 queued.
- Last recorded same-SHA XY-C1 L3 pass remains #52462359324 on older SHA `21809c1a0d6c2b72981c3a9200c17fa7bbb76a9b`. Every later firmware source SHA needs Build, TRX and artifact PASS on that identical SHA.
- Frozen branch remains untouched. Main-only work uses complete Git trees, one atomic commit per logical task and non-forced expected-parent ref updates. Never force push or create a work branch/PR.

## Active task

Preserve legacy ss-tunnel lifecycle errno and keep absent-helper success clean.

- `ss_tunnel_script_status()` recognized ENOENT as a legitimate inactive state but left errno stale. Start and stop helper-lookup errors plus unsafe stop with a missing helper could be overwritten by logs. Restart also failed to restore errno after its selector-read and unconfirmed-stop diagnostics.
- Clear errno for expected missing-helper success; restore status/failure errno immediately after failure diagnostics. The Shadowsocks checker now verifies expected ENOENT clearing and five failure log → restore → return orderings.
- Do not weaken process-inventory fail-closed behavior for a missing helper.

## Verification boundary

- Exact parent-SHA Process #52467730110 and AI handoff #52467729702 were pending; Shadowsocks #52467730206 and XY-C1 #52467730322 queued. These do not validate this new source SHA.
- This changes firmware source. New exact-head Shadowsocks, Process and same-SHA XY-C1 Build/TRX/artifact checks are required.
- Physical-router L4 is NOT VERIFIED.

## Exact first action for the next GPT

Poll exact-SHA Actions for the new main SHA: Shadowsocks lifecycle, Process inventory/lifecycle, AI handoff and XY-C1. Confirm absent-helper ENOENT clearing and the five failure-order assertions execute. Inspect Build XY-C1, TRX verification and artifact upload all on the same SHA. Diagnose failures; continue another concrete caller-backed fix while independent workflows remain pending. Do not repeat startup recovery or closed storage, wireless, firewall, IPv6, PPP and Optware audits.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect live repository state before ending. Update only when facts materially change; otherwise do not create a no-op commit.

# Cross-session execution mandate

Before context exhaustion, finish the current safe slice, commit it atomically, and inspect exact-SHA Actions. Continue across GPT conversations: recover once, then execute without repeating completed audits. Use one atomic main commit per logical task: create all blobs, one complete tree and one commit, then update main non-forced with expected parent SHA. Never force push or expose partial multi-file commits. Do not ask the user what to do next.
