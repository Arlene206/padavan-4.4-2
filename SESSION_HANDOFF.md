## 2026-12-29 continuation checkpoint — current

## Current repository state

- Main parent for this slice: `9aa22e9f36f29c1c6c98087c2c41194b95da0216`; this follow-up preserves checked ttyd enable-configuration errno across the wrapper's own restart-refusal diagnostic.
- Frozen archive branch `backup/pre-plugin-overhaul-2026-11-14` remains immutable at `72f4f157a084f8184b9597ca5bf334b8080e5807`. Startup recovery and backup audit are complete; do not repeat.
- Recent committed errno slices: Infosvr `f131520b48de6ad5be5345cbdeeb550f5ad3dca8`; LAN `f8bdac52be4c810354d6869a6ebcbf206a051f65`; listener authorization `ba27ffd84538ff5c9f5d6cae4f159b5cb9976b0b`; service selector `000ade6212ae6abcc5f796f4ab28a7a6c0693978`; RStats `f0be6159bd31aed78128bce0459f4374b8dd0d9a`; klogd `953f4501df18840f5d21a4d9e796ee4b2f2b00f9`; crond `39ea6bf8db3ffe66c5814fb43a080ac823907467`; LLTD `c13d68bc8bc3f14f3fe0f667d0f6b89e0e6713cb`; logger locks `ba751b91c4d7600fd100496e56c385dddf512bd0`; ttyd start transaction `9aa22e9f36f29c1c6c98087c2c41194b95da0216`.
- Parent `9aa22e9f36f29c1c6c98087c2c41194b95da0216` immediate exact-SHA Actions query returned 0; it had been pushed just before polling. Older parent workflow queue results are not validation for this SHA.
- Last recorded full XY-C1 L3 pass remains #52462359324 on the older source SHA `21809c1a0d6c2b72981c3a9200c17fa7bbb76a9b`; all newer production commits need same-SHA Build, TRX and artifact PASS.
- Backup remains immutable. Main-only work uses complete Git trees, one commit per logical task and non-forced expected-parent ref updates. Never force push or create a work branch/PR.

## Active task

Preserve ttyd restart configuration errno.

- `restart_ttyd()` logs an error after `service_enabled_mode_status()` reports a checked NVRAM failure. Although the inner helper restores errno, this second log may overwrite it before returning `config_status`.
- Restore `config_status` after the wrapper log. The process integration checker now asserts gate → log → restore → return ordering. The separate ttyd startup transaction errno fix is committed at `9aa22e9f36f29c1c6c98087c2c41194b95da0216`.

## Verification boundary

- Exact actions for parent `9aa22e9f36f29c1c6c98087c2c41194b95da0216` were not visible immediately after push; this change requires exact-head Process checks and same-SHA XY-C1 Build/TRX/artifact.
- L3 needs Build, TRX verification and artifact upload to PASS on one identical production SHA.
- Physical-router L4 is NOT VERIFIED.

## Exact first action for the next GPT

Poll the exact-SHA Actions for the new main SHA, especially Process inventory/lifecycle and XY-C1. Check that both ttyd startup and restart errno source contracts execute, then verify same-SHA Build XY-C1, TRX verification and artifact upload. Diagnose failures from logs. Continue with another caller-backed status propagation defect while independent Actions are pending. Do not repeat startup recovery or closed storage, wireless, firewall, IPv6, PPP and Optware audits.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect live repository state before ending. Update only when facts materially change; otherwise do not create a no-op commit.

# Cross-session execution mandate

Before context exhaustion, finish the current safe slice, commit it atomically, and inspect exact-SHA Actions. Continue across GPT conversations: recover once, then execute without repeating completed audits. Use one atomic main commit per logical task: create all blobs, one complete tree and one commit, then update main non-forced with expected parent SHA. Never force push or expose partial multi-file commits. Do not ask the user what to do next.
