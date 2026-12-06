# SESSION HANDOFF

## Latest active slice — OpenVPN failed-mkstemp ownership

- Parent main before this atomic slice: `774aac11a10dc1e035dcc0a761eb4711eb3d75f2`.
- Both `openvpn_config_file_open()` and `openvpn_client_secret_publish()` treated their mutable `mkstemp()` template as an owned file after `mkstemp` returned `-1`. A collision/exhaustion failure does not grant ownership of the candidate left in the template; the failure cleanup could unlink a pre-existing collision file.
- Both writers now clear the candidate path immediately on failed allocation. Injectable regression cases deliberately mutate the template to a pre-existing sentinel and return `EEXIST`; they assert that the sentinel remains unchanged, errno is retained, and the secret writer does not transfer a false orphan path to deferred cleanup. The Python source contract pins both guards.
- Exact OpenVPN host regression/source-checker and XY-C1 Build/TRX/artifact for the new commit are required. No local checkout, so local compile/test NOT RUN. Physical router L4 NOT VERIFIED.
- Parent `774aac11a10dc1e035dcc0a761eb4711eb3d75f2`: XUPnPD #47710500739 PASS, AI handoff #47710500713 PASS, HTTPD #47710500770 IN_PROGRESS, XY-C1 #47710500888 IN_PROGRESS, NVRAM #47710502161 IN_PROGRESS; USB storage #47710500708 IN_PROGRESS. The older `_eval` source SHA `d53e45cc6fe421054667e8fa42165d47957a1e2a` has XY-C1 #47708769279 SUCCESS including Build, TRX and artifact (L3 for that SHA only).
## Cross-session execution mandate

Recover once, then execute. Use one atomic main commit per logical slice: create all blobs, one complete tree and one commit; update main only with force:false and expected_sha equal to the parent head. Never force-push. Before context exhaustion, close the active safe slice, commit it, and leave an accurate first task with exact SHA/test/CI state for the next session. Do not repeat the completed startup audit.

## Current repository state

- Repository: Arlene206/padavan-4.4-2; parent main before this atomic slice: `774aac11a10dc1e035dcc0a761eb4711eb3d75f2`.
- Frozen backup branch `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; unchanged/read-only.
- Root dev_log.md has 63 dated records before this slice and will have 64 after it, below the 120-record rotation threshold.
## Active task

1. P0 — Inspect the exact OpenVPN client-secret Actions for the current commit. Both failed-mkstemp collision regressions and the source contract must pass.
2. Inspect the same commit's XY-C1 Build, TRX verification and artifact upload; do not claim L3 unless all three are SUCCESS on that exact SHA.
3. Poll parent XY-C1 #47710500888 and the in-progress NVRAM/HTTPD/USB checks separately while continuing a distinct source-backed task.
4. Continue another concrete caller-backed storage/configuration audit while CI is running; do not repeat completed checks.
## Verification boundary

- No local checkout is available; local GNU89/ASan/UBSan compile and tests for this slice are NOT RUN. The exact OpenVPN workflow is the host-validation gate.
- Parent `774aac11a10dc1e035dcc0a761eb4711eb3d75f2` has XUPnPD #47710500739 PASS and AI handoff #47710500713 PASS; HTTPD #47710500770, XY-C1 #47710500888, NVRAM #47710502161 and USB #47710500708 were IN_PROGRESS at last poll.
- `_eval` source SHA `d53e45cc6fe421054667e8fa42165d47957a1e2a` passed XY-C1 #47708769279 with Build, TRX and artifact all SUCCESS (L3 only for that exact SHA).
- The current OpenVPN source commit needs its own exact XY-C1 Build/TRX/artifact SUCCESS for L3. Physical router L4 remains NOT VERIFIED.
## Exact first action for the next GPT

Fetch live main (the current commit is the child of parent `774aac11a10dc1e035dcc0a761eb4711eb3d75f2`), then inspect its exact-push OpenVPN client-secret workflow. Confirm both failed-mkstemp collision regressions and the full static source contract pass, then inspect the exact same SHA's XY-C1 Build, TRX verification and artifact upload. Poll parent XY-C1 #47710500888 separately; keep every CI result tied to its SHA.
## Verification discipline

Report exact SHA/run evidence only. Never claim a test, build, TRX or artifact upload that did not complete successfully. Do not infer firmware L3/L4 from host-only checks.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Before ending, inspect live main, exact-SHA Actions, root dev-log count and frozen backup SHA. If all facts and the next first action are already accurate, explicitly conclude the checkpoint without another commit.
