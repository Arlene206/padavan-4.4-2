# SESSION HANDOFF

## Latest active slice — DNSMasq rollback backup allocation ownership

- Parent main before this slice: `1035e05c8fb500a74e35ab00af5a29cd806d0c5a`.
- `dnsmasq_file_backup_create()` previously returned from failed `mkstemp(backup_path)` with its mutable template still non-empty. `dnsmasq_file_publish_with_rollback_ops()` then unconditionally called `dnsmasq_file_backup_discard(backup_path)` in that failure path; a collision candidate could therefore be an unrelated existing file and be unlinked. Snapshot-set rollback setup uses the same backup helper.
- Added a backup-specific mkstemp seam. On allocation failure, the helper now saves errno, clears the unowned backup pathname, restores errno and returns. A regression exercises the wrapper cleanup path with a fake allocator that mutates the template to a pre-existing sentinel and returns EEXIST; it asserts the sentinel and original destination survive and the separately owned stage is removed. Workflow static source contract requires the guard ordering.
- Exact `dnsmasq-lifecycle` run on this commit is pending; local GNU89/ASan/UBSan execution is NOT RUN (no checkout). Require the same SHA's XY-C1 Build, TRX verification and artifact upload before L3. Physical router L4 NOT VERIFIED.
- Parent OpenVPN commit `1035e05c8fb500a74e35ab00af5a29cd806d0c5a`: client-secret workflow #47710889670 PASS; AI handoff #47710889749 PASS; HTTPD #47710889698 PASS; NVRAM #47710889639 PASS; XY-C1 #47710889679 was IN_PROGRESS (Build running; TRX/artifact pending). The earlier `_eval` SHA `d53e45cc6fe421054667e8fa42165d47957a1e2a` separately passed XY-C1 #47708769279 with Build/TRX/artifact SUCCESS.
## Cross-session execution mandate

Recover once, then execute. Use one atomic main commit per logical slice: create all blobs, one complete tree and one commit; update main only with force:false and expected_sha equal to the parent head. Never force-push. Before context exhaustion, close the active safe slice, commit it, and leave an accurate first task with exact SHA/test/CI state for the next session. Do not repeat the completed startup audit.

## Current repository state

- Repository: Arlene206/padavan-4.4-2; parent main before this slice: `1035e05c8fb500a74e35ab00af5a29cd806d0c5a`.
- Frozen backup branch `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; unchanged/read-only.
- Root dev_log.md has 64 dated records before this slice and will have 65 after it, below the 120-record rotation threshold.
## Active task

1. P0 — Inspect exact `dnsmasq-lifecycle` run for this commit; require new collision regression and static source guard to pass.
2. Inspect this commit's exact-source XY-C1 Build, TRX verification and artifact upload; do not claim L3 unless all three succeed.
3. Poll parent XY-C1 #47710889679 separately; it was still building when the DNSMasq change was prepared.
4. Continue another concrete caller-backed issue only after the DNSMasq regression/source contract are validated; keep result evidence SHA-specific.
## Verification boundary

- No local checkout is available; DNSMasq GNU89/ASan/UBSan regression NOT RUN locally. Exact `dnsmasq-lifecycle` Actions provide the host test.
- OpenVPN source SHA `1035e05c8fb500a74e35ab00af5a29cd806d0c5a`: OpenVPN client-secret #47710889670 PASS; AI handoff #47710889749 PASS; HTTPD #47710889698 PASS; NVRAM #47710889639 PASS; XY-C1 #47710889679 was IN_PROGRESS with Build running and TRX/artifact pending.
- `_eval` source SHA `d53e45cc6fe421054667e8fa42165d47957a1e2a` has XY-C1 #47708769279 SUCCESS including Build, TRX and artifact; evidence belongs only to that SHA.
- Current DNSMasq change needs its own XY-C1 Build/TRX/artifact success for L3. Physical router L4 remains NOT VERIFIED.
## Exact first action for the next GPT

Fetch live main (the current commit is the child of parent `1035e05c8fb500a74e35ab00af5a29cd806d0c5a`), inspect its exact-push DNSMasq lifecycle run, and verify the collision-preservation regression plus static source contract. Then inspect the same SHA's XY-C1 Build/TRX/artifact steps. Poll parent XY-C1 #47710889679 separately; never transfer CI evidence between commits.
## Verification discipline

Report exact SHA/run evidence only. Never claim a test, build, TRX or artifact upload that did not complete successfully. Do not infer firmware L3/L4 from host-only checks.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Before ending, inspect live main, exact-SHA Actions, root dev-log count and frozen backup SHA. If all facts and the next first action are already accurate, explicitly conclude the checkpoint without another commit.
